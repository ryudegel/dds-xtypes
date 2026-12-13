# R2.3-03 — 독립 PSM/ABI 및 타입 지원 상세 설계

부모 32f4f127e4a5a18950cbc3e9c06feec9ab2e71d7. 사용자 목표는 독립 DDS-XTypes 라이브러리 1개(C++17 Windows/Linux, 11 관리 모듈), 특정 제품 Core 통합은 요청 시 후속(S05-F). 이 문서는 설계 후보이며 ABI/표준 적합성의 검증 완료 선언이 아니다.

## 1. 기준과 재사용 근거

OMG 공식 버전 페이지 https://www.omg.org/spec/DDS-XTypes/1.3/ 에서 formal/20-02-04와 TypeObject IDL ptc/19-02-08 등록을 재확인. DDS-PSM-Cxx 1.0 https://www.omg.org/spec/DDS-PSM-Cxx/1.0/ 은 검색에서 버전 확인, 상세 페이지 열람 실패. Annex C PDF/2012 archive 전수 신규 대조는 수행하지 않음. 기존 원문 감사와 이 배치의 후보 routing을 구분한다.
- design/r2/audit/TRADITIONAL_SIGNATURES.tsv blob cc56ab484b75ea1cc8c2b7a8d6f8d52006ca71bb: 182 기록. R23 overlay는 각 원본 행번호, IDL 선언, 기존 C++ 후보를 그대로 보존, 내부 dispatch/lifetime/failure 후보를 추가. 표준 IDL과 C++ 후보가 같은 뜻이라는 무검증 선언 금지.
- design/r2/audit/MODERN_SIGNATURES.ko.md blob 00fb932ff43ba2ccef260df333603d1c5b6c76ac: 역사 2012 source/docs 73 documented entries(8 그룹; protected 및 UNBOUNDED 포함). 별도 source-only/free helper들은 원본 감사 sheet를 계속 참조. R23 overlay는 73 후보로 전개했으며 원본 archive 전체/최종 PSM ABI 재검증 아님.
- include/dds/xtypes/detail/BindingMapping.hpp ce3990ab3a561b27b174f9fc237a17d891fda11c: native status/ReturnCode, descriptor ops, ReferenceFactory, 예외 mapping 재사용.
- include/dds/xtypes/traditional/DynamicType.hpp 74ca438c20cb4c6eed1f1275abec57d608a124c8: 기존 namespace preview, DynamicTypeRef 등 shared_ptr alias; Annex C _ptr/_var 바이너리 표면 그대로가 아님.
- include/dds/core/xtypes/DynamicType.hpp e86ecc2ae250c502ef0f488ca4934a712fbf4b4f: existing Reference and immutable projection; operator== uses same_reference, not Annex C structural equals.
- include/dds/core/xtypes/StructType.hpp 8929d360ae81aead9cf627dff8bb7f953e90f551: snapshot constructors/edits and projected members; C04 IDL predecessor rule candidate retained.
- Core f9363e7: ValueCodec.h 836ceacffc77fd4db3cc18962c13c4ebf794040e, AggregateCodec.h ab828eea93fc72685a38505e8e23837875fcc18b, CollectionCodec.h 1ae1445fd779ffe946a393951c5fe6c0e1bcd11c, Encapsulation.h 6f82ab983314ec6159d0c79c82c7a6a8b0a0b0af directly read. These are Core API availability, not proof each new adapter already works.
No vendor header is adopted as the public PSM standard; Fast DDS/OpenDDS/Cyclone DDS supported API/behavior/wire comparisons remain test-only, version pin before execution. RTI 7.7 documents extensions, actual RTI testing deferred. No new vendor source audit this batch.

## 2. 타입별/연산별 구현 지원 범위

[TYPE_OPERATION_SUPPORT_R23.tsv](TYPE_OPERATION_SUPPORT_R23.tsv) 24 shape categories. DIRECT_SCALAR_DESIGN means narrow candidate proof from R2.3-02, REUSE_CANDIDATE existing narrow codecs, PLANNED not implemented/verified. Full final/appendable/mutable, primitive/string/union/map/array/sequence/optional/nested and alias support remains the development target. Runtime admission only when all component type/profile/operation proofs hold. 1.4 Beta not baseline. Core supports encoding functions but wire semantic validation and ownership remain XTypes responsibilities.

| operation | static | dynamic | failure |
|---|---|---|---|
| size / maximum | typed metadata and Core size rules | immutable IR+profile proof | distinguish finite/unbounded/unknown; never overflow→unbounded |
| serialize/encode atomic | Core output candidate then exchange or owned copy | bound plan + candidate | prior Bytes unchanged |
| serialize_into | candidate then copy within validated span | same, no zero-copy promise | written=0 and span unchanged |
| decode exact/prefix | independent typed candidate | private decoder stage | full horizon/semantic checks then publish; consumed unchanged until success |
| typed mutation/clone/copy | concrete trait; no arbitrary T | NativeData authority, staged mutation | target unchanged; no implicit narrowing |
| KeyHash | canonical projection metadata | BoundKeyHash | no arbitrary decision; prove legal max/witness |
| static/dynamic bridge | reviewed typed metadata + candidate | shared native model | no wire roundtrip required; same semantic type first |
| TypeObject/Information | verified metadata correspondence, lazy get_type | native projection + verified identity | no advertisement from unsupported graph/SCC |

### Quantitative admission policy (R23-01/02)
Existing DataAccessLimits::max_storage_bytes accounts owner requested bytes, not every CDR or allocator overhead byte. Existing OperationBudget::bytes charges processing/allocation work, not peak. Use separate logical wire extent cap and owner cap. No global memory cap advertised; strict parser memory policy remains unchanged. For a profile promising all-internal allocation requests bounded, reject when fixed Core/default allocator or provider lacks a preallocation bound. This is a proposed standalone design choice; owner approval before freeze. Do not change fixed Core or hide strict-policy failures.

| path | checked work debit | simultaneously live requested storage candidate |
|---|---|---|
| scalar bare exact/prefix | 1 semantic dispatch, 1 item, admitted extent and actual scalar bytes as distinct processing work; Core allowance reserved once | stack scalar+Core local context; borrowed input not owner allocation |
| fixed primitive array N | N logical items if per-element validation, checked N*w processed bytes per pass; one bulk operation otherwise plus explicit count accounting | old capacity*w + candidate capacity*w + distinct pins/scratch |
| primitive sequence | checked n<=schema/runtime limits, n*w, count prefix and alignment; preflight before allocate | old and candidate, distinct pin and Core scratch; typed allocator requests known; default-allocator Core sequence excluded from strict cap |
| string8/string16 | declared wire byte length, UTF validation pass(es), conversion/copy pass(es); no count/byte unit confusion | old/candidate capacity including terminator where allocator requests it, temporary Core string/scratch; SSO/allocator implementation not assumed |
| map/compound collection | visits, pairs, keys, values, repeated canonical/semantic work; depth scoped | actual node/bucket/vector requests, child payload, old/candidate+journal, tracking; no fixed sizeof(pair) claim |
| structure/union/optional | per member, discriminator/branch, flags, missing defaults, each conversion path | distinct old and candidate member/branch/presence storage, metadata/journal, Core bounds/duplicate tracking |
| TypeObject/TypeInformation | wire decode, canonical reencode, projection, compare all distinct debits under one outer budget | graph DTO, canonical scratch, evidence, old pins; no duplicate editable model |
| parser/LOOK/attachment | previous R23-02 phase accounting | counted resolver/backend or explicit weaker profile; old pinned/new overlap, store-owned quota only |

Core ValueCodec string/array callback writes do not roll back caller-owned ctx on outer failure; always use candidate. Positive progress for delimited nonprimitive Map and strict legacy receive options from fixed Core. UTF-16 bytes vs code units separate. Any allocation before budget check or unsupported owner accounting is a gate failure. Concrete C++ container allocator propagation/constructor/destructor/trait proof beyond scalar and narrow arrays still open; no complete P0 closure. Build/allocator-fault/peak data after implementation approval.

## 3. Independent public ABI design (S05-A/B/C)

Use native implementation hidden from installed public C++ PSM headers. API compatibility means source-level signatures/behavior per standard; our ABI concerns only our own release/toolchain combination. No arbitrary third-party binary substitution, no universal C++ ABI promise. One product shared library target, existing dds-cdr compiled once into it or a single pinned external provider as selected by physical build contract; do not ship separate XTypes module DLLs. 11 management units are compile/test ownership, not 11 binary artifacts.

| boundary | Traditional candidate | Modern candidate |
|---|---|---|
| public namespace/headers | selected Annex C mapping under DDS namespace; existing preview path preserved until migration | dds::core::xtypes; historical Reference/DELEGATE mapping, explicit extensions |
| type handle | own reference facade, _ptr/_var and duplicate/release exact form to verify | value/reference delegate owning immutable TypeRef |
| descriptor | detached editable value, strings/sequences owned by facade contract | value/delegate, borrowed projection refs pinned by owner |
| data sample | reference facade pins one native root or lease | copied delegate shares native authority; clone independent |
| errors | operation-specific ReturnCode, documented nil and predicates | public exception mapping, documented value/predicate behavior |
| output string/sequence | allocate/release in creating module or explicit matched runtime contract | STL value/reference ABI only for declared toolchain tuple |
| template/generated code | thin typed dispatch; compiled implementation hidden | thin typed dispatch; no extra type model |
| public destruction | creating-module destroy/deleter; no unmatched new/delete | owning control block/deleter pins lifetime; out-of-line nontrivial release |
| concurrency | external synchronization for shared mutable root/draft/loan | same, const reference handle can mutate data; immutable snapshot shareable |
| conversion/attachment | separate opt-in CDR extensions | same semantics, independent PSM adapter |

Reference handle layout, nil/error convention, Traditional IDL→C++ mapping and Modern reference base are own-release contracts, not inferred from vendor implementation. Private state via PIMPL only when beneficial for exported class ABI, no extra virtual calls in codec hot path. Expose only explicit API symbols, hide native classes/implementations. Use library-provided allocation/deallocation for returned memory where needed; caller-owned memory remains caller-owned. STL templates/exception objects across ABI require identical supported runtime tuple. Public exceptions translated at facade; no native exception escaping a noexcept boundary. If a method cannot return failure in its specified form, resolve per-method source contract; never invent silent false/nil/zero fallback.

### ABI support tuple and validation
Windows x64 MSVC C++17, matched toolset, /MD for release, /MDd debug separate; identical _ITERATOR_DEBUG_LEVEL and runtime configuration within a binary profile. Linux x64 GCC/libstdc++ C++17 release matched GCC ABI/libstdc++ and _GLIBCXX_USE_CXX11_ABI setting; Clang/libstdc++ can be a separate verified profile, not automatic cross-compiler promise. Version numbers, debug/optimization/visibility flags, exported symbols, layout-sensitive signatures fixed in future ABI manifest after actual build. Do not imply every toolchain version works. Windows and Linux are distinct ABI profiles. SONAME/versioned package plus Windows versioned release baseline, explicit incompatible version bump. Tests: build consumer against installed v1 headers/lib then run unchanged executable with ABI-compatible v1.x replacement; symbol/layout ownership check, exception and create/release crossing; negative mismatch rejection by packaging/version config. No existing ABI baseline or binaries asserted yet.

### per-method mapping usage
TR001–TR182 and MO001–MO073 are routing candidates, including properties/protected entries, not 255 fully implemented functions. Validate native function availability, C++ signature including const/ref/out qualifiers, exact return/error/nil semantics, input/output extent, ownership/release, mutation and lifetime before admission. Existing audit ambiguities: DynamicDataFactory::create_data signature, invalid member ID value, StringSeq mapping, Modern kind/AnnotationKind, BitBound return, name setter T, default union discriminator, legacy key_type(), reference identity equality; do not auto-correct standard. Modern source-only helpers and DDS TypeSupport additional operations separately tracked in existing audit and DDS_COMPOSE. No PSM cross-wrapping; both use API_COMMON. Standard API names first, vendor/DSS conveniences separate.

## 4. Standalone registration seam (S05-D)
Existing TypeRegistry and TypeLookupStore remain only authority; no duplicate participant or transport. ParticipantRegistration and PublicSupportContext are forward logical seams, not yet concrete public class ABI. Need exact local support identity ownership beyond type hash: same participant/name and same verified type but different execution/codec support must not be treated as idempotent. Proposed internal registration entry retains immutable support identity pin, validates typed/native correspondence before publishing; name removal drops name pin, endpoint pin survives. Existing TypeRegistry currently lacks a separate support identity parameter; exact seam/signatures and lifecycle matrix still open (not a hidden solved issue). Fixture uses a fake participant owner and registry, no full DDS transport; actual external product later. Four builtin type definitions + atomic batch registration and separate TypeLookup evidence tests. Vendor wire interop uses real peers where supported; cannot claim complete DDS discovery interoperability from fixture only.

## 5. Physical and legacy source audit (R23-11/18)
CMakeLists.txt blob 02f35fed85b8d32554286b88c3a48bb2e69cd841: 14 legacy INTERFACE responsibility targets, per-header independent translation units, TypeView isolated allowlist stale removal. adapters/dds_cdr/CMakeLists.txt blob 87853b67141692d93876cb10c01803cc83fba37c: shared Core objects packaged once into xtypes_wire_core; wire/static allowlist staging copies without removal. C09 fix design: reuse TypeView pattern, delete only stale generated headers under build-owned allowlist directory, preserve unchanged timestamps, do not delete project headers. Independent clean/incremental exact allowlist, static-only no DAT, wire-only no Builder/PSM, single CDR provider via link map; product CMake edits after D1 only.
F10: TW TypeInformation prefix transport extent intentionally differs; exact slice and success-only consumed. Historical calculate_key_hash and result-only translate_failure remain non-authoritative seams pending actual consumer search; do not remove existing public APIs without evidence. REGISTRY directly uses TYPEID evidence types; explicit include and manifest edge now added. Manifest logical graph 41 nodes / 87 edges acyclic, GEN excluded; real header/compiler include proof remains separate.

## 6. Current status
Source audit and mapping candidates added, exact official API/ABI and concrete support registration identity seam remain open. Need type-by-operation admission proof beyond scalar, source checks C02/C04/C05/C06/C07/C10 and legacy call sites, derived 11 module class/DOT/state/sequence/failure/index refresh and all-header manifest check. G1–G7 OPEN; D1 NO-GO. No production source, CMake, fixed Core, configure/build/compile/test/CI change. This design choice is not independent review closure.
