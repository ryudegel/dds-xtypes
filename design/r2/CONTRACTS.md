# XTypes R2 target contract manifest (review candidate, not production)
Baseline: 8ba382ce139f1b791b26e330bd7e0680174f4572; Core: f9363e7a68124da5746da2ca1a2cc6383116c353.
Declarations only. Module IDs are logical boundaries, not DLLs. Existing production classes are reused; no parallel semantic model. Cross-module functions use one OperationBudget. Public PSM exact signatures and normative discrepancies remain open. No implementation until D1 approval and independent design re-review.

## COMMON | - | Shared value types, profile and budget; no model dependency
```cpp
using MemberId = std::uint32_t;
using Bytes = std::vector<std::uint8_t>;
using KeyHash = std::array<std::uint8_t,16>; // relocate existing alias; not new hash algorithm
struct ByteView { const std::uint8_t* data; std::size_t size; };
struct MutableByteView { std::uint8_t* data; std::size_t size; };
enum class [[nodiscard]] Status { Ok, InvalidArgument, NotFound, Precondition, Unsupported, BudgetExceeded, LimitExceeded, NoMemory, Malformed, InsufficientInformation, Error };
struct Limits { std::size_t steps, items, depth, bytes; };
struct Binary128 { std::array<std::uint8_t,16> bits; };
using ScalarValue = std::variant<bool,std::int64_t,std::uint64_t,float,double,Binary128,char,char16_t,std::string,std::u16string>;
struct ErrorContext { Status code; std::size_t offset; std::vector<MemberId> path; };
class OperationBudget final {
public:
    explicit OperationBudget(Limits) noexcept;
    OperationBudget(const OperationBudget&) = delete;
    OperationBudget& operator=(const OperationBudget&) = delete;
    Status charge(std::size_t steps, std::size_t items, std::size_t bytes) noexcept;
    Status enter() noexcept;
    void leave() noexcept;
    Limits remaining() const noexcept;
private:
    Limits remaining_;
};
enum class Encoding { Xcdr1, Xcdr2 };
enum class Endian { Little, Big };
enum class Framing { BarePayload, RtpsEncapsulation };
enum class MapProfile { NotApplicable, PrintedV13, Counted };
enum class HeaderEdition { XTypes13, RtpsEditionProfile };
enum class SampleProjection { FullSample, KeyHolder, KeyErased };
struct SampleProfile { Encoding encoding; Endian endian; Framing framing; MapProfile map; HeaderEdition edition; SampleProjection projection; bool legacy_padded_length; };
struct DecodePolicy { std::uint32_t allowed_representations; HeaderEdition edition; MapProfile map; bool allow_legacy_padded_length; bool strict_options; };
class ValidatedProfile final {
public:
    ValidatedProfile() noexcept = default;
    static Status validate(SampleProfile, ValidatedProfile&) noexcept;
    explicit operator bool() const noexcept;
    SampleProfile value() const noexcept;
private:
    std::optional<SampleProfile> profile_;
};
enum class SizeKind { Finite, Unbounded, Unknown };
struct SizeBound { SizeKind kind; std::size_t bytes; };
enum class FailureGuarantee { Strong, Basic };
```
## CDR | - | External pinned engine, not implemented here
```cpp
// External CdrBuffer, CdrSizeCalculator, ValueCodec, AggregateCodec, CollectionCodec, Xcdr1Codec, Xcdr2Codec, Encapsulation.
```
## FND_GRAPH | COMMON | Existing graph and SCC algorithms; no parser or storage
```cpp
using detail::TypeGraph; using detail::TypeGraphBuilder;
```
## MDL | FND_GRAPH,COMMON | Existing immutable arena and declaration metadata
```cpp
using detail::TypeArena; using detail::DeclarationMetadata;
```
## VIEW | MDL | Existing read-only type handles; sample indices belong to DAT
```cpp
using detail::TypeRef; using detail::TypeView; using detail::MemberView;
using detail::Kind; using detail::NodeId;
```
## BLD_CORE | VIEW,MDL | Existing transactional type construction and publication
```cpp
using detail::TypeArenaBuilder; using detail::TypeGraphDraft; using detail::TypeBuilderCore;
Status publish_draft(detail::TypeGraphDraft&, OperationBudget&, std::vector<TypeRef>&) noexcept;
```
## BLD_SCOPE | BLD_CORE | Existing namespace, declarations, source-site metadata
```cpp
using detail::ScopeRegistry;
```
## DAT | VIEW,COMMON | Sample ownership, layout, selector, loan and mutation
```cpp
struct LayoutAddress { std::uint32_t node; std::uint32_t slot; };
struct ValueAddress { std::uint64_t storage_id; std::uint32_t node; std::uint32_t slot; std::uint64_t epoch; };
struct MemberSelector { MemberId id; };
struct IndexSelector { std::uint64_t index; };
struct MapKey { Kind kind; ScalarValue value; }; // typed equality; exact allowed kinds open
using SelectorStep = std::variant<MemberSelector,IndexSelector,MapKey>;
struct ValueSelector { std::vector<SelectorStep> path; };
struct ValueInput { Kind kind; ScalarValue scalar; };
struct InitialValue { ValueSelector selector; ValueInput value; };
using InitialValues = std::vector<InitialValue>;
struct BulkRequest { std::uint64_t start; std::size_t count; Kind kind; };
struct BulkResult { std::size_t needed, actual; };
enum class MutationKind { Write, Insert, Resize, Erase, SelectUnion, Clear, ClearAll, ClearNonKey, Replace };
enum class ClearMode { Value, All, NonKey };
struct LoanToken { std::uint64_t storage_id, view_id, parent_view_id, serial; };
struct LayoutSlot { MemberId member; std::uint32_t declaration_index, slot, child; bool optional, key; };
struct BitfieldSlot { MemberId member; std::uint32_t offset, width; Kind holder; };
struct LayoutNode { Kind kind; std::vector<LayoutSlot> slots; std::vector<BitfieldSlot> bitfields; std::vector<std::uint32_t> dimensions; std::uint64_t bound; };
class ValueLayout final {
public:
    static Status compile(const TypeRef&, OperationBudget&, ValueLayout&) noexcept;
    Status resolve_declared(MemberId, LayoutAddress&) const noexcept;
    TypeRef model_type() const noexcept;
    explicit operator bool() const noexcept;
private:
    struct State; std::shared_ptr<const State> state_;
};
class NativeData;
class ConstBoundAccess;
class StagedWrite;
class LoanLease final {
public:
    LoanLease() noexcept = default;
    LoanLease(LoanLease&&) noexcept;
    LoanLease& operator=(LoanLease&&) noexcept;
    ~LoanLease() noexcept;
    LoanLease(const LoanLease&) = delete;
    LoanLease& operator=(const LoanLease&) = delete;
    Status read(const ValueSelector&, ValueInput&, OperationBudget&) const noexcept;
    Status write(const ValueSelector&, const ValueInput&, OperationBudget&) noexcept;
    Status loan(const ValueSelector&, LoanLease&, OperationBudget&) noexcept;
    Status return_loan(LoanLease&) noexcept;
private:
    friend class NativeData;
    friend class ConstBoundAccess;
    friend class StagedWrite;
    struct StorageState; std::shared_ptr<StorageState> pin_;
    ValueAddress address_{}; LoanToken token_{};
};
class NativeData final {
public:
    NativeData() noexcept = default;
    NativeData(NativeData&&) noexcept;
    NativeData& operator=(NativeData&&) noexcept;
    ~NativeData() noexcept;
    NativeData(const NativeData&) = delete;
    NativeData& operator=(const NativeData&) = delete;
    static Status create(const ValueLayout&, const InitialValues&, OperationBudget&, NativeData&) noexcept;
    Status read(const ValueSelector&, ValueInput&, OperationBudget&) const noexcept;
    Status write(const ValueSelector&, const ValueInput&, OperationBudget&) noexcept;
    Status read_bulk(const ValueSelector&, BulkRequest, ValueInput*, std::size_t capacity, BulkResult&, OperationBudget&) const noexcept;
    Status resize(const ValueSelector&, std::uint64_t, OperationBudget&) noexcept;
    Status erase(const ValueSelector&, OperationBudget&) noexcept;
    Status select_union(const ValueSelector&, const ValueInput&, OperationBudget&) noexcept;
    Status clear(ClearMode, const ValueSelector&, OperationBudget&) noexcept;
    Status item_count(const ValueSelector&, std::size_t&, OperationBudget&) const noexcept;
    Status loan(const ValueSelector&, LoanLease&, OperationBudget&) noexcept;
    Status return_loan(LoanLease&) noexcept;
    Status clone(OperationBudget&, NativeData&) const noexcept;
    Status equals(const NativeData&, bool&, OperationBudget&) const noexcept;
    Status bind_read(const ValueLayout&, ConstBoundAccess&) const noexcept;
    Status begin_write(const ValueLayout&, StagedWrite&, OperationBudget&) noexcept;
    Status replace_from_staging(NativeData&) noexcept;
    ValueLayout layout() const noexcept;
    explicit operator bool() const noexcept;
private:
    std::shared_ptr<LoanLease::StorageState> state_;
};
class ConstBoundAccess final {
public:
    Status read_slot(LayoutAddress, ValueInput&, OperationBudget&) const noexcept;
private:
    friend class NativeData;
    std::shared_ptr<const LoanLease::StorageState> pin_;
    std::uint64_t epoch_ = 0;
};
class StagedWrite final {
public:
    StagedWrite() noexcept = default;
    StagedWrite(StagedWrite&&) noexcept;
    StagedWrite& operator=(StagedWrite&&) noexcept;
    ~StagedWrite() noexcept;
    Status write_slot(LayoutAddress, const ValueInput&, OperationBudget&) noexcept;
    Status commit() noexcept;
    void abort() noexcept;
private:
    friend class NativeData;
    struct State; std::unique_ptr<State> state_;
};
```
## TOBJ_DTO | COMMON | Annex B decoded records; extract existing DTO declarations from importer
```cpp
// Current preview DTO include still transitively reaches model: migration gate, not isolation proof.
using type_object_preview::TypeIdentifier; using type_object_preview::MinimalTypeObject; using type_object_preview::CompleteTypeObject;
using TypeObject = std::variant<MinimalTypeObject,CompleteTypeObject>;
struct ObjectRecord { TypeIdentifier id; TypeObject object; Bytes canonical; };
struct ObjectGraph { std::vector<ObjectRecord> records; std::vector<TypeIdentifier> roots; };
struct TypeIdentifierWithSize { TypeIdentifier id; std::uint32_t serialized_size; };
struct TypeIdentifierWithDependencies { TypeIdentifierWithSize root; std::int32_t dependent_count; std::vector<TypeIdentifierWithSize> dependencies; };
struct TypeInformation { TypeIdentifierWithDependencies minimal, complete; };
struct ParsedTypeObjectSet { ObjectGraph graph; std::vector<std::vector<std::uint32_t>> scc_groups; };
enum class EquivalenceSelection { Minimal, Complete, Both };
struct IdentityName { std::uint32_t record; std::string canonical_name; };
struct IdentityPlan { std::vector<std::vector<std::uint32_t>> groups; std::vector<IdentityName> source_names; EquivalenceSelection selection; };
```
## TOBJ_PROJECT | TOBJ_DTO,VIEW | Native projection without builder
```cpp
Status project_objects(const TypeRef&, EquivalenceSelection, OperationBudget&, ObjectGraph&) noexcept;
Status plan_identity(const ObjectGraph&, EquivalenceSelection, OperationBudget&, IdentityPlan&) noexcept;
```
## TW | TOBJ_DTO,CDR,COMMON | Canonical TypeObject and TypeObjectSeq bytes via CDR
```cpp
Status encode_object(const TypeObject&, OperationBudget&, Bytes&) noexcept;
Status encode_object_seq(const std::vector<TypeObject>&, OperationBudget&, Bytes&) noexcept;
Status decode_object_exact(ByteView, OperationBudget&, TypeObject&) noexcept;
Status decode_object_prefix(ByteView, OperationBudget&, TypeObject&, std::size_t& consumed) noexcept;
```
## TYPEID | TW,TOBJ_DTO | Verify identity and closure; mint immutable evidence only
```cpp
enum class EvidenceLevel { IdentityOnly, CompleteClosure };
struct IdentityPolicy { std::uint32_t canonical_profile; bool require_source_order_proof; };
class VerifiedTypeEvidence final {
public:
    VerifiedTypeEvidence() noexcept = default;
    explicit operator bool() const noexcept;
    EvidenceLevel level() const noexcept;
    const ObjectGraph& graph() const &;
    const ObjectGraph& graph() const && = delete;
private:
    struct State; std::shared_ptr<const State> state_;
    friend Status verify_closure(const ParsedTypeObjectSet&, const IdentityPolicy&, OperationBudget&, VerifiedTypeEvidence&) noexcept;
};
Status verify_closure(const ParsedTypeObjectSet&, const IdentityPolicy&, OperationBudget&, VerifiedTypeEvidence&) noexcept;
Status finalize_identity(const ObjectGraph&, const IdentityPlan&, const IdentityPolicy&, OperationBudget&, ParsedTypeObjectSet&) noexcept;
Status describe_information(const VerifiedTypeEvidence&, OperationBudget&, TypeInformation&) noexcept;
```
## TOBJ_IMPORT | TOBJ_DTO,TYPEID,BLD_CORE | Verified Complete to native publication only
```cpp
Status import_complete(const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, TypeRef&) noexcept;
```
## WIRE_SCHEMA | COMMON | Immutable name-independent wire semantic projection
```cpp
enum class WireKind : std::uint8_t { Primitive, String, Enum, Bitmask, Bitset, Array, Sequence, Map, Structure, Union, Alias, Unsupported };
enum class WireExt { Final, Appendable, Mutable };
enum class DefaultKnowledge { Absent, Explicit, TypeDefault, Unknown };
struct WireDefault { DefaultKnowledge knowledge; std::optional<ScalarValue> value; };
struct WireMember { MemberId id; std::uint32_t child, declaration_index; bool key, optional, must_understand, default_branch; std::uint8_t try_construct; std::vector<std::int64_t> labels; std::optional<std::array<std::uint8_t,4>> name_hash; WireDefault initial; };
struct WireBitfield { std::uint32_t position, width; std::uint8_t holder_kind; };
struct WireNode { WireKind kind; std::uint8_t type_kind; WireExt extensibility; std::vector<WireMember> members; std::vector<WireBitfield> bitfields; std::vector<std::uint32_t> children, bounds; std::uint32_t bit_bound; WireDefault initial; };
class WireSchema final {
public:
    explicit operator bool() const noexcept;
    const std::vector<WireNode>& nodes() const &;
    const std::vector<WireNode>& nodes() const && = delete;
    std::uint32_t root() const noexcept;
    static Status validate_graph(std::vector<WireNode>, std::uint32_t, OperationBudget&, WireSchema&) noexcept;
private:
    struct State; std::shared_ptr<const State> state_;
};
```
## SCHEMA_NATIVE | WIRE_SCHEMA,VIEW | Native TypeRef to wire-only view
```cpp
Status schema_from_type(const TypeRef&, OperationBudget&, WireSchema&) noexcept;
```
## SCHEMA_EVIDENCE | WIRE_SCHEMA,TYPEID | Verified remote evidence to wire-only view
```cpp
Status schema_from_evidence(const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, WireSchema&) noexcept;
```
## COMP_NATIVE | WIRE_SCHEMA,VIEW | Assignability and target<-source conversion plan
```cpp
enum class Verdict { Assignable, NotAssignable, Indeterminate };
struct AssignabilityPolicy { bool ignore_member_names, ignore_string_bounds, ignore_sequence_bounds, prevent_type_widening; };
struct CompatibilityResult { Verdict verdict; bool strong; std::vector<MemberId> path; };
enum class ConvertAction { Copy, Promote, Recurse, Default, Trim, Discard, Reject };
struct ConversionStep { std::uint32_t source_node, target_node; MemberId source_member, target_member; ConvertAction action; };
class ConversionPlan final {
public:
    explicit operator bool() const noexcept;
    WireSchema source() const noexcept;
    TypeRef target() const noexcept;
private:
    struct State; std::shared_ptr<const State> state_;
    friend Status compile_conversion(const WireSchema&,const TypeRef&,const AssignabilityPolicy&,OperationBudget&,ConversionPlan&) noexcept;
};
Status check_assignability(const WireSchema&, const TypeRef&, const AssignabilityPolicy&, OperationBudget&, CompatibilityResult&) noexcept;
Status compile_conversion(const WireSchema&, const TypeRef&, const AssignabilityPolicy&, OperationBudget&, ConversionPlan&) noexcept;
```
## COMP_EVIDENCE | COMP_NATIVE,SCHEMA_EVIDENCE | Remote evidence matching; not data execution
```cpp
Status check_evidence(const VerifiedTypeEvidence&, const TypeIdentifier&, const TypeRef&, const AssignabilityPolicy&, OperationBudget&, CompatibilityResult&) noexcept;
Status check_evidence_pair(const VerifiedTypeEvidence& target, const TypeIdentifier& target_id, const VerifiedTypeEvidence& source, const TypeIdentifier& source_id, const AssignabilityPolicy&, OperationBudget&, CompatibilityResult&) noexcept;
```
## IR | WIRE_SCHEMA,COMMON | Shared semantic lowering; not byte algorithm
```cpp
enum class IROp { Primitive, String, Enum, Bitmask, Bitset, Struct, Union, Array, Sequence, Map, Alias, RecursiveRef };
struct IRNode { IROp op; std::uint32_t source_node; std::vector<std::uint32_t> children; std::vector<MemberId> members; };
class SerializationIR final {
public:
    static Status lower(const WireSchema&, SampleProjection, OperationBudget&, SerializationIR&) noexcept;
    explicit operator bool() const noexcept;
private:
    struct State; std::shared_ptr<const State> state_;
};
class KeyProjection final {
public:
    static Status lower(const WireSchema&, OperationBudget&, KeyProjection&) noexcept;
    explicit operator bool() const noexcept;
    bool keyless() const noexcept;
private:
    struct State; std::shared_ptr<const State> state_;
};
```
## DYN | IR,DAT,COMP_NATIVE,CDR | Compiled writer plan and reader layout; CDR orchestration
```cpp
enum class Opcode { Value, AggregateBegin, AggregateEnd, Member, Optional, UnionBranch, CollectionBegin, CollectionEnd, RecursiveCall };
struct Instruction { Opcode op; std::uint32_t node, slot, next; MemberId id; };
class WirePlan final {
public:
    static Status compile(const SerializationIR&, const ValidatedProfile&, OperationBudget&, WirePlan&) noexcept;
    SizeBound maximum_size() const noexcept;
    explicit operator bool() const noexcept;
private:
    struct State; std::shared_ptr<const State> state_;
};
class DynamicEncoder final {
public:
    static Status bind(const WirePlan&, const ValueLayout&, OperationBudget&, DynamicEncoder&) noexcept;
    Status size(const NativeData&, OperationBudget&, std::size_t&) const noexcept;
    Status encode_atomic(const NativeData&, OperationBudget&, Bytes&) const noexcept;
    Status encode_direct(const NativeData&, MutableByteView, OperationBudget&, std::size_t& written) const noexcept;
private:
    struct State; std::shared_ptr<const State> state_;
};
class DynamicDecoder final {
public:
    static Status bind(const WirePlan&, const ValueLayout&, const std::optional<ConversionPlan>&, OperationBudget&, DynamicDecoder&) noexcept;
    Status decode_exact(ByteView, NativeData&, OperationBudget&) const noexcept;
    Status decode_prefix(ByteView, NativeData&, OperationBudget&, std::size_t& consumed) const noexcept;
    Status decode_with_staging(ByteView, NativeData&, NativeData& staging, OperationBudget&) const noexcept;
private:
    struct State; std::shared_ptr<const State> state_;
};
Status maximum_key_size(const KeyProjection&, OperationBudget&, SizeBound&) noexcept;
Status calculate_key_hash(const KeyProjection&, const NativeData&, OperationBudget&, KeyHash&) noexcept;
```
## STAT | COMMON,CDR | Host-generated typed direct CDR; no TypeRef
```cpp
template<class T> struct TypeTraits;
template<class T, MemberId Id> struct MemberTraits;
template<class T> struct StaticCodec {
    static Status size(const T&, const ValidatedProfile&, OperationBudget&, std::size_t&) noexcept;
    static Status encode_direct(const T&, const ValidatedProfile&, MutableByteView, OperationBudget&, std::size_t&) noexcept;
    static Status encode_atomic(const T&, const ValidatedProfile&, OperationBudget&, Bytes&) noexcept;
    static Status decode_exact(ByteView, const DecodePolicy&, T&, OperationBudget&) noexcept;
    static Status decode_prefix(ByteView, const DecodePolicy&, T&, OperationBudget&, std::size_t&) noexcept;
    static Status decode_with_staging(ByteView, const DecodePolicy&, T&, T&, OperationBudget&) noexcept;
};
template<class T> Status calculate_static_key_hash(const T&, OperationBudget&, KeyHash&) noexcept;
```
## FRONT_SPI | BLD_CORE,COMMON | Explicit injected source resolver and owning result
```cpp
enum class TypeSyntax { Idl, Xml, Xsd, Json };
struct SourceText { std::string uri, text; };
struct ParseOptions { TypeSyntax syntax; std::vector<std::string> includes; };
struct Diagnostic { Status status; std::string uri, message; std::size_t line, column; };
struct ModelDocument { std::vector<TypeRef> roots; std::vector<Diagnostic> diagnostics; };
class SourceResolver {
public:
    virtual ~SourceResolver() = default;
    virtual Status resolve(std::string_view, std::string_view, OperationBudget&, SourceText&) noexcept = 0;
};
```
## FRONT_IDL | FRONT_SPI,BLD_SCOPE | IDL adapter; no runtime dependency
```cpp
Status parse_idl(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&) noexcept;
```
## FRONT_XML | FRONT_SPI,BLD_SCOPE | DDS XML adapter; XSD/JSON optional profiles
```cpp
Status parse_xml(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&) noexcept;
```
## GEN | FRONT_SPI,IR,SCHEMA_NATIVE,TOBJ_PROJECT,TYPEID,CDR | Host code generator; shares semantic IR
```cpp
enum class CppMapping { Traditional, Modern };
struct GeneratorOptions { CppMapping mapping; std::string namespace_prefix; };
struct GeneratedFile { std::string path, text; };
Status generate_type(const TypeRef&, const GeneratorOptions&, OperationBudget&, std::vector<GeneratedFile>&) noexcept;
Status generate(const ModelDocument&, const GeneratorOptions&, OperationBudget&, std::vector<GeneratedFile>&) noexcept;
```
## TXT | DAT | Optional typed sample text exchange
```cpp
enum class DataSyntax { Xml, Json };
Status read_text(DataSyntax, std::string_view, NativeData&, OperationBudget&) noexcept;
Status write_text(DataSyntax, const NativeData&, OperationBudget&, std::string&) noexcept;
```
## API_COMMON | BLD_CORE,DAT,VIEW | Internal mapping and status translation only
```cpp
struct BindingContext { Limits limits; };
```
## API_TRAD | API_COMMON | Independent Traditional PSM; exact Annex C mapping gate open
```cpp
// Existing Traditional classes retained; public signatures determined by audited mapping, not by native method names.
```
## API_MODERN | API_COMMON | Independent Modern PSM; official archive audit open
```cpp
// Existing dds/core/xtypes classes retained; Modern public signatures must not mirror Annex C automatically.
```
## API_INTEROP | API_TRAD,API_MODERN | Optional explicit interop, not required by either PSM
```cpp
// Use shared TypeRef provenance; no serialized round-trip solely for facade conversion.
```
## API_TRAD_FULL | API_TRAD,TOBJ_IMPORT,FRONT_IDL,FRONT_XML | Traditional explicit provider composition
```cpp
// Factory provider wiring here; no static initialization registration.
```
## API_MODERN_FULL | API_MODERN,TOBJ_IMPORT,FRONT_IDL,FRONT_XML | Modern explicit provider composition
```cpp
// Separate composition; exact PSM factory availability is still an audit item.
```
## LOOK | TYPEID | Verified immutable evidence, SCC atomicity, bounded pagination
```cpp
struct LookupPolicy { std::size_t max_records, max_sessions, max_reply_items; std::uint64_t ttl_ticks; };
struct ContinuationToken { std::uint64_t snapshot, session, cursor, expiry; };
struct DependencyRequest { TypeIdentifier root; std::optional<ContinuationToken> continuation; };
struct DependencyReply { std::vector<TypeIdentifierWithSize> ids; std::optional<ContinuationToken> continuation; };
class TypeLookupStore final {
public:
    explicit TypeLookupStore(LookupPolicy);
    ~TypeLookupStore() noexcept;
    Status insert(const VerifiedTypeEvidence&, OperationBudget&) noexcept;
    Status find(const TypeIdentifier&, OperationBudget&, VerifiedTypeEvidence&) const noexcept;
    Status find_minimal_for_complete(const TypeIdentifier&, OperationBudget&, TypeIdentifier&) const noexcept;
    Status get_dependencies(const DependencyRequest&, std::uint64_t now, OperationBudget&, DependencyReply&) noexcept;
    Status erase(const TypeIdentifier&, OperationBudget&) noexcept;
private:
    struct State; std::unique_ptr<State> state_;
};
```
## REGISTRY | LOOK,VIEW | Participant-scoped registration and pinning
```cpp
struct RegistrationToken { std::uint64_t participant, generation, serial; };
struct RegistrationRecord { RegistrationToken token; std::string name; TypeRef native; VerifiedTypeEvidence evidence; };
class TypeRegistry final {
public:
    explicit TypeRegistry(std::uint64_t participant);
    ~TypeRegistry() noexcept;
    Status register_type(std::string_view, const TypeRef&, const VerifiedTypeEvidence&, OperationBudget&, RegistrationToken&) noexcept;
    Status unregister_type(RegistrationToken, OperationBudget&) noexcept;
    Status find(std::string_view, OperationBudget&, RegistrationRecord&) const noexcept;
    Status find_names(const TypeIdentifier&, OperationBudget&, std::vector<std::string>&) const noexcept;
private:
    struct State; std::unique_ptr<State> state_;
};
```
## SUP_STATIC | STAT | Minimal static support; registration adapter separate
```cpp
template<class T> struct StaticTypeSupport {
    static std::string_view type_name() noexcept;
    static Status size(const T&, const ValidatedProfile&, OperationBudget&, std::size_t&) noexcept;
    static Status serialize(const T&, const ValidatedProfile&, OperationBudget&, Bytes&) noexcept;
    static Status deserialize(ByteView, const DecodePolicy&, T&, OperationBudget&) noexcept;
    static Status key_hash(const T&, OperationBudget&, KeyHash&) noexcept;
};
```
## SUP_DYNAMIC | DYN,SCHEMA_NATIVE,REGISTRY,TOBJ_PROJECT,TYPEID | Dynamic support composition
```cpp
class DynamicTypeSupport final {
public:
    static Status create(const TypeRef&, const ValidatedProfile&, OperationBudget&, DynamicTypeSupport&) noexcept;
    Status create_sample(OperationBudget&, NativeData&) const noexcept;
    Status serialize(const NativeData&, OperationBudget&, Bytes&) const noexcept;
    Status deserialize(ByteView, NativeData&, OperationBudget&) const noexcept;
    Status key_hash(const NativeData&, OperationBudget&, KeyHash&) const noexcept;
    Status type_information(OperationBudget&, TypeInformation&) const noexcept;
private:
    struct State; std::shared_ptr<const State> state_;
};
```
## SUP_CONVERT | DAT,STAT,COMP_NATIVE,SCHEMA_NATIVE | Explicit static/dynamic bridge
```cpp
template<class T> Status to_native_data(const T&, NativeData&, OperationBudget&) noexcept;
template<class T> Status from_native_data(const NativeData&, T&, OperationBudget&) noexcept;
```
## MATCH | LOOK,COMP_EVIDENCE | DDS consistency policy and pending revision check
```cpp
struct EndpointTypeInfo { std::uint64_t endpoint, revision; TypeIdentifier id; std::uint32_t representations; };
struct TypeConsistencyPolicy { AssignabilityPolicy assignability; bool allow_coercion, force_validation; };
struct PendingMatch { EndpointTypeInfo reader, writer; std::uint64_t request; };
struct MatchDecision { Verdict verdict; std::optional<Encoding> encoding; std::optional<PendingMatch> pending; };
Status match(const EndpointTypeInfo&, const EndpointTypeInfo&, const TypeConsistencyPolicy&, const TypeLookupStore&, OperationBudget&, MatchDecision&) noexcept;
Status resolve_pending(const PendingMatch&, const EndpointTypeInfo&, const EndpointTypeInfo&, const VerifiedTypeEvidence&, const TypeConsistencyPolicy&, const TypeLookupStore&, OperationBudget&, MatchDecision&) noexcept;
```
## DDS_COMPOSE | SUP_STATIC,SUP_DYNAMIC,MATCH,REGISTRY | DDS product wiring; optional built-in types registration
```cpp
Status register_builtin_types(TypeRegistry&, OperationBudget&, std::vector<RegistrationToken>&) noexcept;
```
