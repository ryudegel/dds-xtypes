# R2.1 전체 설계 정합성 자체 감사 — 1차

기준 81252ac68cac31fd2e18cfb25f8760cc16f3e174 및 이 커밋의 설계 변경. CodeGenerator 포함 12 관리 모듈/41 책임. GEN은 상세 설계 및 전체 연결 감사 포함, 자체 구현/독립 리뷰는 후속. 이 문서는 self-review이며 독립 검증이 아니다. 실제 DDS header/ABI 미제공, normative S01–S13 OPEN, beta S14–S16 OPEN_BETA. 컴파일/시험/CI 없음.

## 1. 실제 수행한 전수 검사

- 기준 HEAD의 41개 header를 generate.py의 정확한 header 생성 형식으로 재구성하고 Git blob SHA-1과 비교: 40/41 일치. FRONT_IDL의 role comment만 manifest와 달랐음. body 차이는 없음. 이번에 manifest role 수정.
- 41개 logical nodes, 89 direct edges. DFS cycle 검사 및 10개 boundary assertion 모두 통과. static SUP_STATIC closure=CDR/COMMON/STAT; TW=CDR/COMMON/TOBJ_DTO; SUP_DYNAMIC에는 identity/registry/parser/PSM/GEN 없음; GEN은 DAT/DYN/PSM/registry 없음; 양 PSM 독립. 이는 선언 DAG이며 실제 CMake/installed ABI/link 증거 아님.
- 기존 audit/dependency_closure.json의 SUP_DYNAMIC만 최신 manifest와 불일치: 이번에 갱신. 기존 source migration/physical target/review trace는 이전 후보 시점 자료이며 재감사 필요. 과거 review snapshot은 수정하지 않음.
- [CURRENT_DEPENDENCY_GRAPH.ko.md](CURRENT_DEPENDENCY_GRAPH.ko.md) 및 refreshed closure가 최신 논리 모듈 구조를 표현. 기존 generate.py의 classes_overview/개별 dot/svg/HTML/CLASS_CONTRACT_INDEX는 아직 재생성되지 않았으므로 최신 산출물로 사용 금지. 전체 파생 산출물 재생성은 다음 배치; `--check`는 compiler 호출하므로 현재 금지.

## 2. 교차 계약 발견 사항 및 처분

| ID | 심각도 | 발견 / 처분 |
|---|---|---|
| A01 | P2 | FRONT_IDL role header/manifest 차이. **수정**: optional runtime provider 설명 통일. |
| A02 | P1 | SUP_DYNAMIC 의존 제거가 closure index에 미반영. **수정**: 전체 41 closure 갱신. 실제 build/physical target 미검증. |
| A03 | P1 | TW에 TypeIdentifier exact/prefix API 누락(기존 CompleteXcdr2/MinimalXcdr2 재사용 가능). **설계 수정**: encode/decode identifier 선언 추가. 규범 profile 및 canonical byte 검증 미완. |
| A04 | P0 | GEN/STAT과 DYN이 동일 profile/header/collection rule을 소비해야 하나 InstructionWireRules는 DYN에만 있음. GEN->DYN 금지와 충돌 가능. **OPEN**: neutral IR/SIZE/private shared rule authority 설계·호출 계약 필요. static runtime은 IR/SIZE에 링크하지 않음. |
| A05 | P0 | SUP_STATIC은 TypeRef/TypeObject 독립인데 DDS_COMPOSE registration은 native TypeRef 요구. 생성된 static metadata 및 hand-authored fixture에서 native 없는 static registration 경계 불완전. **OPEN**: static verified evidence+typed identity binding, 제품 Core 실제 seam(S05); native import를 강제하지 않음. |
| A06 | P1 | DYN exact source binding을 위한 WireSchema identity 비교가 공개 내부 계약에 없음. **설계 수정**: same_snapshot; semantic equality 별개. bind/plan producer 실제 구현 미완. |
| A07 | P0 | LOOK::insert_mapping 및 dual-root pin이 mapping 내부 evidence에 접근할 방법 부족, REGISTRY endpoint pin은 single root. **부분 설계 수정**: mapping evidence/roots budgeted 조회, pin_paired_endpoint. 등록 자체 atomic pair name pin과 실제 Core lifetime 계약은 OPEN. |
| A08 | P0 | shared OperationBudget과 owner/store peak accounting은 서로 다른 의미. Core reserve/legacy local caps를 global actual debit으로 연결할 수 있는지 증거 부족. **OPEN**: COMMON unit/refund/adapter matrix, DAT/LOOK/FRONT simultaneous memory accounting 및 typed allocator error. |
| A09 | P0 | 외부 writable CDR buffer 지원 미확인. **OPEN**: owned/copy fallback, transfer allocator ABI; zero-copy 주장 금지. |
| A10 | P0 | S05 실제 DDS 공개 ref/allocator/exception/TypeSupport, product integration 자료 없음. **BLOCKED_EXTERNAL**: 사내 반출 대신 인터페이스 계약 요약/내부 consumer 검증도 가능. 제품 공개 ABI freeze 금지. |
| A11 | P0 | SCC/order/size, map profiles, header edition, unknown flags/defaults, key proof/try_construct/LOOK/representation 표준 미결. **OPEN**: S01–S13별 normative evidence/unsupported scope/golden fixture gate, 1.4 beta 별도. |
| A12 | P1 | DYN KeyProjection과 TypeSupport key path에 immutable prebound decision/layout 재사용 계약 부족. **OPEN**: 한 번 bound key proof/plan, per-sample no schema traversal, STAT generated proof 동등. |
| A13 | P1 | 일부 새 overload의 output unchanged vs written=0, provider diagnostic, nil/retirement 의미가 이전 문서와 다를 수 있음. **OPEN**: API별 failure/output/authority table 및 182/Modern mapping 대조. |
| A14 | P1 | 104-path/325-class historical migration와 14 실제 CMake owners/9 candidate runtime groups가 최신 slices 및 phase scope에 동기화되지 않음. **OPEN**: current source inventory/keep/adapt/new/retire/owner 전수 매핑 및 review trace 65+18; derived diagrams/index refresh. |
| A15 | P1 | GEN의 explicit profiles/output mode/limits와 static isolation 계약 부족. **설계 수정**: GenerationPlan+options+owned output 및 상세 설계. A04/A05 및 generator 자체 release review 후속. |

P0은 독립 리뷰 전 해소하거나 명시된 지원 제한/승인 범위로 분리할 필요가 있는 설계 위험 후보이며 실제 제품 결함/보안 취약점 확정 아님. 이번 선언 수정은 구현/검증 완료가 아니다. A01/A02는 문서·인덱스 수준 수정, A03/A06/A07/A15는 계약 개선.

## 3. 모듈별 정합성 현황

| 모듈 | 확인된 연결 | 잔여 |
|---|---|---|
| Common | 모든 책임의 shared status/profile/budget | A08/A13 |
| TypeModel | single immutable TypeArena/metadata/view | A11/A14, metadata publish |
| TypeBuilder | draft/scope→immutable roots | A13/A14, exact rollback |
| DynamicData | single value owner, typed block, staged mutation, PSM/DYN shared | A08/A11/A13 |
| TypeObject | neutral DTO/TW→verified evidence→native import | A03/A07/A11 |
| TypeCompatibility | native/evidence schema, directed relation, conversion plan | A06/A11/A13 |
| Serialization | IR/SIZE→DYN/STAT, pinned Core | A04/A08/A09/A11/A12 |
| TypeDiscovery | verified metadata/cache, Core RPC/association ownership | A07/A10/A11 |
| TypeSupport | static/dynamic facade isolation, optional compose | A05/A07/A09/A10/A12 |
| TypeParser | optional provider→shared builder | A01/A08/A11/A13 |
| CodeGenerator | host-only consumer and generated artifact boundary | A04/A05/A15, deferred implementation |
| LanguageBinding | two independent facades, shared DAT/BLD | A10/A13, actual ABI |

## 4. Gate 판정

| Gate | 현재 증거 | 판정 |
|---|---|---|
| G1 | 41-node/89-edge text DAG, isolation assertions, refreshed closure | OPEN: physical target/install/link |
| G2 | all header-manifest audit, detailed declarations, specific deltas | OPEN: producer-consumer contracts A04/A05/A07/A12/A13, private class fields |
| G3 | DAT class/sequence/state/invalidation and typed block | OPEN: exact contract/ownership/implementation and test |
| G4 | staged rollback/limits/error designs | OPEN: A08/A13 and actual budget/allocator |
| G5 | pinned Core header mapping, explicit profiles, size/key rules | OPEN: A04/A09/A11/A12, canonical fixtures |
| G6 | 182 Traditional rows, Modern source records, S01–S16 ledger | OPEN: S05/standard proof |
| G7 | historical review/migration trace; this audit and current graph | OPEN: full trace/physical source reconciliation, regenerated class diagrams, independent review |

D1 NO-GO. No gate marked PASS. Next priority A04/A05/A07/A08/A12/A13 contract correction, whole source/class/issue mapping and generated diagrams/index, S01–S13 explicit disposition and review readiness. GEN-only implementation/release review DEFERRED_GEN, common runtime contracts reviewed. User approval needed for implementation. No code/build/test before approved scope implementation completed.

## 2026-12-13 최신 설계 방향: ddsgen

사용자 확정 명칭은 **ddsgen**. [DDSGEN_DECISION](DDSGEN_DECISION.ko.md)이 이전 명칭/언어/GEN 공용 IR 의존 설명에 우선한다. Python 기반 독립 개발 도구 방향이며 기존 C++ GEN 상세 계약은 역사적 후보로 보존. 공통 C++ IR 및 WirePlan 재사용을 강제하지 않는다. runtime 11개 모듈 및 도구 별도 관리, 정적·동적 wire parity 검증 유지. D1 NO-GO.

A04: 공통 C++ 규칙 강제 의존 해소 방향, parity 검증 OPEN. A15: Python 계약 재매핑 필요. 전체 감사 수치는 이전 C++ 계약 기준.

## 2026-12-13 교차 계약 후속

[교차 계약 보강](CROSS_CONTRACT_REFINEMENT.ko.md) 적용. 활성 runtime 40 nodes/82 edges(외부 CDR 포함), GEN C++ history 제외. A04 mandatory C++ rule sharing 제거, parity OPEN. A05 static metadata-only 준비와 실제 S05 adapter 분리, A07 paired native registration/pin 설계, A12 BoundKeyHash immutable binding 설계. 실제 제품/표준/검증 미완. G1–G7 OPEN/D1 NO-GO. 다음 A08/A13/A09/A11/A14.

## 2026-12-13 A08/A13 공통 계약 후속

[공통 budget/오류 계약](RESOURCE_FAILURE_CONTRACT.ko.md)이 상세 경계를 보강한다. 기존 Core local counters rollback과 outer nonrefundable reservation 구분, owner allocator actual capacity 및 stage/pin/candidate accounting, opaque Core false의 원인 추정 금지, API family output/authority matrix. 실제 adapter/allocator/DOM 및 per-method mapping, ABI/검증은 OPEN. 제품 소스/고정 Core/CMake 불변, compile/test 없음. 다음 A09/A11/A14. D1 NO-GO.

## 2026-12-13 공통 TypeSupport 및 명칭 변경

[공통 TypeSupport](TYPE_SUPPORT_COMMON.ko.md)가 최신 계약. M09 내부 SUP_COMMON, StaticTypeSupport<T>/DynamicTypeSupport 상속, checked sample references and owning lifecycle; public OMG get_type/registration/conversion separate from internal execution, RTI compatibility wrappers optional. 11 관리 모듈 유지, 활성 41/87 incl CDR, 전체 42/94 incl historical GEN. S05 actual ABI 및 A05/A07/A09 잔여. 신규 개발 문서/코드/보고는 DDS/DDS Core/dds-xtypes/dds-cdr/ddsgen 중립 명칭. 제품/CMake/Core 불변, compile/test 없음. D1 NO-GO.

## 2026-12-13 공개 TypeSupport 및 print/CDR 보강

[공개 API/print/CDR 상세](TYPE_SUPPORT_PUBLIC_PRINT_CDR.ko.md)가 최신 계약. PublicTypeSupport/Foo/Dynamic logical declarations cover OMG functions; internal neutral TypeSupport data_to_string/print_data, bounded sink; CDR conversion vs optional attachment, owned exchange/read borrow/copy fallback. No extra dependency, active 41/87. Actual PSM/ABI S05, compatible nonidentical conversion, persistent attachment owner quota, raw pass-through and tests OPEN. 제품/Core/CMake 불변, compile/test 없음. D1 NO-GO.

## 2026-12-13 A11 wire edition / flags / PL framing

[표준 미결 감사](STANDARD_REVIEW_WIRE.ko.md)와 [16개 결정 현황](STANDARD_REVIEW_R21.tsv). S03/S04/S10 fresh source recheck, other rows inherited. 1.3 Table60 vs attached RTPS2.5 Table10.3 visual verification; pinned Core RTPS vs XTYPES distinct framing, explicit executable support guard; raw minimal flag discrepancy retained; strict unpadded XCDR1 and scoped receive compatibility. A11 partial; S03/S04/S10 not conformance PASS. A09/S05 actual adapter still OPEN. No product/Core/CMake change, compile/test 없음. D1 NO-GO.

## 2026-12-13 S03 승인 및 S01/S02/S06 후속

[상세](STANDARD_REVIEW_IDENTITY_MAP.ko.md): 사용자 승인 XTypes13/1.4 beta 공통 RTPS ID 기본 송신 유지; 1.4 rule15 Counted Map 확인, pinned Core explicit profiles and zero-progress restriction; Minimal order discrepancy retained, machine IDL primitive edition. No Map default change. S03 policy approved only, S01/S02/S06 partial, S07/S09 and A14 next. 11 modules, active 41/87; D1 NO-GO, no product/Core/compile/test.

## 2026-12-13 S07/S09 후속

[KeyHash/SCC 표준 검토](STANDARD_REVIEW_KEY_SCC.ko.md): §7.6.8 and SCC/TypeInformation original text, existing key/evidence source; Example3 bound discrepancy, preserve declared bound, canonical projection and typed threshold proof, SCC member/group extent separated without selecting ambiguous advertisement size. IR/SIZE/TYPEID sync; no SCC advertisement enabled. S07/S09 partial, A14 next, remaining S05/ABI/fixtures open. D1 NO-GO; no product/Core/compile/test.

## 2026-12-13 A14 최신 인벤토리/새 창 인계

[상세](SOURCE_INVENTORY_AUDIT.ko.md), [source](SOURCE_INVENTORY_R21.tsv), [class carry-forward](CLASS_CARRY_FORWARD_R21.tsv), [queue](IMPLEMENTATION_QUEUE_R21.tsv). 139 source/draft paths, actual 118 incl historical generator, 35 additions to inventory, 13 changed old paths, 382 old records carried. Next 34+13 runtime files actual class/function audit, GEN deferred, derived active diagrams + original trace and gates. No full semantic audit claim, no product/Core/CMake/compile/test, D1 NO-GO. HEAD checkpoint resume.
