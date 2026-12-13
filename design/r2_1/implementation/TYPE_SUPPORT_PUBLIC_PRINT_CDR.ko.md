# DDS-XTypes TypeSupport 공개 API, print_data 및 CDR 버퍼 경계

부모 f1f52c9202f23697e98aadb5d23d5a51ce956d5e. 최신 사용자 지시: print_data 및 공개 표준 API 전부 제공. 기존 [공통 TypeSupport](TYPE_SUPPORT_COMMON.ko.md)와 [resource contract](RESOURCE_FAILURE_CONTRACT.ko.md) 보강. A09 buffer design partial. 11개 관리 모듈, 활성 41/87 (외부 CDR 포함), no new dependency. 신규 브랜드 중립 명칭 준수. 설계만, 제품/고정 Core/CMake 변경 및 compile/test 없음.

## 1. 정확한 표준 API 배치

OMG DDS-XTypes 1.3 formal/2020-02-04 §7.6.6.1 (pp.233–235, Tables 63–65, Fig.32; Annex C p.294) 원문 텍스트 재확인: https://www.omg.org/spec/DDS-XTypes/1.3/PDF. PDF page screenshot tool 실패, text evidence only. DDS 1.4 §2.2.2.3.6 기준 기존 감사 유지. RTI 7.7 Traditional references: https://community.rti.com/static/documentation/connext-dds/current/doc/api/connext_dds/api_cpp/structFooTypeSupport.html and https://community.rti.com/static/documentation/connext-dds/current/doc/api/connext_dds/api_cpp/classDDSDynamicDataTypeSupport.html ; static void FooTypeSupport::print_data(const Foo*), void DDSDynamicDataTypeSupport::print_data(const DDS_DynamicData*) const. print is vendor extension, not OMG normative operation.

| public logical interface | exact operation names |
|---|---|
| TypeSupport | register_type, get_type_name, get_type |
| FooTypeSupport | inherits TypeSupport; create_sample(src DynamicData), create_dynamic_sample(src Foo) |
| DynamicTypeSupport | specialization FooTypeSupport<DynamicData>; static create_type_support(type), delete_type_support(support) |

All applicable functions appear on public type support via inheritance, not every function in the abstract base. The public object delegates to existing common execution handle. Internal TypeSupport remains neutral, no participant or type metadata required for codec-only use. Design names PublicTypeSupport, PublicFooTypeSupport<T>, PublicDynamicTypeSupport are logical adapters, not published C++ PSM names. ParticipantRegistration and PublicSupportContext are opaque seams awaiting actual DDS Core injection; no invented global or participant model. Internal Status/TypeRef/NativeData/out and operation budget in declarations are design bridges, not claims of OMG signatures; map to exact PSM references/ReturnCode/nil and factory static entry in S05. Public execution() is internal glue, not an OMG public operation. No separate duplicate registration/codec; existing Core registration/endpoint pins, SUP_CONVERT, immutable verified metadata and derived execution state reuse.

create_sample(src) must reject nil or incompatible type; previous same-semantic-type SUP_CONVERT only is a restricted slice, not full compatibility conformance. Compatible nonidentical sources require explicit direction target←source and validated conversion via existing COMP/DAT path; do not silently reject all compatible sources as normative compliant. create_dynamic_sample creates independent DynamicData and nil handling per binding. DynamicTypeSupport inherits both conversions with Foo=DynamicData; implement compatible copy/convert not alias. Dynamic factory rejects nil/nested, retains immutable snapshot independent of source changes. delete nil success; previously deleted detectable maps RETCODE_ALREADY_DELETED, unexpected maps RETCODE_ERROR, actual mapping S05. Public deletion releases handle/factory authority; endpoint holds independent execution state/pin, actual lifecycle preconditions remain S05. get_type for static can project verified Complete or approved local declaration metadata lazily, not mandatory during serialize. Repeated same registration idempotent per prior contract. Public API completeness at declaration-name level only; no implementation/conformance claim.

```mermaid
classDiagram
 class PublicTypeSupport {
  +register_type()
  +get_type_name()
  +get_type()
  +print_data()
 }
 class PublicFooTypeSupport~T~ {
  +create_sample()
  +create_dynamic_sample()
 }
 class PublicDynamicTypeSupport {
  +create_type_support()
  +delete_type_support()
 }
 class TypeSupport {
  +serialize()
  +deserialize()
  +data_to_string()
  +print_data()
 }
 PublicTypeSupport <|-- PublicFooTypeSupport
 PublicFooTypeSupport <|-- PublicDynamicTypeSupport
 PublicTypeSupport --> TypeSupport : one shared execution binding
 TypeSupport <|-- StaticTypeSupport
 TypeSupport <|-- DynamicTypeSupport
```

## 2. print_data and data_to_string

Common execution TypeSupport::data_to_string virtual and print_data nonvirtual, common PrintOptions / PrintSink. Derived static renderer uses typed TypeTraits/member access (generated later by ddsgen or hand-authored fixture), no dynamic conversion or CDR serialization. Dynamic uses native layout/ConstBoundAccess and same existing snapshot/loan authority; do not traverse raw addresses. No new TXT dependency; diagnostic text is not XML/JSON serialization or standard wire representation. Public wrapper forwards to execution; RTI-style Traditional void print_data(T*) and instance print_data(DynamicData*) default stdout compatibility wrappers planned, report failures via documented binding diagnostic (not silent). Modern overload/stream adapter optional. Exact output not claimed RTI-identical.

Default candidate rendering: deterministic declared member order, explicit type/member name, quoted escaped strings and chars, signed/unsigned numeric values, enum symbolic + numeric where known, optional absent distinct from empty, union discriminator + active branch, bitmask/bitset, collection/array/map with stable map order via typed semantic key ordering where supported. Nonfinite float, Float128 and unknown value display unambiguous; unsupported representation returns Unsupported rather than fabricated value. Escape control/newline, UTF8/UTF16 conversion under existing validation policy; no raw terminal control or unbounded string. Bounds max_output_bytes/max_collection_elements/max_depth + shared budget, checked before appends/traversal, no hidden default unlimited; excessive output fails unchanged by default (optional explicit truncation later, no silent truncation). No implicit logging or stdout inside runtime codec; no sensitive sample data printed unless application invokes function. No allocation or virtual per member in normal write/read; printing path separate. Format complete in bounded owning string, publish by swap after success. print_data renders then calls sink once; sink may partially write on I/O failure, returns status, does not claim external I/O rollback. Optional stdout wrapper uses caller-side serialization; no locks around callbacks, no sample mutation. Missing traits fail Unsupported. Reuse existing typed access and text escaping helpers where compatible. Actual default formatting/locale and vendor exact signature deferred S05.

```mermaid
sequenceDiagram
 participant A as Application
 participant T as TypeSupport
 participant R as Typed renderer
 participant S as PrintSink
 A->>T: print_data(sample,options,budget,sink)
 T->>R: validate ref and render bounded text
 alt render success
 R-->>T: complete text
 T->>S: write once
 S-->>A: success or I/O failure
 else render failure
 R-->>A: error; sink not called
 end
```

## 3. CDR adapter and copy ownership (A09)

Pinned dds-cdr f9363e7a68124da5746da2ca1a2cc6383116c353 include/dds/cdr/CdrBuffer.h rechecked:
- borrow_input(const uint8_t*, size_t) read-only no copy, caller lifetime/immutability, no overlap with internal owned capacity. input_data/input_size rather than bytes() in borrowed mode.
- load copies input, reserve_output(capacity) owned storage; reset_output retains capacity; release_storage frees it.
- exchange_output(std::vector<uint8_t>&) swaps completed owned sample and caller vector; idle append position only, borrowed denied; no copy/allocation, previous caller contents discarded on success. Output vector/CRT allocator and alias lifetime must match approved product ABI. No general borrowed writable buffer. Do not call nonexisting borrow_output.
- set_string_validation(Strict) and configure_decode_budgets for untrusted input, profile/extent must match bound CDR version/endian. ReadTransaction only restores stream not target. Current outer reservation and stage contracts remain.

| API | meaning / copy policy |
|---|---|
| to_cdr_buffer | execution.serialize, owned output atomic; encode in owned Core buffer, exchange_output at final success if same vector/allocator ABI; otherwise checked copy |
| from_cdr_buffer | execution.deserialize exact, read-only borrow synchronous, stage target; no mandatory input copy if immutable lifetime proven |
| serialize_into | caller span, no general Core write-borrow; encode temporary owned, check length/capacity/no alias, one final copy, written=0 failure |
| set_cdr_buffer | optional explicit CdrSampleAttachment, copy raw input into immutable owned bytes before publish; validate profile and basic extent/header agreement, not semantic proof |
| get_cdr_buffer | retrieve owning immutable CdrBufferLease, no reserialization; view valid while lease held; prior lease remains valid after attachment replacement/clear |
| raw CDR pass-through | not yet enabled for DDS writer solely because set succeeded; must prove writer type/projection/profile/extent/options, key and payload validity, authorization and Core lifetime |

Attachment is a small optional adapter, not a second DynamicData implementation or global history cache. No attached state stored in native DynamicData; cannot mutate bytes or silently use stale decoded sample. Application adapter owns attachment independently, external synchronization; no pointer-only persistent borrow. set candidate all checks/allocation before swap, unchanged on error; no raw mutable access, no inferred compatibility or data projection. CdrBufferLease pins storage not attachment owner. For existing owned immutable bytes future adoption or DDS history pin can avoid attachment copy only with exact ownership and ABI contract; not provided until S05. Store/copy limits and actual owner peak old+candidate+outstanding leases remain unresolved for long-lived attachment; initial candidate use only bounded caller-owned scope, operation byte admission alone is not lifetime quota, explicit product ownership required before enabling persistent adapter. A09 no universal zero-copy claim.

```mermaid
flowchart LR
 A[Typed sample] -->|to_cdr_buffer| B[Owned Core buffer]
 B -->|exchange if compatible| C[Owned Bytes]
 C -->|borrow_input| D[Decoder]
 D --> E[Staged destination]
 F[External CDR bytes] -->|set: copy + validate header| G[Attachment]
 G -->|get: immutable lease| H[Caller]
 G -. unverified payload .-> I[Explicit decode or validated Core pass-through gate]
```

DDS Core retains sample history and serialized ownership; this adapter must not replace that. Incoming buffer may be malformed despite valid framing, and outgoing raw bytes may not match keyed sample. Do not bypass required validation or claim same-type from name/hash alone. DSS/RTI wrapper signatures may be adapted after actual headers available. CDR buffer wrapper names here are internal logical candidates, not promised public signature. A09 partially specified, actual Core integration/allocator/zero-copy adoption, validation and lifetime quota open.

## 4. Acceptance / decisions

PRINT-01 static/dynamic logical rendering parity including nested/union/map/optional; PRINT-02 nil/foreign/stale refs, Unicode escaping, max/depth/limit failure unchanged text and sink not called; PRINT-03 sink error and no implicit output on serialize; PRINT-04 standalone static no DAT/TXT dependency. PUBLIC-01 all seven standard names exposed per specialization; PUBLIC-02 nil/nested/compatible conversion and deletion/status mapping; PUBLIC-03 static get_type lazy metadata and codec-only isolation, registration/pin lifetimes. BUF-01 borrowed input no extra input copy, strict and extent; BUF-02 output exchange and span fallback, failure unchanged/written=0; BUF-03 attach replace/clear old lease validity, lifetime/peak limit; BUF-04 mismatched representation/key/invalid body no pass-through; BUF-05 64KiB+ vendor/old baseline. All deferred no tests run. Actual exact PSM/ABI S05, compatible nonidentical conversion, persistent attachment quota, metadata evidence and performance remain OPEN. G1–G7 OPEN D1 NO-GO. Next A11 standards and A14 source/diagram audit, remaining A09/S05 closure.

## 2026-12-13 A11 wire edition / flags / PL framing

[표준 미결 감사](STANDARD_REVIEW_WIRE.ko.md)와 [16개 결정 현황](STANDARD_REVIEW_R21.tsv). S03/S04/S10 fresh source recheck, other rows inherited. 1.3 Table60 vs attached RTPS2.5 Table10.3 visual verification; pinned Core RTPS vs XTYPES distinct framing, explicit executable support guard; raw minimal flag discrepancy retained; strict unpadded XCDR1 and scoped receive compatibility. A11 partial; S03/S04/S10 not conformance PASS. A09/S05 actual adapter still OPEN. No product/Core/CMake change, compile/test 없음. D1 NO-GO.
