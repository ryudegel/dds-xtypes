// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "TypeLookupDto.hpp"
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <tuple>

namespace dds::xtypes::detail {

// ordinary 본문 및 검증된 closed SCC 전체 group의 내부 저장소.
// SCC sequence는 개별 TypeObject reply로 변환하지 않는다.
class TypeLookupStore final {
    struct Pin {};
    struct Stored {
        explicit Stored(const std::vector<std::uint8_t>& bytes):body(bytes){}
        std::vector<std::uint8_t> body;
        std::weak_ptr<const Pin> pin;
    };
public:
    struct Limits {std::size_t records,bytes,query_items;};
    static Status create(std::uint64_t incarnation,Limits limits,LookupClock clock,
                         OperationBudget& budget,std::shared_ptr<TypeLookupStore>& out) noexcept {
        if(!incarnation || !limits.records || !limits.bytes || !limits.query_items || !clock.read_ticks)
            return Status::InvalidArgument;
        const auto st=budget.charge(1,1,sizeof(TypeLookupStore));if(st!=Status::Ok)return st;
        try{
            auto next=std::make_shared<TypeLookupStore>(limits.records,limits.bytes,limits.query_items,
                                                       incarnation,std::move(clock));
            out.swap(next);
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(...){return Status::Error;}
    }
    ~TypeLookupStore() noexcept=default;
    TypeLookupStore(const TypeLookupStore&)=delete;
    TypeLookupStore& operator=(const TypeLookupStore&)=delete;
    TypeLookupStore(std::size_t max_records,std::size_t max_bytes,std::size_t max_query_items) noexcept
        :TypeLookupStore(max_records,max_bytes,max_query_items,0,{}) {}
    TypeLookupStore(std::size_t max_records,std::size_t max_bytes,std::size_t max_query_items,
                    std::uint64_t incarnation,LookupClock clock) noexcept
        :max_records_(max_records),max_bytes_(max_bytes),max_query_items_(max_query_items),
         incarnation_(incarnation),clock_(std::move(clock)) {}

    Status deadline_after(std::uint64_t ttl,LookupDeadline& out) const noexcept {
        if(!ttl) return Status::InvalidArgument;
        std::uint64_t now=0;
        const auto status=current_tick(now);
        if(status!=Status::Ok) return status;
        if(ttl>(std::numeric_limits<std::uint64_t>::max)()-now) return Status::LimitExceeded;
        out=LookupDeadline(incarnation_,now+ttl);
        return Status::Ok;
    }

    std::uint64_t incarnation() const noexcept {return incarnation_;}

    // Store usage counts retained object bodies, excluding map node overhead.
    Status usage(std::size_t& records,std::size_t& bytes) const noexcept {
        if(&records==&bytes)return Status::InvalidArgument;
        try {
            const std::lock_guard<std::mutex> lock(mutex_);
            records=records_.size();
            bytes=body_bytes_;
            return Status::Ok;
        }catch(...){return Status::Error;}
    }

    Status find_minimal_for_complete(const TypeIdentifier& complete,OperationBudget& budget,
                                     TypeIdentifier& out) const noexcept {
        const auto* root=std::get_if<type_object_preview::CompleteHash>(&complete.value);
        if(!root)return Status::Unsupported;
        const auto st=budget.charge(1,1,0);
        if(st!=Status::Ok)return st;
        try{
            type_object_preview::MinimalHash paired;
            {
                const std::lock_guard<std::mutex> lock(mutex_);
                const auto it=mappings_.find(root->bytes);
                if(it==mappings_.end())return Status::NotFound;
                paired=it->second;
            }
            out=TypeIdentifier{paired};
            return Status::Ok;
        }catch(...){return Status::Error;}
    }

    // Copies share the guard. A failed acquisition leaves only expired weak
    // references on new records and never releases an existing output lease.
    class RecordLease final {
        friend class TypeLookupStore;
        std::shared_ptr<const std::vector<std::shared_ptr<const Pin>>> guards_;
    public:
        explicit operator bool() const noexcept {return bool(guards_);}
    };
    Status pin_ordinary(const std::vector<TypeIdentifier>& ids,OperationBudget& budget,
                        RecordLease& out) noexcept {
        return pin_records(ids,budget,out,false);
    }
    Status pin_mixed(const std::vector<TypeIdentifier>& ids,OperationBudget& budget,RecordLease& out) noexcept {
        return pin_records(ids,budget,out,true);
    }
private:
    Status pin_records(const std::vector<TypeIdentifier>& ids,OperationBudget& budget,RecordLease& out,bool mixed) noexcept {
        using Guards=std::vector<std::shared_ptr<const Pin>>;
        if(ids.empty())return Status::InvalidArgument;
        constexpr auto unit=sizeof(Guards::value_type)+sizeof(Pin);
        if(ids.size()>max_records_ || ids.size()>((std::numeric_limits<std::size_t>::max)()-sizeof(Guards))/unit)
            return Status::LimitExceeded;
        const auto st=budget.charge(ids.size(),ids.size()+1,sizeof(Guards)+ids.size()*unit);
        if(st!=Status::Ok)return st;
        try{
            auto guards=std::make_shared<Guards>();
            if(ids.size()>guards->max_size())return Status::LimitExceeded;
            guards->reserve(ids.size());
            const std::lock_guard<std::mutex> lock(mutex_);
            for(const auto& id:ids){
                auto key=ordinary_key(id);
                if(!key && mixed)key=component_key(id);
                if(!key)return Status::Unsupported;
                const auto it=records_.find(*key);
                if(it==records_.end())return Status::NotFound;
                auto guard=it->second.pin.lock();
                if(!guard){
                    guard=std::make_shared<Pin>();
                    it->second.pin=guard;
                }
                guards->push_back(std::move(guard));
            }
            out.guards_=std::move(guards);
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(...){return Status::Error;}
    }

public:
    // Component records use the group identifier. Never erase a member by index.
    Status erase(const TypeIdentifier& id,OperationBudget& budget) noexcept {
        auto key=ordinary_key(id);
        if(!key)key=component_key(id);
        if(!key)return Status::Unsupported;
        const auto st=budget.charge(1,1,0);
        if(st!=Status::Ok)return st;
        try {
            const std::lock_guard<std::mutex> lock(mutex_);
            const auto found=records_.find(*key);
            if(found==records_.end())return Status::NotFound;
            if(!found->second.pin.expired())return Status::Precondition;
            const auto& hash=std::get<1>(*key);
            if(std::get<0>(*key)==Domain::Complete)mappings_.erase(hash);
            if(std::get<0>(*key)==Domain::Minimal){
                // Many Complete names can project to the same Minimal object.
                const auto scan=budget.charge(mappings_.size(),0,0);
                if(scan!=Status::Ok)return scan;
                for(auto it=mappings_.begin();it!=mappings_.end();){
                    if(it->second.bytes==hash)it=mappings_.erase(it);
                    else ++it;
                }
            }
            body_bytes_-=found->second.body.size();
            records_.erase(found);
            return Status::Ok;
        }catch(...){return Status::Error;}
    }

    Status insert_before(const std::vector<VerifiedLookupObject>& verified,LookupDeadline deadline,
                         OperationBudget& budget) noexcept {
        if(verified.empty())return Status::InvalidArgument;
        return insert_batch(verified,budget,[](const auto& record){return &record;},&deadline);
    }

    Status get_types_before(const TypeObjectQuery& query,LookupDeadline deadline,
                            OperationBudget& budget,TypeObjectReply& out) const noexcept {
        TypeObjectReply candidate;
        const auto st=read_before(query,deadline,QueryDomain::Ordinary,budget,candidate.objects);
        if(st==Status::Ok)out=std::move(candidate);
        return st;
    }

    Status insert(const VerifiedLookupObject& verified,OperationBudget& budget) noexcept {
        return insert_record(verified,ordinary_key(verified.id_),budget);
    }

    // group 하나가 저장 단위다. 개별 index나 ordinary body는 이 경로에서 거부한다.
    Status insert_component(const VerifiedLookupObject& verified,OperationBudget& budget) noexcept {
        return insert_record(verified,component_key(verified.id_),budget);
    }

    /** @brief sealed Complete/Minimal group 두 개를 한 잠금 구간에서 등록한다.
     * @note 개별 seal을 보관할 뿐 pair 투영의 재검증을 대체하지 않는다.
     *       동일 본문은 멱등, 용량/충돌/할당 실패는 두 항목 모두 기존 상태 유지.
     */
    Status insert_component_pair(const VerifiedLookupObject& complete,const VerifiedLookupObject& minimal,
                                 OperationBudget& budget) noexcept {
        const auto c=component_key(complete.id_),m=component_key(minimal.id_);
        if(!c || !m || std::get<0>(*c)!=Domain::CompleteScc || std::get<0>(*m)!=Domain::MinimalScc ||
           std::get<2>(*c)!=std::get<2>(*m) || complete.body_.empty() || minimal.body_.empty())
            return Status::InvalidArgument;
        const std::array<const VerifiedLookupObject*,2> batch{&complete,&minimal};
        return insert_batch(batch,budget,[](const auto* record){return record;});
    }

    // 각 body에 발급된 seal이 있어야 한다. ordinary와 SCC를 한 번에 등록한다.
    Status insert_verified_snapshot(const std::vector<VerifiedLookupObject>& verified,
            OperationBudget& budget) noexcept {
        if(verified.empty())return Status::InvalidArgument;
        return insert_batch(verified,budget,[](const auto& record){return &record;});
    }

    Status get_components_before(const TypeObjectQuery& query,LookupDeadline deadline,
                                 OperationBudget& budget,SccGroupReply& out) const noexcept {
        SccGroupReply candidate;
        const auto st=read_before(query,deadline,QueryDomain::Components,budget,candidate.groups);
        if(st==Status::Ok)out=std::move(candidate);
        return st;
    }

    /** @brief ordinary와 SCC group index 0을 같은 snapshot에서 조회한다.
     * @return 누락/지원하지 않는 ID/만료/한도 실패 시 기존 out 보존.
     * @note closure와 Complete/Minimal mapping 검증은 상위 경계의 책임이다.
     */
    Status get_mixed_before(const TypeObjectQuery& query,LookupDeadline deadline,
                            OperationBudget& budget,MixedLookupReply& out) const noexcept {
        MixedLookupReply candidate;
        const auto st=read_before(query,deadline,QueryDomain::Mixed,budget,candidate.records);
        if(st==Status::Ok)out=std::move(candidate);
        return st;
    }

private:
    friend class type_object_preview::OrdinarySnapshotVerifier;
    using Mappings=std::map<type_object_preview::EquivalenceHash,type_object_preview::MinimalHash>;
    Mappings mappings_;
    enum class Domain {Complete,Minimal,CompleteScc,MinimalScc};
    enum class QueryDomain {Ordinary,Components,Mixed};
    using Key=std::tuple<Domain,type_object_preview::EquivalenceHash,std::int32_t>;
    // ordinary/SCC/mixed 모두 같은 deadline 경계를 사용한다.
    // candidate는 공개 함수의 지역 응답만 허용한다. 실패 시 부분 결과를
    // 폐기하며 호출자 출력은 변경하지 않는다. clock 확인은 store lock 밖이다.
    Status read_before(const TypeObjectQuery& query,LookupDeadline deadline,QueryDomain domain,
                       OperationBudget& budget,std::vector<ObjectRecord>& candidate) const noexcept {
        auto st=check_deadline(deadline);if(st!=Status::Ok)return st;
        st=read_records(query,domain,budget,candidate);if(st!=Status::Ok)return st;
        return check_deadline(deadline);
    }
    // 동일 mutex 아래 지역 응답을 직접 구성한다. 조회 실패 시 candidate는
    // 부분 채움 상태일 수 있으므로 공개 출력으로 발행하지 않는다.
    Status read_records(const TypeObjectQuery& query,QueryDomain domain,OperationBudget& budget,
                        std::vector<ObjectRecord>& candidate) const noexcept {
        if(query.roots.empty())return Status::InvalidArgument;
        const auto n=query.roots.size();
        if(n>max_query_items_ || n>(std::numeric_limits<std::size_t>::max)()/sizeof(ObjectRecord))
            return Status::LimitExceeded;
        auto st=budget.charge(n,n,n*sizeof(ObjectRecord));if(st!=Status::Ok)return st;
        try{
            const std::lock_guard<std::mutex> lock(mutex_);
            candidate.reserve(n);
            for(const auto& root:query.roots){
                auto key=domain==QueryDomain::Components?component_key(root):ordinary_key(root);
                if(!key && domain==QueryDomain::Mixed)key=component_key(root);
                if(!key)return Status::Unsupported;
                const auto found=records_.find(*key);if(found==records_.end())return Status::NotFound;
                st=budget.charge(1,1,found->second.body.size());if(st!=Status::Ok)return st;
                candidate.push_back({root,found->second.body});
            }
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }
    template<class Range,class Entry>
    Status insert_batch(const Range& records,OperationBudget& budget,Entry entry,
                        const LookupDeadline* deadline=nullptr,Mappings* verified=nullptr) noexcept {
        try{
            const std::lock_guard<std::mutex> lock(mutex_);
            auto capacity=max_records_-records_.size();
            auto bytes=max_bytes_-body_bytes_;
            // 같은 allocator의 별도 map에서 새 node를 완성한다. 실제 장부와
            // 조회 가능한 map은 모든 충돌·한도 검사 및 후보 할당이 끝난 뒤 변경한다.
            std::map<Key,Stored> staged;
            for(const auto& item:records){
                const auto& object=*entry(item);
                auto key=ordinary_key(object.id_);if(!key)key=component_key(object.id_);
                if(!key || object.body_.empty())return Status::InvalidArgument;
                const auto st=budget.charge(object.body_.size(),1,object.body_.size());
                if(st!=Status::Ok)return st;
                const auto present=records_.find(*key);
                const auto pending=staged.find(*key);
                if(present!=records_.end()){
                    if(present->second.body!=object.body_)return Status::InvalidArgument;
                    continue;
                }
                if(pending!=staged.end()){
                    if(pending->second.body!=object.body_)return Status::InvalidArgument;
                    continue;
                }
                if(!capacity || object.body_.size()>bytes)return Status::LimitExceeded;
                staged.emplace(*key,object.body_);
                --capacity;
                bytes-=object.body_.size();
            }
            if(verified){
                for(const auto& pair:*verified){
                    const auto prior=mappings_.find(pair.first);
                    if(prior!=mappings_.end() && prior->second.bytes!=pair.second.bytes)
                        return Status::InvalidArgument;
                    const Key c{Domain::Complete,pair.first,0},m{Domain::Minimal,pair.second.bytes,0};
                    if((!records_.count(c) && !staged.count(c)) ||
                       (!records_.count(m) && !staged.count(m)))return Status::InsufficientInformation;
                }
            }
            if(deadline){
                const auto st=check_deadline(*deadline);
                if(st!=Status::Ok)return st;
            }
            records_.merge(staged);
            if(verified)mappings_.merge(*verified);
            body_bytes_=max_bytes_-bytes;
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

    Status insert_record(const VerifiedLookupObject& verified,const std::optional<Key>& key,
                         OperationBudget& budget) noexcept {
        if(!key || verified.body_.empty()) return Status::InvalidArgument;
        const auto work=budget.charge(1,1,verified.body_.size());
        if(work!=Status::Ok) return work;
        try {
            const std::lock_guard<std::mutex> lock(mutex_);
            const auto existing=records_.find(*key);
            if(existing!=records_.end()) return existing->second.body==verified.body_?Status::Ok:Status::InvalidArgument;
            if(records_.size()>=max_records_ || verified.body_.size()>max_bytes_-body_bytes_)
                return Status::LimitExceeded;
            records_.emplace(*key,verified.body_);
            body_bytes_+=verified.body_.size();
            return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(...) {return Status::Error;}
    }

public:
    Status get_types(const TypeObjectQuery& query,OperationBudget& budget,TypeObjectReply& out) const noexcept {
        TypeObjectReply candidate;
        const auto st=read_records(query,QueryDomain::Ordinary,budget,candidate.objects);
        if(st==Status::Ok)out=std::move(candidate);
        return st;
    }

    Status check_deadline(LookupDeadline deadline) const noexcept {
        if(deadline.incarnation_!=incarnation_) return Status::Precondition;
        std::uint64_t now=0;
        const auto status=current_tick(now);
        if(status!=Status::Ok) return status;
        return now<deadline.at_?Status::Ok:Status::Precondition;
    }

    // Same monotonic clock and rollback check as deadline_after and check_deadline.
    Status current_tick(std::uint64_t& out) const noexcept {
        if(!incarnation_ || !clock_.read_ticks) return Status::Precondition;
        try {
            const std::lock_guard<std::mutex> lock(clock_mutex_);
            const auto tick=clock_.read_ticks(clock_.context.get());
            if(last_tick_ && tick<*last_tick_) return Status::Precondition;
            last_tick_=tick;
            out=tick;
            return Status::Ok;
        } catch(...) {return Status::Error;}
    }
private:
    static std::optional<Key> ordinary_key(const TypeIdentifier& id) noexcept {
        if(const auto* hash=std::get_if<type_object_preview::CompleteHash>(&id.value))
            return Key{Domain::Complete,hash->bytes,0};
        if(const auto* hash=std::get_if<type_object_preview::MinimalHash>(&id.value))
            return Key{Domain::Minimal,hash->bytes,0};
        return std::nullopt;
    }

    static std::optional<Key> component_key(const TypeIdentifier& id) noexcept {
        using namespace type_object_preview;
        if(const auto* c=std::get_if<CompleteComponentMemberId>(&id.value)){
            if(c->index==0 && c->length>=2 && c->component.bytes!=EquivalenceHash{})
                return Key{Domain::CompleteScc,c->component.bytes,c->length};
        }
        if(const auto* m=std::get_if<MinimalComponentMemberId>(&id.value)){
            if(m->index==0 && m->length>=2 && m->component.bytes!=EquivalenceHash{})
                return Key{Domain::MinimalScc,m->component.bytes,m->length};
        }
        return std::nullopt;
    }

    const std::size_t max_records_,max_bytes_,max_query_items_;
    const std::uint64_t incarnation_;
    const LookupClock clock_;
    mutable std::mutex clock_mutex_;
    mutable std::optional<std::uint64_t> last_tick_;
    mutable std::mutex mutex_;
    std::map<Key,Stored> records_;
    std::size_t body_bytes_=0;
};
} // namespace dds::xtypes::detail
