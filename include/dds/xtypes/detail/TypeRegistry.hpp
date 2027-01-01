// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include "OperationBudget.hpp"
#include "TypeObjectDto.hpp"
#include "TypeRef.hpp"
#include "TypeSupport.hpp"
#include <map>
#include <mutex>
#include <optional>
#include <string>

namespace dds::xtypes::type_object_preview {class OrdinaryCompleteRegistration;}

namespace dds::xtypes::detail {

// 일반 Complete import와 root identity를 같은 성공 경로에서 얻은 등록 증거.
class OrdinaryRegistrationEvidence final {
public:
    const TypeRef& native() const noexcept {return native_;}
    type_object_preview::CompleteHash root() const noexcept {return root_;}
    std::optional<type_object_preview::MinimalHash> paired_minimal() const noexcept {return paired_minimal_;}
private:
    friend class type_object_preview::OrdinaryCompleteRegistration;
    OrdinaryRegistrationEvidence(TypeRef native,type_object_preview::CompleteHash root,
            std::optional<type_object_preview::MinimalHash> paired_minimal={}) noexcept
        :native_(std::move(native)),root_(root),paired_minimal_(paired_minimal) {}
    TypeRef native_;
    type_object_preview::CompleteHash root_;
    std::optional<type_object_preview::MinimalHash> paired_minimal_;
};

struct RegistrationToken {
    std::uint64_t participant;
    std::uint64_t generation;
    std::uint64_t serial;
};

// 메타데이터 snapshot에는 실행 권한을 포함하지 않는다. 등록 해제 후에도 TypeRef를 pin한다.
struct RegistrationRecord {
    RegistrationToken token;
    std::string name;
    OrdinaryRegistrationEvidence evidence;
};

struct RegistrationRequest {std::string name;OrdinaryRegistrationEvidence evidence;};
struct EndpointSupportLease {
    explicit operator bool() const noexcept {return bool(registration.token.serial);}
    RegistrationRecord registration;
    std::shared_ptr<const TypeSupport> execution;
};
// 이름 바이트는 등록소가 직접 소유한 분량만 세며 immutable arena의 메모리와 별도다.
class DynamicTypeSupport;
class TypeRegistry final {
public:
    static Status create(std::uint64_t participant,std::uint64_t generation,std::size_t names,
                         std::size_t bytes,OperationBudget& budget,std::shared_ptr<TypeRegistry>& out) noexcept {
        if(!participant || !generation || !names || !bytes)return Status::InvalidArgument;
        const auto st=budget.charge(1,1,sizeof(TypeRegistry));if(st!=Status::Ok)return st;
        try{
            auto next=std::make_shared<TypeRegistry>(participant,generation,names,bytes);
            out.swap(next);
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(...){return Status::Error;}
    }
    ~TypeRegistry() noexcept=default;
    TypeRegistry(const TypeRegistry&)=delete;
    TypeRegistry& operator=(const TypeRegistry&)=delete;
    TypeRegistry(std::uint64_t participant,std::uint64_t generation,std::size_t name_limit,
                 std::size_t name_byte_limit) noexcept
        :participant_(participant),generation_(generation),name_limit_(name_limit),name_byte_limit_(name_byte_limit) {}

    Status register_ordinary(std::string_view name,const OrdinaryRegistrationEvidence& evidence,
                             OperationBudget& budget,RegistrationToken& out) noexcept {
        return register_verified(name,evidence,{},budget,out);
    }

    Status register_batch(const std::vector<RegistrationRequest>& requests,OperationBudget& budget,
                          std::vector<RegistrationToken>& out) noexcept {
        return register_verified_batch(requests,nullptr,false,budget,out);
    }

    Status register_paired_batch(const std::vector<RegistrationRequest>& requests,OperationBudget& budget,
                                 std::vector<RegistrationToken>& out) noexcept {
        return register_verified_batch(requests,nullptr,true,budget,out);
    }

private:
    // Only DynamicTypeSupport can supply executable handles. All allocation and
    // validation precedes publication of either index.
    Status register_verified_batch(const std::vector<RegistrationRequest>& requests,
            const std::vector<std::shared_ptr<const TypeSupport>>* frozen,bool paired,
            OperationBudget& budget,std::vector<RegistrationToken>& out) noexcept {
        if(requests.empty() || (frozen && frozen->size()!=requests.size()))return Status::InvalidArgument;
        try{
            std::vector<RegistrationToken> result;
            if(requests.size()>result.max_size())return Status::LimitExceeded;
            auto st=budget.charge(requests.size(),requests.size(),requests.size()*sizeof(RegistrationToken));
            if(st!=Status::Ok)return st;
            result.reserve(requests.size());
            Names staged;
            std::map<std::uint64_t,Names::iterator> tokens;
            const std::lock_guard<std::mutex> lock(mutex_);
            auto serial=next_serial_;
            auto total=name_bytes_;
            for(const auto& item:requests){
                if(paired && !item.evidence.paired_minimal())return Status::Precondition;
                const auto execution=frozen?(*frozen)[result.size()]:std::shared_ptr<const TypeSupport>{};
                const auto& name=item.name;
                st=budget.charge(name.size(),1,name.size()+sizeof(Entry));if(st!=Status::Ok)return st;
                if(name.empty() || !item.evidence.native() || !valid_utf8_no_nul(name))return Status::InvalidArgument;
                const auto current=names_.find(name);
                if(current!=names_.end()){
                    const auto& prior=current->second;
                    if(!same_execution(prior.execution,execution) || !prior.evidence.native().same_snapshot(item.evidence.native()) ||
                       prior.evidence.root().bytes!=item.evidence.root().bytes ||
                       !same_paired_evidence(prior.evidence,item.evidence))return Status::InvalidArgument;
                    result.push_back(prior.token);continue;
                }
                if(staged.count(name))return Status::InvalidArgument;
                if(staged.size()>=name_limit_-names_.size() || name.size()>name_byte_limit_-total ||
                   serial==(std::numeric_limits<std::uint64_t>::max)())return Status::LimitExceeded;
                RegistrationToken token{participant_,generation_,serial++};
                const auto node=staged.emplace(name,Entry{token,item.evidence,execution}).first;
                tokens.emplace(token.serial,node);
                total+=name.size();result.push_back(token);
            }
            names_.merge(staged);tokens_.merge(tokens);
            name_bytes_=total;next_serial_=serial;out.swap(result);return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

public:
    Status unregister_batch(const std::vector<RegistrationToken>& batch,OperationBudget& budget) noexcept {
        if(batch.empty())return Status::InvalidArgument;
        try{
            std::vector<Names::node_type> retired;
            if(batch.size()>retired.max_size())return Status::LimitExceeded;
            auto st=budget.charge(batch.size(),batch.size(),batch.size()*sizeof(Names::node_type));
            if(st!=Status::Ok)return st;
            retired.reserve(batch.size());
            const std::lock_guard<std::mutex> lock(mutex_);
            for(std::size_t i=0;i<batch.size();++i){
                const auto t=batch[i];
                if(t.participant!=participant_ || t.generation!=generation_)return Status::Precondition;
                if(!tokens_.count(t.serial))return Status::NotFound;
                st=budget.charge(i,0,0);if(st!=Status::Ok)return st;
                for(std::size_t j=0;j<i;++j)if(t.serial==batch[j].serial)return Status::InvalidArgument;
            }
            for(const auto t:batch){
                const auto pos=tokens_.find(t.serial);
                name_bytes_-=pos->second->first.size();
                retired.push_back(names_.extract(pos->second));tokens_.erase(pos);
            }
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(...){return Status::Error;}
    }

    Status pin_endpoint(RegistrationToken token,OperationBudget& budget,
                        std::optional<EndpointSupportLease>& out) const noexcept {
        if(token.participant!=participant_ || token.generation!=generation_)return Status::Precondition;
        try{
            std::optional<EndpointSupportLease> next;
            {
                const std::lock_guard<std::mutex> lock(mutex_);
                const auto found=tokens_.find(token.serial);if(found==tokens_.end())return Status::NotFound;
                const auto& entry=*found->second;
                const auto st=budget.charge(1,1,entry.first.size()+sizeof(EndpointSupportLease));
                if(st!=Status::Ok)return st;
                next.emplace(EndpointSupportLease{{token,entry.first,entry.second.evidence},entry.second.execution});
            }
            out=std::move(next);return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(...){return Status::Error;}
    }

    Status pin_support_endpoint(RegistrationToken token,OperationBudget& budget,
                                std::optional<EndpointSupportLease>& out) const noexcept {
        std::optional<EndpointSupportLease> next;
        const auto st=pin_endpoint(token,budget,next);
        if(st!=Status::Ok)return st;
        if(!next->execution)return Status::Precondition;
        out=std::move(next);
        return Status::Ok;
    }

    Status find_names(type_object_preview::CompleteHash root,OperationBudget& budget,
                      std::vector<std::string>& out) const noexcept {
        try{
            std::vector<std::string> next;
            const std::lock_guard<std::mutex> lock(mutex_);
            for(const auto& item:names_){
                auto st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
                if(item.second.evidence.root().bytes!=root.bytes)continue;
                st=budget.charge(1,1,item.first.size()+sizeof(std::string));if(st!=Status::Ok)return st;
                next.push_back(item.first);
            }
            if(next.empty())return Status::NotFound;
            out.swap(next);return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(...){return Status::Error;}
    }

    Status pin_execution(RegistrationToken token,OperationBudget& budget,
                         std::shared_ptr<const TypeSupport>& out) const noexcept {
        if(token.participant!=participant_ || token.generation!=generation_) return Status::Precondition;
        const auto work=budget.charge(1,1,0);
        if(work!=Status::Ok) return work;
        try {
            std::shared_ptr<const TypeSupport> candidate;
            {
                const std::lock_guard<std::mutex> lock(mutex_);
                const auto entry=tokens_.find(token.serial);
                if(entry==tokens_.end()) return Status::NotFound;
                if(!entry->second->second.execution) return Status::Precondition;
                candidate=entry->second->second.execution;
            }
            // caller가 보유한 이전 실행/사용자 deleter를 registry lock 밖에서 해제한다.
            out=std::move(candidate);
            return Status::Ok;
        } catch(...) {return Status::Error;}
    }

private:
    friend class DynamicTypeSupport;
    friend class ParticipantRegistration;
    static bool same_paired_evidence(const OrdinaryRegistrationEvidence& a,
                                     const OrdinaryRegistrationEvidence& b) noexcept {
        const auto left=a.paired_minimal(),right=b.paired_minimal();
        return bool(left)==bool(right) && (!left || left->bytes==right->bytes);
    }
    static bool same_execution(const std::shared_ptr<const TypeSupport>& a,
                               const std::shared_ptr<const TypeSupport>& b) noexcept {
        if(!a || !b)return !a && !b;
        return TypeSupport::owner_matches(a->binding_identity(),b->binding_identity());
    }
    Status register_verified(std::string_view name,const OrdinaryRegistrationEvidence& evidence,
            std::shared_ptr<const TypeSupport> execution,OperationBudget& budget,RegistrationToken& out) noexcept {
        if(name.empty() || !evidence.native()) return Status::InvalidArgument;
        const auto work=budget.charge(1,1,name.size());
        if(work!=Status::Ok) return work;
        if(!valid_utf8_no_nul(name)) return Status::InvalidArgument;
        try {
            const std::lock_guard<std::mutex> lock(mutex_);
            const auto existing=names_.find(name);
            if(existing!=names_.end()) {
                const auto& entry=existing->second;
                if(!entry.evidence.native().same_snapshot(evidence.native()) ||
                    entry.evidence.root().bytes!=evidence.root().bytes ||
                    !same_paired_evidence(entry.evidence,evidence) || !same_execution(entry.execution,execution))
                    return Status::InvalidArgument;
                out=entry.token;
                return Status::Ok;
            }
            if(names_.size()>=name_limit_ || name.size()>name_byte_limit_-name_bytes_ ||
                next_serial_==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
            const RegistrationToken token{participant_,generation_,next_serial_};
            // map 삽입/rollback이 lock 안에서 실패해도 함수 인자의 owner pin은
            // lock 해제 뒤까지 살아 있다. 등록당 shared_ptr copy 한 번을 허용한다.
            const auto inserted=names_.emplace(std::string(name),Entry{token,evidence,execution}).first;
            try {tokens_.emplace(token.serial,inserted);}
            catch(...) {names_.erase(inserted);throw;}
            name_bytes_+=name.size();
            ++next_serial_;
            out=token;
            return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(...) {return Status::Error;}
    }

public:
    Status find(std::string_view name,OperationBudget& budget,TypeRef& out) const noexcept {
        const auto work=budget.charge(1,1,name.size());
        if(work!=Status::Ok) return work;
        try {
            TypeRef candidate;
            {
                const std::lock_guard<std::mutex> lock(mutex_);
                const auto entry=names_.find(name);
                if(entry==names_.end()) return Status::NotFound;
                candidate=entry->second.evidence.native();
            }
            out=std::move(candidate);
            return Status::Ok;
        } catch(...) {return Status::Error;}
    }

    // 조회는 등록소의 실행 객체와 분리된 metadata snapshot만 발행한다.
    Status find_record(std::string_view name,OperationBudget& budget,
                       std::optional<RegistrationRecord>& out) const noexcept {
        const auto work=budget.charge(1,1,name.size());
        if(work!=Status::Ok)return work;
        try {
            std::optional<RegistrationRecord> candidate;
            {
                const std::lock_guard<std::mutex> lock(mutex_);
                const auto entry=names_.find(name);
                if(entry==names_.end())return Status::NotFound;
                candidate.emplace(RegistrationRecord{entry->second.token,entry->first,entry->second.evidence});
            }
            out=std::move(candidate);
            return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(...) {return Status::Error;}
    }

    Status unregister_type(RegistrationToken token,OperationBudget& budget) noexcept {
        if(token.participant!=participant_ || token.generation!=generation_) return Status::Precondition;
        const auto work=budget.charge(1,1,0);
        if(work!=Status::Ok) return work;
        try {
            // lock보다 먼저 선언하여 registry mutex 해제 후 실행/증거의 마지막 owner를 파괴한다.
            Names::node_type retired;
            const std::lock_guard<std::mutex> lock(mutex_);
            const auto entry=tokens_.find(token.serial);
            if(entry==tokens_.end()) return Status::NotFound;
            const auto name=entry->second;
            name_bytes_-=name->first.size();
            tokens_.erase(entry);
            retired=names_.extract(name);
            return Status::Ok;
        } catch(...) {return Status::Error;}
    }
private:
    struct Entry {
        RegistrationToken token;
        OrdinaryRegistrationEvidence evidence;
        std::shared_ptr<const TypeSupport> execution;
    };
    using Names=std::map<std::string,Entry,std::less<>>;
    const std::uint64_t participant_,generation_;
    const std::size_t name_limit_,name_byte_limit_;
    mutable std::mutex mutex_;
    Names names_;
    std::map<std::uint64_t,Names::iterator> tokens_;
    std::size_t name_bytes_=0;
    std::uint64_t next_serial_=1;
};
} // namespace dds::xtypes::detail
