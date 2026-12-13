# TypeDiscovery — current class and interface design

기준 `1eaf3d2a62c90a266e13f57cf403e81594e6b32e`. 계약 원본 [CONTRACTS.md](../../../../r2/CONTRACTS.md), existing source [TypeDiscovery.tsv](../source/TypeDiscovery.tsv). 설계 선언과 실제 source ledger는 별도. 기존 source record가 없는 책임도 미구현/보강으로 유지. [전체 모듈 클래스 관계 DOT](../diagrams/TypeDiscovery.dot), [관계 인덱스](../CLASS_RELATIONS.tsv). 

## LOOK

Verified immutable evidence, SCC atomicity, bounded pagination. Direct dependencies: TYPEID. Design disposition: `NEW_CONTRACT`.

- 기존 재사용 근거: Verified TypeObject/evidence algorithms only
- 잔여 구현 계약: Bounded store, multi-root pagination/assembly and leases; reuse actual DDS Core if equivalent
- 검토 차단: S05/S09/S12
- [계약 헤더](../../../../r2/contracts/LOOK.hpp), blob `81e5613d44a32f53cf7f368eed3826d1f20798d7` (manifest body match).

```mermaid
classDiagram
  class C267["LookupPolicy"]
  class C267 {
    <<struct>>
  }
  class C268["WireContinuation"]
  class C268 {
    <<struct>>
  }
  class C269["LookupPeer"]
  class C269 {
    <<struct>>
  }
  class C270["DependencyQuery"]
  class C270 {
    <<struct>>
  }
  class C271["DependencyPage"]
  class C271 {
    <<struct>>
  }
  class C272["TypeObjectQuery"]
  class C272 {
    <<struct>>
  }
  class C273["TypeObjectReply"]
  class C273 {
    <<struct>>
  }
  class C274["AssemblyTicket"]
  class C274 {
    <<struct>>
  }
  class C275["LookupRequestId"]
  class C275 {
    <<struct>>
  }
  class C276["AssemblyRequest"]
  class C276 {
    <<struct>>
  }
  class C277["AssemblyProgress"]
  class C277 {
    <<struct>>
  }
  class C278["LookupUsage"]
  class C278 {
    <<struct>>
  }
  class C279["LookupAdvertisementLease"]
  class C279 {
    <<design>>
  }
  class C280["TypeLookupStore"]
  class C280 {
    <<design>>
  }

```

### Exact contract declarations (design only)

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
    explicit TypeLookupStore(std::uint64_t store_incarnation, LookupPolicy);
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
    Status missing(AssemblyTicket, OperationBudget&, std::vector<TypeIdentifier>&) const noexcept; // legacy introspection; not authority to issue a request
    Status verify_and_publish(AssemblyTicket, const IdentityPolicy&, std::uint64_t now, OperationBudget&, VerifiedTypeEvidence&) noexcept;
    Status cancel(AssemblyTicket) noexcept;
    Status cancel_peer(const LookupPeer&, OperationBudget&) noexcept;
    Status expire(std::uint64_t now, OperationBudget&) noexcept; // caller-driven; no timer/thread
    Status erase(const TypeIdentifier&, OperationBudget&) noexcept;
private:
    struct State; std::unique_ptr<State> state_;
};
```

## REGISTRY

Participant-scoped registration and pinning. Direct dependencies: LOOK, VIEW, TOBJ_PROJECT. Design disposition: `NEW_CONTRACT`.

- 기존 재사용 근거: No confirmed equivalent native runtime in repository
- 잔여 구현 계약: Name/token/paired pins; existing DDS Core registration seam to inspect
- 검토 차단: A05/A07/S05
- [계약 헤더](../../../../r2/contracts/REGISTRY.hpp), blob `a55d12e75b7396685b5f1f645aa6e6485fd51102` (manifest body match).

```mermaid
classDiagram
  class C281["RegistrationToken"]
  class C281 {
    <<struct>>
  }
  class C282["RegistryLimits"]
  class C282 {
    <<struct>>
  }
  class C283["RegistrationRequest"]
  class C283 {
    <<struct>>
  }
  class C284["RegistrationRecord"]
  class C284 {
    <<struct>>
  }
  class C285["PairedRegistrationRequest"]
  class C285 {
    <<struct>>
  }
  class C286["TypeRegistry"]
  class C286 {
    <<design>>
  }

```

### Exact contract declarations (design only)

```cpp
struct RegistrationToken { std::uint64_t participant, generation, serial; };
struct RegistryLimits { std::size_t names, tokens, name_bytes; };
struct RegistrationRequest { std::string name; TypeRef native; TypeIdentifier root; VerifiedTypeEvidence evidence; };
struct RegistrationRecord { RegistrationToken token; std::string name; TypeRef native; TypeIdentifier root; VerifiedTypeEvidence evidence; std::optional<VerifiedOrdinaryMapping> paired; };
struct PairedRegistrationRequest { std::string name; TypeRef native; VerifiedOrdinaryMapping mapping; };
class TypeRegistry final {
public:
    // Inject the existing participant evidence store, never create a second hidden store.
    explicit TypeRegistry(std::uint64_t participant, std::uint64_t generation, CanonicalIdentityProfile, RegistryLimits, std::shared_ptr<TypeLookupStore>);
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
    struct State; std::unique_ptr<State> state_;
};
```

## MATCH

DDS consistency policy and pending revision check. Direct dependencies: LOOK, COMP_EVIDENCE. Design disposition: `NEW_CONTRACT`.

- 기존 재사용 근거: Existing Minimal assignability and identity helpers
- 잔여 구현 계약: Reader policy and representation matching, pending evidence/revision
- 검토 차단: S13
- [계약 헤더](../../../../r2/contracts/MATCH.hpp), blob `8b6510ad838a5a5fd6bb0acfe97afe33a89549a0` (manifest body match).

```mermaid
classDiagram
  class C298["AdvertisementState"]
  class C298 {
    <<enumeration>>
  }
  class C299["EndpointAdvertisement"]
  class C299 {
    <<struct>>
  }
  class C300["WriterRepresentation"]
  class C300 {
    <<struct>>
  }
  class C301["ReaderRepresentation"]
  class C301 {
    <<struct>>
  }
  class C302["TypeConsistencyKind"]
  class C302 {
    <<enumeration>>
  }
  class C303["TypeConsistencyPolicy"]
  class C303 {
    <<struct>>
  }
  class C304["ReaderEndpoint"]
  class C304 {
    <<struct>>
  }
  class C305["WriterEndpoint"]
  class C305 {
    <<struct>>
  }
  class C306["MatchReason"]
  class C306 {
    <<enumeration>>
  }
  class C307["MatchOutcome"]
  class C307 {
    <<enumeration>>
  }
  class C308["MatchRequestContext"]
  class C308 {
    <<struct>>
  }
  class C309["PendingMatch"]
  class C309 {
    <<struct>>
  }
  class C310["MatchDecision"]
  class C310 {
    <<struct>>
  }

```

### Exact contract declarations (design only)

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

## Boundary links

34 cross-group declaration-reference links (lexical candidates except explicit bases/nesting); full rows and ambiguous names in global tables. No claim of C++ semantic resolution, ownership or build success. Existing source method descriptions remain in I01 ledger; declarations in this document are exact contract text, not implemented code.
