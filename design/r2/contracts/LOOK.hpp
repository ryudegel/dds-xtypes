#pragma once
// R2 DESIGN ONLY: Verified immutable evidence, SCC atomicity, bounded pagination
#include "TYPEID.hpp"
namespace dds::xtypes::design_r2 {
struct LookupPolicy { std::size_t max_records, max_sessions, max_reply_items, max_retained_bytes, max_pinned_snapshots; std::uint64_t ttl_ticks; };
struct ContinuationToken { std::uint64_t store_incarnation, snapshot, session, cursor, expiry; };
struct DependencyRequest { TypeIdentifier root; std::optional<ContinuationToken> continuation; };
struct DependencyReply { std::vector<TypeIdentifierWithSize> ids; std::optional<ContinuationToken> continuation; };
class TypeLookupStore final {
public:
    explicit TypeLookupStore(std::uint64_t store_incarnation, LookupPolicy);
    ~TypeLookupStore() noexcept;
    Status insert(const VerifiedTypeEvidence&, OperationBudget&) noexcept;
    Status find(const TypeIdentifier&, OperationBudget&, VerifiedTypeEvidence&) const noexcept;
    Status find_minimal_for_complete(const TypeIdentifier&, OperationBudget&, TypeIdentifier&) const noexcept;
    Status get_dependencies(const DependencyRequest&, std::uint64_t now, OperationBudget&, DependencyReply&) noexcept;
    Status erase(const TypeIdentifier&, OperationBudget&) noexcept;
private:
    struct State; std::unique_ptr<State> state_;
};
}
