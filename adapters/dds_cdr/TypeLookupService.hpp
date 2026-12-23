#pragma once
#include "TypeDiscoveryXcdr2.hpp"
#include <mutex>
#include <array>

namespace dds::xtypes::type_object_preview {

// One service per store incarnation. RPC transport supplies the authenticated
// peer and increasing request serials. The clock is owned by the store.
struct LookupLimits {
    std::size_t sessions,assemblies,per_peer,reply_items,assembly_items,retained_bytes;
    std::uint64_t ttl;
    std::size_t pinned_snapshots=64;
};
struct AssemblyTicket {std::uint64_t incarnation=0,serial=0;};
struct AssemblyRequest {std::uint64_t serial=0;detail::TypeObjectQuery query;};
struct AssemblyProgress {
    std::vector<TypeIdentifier> missing;
    bool awaiting_reply=false,ready_to_verify=false;
};
class LookupAdvertisementLease final {
    friend class TypeLookupService;
    std::shared_ptr<const NativePublication> publication_;
    std::shared_ptr<const detail::TypeLookupStore> store_;
public:
    explicit operator bool() const noexcept {return publication_ && store_;}
    const NativePublication* get() const & noexcept {return publication_.get();}
    const NativePublication* get() const && =delete;
};

class TypeLookupService final {
    using Status=detail::Status;
    using Budget=detail::OperationBudget;
    using Peer=detail::LookupPeer;
    using Record=detail::ObjectRecord;
    using Deadline=detail::LookupDeadline;
    using Entry=detail::TypeIdentifierWithSize;
    using Continuation=detail::WireContinuation;
    struct Key {
        bool first;
        EquivalenceHash second;
        std::int32_t length=0;
        bool operator==(const Key& other) const noexcept {
            return first==other.first && second==other.second && length==other.length;
        }
    };
    struct Cursor {
        Peer peer;
        Deadline deadline;
        std::vector<std::weak_ptr<const NativePublication>> leases;
        std::vector<Key> roots;
        std::vector<Entry> entries;
        std::size_t offset,bytes;
    };
    struct Assembly {
        Peer peer;
        Deadline deadline;
        std::uint64_t request=0;
        std::vector<Key> expected,pending;
        detail::MixedLookupReply reply;
        std::size_t bytes=0;
    };
    std::shared_ptr<detail::TypeLookupStore> store_;
    LookupLimits limits_;
    std::mutex mutex_;
    std::vector<std::weak_ptr<const NativePublication>> pins_;
    std::map<std::uint64_t,Cursor> sessions_;
    std::map<std::uint64_t,Assembly> assemblies_;
    std::uint64_t next_=1;
    std::size_t retained_=0;
    static bool same(const Peer& a,const Peer& b) noexcept {
        return a.incarnation==b.incarnation && a.participant_guid==b.participant_guid;
    }
    static bool key(const TypeIdentifier& id,Key& out) noexcept {
        if(auto* c=std::get_if<CompleteHash>(&id.value))out={true,c->bytes};
        else if(auto* m=std::get_if<MinimalHash>(&id.value))out={false,m->bytes};
        else if(auto* cg=std::get_if<CompleteComponentMemberId>(&id.value)){
            if(cg->length<2 || cg->index!=0)return false;
            out={true,cg->component.bytes,cg->length};
        }else if(auto* mg=std::get_if<MinimalComponentMemberId>(&id.value)){
            if(mg->length<2 || mg->index!=0)return false;
            out={false,mg->component.bytes,mg->length};
        }else return false;
        return out.second!=EquivalenceHash{};
    }
    static TypeIdentifier identifier(const Key& k){
        if(k.length){
            if(k.first)return {CompleteComponentMemberId{{k.second},k.length,0}};
            return {MinimalComponentMemberId{{k.second},k.length,0}};
        }
        if(k.first)return {CompleteHash{k.second}};
        return {MinimalHash{k.second}};
    }
    static bool contains(const std::vector<Key>& keys,const Key& k){
        return std::find(keys.begin(),keys.end(),k)!=keys.end();
    }
    static bool received(const Assembly& a,const Key& k){
        for(const auto& item:a.reply.records){Key other;if(key(item.id,other) && k==other)return true;}
        return false;
    }
    Status keys(const std::vector<TypeIdentifier>& ids,std::size_t cap,Budget& budget,
                std::vector<Key>& out) const {
        if(ids.empty())return Status::InvalidArgument;
        if(ids.size()>cap || ids.size()>out.max_size())return Status::LimitExceeded;
        auto st=budget.charge(ids.size(),ids.size(),ids.size()*sizeof(Key));if(st!=Status::Ok)return st;
        out.reserve(ids.size());
        for(const auto& id:ids){
            Key k;if(!key(id,k))return Status::Unsupported;
            st=budget.charge(out.size(),0,0);if(st!=Status::Ok)return st;
            if(contains(out,k))return Status::InvalidArgument;
            out.push_back(k);
        }
        return Status::Ok;
    }
    template<class Table> Status admit(const Table& table,const Peer& peer,std::size_t cap,Budget& b) const {
        if(!store_ || !peer.incarnation || !limits_.ttl || !limits_.reply_items)return Status::InvalidArgument;
        if(table.size()>=cap || next_==UINT64_MAX)return Status::LimitExceeded;
        auto st=b.charge(table.size(),0,0);if(st!=Status::Ok)return st;
        std::size_t n=0;for(const auto& item:table)if(same(item.second.peer,peer))++n;
        return n<limits_.per_peer?Status::Ok:Status::LimitExceeded;
    }
    template<class F> Status locked(F f) noexcept {
        try{std::lock_guard<std::mutex> lock(mutex_);return f();}
        catch(const std::bad_alloc&){return Status::NoMemory;}
        catch(const std::length_error&){return Status::LimitExceeded;}
        catch(...){return Status::Error;}
    }
    Status find(AssemblyTicket t,const Peer& p,Assembly*& out) {
        if(!store_ || t.incarnation!=store_->incarnation())return Status::Precondition;
        auto it=assemblies_.find(t.serial);
        if(it==assemblies_.end() || !same(it->second.peer,p))return Status::Precondition;
        out=&it->second;return store_->check_deadline(out->deadline);
    }
    Status issue(Assembly& a,const AssemblyRequest& request,Budget& budget) {
        if(request.query.roots.size()>a.expected.size())return Status::InvalidArgument;
        if(!a.pending.empty() || request.serial<=a.request)return Status::Precondition;
        std::vector<Key> batch;
        auto st=keys(request.query.roots,limits_.reply_items,budget,batch);if(st!=Status::Ok)return st;
        for(const auto& k:batch){
            st=budget.charge(a.expected.size()+a.reply.records.size(),0,0);if(st!=Status::Ok)return st;
            if(!contains(a.expected,k) || received(a,k))return Status::Precondition;
        }
        st=store_->check_deadline(a.deadline);if(st!=Status::Ok)return st;
        a.pending.swap(batch);a.request=request.serial;
        return Status::Ok;
    }
    Status token(std::uint64_t serial,std::optional<Continuation>& out) const noexcept {
        std::array<char,16> bytes{};
        for(unsigned i=0;i<8;++i){
            bytes[i]=static_cast<char>(store_->incarnation()>>(8*i));
            bytes[8+i]=static_cast<char>(serial>>(8*i));
        }
        return Continuation::from_wire({bytes.data(),bytes.size()},out);
    }
public:
    TypeLookupService(std::shared_ptr<detail::TypeLookupStore> store,LookupLimits limits)
        :store_(std::move(store)),limits_(limits){}
    Status pin_advertisement(const detail::TypeRef& type,cdr::Endianness endian,AdvertisementLimits policy,
            std::size_t bytes,std::size_t steps,Budget& budget,LookupAdvertisementLease& out) noexcept {
        if(!store_)return Status::Precondition;
        auto st=budget.charge(1,1,sizeof(NativePublication));if(st!=Status::Ok)return st;
        return locked([&]()->Status{
            st=budget.charge(pins_.size(),1,sizeof(std::weak_ptr<const NativePublication>));
            if(st!=Status::Ok)return st;
            pins_.erase(std::remove_if(pins_.begin(),pins_.end(),[](const auto& p){return p.expired();}),pins_.end());
            if(pins_.size()>=limits_.pinned_snapshots || pins_.size()==pins_.max_size())return Status::LimitExceeded;
            pins_.reserve(pins_.size()+1);
            auto next=std::make_shared<NativePublication>();
            st=project_objects(type,*store_,endian,policy,bytes,steps,budget,*next);
            if(st!=Status::Ok)return st;
            pins_.push_back(next);
            out.store_=store_;out.publication_=std::move(next);return Status::Ok;
        });
    }
    Status get_types(const detail::TypeObjectQuery& query,Deadline deadline,Budget& budget,
                     detail::TypeObjectReply& out) const noexcept {
        if(!store_)return Status::Precondition;
        if(query.roots.size()>limits_.reply_items)return Status::LimitExceeded;
        return store_->get_types_before(query,deadline,budget,out);
    }
    // Local group sequences are not individual getTypes TypeObject bodies.
    Status get_snapshot(const detail::TypeObjectQuery& query,Deadline deadline,Budget& budget,
                        detail::MixedLookupReply& out) const noexcept {
        if(!store_)return Status::Precondition;
        if(query.roots.size()>limits_.reply_items)return Status::LimitExceeded;
        return store_->get_mixed_before(query,deadline,budget,out);
    }
    Status get_dependencies(const Peer& peer,const LookupAdvertisementLease& lease,
            const detail::DependencyQuery& q,Budget& budget,detail::DependencyPage& out) noexcept {
        return page(peer,&lease,1,q,budget,out);
    }
    Status get_dependencies(const Peer& peer,const std::vector<LookupAdvertisementLease>& leases,
            const detail::DependencyQuery& q,Budget& budget,detail::DependencyPage& out) noexcept {
        return page(peer,leases.data(),leases.size(),q,budget,out);
    }
private:
    Status page(const Peer& peer,const LookupAdvertisementLease* leases,std::size_t size,
            const detail::DependencyQuery& q,Budget& budget,detail::DependencyPage& out) noexcept {
        return locked([&]()->Status{
            if(!store_ || !peer.incarnation || !limits_.reply_items)return Status::Precondition;
            if(size!=q.roots.size())return Status::InvalidArgument;
            std::vector<Key> roots;
            auto st=keys(q.roots,limits_.assembly_items,budget,roots);if(st!=Status::Ok)return st;
            std::uint64_t serial=0;
            Cursor fresh{peer,{},{},{},{},0,0};
            if(size>fresh.leases.max_size())return Status::LimitExceeded;
            st=budget.charge(size,size,size*sizeof(std::weak_ptr<const NativePublication>));
            if(st!=Status::Ok)return st;
            fresh.leases.reserve(size);
            for(std::size_t i=0;i<size;++i){
                if(!leases[i] || leases[i].store_!=store_)return Status::Precondition;
                if(roots[i].length)return Status::Unsupported;
                if(roots[i].first!=roots.front().first)return Status::InvalidArgument;
                fresh.leases.emplace_back(leases[i].publication_);
            }
            Cursor* cursor=&fresh;
            if(q.continuation){
                const auto input=q.continuation->wire_bytes();if(input.size()!=16)return Status::Malformed;
                for(unsigned i=0;i<8;++i)serial|=std::uint64_t(static_cast<unsigned char>(input[i+8]))<<(8*i);
                std::optional<Continuation> expected;
                st=token(serial,expected);if(st!=Status::Ok)return st;
                auto it=sessions_.find(serial);
                if(expected->wire_bytes()!=input || it==sessions_.end())return Status::Precondition;
                cursor=&it->second;
                if(!same(peer,cursor->peer) || cursor->roots!=roots || cursor->leases.size()!=size)
                    return Status::Precondition;
                for(std::size_t i=0;i<size;++i)
                    if(cursor->leases[i].lock().get()!=leases[i].get())return Status::Precondition;
                st=store_->check_deadline(cursor->deadline);if(st!=Status::Ok)return st;
            }else{
                st=store_->deadline_after(limits_.ttl,fresh.deadline);if(st!=Status::Ok)return st;
                std::map<EquivalenceHash,std::uint32_t> unique;
                for(std::size_t i=0;i<size;++i){
                    const auto& info=*leases[i].get()->information;
                    const auto collect=[&](const auto& domain,const auto& deps)->Status{
                        if(roots[i].second!=domain.id.bytes)return Status::NotFound;
                        for(const auto& d:deps){
                            auto debit=budget.charge(detail::binary_lookup_steps(unique.size())+size,1,
                                sizeof(std::pair<const EquivalenceHash,std::uint32_t>));
                            if(debit!=Status::Ok)return debit;
                            if(contains(roots,{roots[i].first,d.id.bytes}))continue;
                            auto added=unique.emplace(d.id.bytes,d.serialized_body_size);
                            if(!added.second && added.first->second!=d.serialized_body_size)return Status::Malformed;
                            if(unique.size()>limits_.assembly_items)return Status::LimitExceeded;
                        }
                        return Status::Ok;
                    };
                    st=roots[i].first?collect(info.complete(),info.complete_dependencies()):
                                      collect(info.minimal(),info.minimal_dependencies());
                    if(st!=Status::Ok)return st;
                }
                if(unique.size()>fresh.entries.max_size())return Status::LimitExceeded;
                st=budget.charge(unique.size(),unique.size(),unique.size()*sizeof(Entry));if(st!=Status::Ok)return st;
                fresh.entries.reserve(unique.size());
                for(const auto& item:unique)
                    fresh.entries.push_back({identifier({roots.front().first,item.first}),item.second});
                fresh.roots=std::move(roots);
            }
            const auto count=(std::min)(limits_.reply_items,cursor->entries.size()-cursor->offset);
            st=budget.charge(count,count,count*sizeof(Entry));if(st!=Status::Ok)return st;
            detail::DependencyPage candidate;
            const auto first=cursor->entries.begin()+cursor->offset;
            candidate.ids.assign(first,first+count);
            const auto offset=cursor->offset+count;
            st=store_->check_deadline(cursor->deadline);if(st!=Status::Ok)return st;
            if(offset<cursor->entries.size()){
                if(next_==UINT64_MAX)return Status::LimitExceeded;
                st=token(next_,candidate.continuation);if(st!=Status::Ok)return st;
                if(!serial){
                    st=admit(sessions_,peer,limits_.sessions,budget);if(st!=Status::Ok)return st;
                    fresh.bytes=fresh.entries.size()*sizeof(Entry);
                    if(fresh.bytes>limits_.retained_bytes-retained_)return Status::LimitExceeded;
                    const auto per_root=sizeof(Key)+sizeof(std::weak_ptr<const NativePublication>);
                    if(size>(limits_.retained_bytes-retained_-fresh.bytes)/per_root)return Status::LimitExceeded;
                    fresh.bytes+=size*per_root;
                    fresh.offset=offset;
                    const auto added=sessions_.emplace(next_,std::move(fresh));
                    retained_+=added.first->second.bytes;
                }else{
                    auto node=sessions_.extract(serial);
                    node.key()=next_;node.mapped().offset=offset;sessions_.insert(std::move(node));
                }
                ++next_;
            }else if(serial){retained_-=cursor->bytes;sessions_.erase(serial);}
            out=std::move(candidate);return Status::Ok;
        });
    }
public:
    // expected is the deduplicated union of the roots and all dependency pages.
    Status begin_assembly(const Peer& peer,const std::vector<TypeIdentifier>& expected,
            const AssemblyRequest& first,Budget& budget,AssemblyTicket& out) noexcept {
        return locked([&]()->Status{
            auto st=admit(assemblies_,peer,limits_.assemblies,budget);if(st!=Status::Ok)return st;
            Assembly a{};a.peer=peer;
            st=store_->deadline_after(limits_.ttl,a.deadline);if(st!=Status::Ok)return st;
            st=keys(expected,limits_.assembly_items,budget,a.expected);if(st!=Status::Ok)return st;
            constexpr auto unit=sizeof(Record)+2*sizeof(Key);
            if(expected.size()>(limits_.retained_bytes-retained_)/unit)return Status::LimitExceeded;
            a.bytes=unit*expected.size();
            st=budget.charge(1,expected.size(),expected.size()*sizeof(Record));if(st!=Status::Ok)return st;
            a.reply.records.reserve(expected.size());
            st=issue(a,first,budget);if(st!=Status::Ok)return st;
            const auto added=assemblies_.emplace(next_,std::move(a));
            retained_+=added.first->second.bytes;
            out={store_->incarnation(),next_++};return Status::Ok;
        });
    }
    Status expect_reply(AssemblyTicket t,const Peer& peer,const AssemblyRequest& r,Budget& b) noexcept {
        return locked([&]{Assembly* a=nullptr;auto st=find(t,peer,a);return st==Status::Ok?issue(*a,r,b):st;});
    }
    Status stage_reply(AssemblyTicket t,const Peer& peer,const AssemblyRequest& r,
                       const detail::TypeObjectReply& reply,Budget& b) noexcept {
        if(!reply.mappings.empty())return Status::Unsupported;
        return stage(t,peer,r,reply.objects,false,b);
    }
    Status stage_snapshot(AssemblyTicket t,const Peer& peer,const AssemblyRequest& r,
                          const detail::MixedLookupReply& reply,Budget& b) noexcept {
        return stage(t,peer,r,reply.records,true,b);
    }
private:
    Status stage(AssemblyTicket t,const Peer& peer,const AssemblyRequest& r,
                 const std::vector<Record>& objects,bool groups,Budget& b) noexcept {
        return locked([&]()->Status{
            Assembly* a=nullptr;auto st=find(t,peer,a);if(st!=Status::Ok)return st;
            if(a->pending.empty() || a->request!=r.serial)return Status::Precondition;
            std::vector<Key> requested;
            st=keys(r.query.roots,limits_.reply_items,b,requested);if(st!=Status::Ok)return st;
            if(requested!=a->pending)return Status::Precondition;
            if(objects.empty() || objects.size()>requested.size())return Status::Malformed;
            std::size_t bytes=0;
            st=b.charge(objects.size(),objects.size(),objects.size()*sizeof(Record));
            if(st!=Status::Ok)return st;
            std::vector<Record> staged;staged.reserve(objects.size());
            for(const auto& obj:objects){
                Key k;if(!key(obj.id,k) || (!groups && k.length) || obj.body.empty())return Status::Malformed;
                st=b.charge(requested.size(),1,obj.body.size());if(st!=Status::Ok)return st;
                auto pos=std::find(requested.begin(),requested.end(),k);
                if(pos==requested.end())return Status::Malformed;
                *pos=requested.back();requested.pop_back();
                if(obj.body.size()>limits_.retained_bytes-retained_-bytes)return Status::LimitExceeded;
                staged.push_back(obj);bytes+=obj.body.size();
            }
            st=store_->check_deadline(a->deadline);if(st!=Status::Ok)return st;
            static_assert(std::is_nothrow_move_constructible_v<Record>);
            for(auto& item:staged)a->reply.records.push_back(std::move(item));
            retained_+=bytes;a->bytes+=bytes;a->pending.clear();
            return Status::Ok;
        });
    }
public:
    Status progress(AssemblyTicket t,const Peer& peer,Budget& b,AssemblyProgress& out) noexcept {
        return locked([&]()->Status{
            Assembly* a=nullptr;auto st=find(t,peer,a);if(st!=Status::Ok)return st;
            AssemblyProgress candidate;
            candidate.awaiting_reply=!a->pending.empty();
            for(const auto& k:a->expected){
                st=b.charge(1+a->reply.records.size(),1,sizeof(TypeIdentifier));if(st!=Status::Ok)return st;
                if(!received(*a,k))candidate.missing.push_back(identifier(k));
            }
            candidate.ready_to_verify=candidate.missing.empty() && !candidate.awaiting_reply;
            out=std::move(candidate);return Status::Ok;
        });
    }
    Status verify_and_publish(AssemblyTicket t,const Peer& peer,const TypeInformationAdvertisement& ad,
            const CompleteToMinimalIds& mapping,std::size_t bytes,std::size_t steps,Budget& budget,
            std::optional<VerifiedOrdinaryLookupSnapshot>& out) noexcept {
        return locked([&]()->Status{
            Assembly* a=nullptr;auto st=find(t,peer,a);if(st!=Status::Ok)return st;
            if(!a->pending.empty() || a->reply.records.size()!=a->expected.size())
                return Status::InsufficientInformation;
            st=OrdinarySnapshotVerifier::verify_ordinary_lookup_snapshot(*store_,a->deadline,ad,mapping,
                bytes,steps,budget,out,{}, {},&a->reply,store_.get());
            if(st==Status::Ok){retained_-=a->bytes;assemblies_.erase(t.serial);}
            return st;
        });
    }
    Status publish_snapshot(AssemblyTicket t,const Peer& peer,const Entry& complete,const Entry& minimal,
            const CompleteToMinimalIds& mapping,detail::ArenaLimits limits,std::size_t bytes,
            std::size_t steps,Budget& b) noexcept {
        return locked([&]()->Status{
            Assembly* a=nullptr;auto st=find(t,peer,a);if(st!=Status::Ok)return st;
            if(!a->pending.empty() || a->reply.records.size()!=a->expected.size())
                return Status::InsufficientInformation;
            Key c,m;
            if(!key(complete.id,c) || !key(minimal.id,m) || !c.first || m.first || c.length!=m.length ||
               !contains(a->expected,c) || !contains(a->expected,m))return Status::InvalidArgument;
            for(const auto& item:a->reply.records){
                st=b.charge(1,1,sizeof(Record));if(st!=Status::Ok)return st;
                st=b.charge(item.body.size(),0,item.body.size());if(st!=Status::Ok)return st;
                Key id;if(!key(item.id,id))return Status::Malformed;
                if(!c.length && ((id==c && complete.serialized_body_size!=item.body.size()) ||
                                 (id==m && minimal.serialized_body_size!=item.body.size())))return Status::Malformed;
            }
            auto snapshot=a->reply;
            if(c.length)st=MixedSccLookupAdmission::insert(*store_,std::move(snapshot),complete,minimal,
                mapping,limits,bytes,steps,b,&a->deadline);
            else st=MixedSccLookupAdmission::insert_ordinary(*store_,std::move(snapshot),CompleteHash{c.second},
                MinimalHash{m.second},mapping,limits,bytes,steps,b,&a->deadline);
            if(st==Status::Ok){retained_-=a->bytes;assemblies_.erase(t.serial);}
            return st;
        });
    }
    Status cancel(AssemblyTicket t) noexcept {
        return locked([&]()->Status{
            if(!store_ || t.incarnation!=store_->incarnation())return Status::Precondition;
            const auto it=assemblies_.find(t.serial);if(it==assemblies_.end())return Status::Precondition;
            retained_-=it->second.bytes;assemblies_.erase(it);return Status::Ok;
        });
    }
    Status cancel_peer(const Peer& peer,Budget& b) noexcept {return cleanup(&peer,b);}
    Status expire(Budget& b) noexcept {return cleanup(nullptr,b);}
private:
    Status cleanup(const Peer* peer,Budget& b) noexcept {
        return locked([&]()->Status{
            if(!store_)return Status::Precondition;
            auto st=b.charge(sessions_.size(),0,0);if(st!=Status::Ok)return st;
            st=b.charge(assemblies_.size(),0,0);if(st!=Status::Ok)return st;
            const auto purge=[&](auto& table){
                for(auto it=table.begin();it!=table.end();){
                    const auto& item=it->second;
                    if(peer?same(item.peer,*peer):store_->check_deadline(item.deadline)!=Status::Ok){
                        retained_-=item.bytes;it=table.erase(it);
                    }else ++it;
                }
            };
            purge(sessions_);purge(assemblies_);return Status::Ok;
        });
    }
};

} // namespace dds::xtypes::type_object_preview
