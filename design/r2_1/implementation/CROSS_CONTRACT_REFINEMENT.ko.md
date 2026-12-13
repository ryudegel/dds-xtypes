# R2.1 교차 계약 보강 — ddsgen 독립 / 등록 / KeyHash

부모 eb6c3a1159eddd29df350dc8ac57720fc234e4c8. [DDSGEN_DECISION](DDSGEN_DECISION.ko.md) 및 [전체 감사](INTEGRATED_DESIGN_AUDIT.ko.md)의 후속. 설계만 수정하며 실제 제품 ABI/표준 적합성 확정, 컴파일, 시험 없음.

## 1. ddsgen 경계 (A04/A15)

11 runtime 관리 모듈 및 39 내부 책임 + 외부 CDR 1 = 40 활성 논리 노드. 이전 41/89 C++ 계약 인벤토리는 이력 추적용; GEN의 7개 의존은 활성 graph에서 제거. Python ddsgen은 별개 host 도구로 관리. 기존 C++ primitive generator와 GEN.hpp 삭제/이동 없음. 이전 41-node closure도 보존. active graph 및 runtime_dependency_closure.json은 새 권위.

Python 상세 후보: CLI(argparse) → input resolver / IDL lexer-parser 또는 XML reader → immutable Python declaration model / semantic validation → mapping-specific emitter → owned output list → explicit filesystem publisher. 별도 C++ IR/WirePlan/TypeArena import/link 없음. 표준 라이브러리 우선, IDL grammar/template third-party dependency 및 Python 최소 버전은 별도 승인. 정확한 syntax/annotation/bounds/identity profiles는 기존 normative ledger와 함께 추적. IDL/XML source corpus와 independent golden bytes/size/key/metadata는 공유할 수 있으나 내부 모델 공유 강제 금지. static code consumes public CDR/static ABI; optional metadata uses approved composition seam. CLI output validation, deterministic order/escaping, offline installation, atomic output 후보 및 unsupported grammar는 이전 상세의 언어 독립 조건 유지. 기존 C++ emitter 상세는 참고용으로 재분류. 새로운 Python 코드/저장소 생성 없음.

A04: mandatory shared-rule dependency removed at design scope; runtime SIZE and DYN must still agree, generated/static parity remains open. A15: Python architecture specified; exact grammar/CLI/template/implementation and release review DEFERRED_GEN.

## 2. 등록과 광고 수명 (A05/A07)

Static leaf remains independent: no TypeRef/TypeObject or DynamicData linkage for codec-only. Static registration in DDS_COMPOSE consumes verified ordinary mapping and derives TypeInformation from it. prepare_static_advertisement returns metadata only, not a proof that C++ T matches those bytes or a registration token. Actual trusted local typed adapter must bind declared semantic metadata and supported codec/profile to that exact verified root pair; a caller assertion, type name, sizeof(T), matching hash alone, or untrusted metadata is insufficient. TypeObject proof establishes metadata identity, not code behavior. Hand-authored fixtures and later ddsgen generated artifacts must pass independent byte/semantic validation. No automatic native import solely to register a static type. Actual DDS callback/type-plugin/allocator and registration interface missing (S05); no public static register API invented or claimed ready. A05 partial design only.

REGISTRY register_paired_batch accepts native + positive mapping and validates native projection correspondence, both verified root scopes and actual store admission/mapping identity. Prepare independent two-domain closure pins before publish; union of dependency closures deduplicated for quota. Prepare entire batch, ensure generation/revision and registration conflict rules, atomically commit name/token/root indexes and pair pin. find_names supports both registered roots only after commit. Single-root legacy API may not advertise paired TypeInformation. Same name re-registration requires same native semantics and verified root pair/profile; conflicting single/paired binding cannot be silently upgraded. Existing registration token state pins until final unregister. pin_paired_endpoint validates supplied mapping equals stored pair scope, takes separate two-domain closure lease, rechecks token/revision. No endpoint revocation on name removal. Prepared pins released on failure; independently verified cache may remain. DDS Core owns actual registration and advertisement side effects; atomicity across product boundary requires S05. Builtins using single-root existing registration cannot claim paired advertisement; use paired registration path only when proof available. A07 paired native name/pin contract specified; actual adapter and implementation remain open.

```mermaid
sequenceDiagram
 participant C as DDS Core
 participant A as DDS Compose
 participant R as TypeRegistry
 participant L as LookupStore
 C->>A: prepare verified pair metadata
 A-->>C: advertisement candidate
 C->>R: register_paired_batch(native, mapping)
 R->>L: verify admission and pin both closures
 alt all validated and current
 R->>R: publish names and tokens with pair pins
 R-->>C: registration tokens
 C->>R: pin_paired_endpoint
 R->>L: independent pair lease
 R-->>C: lease
 else failure
 R->>L: release prepared pins
 R-->>C: no new registration
 end
```

Static metadata preparation is separate from the native sequence above; no fake native handle. Actual static registration integration remains blocked until local product adapter contract is supplied.

## 3. KeyHash hot path (A12)

Actual existing FixedScalarKeyWriter and KeyHash.hpp reuse: fixed schema size and canonical BE key bytes; hash mode depends on schema maximum, not current sample. Bind once: non-keyless KeyProjection and exact ValueLayout → decide_key_hash (legal threshold proof) → canonical bare XCDR2 BE profile validation (projected root rules) → WirePlan compile → DynamicEncoder bound to projected fields of the original full layout. Explicit projection-to-full layout slot mapping and snapshot identity checks, no new sample/key tree. DYN encoder must validate that key projection is derived from same full schema; never reinterpret a full sample layout as a different type by name. Bind failure no published handle. BoundKeyHash stores immutable projection/layout/decision/encoder; no stored sample or persistent scratch. DynamicTypeSupport state tracks keyless separately from unprepared; prepare_key_hash=false yields Unsupported on requested key operation for keyed type; keyless Precondition. If keyless state cannot be proven from source, do not report keyless. For keyed support create with preparation requested, failure aborts create, not lazy recompile. KeyProjection lowering and maximum/witness determination must run once at bind, not on calculate; WirePlan may share bound size proof when compatible, avoid duplicate traversal where practical. Sample call validates layout/current authority and key values, serializes canonical bytes into operation-local CDR buffer then existing finish_key_hash. Exact <=16 zero fill, exact >16/proven unbounded/validated legal >16 witness MD5; unknown without proof fails binding. Scratch budget, alignment, string/collection checks and no partial output. Existing fixed scalar path remains optimization candidate. No per-sample schema analysis or hash-mode recomputation. STATIC uses reviewed compile-time metadata and direct CDR calls without dynamic binding; same independent fixtures and max/threshold rules. A12 design corrected, execution and performance not measured.

```mermaid
sequenceDiagram
 participant S as DynamicTypeSupport
 participant K as BoundKeyHash
 participant P as IR and SIZE
 participant E as DynamicEncoder
 participant H as existing KeyHash
 S->>K: bind once at create
 K->>P: projection and threshold proof
 K->>E: bind canonical plan to full layout
 K-->>S: immutable bound handle
 loop each required sample
 S->>K: calculate(sample,budget)
 K->>E: encode projected key values
 E-->>K: canonical bytes
 K->>H: finish with prebound decision
 H-->>S: 16-byte hash or failure
 end
```

## 4. verification and outstanding

Active manifest subset DFS 40 nodes/82 edges, no cycle, no active GEN dependency, static and native dynamic isolation checked by text. Header/manifest synchronization for DYN/SUP_DYNAMIC/REGISTRY/DDS_COMPOSE. Candidate tests: dual-root name/index/pin atomicity including failure/endpoint survival; static metadata vs typed-code mismatch rejection by product adapter; key binding exact layout and alias, small sample large schema, keyless/unprepared, repeated calculations without re-lowering, allocation/throughput and static parity. No tests executed. A05/S05 actual static registration blocked, A07 actual implementation/ABI, A12 parity and performance open. Next A08 budget/allocator accounting, A13 error/authority matrix, A09 buffer ownership, A11 standards, A14 current migration/diagram audit. D1 NO-GO/G1–G7 OPEN.

## 2026-12-13 공통 TypeSupport 및 명칭 변경

[공통 TypeSupport](TYPE_SUPPORT_COMMON.ko.md)가 최신 계약. M09 내부 SUP_COMMON, StaticTypeSupport<T>/DynamicTypeSupport 상속, checked sample references and owning lifecycle; public OMG get_type/registration/conversion separate from internal execution, RTI compatibility wrappers optional. 11 관리 모듈 유지, 활성 41/87 incl CDR, 전체 42/94 incl historical GEN. S05 actual ABI 및 A05/A07/A09 잔여. 신규 개발 문서/코드/보고는 DDS/DDS Core/dds-xtypes/dds-cdr/ddsgen 중립 명칭. 제품/CMake/Core 불변, compile/test 없음. D1 NO-GO.

## 2026-12-13 S07/S09 후속

[KeyHash/SCC 표준 검토](STANDARD_REVIEW_KEY_SCC.ko.md): §7.6.8 and SCC/TypeInformation original text, existing key/evidence source; Example3 bound discrepancy, preserve declared bound, canonical projection and typed threshold proof, SCC member/group extent separated without selecting ambiguous advertisement size. IR/SIZE/TYPEID sync; no SCC advertisement enabled. S07/S09 partial, A14 next, remaining S05/ABI/fixtures open. D1 NO-GO; no product/Core/compile/test.
