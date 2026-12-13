#pragma once
#include "TypeLookupDto.hpp"
#include <limits>
#include <map>
#include <memory>
#include <mutex>

namespace dds::xtypes::type_object_preview {
template<class Hash,class Object> class OrdinaryWireEvidence;
}

namespace dds::xtypes::detail {

// 응답 DTO에서 직접 만들 수 없는 검증된 ordinary root 본문.
class VerifiedLookupObject final {
private:
    template<class Hash,class Object> friend class type_object_preview::OrdinaryWireEvidence;
    friend class TypeLookupStore;
    VerifiedLookupObject(TypeIdentifier id,std::vector<std::uint8_t> body)
        :id_(std::move(id)),body_(std::move(body)) {}
    TypeIdentifier id_;
    std::vector<std::uint8_t> body_;
};

// 저장소가 소유하는 단조 시계. 콜백은 차단·재진입·할당 없이 tick만 공급한다.
struct LookupClock {
    std::shared_ptr<const void> context;
    std::uint64_t (*read_ticks)(const void*) noexcept=nullptr;
};

class LookupDeadline final {
public:
    LookupDeadline()=default;
private:
    friend class TypeLookupStore;
    LookupDeadline(std::uint64_t incarnation,std::uint64_t at) noexcept:incarnation_(incarnation),at_(at) {}
    std::uint64_t incarnation_=0,at_=0;
};

// 현재 ordinary Complete/Minimal root 본문과 조회만 지원하는 내부 저장소.
class TypeLookupStore final {
public:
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

    Status get_types_before(const TypeObjectQuery& query,LookupDeadline deadline,
                            OperationBudget& budget,TypeObjectReply& out) const noexcept {
        const auto before=check_deadline(deadline);
        if(before!=Status::Ok) return before;
        TypeObjectReply candidate;
        const auto status=get_types(query,budget,candidate);
        if(status!=Status::Ok) return status;
        // 응답 후보를 만드는 동안 만료됐으면 호출자 출력에 발행하지 않는다.
        const auto last=check_deadline(deadline);
        if(last!=Status::Ok) return last;
        out=std::move(candidate);
        return Status::Ok;
    }

    Status insert(const VerifiedLookupObject& verified,OperationBudget& budget) noexcept {
        const auto key=ordinary_key(verified.id_);
        if(!key || verified.body_.empty()) return Status::InvalidArgument;
        const auto work=budget.charge(1,1,verified.body_.size());
        if(work!=Status::Ok) return work;
        try {
            const std::lock_guard<std::mutex> lock(mutex_);
            const auto existing=records_.find(*key);
            if(existing!=records_.end()) return existing->second==verified.body_?Status::Ok:Status::InvalidArgument;
            if(records_.size()>=max_records_ || verified.body_.size()>max_bytes_-body_bytes_)
                return Status::LimitExceeded;
            records_.emplace(*key,verified.body_);
            body_bytes_+=verified.body_.size();
            return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(...) {return Status::Error;}
    }

    Status get_types(const TypeObjectQuery& query,OperationBudget& budget,TypeObjectReply& out) const noexcept {
        const auto checked=validate_ordinary_lookup_roots(query.roots,max_query_items_,budget);
        if(checked!=Status::Ok) return checked;
        try {
            const std::lock_guard<std::mutex> lock(mutex_);
            TypeObjectReply candidate;
            candidate.objects.reserve(query.roots.size());
            for(const auto& root:query.roots) {
                const auto key=ordinary_key(root);
                const auto found=records_.find(*key);
                if(found==records_.end()) return Status::NotFound;
                const auto work=budget.charge(1,1,found->second.size());
                if(work!=Status::Ok) return work;
                candidate.objects.push_back({root,found->second});
            }
            // 한 요청의 모든 본문이 같은 조회 시점에서 준비된 뒤 결과를 바꾼다.
            out=std::move(candidate);
            return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(...) {return Status::Error;}
    }

    Status check_deadline(LookupDeadline deadline) const noexcept {
        if(deadline.incarnation_!=incarnation_) return Status::Precondition;
        std::uint64_t now=0;
        const auto status=current_tick(now);
        if(status!=Status::Ok) return status;
        return now<deadline.at_?Status::Ok:Status::Precondition;
    }

private:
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
    enum class Domain {Complete,Minimal};
    using Key=std::pair<Domain,type_object_preview::EquivalenceHash>;

    static std::optional<Key> ordinary_key(const TypeIdentifier& id) noexcept {
        if(const auto* hash=std::get_if<type_object_preview::CompleteHash>(&id.value))
            return Key{Domain::Complete,hash->bytes};
        if(const auto* hash=std::get_if<type_object_preview::MinimalHash>(&id.value))
            return Key{Domain::Minimal,hash->bytes};
        return std::nullopt;
    }

    const std::size_t max_records_,max_bytes_,max_query_items_;
    const std::uint64_t incarnation_;
    const LookupClock clock_;
    mutable std::mutex clock_mutex_;
    mutable std::optional<std::uint64_t> last_tick_;
    mutable std::mutex mutex_;
    std::map<Key,std::vector<std::uint8_t>> records_;
    std::size_t body_bytes_=0;
};
} // namespace dds::xtypes::detail
