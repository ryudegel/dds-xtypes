# TypeDiscovery — R2.3 final-review candidate
Basis 1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4; exact contract extracts; lexical class inventory not AST, class diagrams indicate declarations and include relationships, not ownership proof. One product, group is compile/test responsibility.

## LOOK

Direct includes: TYPEID

```cpp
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
```

~~~mermaid
classDiagram
namespace LOOK {
 class LOOK_LookupPolicy
 class LOOK_LookupClock
 class LOOK_WireContinuation
 class LOOK_LookupPeer
 class LOOK_DependencyQuery
 class LOOK_DependencyPage
 class LOOK_TypeObjectQuery
 class LOOK_TypeObjectReply
 class LOOK_AssemblyTicket
 class LOOK_LookupRequestId
 class LOOK_AssemblyRequest
 class LOOK_AssemblyProgress
 class LOOK_LookupUsage
 class LOOK_LookupAdvertisementLease
 class LOOK_TypeLookupStore
}
~~~

## REGISTRY

Direct includes: LOOK, VIEW, TOBJ_PROJECT, TYPEID, SUP_COMMON

```cpp
struct RegistrationToken { std::uint64_t participant, generation, serial; };
struct RegistryLimits { std::size_t names, tokens, name_bytes, max_retained_bytes; };
class ParticipantRegistration;
struct RegistrationRequest { std::string name; TypeRef native; TypeIdentifier root; VerifiedTypeEvidence evidence; };
struct RegistrationRecord { RegistrationToken token; std::string name; TypeRef native; TypeIdentifier root; VerifiedTypeEvidence evidence; std::optional<VerifiedOrdinaryMapping> paired; }; // metadata snapshot, not execution authority
struct PairedRegistrationRequest { std::string name; TypeRef native; VerifiedOrdinaryMapping mapping; };
// Internal registration request constructed only by trusted composition after typed/native correspondence.
struct SupportRegistrationRequest { PairedRegistrationRequest metadata; std::shared_ptr<const TypeSupport> execution; };
class EndpointSupportLease final {
public:
    EndpointSupportLease() noexcept = default;
    EndpointSupportLease(EndpointSupportLease&&) noexcept;
    EndpointSupportLease& operator=(EndpointSupportLease&&) noexcept;
    ~EndpointSupportLease() noexcept;
    explicit operator bool() const noexcept;
    std::shared_ptr<const TypeSupport> execution() const noexcept;
private:
    friend class TypeRegistry;
    LookupAdvertisementLease evidence_;
    std::shared_ptr<const TypeSupport> execution_;
};
class TypeRegistry final {
public:
    // Inject the existing participant evidence store, never create a second hidden store.
    // Standalone uses a test participant seam; actual product integration is outside this completion scope.
    // Metadata-only registration never grants execution. It conflicts with an execution-bound name.
    // Same participant/name/same binding identity and verified correspondence is idempotent; conflict rejects atomically.
    static Status create(std::uint64_t participant, std::uint64_t generation, CanonicalIdentityProfile, RegistryLimits, std::shared_ptr<TypeLookupStore>, OperationBudget&, std::shared_ptr<TypeRegistry>&) noexcept;
    TypeRegistry(const TypeRegistry&) = delete;
    TypeRegistry& operator=(const TypeRegistry&) = delete;
    ~TypeRegistry() noexcept;
    // Verify native projection against expected root and evidence internally; caller cannot assert proof.
    Status register_type(std::string_view, const TypeRef&, const TypeIdentifier& root, const VerifiedTypeEvidence&, OperationBudget&, RegistrationToken&) noexcept;
    Status register_batch(const std::vector<RegistrationRequest>&, OperationBudget&, std::vector<RegistrationToken>&) noexcept;
    // Both domains and their dependencies pinned before name publication.
    Status register_paired_batch(const std::vector<PairedRegistrationRequest>&, OperationBudget&, std::vector<RegistrationToken>&) noexcept;
    Status unregister_type(RegistrationToken, OperationBudget&) noexcept;
    Status unregister_batch(const std::vector<RegistrationToken>&, OperationBudget&) noexcept;
    Status find(std::string_view, OperationBudget&, RegistrationRecord&) const noexcept;
    Status find_names(const TypeIdentifier&, OperationBudget&, std::vector<std::string>&) const noexcept;
    // An endpoint obtains a distinct advertisement pin before use; unregistering a name does not revoke it.
    Status pin_endpoint(RegistrationToken, OperationBudget&, LookupAdvertisementLease&) noexcept;
    // Paired advertisement requires verified mapping and a pin for BOTH root closures.
    Status pin_paired_endpoint(RegistrationToken, const VerifiedOrdinaryMapping&, OperationBudget&, LookupAdvertisementLease&) noexcept;
    // Endpoint execution plus both verified root closures; independent of name lifetime.
    Status pin_support_endpoint(RegistrationToken, OperationBudget&, EndpointSupportLease&) noexcept;
private:
    friend class ParticipantRegistration;
    // Only trusted composition may submit an immutable execution copy and its verified metadata.
    // Retain binding identity and execution in the existing name record; no second registry.
    Status register_support_batch(const std::vector<SupportRegistrationRequest>&, OperationBudget&, std::vector<RegistrationToken>&) noexcept;
    TypeRegistry() noexcept;
    struct State; std::unique_ptr<State> state_;
};
```

~~~mermaid
classDiagram
namespace REGISTRY {
 class REGISTRY_RegistrationToken
 class REGISTRY_RegistryLimits
 class REGISTRY_RegistrationRequest
 class REGISTRY_RegistrationRecord
 class REGISTRY_PairedRegistrationRequest
 class REGISTRY_SupportRegistrationRequest
 class REGISTRY_EndpointSupportLease
 class REGISTRY_TypeRegistry
}
~~~

## MATCH

Direct includes: LOOK, COMP_EVIDENCE

```cpp
enum class AdvertisementState { Absent, Advertised, Invalid };
struct EndpointAdvertisement { std::uint64_t participant_incarnation, endpoint, revision; std::string type_name; AdvertisementState state; std::optional<TypeInformation> type_information; };
// DDS DataRepresentationId, NOT an encapsulation identifier.
// verified_encoding is a local supported-profile mapping from DDS composition.
struct WriterRepresentation { std::uint16_t offered; std::optional<Encoding> verified_encoding; };
struct ReaderRepresentation { std::vector<std::uint16_t> accepted; };
enum class TypeConsistencyKind { DisallowCoercion, AllowCoercion };
struct TypeConsistencyPolicy { AssignabilityPolicy assignability; TypeConsistencyKind kind; bool force_validation; std::uint64_t revision; };
struct ReaderEndpoint { EndpointAdvertisement type; ReaderRepresentation representation; TypeConsistencyPolicy policy; };
struct WriterEndpoint { EndpointAdvertisement type; WriterRepresentation representation; };
enum class MatchReason { Equivalent, Assignable, LegacyName, MissingEvidence, InvalidEvidence, InconsistentType, IncompatibleRepresentation, Stale, UnsupportedProfile, Expired };
enum class MatchOutcome { Compatible, Incompatible, PendingEvidence, Indeterminate };
// Deadline belongs to the supplied store clock domain and is bound to its incarnation.
struct MatchRequestContext { std::uint64_t request, store_incarnation, deadline; };
struct PendingMatch { ReaderEndpoint reader; WriterEndpoint writer; std::uint64_t request, store_incarnation; std::vector<TypeIdentifier> requested_roots; std::uint64_t deadline; };
struct MatchDecision { Verdict type_verdict; MatchReason reason; bool representation_compatible; std::optional<std::uint16_t> selected_representation; std::optional<PendingMatch> pending; MatchOutcome outcome = MatchOutcome::Indeterminate; };
Status match(const ReaderEndpoint&, const WriterEndpoint&, MatchRequestContext, const TypeLookupStore&, OperationBudget&, MatchDecision&) noexcept;
// Match decisions are advisory until Core revalidates endpoint revisions and deadline at its own commit.
Status resolve_pending(const PendingMatch&, const ReaderEndpoint&, const WriterEndpoint&, MatchRequestContext, const TypeLookupStore&, OperationBudget&, MatchDecision&) noexcept;
```

~~~mermaid
classDiagram
namespace MATCH {
 class MATCH_AdvertisementState
 class MATCH_EndpointAdvertisement
 class MATCH_WriterRepresentation
 class MATCH_ReaderRepresentation
 class MATCH_TypeConsistencyKind
 class MATCH_TypeConsistencyPolicy
 class MATCH_ReaderEndpoint
 class MATCH_WriterEndpoint
 class MATCH_MatchReason
 class MATCH_MatchOutcome
 class MATCH_MatchRequestContext
 class MATCH_PendingMatch
 class MATCH_MatchDecision
}
~~~

