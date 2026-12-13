#pragma once
#include "TypeLookupDto.hpp"
#include <map>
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

// 현재 ordinary Complete/Minimal root 본문과 조회만 지원하는 내부 저장소.
class TypeLookupStore final {
public:
    TypeLookupStore(std::size_t max_records,std::size_t max_bytes,std::size_t max_query_items) noexcept
        :max_records_(max_records),max_bytes_(max_bytes),max_query_items_(max_query_items) {}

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

private:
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
    mutable std::mutex mutex_;
    std::map<Key,std::vector<std::uint8_t>> records_;
    std::size_t body_bytes_=0;
};
} // namespace dds::xtypes::detail
