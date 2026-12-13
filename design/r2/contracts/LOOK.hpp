#pragma once
// R2 DESIGN ONLY: Verified immutable evidence, SCC atomicity, bounded pagination
#include "TYPEID.hpp"
namespace dds::xtypes::design_r2 {
struct LookupPolicy { CanonicalIdentityProfile profile; std::size_t max_records, max_sessions, max_reply_items, max_retained_bytes, max_pinned_snapshots, max_pending_assemblies; std::uint64_t ttl_ticks; std::size_t max_assemblies_per_peer = 8, max_sessions_per_peer = 8; };
// Trusted, owned monotonic clock; fixed origin/unit per store. Callback bounded, noexcept, nonreentrant, no locks or allocation.
// Default production provider may wrap steady_clock; tests can inject a deterministic clock.
struct LookupClock { std::shared_ptr<const void> context; std::uint64_t (*read_ticks)(const void*) noexcept = nullptr; };
struct WireContinuation { Bytes bytes; }; // 1..32 when present; empty wire sequence maps to absent
struct LookupPeer { std::array<std::uint8_t,16> participant_guid; std::uint64_t incarnation; };
struct DependencyQuery { std::vector<TypeIdentifier> roots; std::optional<WireContinuation> continuation; };
struct DependencyPage { std::vector<TypeIdentifierWithSize> ids; std::optional<WireContinuation> continuation; };
struct TypeObjectQuery { std::vector<TypeIdentifier> roots; };
struct TypeObjectReply { std::vector<ObjectRecord> objects; std::vector<IdentifierMapping> mappings; };
struct AssemblyTicket { std::uint64_t store_incarnation, serial; };
struct LookupRequestId { std::uint64_t serial; }; // Core-provided correlation token, never a wire continuation
struct AssemblyRequest { LookupRequestId request; TypeObjectQuery query; }; // one outstanding request per assembly
struct AssemblyProgress { std::vector<TypeIdentifier> missing; bool awaiting_reply; bool ready_to_verify; };
struct LookupUsage { std::size_t records, retained_bytes, pinned_snapshots, sessions, assemblies; }; // store-owned/accounted only; retained_bytes includes concurrent reserved candidate capacity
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
    static Status create(std::uint64_t store_incarnation, const LookupPolicy&, LookupClock, OperationBudget&, std::shared_ptr<TypeLookupStore>&) noexcept;
    // All deadlines use this store's clock domain; a decreasing clock invalidates the operation.
    Status current_tick(std::uint64_t&) const noexcept;
    std::uint64_t incarnation() const noexcept;
    TypeLookupStore(const TypeLookupStore&) = delete;
    TypeLookupStore& operator=(const TypeLookupStore&) = delete;
    ~TypeLookupStore() noexcept;
    Status insert(const VerifiedTypeEvidence&, OperationBudget&) noexcept;
    // Paired identity is indexed only from verified mapping; decoded reply hints are not proof.
    Status insert_mapping(const VerifiedOrdinaryMapping&, OperationBudget&) noexcept;
    Status usage(LookupUsage&) const noexcept;
    Status find(const TypeIdentifier&, OperationBudget&, VerifiedTypeEvidence&) const noexcept;
    Status find_minimal_for_complete(const TypeIdentifier&, OperationBudget&, TypeIdentifier&) const noexcept;
    Status get_dependencies(const LookupPeer&, const DependencyQuery&, OperationBudget&, DependencyPage&) noexcept;
    Status get_types(const TypeObjectQuery&, OperationBudget&, TypeObjectReply&) const noexcept;
    Status pin_advertisement(const std::vector<TypeIdentifier>&, OperationBudget&, LookupAdvertisementLease&) noexcept;
    Status begin_assembly(const LookupPeer&, const AssemblyRequest&, OperationBudget&, AssemblyTicket&) noexcept;
    Status expect_reply(AssemblyTicket, const LookupPeer&, const AssemblyRequest&, OperationBudget&) noexcept;
    Status stage_reply(AssemblyTicket, const LookupPeer&, const AssemblyRequest&, const TypeObjectReply&, OperationBudget&) noexcept;
    Status progress(AssemblyTicket, OperationBudget&, AssemblyProgress&) const noexcept;
    // Resample trusted clock at locked publication; reject now >= deadline, stale revision, peer/request/ticket mismatch.
    // Checked deadline addition; overflow invalid. No caller-supplied now and no dependency on sweep.
    Status verify_and_publish(AssemblyTicket, const IdentityPolicy&, OperationBudget&, VerifiedTypeEvidence&) noexcept;
    // Bounded mandatory cleanup; no new operation credits, no allocation. Stale/foreign rejects.
    Status cancel(AssemblyTicket) noexcept;
    Status cancel_peer(const LookupPeer&, OperationBudget&) noexcept;
    Status expire(OperationBudget&) noexcept; // caller-driven; no timer/thread
    Status erase(const TypeIdentifier&, OperationBudget&) noexcept;
private:
    TypeLookupStore() noexcept;
    struct State; std::unique_ptr<State> state_;
};
}
