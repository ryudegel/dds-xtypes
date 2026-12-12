#pragma once
// R2 DESIGN ONLY: Verified immutable evidence, SCC atomicity, bounded pagination
#include "TYPEID.hpp"
namespace dds::xtypes::design_r2 {
struct LookupPolicy { std::size_t max_records, max_sessions, max_reply_items, max_retained_bytes, max_pinned_snapshots, max_pending_assemblies; std::uint64_t ttl_ticks; };
struct WireContinuation { Bytes bytes; }; // 1..32 when present; empty wire sequence maps to absent
struct LookupPeer { std::array<std::uint8_t,16> participant_guid; std::uint64_t incarnation; };
struct DependencyQuery { std::vector<TypeIdentifier> roots; std::optional<WireContinuation> continuation; };
struct DependencyPage { std::vector<TypeIdentifierWithSize> ids; std::optional<WireContinuation> continuation; };
struct TypeObjectQuery { std::vector<TypeIdentifier> roots; };
struct IdentifierMapping { TypeIdentifier complete, minimal; };
struct TypeObjectReply { std::vector<ObjectRecord> objects; std::vector<IdentifierMapping> mappings; };
struct AssemblyTicket { std::uint64_t store_incarnation, serial; };
class LookupAdvertisementLease final {
public:
    LookupAdvertisementLease() noexcept = default;
    LookupAdvertisementLease(LookupAdvertisementLease&&) noexcept;
    LookupAdvertisementLease& operator=(LookupAdvertisementLease&&) noexcept;
    ~LookupAdvertisementLease() noexcept;
    explicit operator bool() const noexcept;
private:
    struct State; std::shared_ptr<const State> state_;
    friend class TypeLookupStore;
};
class TypeLookupStore final {
public:
    explicit TypeLookupStore(std::uint64_t store_incarnation, LookupPolicy);
    ~TypeLookupStore() noexcept;
    Status insert(const VerifiedTypeEvidence&, OperationBudget&) noexcept;
    Status find(const TypeIdentifier&, OperationBudget&, VerifiedTypeEvidence&) const noexcept;
    Status find_minimal_for_complete(const TypeIdentifier&, OperationBudget&, TypeIdentifier&) const noexcept;
    Status get_dependencies(const LookupPeer&, const DependencyQuery&, std::uint64_t now, OperationBudget&, DependencyPage&) noexcept;
    Status get_types(const TypeObjectQuery&, OperationBudget&, TypeObjectReply&) const noexcept;
    Status pin_advertisement(const std::vector<TypeIdentifier>&, OperationBudget&, LookupAdvertisementLease&) noexcept;
    Status begin_assembly(const LookupPeer&, const TypeObjectQuery&, std::uint64_t now, OperationBudget&, AssemblyTicket&) noexcept;
    Status stage_reply(AssemblyTicket, const LookupPeer&, const TypeObjectQuery&, const TypeObjectReply&, std::uint64_t now, OperationBudget&) noexcept;
    Status missing(AssemblyTicket, OperationBudget&, std::vector<TypeIdentifier>&) const noexcept;
    Status verify_and_publish(AssemblyTicket, const IdentityPolicy&, std::uint64_t now, OperationBudget&, VerifiedTypeEvidence&) noexcept;
    Status cancel(AssemblyTicket) noexcept;
    Status erase(const TypeIdentifier&, OperationBudget&) noexcept;
private:
    struct State; std::unique_ptr<State> state_;
};
}
