# R2.1 CodeGenerator 상세 설계 — 독립 host 개발 도구

부모 81252ac68cac31fd2e18cfb25f8760cc16f3e174. 2026-12-13 사용자 최신 지시: GEN 상세 설계 및 전체 정합성 검토 포함. 기존 [범위 결정](CODEGEN_PHASE_BOUNDARY.ko.md)의 최하위 구현 우선순위, 1차 runtime 독립 리뷰 제외, GEN 없는 build/test 조건은 유지한다. 자체 독립 리뷰와 생성 결과 검증은 별도 출시 전. 기존 [HOST_CODEGEN](HOST_CODEGEN.ko.md)와 실제 tools/codegen/PrimitiveCodecGenerator.hpp를 확인했다. 현재 구현은 Int32/Boolean array/sequence의 extent/limit을 반영한 단일 header 산출물만 지원. 범용 IDL C++ 생성기나 TypeSupport 생성 완료가 아니다.

## 1. 클래스 및 의존성

| 책임 | 재사용 / 신규 후보 |
|---|---|
| FRONT_SPI / selected parser | 기존 ModelDocument 및 TypeRef. host build에서 기존 parser source 재사용, 새로운 IDL parser 금지 |
| GenerationPlan | 신규 immutable plan: selected roots, dependency graph, mapping, checked name table, per-root profile/rules, size/key/identity evidence, file layout |
| PrimitiveCodecGenerator | 기존 4개 typed codec header emitter 재사용 및 공통 emitter로 점진 이관; 기존 출력 호환 유지 |
| NameTable / declaration planner | private helper, IDL scope→C++ spelling, forward declaration, strongly-connected dependency ordering; 별도 runtime model 없음 |
| CppEmitter | private helper: C++ mapping-specific declarations, traits, direct typed codec; common IR/SIZE authority 재사용 |
| MetadataEmitter | optional verified Complete/Minimal metadata 및 registration glue; 별도 generated artifact |
| CLI/output publisher | host application outside GEN semantic engine; memory output→validated filesystem publication |

```mermaid
classDiagram
 class ModelDocument
 class GenerationPlan
 class PrimitiveCodecGenerator
 class SerializationIR
 class SizeProof
 class KeyProjection
 class CppEmitter
 class MetadataEmitter
 class GeneratedFile
 GenerationPlan --> ModelDocument
 GenerationPlan --> SerializationIR
 GenerationPlan --> SizeProof
 GenerationPlan --> KeyProjection
 GenerationPlan ..> PrimitiveCodecGenerator
 GenerationPlan ..> CppEmitter
 GenerationPlan ..> MetadataEmitter
 CppEmitter ..> GeneratedFile
 MetadataEmitter ..> GeneratedFile
```

## 2. compile / emit 계약

- GEN accepts immutable ModelDocument (or one-root wrapper generate_type), rejects nil/incomplete graph. Traverse dependencies once by snapshot/node; distinguish source declaration scope/name/alias and graph identity. All required definitions selected, deterministic ordering by qualified declaration identity and verified semantic order, not pointer/hash iteration. Recursive declarations separate forward declaration from legal complete definition and C++ ownership indirection. Cycles needing unsupported representation fail rather than emit incomplete C++. Array rank/product and sequence/map bounds checked, no guessed native layout.
- CppMapping Traditional/Modern generates **static value declarations**, not dynamic PSM wrappers. Existing Traditional/Modern mapping conventions and actual product headers must determine scalar aliases, sequences, strings, descriptors, union discriminators/default, optional storage, enum/bitmask/bitset and ABI. Modern C++17 STL candidate only, Traditional actual DDS aliases/ownership S05. Unsupported kind/annotation/unknown default fails; no silent drop of wire-relevant metadata. Static mapping rules and exact C++ ABI are separate from DDS-XTypes canonical wire rule.
- Namespace prefix affects C++ symbol spelling only, never IDL TypeObject name/MemberId/identity. NameTable validates reserved names, C++ keywords, escaped IDL names, case-fold collisions on Windows, suffix/file collisions, C++ identifier/quoted literal escaping. No raw arbitrary IDL annotations inserted as source. Relative portable paths only, reject absolute/parent/symlink traversal at output adapter. Deterministic collision diagnostics instead of arbitrary overwrite. Caller defines output root.
- GeneratorOptions.profiles explicit nonempty for codecs; validate each root ext, map profile, edition, encoding/endian/framing. All requested capabilities supported or fail atomically. Use native WireSchema/IR/SIZE to derive typed rule selection, legal key proof and max size; no independent implementation of XCDR byte algorithms. Host emitter must not depend on DYN WirePlan class; shared rule selection currently lives in DYN detail declarations, audit item A04 requires neutral IR-level selection or common private host/source helper before implementation (no GEN->DYN). Typed direct CdrBuffer/ValueCodec/AggregateCodec/CollectionCodec calls. Both static and dynamic must use same rule authority.
- CodecOnly: generated types, TypeTraits/MemberTraits, StaticCodec/StaticTypeSupport specializations, profile metadata, KeyHash proof when supported; no TypeRef, TypeObject, DAT/IR/SIZE/parser/GEN target runtime dependency. WithTypeMetadata: additional separate verified identity artifacts, actual canonical bytes/IDs and registration adapter, only linked by DDS composition consumer. Do not require native model in static leaf; exact product static-registration seam unresolved A05. Existing TypeObject projection and identity verification used on host; insufficient evidence rejects metadata mode. CodecOnly must not require identity generation.
- Generate file list in memory. max types/files/output bytes/name/path and single OperationBudget checked before allocation/append; stable text, LF UTF-8, fixed order, tool/schema/profile version metadata, no timestamp/random absolute paths. Output manifest includes schema identity where verified (codec-only may use explicit source identity not TypeIdentifier), supported profiles, proof status and relative file roles; no false conformance stamp. On failure output unchanged. CLI stages files in owned temporary directory and publishes manifest last; true multi-file atomic replacement only if platform support proven. Existing output set remains recoverable; no blind delete user files. No network access. CLI separate from engine, no compile or auto-run generated source.
- Generated codec failure semantics match STAT: owning buffer/typed candidate unchanged on failure, bounded span written=0 and bytes unspecified. No promise of zero-copy. C++ no-throw commit/allocator-aware candidate verified per mapping. Unbounded maximum distinct from resource cap. Metadata emission does not assert vendor interoperability until tested.

```mermaid
sequenceDiagram
 participant A as Host caller
 participant P as Existing parser
 participant G as GenerationPlan
 participant I as Shared IR and SIZE
 participant E as Existing identity verifier
 participant O as Output adapter
 A->>P: IDL/XML or supplied model
 P-->>G: immutable ModelDocument
 G->>I: lower roots and requested profiles
 I-->>G: semantic rules and size/key proofs
 opt WithTypeMetadata
 G->>E: project, finalize, verify metadata
 E-->>G: verified evidence or error
 end
 G->>G: validate names, declarations, output limits
 alt all supported
 G-->>A: immutable plan
 A->>G: emit
 G-->>A: owned file list
 A->>O: optional explicit publish
 else any failure
 G-->>A: status, previous output unchanged
 end
```

```mermaid
stateDiagram-v2
 [*] --> Validating
 Validating --> Planned: all dependencies and proofs valid
 Validating --> Failed: unsupported or budget
 Planned --> Emitting
 Emitting --> Published: all files ready
 Emitting --> Failed: allocation or collision
 Failed --> [*]
 Published --> [*]
```

## 3. 수락 기준 (별도 후속, 미실행)

GEN-R21-01 existing primitive output parity; 02 deterministic output across equivalent host input/order and Windows/Linux path; 03 scoped names/keywords/collision; 04 all selected kinds, nested/recursive declarations and explicit unsupported; 05 Traditional/Modern static generated source compile and standalone link; 06 generated static bytes/size/key vs dynamic same schema/profile + independent vendor; 07 metadata root and TypeInformation verification and isolated registration; 08 max limits and unchanged output; 09 GEN-free runtime build; 10 UMAA corpus and 64KiB+ size/performance. 05–08 and generator release gate are deferred; runtime static hand-authored fixture and negative dependencies remain mandatory first-phase. No implementation, compile, test, CI or independent review performed. GEN contract synchronized; 12 module design candidates now available.

## 2026-12-13 최신 설계 방향: ddsgen

사용자 확정 명칭은 **ddsgen**. [DDSGEN_DECISION](DDSGEN_DECISION.ko.md)이 이전 명칭/언어/GEN 공용 IR 의존 설명에 우선한다. Python 기반 독립 개발 도구 방향이며 기존 C++ GEN 상세 계약은 역사적 후보로 보존. 공통 C++ IR 및 WirePlan 재사용을 강제하지 않는다. runtime 11개 모듈 및 도구 별도 관리, 정적·동적 wire parity 검증 유지. D1 NO-GO.
