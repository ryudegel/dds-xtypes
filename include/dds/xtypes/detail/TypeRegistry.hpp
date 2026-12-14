#pragma once

#include "OperationBudget.hpp"
#include "TypeObjectDto.hpp"
#include "TypeRef.hpp"
#include "TypeSupport.hpp"
#include <map>
#include <mutex>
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

// 참가자 내부 이름 등록의 ordinary Complete 부분. 증거 저장소와 endpoint pin은 후속 단계다.
// 이름 바이트는 등록소가 직접 소유한 분량만 세며 immutable arena의 메모리와 별도다.
class DynamicExecutionTypeSupport;
class TypeRegistry final {
public:
    TypeRegistry(std::uint64_t participant,std::uint64_t generation,std::size_t name_limit,
                 std::size_t name_byte_limit) noexcept
        :participant_(participant),generation_(generation),name_limit_(name_limit),name_byte_limit_(name_byte_limit) {}

    Status register_ordinary(std::string_view name,const OrdinaryRegistrationEvidence& evidence,
                             OperationBudget& budget,RegistrationToken& out) noexcept {
        return register_verified(name,evidence,{},budget,out);
    }

    Status pin_execution(RegistrationToken token,OperationBudget& budget,
                         std::shared_ptr<const TypeSupport>& out) const noexcept {
        if(token.participant!=participant_ || token.generation!=generation_) return Status::Precondition;
        const auto work=budget.charge(1,1,0);
        if(work!=Status::Ok) return work;
        try {
            const std::lock_guard<std::mutex> lock(mutex_);
            const auto entry=tokens_.find(token.serial);
            if(entry==tokens_.end()) return Status::NotFound;
            if(!entry->second->second.execution) return Status::Precondition;
            out=entry->second->second.execution;
            return Status::Ok;
        } catch(...) {return Status::Error;}
    }

private:
    friend class DynamicExecutionTypeSupport;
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
                    entry.evidence.root().bytes!=evidence.root().bytes || entry.execution!=execution)
                    return Status::InvalidArgument;
                out=entry.token;
                return Status::Ok;
            }
            if(names_.size()>=name_limit_ || name.size()>name_byte_limit_-name_bytes_ ||
                next_serial_==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
            const RegistrationToken token{participant_,generation_,next_serial_};
            const auto inserted=names_.emplace(std::string(name),Entry{token,evidence,std::move(execution)}).first;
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
            const std::lock_guard<std::mutex> lock(mutex_);
            const auto entry=names_.find(name);
            if(entry==names_.end()) return Status::NotFound;
            out=entry->second.evidence.native();
            return Status::Ok;
        } catch(...) {return Status::Error;}
    }

    Status unregister_type(RegistrationToken token,OperationBudget& budget) noexcept {
        if(token.participant!=participant_ || token.generation!=generation_) return Status::Precondition;
        const auto work=budget.charge(1,1,0);
        if(work!=Status::Ok) return work;
        try {
            const std::lock_guard<std::mutex> lock(mutex_);
            const auto entry=tokens_.find(token.serial);
            if(entry==tokens_.end()) return Status::NotFound;
            const auto name=entry->second;
            name_bytes_-=name->first.size();
            tokens_.erase(entry);
            names_.erase(name);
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
