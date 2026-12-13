# XTypes R2 target contract manifest (review candidate, not production)
Baseline: 8ba382ce139f1b791b26e330bd7e0680174f4572; Core: f9363e7a68124da5746da2ca1a2cc6383116c353.
Declarations only. Module IDs are logical boundaries, not DLLs. Existing production classes are reused; no parallel semantic model. Cross-module functions use one OperationBudget. Public PSM exact signatures and normative discrepancies remain open. No implementation until D1 approval and independent design re-review.

## COMMON | - | Shared value types, profile and budget; no model dependency
```cpp
using MemberId = std::uint32_t;
// Strict 1.3 application range and 28-bit wire field are different.
// Existing detail::valid_member_id is the implementation authority; do not duplicate its policy.
inline constexpr MemberId application_member_id_max = 0x0fffbfffu;
inline constexpr MemberId wire_member_id_max = 0x0fffffffu;
// Missing ID is represented by optional internally. Public sentinel is mapping-owned (S05/S08).
using Bytes = std::vector<std::uint8_t>;
using KeyHash = std::array<std::uint8_t,16>; // relocate existing alias; not new hash algorithm
struct ByteView { const std::uint8_t* data; std::size_t size; };
struct MutableByteView { std::uint8_t* data; std::size_t size; };
enum class [[nodiscard]] Status { Ok, InvalidArgument, NotFound, Precondition, Unsupported, BudgetExceeded, LimitExceeded, NoMemory, Malformed, InsufficientInformation, Error };
// steps: logical operations; items: visited element/record positions;
// bytes: charged byte-processing/allocation work, not RSS; depth: active semantic depth.
// steps/items/bytes are cumulative within one operation; depth is a scoped limit.
struct Limits { std::size_t steps, items, depth, bytes; };
struct Binary128 { std::array<std::uint8_t,16> bits; }; // MSB-first canonical binary128 bits, not host long double
// Char8/Char16 values use validated unsigned code units in uint64_t, distinguished by Kind at the access/schema boundary.
using ScalarValue = std::variant<bool,std::int64_t,std::uint64_t,float,double,Binary128,std::string,std::u16string>;
// Fixed diagnostic storage avoids allocation while reporting failure.
enum class ErrorStage { Validation, Binding, Encoding, Decoding, Publication };
struct ErrorContext { Status code; ErrorStage stage; std::optional<std::size_t> offset; std::array<MemberId,32> path; std::size_t path_size; bool path_truncated; };
struct DiagnosticSink { ErrorContext* output; }; // optional non-owning call-local sink
class OperationBudget final {
public:
    explicit OperationBudget(Limits, DiagnosticSink = {nullptr}) noexcept;
    OperationBudget(const OperationBudget&) = delete;
    OperationBudget& operator=(const OperationBudget&) = delete;
    // All three counters are checked before any debit; failed charge changes none.
    // Successful debit is not refunded by stream/data rollback.
    Status charge(std::size_t steps, std::size_t items, std::size_t bytes) noexcept;
    Status enter() noexcept;
    void leave() noexcept;
    Limits remaining() const noexcept; // depth = remaining semantic nesting slots
    void record_failure(const ErrorContext&) noexcept; // first causal TERMINAL failure only; recovered alternatives are not errors
private:
    Limits remaining_;
    DiagnosticSink diagnostic_; bool failure_recorded_ = false;
    std::size_t active_depth_ = 0;
};
class DepthGuard final {
public:
    explicit DepthGuard(OperationBudget&) noexcept;
    ~DepthGuard() noexcept;
    DepthGuard(const DepthGuard&) = delete;
    DepthGuard& operator=(const DepthGuard&) = delete;
    Status status() const noexcept;
private:
    OperationBudget* entered_ = nullptr;
    Status status_;
};
// Pinned Core has local transactional counters, not a shared consumption callback.
// One allowance per top-level decode attempt; reserve conservatively, never refund.
// guard_depth is independent of semantic depth and must be 1..128.
struct CoreDecodeAllowance { std::size_t callback_elements, bulk_bytes, guard_depth; };
Status reserve_core_decode(OperationBudget&, CoreDecodeAllowance, std::size_t input_bytes) noexcept; // input_bytes = admitted extent, not remaining buffer capacity
enum class Encoding { Xcdr1, Xcdr2 };
enum class Endian { Little, Big };
enum class Framing { BarePayload, RtpsEncapsulation };
enum class MapProfile { NotApplicable, PrintedV13, Counted };
// XTypes13 denotes the RTPS identifier table common to 1.3 Table 60 and 1.4 beta Table 57.
// Default send selection is XTypes13 when RTPS framing is requested; bare requires None.
// This is a header policy only, not a claim of support for all 1.4 encoding rules.
enum class HeaderEdition { None, XTypes13, Rtps25 };
enum class WireFormat { Plain, Delimited, ParameterList };
enum class RootExtensibility { Final, Appendable, Mutable };
enum class SampleProjection { FullSample, KeyHolder, KeyErased, CanonicalKeyHash };
struct SampleProfile { Encoding encoding; Endian endian; WireFormat format; Framing framing; MapProfile map; HeaderEdition edition; SampleProjection projection; };
enum class Xcdr1HeaderPolicy { Strict, OpenDdsLegacyUserType };
// Receive-only, explicitly configured. Padded-length relaxation applies only to
// supported fully decoded known XCDR1 member paths, not arbitrary trailing bytes.
struct ReceiveCompatibility { Xcdr1HeaderPolicy xcdr1_header; bool allow_padded_length; bool ignore_unassigned_rtps_options; };
// Bounded explicit 16-bit IDs; sorted, unique, count <= capacity. No bit-shift by wire ID.
struct HeaderIdSet { std::array<std::uint16_t,32> values{}; std::uint8_t count = 0; };
// Bare receive profiles are explicit, independent of framed IDs and TX; bounded, unique, count <= capacity.
// Each raw SampleProfile is validated against the actual schema before binding. Empty means no bare receive.
struct BareProfileSet { std::array<SampleProfile,32> values{}; std::uint8_t count = 0; };
struct DecodePolicy { HeaderIdSet allowed_header_ids; HeaderEdition edition; MapProfile map; SampleProjection projection; ReceiveCompatibility compatibility; BareProfileSet allowed_bare_profiles{}; }; // edition/map/projection apply to framed admission; bare uses its own profile. Empty sets disable their respective RX.
struct FramedExtent { std::size_t sample_bytes; }; // known by transport, never guessed from header
class ValidatedProfile final {
public:
    ValidatedProfile() noexcept = default;
    static Status validate(SampleProfile, RootExtensibility, bool has_nonprimitive_map, ValidatedProfile&) noexcept;
    explicit operator bool() const noexcept;
    SampleProfile value() const noexcept; // precondition: nonempty validated handle
private:
    std::optional<SampleProfile> profile_;
};
struct FrameInfo { std::uint16_t identifier; std::uint8_t padding; std::size_t payload_offset, payload_size; ValidatedProfile profile; };
// Table lookup is not evidence of executable Core support.
Status resolve_header_id(const ValidatedProfile&, std::uint16_t&) noexcept;
// Required at static/dynamic binding and framed adapter admission before any CDR call.
// Pinned Core RTPS supports XTypes13 Table 60, not RTPS2.5 XCDR2 Table 10.3.
// XTYPES Core context is a distinct four-octet non-RTPS framing, not an alias.
Status validate_core_profile_support(const ValidatedProfile&) noexcept;
// Structural validation independent of TX; empty framed and bare sets permit TX-only support.
Status validate_decode_policy(const DecodePolicy&) noexcept;
// Actual schema-validated RX candidate, never TX; checks exact framed ID or explicit bare membership and Core support.
Status validate_decode_policy(const DecodePolicy&, const ValidatedProfile& receive_candidate) noexcept;
enum class SizeKind { Finite, Unbounded, Unknown };
struct SizeBound { SizeKind kind; std::size_t bytes; };
enum class FailureGuarantee { Strong, Basic };
struct Digest128 { std::array<std::uint8_t,16> bytes; };
Status digest_md5(ByteView, OperationBudget&, Digest128&) noexcept;
enum class KeyHashMode { Inline16, Md5 };
enum class KeySizeProofKind { ExactMaximum, ProvenUnbounded, LegalValueExceeds16 };
// Witness is a measured legal canonical shape, not a user sample or guessed upper bound.
struct KeySizeDecision { SizeBound maximum; KeyHashMode mode; KeySizeProofKind proof = KeySizeProofKind::ExactMaximum; std::size_t witness_bytes = 0; };
// KeyHash byte finishing is private to codec implementation; no free execution seam accepting unbound decisions.
```
## CDR | - | External pinned engine, not implemented here
```cpp
// External CdrBuffer, CdrSizeCalculator, ValueCodec, AggregateCodec, CollectionCodec, Xcdr1Codec, Xcdr2Codec, Encapsulation.
// Core framing and opcode mapping: DCR-017. No runtime byte engine here.
```
## FND_GRAPH | COMMON | Existing graph and SCC algorithms; no parser or storage
```cpp
using detail::TypeGraph; using detail::TypeGraphBuilder;
```
## MDL | FND_GRAPH,COMMON | Existing immutable arena and declaration metadata
```cpp
using detail::TypeArena; using detail::DeclarationMetadata;
enum class CollectionIdentityRequirement { InferFromSemantics, RequireTypeObject };
// Transient entry for validation/view only. Existing detail::CollectionDeclarationIdentity remains the immutable arena-bound sidecar authority; do not replace or duplicate it.
struct CollectionIdentityEntry {
    detail::NodeId node;
    std::optional<std::string> declared_name;
    CollectionIdentityRequirement requirement;
};
Status validate_collection_identities(const TypeArena&, const std::vector<CollectionIdentityEntry>&, OperationBudget&) noexcept;
```
## VIEW | MDL | Existing read-only type handles; sample indices belong to DAT
```cpp
using detail::TypeRef; using detail::TypeView; using detail::MemberView;
using detail::Kind; using detail::NodeId;
Status collection_identity(const TypeRef&, OperationBudget&, std::optional<CollectionIdentityEntry>&) noexcept;
// Bare arena TypeRef remains supported; metadata-bearing TypeRef must share the same arena.
```
## BLD_CORE | VIEW,MDL | Existing transactional type construction and publication
```cpp
using detail::TypeArenaBuilder; using detail::TypeGraphDraft; using detail::TypeBuilderCore;
// Explicit owner-bound roots; preserve input order (duplicates share identity). Empty roots invalid.
// Validate all roots, build one reachable union, freeze and copy metadata once; publish vector only on success.
Status publish_draft(detail::TypeGraphDraft&, const std::vector<detail::TypeGraphDraft::Id>& roots, OperationBudget&, std::vector<TypeRef>&) noexcept;
// Insert or update only on the draft, never on published DeclarationMetadata.
Status set_collection_identity(detail::TypeGraphDraft&, const detail::TypeGraphDraft::Id&, const std::optional<std::string>& declared_name, CollectionIdentityRequirement, OperationBudget&) noexcept;
```
## BLD_SCOPE | BLD_CORE | Existing namespace, declarations, source-site metadata
```cpp
using detail::ScopeRegistry;
```
## DAT | VIEW,COMMON | Sample ownership, layout, selector, loan and mutation
```cpp
struct LayoutAddress { std::uint64_t layout_id; std::uint32_t node; std::uint32_t slot; };
// Instance IDs identify compound records of ONE value, never DDS instances.
enum class AddressKind { Root, MemberSlot, CollectionIndex, MapEntry, UnionBranch, Discriminator };
struct ValueAddress { std::uint64_t storage_id, instance_id; AddressKind kind; std::uint64_t selector, epoch; }; // slot widened only for address representation; checked against layout
struct MemberSelector { MemberId id; };
struct IndexSelector { std::uint64_t index; };
struct MapKey { Kind kind; ScalarValue value; }; // ultimate base: signed/unsigned integer, string8/16
struct DiscriminatorSelector {};
using SelectorStep = std::variant<MemberSelector,IndexSelector,MapKey,DiscriminatorSelector>;
enum class AccessDirection { Read, Write };
enum class LoanMode { ReadOnly, ReadWrite };
// Suspended: a strict descendant is active; parent access and explicit return rejected.
enum class LoanPhase { Active, Suspended, Revoked, Returned };
enum class MemberLookupMode { ExistingOnly, AllowInsertReservation };
struct DataMemberHandle { std::uint64_t storage_id, view_id, serial, epoch; MemberId public_id; };
struct RuntimeMemberInfo {
    DataMemberHandle handle; TypeRef declared_type;
    std::optional<MemberId> declaration_id;
    bool present, key, optional;
};
Status validate_map_key(const TypeRef& key_type, const MapKey&, OperationBudget&) noexcept;
Status parse_map_key(const TypeRef& key_type, std::string_view, OperationBudget&, MapKey&) noexcept;
Status format_map_key(const TypeRef& key_type, const MapKey&, OperationBudget&, std::string&) noexcept;
Status convert_access_value(const TypeRef& declared_type, Kind api_kind, AccessDirection, const ScalarValue&, OperationBudget&, ScalarValue&) noexcept;
struct ValueSelector { std::vector<SelectorStep> path; };
struct ValueInput { Kind kind; ScalarValue scalar; };
enum class WriteIntentKind { Existing, OptionalCreate, Append, MapInsert, UnionSelect };
struct WriteIntent { WriteIntentKind kind; std::uint64_t storage_id, parent_instance_id, epoch; ValueSelector selector; };
struct InitialValue { ValueSelector selector; ValueInput value; };
using InitialValues = std::vector<InitialValue>;
struct BulkRequest { std::uint64_t start; std::size_t count; Kind kind; };
struct BulkResult { std::size_t needed, actual; }; // element counts, only published on Ok
// Internal trusted synchronous callbacks only; no user-supplied arbitrary callable or escaping pointer.
// Kind, native element width, alignment and exact count are prevalidated. Boolean block = canonical uint8_t.
using ReadBlockFn = Status (*)(void* context, const void* typed_data, std::size_t count, OperationBudget&) noexcept;
using FillBlockFn = Status (*)(void* context, void* typed_candidate, std::size_t count, OperationBudget&) noexcept;
Status validate_bulk_request(BulkRequest, std::size_t available, std::size_t capacity, OperationBudget&) noexcept;
enum class MutationKind { Write, Insert, Resize, Erase, SelectUnion, Clear, ClearAll, ClearNonKey, Replace };
enum class ClearMode { Value, All, NonKey };
struct LoanToken { std::uint64_t storage_id, view_id, parent_view_id, serial; };
struct LayoutSlot { MemberId member; std::uint32_t declaration_index, slot, child; bool optional, key; };
struct BitfieldSlot { MemberId member; std::uint32_t offset, width; Kind holder; };
struct LayoutNode { Kind kind; std::vector<LayoutSlot> slots; std::vector<BitfieldSlot> bitfields; std::vector<std::uint32_t> dimensions; std::uint64_t bound; std::optional<std::uint32_t> element, key, discriminator, related; };
class ValueLayout final {
public:
    static Status compile(const TypeRef&, OperationBudget&, ValueLayout&) noexcept;
    Status resolve_declared(MemberId, LayoutAddress&) const noexcept;
    TypeRef model_type() const noexcept;
    std::uint64_t identity() const noexcept;
    std::uint32_t root() const noexcept;
    // Null on empty handle; borrow only while the immutable snapshot is retained.
    const std::vector<LayoutNode>* nodes() const & noexcept;
    const std::vector<LayoutNode>* nodes() const && = delete;
    explicit operator bool() const noexcept;
private:
    struct State { TypeRef model; std::uint64_t layout_id, revision; std::uint32_t root; std::vector<LayoutNode> nodes; };
    std::shared_ptr<const State> state_;
};
// Private representations are defined with the existing SampleStorageAllocator rebind
// in implementation, not default-allocated per-element objects in the contract.
// Dense scalar fields, typed contiguous primitive blocks and compound children are distinct.
// Opaque declarations do not prescribe per-slot heap allocation or public ABI.
struct TypedBlock;
struct AggregateValueSlots;
struct UnionValueSlots;
struct CollectionValueSlots;
struct MapValueSlots;
struct BitValueSlots;
struct InstanceRecord;
struct LoanRecord { LoanToken token; ValueAddress address; LoanMode mode; LoanPhase phase; std::optional<std::uint64_t> child_serial; };
// Only insertion reservations require retained tokens; existing members use identity/epoch checks.
struct LookupToken { DataMemberHandle handle; WriteIntent intent; };
struct DataAccessLimits { std::size_t max_live_instances, max_lookup_tokens, max_live_loans, max_storage_bytes; };
// Actual charged allocator payload capacity (including old pinned/candidate blocks),
// not process RSS, layout storage, or unrelated caller allocations.
struct DataStorageUsage { std::size_t live_instances, lookup_tokens, live_loans, charged_bytes; };
class NativeData;
class ConstBoundAccess;
class StagedWrite;
class DynamicDecoder; // private decode authority only; no reverse include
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
    Status loan(const ValueSelector&, LoanMode, LoanLease&, OperationBudget&) noexcept; // internal explicit permission; old entry mapping pending S05
    Status return_loan(LoanLease&) noexcept;
    Status member_by_index(std::uint64_t, MemberLookupMode, OperationBudget&, DataMemberHandle&) noexcept;
    Status member_by_name(std::string_view, MemberLookupMode, OperationBudget&, DataMemberHandle&) noexcept;
    Status describe_member(const DataMemberHandle&, OperationBudget&, RuntimeMemberInfo&) const noexcept;
    Status resolve_member(const DataMemberHandle&, OperationBudget&, ValueSelector&) const noexcept;
    Status write_member(const DataMemberHandle&, const ValueInput&, OperationBudget&) noexcept;
    Status read_complex_copy(const ValueSelector&, OperationBudget&, NativeData&) const noexcept;
    Status write_complex_copy(const ValueSelector&, const NativeData&, OperationBudget&) noexcept;
    Status read_collection_as(const ValueSelector&, Kind, OperationBudget&, std::vector<ValueInput>&) const noexcept;
    Status replace_collection(const ValueSelector&, const std::vector<ValueInput>&, OperationBudget&) noexcept;
    Status measure_bulk(const ValueSelector&, BulkRequest, std::size_t& needed, OperationBudget&) const noexcept;
    Status read_collection_block(const ValueSelector&, BulkRequest, MutableByteView, BulkResult&, OperationBudget&) const noexcept; // typed copy, not CDR
    Status write_collection_block(const ValueSelector&, BulkRequest, ByteView, OperationBudget&) noexcept; // validated exact typed copy
    Status resize(const ValueSelector&, std::uint64_t, OperationBudget&) noexcept;
    Status erase(const ValueSelector&, OperationBudget&) noexcept;
    Status select_union(const ValueSelector&, const ValueInput&, OperationBudget&) noexcept;
    Status clear(ClearMode, const ValueSelector&, OperationBudget&) noexcept;
    Status item_count(const ValueSelector&, std::size_t&, OperationBudget&) const noexcept;
    Status clone(OperationBudget&, NativeData&) const noexcept;
    Status view_type(TypeRef&) const noexcept; // active valid loan; no raw owner access
private:
    friend class NativeData;
    friend class ConstBoundAccess;
    friend class StagedWrite;
    // Logical control, no retained payload in a revoked lease. Payload storage is bounded and owned
    // by the live root via control; scoped access holds only the required allocation alive.
    struct PayloadState;
    // All root/loan/stage/scoped access, including const reads, moves and destruction,
    // on the same authority require external serialization. Separate authorities may run concurrently.
    struct StorageState {
        std::uint64_t storage_id, revision, next_serial;
        bool root_alive;
        std::optional<std::uint64_t> active_leaf_serial, active_stage_serial;
        std::size_t scoped_access_count;
        bool callback_active;
        std::shared_ptr<PayloadState> payload; // reset on revoke; scoped access may temporarily retain it
        // Bounded, allocator-accounted LoanRecord/reservation data; exact storage in implementation.
    };
    std::shared_ptr<StorageState> control_;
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
    static Status create(const ValueLayout&, const InitialValues&, DataAccessLimits, OperationBudget&, NativeData&) noexcept;
    Status member_by_index(std::uint64_t, MemberLookupMode, OperationBudget&, DataMemberHandle&) noexcept;
    Status member_by_name(std::string_view, MemberLookupMode, OperationBudget&, DataMemberHandle&) noexcept;
    Status describe_member(const DataMemberHandle&, OperationBudget&, RuntimeMemberInfo&) const noexcept;
    Status resolve_member(const DataMemberHandle&, OperationBudget&, ValueSelector&) const noexcept;
    Status write_member(const DataMemberHandle&, const ValueInput&, OperationBudget&) noexcept;
    Status read(const ValueSelector&, ValueInput&, OperationBudget&) const noexcept;
    Status write(const ValueSelector&, const ValueInput&, OperationBudget&) noexcept;
    Status resolve_existing(const ValueSelector&, ValueAddress&, OperationBudget&) const noexcept;
    Status resolve_for_write(const ValueSelector&, WriteIntent&, OperationBudget&) const noexcept;
    Status apply_write(const WriteIntent&, const ValueInput&, OperationBudget&) noexcept;
    Status read_complex_copy(const ValueSelector&, OperationBudget&, NativeData&) const noexcept;
    Status write_complex_copy(const ValueSelector&, const NativeData&, OperationBudget&) noexcept;
    Status read_collection_as(const ValueSelector&, Kind, OperationBudget&, std::vector<ValueInput>&) const noexcept;
    Status replace_collection(const ValueSelector&, const std::vector<ValueInput>&, OperationBudget&) noexcept;
    Status measure_bulk(const ValueSelector&, BulkRequest, std::size_t& needed, OperationBudget&) const noexcept;
    Status read_bulk(const ValueSelector&, BulkRequest, ValueInput*, std::size_t capacity, BulkResult&, OperationBudget&) const noexcept; // first scope: Unsupported for nontrivial output; use owning read_collection_as; never DYN primitive block
    Status read_collection_block(const ValueSelector&, BulkRequest, MutableByteView, BulkResult&, OperationBudget&) const noexcept;
    Status write_collection_block(const ValueSelector&, BulkRequest, ByteView, OperationBudget&) noexcept;
    Status resize(const ValueSelector&, std::uint64_t, OperationBudget&) noexcept;
    Status erase(const ValueSelector&, OperationBudget&) noexcept;
    Status select_union(const ValueSelector&, const ValueInput&, OperationBudget&) noexcept;
    Status clear(ClearMode, const ValueSelector&, OperationBudget&) noexcept;
    Status item_count(const ValueSelector&, std::size_t&, OperationBudget&) const noexcept;
    Status loan(const ValueSelector&, LoanLease&, OperationBudget&) noexcept;
    Status loan(const ValueSelector&, LoanMode, LoanLease&, OperationBudget&) noexcept; // internal explicit permission; old entry mapping pending S05
    Status return_loan(LoanLease&) noexcept;
    Status clone(OperationBudget&, NativeData&) const noexcept;
    Status equals(const NativeData&, bool&, OperationBudget&) const noexcept;
    Status bind_read(const ValueLayout&, ConstBoundAccess&) const noexcept;
    Status begin_write(const ValueLayout&, StagedWrite&, OperationBudget&) noexcept;
    // External independent-owner staging is not supported in R2.2; use begin_write/commit.
    // No generic swap of independently created NativeData is exposed.
    Status storage_usage(DataStorageUsage&) const noexcept; // owner-local snapshot; external synchronization
    ValueLayout layout() const noexcept;
    explicit operator bool() const noexcept;
private:
    friend class DynamicDecoder;
    // Decode stages are distinct from generic edit stages, minted only by trusted decoder.
    Status begin_decode(const ValueLayout&, StagedWrite&, OperationBudget&) noexcept;
    std::shared_ptr<LoanLease::StorageState> state_;
};
// Const is not thread-safe for shared mutable authority; no callback escape or reentry.
class ConstBoundAccess final {
public:
    Status read_root_value(ValueInput&, OperationBudget&) const noexcept; // scalar root, no synthetic member
    Status read_slot(std::uint64_t instance_id, LayoutAddress, ValueInput&, OperationBudget&) const noexcept;
    Status slot_present(std::uint64_t instance_id, LayoutAddress, bool&, OperationBudget&) const noexcept;
    Status read_union_scalar(std::uint64_t instance_id, LayoutAddress, ValueInput&, OperationBudget&) const noexcept; // active branch only
    Status root_instance(std::uint64_t&) const noexcept;
    Status resolve_child(std::uint64_t parent, LayoutAddress, std::optional<std::uint64_t>&, OperationBudget&) const noexcept;
    Status collection_count(std::uint64_t instance, std::size_t&, OperationBudget&) const noexcept;
    Status collection_child(std::uint64_t instance, std::size_t index, std::uint64_t&, OperationBudget&) const noexcept; // compound only
    Status collection_value(std::uint64_t instance, std::uint64_t index, ValueInput&, OperationBudget&) const noexcept; // scalar only
    Status read_collection_block(std::uint64_t instance, BulkRequest, MutableByteView, BulkResult&, OperationBudget&) const noexcept; // native typed copy, not CDR
    Status with_collection_block(std::uint64_t instance, BulkRequest, void* context, ReadBlockFn, OperationBudget&) const noexcept; // one scoped guarded call
    Status map_scalar_entry(std::uint64_t instance, std::size_t index, MapKey&, ValueInput&, OperationBudget&) const noexcept;
    Status map_entry(std::uint64_t instance, std::size_t index, MapKey&, std::uint64_t&, OperationBudget&) const noexcept;
    Status union_discriminator(std::uint64_t instance, ValueInput&, OperationBudget&) const noexcept;
private:
    friend class NativeData;
    std::shared_ptr<LoanLease::StorageState> control_; // no persistent payload pin; scoped access checks revision and authority
    std::uint64_t layout_id_ = 0, revision_ = 0;
};
class StagedWrite final {
public:
    StagedWrite() noexcept = default;
    StagedWrite(StagedWrite&&) noexcept;
    StagedWrite& operator=(StagedWrite&&) noexcept;
    ~StagedWrite() noexcept;
    Status write_root_value(const ValueInput&, OperationBudget&) noexcept;
    Status write_slot(std::uint64_t instance_id, LayoutAddress, const ValueInput&, OperationBudget&) noexcept;
    Status write_union_scalar(std::uint64_t instance_id, LayoutAddress, const ValueInput&, OperationBudget&) noexcept; // already selected branch
    Status apply(const WriteIntent&, const ValueInput&, OperationBudget&) noexcept;
    Status root_instance(std::uint64_t&) const noexcept;
    Status prepare_child(std::uint64_t parent, LayoutAddress, std::uint64_t&, OperationBudget&) noexcept;
    Status clear_optional(std::uint64_t parent, LayoutAddress, OperationBudget&) noexcept;
    Status prepare_collection(std::uint64_t instance, std::size_t count, OperationBudget&) noexcept;
    Status collection_child(std::uint64_t instance, std::size_t index, std::uint64_t&, OperationBudget&) const noexcept;
    Status write_collection_value(std::uint64_t instance, std::uint64_t index, const ValueInput&, OperationBudget&) noexcept;
    Status write_collection_block(std::uint64_t instance, BulkRequest, ByteView, OperationBudget&) noexcept; // native typed copy, not CDR
    Status fill_collection_block(std::uint64_t instance, BulkRequest, void* context, FillBlockFn, OperationBudget&) noexcept; // candidate only, verify before eligible commit
    Status prepare_map_entry(std::uint64_t instance, const MapKey&, std::uint64_t&, OperationBudget&) noexcept; // compound only
    Status write_map_scalar(std::uint64_t instance, const MapKey&, const ValueInput&, OperationBudget&) noexcept;
    Status select_union(std::uint64_t instance, const ValueInput&, OperationBudget&) noexcept;
    // Edit: Open after preflight; Decode: Verified only. Recheck authority; no allocation.
    Status commit() noexcept;
    void abort() noexcept;
private:
    friend class NativeData;
    friend class DynamicDecoder;
    enum class Purpose { Edit, Decode };
    enum class Phase { Open, Verified, Poisoned, Committed, Aborted };
    // Decode only: invoked by the trusted decoder after all frame/semantic checks.
    // Verify seals candidate mutation; commit rejects unverified Decode and stale authority.
    Status seal_verified_decode() noexcept;
    // Affected-container candidates and journal share target allocator account.
    // Prepare completes all fallible work. Pre-mutation failure can keep Open; partial candidate
    // mutation or lost authority poisons. Commit rechecks authority/revision and is allocation-free.
    struct State;
    std::unique_ptr<State> state_;
};
// Non-owning, call-local views only; caller pins lifetime and externally serializes all accesses on each authority.
using ConstDataView = std::variant<const NativeData*,const LoanLease*>;
Status equal_data_views(ConstDataView, ConstDataView, OperationBudget&, bool&) noexcept;
```
## TOBJ_DTO | COMMON | Annex B decoded records; extract existing DTO declarations from importer
```cpp
// One decoded DTO authority: reuse existing production records (validated by TW, never native proof).
// This header must not include TypeArena, TypeRef, builder or CDR. Extract leaf dependencies only if needed.
using type_object_preview::EquivalenceHash;
using type_object_preview::CompleteHash;
using type_object_preview::MinimalHash;
using type_object_preview::CompleteComponentMemberId;
using type_object_preview::MinimalComponentMemberId;
using type_object_preview::StringIdentifier;
using type_object_preview::TypeIdentifier;
using type_object_preview::AppliedAnnotationParameter;
using type_object_preview::AppliedAnnotation;
using type_object_preview::AppliedAnnotationSeq;
using type_object_preview::AppliedVerbatimAnnotation;
using type_object_preview::AppliedBuiltinTypeAnnotations;
using type_object_preview::BuiltinNumericValue;
using type_object_preview::AppliedBuiltinMemberAnnotations;
using type_object_preview::CompleteTypeDetail;
using type_object_preview::CompleteAliasType;
using type_object_preview::MinimalAliasType;
using type_object_preview::CompleteStructMember;
using type_object_preview::MinimalStructMember;
using type_object_preview::CompleteStructType;
using type_object_preview::MinimalStructType;
using type_object_preview::CompleteUnionMember;
using type_object_preview::MinimalUnionMember;
using type_object_preview::CompleteUnionType;
using type_object_preview::MinimalUnionType;
using type_object_preview::CompleteAnnotationParameter;
using type_object_preview::MinimalAnnotationParameter;
using type_object_preview::CompleteAnnotationType;
using type_object_preview::MinimalAnnotationType;
using type_object_preview::CompleteSequenceType;
using type_object_preview::MinimalSequenceType;
using type_object_preview::CompleteArrayType;
using type_object_preview::MinimalArrayType;
using type_object_preview::CompleteMapType;
using type_object_preview::MinimalMapType;
using type_object_preview::CompleteEnumeratedLiteral;
using type_object_preview::MinimalEnumeratedLiteral;
using type_object_preview::CompleteEnumeratedType;
using type_object_preview::MinimalEnumeratedType;
using type_object_preview::CompleteBitflag;
using type_object_preview::MinimalBitflag;
using type_object_preview::CompleteBitmaskType;
using type_object_preview::MinimalBitmaskType;
using type_object_preview::CompleteBitfield;
using type_object_preview::MinimalBitfield;
using type_object_preview::CompleteBitsetType;
using type_object_preview::MinimalBitsetType;
using type_object_preview::CompleteTypeObject;
using type_object_preview::MinimalTypeObject;
using detail::NameHash;
// Existing Kind/value_kind is a tag, not proof; validate exact discriminator and edition before use.
// PlainCollection.children is element/value first, then map key; bounds and count validated.
using TypeObject = std::variant<MinimalTypeObject,CompleteTypeObject>;
// Exactly one catalog record per domain/id, with owned canonical bytes when supplied.
// Source witnesses remain non-wire fields in the reused DTOs; never hash witness metadata.
struct ObjectRecord { TypeIdentifier id; TypeObject object; Bytes canonical; };
struct ObjectGraph { std::vector<ObjectRecord> records; std::vector<TypeIdentifier> roots; };
struct TypeIdentifierWithSize { TypeIdentifier id; std::uint32_t serialized_size; };
struct TypeIdentifierWithDependencies { TypeIdentifierWithSize root; std::int32_t dependent_count; std::vector<TypeIdentifierWithSize> dependencies; };
struct TypeInformation { TypeIdentifierWithDependencies minimal, complete; };
// Captured references are untrusted parsed data until TYPEID validates them
// against the canonical writer traversal. Plain IDs without TypeObjects are not records.
struct OrdinaryReferenceEdge { std::uint32_t from_record, to_record; };
struct ParsedTypeObjectSet { ObjectGraph graph; std::vector<std::vector<std::uint32_t>> scc_groups; std::vector<OrdinaryReferenceEdge> ordinary_edges; };
enum class EquivalenceSelection { Minimal, Complete, Both };
enum class MinimalMemberOrder { RequireAgreement, DeclarationIndex, MemberId };
enum class MinimalMemberFlags { RequireAgreement, NumericMask, NamedBits };
enum class TypeObjectIdlEdition { RequireAgreement, PdfAnnexB13, MachineIdl20190301 };
enum class SccSingletonPolicy { RejectAmbiguousSelfCycle, ExplicitSelfCycleComponent };
struct CanonicalIdentityProfile {
    MinimalMemberOrder member_order;
    MinimalMemberFlags member_flags;
    TypeObjectIdlEdition idl_edition;
    SccSingletonPolicy singleton;
};
struct IdentityPolicy { CanonicalIdentityProfile profile; bool require_source_order_proof; };
struct IdentifierMapping { TypeIdentifier complete, minimal; };
// Source witnesses are not wire fields and must not affect canonical byte serialization.
struct IdentityName { std::uint32_t record; std::string canonical_name; };
struct IdentityPlan { std::vector<std::vector<std::uint32_t>> groups; std::vector<IdentityName> source_names; EquivalenceSelection selection; };
```
## TOBJ_PROJECT | TOBJ_DTO,VIEW | Native projection without builder
```cpp
Status project_objects(const TypeRef&, EquivalenceSelection, const IdentityPolicy&, OperationBudget&, ObjectGraph&) noexcept;
Status plan_identity(const ObjectGraph&, EquivalenceSelection, OperationBudget&, IdentityPlan&) noexcept;
```
## TW | TOBJ_DTO,CDR,COMMON | Canonical TypeObject and TypeObjectSeq bytes via CDR
```cpp
// Reuse existing CompleteXcdr2Wire/MinimalXcdr2Wire identifier codecs; exact vs prefix explicit.
// Every recursive kind, flags, extent and field value is edition-admitted before canonical encode/verify.
// All decode, canonical re-encode and graph work debit the SAME OperationBudget; no fresh phase budget.
// Public preview entry points keep their signatures; internal bounded helpers adapt to shared accounting.
Status encode_identifier(const TypeIdentifier&, TypeObjectIdlEdition, OperationBudget&, Bytes&) noexcept;
Status decode_identifier_exact(ByteView, TypeObjectIdlEdition, OperationBudget&, TypeIdentifier&) noexcept;
Status decode_identifier_prefix(ByteView, TypeObjectIdlEdition, OperationBudget&, TypeIdentifier&, std::size_t& consumed) noexcept;
Status encode_object(const TypeObject&, TypeObjectIdlEdition, OperationBudget&, Bytes&) noexcept;
Status encode_object_seq(const std::vector<TypeObject>&, TypeObjectIdlEdition, OperationBudget&, Bytes&) noexcept;
Status decode_object_exact(ByteView, TypeObjectIdlEdition, OperationBudget&, TypeObject&) noexcept;
Status decode_object_prefix(ByteView, TypeObjectIdlEdition, OperationBudget&, TypeObject&, std::size_t& consumed) noexcept;
Status decode_object_seq_exact(ByteView, TypeObjectIdlEdition, OperationBudget&, std::vector<TypeObject>&) noexcept;
Status decode_object_seq_prefix(ByteView, TypeObjectIdlEdition, OperationBudget&, std::vector<TypeObject>&, std::size_t& consumed) noexcept;
// TypeInformation is a wire DTO here, never verified identity or registry admission.
// Enable only profiles with independently established canonical size/framing rules.
Status encode_information(const TypeInformation&, TypeObjectIdlEdition, OperationBudget&, Bytes&) noexcept;
Status decode_information_exact(ByteView, TypeObjectIdlEdition, OperationBudget&, TypeInformation&) noexcept;
// Unlike the other prefix forms, TypeInformation requires a caller-supplied transport extent.
// Validate extent within ByteView; exact decode that slice; consumed changes only on success.
Status decode_information_prefix(ByteView, std::size_t transport_extent, TypeObjectIdlEdition, OperationBudget&, TypeInformation&, std::size_t& consumed) noexcept;
```
## TYPEID | TW,TOBJ_DTO | Verify identity and closure; mint immutable evidence only
```cpp
enum class OrderingEvidence { NotRequired, VerifiedSourceNames, Unproven };
struct EvidenceScope { EquivalenceSelection selection; OrderingEvidence ordering; CanonicalIdentityProfile profile; };
struct OrdinaryRecordExtent { std::uint32_t record; std::size_t canonical_body_size; };
// Internal measured sizes only, not a wire TypeIdentifierWithSize policy decision.
// Record indices belong to the immutable evidence graph. Group id has scc_index=0.
struct SccExtentEvidence {
    TypeIdentifier group;
    std::vector<OrdinaryRecordExtent> resolved_members; // ordered by scc_index 1..N
    std::size_t zero_hash_sequence_size;
    std::size_t resolved_sequence_size;
};
// Only verify_closure may mint a nonempty handle. Incomplete input is never evidence.
class VerifiedTypeEvidence final {
public:
    VerifiedTypeEvidence() noexcept = default;
    explicit operator bool() const noexcept;
    EvidenceScope scope() const noexcept;
    Status contains_root(const TypeIdentifier&, bool&) const noexcept;
    // Non-owning pointer, null for empty handle, valid only while this evidence is retained.
    const ObjectGraph* graph() const & noexcept;
    const ObjectGraph* graph() const && = delete;
    // Root-scoped ordinary graph; no SCC size inference, no copied DTO catalog.
    Status ordinary_closure(const TypeIdentifier&, OperationBudget&, std::vector<OrdinaryRecordExtent>&, std::vector<OrdinaryReferenceEdge>&) const noexcept;
    // Whole verified group only; no selection of arbitrary member as the topic root.
    // Until the group measurement proof exists, return Unsupported/InsufficientInformation.
    Status scc_extents(const TypeIdentifier& group, OperationBudget&, SccExtentEvidence&) const noexcept;
private:
    struct State { ObjectGraph graph; EvidenceScope scope; std::vector<IdentifierMapping> verified_mappings; std::vector<std::vector<std::uint32_t>> scc_groups; std::vector<OrdinaryReferenceEdge> verified_ordinary_edges; std::vector<OrdinaryRecordExtent> ordinary_extents; std::vector<SccExtentEvidence> scc_extent_evidence; };
    std::shared_ptr<const State> state_;
    friend Status verify_closure(const ParsedTypeObjectSet&, const IdentityPolicy&, OperationBudget&, VerifiedTypeEvidence&) noexcept;
};
Status verify_closure(const ParsedTypeObjectSet&, const IdentityPolicy&, OperationBudget&, VerifiedTypeEvidence&) noexcept;
Status finalize_identity(const ObjectGraph&, const IdentityPlan&, const IdentityPolicy&, OperationBudget&, ParsedTypeObjectSet&) noexcept;
// One positive proof owns/pins existing evidence; no second type model or byte cache.
class VerifiedOrdinaryMapping final {
public:
    VerifiedOrdinaryMapping() noexcept = default;
    explicit operator bool() const noexcept;
    Status roots(OperationBudget&, IdentifierMapping&) const noexcept;
    Status evidence(VerifiedTypeEvidence& complete, VerifiedTypeEvidence& minimal) const noexcept; // immutable shared handles, not new evidence
    Status find_minimal(const TypeIdentifier& complete, OperationBudget&, TypeIdentifier&) const noexcept;
private:
    struct State { VerifiedTypeEvidence complete, minimal; IdentifierMapping roots; std::vector<IdentifierMapping> mappings; };
    std::shared_ptr<const State> state_;
    friend Status verify_ordinary_mapping(const VerifiedTypeEvidence&, const VerifiedTypeEvidence&, const IdentifierMapping&, OperationBudget&, VerifiedOrdinaryMapping&) noexcept;
};
Status verify_ordinary_mapping(const VerifiedTypeEvidence& complete, const VerifiedTypeEvidence& minimal, const IdentifierMapping& roots, OperationBudget&, VerifiedOrdinaryMapping&) noexcept;
struct TypeInformationRequest { TypeIdentifier minimal_root, complete_root; std::size_t max_advertised_dependencies; };
// Paired outgoing ordinary advertisement requires a scoped positive mapping.
Status describe_information(const VerifiedOrdinaryMapping&, const TypeInformationRequest&, OperationBudget&, TypeInformation&) noexcept;
// No single-domain evidence overload for paired advertisement.
Status project_minimal(const ObjectGraph& complete, const IdentityPlan&, const IdentityPolicy&, OperationBudget&, ParsedTypeObjectSet&, std::vector<IdentifierMapping>&) noexcept;
Status verify_complete_minimal_mapping(const VerifiedTypeEvidence&, const VerifiedTypeEvidence&, const IdentifierMapping&, OperationBudget&, bool&) noexcept;
Status find_verified_minimal(const VerifiedTypeEvidence&, const TypeIdentifier& complete, OperationBudget&, TypeIdentifier&) noexcept;
Status compare_minimal_identity(const VerifiedTypeEvidence&, const TypeIdentifier&, const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, bool&) noexcept;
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
enum class NameKnowledge { Absent, FullName, HashOnly };
struct WireName { NameKnowledge knowledge; std::string full_name; std::array<std::uint8_t,4> hash; };
// False is not Unknown. Preserve source knowledge independently of raw flags.
// Existing five-field aggregate callers must explicitly populate known_mask.
enum class FlagKnowledge : std::uint8_t { Key=1, Optional=2, MustUnderstand=4, External=8, TryConstruct=16 };
struct WireFlags { bool key, optional, must_understand, external; std::uint8_t try_construct; std::uint8_t known_mask = 0; };
enum class BranchDefaultKnowledge { Absent, Present, Unknown };
struct WireCaseLabel { std::uint8_t type_kind; ScalarValue value; };
struct WireMember { MemberId id; std::uint32_t child, declaration_index; WireFlags flags; bool default_branch; std::vector<WireCaseLabel> labels; WireName name; WireDefault initial; BranchDefaultKnowledge default_knowledge = BranchDefaultKnowledge::Unknown; }; // default_branch is valid only with known provenance
struct WireLiteral { std::int32_t value; bool is_default; WireName name; BranchDefaultKnowledge default_knowledge = BranchDefaultKnowledge::Unknown; };
struct WireBitflag { std::uint32_t position; WireName name; };
struct WireBitfield { std::uint32_t position, width; std::uint8_t holder_kind; WireName name; };
struct WireNode {
    WireKind kind; std::uint8_t type_kind; WireExt extensibility;
    bool extensibility_known; WireName name;
    std::optional<std::uint32_t> base, discriminator, element, key, related;
    WireFlags discriminator_flags, element_flags, key_flags;
    std::vector<WireMember> members; std::vector<WireLiteral> literals;
    std::vector<WireBitflag> bitflags; std::vector<WireBitfield> bitfields;
    std::vector<std::uint32_t> bounds; std::uint32_t bit_bound;
    bool declaration_order_known; WireDefault initial;
    bool bounds_known = false; // zero bound means unbounded only when known
};
class WireSchema final {
public:
    explicit operator bool() const noexcept;
    // Null on empty handle; borrow only while the immutable snapshot is retained.
    const std::vector<WireNode>* nodes() const & noexcept;
    const std::vector<WireNode>* nodes() const && = delete;
    std::uint32_t root() const noexcept;
    bool same_snapshot(const WireSchema&) const noexcept; // identity of immutable validated state, not semantic equality
    // Copy/allocate only inside the Status boundary. Caller input and output preserved on failure.
    static Status validate_graph(const std::vector<WireNode>&, std::uint32_t, OperationBudget&, WireSchema&) noexcept;
private:
    struct State { std::uint32_t root; std::vector<WireNode> nodes; };
    std::shared_ptr<const State> state_;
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
// Keep the historical bool for legacy consumers: true iff strong_verdict == Assignable.
struct CompatibilityResult { Verdict verdict; bool strong; std::vector<MemberId> path; Verdict strong_verdict = Verdict::Indeterminate; };
enum class RelationView { Normal, KeyErased, KeyHolder };
enum class RelationStrength { Base, Strong };
// Explicit writer encoding is required to prove representation-dependent delimitability.
struct CompatibilityContext { AssignabilityPolicy policy; std::optional<Encoding> writer_encoding; };
// Explicit non-owning roles, call-local. No implicit conversion from WireSchema.
struct TargetSchema { const WireSchema& ref; explicit constexpr TargetSchema(const WireSchema& value) noexcept : ref(value) {} TargetSchema(const WireSchema&&) = delete; };
struct SourceSchema { const WireSchema& ref; explicit constexpr SourceSchema(const WireSchema& value) noexcept : ref(value) {} SourceSchema(const WireSchema&&) = delete; };
// Plan action and sample-failure recovery are distinct. No implicit narrowing.
enum class ConvertAction { Copy, Promote, Recurse, Default, Trim, Discard, Reject };
enum class ConstructionPolicy { Discard, UseDefault, Trim, Unknown };
enum class ConversionEdgeKind { Root, Member, Element, MapKey, MapValue, Discriminator, UnionBranch, MissingTarget, SkipSource };
struct ConversionStep { std::optional<std::uint32_t> source_node, target_node; std::optional<MemberId> source_member, target_member; ConvertAction action; std::optional<std::uint32_t> nested_plan; std::uint8_t try_construct; ConversionEdgeKind edge = ConversionEdgeKind::Member; ConstructionPolicy on_failure = ConstructionPolicy::Unknown; };
struct ConversionNode { std::uint32_t source_node; TypeRef target_type; std::vector<ConversionStep> steps; };
class ConversionPlan final {
public:
    explicit operator bool() const noexcept;
    WireSchema source() const noexcept;
    TypeRef target() const noexcept;
    std::uint32_t root() const noexcept;
    CompatibilityContext context() const noexcept;
    // Null on empty handle; borrow only while the immutable snapshot is retained.
    const std::vector<ConversionNode>* nodes() const & noexcept;
    const std::vector<ConversionNode>* nodes() const && = delete;
private:
    struct State { WireSchema source; TypeRef target; AssignabilityPolicy policy; std::uint32_t root; std::vector<ConversionNode> nodes; std::optional<Encoding> writer_encoding; };
    std::shared_ptr<const State> state_;
    friend Status compile_conversion(const TypeRef&, SourceSchema, const CompatibilityContext&, OperationBudget&, ConversionPlan&) noexcept;
};
// Reader/target first, writer/source second; one context-aware entry per operation.
// Missing writer encoding can yield Indeterminate; never infer a positive strong relation.
Status check_wire_assignability(TargetSchema target, SourceSchema source, const CompatibilityContext&, OperationBudget&, CompatibilityResult&) noexcept;
Status check_assignability(const TypeRef& target, SourceSchema source, const CompatibilityContext&, OperationBudget&, CompatibilityResult&) noexcept;
Status compile_conversion(const TypeRef& target, SourceSchema source, const CompatibilityContext&, OperationBudget&, ConversionPlan&) noexcept;
```
## COMP_EVIDENCE | COMP_NATIVE,SCHEMA_EVIDENCE | Remote evidence matching; not data execution
```cpp
// Each evidence role binds an exact root; references are call-local, never retained.
struct TargetEvidence { const VerifiedTypeEvidence& evidence; const TypeIdentifier& root; explicit TargetEvidence(const VerifiedTypeEvidence& e, const TypeIdentifier& r) noexcept : evidence(e), root(r) {} TargetEvidence(const VerifiedTypeEvidence&&, const TypeIdentifier&) = delete; TargetEvidence(const VerifiedTypeEvidence&, const TypeIdentifier&&) = delete; };
struct SourceEvidence { const VerifiedTypeEvidence& evidence; const TypeIdentifier& root; explicit SourceEvidence(const VerifiedTypeEvidence& e, const TypeIdentifier& r) noexcept : evidence(e), root(r) {} SourceEvidence(const VerifiedTypeEvidence&&, const TypeIdentifier&) = delete; SourceEvidence(const VerifiedTypeEvidence&, const TypeIdentifier&&) = delete; };
Status check_evidence(const TypeRef& target, SourceEvidence source, const CompatibilityContext&, OperationBudget&, CompatibilityResult&) noexcept;
Status check_evidence_pair(TargetEvidence target, SourceEvidence source, const CompatibilityContext&, OperationBudget&, CompatibilityResult&) noexcept;
```
## IR | WIRE_SCHEMA,COMMON | Shared semantic lowering; not byte algorithm
```cpp
enum class IROp { Primitive, String, Enum, Bitmask, Bitset, Struct, Union, Array, Sequence, Map, Alias, RecursiveRef };
struct IRMember { MemberId id; std::uint32_t source_declaration_index, child; WireFlags flags; bool default_branch; std::vector<WireCaseLabel> labels; BranchDefaultKnowledge default_knowledge = BranchDefaultKnowledge::Unknown; };
struct IRNode { IROp op; std::uint32_t source_node; std::vector<IRMember> members; std::optional<std::uint32_t> base, discriminator, element, key, related, recursive_target; std::vector<std::uint32_t> bounds; bool bounds_known = false; }; // source_node retains remaining semantic knowledge
class SerializationIR final {
public:
    static Status lower(const WireSchema&, SampleProjection, OperationBudget&, SerializationIR&) noexcept;
    explicit operator bool() const noexcept;
    WireSchema schema() const noexcept;
    SampleProjection projection() const noexcept;
    bool same_snapshot(const SerializationIR&) const noexcept;
    std::uint32_t root() const noexcept;
    // Null on empty handle; borrow only while the immutable snapshot is retained.
    const std::vector<IRNode>* nodes() const & noexcept;
    const std::vector<IRNode>* nodes() const && = delete;
private:
    struct State { WireSchema schema; SampleProjection projection; std::uint32_t root; std::vector<IRNode> nodes; };
    std::shared_ptr<const State> state_;
};
class KeyProjection final {
public:
    // Canonical KeyHash projection (1.3 §7.6.8), not a general KeyHolder type.
    // Preserve source bounds; selected nested aggregate with no explicit keys retains its members.
    // Root keyless remains distinct. Do not infer collection/union/inheritance rules from scalar fixtures.
    static Status lower(const WireSchema&, OperationBudget&, KeyProjection&) noexcept;
    explicit operator bool() const noexcept;
    bool keyless() const noexcept;
    SerializationIR ir() const noexcept;
private:
    struct State { bool keyless; SerializationIR ir; };
    std::shared_ptr<const State> state_;
};
```
## SIZE | IR,CDR | Shared maximum size and key-hash branch decision; no DAT or PSM
```cpp
Status maximum_serialized_size(const SerializationIR&, const ValidatedProfile&, OperationBudget&, SizeBound&) noexcept;
// Both operations use bare canonical XCDR2 BE projection, not writer representation.
// Legal threshold witness may establish MD5 without an exact maximum; no guessed bound.
Status maximum_key_size(const KeyProjection&, OperationBudget&, SizeBound&) noexcept;
// Decision is descriptive; executable key bindings retain the exact immutable projection and proof together.
Status decide_key_hash(const KeyProjection&, OperationBudget&, KeySizeDecision&) noexcept;
// Exact maximum and threshold proof are separate. Overflow is not Unbounded.
class SizeProof final {
public:
    SizeProof() noexcept = default;
    explicit operator bool() const noexcept;
    SerializationIR ir() const noexcept;
    ValidatedProfile profile() const noexcept;
    SizeBound maximum() const noexcept;
private:
    struct State { SerializationIR ir; ValidatedProfile profile; SizeBound maximum; };
    std::shared_ptr<const State> state_;
    friend Status prove_size(const SerializationIR&, const ValidatedProfile&, OperationBudget&, SizeProof&) noexcept;
};
Status prove_size(const SerializationIR&, const ValidatedProfile&, OperationBudget&, SizeProof&) noexcept;
```

## DYN | IR,DAT,COMP_NATIVE,CDR,SIZE | Compiled writer plan and reader layout; CDR orchestration
```cpp
enum class Opcode { Value, AggregateBegin, AggregateEnd, Member, Optional, UnionBranch, CollectionBegin, CollectionEnd, Call, Return };
enum class MemberHeaderForm { None, Xcdr1KnownLength, Xcdr1SizedExtended, Xcdr2ExplicitLength, Xcdr2Compact, Xcdr2Sized, Xcdr2ReusedNextInt };
enum class CollectionWireForm { None, FixedArray, CountedSequence, CountedMap, DelimitedArray, DelimitedSequence, DelimitedMapPrinted, DelimitedMapCounted };
struct InstructionWireRules {
    MemberHeaderForm member_header = MemberHeaderForm::None;
    CollectionWireForm collection = CollectionWireForm::None;
    bool primitive_collection = false;
    std::size_t min_element_bytes = 0; // conservative lower bound
};
using InstructionIndex = std::uint32_t;
using EntryIndex = std::uint32_t;
struct Instruction { Opcode op; std::uint32_t ir_node; std::optional<InstructionIndex> next; std::optional<MemberId> id; std::optional<EntryIndex> child_entry; std::optional<std::uint32_t> branch_table, fixed_wire_size; std::optional<std::uint8_t> length_code; InstructionWireRules rules; };
struct WireEntry { std::uint32_t ir_node; InstructionIndex first; };
struct BranchTarget { std::vector<WireCaseLabel> labels; InstructionIndex entry; bool is_default; }; // instruction in the current WireEntry
struct BranchTable { std::vector<BranchTarget> entries; std::optional<std::uint32_t> no_match_exit; };
enum class ValueAccessKind { None, RootScalar, MemberScalar, CompoundRecord, ScalarCollectionElement, PrimitiveBlock, ScalarMapEntry, CompoundMapEntry, UnionScalar, UnionDiscriminator };
struct SlotBinding { InstructionIndex instruction; std::optional<LayoutAddress> address; std::optional<std::uint32_t> conversion_node; ValueAccessKind access; std::optional<std::uint32_t> conversion_step; }; // step index scoped to conversion_node
enum class BoundAction { Access, SkipWriterValue, DefaultReaderValue };
struct BoundCall { InstructionIndex instruction; std::uint32_t target_context; };
struct BindingContextNode { EntryIndex entry; std::optional<std::uint32_t> layout_node, conversion_node; BoundAction action; std::vector<SlotBinding> slots; std::vector<BoundCall> calls; };
// Frame holds a real containing record, not a fake ID for a primitive element.
// Member/union slot is immutable binding data; collection index is call-local.
struct ExecutionFrame { std::uint32_t context; InstructionIndex pc; std::optional<std::uint64_t> instance; std::size_t collection_index, collection_count; std::optional<InstructionIndex> return_pc; };
class WirePlan final {
public:
    static Status compile(const SerializationIR&, const ValidatedProfile&, OperationBudget&, WirePlan&) noexcept;
    SizeBound maximum_size() const noexcept;
    SizeProof size_proof() const noexcept;
    explicit operator bool() const noexcept;
    ValidatedProfile profile() const noexcept;
    SerializationIR ir() const noexcept;
private:
    struct State { SerializationIR ir; ValidatedProfile profile; SizeProof proof; EntryIndex entry; std::vector<WireEntry> entries; std::vector<Instruction> instructions; std::vector<BranchTable> branches; };
    std::shared_ptr<const State> state_;
};
class DynamicEncoder final {
public:
    static Status bind(const WirePlan&, const ValueLayout&, OperationBudget&, DynamicEncoder&) noexcept;
    Status size(const NativeData&, OperationBudget&, std::size_t&) const noexcept;
    Status encode_atomic(const NativeData&, OperationBudget&, Bytes&) const noexcept;
    // Failure: written=0, bytes unspecified. External-buffer direct write requires Core support.
    Status encode_direct(const NativeData&, MutableByteView, OperationBudget&, std::size_t& written) const noexcept;
private:
    struct State { WirePlan plan; ValueLayout layout; std::uint32_t root_context; std::vector<BindingContextNode> contexts; };
    std::shared_ptr<const State> state_;
};
class DynamicTypeSupport;
class DynamicDecoder final {
public:
    Status decode_exact(ByteView, NativeData&, OperationBudget&) const noexcept;
    Status decode_bare_prefix(ByteView, NativeData&, OperationBudget&, std::size_t& consumed) const noexcept;
    Status decode_framed_prefix(ByteView, FramedExtent, NativeData&, OperationBudget&, std::size_t& consumed) const noexcept;
    // No arbitrary external NativeData staging: decoder uses target-account StagedWrite.
    // A future reusable staging capability must prove same owner/account and is not part of first scope.
private:
    friend class DynamicTypeSupport;
    // Only the support facade binds a validated writer plan admitted by its independent RX policy.
    static Status bind(const WirePlan&, const ValueLayout&, const std::optional<ConversionPlan>&, ReceiveCompatibility, OperationBudget&, DynamicDecoder&) noexcept;
    // Execution: begin_decode -> fill -> complete framing/semantic checks -> seal -> commit -> consumed.
    struct State { WirePlan writer_plan; ValueLayout reader_layout; std::optional<ConversionPlan> conversion; ReceiveCompatibility compatibility; std::uint32_t root_context; std::vector<BindingContextNode> contexts; };
    std::shared_ptr<const State> state_;
};
// Immutable per-layout key binding. No per-sample projection or schema maximum calculation.
// calculate uses only its own projection/decision/plan; no caller-supplied decision.
class BoundKeyHash final {
public:
    BoundKeyHash() noexcept = default;
    explicit operator bool() const noexcept;
    static Status bind(const KeyProjection&, const ValueLayout&, OperationBudget&, BoundKeyHash&) noexcept;
    KeySizeDecision decision() const noexcept; // valid handle precondition
    Status calculate(const NativeData&, OperationBudget&, KeyHash&) const noexcept;
private:
    struct State { KeyProjection projection; ValueLayout layout; KeySizeDecision decision; DynamicEncoder encoder; };
    std::shared_ptr<const State> state_;
};
// Historical convenience seam; not a second key engine. If retained, bind then calculate only.
// No new public exposure; consumer audit required before removal.
Status calculate_key_hash(const KeyProjection&, const NativeData&, OperationBudget&, KeyHash&) noexcept;
```
## STAT | COMMON,CDR | Host-generated typed direct CDR; no TypeRef
```cpp
template<class T> struct TypeTraits;
// Opt-in only: a generated or reviewed specialization proves the concrete candidate/publication pair.
// A specialization provides Status preflight(const T&, const T&) noexcept and
// void publish(T& target, T& candidate) noexcept; no allocation, no alias, compatible allocators.
// noexcept expression is necessary, not sufficient; unsupported T rejected before target mutation.
// First concrete candidates: bool/int32_t, independent local scalar, no-throw assignment and trivial destruction.
// Bare scalar decode uses borrowed Core input and validates complete extent before assignment.
// Extend by type-specific construction, destruction,
// allocation domain, internal nonalias and no-throw publish evidence; no arbitrary T or staging.
// Candidate only until full framing and semantic checks; publish before consumed/output success.
// Generated composite preflight validates all members and allocator domains before any target write.
// Publish uses only reviewed nonthrowing swaps/assignments; optional/union transitions require
// nonthrowing move/destruction of all participating alternatives. No generic arbitrary T swap.
template<class T> struct StaticPublishTraits { static constexpr bool supported = false; };
template<class T, MemberId Id> struct MemberTraits;
template<class T> struct StaticCodec {
    static Status size(const T&, const ValidatedProfile&, OperationBudget&, std::size_t&) noexcept;
    static Status encode_direct(const T&, const ValidatedProfile&, MutableByteView, OperationBudget&, std::size_t&) noexcept;
    static Status encode_atomic(const T&, const ValidatedProfile&, OperationBudget&, Bytes&) noexcept;
    static Status decode_exact(ByteView, const DecodePolicy&, T&, OperationBudget&) noexcept;
    static Status decode_bare_exact(ByteView, const ValidatedProfile&, T&, OperationBudget&) noexcept;
    static Status decode_framed_prefix(ByteView, FramedExtent, const DecodePolicy&, T&, OperationBudget&, std::size_t&) noexcept;
    static Status decode_bare_prefix(ByteView, const ValidatedProfile&, T&, OperationBudget&, std::size_t&) noexcept;
    // Optional reusable typed staging only for reviewed same-account, independent candidate traits.
    // Unsupported until preflight proves allocator compatibility and no alias; target unchanged.
    static Status decode_with_staging(ByteView, const DecodePolicy&, T& target, T& staging, OperationBudget&) noexcept;
};
template<class T> Status calculate_static_key_hash(const T&, OperationBudget&, KeyHash&) noexcept;
```
## FRONT_SPI | BLD_CORE,COMMON | Explicit injected source resolver and owning result
```cpp
enum class TypeSyntax { Idl, Xml, Xsd, Json };
// URI is the resolver's canonical source identity, not a type name.
struct SourceText { std::string uri, text; };
enum class SourceRequestKind { RootUri, XmlInclude, IdlQuotedInclude, IdlAngleInclude };
struct SourceRequest { SourceRequestKind kind; std::string_view referring_uri, reference; const std::vector<std::string>* include_roots; std::size_t max_bytes; }; // call-local views
// Explicit mandatory limits first; zero values have to be admitted by the provider policy (never unbounded by accident).
struct ParseLimits { std::size_t source_bytes = 0, path_bytes = 0, include_count = 0, type_count = 0, include_depth = 0; std::size_t max_session_bytes = 0, max_diagnostic_bytes = 0; std::size_t syntax_depth = 64, syntax_items = 65536, diagnostics = 32; };
// SourceBoundedDom is explicit opt-in, not a hard DOM allocation bound.
enum class ParserMemoryPolicy { AccountedPeakRequired, SourceBoundedDom };
enum class IdlInputForm { Preprocessed, RestrictedIncludes }; // no implied full preprocessor
struct ParseOptions { TypeSyntax syntax; std::vector<std::string> includes; ParseLimits limits; RootExtensibility default_ext = RootExtensibility::Appendable; IdlInputForm idl_input = IdlInputForm::Preprocessed; ParserMemoryPolicy memory = ParserMemoryPolicy::AccountedPeakRequired; };
struct Diagnostic { Status status; std::string uri, message; std::size_t line, column; };
struct ModelDocument { std::vector<TypeRef> roots; std::vector<Diagnostic> diagnostics; }; // success-only owning snapshot
struct ParseFailure { Status status; std::size_t line, column; std::array<char,256> uri; bool uri_truncated; }; // optional call-local diagnostic, bounded and nonallocating
class SourceResolver {
public:
    virtual ~SourceResolver() noexcept = default;
protected:
    SourceResolver() noexcept = default;
    SourceResolver(const SourceResolver&) = delete;
    SourceResolver& operator=(const SourceResolver&) = delete;
public:
    // New provider contract: enforce max_bytes before allocating/reading the full input;
    // canonical identity stable within a session, no retained request views.
    // Provider charges its I/O/materialization work; parser charges subsequent traversal.
    // Failure leaves SourceText unchanged; no refund of consumed work.
    virtual Status resolve_source(const SourceRequest&, OperationBudget&, SourceText&) noexcept = 0;
};
class ExternalTypeSource {
public:
    virtual ~ExternalTypeSource() noexcept = default;
protected:
    ExternalTypeSource() noexcept = default;
    ExternalTypeSource(const ExternalTypeSource&) = delete;
    ExternalTypeSource& operator=(const ExternalTypeSource&) = delete;
public:
    virtual Status load_document(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&, ParseFailure* = nullptr) const noexcept = 0;
    virtual Status load_uri(std::string_view, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&, ParseFailure* = nullptr) const noexcept = 0;
};
// Provider is injected as an owning reference into full PSM composition; no global slot.
```
## FRONT_IDL | FRONT_SPI,BLD_SCOPE | Optional IDL type frontend; no mandatory core runtime dependency
```cpp
Status parse_idl(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&, ParseFailure* = nullptr) noexcept;
```
## FRONT_XML | FRONT_SPI,BLD_SCOPE | DDS XML adapter; XSD/JSON optional profiles
```cpp
Status parse_xml(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&, ParseFailure* = nullptr) noexcept;
```
## GEN | FRONT_SPI,IR,SCHEMA_NATIVE,TOBJ_PROJECT,TYPEID,CDR,SIZE | Host code generator; shares semantic IR
```cpp
enum class CppMapping { Traditional, Modern };
enum class GenerationMode { CodecOnly, WithTypeMetadata };
struct GeneratorLimits { std::size_t types, files, output_bytes, identifier_bytes, path_bytes; };
struct GeneratorOptions {
    CppMapping mapping;
    std::string namespace_prefix;
    IdentityPolicy identity;
    std::vector<SampleProfile> profiles; // explicit, per root validated; no implicit map/header edition
    GenerationMode mode;
    GeneratorLimits limits;
};
enum class GeneratedFileKind { Types, Traits, Codec, RegistrationMetadata, Manifest };
struct GeneratedFile { std::string path, text; GeneratedFileKind kind; }; // normalized relative path, owned text
// The plan owns immutable model snapshots; host-only, never linked by generated code.
class GenerationPlan final {
public:
    GenerationPlan() noexcept = default;
    explicit operator bool() const noexcept;
    static Status compile(const ModelDocument&, const GeneratorOptions&, OperationBudget&, GenerationPlan&) noexcept;
    Status emit(OperationBudget&, std::vector<GeneratedFile>&) const noexcept;
private:
    struct State;
    std::shared_ptr<const State> state_;
};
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
struct BindingContext { Limits limits; DataAccessLimits data_limits; };
enum class BindingFailureKind { BadParameter, Precondition, Unsupported, OutOfResources, NoData, Error };
enum class BindingResultKind { ReturnCode, ReferenceOrNil, Predicate, ScalarValue };
enum class BindingOperation { General, MemberLookup, FactoryCreate, FactoryDelete, LoanAcquire, LoanReturn, ProviderLoad, WireReceive };
struct BindingErrorPolicy { BindingResultKind result; BindingOperation operation; };
struct BindingFailure { BindingFailureKind kind; Status native_status; };
// Historical result-only helper is not the new dispatch authority; audit existing consumers before removal.
Status translate_failure(Status, BindingResultKind, BindingFailure&) noexcept;
Status translate_failure(Status, BindingErrorPolicy, BindingFailure&) noexcept; // per-method nil/throw/return selection remains facade-owned
// The facade must distinguish an established semantic rejection from an opaque Core false.
// A false predicate or nil result is not a generic fallback for native failure.
// Operation-specific nil/exception contract overrides generic classification; no false result on errors.
struct FactoryEpoch { std::uint64_t context, generation; };
enum class FactoryState { Active, Retired };
class FactoryContext final {
public:
    static Status create(const BindingContext&, OperationBudget&, std::shared_ptr<FactoryContext>&) noexcept;
    ~FactoryContext() noexcept;
    FactoryContext(const FactoryContext&) = delete;
    FactoryContext& operator=(const FactoryContext&) = delete;
    FactoryEpoch epoch() const noexcept;
    FactoryState state() const noexcept;
    Status retire() noexcept; // nonallocating, idempotent admission closure
    // Admission linearization with retire; copy configured limits, never reset a caller's budget.
    Status admit(FactoryEpoch expected, BindingContext&) const noexcept;
private:
    FactoryContext() noexcept;
    struct State;
    std::shared_ptr<State> state_;
};
// PSM singleton handle is a binding-owned context adapter, not a native global TypeArena.
// Native PSM dispatch; reference copies share owner/lease, not a second sample model.
class BindingDataReference final {
public:
    explicit operator bool() const noexcept;
    // Validate/allocate destination holder first; consume source only on successful no-throw publication.
    static Status make_root(NativeData&&, OperationBudget&, BindingDataReference&) noexcept;
    Status read(const DataMemberHandle&, Kind, OperationBudget&, ScalarValue&) const noexcept;
    Status write(const DataMemberHandle&, Kind, const ScalarValue&, OperationBudget&) noexcept;
    Status loan(const DataMemberHandle&, OperationBudget&, BindingDataReference&) noexcept;
    Status loan(const DataMemberHandle&, LoanMode, OperationBudget&, BindingDataReference&) noexcept;
    Status return_loan(BindingDataReference&) noexcept;
    Status clone(OperationBudget&, BindingDataReference&) const noexcept;
    Status equals(const BindingDataReference&, OperationBudget&, bool&) const noexcept;
    Status describe(const DataMemberHandle&, OperationBudget&, RuntimeMemberInfo&) const noexcept;
    Status member_by_index(std::uint64_t, MemberLookupMode, OperationBudget&, DataMemberHandle&) noexcept;
    Status member_by_name(std::string_view, MemberLookupMode, OperationBudget&, DataMemberHandle&) noexcept;
    Status read_complex(const DataMemberHandle&, OperationBudget&, BindingDataReference&) const noexcept;
    Status write_complex(const DataMemberHandle&, const BindingDataReference&, OperationBudget&) noexcept;
    Status read_values(const DataMemberHandle&, Kind, OperationBudget&, std::vector<ValueInput>&) const noexcept;
    Status write_values(const DataMemberHandle&, Kind, const std::vector<ValueInput>&, OperationBudget&) noexcept;
    Status measure_bulk(const DataMemberHandle&, BulkRequest, std::size_t&, OperationBudget&) const noexcept;
    Status read_collection_block(const DataMemberHandle&, BulkRequest, MutableByteView, BulkResult&, OperationBudget&) const noexcept;
    Status write_collection_block(const DataMemberHandle&, BulkRequest, ByteView, OperationBudget&) noexcept;
    Status resize(const DataMemberHandle&, std::uint64_t, OperationBudget&) noexcept;
    Status erase(const DataMemberHandle&, OperationBudget&) noexcept;
    Status select_union(const DataMemberHandle&, const ValueInput&, OperationBudget&) noexcept;
    Status clear(ClearMode, const ValueSelector&, OperationBudget&) noexcept;
    Status item_count(OperationBudget&, std::size_t&) const noexcept;
    Status view_type(TypeRef&) const noexcept;
private:
    // Current binding handle indirection is distinct from single native authority; no claim of one shared_ptr.
    // Optimize only after S05 ownership/ABI and measured cost; never copy sample for reference copying.
    std::variant<std::monostate,std::shared_ptr<NativeData>,std::shared_ptr<LoanLease>> owner_;
};
```
## API_TRAD | API_COMMON | Independent Traditional PSM; exact Annex C mapping gate open
```cpp
// Source candidates: audit/TRADITIONAL_SIGNATURES.tsv (182 records); R2.3 per-method overlay.
// Standalone owns its public reference/allocator/error ABI. Vendor ABI is not imported.
// Existing preview is preserved; standalone public ref/allocator/error mapping still needs exact normative validation.
struct TraditionalTypeReference { TypeRef native; };
struct TraditionalDataReference { BindingDataReference native; };
// Annex C methods delegate to API_COMMON/BLD_CORE/VIEW; no Modern dependency.
// Internal projection seams, not final _ptr/_var signatures. Do not expose native pointers.
Status project_traditional_type(const TypeRef&, OperationBudget&, TraditionalTypeReference&) noexcept;
Status project_traditional_data(const BindingDataReference&, OperationBudget&, TraditionalDataReference&) noexcept;
```
## API_MODERN | API_COMMON | Independent Modern PSM; official archive audit open
```cpp
// Historical source-level candidates: audit/MODERN_SIGNATURES.ko.md; R2.3 73-entry overlay.
// Standalone owns Reference/delegate and exception ABI; vendor ABI is not imported.
// 2012 Reference/DELEGATE mapping is independent of Annex C.
struct ModernTypeDelegate { TypeRef native; };
struct ModernDataDelegate { BindingDataReference native; };
// 2012 value() wrappers use common typed access. Additional operations explicit extensions.
// Delegate storage pins borrowed name/member/annotation views; exact standalone Reference ABI pending S05-A/B/C.
Status project_modern_type(const TypeRef&, OperationBudget&, ModernTypeDelegate&) noexcept;
Status project_modern_data(const BindingDataReference&, OperationBudget&, ModernDataDelegate&) noexcept;
```
## API_INTEROP | API_TRAD,API_MODERN | Optional explicit interop, not required by either PSM
```cpp
// Existing BindingInteropAccess retained: same immutable TypeRef provenance.
// Explicit type projections only; no TypeObject import or byte serialization dependency.
// Nil maps to nil; nonnil retains the exact immutable native snapshot.
Status to_traditional(const ModernTypeDelegate&, OperationBudget&, TraditionalTypeReference&) noexcept;
Status to_modern(const TraditionalTypeReference&, OperationBudget&, ModernTypeDelegate&) noexcept;
// Cross-PSM mutable data/loan aliasing is not part of this extension.
```
## API_INTEROP_FULL | API_INTEROP,TOBJ_IMPORT,TW,TYPEID | Optional verified Complete receive and dual PSM extension composition
```cpp
class VerifiedCompleteType final {
public:
    VerifiedCompleteType() noexcept = default;
    static Status receive(const ParsedTypeObjectSet&, const TypeIdentifier&, const IdentityPolicy&, OperationBudget&, VerifiedCompleteType&) noexcept;
    TypeRef model_type() const noexcept;
    explicit operator bool() const noexcept;
private:
    struct State { TypeRef native; VerifiedTypeEvidence evidence; TypeIdentifier root; };
    std::shared_ptr<const State> state_;
};
// Existing dual PSM projection extension is implemented by API_INTEROP, using model_type().
// Receive validates requested Complete root/scope and semantic import before publication.
// Neither PSM nor this extension authenticates peer identity or missing source witnesses.
```

## API_TRAD_FULL | API_TRAD,TOBJ_IMPORT,FRONT_SPI | Traditional explicit provider/import composition; backend injected
```cpp
class TraditionalFullContext final {
public:
    static Status create(std::shared_ptr<FactoryContext>, std::shared_ptr<const ExternalTypeSource>, std::shared_ptr<SourceResolver>, const ParseOptions&, OperationBudget&, TraditionalFullContext&) noexcept;
    Status load_uri(std::string_view, OperationBudget&, ModelDocument&, ParseFailure* = nullptr) const noexcept;
    Status load_document(const SourceText&, OperationBudget&, ModelDocument&, ParseFailure* = nullptr) const noexcept;
    Status import_type(const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, TypeRef&) const noexcept;
private:
    // Both full facades delegate to one private composition implementation, without cross-PSM dependency.
    struct State;
    std::shared_ptr<const State> state_;
};
```
## API_MODERN_FULL | API_MODERN,TOBJ_IMPORT,FRONT_SPI | Modern explicit provider/import composition; backend injected
```cpp
class ModernFullContext final {
public:
    static Status create(std::shared_ptr<FactoryContext>, std::shared_ptr<const ExternalTypeSource>, std::shared_ptr<SourceResolver>, const ParseOptions&, OperationBudget&, ModernFullContext&) noexcept;
    Status load_uri(std::string_view, OperationBudget&, ModelDocument&, ParseFailure* = nullptr) const noexcept;
    Status load_document(const SourceText&, OperationBudget&, ModelDocument&, ParseFailure* = nullptr) const noexcept;
    Status import_type(const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, TypeRef&) const noexcept;
private:
    // Both full facades delegate to one private composition implementation, without cross-PSM dependency.
    struct State;
    std::shared_ptr<const State> state_;
};
```
## LOOK | TYPEID | Verified immutable evidence, SCC atomicity, bounded pagination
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
## REGISTRY | LOOK,VIEW,TOBJ_PROJECT,TYPEID,SUP_COMMON | Participant-scoped registration and pinning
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
## SUP_COMMON | COMMON | Neutral common TypeSupport execution; no model or DDS entities
```cpp
template<class T> class StaticTypeSupport;
class DynamicTypeSupport;
class TypeSupport;
class TypeRegistry; // local binding identity authority, no reverse include
// Internal synchronous nonescaping lvalue borrows; only trusted typed adapters can mint.
// Binding pin is not sample ownership. Caller retains stable sample and excludes concurrent access,
// move/reset/delete/rebind throughout one synchronous operation scope (mint, use, discard).
// Do not retain beyond that scope or capture asynchronously. Public persistent handles must own/pin sample lifetime.
// A support binding identity is local provenance, NOT a wire TypeIdentifier.
class ConstSampleRef final {
public:
    ConstSampleRef() noexcept = default;
private:
    const void* address_ = nullptr;
    std::shared_ptr<const void> binding_;
    friend class TypeSupport;
    template<class T> friend class StaticTypeSupport;
    friend class DynamicTypeSupport;
};
class SampleRef final {
public:
    SampleRef() noexcept = default;
private:
    void* address_ = nullptr;
    std::shared_ptr<const void> binding_;
    friend class TypeSupport;
    template<class T> friend class StaticTypeSupport;
    friend class DynamicTypeSupport;
};
class OwnedSample final {
public:
    OwnedSample() noexcept = default;
    OwnedSample(OwnedSample&&) noexcept = default;
    OwnedSample& operator=(OwnedSample&&) noexcept; // release old sample before its binding/module pin
    OwnedSample(const OwnedSample&) = delete;
    OwnedSample& operator=(const OwnedSample&) = delete;
    explicit operator bool() const noexcept;
private:
    // Allocator-aware deleter is installed at creation and retained through destruction.
    // Destruction order: sample before binding state.
    std::shared_ptr<const void> binding_;
    std::shared_ptr<void> sample_;
    friend class TypeSupport;
    template<class T> friend class StaticTypeSupport;
    friend class DynamicTypeSupport;
};
// Diagnostic rendering is explicit and bounded, not XML/JSON exchange or implicit logging.
struct PrintOptions { std::size_t max_output_bytes, max_collection_elements, max_depth; };
class PrintSink {
public:
    virtual ~PrintSink() noexcept = default;
protected:
    PrintSink() noexcept = default;
    PrintSink(const PrintSink&) = delete;
    PrintSink& operator=(const PrintSink&) = delete;
public:
    virtual Status write(std::string_view) noexcept = 0; // synchronous; I/O may be partial on failure
};
// Internal common execution interface. Public DDS PSM names/signatures are separate.
class TypeSupport {
public:
    virtual ~TypeSupport() noexcept = default;
    virtual std::string_view get_type_name() const noexcept = 0; // valid handle; stable backing state
    virtual Status get_profile(ValidatedProfile&) const noexcept = 0;
    virtual Status is_keyed(bool&) const noexcept = 0;
    virtual Status get_serialized_sample_size(const ConstSampleRef&, OperationBudget&, std::size_t&) const noexcept = 0;
    virtual Status get_serialized_sample_max_size(SizeBound&) const noexcept = 0;
    virtual Status serialize(const ConstSampleRef&, OperationBudget&, Bytes&) const noexcept = 0;
    // Failure: written=0; entire caller span unchanged. May use scratch/copy; no zero-copy promise.
    virtual Status serialize_into(const ConstSampleRef&, MutableByteView, OperationBudget&, std::size_t& written) const noexcept = 0;
    virtual Status deserialize(ByteView, const SampleRef&, OperationBudget&) const noexcept = 0;
    virtual Status get_key_hash(const ConstSampleRef&, OperationBudget&, KeyHash&) const noexcept = 0;
    virtual Status create_data(OperationBudget&, OwnedSample&) const noexcept = 0;
    virtual Status copy_data(const ConstSampleRef&, const SampleRef&, OperationBudget&) const noexcept = 0;
    virtual Status data_to_string(const ConstSampleRef&, const PrintOptions&, OperationBudget&, std::string&) const noexcept = 0;
    Status print_data(const ConstSampleRef&, const PrintOptions&, PrintSink&, OperationBudget&) const noexcept;
    Status delete_data(OwnedSample&) const noexcept;
    Status borrow_data(const OwnedSample&, ConstSampleRef&) const noexcept;
    Status borrow_data(OwnedSample&, SampleRef&) const noexcept;
    Status borrow_data(const OwnedSample&&, ConstSampleRef&) const = delete;
    Status borrow_data(OwnedSample&&, SampleRef&) const = delete;
protected:
    TypeSupport() noexcept = default;
    // Concrete immutable execution handles may copy their shared state; no public base assignment.
    TypeSupport(const TypeSupport&) noexcept = default;
    TypeSupport& operator=(const TypeSupport&) noexcept = default;
    TypeSupport(TypeSupport&&) noexcept = default;
    TypeSupport& operator=(TypeSupport&&) noexcept = default;
    friend class TypeRegistry;
    virtual std::shared_ptr<const void> binding_identity() const noexcept = 0;
};
```

## SUP_STATIC | STAT,SUP_COMMON | Minimal static support; registration adapter separate
```cpp
template<class T> class StaticTypeSupport final : public TypeSupport {
public:
    // Mutation/deserialization and copy_data require the same reviewed StaticPublishTraits<T> as STAT.
    // Do not admit arbitrary T to a strong-guarantee TypeSupport if typed publication is unproved.
    static Status create(const ValidatedProfile&, const DecodePolicy&, OperationBudget&, StaticTypeSupport&) noexcept;
    explicit operator bool() const noexcept;
    Status borrow_sample(const T&, ConstSampleRef&) const noexcept;
    Status borrow_sample(T&, SampleRef&) const noexcept;
    Status borrow_sample(const T&&, ConstSampleRef&) const = delete;
    Status borrow_sample(T&&, SampleRef&) const = delete;
    std::string_view get_type_name() const noexcept override;
    Status get_profile(ValidatedProfile&) const noexcept override;
    Status is_keyed(bool&) const noexcept override;
    Status get_serialized_sample_size(const ConstSampleRef&, OperationBudget&, std::size_t&) const noexcept override;
    Status get_serialized_sample_max_size(SizeBound&) const noexcept override;
    Status serialize(const ConstSampleRef&, OperationBudget&, Bytes&) const noexcept override;
    // Failure: written=0; entire caller span unchanged.
    Status serialize_into(const ConstSampleRef&, MutableByteView, OperationBudget&, std::size_t&) const noexcept override;
    Status deserialize(ByteView, const SampleRef&, OperationBudget&) const noexcept override;
    Status get_key_hash(const ConstSampleRef&, OperationBudget&, KeyHash&) const noexcept override;
    Status create_data(OperationBudget&, OwnedSample&) const noexcept override;
    Status copy_data(const ConstSampleRef&, const SampleRef&, OperationBudget&) const noexcept override;
    Status data_to_string(const ConstSampleRef&, const PrintOptions&, OperationBudget&, std::string&) const noexcept override;
    // Preserve existing typed direct APIs for codec-only consumers.
    static Status data_to_string(const T&, const PrintOptions&, OperationBudget&, std::string&) noexcept;
    static std::string_view type_name() noexcept;
    static Status size(const T&, const ValidatedProfile&, OperationBudget&, std::size_t&) noexcept;
    static Status serialize(const T&, const ValidatedProfile&, OperationBudget&, Bytes&) noexcept;
    // Bounded caller span; failure written=0 and entire caller span unchanged; no direct Core/zero-copy promise.
    static Status serialize_into(const T&, const ValidatedProfile&, MutableByteView, OperationBudget&, std::size_t& written) noexcept;
    static Status deserialize(ByteView, const DecodePolicy&, T&, OperationBudget&) noexcept;
    // Bare exact rejects trailing bytes; prefix reports consumed only on success. Explicit RX profile.
    static Status deserialize_bare_exact(ByteView, const ValidatedProfile&, T&, OperationBudget&) noexcept;
    static Status deserialize_bare_prefix(ByteView, const ValidatedProfile&, T&, OperationBudget&, std::size_t& consumed) noexcept;
    // Historical design spelling: exact semantics only; retain solely if consumer audit requires it.
    static Status deserialize_bare(ByteView, const ValidatedProfile&, T&, OperationBudget&) noexcept;
    static Status deserialize_framed_prefix(ByteView, FramedExtent, const DecodePolicy&, T&, OperationBudget&, std::size_t& consumed) noexcept;
    static Status key_hash(const T&, OperationBudget&, KeyHash&) noexcept;
private:
    std::shared_ptr<const void> binding_identity() const noexcept override;
    struct State { ValidatedProfile profile; DecodePolicy decode; SizeBound maximum; bool keyed; };
    std::shared_ptr<const State> state_;
};
```
## SUP_DYNAMIC | DYN,SCHEMA_NATIVE,SUP_COMMON | Dynamic support composition
```cpp
// profile is transmit selection; decode has independent bounded framed IDs and explicit bare profiles.
// create validates and prebinds both RX sets against the schema; empty sets disable those receive paths.
struct DynamicSupportOptions { ValidatedProfile profile; DecodePolicy decode; bool prepare_key_hash; std::optional<DataAccessLimits> default_data_limits; };
class DynamicTypeSupport final : public TypeSupport {
public:
    // Native codec facade only; identity/advertisement preparation belongs to DDS_COMPOSE.
    static Status create(const TypeRef&, const DynamicSupportOptions&, OperationBudget&, DynamicTypeSupport&) noexcept;
    explicit operator bool() const noexcept;
    TypeRef type() const noexcept;
    ValueLayout layout() const noexcept;
    ValidatedProfile profile() const noexcept;
    Status create_sample(DataAccessLimits, OperationBudget&, NativeData&) const noexcept;
    Status create_sample(const InitialValues&, DataAccessLimits, OperationBudget&, NativeData&) const noexcept;
    Status size(const NativeData&, OperationBudget&, std::size_t&) const noexcept;
    SizeBound maximum_size() const noexcept;
    Status serialize(const NativeData&, OperationBudget&, Bytes&) const noexcept;
    // Failure: written=0; entire caller span unchanged.
    Status serialize_into(const NativeData&, MutableByteView, OperationBudget&, std::size_t& written) const noexcept;
    Status deserialize(ByteView, NativeData&, OperationBudget&) const noexcept; // framed exact; admitted receive profile, not transmit profile
    Status deserialize_framed_prefix(ByteView, FramedExtent, NativeData&, OperationBudget&, std::size_t& consumed) const noexcept;
    Status deserialize_bare_exact(ByteView, const ValidatedProfile& receive_profile, NativeData&, OperationBudget&) const noexcept;
    Status deserialize_bare_prefix(ByteView, const ValidatedProfile& receive_profile, NativeData&, OperationBudget&, std::size_t& consumed) const noexcept;
    Status bind_reader(const WirePlan& writer, const ConversionPlan&, OperationBudget&, DynamicDecoder&) const noexcept; // validate exact writer/profile/projection, target layout and conversion context before private bind
    Status key_hash(const NativeData&, OperationBudget&, KeyHash&) const noexcept;
    Status data_to_string(const NativeData&, const PrintOptions&, OperationBudget&, std::string&) const noexcept;
    Status borrow_sample(const NativeData&, ConstSampleRef&) const noexcept;
    Status borrow_sample(NativeData&, SampleRef&) const noexcept;
    Status borrow_sample(const NativeData&&, ConstSampleRef&) const = delete;
    Status borrow_sample(NativeData&&, SampleRef&) const = delete;
    std::string_view get_type_name() const noexcept override;
    Status get_profile(ValidatedProfile&) const noexcept override;
    Status is_keyed(bool&) const noexcept override;
    Status get_serialized_sample_size(const ConstSampleRef&, OperationBudget&, std::size_t&) const noexcept override;
    Status get_serialized_sample_max_size(SizeBound&) const noexcept override;
    Status serialize(const ConstSampleRef&, OperationBudget&, Bytes&) const noexcept override;
    // Failure: written=0; entire caller span unchanged.
    Status serialize_into(const ConstSampleRef&, MutableByteView, OperationBudget&, std::size_t&) const noexcept override;
    Status deserialize(ByteView, const SampleRef&, OperationBudget&) const noexcept override;
    Status get_key_hash(const ConstSampleRef&, OperationBudget&, KeyHash&) const noexcept override;
    Status create_data(OperationBudget&, OwnedSample&) const noexcept override;
    Status copy_data(const ConstSampleRef&, const SampleRef&, OperationBudget&) const noexcept override;
    Status data_to_string(const ConstSampleRef&, const PrintOptions&, OperationBudget&, std::string&) const noexcept override;
private:
    std::shared_ptr<const void> binding_identity() const noexcept override;
    // Framed and bare entries are distinct by exact validated profile, never inferred from TX.
    struct ReceivePlan { ValidatedProfile profile; DynamicDecoder decoder; };
    struct State { TypeRef type; ValueLayout layout; ValidatedProfile profile; DecodePolicy decode; WirePlan plan; DynamicEncoder encoder; std::vector<ReceivePlan> receive_plans; std::optional<BoundKeyHash> key; bool keyless; std::string type_name; std::optional<DataAccessLimits> default_data_limits; };
    std::shared_ptr<const State> state_;
};
```
## SUP_CONVERT | DAT,STAT,COMP_NATIVE,SCHEMA_NATIVE | Explicit static/dynamic bridge
```cpp
// T must provide reviewed typed access/semantic metadata; no sizeof(T) or wire roundtrip.
// Same semantic type only in the first bridge; evolution requires an explicit separate conversion contract.
// from_native_data uses a private typed candidate and the reviewed StaticPublishTraits<T> preflight/publication; no partial target mutation.
template<class T> Status to_native_data(const T&, NativeData&, OperationBudget&) noexcept;
template<class T> Status from_native_data(const NativeData&, T&, OperationBudget&) noexcept;
```
## MATCH | LOOK,COMP_EVIDENCE | DDS consistency policy and pending revision check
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
## DDS_COMPOSE | SUP_STATIC,SUP_DYNAMIC,MATCH,REGISTRY,TOBJ_IMPORT,SUP_CONVERT | DDS product wiring; optional built-in types registration
```cpp
// Compose owns the optional TypeObject/registration dependencies, not native codecs.
// A prepared value is not registration authority; registry revalidates native-root correspondence.
struct TypeAdvertisement {
    TypeRef native;
    TypeIdentifier complete_root, minimal_root;
    VerifiedTypeEvidence complete, minimal;
    VerifiedOrdinaryMapping ordinary_mapping;
    TypeInformation information;
};
Status prepare_type_advertisement(const TypeRef&, const IdentityPolicy&, std::size_t max_advertised_dependencies, OperationBudget&, TypeAdvertisement&) noexcept;
// Static codec correspondence is supplied by a reviewed local product adapter,
// not inferred from a hash, name, sizeof(T), or untrusted metadata.
// Metadata preparation only; standalone typed correspondence proof and registration remain S05-A/D.
struct StaticTypeAdvertisement {
    VerifiedOrdinaryMapping mapping;
    TypeInformation information;
};
Status prepare_static_advertisement(const VerifiedOrdinaryMapping&, std::size_t max_advertised_dependencies, OperationBudget&, StaticTypeAdvertisement&) noexcept;
// Standard get_type() projection for a static type is explicit/lazy, never a codec prerequisite.
// Adapter must first validate correspondence with its local typed metadata.
Status project_static_type(const VerifiedOrdinaryMapping&, OperationBudget&, TypeRef&) noexcept;
// Standalone public PSM logical contracts; exact self-owned ref/ReturnCode and seam remain S05-A/B/D.
// Actual external product ABI is deferred S05-F.
// These names are design-only to avoid collisions with the neutral execution classes.
// Narrow composition boundary, not a new DDS participant, registry or history cache.
// Composition only; registry owns participant identity, generation, names and execution pins.
// Private copy of concrete final support prevents rebinding through a mutable external alias.
class ParticipantRegistration final {
public:
    static Status create(std::shared_ptr<TypeRegistry>, OperationBudget&, ParticipantRegistration&) noexcept;
    Status register_dynamic(std::string_view, const DynamicTypeSupport&, const TypeAdvertisement&, OperationBudget&, RegistrationToken&) noexcept;
    template<class T> Status register_static(std::string_view, const StaticTypeSupport<T>&, const StaticTypeAdvertisement&, OperationBudget&, RegistrationToken&) noexcept;
    // Both methods validate exact typed/native correspondence, then submit trusted immutable copies.
    Status unregister_type(RegistrationToken, OperationBudget&) noexcept;
    Status pin_endpoint(RegistrationToken, OperationBudget&, EndpointSupportLease&) noexcept;
private:
    std::shared_ptr<TypeRegistry> registry_;
};
class PublicSupportContext; // explicit factory configuration; no global provider or transport
class PublicTypeSupport {
public:
    virtual ~PublicTypeSupport() noexcept = default;
protected:
    PublicTypeSupport() noexcept = default;
    PublicTypeSupport(const PublicTypeSupport&) = delete;
    PublicTypeSupport& operator=(const PublicTypeSupport&) = delete;
public:
    virtual Status register_type(ParticipantRegistration&, std::string_view, OperationBudget&) noexcept = 0;
    virtual std::string_view get_type_name() const noexcept = 0;
    virtual Status get_type(OperationBudget&, TypeRef&) const noexcept = 0;
    virtual std::shared_ptr<const TypeSupport> execution() const noexcept = 0;
    Status print_data(const ConstSampleRef&, const PrintOptions&, PrintSink&, OperationBudget&) const noexcept;
};
template<class T> class PublicFooTypeSupport : public PublicTypeSupport {
public:
    // T publication follows the concrete typed strong-guarantee contract; NativeData specialization uses DAT authority.
    virtual Status create_sample(const NativeData& src, OperationBudget&, T& out) const noexcept = 0;
    virtual Status create_dynamic_sample(const T& src, OperationBudget&, NativeData& out) const noexcept = 0;
};
class PublicDynamicTypeSupport : public PublicFooTypeSupport<NativeData> {
public:
    static Status create_type_support(const TypeRef&, PublicSupportContext&, OperationBudget&, std::shared_ptr<PublicDynamicTypeSupport>&) noexcept;
    static Status delete_type_support(std::shared_ptr<PublicDynamicTypeSupport>&) noexcept;
};
// A09 adapter-only attachment. No NativeData representation change or extra history cache.
// Immutable snapshot owns both bytes and exact profile plus one retained-capacity reservation.
struct AttachmentLimits { std::size_t max_retained_bytes, max_live_snapshots; };
struct AttachmentAccount;
struct AttachmentSnapshot;
class CdrBufferLease final {
public:
    CdrBufferLease() noexcept = default;
    explicit operator bool() const noexcept;
    ByteView view() const & noexcept; // immutable bytes, valid only while this lease is retained
    ByteView view() const && = delete;
    Status get_profile(ValidatedProfile&) const noexcept; // from the same immutable snapshot
private:
    friend class CdrSampleAttachment;
    std::shared_ptr<const AttachmentSnapshot> snapshot_;
};
class CdrSampleAttachment final {
public:
    CdrSampleAttachment() noexcept = default;
    CdrSampleAttachment(CdrSampleAttachment&&) noexcept;
    CdrSampleAttachment& operator=(CdrSampleAttachment&&) noexcept;
    CdrSampleAttachment(const CdrSampleAttachment&) = delete;
    CdrSampleAttachment& operator=(const CdrSampleAttachment&) = delete;
    static Status create(AttachmentLimits, OperationBudget&, CdrSampleAttachment&) noexcept;
    // Reserve peak old pinned + new capacity before copy; profile/extent validated, payload unverified.
    Status set_cdr_buffer(ByteView, const ValidatedProfile&, OperationBudget&) noexcept;
    Status get_cdr_buffer(CdrBufferLease&) const noexcept; // both bytes and profile captured by lease
    void clear() noexcept; // old leases remain valid and charged until last release
private:
    std::shared_ptr<AttachmentAccount> account_;
    std::shared_ptr<const AttachmentSnapshot> current_;
};
// CDR conversion is not attachment. Existing TypeSupport execution methods are the authority.
Status to_cdr_buffer(const TypeSupport&, const ConstSampleRef&, OperationBudget&, Bytes&) noexcept;
Status from_cdr_buffer(const TypeSupport&, ByteView, const SampleRef&, OperationBudget&) noexcept;
enum class BuiltinTypeKind { String, KeyedString, Bytes, KeyedBytes };
struct BuiltinTypeDefinition { BuiltinTypeKind kind; std::string physical_name; TypeRef native; TypeIdentifier root; VerifiedTypeEvidence evidence; };
struct BuiltinTypeSet { std::array<BuiltinTypeDefinition,4> types; };
// Metadata-only historic path; not sufficient evidence for an executable DDS built-in registration.
Status register_builtin_types(TypeRegistry&, const BuiltinTypeSet&, OperationBudget&, std::vector<RegistrationToken>&) noexcept;
// DDS participant enable is the owning lifecycle boundary; no partial publication.
```
