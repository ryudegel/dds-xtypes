# TypeDiscovery — R2.2 current contract declarations

Basis c0b4d1ac88dbc5a455a992d9f733b1f4ea2ef3d2, manifest blob 08cb23ec318539020b475dd6658d2ce630437409. Exact bodies copied; aliases refer existing production types, not new classes. Lexical diagrams [DOT](../diagrams/TypeDiscovery.dot) show declaration/nested structure, not inferred ownership. Explicit logical edges in runtime_modules.dot; detailed lifetime flows separate. No AST/render/compile.

## LOOK — Verified immutable evidence, SCC atomicity, bounded pagination

Direct dependencies: TYPEID; [header](../../../r2/contracts/LOOK.hpp) blob 6e6f3ef695a87e0aa8102e41d04f2a27b5a152ab

```cpp
struct LookupPolicy { CanonicalIdentityProfile profile; std::size_t max_records, max_sessions, max_reply_items, max_retained_bytes, max_pinned_snapshots, max_pending_assemblies; std::uint64_t ttl_ticks; std::size_t max_assemblies_per_peer = 8, max_sessions_per_peer = 8; };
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
    static Status create(std::uint64_t store_incarnation, const LookupPolicy&, OperationBudget&, std::shared_ptr<TypeLookupStore>&) noexcept;
    TypeLookupStore(const TypeLookupStore&) = delete;
    TypeLookupStore& operator=(const TypeLookupStore&) = delete;
    ~TypeLookupStore() noexcept;
    Status insert(const VerifiedTypeEvidence&, OperationBudget&) noexcept;
    // Paired identity is indexed only from verified mapping; decoded reply hints are not proof.
    Status insert_mapping(const VerifiedOrdinaryMapping&, OperationBudget&) noexcept;
    Status usage(LookupUsage&) const noexcept;
    Status find(const TypeIdentifier&, OperationBudget&, VerifiedTypeEvidence&) const noexcept;
    Status find_minimal_for_complete(const TypeIdentifier&, OperationBudget&, TypeIdentifier&) const noexcept;
    Status get_dependencies(const LookupPeer&, const DependencyQuery&, std::uint64_t now, OperationBudget&, DependencyPage&) noexcept;
    Status get_types(const TypeObjectQuery&, OperationBudget&, TypeObjectReply&) const noexcept;
    Status pin_advertisement(const std::vector<TypeIdentifier>&, OperationBudget&, LookupAdvertisementLease&) noexcept;
    Status begin_assembly(const LookupPeer&, const AssemblyRequest&, std::uint64_t now, OperationBudget&, AssemblyTicket&) noexcept;
    Status expect_reply(AssemblyTicket, const LookupPeer&, const AssemblyRequest&, std::uint64_t now, OperationBudget&) noexcept;
    Status stage_reply(AssemblyTicket, const LookupPeer&, const AssemblyRequest&, const TypeObjectReply&, std::uint64_t now, OperationBudget&) noexcept;
    Status progress(AssemblyTicket, std::uint64_t now, OperationBudget&, AssemblyProgress&) const noexcept;
    Status verify_and_publish(AssemblyTicket, const IdentityPolicy&, std::uint64_t now, OperationBudget&, VerifiedTypeEvidence&) noexcept;
    // Bounded mandatory cleanup; no new operation credits, no allocation. Stale/foreign rejects.
    Status cancel(AssemblyTicket) noexcept;
    Status cancel_peer(const LookupPeer&, OperationBudget&) noexcept;
    Status expire(std::uint64_t now, OperationBudget&) noexcept; // caller-driven; no timer/thread
    Status erase(const TypeIdentifier&, OperationBudget&) noexcept;
private:
    TypeLookupStore() noexcept;
    struct State; std::unique_ptr<State> state_;
};
```

## REGISTRY — Participant-scoped registration and pinning

Direct dependencies: LOOK,VIEW,TOBJ_PROJECT; [header](../../../r2/contracts/REGISTRY.hpp) blob 173ad5a58b42a1f981eb00457d362633809549ad

```cpp
struct RegistrationToken { std::uint64_t participant, generation, serial; };
struct RegistryLimits { std::size_t names, tokens, name_bytes, max_retained_bytes; };
struct RegistrationRequest { std::string name; TypeRef native; TypeIdentifier root; VerifiedTypeEvidence evidence; };
struct RegistrationRecord { RegistrationToken token; std::string name; TypeRef native; TypeIdentifier root; VerifiedTypeEvidence evidence; std::optional<VerifiedOrdinaryMapping> paired; };
struct PairedRegistrationRequest { std::string name; TypeRef native; VerifiedOrdinaryMapping mapping; };
class TypeRegistry final {
public:
    // Inject the existing participant evidence store, never create a second hidden store.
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
private:
    TypeRegistry() noexcept;
    struct State; std::unique_ptr<State> state_;
};
```

## MATCH — DDS consistency policy and pending revision check

Direct dependencies: LOOK,COMP_EVIDENCE; [header](../../../r2/contracts/MATCH.hpp) blob 8b6510ad838a5a5fd6bb0acfe97afe33a89549a0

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
struct MatchRequestContext { std::uint64_t request, now, deadline; }; // Core correlates request and drives time
struct PendingMatch { ReaderEndpoint reader; WriterEndpoint writer; std::uint64_t request; std::vector<TypeIdentifier> requested_roots; std::uint64_t deadline; };
struct MatchDecision { Verdict type_verdict; MatchReason reason; bool representation_compatible; std::optional<std::uint16_t> selected_representation; std::optional<PendingMatch> pending; MatchOutcome outcome = MatchOutcome::Indeterminate; };
Status match(const ReaderEndpoint&, const WriterEndpoint&, MatchRequestContext, const TypeLookupStore&, OperationBudget&, MatchDecision&) noexcept;
Status resolve_pending(const PendingMatch&, const ReaderEndpoint&, const WriterEndpoint&, MatchRequestContext, const TypeLookupStore&, OperationBudget&, MatchDecision&) noexcept;
```
