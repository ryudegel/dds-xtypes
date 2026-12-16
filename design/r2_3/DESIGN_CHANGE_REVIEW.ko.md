# R2.3 구현 중 설계 변경 관리 및 독립 코드·설계 리뷰 지침
사용자 추가 지시(2026-12-13): 구현 중 설계 변경이 필요하면 사유를 기록하고 코드 리뷰 시 설계 변경도 함께 독립 리뷰한다. Codex와 ChatGPT 공통 필수 규칙이다.

## 1. 원본과 변경 구분
- 기준: 승인된 R2.3 계약 1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4, design/r2/CONTRACTS.md 및 42개 계약 헤더. 이후 변경된 계약이 있으면 기준→변경 commit/경로를 추적한다.
- 구현 상세 선택(기존 계약과 의미 동일), 미확정 상세 계약 보충, 실제 설계 변경(외부/내부 계약, 의미, 책임, 의존성, 자원, 수명 등의 변화), 기존 legacy와의 미해결 차이를 구분한다. 단순 성능 개선을 임의의 설계 변경으로 세지 않는다.
- 새로운 선택이 실제 설계 변경인지 불명확하면 변경 후보로 등록하고 독립 리뷰에서 판단받는다. 실제 변경은 코드만 수정하지 말고 대상 계약 헤더/CONTRACTS.md, 필요한 클래스·시퀀스·상태·의존성 문서 및 관련 추적표를 같은 배치 또는 명시적 후속 작업으로 동기화한다. 기준 설계와 이유를 삭제하지 않는다.
- 단일 TypeArena, 제품 라이브러리 1개/11 관리 모듈, 고정 CDR, 표준 준수 등 승인 범위를 바꾸는 구조 변경은 사용자 재승인이 필요하다. 일반 구현·국소 상세 보완은 기록 후 진행할 수 있다. P0 미해결 기능은 해당 기능만 보류한다.

## 2. 변경별 필수 기록
[DESIGN_CHANGE_REGISTER_R23.tsv](DESIGN_CHANGE_REGISTER_R23.tsv)를 변경별 추적 원장으로 사용한다. DCR ID, 배치·기준 SHA, 변경 유형, 기존 계약·소스, 변경 또는 보완 내용, 필요 사유/대안 및 선택 근거, 영향(표준·wire·API/ABI·모듈/수명/성능·예산), 관련 파일 및 구현 상태, 검증/리뷰 기준, 독립 리뷰 상태를 작성한다. 각 구현 배치의 진행표에서 DCR ID를 연결한다. 동일 변경의 검토 및 수정은 원래 ID를 유지하고 실제 소스 커밋은 진행표 및 후속 원장 기록으로 확인한다. 코드가 자신을 포함한 커밋 SHA를 미리 기재하지 않는다.
- 실제 canonical 변경이 없는 경우도 구현 선택/legacy 차이/상세 보충이 중요한 것은 기록한다. 구현 미완료와 설계 오류를 혼동하지 않는다.
- 단순 구현 배치에서 변경이 없으면 변경 없음으로 표시. 근거로 관련 계약과 실제 파일/함수를 명시한다.
- 컴파일·시험 미실행을 유지하고 정적 검토로 독립 검증 합격을 주장하지 않는다.

## 3. 코드 독립 리뷰 전달 패키지 (WP13 및 기능별 리뷰)
리뷰 요청 시 대상 정확한 원격 SHA, 승인 기준 SHA, 변경된 제품 소스/시험 소스, 전체 변경 diff, 계약 변경 전후 원문, DCR 원장 및 관련 근거, 구현 진행표, 기존 리뷰 추적표, 미해결 사항 및 시험 미실행 상태를 포함한다. 리뷰어가 private repo에 접근하지 못하는 경우 별도 평문 전달본을 준비한다. 원본 기준과 비교 자료를 누락하지 않는다.
리뷰어에게 각 DCR별로 설계 변경 필요성, 대안 대비 타당성, OMG 표준/벤더 wire 영향, 책임과 의존 관계, API/ABI/소유권·수명·동시성, 누적 작업량 및 peak allocation, 오류/rollback, 기존 테스트 회귀 및 성능에 대한 검토를 요청한다. **코드 적합성과 설계 변경 적합성을 각각 판정**한다.
각 독립 리뷰 결과는 리뷰어/대상 SHA/근거/지적 ID/심각도/GO·조건부·NO-GO/수정 요청/재검토 결과로 기록한다. 현재 구현 작성자의 자체 확인은 독립 리뷰가 아니다. 원장 항목은 독립 리뷰를 받기 전에는 PENDING_INDEPENDENT_REVIEW 등 열린 상태를 유지한다. 리뷰에서 부적합하다고 판정되면 해당 변경을 보정하거나 되돌리고 재검토한다. 기존 83/49 및 R23 18개 지적사항도 별도 유지한다. 리뷰 때문에 WP13 이전 컴파일/시험/CI를 실행하지 않는다.

## 4. AR-008 — 중간 독립 아키텍처·기능·파일 구조 리뷰 (사용자 2026-12-16 요청, REQUIRED)

### 4.1 시점 및 기준 고정

- **지금, 008 종료 전** AR-008 독립 리뷰를 요청한다. 대상 제품 소스 SHA `0f0ae35a5fec8cbcb7d9550f28433a94e6d5a995`, branch `xtypes-redesign-r2-1-impl-wire`. 이후 리뷰 요청문/감사 원장만 바뀐 commit과 제품 소스 SHA를 구분한다. 기준 canonical 42 및 R2.3 승인 설계, 008 시작 전 `6a3d38476646e941c8e573906add04300d262f3e` 비교.
- 008 중 신규 구조/확장 범위 확대를 중단한다. 기존 계약에 필요한 결함 수정과 근거 있는 통합·최적화만 진행. 독립 리뷰의 P0/P1 및 구조적 결정 보정 후 종료 리뷰(AR-008-EXIT)를 009b 진입 전에 수행한다. 008 PARTIAL / 009b HOLD 유지. WP13 전체 정적 감사 및 WP14/G1~G7 실행 검증은 별개. 기존 configure/build/compile/link/install/test/CI/benchmark 금지 유지; 독립 리뷰도 실행하지 않는 조건에서 정적 근거와 후속 검증 계획을 구분한다.
- 11개 승인 관리 그룹(Common, TypeModel, TypeBuilder, DynamicData, TypeObject, TypeCompatibility, Serialization, TypeParser, LanguageBinding, TypeDiscovery, TypeSupport)과 현재 22개 CMake 선택 모듈은 같은 계층인지 먼저 판정. CMake 내부 분할이 관리 모듈 또는 product archive 증가를 뜻하지 않는다. 현재 구조의 11→22 대응/필요성 및 실제 단일 제품 archive/pinned Core 구성 검토. 승인 범위 변경은 별도 사용자 승인.
- 리뷰 패키지: AGENTS.md, CURRENT_CHECKPOINT.ko.md, RFA_RESTART.ko.md, RFA_008O21_O32_EXECUTION_PLAN.ko.md, canonical design/r2/contracts 및 CONTRACTS.md, final_review/modules, DEPENDENCY_R23_FINAL.json, CLASS_RELATIONSHIPS.ko.md, CMakeLists.txt/ cmake/XTypesModules.cmake/ adapters/dds_cdr/CMakeLists.txt, 실제 전체 제품 소스·테스트·008 전후 diff, DCR 및 REVIEW_DISPOSITION_R23.tsv, RFA_008O_SOURCE_AUDIT.tsv, RFA_008O13_SOURCE_CLOSURE.tsv, RFA_008O5_SMALL_HEADER_DISPOSITION.tsv, RFA_008O6_LARGE_FILE_DISPOSITION.tsv, RFA_008_METHOD_WITNESSES.tsv, RFA_008O14_CONTRACT_AUDIT.tsv. 기존 보고서를 재사용하며 신규 리뷰 문서 분산 금지.

### 4.2 비교 기준 — 표준 요구 / 구현 선택 / 과잉 기능 구분

- normative baseline: [OMG DDS-XTypes 1.3](https://www.omg.org/spec/DDS-XTypes/1.3/) (formal/2020-02-04, PDF Annex B와 machine-readable IDL의 차이 별도 기록), [OMG DDS 표준 카탈로그](https://www.omg.org/spec/category/omg-data-distribution-service), [DDSI-RTPS 2.5](https://www.omg.org/spec/DDSI-RTPS/2.5/), [IDL 4.2](https://www.omg.org/spec/IDL/4.2/), 승인 C++03/2012 PSM 및 적용 IDL language mapping. 1.4 beta는 비교/향후 계획만, 1.3 요구로 승격 금지.
- vendor comparison sources: [RTI Connext Modern C++ XTypes API](https://community.rti.com/static/documentation/connext-dds/current/doc/api/connext_dds/api_cpp2/group__DDSXTypesModule.html) (표준/extension 표시 구별, Traditional 공식 API 및 manual도 대조), [Fast DDS](https://github.com/eProsima/Fast-DDS) (3.x의 1.3 API, 공개 소스/문서 release tag를 동일 판본으로 고정), [OpenDDS 3.34.0 XTypes](https://opendds.readthedocs.io/en/latest-release/devguide/xtypes.html) 및 [소스](https://github.com/OpenDDS/OpenDDS), [Cyclone DDS](https://github.com/eclipse-cyclonedds/cyclonedds) (C 중심 대안; 동일 기능/언어 차이 명시). 리뷰어는 각 실제 tag/commit/문서 버전, 파일/클래스/함수 및 표준 clause를 명시한다. RTI 비공개 구현은 추정 금지. 상용/오픈소스 지원 범위 차이, generator/generated/transport/vendor extensions/시험을 분리. 타 벤더에 없다는 것만으로 삭제, 있다는 것만으로 추가하지 않는다. 참고는 독립적 설계 비교이며 타사 소스 복제/라이선스 혼용 금지.
- 기능 단위 필수 전수 판정: A 표준 필수(선택한 conformance/profile 및 정확한 clause), B 표준 선택(사용자 승인 지원 범위), C 구현상 필수(보안/한도/원자성/성능/격리의 증거), D 차별화 확장(구체 사용자 시나리오·측정 가능 이득·표준과 독립된 opt-in/API), E 중복/과잉/미사용(통합·삭제·후순위 후보), F 근거 미확정(OPEN). D/E 판정은 대안, 유지·제거 비용, wire/API/ABI 영향, 기존 caller/테스트, 예상/실측 구분 필요.
- 핵심 비교 기능: Type system/annotation/IDL/XML; DynamicType/Builder/Descriptor/Factory/TypeRef; DynamicData native storage, loans, ownership; TypeIdentifier/Minimal/Complete TypeObject/SCC, hash/closure/TypeInformation/TypeLookup; assignability/key/QoS/registry/endpoint matching; XCDR1/2 FINAL/APPENDABLE/MUTABLE, size/key, static/dynamic TypeSupport; Traditional/Modern PSM 및 확장 API; parser diagnostics, limits/allocator peak, failure atomicity, concurrency. 특히 legacy/injected parser 병존, source witness/sidecar, exact proof/identity profile, bridge/context layers, policy/budget 계층이 실제 필요하거나 우월한지 반증 가능한 기준으로 평가.

### 4.3 실제 22 모듈 전수 검토 시작표 (제품 SHA 고정, 정적 원장)

168개 제품 파일(143 HPP, 25 CPP), 물리 45,223줄. HPP 100줄 미만 64개, 전체 800줄 초과 16개, 1500줄 초과 3개. 22개 선택 모듈 선언의 직접 의존 69개, cycle 0(lexical CMake 해석). 기존 product include 원장 363 edge, static/wire leaf 각 21개. 아래 숫자는 원장 및 선언에서 계산하며 CMake 실행/AST/ABI/성능 증거가 아니다. 11개 관리 그룹과의 매핑 및 외부/별도 target은 리뷰어가 검증한다.

| 소유 모듈/범위 | HPP/CPP | 물리 줄 | 직접 선언 dependency | 전이 모듈 수 | 중점 질문 |
|---|---:|---:|---|---:|---|
| foundation | 18/0 | 2,177 | — | 0 | 공통 scalar/metadata/budget/wire leaf; 범용 잡동사니화, key/compatibility 책임 및 static leaf 격리 |
| graph | 1/0 | 195 | — | 0 | 순수 graph/SCC 기반; arena와 중복 그래프 보유 여부 |
| scope | 2/0 | 638 | foundation, graph | 2 | scope registry/session; 이름 resolution과 type registry의 역할 차이 |
| arena | 3/0 | 975 | foundation, graph | 2 | 단일 immutable TypeArena, graph/metadata validation; draft와 이중 저장 여부 |
| scope_binding | 3/0 | 772 | foundation, scope, arena | 4 | scope↔arena 연결, source completeness/names; scope/declaration_model 분리 근거 |
| annotations | 15/0 | 2,068 | foundation, arena | 3 | annotation declaration/attachment/builtin/metadata; source/wire semantic 차이와 중복 검증 |
| model_ref | 2/0 | 376 | foundation, arena, annotations | 4 | TypeRef/equality, snapshot 소유; TypeView/descriptor/identity equality 의미 중복 여부 |
| declaration_model | 5/0 | 505 | scope_binding, annotations, model_ref | 7 | scoped declarations, annotation/usage; scope_binding 및 parser와 분리 가치 |
| type_view | 1/0 | 572 | model_ref | 5 | immutable type/member view; model_ref/descriptor projection 중복 여부 |
| type_builder | 3/1 | 2,493 | model_ref, annotations, type_view | 6 | draft/core/build/publication; 단일 arena 및 transactional rollback, copy 비용 |
| annotation_literals | 4/1 | 846 | foundation, annotations, model_ref | 5 | literal/expression/text descriptor; IDL/XML/PSM 재사용, 독립 모듈 실익 |
| type_parser | 4/2 | 2,235 | foundation, model_ref, annotations, declaration_model, annotation_literals | 9 | source/resolver/IDL parser; XML 공통 계약, runtime/DAT 불필요 의존 방지 |
| binding_model | 7/2 | 3,226 | foundation, model_ref, annotations, type_view, type_builder, annotation_literals | 8 | descriptor construction/comparison, builtin, common facade; 두 PSM 재사용 및 과잉 wrapper |
| key_layout | 1/0 | 54 | foundation, arena, model_ref, type_view | 6 | fixed scalar key layout; static/dynamic key 공통성, 1 HPP 모듈 독립 이유 |
| dynamic_data | 10/9 | 9,278 | foundation, model_ref, type_view | 6 | native schema/layout/storage/loan/conversion; 단일 DAT, typed vs raw, allocation/copy |
| dynamic_type | 2/2 | 784 | foundation, model_ref, annotations, type_view, type_builder, dynamic_data, scope_binding, declaration_model, annotation_literals, type_parser, binding_model | 14 | DAT reference + factory/full context; 10 direct/14 transitive deps, type-only consumer의 parser/DAT 유입 |
| psm2012_bridge | 3/0 | 442 | model_ref, type_builder, binding_model, dynamic_type | 15 | Modern Reference/typekind/union mapping; Traditional과 독립 API, common model 재사용, 15 transitive deps |
| type_object_dto | 3/0 | 463 | foundation | 1 | TypeIdentifier/Object/Lookup/evidence 계약; DTO leaf vs 검증/소유 책임 |
| type_object | 3/0 | 2,218 | model_ref, foundation, type_object_dto | 6 | Complete import/Minimal projection/validation; wire vs native boundary, 증거와 의미 검증 |
| type_lookup | 1/0 | 243 | foundation, type_object_dto | 2 | lookup store; cache/closure/replay/registry와 역할 중복, transport 독립 |
| type_support_contract | 1/0 | 189 | foundation | 1 | static/dynamic TypeSupport 공통 contract; DAT 없는 static consumer, CDR reuse |
| type_discovery | 3/0 | 394 | foundation, model_ref, dynamic_data, type_object, type_object_dto, type_lookup, type_support_contract | 11 | registry/consistency/endpoint match; lookup/evidence/assignability/RTPS 책임, DAT 의존 이유 |
| wire_product_scope | 32/7 | 11,577 | 별도 target/실제 include 확인 | — | pinned dds-cdr, wire/static/dynamic/type discovery adapter, object archive extraction, primitive wrapper와 공통 codec |
| xml_frontend_scope | 1/1 | 659 | 별도 target/실제 include 확인 | — | optional libxml2 frontend, IDL과 semantic backend 공유, DOM peak/외부 parser |
| public_or_extension_scope | 15/0 | 1,844 | 별도 target/실제 include 확인 | — | Traditional/Modern/public interop; 표준/확장 경계, ABI와 install/public include |

리뷰어는 **모든 22개 모듈 및 3개 별도 범위**마다 (1) 책임·외부/내부 기능 및 클래스/파일/함수 목록 (2) A–F 기능 분류 (3) 입력/출력/owner 및 수명/오류·한도 (4) 실제 direct/transitive include, target/link/install/public API와 선언된 deps 비교, 역방향 의존 및 cycle (5) 중복 권위/상태/연산 (6) 모듈·파일 통합/분리/이동/유지 및 대안 (7) 테스트/성능/호환성 근거를 기록. 모듈 관계도는 11 관리 그룹, 22 빌드 선택 모듈, 실제 archive/leaf 대상, 양 PSM/API, 외부 parser/CDR/미들웨어를 구별하여 before/after dependency graph와 경계 violation을 제출한다. 예: foundation fan-in 16, model_ref fan-in 12, dynamic_type 전이 14, psm2012_bridge 전이 15, type_discovery 전이 11. 작은 graph/key_layout 모듈 및 legacy compatibility dependency는 격리의 실익을 검증.

### 4.4 파일 수 및 구조 적정성 전수 검토

- 008 시작 전 전체 Git blob 1,194, 제품 152(142 HPP/10 CPP); 대상 소스 시점 전체 1,251, 제품 168(143/25), design +38, test +3, 전체 순증 +57. 전체 repository와 제품을 구별. source audit/closure 원장 168개 각각에 판단을 남긴다. 11/22/168을 목표치나 합격 기준으로 고정하지 않는다.
- FSR-001~010 적용: 100줄 미만 HPP 64개 및 800줄 초과 16개 우선, 1500줄 초과 IdlTypeParser.cpp, NativeData.cpp, NativeDataAccess.cpp 최우선. 17개 신규 product path와 제거 alias 1개 검토. 파일별 KEEP/MERGE/SPLIT/MOVE/REMOVE/DEFER, 병합 대상/이동 경로, 실제 caller/include, 책임과 authority, public/install ABI, link/extraction, failure/ownership/budget/성능 근거 및 regression 계획. 단순 line count, wrapper 별도 파일, 강제 PImpl, 임의 inline, 이름 기준 중복 판정 금지.
- 즉시 검토 후보: VerifiedBindingImport.cpp(20줄, FullBindingContext runtime을 wire/native-only 호출자에게 강제로 링크하지 않도록 별도 archive object; 우선 유지, link-map 입증 전 병합 금지), VerifiedTypeImport.cpp(별도 native import 경계), FullBindingContext.hpp/.cpp(FactoryContext도 같은 파일 소유; 추가 context가 실제 admission/epoch/DI 분리를 주는지), BindingModel.cpp/DescriptorModel.cpp(각 약 959/1089줄, 단순 병합 시 대형 TU; 의미 중복만 통합), annotation_literals/type_parser/graph/key_layout, primitive array/sequence alias headers(공개 호환/leaf 소비자 확인). multi-root import는 현재 edge 결과까지 materialize하는 비용, depth 정책 및 root별 subset witness를 검토. wire/static leaf 격리와 009a 기능 보존.
- 결과에는 권장 모듈 수 및 제품 HPP/CPP 수(근거가 있는 범위/구체 after 목록), 전체 파일/LOC/직접 및 전이 include 변화, 예상 compile/link size·binary·allocation/peak·latency tradeoff를 포함. 타 벤더 비교는 XTypes 관련 수동 제품 소스만 동일 경계·동일 기능 범위로 집계하고 분모/제외 규칙/버전 명시. 실제 수치 미측정 시 hypothesis/NOT MEASURED; 비교 불가 자료는 N/A 및 이유.

### 4.5 독립 리뷰 결과 형식과 종료 조건

- reviewer, target SHA, evidence path:line/function, OMG clause/IDL, vendor tag/path/link, scope/classification A–F, severity P0–P3, current/alternative, keep/merge/split/move/remove/defer, API/ABI/wire/resource/caller 영향, verification plan, GO/CONDITIONAL/NO-GO를 기록. 기능별/모듈별/파일별 표와 총괄 권고안을 반환. 리뷰어가 볼 수 없는 소스/실측/벤더 비공개 영역은 UNKNOWN. 작성자의 자체 정적 검토는 독립 리뷰가 아니다.
- AR-008 EXIT: 전수 inventory 및 기능/모듈/파일 판정에 누락 없음, P0/P1 해결 또는 명시적 사용자 승인 보류(표준 필수·wire 오류를 완료로 승인하지 않음), 보존 계약/FSR/단일 권위 재대조, P2/P3 owner와 계획, 코드/설계 판정 각각 수락. 008 소스 완료 기준의 실제 미구현은 계속 PARTIAL; 009b HOLD 해제는 기존 종료 기준을 충족할 때만. WP13/14/G1~G7 및 independent review의 실제 완료를 가장하지 않는다.

## 5. AR-008 최종 보고서 수신 및 자체 재검토 계획 (2026-12-16, DCR-522)

- 원문 [AR_008_GEMINI_FINAL_168.ko.md](AR_008_GEMINI_FINAL_168.ko.md) 그대로 보존. 기준 스냅샷 5842238ec38afd1847696bd2e157ae6487b4b026, 제품 0f0ae35a5fec8cbcb7d9550f28433a94e6d5a995. 외부 168/168 열람과 자체 검증 완료는 별개. [AR_008_FILE_REVIEW.tsv](AR_008_FILE_REVIEW.tsv)에서 묶음 행을 168개 실제 경로로 풀고 blob/owner를 기존 원장과 대조; 자체 판정 초기값 PENDING/UNREVIEWED. REVIEW_DISPOSITION_R23.tsv의 AR-P* 32건은 외부 제안 수신만 표시. 기존 R23-* 원장 보존.
- AR-008A (읽기 전용 소스 검토, 문서 원장 갱신만 허용): 168개 모두에 독립 근거 기록. 각 파일의 전체 클래스·함수·템플릿·실제 caller/include, target/leaf/install/ABI/public path, template/constexpr/inline, 동일 의미 권위·수명/rollback/예산/실행 비용을 확인. 32개 이슈의 실제 결함과 예정 범위 미구현/제안/잘못된 전제 구분. 22 CMake modules+3 scopes 및 11 관리 그룹 전수 관계를 독립 검토. 원문 외부 제안에 동의하더라도 근거 생략 금지. 실제 빌드/실측은 금지.
- 주의: 보고서의 12 target 주장과 Mermaid 내부 노드 15개 불일치, 42 설계 계약을 22 선택 모듈과 혼동, 008 P0/P1 gate와 Phase2의 009b 이후 배정 충돌, vendor version/tag/source 증거 부족. 현재 scope에 미완인 것과 008 구조 결함을 구분하고 기존 exit 기준 우선. 확정 표준 요구와 프로젝트 선택을 구분. G2/G7도 기존 gate 문서에서 확인. 보고서의 vendor 우위/실측 및 link isolation 단정은 정적 근거 범위로 제한. 118~128 파일 수는 미검증 가설. 승인 설계 SHA는 repo 및 42 canonical blob으로 재확인.
- 예비 검토 후보(최종 판정 아님): IDL 명시 정수 매핑, NativeData tombstone(도달 불가 storage 유지와 live-count 구분, generation/epoch/loan 안전성), equals(독립 Arena NodeId 대응·예산), Builder build 호출, Boolean/Octet 의미 타입, bitfield holder, opt-in PsmDynamicCodec과 공개 PSM 독립성 구분. Static/Wire leaf, separate archive object 및 외부 호환 alias 제거는 실제 전체 consumer 증거 전 금지. Assignability 통합은 Minimal/Complete/unknown 정보 보존, codec 통합은 fast path/atomicity, evidence 통합은 신뢰 경계, annotation provenance 삭제는 표준·출처 요구 증명, PImpl은 ABI/비용 근거 필요.
- 종료 결과물: 파일 168/168 판정 및 목표 위치/통합 대상, 이슈 32/32 판정, 모듈 25/25 및 전체 함수/기능 A–F(필수/선택/구현/차별화/중복/불명), 표준/벤더 version/tag/문서·소스 증거, 11 관리 그룹 ↔ actual targets ↔ canonical trace, 전체 before/after 경로·HPP/CPP 수 및 cycle-free DAG, 변경 순서와 회귀 계획. 기존 원장/문서 우선 사용. 각 배치에서 미검토 수/다음 경로를 체크포인트에 기록하고 비강제 [skip ci] 커밋.
- 이후 AR-008B 핵심 결함, C 모듈 경계, D 중복 엔진, E 파일 배치, F 표준·계약 정합, EXIT 독립 재리뷰. 이는 후보 순서이며 A의 결과와 사용자 구조 승인으로 재계획. 제품 코드는 A 완료 및 구조 변경 승인 전 수정하지 않음. §4.5 종료 조건과 WP13/14 gate를 유지. P0/P1 미해결이나 근거 없는 보류를 완료로 처리하지 않음.

### 5.1 AR-008A-01 — 정적 primitive collection/alias (DCR-523)

부모 `630ac813604e76be47ab5a212fa33d4a4d661c66`, 제품 기준 `0f0ae35a5fec8cbcb7d9550f28433a94e6d5a995`. HEAD Git recursive tree 1,318 entries (directory 포함), AR_008_FILE_REVIEW.tsv 168 unique path (143 HPP/25 CPP)의 blob 전부 일치, mismatch 0. 제품 파일 수/내용 변경 없음. 원장 6개 원문 전체 열람 및 선언/호출/설치 근거 기록: BooleanArrayXcdr2, BooleanSequenceXcdr2, Int32ArrayXcdr2, Int32SequenceXcdr2, PrimitiveArrayXcdr2, PrimitiveSequenceXcdr2 (모두 adapters/dds_cdr). 네 alias의 무조건 삭제 REJECT/KEEP 후보, 두 codec PARTIAL_ACCEPT/KEEP+semantic REFACTOR 후보; 전체 caller·후속 목표 DAG 미확정으로 6개 SELF_REVIEW_PARTIAL, 162 UNREVIEWED, 완결 0/168. AR-P1-11, AR-P2-06, AR-P2-08 세 이슈 부분 증거 추가, 전체 최종 판정 0/32 (29 미검토). 모듈/영역 최종 0/25. 승인/독립 재리뷰/실행 검증 아님.

근거: 제품 install manifest와 static leaf staging에 4 alias가 실제 포함(CMake adapter 7–9,84–95/root 366–371); 별칭 자체 추가 실행/메모리 상태 없음. 두 codec은 int32_t/uint8_t만 허용하고 uint8_t를 Boolean으로 검증; Byte/UInt8 일반화는 승인 profile·reviewed publication 보존하며 별도 semantic trait/Kind로 검토. Array runtime extent/vector+copy 및 sequence count/vector+swap 차이; 단순 파일 병합·stack 4096·legacy 삭제의 무조건 적용 반려/보류. 기존 generator는 generic Xcdr2Only alias 경로를 emit; 외부 소비자 UNKNOWN. 표준 XTypes 1.3 §7.4.1.1.1 Table 31 및 §7.4.2/7.4.3, STAT/SUP_STATIC; RTI 7.5.0 공개 API, Fast DDS v3.3.0, OpenDDS v3.34.0, Cyclone DDS 0.10.5 비교 근거를 파일 원장에 기록. 성능/ABI/link-map/실제 Core 검증 NOT MEASURED/OPEN. 1.4 beta는 normative 승격 금지.

다음 AR-008A-02: StaticTypeSupport.hpp, StaticFinalStructCodec.hpp, StaticScalarCodec.hpp, StructureTypeSupportConversion.hpp, CollectionTypeSupportConversion.hpp, CanonicalBoolean.hpp 및 실제 static/generated/installed consumer의 원문과 canonical STAT/SUP_STATIC/SUP_CONVERT를 확인하여 AR-P1-11/AR-P2-08/AR-P2-10 세부 판정; 이어 우선 P0 IDL parser 및 NativeData. 168/32/25 최종 판정 및 목표 구조 확정 전 코드 변경 없음. 008 PARTIAL / 009b HOLD / WP13/14 G1~G7 OPEN; configure/build/compile/link/install/test/CI/benchmark 금지, [skip ci], main/DynamicType/canonical/pinned Core/009a 불변.

### 5.2 AR-008A 교차 리뷰 프로토콜 (DCR-524, 사용자 2026-12-16 지시)

1. ChatGPT 자체 검토: 외부 제안과 별도로 고정 제품/문서 SHA의 실제 파일·함수·caller, standard clause/IDL, 버전 고정 벤더 원문, 승인 계약, API/ABI/wire, resource/ownership/failure, 대안을 대조한다. 각 배치의 근거와 부분/최종 판정을 기존 AR_008_FILE_REVIEW.tsv 및 REVIEW_DISPOSITION_R23.tsv에 남기고 DCR·인계 문서와 함께 문서 전용 [skip ci] 커밋한다.
2. Gemini 재리뷰 요청: 한 배치 또는 응집 모듈 묶음의 자체 검토 커밋과 제품 SHA, baseline canonical, 원문 보고서, 원장 행, 실제 소스/계약/build manifest와 관련 consumers를 전달. private repo 접근 불가 시 읽을 수 있는 평문 소스/증거를 함께 제공하도록 사용자 중계. Gemini는 자신의 초기 판단과 ChatGPT 판정을 모두 비판적으로 검토하고 반례·누락·대안·정확한 근거를 회신한다. 직접 전송/자동 수신을 가장하지 않는다. 실제 응답 미수신은 PENDING_GEMINI_RECHECK.
3. 응답 보존 및 재검증: 원문 보고서 AR_008_GEMINI_FINAL_168.ko.md 수정 금지. 수신한 재리뷰 원문은 현재 문서의 후속 절에 라운드/리뷰어/대상 SHA/수신 날짜/원문(길면 별도 근거 파일 정당화)으로 보존. 기존 file/issue ID와 DCR 유지, Gemini 회신과 자체 판정의 이전 근거를 덮어쓰지 않고 round 및 commit reference를 추가한다. 각 항목에서 일치/부분 일치/불일치/증거 부족과 기존 판정 변경 사유, 정확한 source:line 및 standard/vendor reference, regression/benchmark plan을 기록한다. 신규 독립 지적은 별도 ID로 추적. 리뷰 결과에 없는 결론·실행 증거 생성 금지.
4. ChatGPT는 실제 원문 재확인 후 수용/부분 수용/반려/보류를 기록한다. 외부 review 의견과 자체 정적 확인을 혼동하지 않는다. 합의해도 사용자 구조 승인 및 WP13/14 실행 검증을 대체할 수 없다. 증거 부족 또는 P0/P1 미해결은 OPEN/HOLD; 새로운 근거/쟁점 발생 시 재리뷰, 무한 반복 대신 남은 기술적 이견과 선택지를 명시하여 사용자 판단에 맡긴다. 회신 대기 중 비충돌 읽기 전용 배치 진행 가능.
5. 전체 168 파일/32 원 이슈/25 모듈 및 영역, 11 관리 그룹/42 계약 추적, 정확한 before/after 파일 목록과 DAG, 신규 지적·미확정 항목까지 확인한 후 전체 최적 구조를 Gemini에 재검토 요청한다. 제품 소스 변경은 전수 검토·목표 구조 확정·필요 사용자 승인 이후만. AR-008-EXIT 및 WP13/14 G1~G7 기존 기준 유지; 양 AI의 합의는 적합성 증명 아님. 파일 수 강제 목표 없음.

#### 교차 리뷰 요청 R1 — AR-008A-01 / DCR-523 (PENDING_GEMINI_RECHECK)

Gemini에게 전달할 요청 원문:

> SMART DDS XTypes R2.3 AR-008 독립 리뷰의 첫 번째 교차 재검증을 요청한다. 저장소 ryudegel/dds-xtypes, branch xtypes-redesign-r2-1-impl-wire, 자체 검토 문서 SHA d2c3dbd9312a053928a1a7f16201533bf3ad25a8, 제품 소스 최종 SHA 0f0ae35a5fec8cbcb7d9550f28433a94e6d5a995, 승인 canonical SHA 1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4. 원본 AR_008_GEMINI_FINAL_168.ko.md 및 AR_008_FILE_REVIEW.tsv의 6개 행, REVIEW_DISPOSITION_R23.tsv의 AR-P1-11/AR-P2-06/AR-P2-08, DCR-523, DESIGN_CHANGE_REVIEW.ko.md §5.1을 읽고 판단한다. 6개 원문은 adapters/dds_cdr/{BooleanArrayXcdr2,BooleanSequenceXcdr2,Int32ArrayXcdr2,Int32SequenceXcdr2,PrimitiveArrayXcdr2,PrimitiveSequenceXcdr2}.hpp이다. 실제 CMake install/stage manifest, StaticTypeSupport.hpp, tools/codegen/PrimitiveCodecGenerator.hpp, tests/consumers, STAT/SUP_STATIC canonical을 대조한다. 현재 파일 6개 및 이슈 3개는 부분 판정이며 최종 완료 0건이다. GitHub 접근 불가 시 미열람 소스를 명시하고 사용자에게 필요한 원문을 요청하며, 추정으로 완료하지 않는다.
>
> (1) 설치/Static Leaf 명시 포함만으로 네 alias를 영구 유지할 충분한 근거인지, 실제 소비자·호환 정책과 함께 반증. 삭제/forwarding include/호환 기간 대안 및 API/ABI 영향, 실행 이득의 유무를 구분한다.
> (2) uint8_t Boolean 전용 profile과 Byte/Octet/UInt8 미지원이 기존 결함인지 미완 기능인지 표준 1.3 §7.4.1.1.1 Table 31, §7.4.2/7.4.3, IDL 4.2, canonical STAT/SUP_STATIC 근거로 재판정. Kind/semantic traits 대안 및 old alias/generated source 호환, scalar 폭별 지원 범위와 wire regression 설계. ChatGPT의 표준 절/표 번호 및 RTI/Fast DDS/OpenDDS/Cyclone DDS 버전별 인용이 정확한지도 직접 확인하고 오류를 수정 제안.
> (3) Array runtime extent+candidate copy와 Sequence runtime count+candidate swap의 실제 차이, shared overlap·boolean validation·bounded/unbounded 경로의 통합 가능성을 확인. 고정 4KB stack 기준의 안전성, reusable candidate, budget/allocator/alias/rollback, callback lifetime 및 no-throw publish, static DAT-free boundary 및 fixed dds-cdr 재사용을 검토. 무조건 파일 병합/구형 경로 삭제보다 실제 비용과 호환 증거로 판정.
> (4) 원래 제안과 ChatGPT 판정 모두에 동의/부분 동의/반대/근거 부족 가능. 각 파일/이슈 ID별 severity, 판정, 양측 주장, 실제 source:line/function 및 clause/vendor tag/path, 반례, 대안, API/ABI/wire/resource 영향, 이후 회귀 계획, 남은 검증과 필요한 자료를 반환. 읽은 파일/읽지 못한 파일을 분리. 컴파일/빌드/링크/설치/시험/CI/benchmark 및 제품 소스 변경 금지. 성능·ABI·wire 실행 결과는 NOT MEASURED. 118~128 등 파일 목표 강제 금지. 독립 재리뷰 원문 반환만 요청하며 제품 수정·커밋은 요구하지 않는다.

R1 상태: 요청문 준비, 외부 전달 및 회신은 아직 확인되지 않음. 회신 수신 후 DCR-523 및 해당 6/3 행에 round/원문 참조/검증 결과를 추가. 다른 AR-008A 읽기 전용 검토와 병행 가능.

### 5.3 Gemini 저장소 비접근 대응 — 원본 기준 32건 변경 설계 제안 (DCR-525)

사용자에게 전달용 로컬 TXT를 생성했다(파일명/기준 SHA/범위는 checkpoint 참조). Gemini가 보유한 제품 원본을 기준으로 재리뷰하며 GitHub 접근을 요구하지 않는다. 다음은 전달본의 계획 요지이며 최종 판정이 아니다. 전체 제안의 상세 소스 근거/회귀/질문은 전달용 파일에 있고 이 Git 기록은 요약이다. 새 소스 및 제품 변경 없음. ACCEPT_PROPOSAL은 결함 또는 개선 필요성 잠정 동의, PARTIAL은 확인 범위만, DEFER는 추가 근거 대기. 모든 원 지적 최종 disposition PENDING.

| ID | 잠정 제안 | 변경 방안 요지 |
|---|---|---|
| AR-P0-01 | PARTIAL | 42 계약↔실제 심볼/의미 매핑, graph/VM 및 profile·lookup·lease 차이 검증, canonical 변경 별도 승인 |
| AR-P0-02 | PARTIAL | exact RX 보존, ConversionPlan 기반 진화 경로/합법 tail-skip/try_construct/external/bitset |
| AR-P0-03 | ACCEPT_PROPOSAL | TypeRef→canonical Complete/Minimal/SCC→ObjectGraph/TypeInformation; 송신 생성 심볼 전수 확인 |
| AR-P0-04 | PARTIAL | parse_type L1421~1472 명시 6 정수 누락, annotation 8종 site/의미 별도 확인 |
| AR-P0-05 | PARTIAL | retire_record L2440~2455 storage 해제/live 감소, replace_root_record L3025~3062 tombstone ID 공간 증가; generation/epoch 안전한 재사용 |
| AR-P1-01 | PARTIAL | Minimal/Wire assignability 공통 규칙, unknown/hash-only evidence 보존 |
| AR-P1-02 | PARTIAL | 공통 IR/plan, primitive/final fast path 보존 검토 |
| AR-P1-03 | PARTIAL | prepare_payload_candidate L3670~3727 이미 fresh count/leaf/shape 최적화; 일반 stage의 journal/local COW 검토 |
| AR-P1-04 | PARTIAL | BindingModel L887~893 freeze read 및 TypeGraphDraft L426,766 복사; draft handle/local transactional edits |
| AR-P1-05 | PARTIAL | CMake module deps 기반 최소 DAG/compat target, parser composition, ValueLayout/NativeSchema 위치 |
| AR-P1-06 | PARTIAL | PSM별 규범 operation matrix와 단일 NativeData reference 의미 |
| AR-P1-07 | DEFER | BindingMapping wrapper consumer/ABI 검증 후 제거; status 공통화 |
| AR-P1-08 | PARTIAL | CanonicalKeyProjection L569~641 제한 확인; 규범 KeyHolder traversal/size/hash |
| AR-P1-09 | PARTIAL | TypeParser 단일 의미 권위, legacy global adapter/deprecation 조건 |
| AR-P1-10 | PARTIAL | PsmDynamicCodec L4~5 dual include; binding별 경계/opt-in legacy umbrella |
| AR-P1-11 | PARTIAL | Boolean/Byte semantic Kind, static reviewed publication, collection/aggregate conversion 및 exact/evolution 분리 |
| AR-P1-12 | PARTIAL | TypeObjectWire L608~640 SCC/Complete 제한; VerifiedTypeEvidence Minimal/SCC/mixed 및 migration |
| AR-P1-13 | PARTIAL | NativeDataAccess L1460/1479 same_snapshot 및 storage allocator; 규범 equality+work budget |
| AR-P2-01 | PARTIAL | descriptor equality/provenance 의미 분리, unknown evidence 보존 |
| AR-P2-02 | ACCEPT_PROPOSAL | UnionType L103 choose_id(i)→공통 assign_union_branch_ids 정책 확인 후 적용 |
| AR-P2-03 | DEFER | UnionSpec::base 규범/extension/legacy 소비자 확인 후 제한 또는 제거 |
| AR-P2-04 | PARTIAL | VerifiedTypeEvidence 공유, 필수 canonical 검증 유지, 불필요 재해석만 제거 |
| AR-P2-05 | PARTIAL | FSR 기반 non-template CPP 이동, ABI/ODR/template 책임 보존 |
| AR-P2-06 | PARTIAL | 4 installed alias 무조건 삭제 반려; 다른 작은 파일/모듈 caller/DAG 감사 |
| AR-P2-07 | PARTIAL | XML module include 제한/bitset annotation/char label; Annex A 규범 확인 후 지원 |
| AR-P2-08 | PARTIAL | static make_unique/vector candidate 확인, reusable staging 및 조건부 stack, overlap 공통화, throwing consumer audit |
| AR-P2-09 | ACCEPT_PROPOSAL | TypedBlock L11~39 enum 선형 검사; immutable index/range 및 budget |
| AR-P2-10 | PARTIAL | integral-only print/key 제한; float 출력 및 규범 key policy 검토 |
| AR-P2-11 | PARTIAL | TypeDiscovery 비템플릿 CPP 이동, NativeSchema lower_bound+insert→검증된 일괄 sort 후보 |
| AR-P2-12 | ACCEPT_PROPOSAL | Boolean holder default/NativeSchema/Minimal 불일치; Annex B holder 정책 확정 필요 |
| AR-P3-02 | ACCEPT_PROPOSAL | README T0 stale, 계약 매핑/현행 상태 연결 |
| AR-P3-03 | PARTIAL | 256 bound 의미/단위/규범 동일한 것만 통합 |

Gemini의 실제 회신 원문(32건별 최초 주장 유지/수정/철회, 결함 및 변경안 각각 ACCEPT/PARTIAL_ACCEPT/REJECT/DEFER, source/function/standard/vendor, 반례, 대안, 회귀, 미검증 및 SHA 차이)을 사용자 중계로 수신 후 재검증한다. 원본 보고서/원장 기존 판정 보존. 전체 168/32/25 감사 및 구조 확정·사용자 승인 전 구현 금지. 008 PARTIAL / 009b HOLD / WP13/14 G1~G7 OPEN. 실측 및 실행 검증 NOT RUN.

### 5.4 168개 파일별 자체 잠정 설계 제안 (DCR-526)

DCR-525 32건 제안서에 168개 원장 행 순서 F-001~F-168을 통합했다. 제품 원본 Git blob SHA 168/168 일치(0 mismatch). 전체 원문 fetch 후 실제 선언/함수 witness와 기존 lexical closure로 파일별 제안 도출; 전 함수/실제 caller/표준 vendor 원문 전수 검증 완료를 주장하지 않는다. AR_008_FILE_REVIEW.tsv의 원래 5개 열, 6개 상세 자체 부분 판정을 보존했다. 나머지 162개는 SELF_REVIEW_PRELIMINARY_PLAN 및 independent_decision PENDING, 제안은 approved_action_and_target 열의 명시적 PROPOSED ONLY. 파일별 제안은 ACCEPT_PROPOSAL 27, PARTIAL_ACCEPT_PROPOSAL 127, REJECT_PROPOSAL 6, DEFER_PROPOSAL 8; final disposition 아님. 반려 4 installed alias 및 ByteView/ScalarValue 강제 병합; 보류 8건의 제거/이동/직접 변경은 consumer/leaf/provenance/ABI 증거 대기. 원장에 핵심 symbol/source:line, lexical include/leaf, 제안 요지 기록. 상세 한글 근거 및 파일별 회귀는 사용자 전달 TXT (checkpoint SHA256). 32 이슈 final PENDING, 25 영역/42 계약/11 관리 그룹 전수 매핑 및 목표 DAG, after file list/count 미확정. Gemini 기존 보유 원본 기준 32 AR-P ID와 F-001~168의 경로/초기 주장/재판정/근거/목표 경로/함수·클래스 변경/호환/회귀 회신 요청. Gemini 회신 없음, 사용자 중계. 전체 감사·교차 검토 및 사용자 승인 전 제품 코드/구조 변경 금지. 실행 검증 NOT RUN, 실측 NOT MEASURED. 008 PARTIAL/009b HOLD/WP13/14 G1~G7 OPEN.

### 5.5 Gemini R2 회신 수신 및 ChatGPT 교차 검증 (DCR-527)

원문 파일명/해시 및 로컬 전달본은 checkpoint 참조. 원래 외부 보고서 및 기존 32/168 행의 기존 판정/제안/상태 보존. Gemini의 재리뷰 32/168 수신, 실제 ID 및 경로 대조 완료. Gemini의 원래 6 반론 수용은 문서에 기록되어 있음. Gemini final proposal은 승인이나 실행 검증이 아니며 상세 설계 및 전체 감사 완료는 아님. R2 자체 방향 판정, 실제 소스/표준 확인 및 승인 차단:
- R2-G01: 원문 L337 action 집계 불일치. 복합 action 첫 token 분류 KEEP42/REFACTOR11/SPLIT29/MOVE54/MERGE29/REMOVE3=168. after 파일 수 아님. F-039 포함 공개/extension/frontend HPP 16, 나머지 HPP 127, CPP25. 130~140 vs153~165 전망 불일치. 정확한 deduped target manifest 및 신규/삭제/rename 목록 필요.
- R2-G02: 12 책임 그룹 vs 최소 16 명명 CMake target 후보(1~10 + frontend2 + binding4). 22 선택 모듈+3 scope -> 실제 target, 11 그룹/42 계약 매핑과 1개 제품 라이브러리 제약.
- R2-G03: MinimalXcdr2Wire.hpp:6/20 MinimalTypeObject.hpp/MinimalDependencyValidator 실제 의존. F-094 pure DTO/validator/projection와 assignability 분리 없이 model-dependent module 이동 금지; wire/static leaf closure.
- R2-G04: binding_common의 BindingDataReference DAT 의존과 type-only PSM 모듈 오염 방지. full parser context, dynamic codec bridge, registry execution type-erasure, XML/interop optional 명시.
- R2-G05: IDL4.2 §7.4.13.4.3.2 native 1-bit Boolean default 확인. XTypes1.3 Annex B CommonBitfield.holder_type primitive integer comment와 §7.2.2.2 Boolean 구분. native/wire mapping, edition/issue/errata/vendor evidence OPEN. https://www.omg.org/spec/IDL/4.2/PDF PDF index102; https://www.omg.org/spec/DDS-XTypes/1.3/PDF index300, text 조회 성공 screenshot 오류. TK_BOOLEAN wire 허용 확정 금지.
- R2-G06: NativeData.cpp:2173–2202 dense ID, 2440–2455 retire/reclaim, 3025–3067 root replace; NativeData.hpp:29–54 identity/epoch/serial/loan. 32/32 packing/parent-before-child traversal/generation wrap/root ID/lookup/loan/stage/failure atomicity 검증 필요.
- R2-G07: XTypes1.3 DynamicData equals §7.5.2.11.5, §7.5.2.10.2는 factory delete_data. NativeDataAccess.cpp:1460,1479 및 model_nodes ID 직접 비교. cross-arena node/member mapping, default/order, accounted scratch. descriptor별 equality 조항 구분.
- R2-G08: TypeGraph.hpp:35 SCC local labels != canonical order. Annex B qualified-name ordering. MemberId.hpp:94–125 source sequential last+1 vs §7.5.2.7.5 descriptor max+1; UnionMemberIds discriminator policy.
- R2-G09: Phase1+2 명시 17/32, 누락 15 (P1-03,07,09; P2-01,03,04,05,06,07,08,09,10,11; P3-02,03). 42 계약 매핑 설계 Phase0 먼저; 009b HOLD 우회 금지. 전체 AR-008 audit/구조/사용자 승인 후 구현, 실행 WP13/14.
- R2-G10: 168 row/ID 완전, full function/caller/standard/ABI 검증은 미완. MOVE/KEEP 혼재, 대안/와일드카드 제거, exact target paths/class/function transfer, compatibility forwarding, deduped count/regression. 3 conditional removal 아직 미승인.

32건의 Gemini 결함/변경안 판정과 자체 R2 조건은 REVIEW_DISPOSITION_R23.tsv 각 원래 ID acceptance 필드에 append. 168건 원문 action label/자체 조건은 AR_008_FILE_REVIEW.tsv F-001~168 각 행 approval_or_dcr에 append. 수신 원문은 로컬 전달용 통합 TXT 부록에 byte-preserved, GitHub에는 구조화 판정/요약 및 hash (원문 raw bytes 미미러링). 사용자 제공 다음 응답에 G01~G10, 32 issue dependency order, 168 exact before/after, 22+3→target DAG와 11/42 mapping을 요청. 008 PARTIAL/009b HOLD/WP13/14 OPEN; 제품/계약/실행 변경 없음. 최종 승인 전 구현 금지.

### 5.6 Gemini R3 보완 설계 수신 및 자체 재검증 (DCR-528)

원문 및 전달본 hash는 checkpoint 참조. 기존 R2-G01~10의 방향 보완은 수용하되 상세 설계 승인 전 다음 결함 남음.
- G01: 기준 분류 16 공개·extension·frontend HPP +127 내부 HPP +25 CPP 수용. 제목 159 vs 최종 160, 중간 집계 여러 오류. 마지막 식 168+20−29−3+4=160(114 HPP/46 CPP) 조건부만 성립. 삭제 3 미실행 시 163, forwarding/호환 및 실제 split에 따라 변동.
- G02: T01~T17 후보 수용 방향, 실제 CMake target type/OBJECT owner/INTERFACE export/alias/option/include/link 행렬 OPEN. 기존 22+3/11 관리 그룹/단일 archive와 pinned Core 보존.
- G03: MinimalXcdr2Wire.hpp:6,20 → MinimalTypeObject/MinimalDependencyValidator pure leaf 유지, assignability만 분리. OrdinaryTypeInformation.cpp:1–4,130,221,331 native import/arena 직접 사용; T04로 통째 이동 금지. T03 INTERFACE가 신규 CPP 정의 소유할 수 없음(실제 object owner 지정).
- G04: CollectionTypeSupportConversion.hpp:3–4 → Static/Dynamic, DynamicTypeSupport.hpp:7,9,43,178 → registry/binding, IdlTypeParser.cpp:6 → AnnotationStringDescriptor, Traditional DynamicType.hpp:2–5 → parser/import; T09/T11/T15/T16 경계 미완, protected DynamicType 변경 금지. optional composition을 명시하고 실제 include/링크 독립 입증.
- G05: native IDL Boolean default 유지. XTypes 1.3 wire holder policy 미확정, 자동 Boolean→TK_UINT8 변환은 identity/semantic 손실 가능; 엄격 Unsupported/Reject 보존, normative edition/profile 증거 후 승인. Phase3 최초 정책 결정 반려.
- G06: NativeData.cpp:888–895 dense ID, 2172–2202 append, 2416–2455 reclaim, 2951 copy child ordering, 3025–3067 root, 3520–3563 candidate bitmap/order; NativeData.hpp:314–394/403–425 ownership/journal; NativeDataAccess.cpp:978–1006 commit/abort. free_slots.push_back allocation 가능, intrusive next_free/head 또는 pre-reserve proof. root reset generation=1 반복 시 ABA; 모든 consumer epoch proof, monotonic namespace/owner epoch 대안. parent/sibling/free link invariants, cap/wrap, precharge, rollback. 기존 budget 소비와 allocator capacity 환불 없음, 실패 시 예산 100% 불변 약속 반려.
- G07: same_snapshot fast path, MemberId 대응/WorkResource 방향. single left_node→right_node 함수 대신 recursive pair/context mapping 고려; equality vs assignability, unknown/failure status 및 actual member/union/optional/domain proof.
- G08: SCC local vs canonical, source last+1/descriptor max+1/union discriminator 정책 분리 방향 수용. exact canonical edition/order/name and policy regression OPEN.
- G09: 수신 Phase0/1/2 4/18/10 =32 unique. 기존 RFA_008O21_O32_EXECUTION_PLAN L3,24의 008 범위와 009b HOLD/실행 금지 유지; 009b 전부를 008으로 이관 및 WP13/14 통과를 009b unhold의 새 전제로 설정하려면 별도 승인. profile/TW/TYPEID before project/verify, IR/SIZE/COMP dependencies. 42 계약 매핑 Phase0, canonical 변경 별도 승인.
- G10: 새 보완서 L25/121–122의 전수 manifest 완비 주장과 L342–394 실제 내용 불일치. F-xxx | path 신규 행 0. 20 split/29 merge/3 remove 그룹 ID, 116 잔여 산술, 4 new basename만; full paths/owners/compat forwarding/deduped after manifest 미완. 168 이전 path 보존; 원장에 aggregate group만 추가.

**Canonical 이름 대조** 실제 pinned commit tree design/r2/contracts/ 42개, Gemini 42행/43 name labels, 일치35. 누락 API_INTEROP_FULL, IR, SCHEMA_EVIDENCE, SIZE, SUP_COMMON, TW, VIEW. 비canonical DAT_ALLOC, KEY, LAYOUT, MDL_EQ, MDL_VIEW, SER_IR, SUP_BASE, TOBJ_WIRE. DDS_COMPOSE/GEN은 각각 독립 계약. 선정 원문 검증: SUP_COMMON synchronous borrowed raw address/binding pin vs actual weak_ptr; TW exact/prefix/transport extent/shared budget/edition; IR KeyProjection; SIZE proof; SCHEMA_EVIDENCE verified schema; VIEW collection_identity; API_INTEROP_FULL receive; GEN host generation, DDS_COMPOSE registration/attachment/support. 이름 교정만으로 EQUIVALENT/DEFER/계약 개정 확정 금지. 전체 실제 42 경로 및 mapping witness/OPEN 표와 이전 168 path 그룹 대조표는 사용자 전달본에 포함. Gemini의 수신 원문 자체에 168개 exact target row 부재를 숨기지 않음. 자체 검증은 선정 actual source 및 canonical 본문, 원문 정량 확인; 전체 의미 감사/실측/외부 Core 및 vendor 신규 실물 검증 아님.

32개 원장에 제안 Phase/order만 append, 168개 원장에 aggregate group/조건 append, 기존 Gemini 원문 fields와 이전 독립 상태 보존. 제품 및 canonical/fixture 변경 없음. 상세 승인 차단 사항 해소 및 전체 자체 감사 후 사용자 승인. 008 PARTIAL/009b HOLD/WP13/14 OPEN.

### 5.7 Gemini R3 최종 보완서에 대한 R4 독립 검증 (DCR-529)

실제 원문과 전달본의 hash는 checkpoint 참조. 42개 canonical 이름 및 168개 원본 경로/32 issue ID 전수 대조 성공, 168 제품 blob 일치. 이름/경로 목록 수용, 의미/구현/최종 disposition 아님. 실제 primary 16 KEEP,8 REFACTOR,92 MOVE,20 SPLIT,29 MERGE,3 REMOVE_COND(원문 요약 29/16/71 오류). 116 1:1+40 split+4 new+2 신규 merge owner=162 (116 HPP/46 CPP), 조건부 삭제 미실행165. 신규 merge owner DeclarationResolvers.hpp, DescriptorModel.hpp. 25 original paths remain,143 absent(119 HPP,24 CPP), 호환 forwarding/install mapping 미반영. 168 actual target row normalized FNV32 7d99280f, 각 원장에 정확한 proposal path 기록, 162 after path 목록 전달 TXT. 강제 파일수 금지.

- R4-B01 NativeData: 원문 L130–136의 independent next_root_generation과 slot generation 증가가 충돌. slot5 gen1 retire/reuse gen2 발행 후 root counter 1→2 reset이면 동일 (2,5) 재발행, storage_id 동일. epoch 전수 proof 없으면 ABA 방어 불충분, 수학적 pair 유일성 주장 오류. StorageState high-water H>=모든 issued generations, reuse에도 H update, root replacement H+1 checked; candidate/abort/commit, no exposure, overflow, root sentinel/cap, monotonic namespace 대안. NativeData.cpp L888–895,2172–2202,2416–2455,2951,3025–3067,3520–3563; NativeData.hpp L314–407; NativeDataAccess.cpp L978–1006. available() L1794–1797 loan invariant 증명, intrusive tree/free chain/no-throw/journal precharge 및 owner/epoch/loan/callback 전체 consumer 검증. budget/capacity refund 없음 수용. generation/free chain 방향 수용, 상세 설계 OPEN.
- R4-B02 실제 DAG: F019 OrdinaryLeafIdentifierMapping.hpp L3,16–20 calls MinimalXcdr2Wire::encode_object, T03로 body 병합 시 T03→T04→T03. pure proof declaration T03, wire definition/factory T04(기존 CPP 우선), F022/F035 leaf 확인. DynamicTypeSupport.cpp L517–532 실제 register_verified private friend 및 exact snapshot/frozen support admission; TypeRegistry.hpp L80–106. T01 type-erasure만으로 등록 역의존 제거 안 됨; 상위 등록 composition/bridge TU, same proof and pin, F003 등록 함께. 17 labels, T09/15/16 replace by 2/3/3 actual targets→22 nodes (aggregate wrappers 별도면25); alias/option/export matrix OPEN. TypeProvider.hpp L3–5 T11/SPI 실제 필요, T15 protected include T11/T05/T13 수용; T17 opt-in umbrella T15_codec/T16_codec, independent Traditional/Modern full contexts(API_TRAD_FULL/API_MODERN_FULL actual contract)와 PSM-neutral FullBindingContext/VerifiedBindingImport 분리. IdlTypeParser.cpp L791 lexical descriptor and BindingModel.cpp L398 restore_builtin actual boundary. single archive+pinned Core object once.
- R4-B03 162 candidate compatibility: Traditional DynamicType.hpp L2–5 old detail BindingMapping/ExternalTypeSource/TypeParser/TypeObjectImport; F064/083/135/134 move -> protected header unchanged old path missing. 원경로 유지 또는 검증된 forward/install mapping, protected/canonical direct edit 금지. CMakeLists.txt L366–371 adapter install wire; adapters CMake L7–9,69–95 staged leaves. F003/014/019/022/033/035 installed merge, moved static codecs and common headers; codegen PrimitiveCodecGenerator L3–4,96–99 old/generated includes. 92 moves FSR 필요성 증명 없이는 일괄 승인 안 함. 기존 경로에서 의미/TU 책임 먼저, 필요한 이동만, 3 conditional removals not approved. 119 missing HPP paths는 forwarding119 필요 주장 아님.
- R4-B04 exact contract names42 수용. Gemini status33 PARTIAL/4 ALIGNED_CANDIDATE/2 DESIGN_CHANGE_CANDIDATE/2 MISSING/1 EXTERNAL_UNVERIFIED. DYN.hpp L9–31,41,46–68 Instruction/Entry/BindingContextNode/ExecutionFrame/SizeProof independent RX/conversion/exact/prefix/stage contract; graph alternative field/function semantic proof before amendment. WIRE_SCHEMA.hpp L21,32,39 name difference alone insufficient, unknown/provenance/ownership. SUP_COMMON borrow, VIEW identity, SCHEMA_EVIDENCE, TW edition/framing/extent, IR/SIZE proof, GEN, DDS_COMPOSE, API_*_FULL, optional TXT and required TOBJ_PROJECT scope distinction. 42 semantics/actual caller full audit OPEN; canonical changes separately approved.
- R4-B05 4/18/10 unique32 sequence, AR-P1-12/AR-P0-03 joint proof; existing 008 scope/009b HOLD and WP13/14 separate execution permission preserved direction accepted; actual dependency schedule and user approval OPEN. Boolean Native support + strict Unsupported wire and no automatic TK_UINT8 accepted direction. No new verification claims.

기존 168개 각 행 R4 actual candidate path/owner/action/조건 append, 32개 각 행 순서 append, prior status 유지(6 partial/162 preliminary; final 0). 사용자 전달 TXT includes 42/168/162/32 and byte-preserved raw appendix. 전체 의미/외부 consumer/표준 vendor 신규 전수 감사 아님. 이후 B01–B04 실질 수정 및 변경 행만 재확인, B05 기존 승인 범위 유지; 반복 전체 표 생성 불필요. 제품/계약/fixture 변경 없음, 실행 NOT RUN, 실측 NOT MEASURED, 008 PARTIAL/009b HOLD/WP13·14 OPEN.

### 5.8 Gemini R4 4대 핵심 쟁점 회신 및 R5 자체 검증 (DCR-530)

- B01 조건부 수용. 원문 L29–50 high-water max 갱신/abort 정책은 기존 committed slot gen1을 clone한 Edit A가 gen2를 발행 후 abort(H=2), Edit B가 동일 committed gen1에서 gen2 재발행하는 반례를 막지 못한다. 실제 NativeData.hpp L1349,1377,1383,1397 raw uint64_t 출력, NativeDataAccess.cpp L1093–1133 stage candidate/serial, L978–1006 commit/abort, NativeData.cpp L2172–2202 append_record(PayloadState&) 및 기존 dense ID/parent order/candidate 검증. 모든 새 논리 identity 발행 시 H+1 checked reserve(실패/abort 소비 rollback 금지), 기존 동일 identity copy 제외; 또는 slot-local+stage serial/epoch nonescape 전수 proof. root_id sentinel, cap/wrap, loan, budget, no-throw journal, owner accounting 검증 필요. 40/24는 후보(1e6/s 약12.7일), 장기 무중단 보장 아님.
- B02 선언 표 실제 24개 Core11+Optional13, 22 표기 오류; 내부 명시 edge cycle0, 실제 CMake proof 아님. F019 wire encoding 호출 T04 유지, F003/T10b compose; DynamicTypeSupport.cpp L517–532 exact snapshot/frozen support/private register_verified, TypeRegistry.hpp L80–106. 기존 단일 CPP의 registration/core/binding overload 실제 symbol/TU 소유 분리 및 compatibility 필요(추가 CPP 가능, 후보192 미반영). T06 ValueLayout T02/F144/F168 일치, NativeConversionPlan DAT-free. CDR header usage vs OBJECT aggregation once, static/wire leaf staging, parser/type/data-only, T17a neutral/독립 API_TRAD_FULL·API_MODERN_FULL facade vs T17b dual optional. 실제 options/export/alias/link/caller 감사 OPEN.
- B03 92 MOVE/6 adapter MERGE 철회, 23 internal MERGE/3 REMOVE deferred, original 168 paths keep. detail install closure CMakeLists L71–86,365 및 adapter install L366–371, generated/protected path. +4 NEW/+20 CPP SPLIT candidates =172–192 (146HPP/26–46CPP); 169 조건부 산술 only, 추가 owner/TU/forwarding 미반영. FSR 개별 근거 전 일괄 split 승인 없음. no physical path moves, no actual product changes.
- B04 WIRE_SCHEMA canonical 유지. DYN graph vs Opcode candidate: immutable plan/per-layout binding, profile/RX policy, SizeProof, exact/bare/framed/evolution, recursive bound, atomic stage, BoundKeyHash L71–86. DynamicCodec.hpp L758/762 및 DynamicDecode.cpp L295–326에 graph bare prefix와 commit 성공 시 consumed 갱신 존재, Exact만 구현 주장 교정. DYN direct L49 written=0 bytes unspecified vs SUP_COMMON serialize_into entire span unchanged. WIRE_SCHEMA L7–18,21–41 knowledge/provenance vs actual optional fields, 의미 검증 OPEN. canonical 개정 별도 승인.
- R5 권고: 추가 Gemini 전체 반복 대신 자체 실소스/함수/호출자 상세 감사와 위 조건을 해결. 사용자 승인 전 제품/계약/fixture 변경 금지, 기존 008 PARTIAL/009b HOLD/WP13·14 OPEN 및 32/42 scope 유지. 원문 local TXT append bytes 보존, Git 원장/hash만. 168 기존 path candidate 행 및 32 기존 issue R5 조건 append, prior status 유지(6 partial+162 preliminary, final0). 실제 성능/실행/외부 vendor 신규 전수 검증 없음.


### 5.9 AR-008A-02a — static leaf partial source audit recovery (DCR-531)

- Active branch confirmed DCR-530 4bfba58602756985e1da40d40cecf034e1572d8c; prior DCR-531 was not on branch. Five source blobs matched baseline ledger. Recovered user's prior review by source re-reading; no new Gemini response or final judgment asserted.
- AR-A02-01: StaticScalarCodec.hpp L89–113 (target/consumed vs input/budget but no input vs budget before reserve_core_decode L105); StaticTextCodec.hpp L60–87 (target object/storage vs input and object vs budget but no input vs budget before charge L73). StaticFinalStructCodec.hpp L349–352 already checks all three object ranges. A valid borrowed view into budget object representation can change during debit. Design candidate: reuse ByteView.hpp L6–9 with checked non-overlap helper prior to debit; no new helper file, no pinned Core edits; preserve distinct exact/prefix contracts and no refund. Actual budget representation witness, target backing alias, other codecs/callers and status precedence OPEN. This is a project safety issue, not a new OMG clause violation.
- ScalarPrint L15–25 and StaticScalarCodec L75–79 are integral-only diagnostics; FP diagnostic portable policy candidate, key semantics separate. FixedScalarKeyWriter L12–38 already lowered BE PLAIN_CDR2 fixed bool/int32; preserve installed interface. CanonicalBoolean L9–12 strict Boolean octet domain, not UInt8/Byte; existing typed Boolean collection aliases preserved. StaticTextCodec L81–87 independent candidate/swap preserved. STAT/SUP_STATIC/SUP_COMMON/COMMON/SIZE/TXT crosswalk partial; external callers/vendors, ABI, strict peak and complete semantic proof OPEN. Related AR-P1-11/P2-08/P2-10 prior dispositions preserved, final PENDING.
- R5 agreed directions incorporated as constraints: in-place 168 paths, no forced merge/split/target count; +4/+20/24 candidates only, common semantic engine and pinned CDR, DAT-free static leaf; 42 canonical meanings unchanged; no product change until final design approval. Own partial 11/168, preliminary 157/168, final 0/168, 0/32, 0/25; 008 PARTIAL, 009b HOLD, WP13/14 and G1–G7 OPEN. NOT RUN / NOT MEASURED. Next AR-008A-02b StaticTypeSupport, StaticFinalStructCodec, StructureTypeSupportConversion, CollectionTypeSupportConversion.


### 5.10 AR-008A-02b — Static TypeSupport / aggregate / conversion bridge (DCR-532)

- Parent dd842be8b3b58b27c383cf8e6e4628f412a728ea; four product blobs matched existing 168-file ledger. User explicitly reiterated Gemini agreed directions must be reflected. R1–R5 histories retained; agreed in-place/semantic/shared engine/ABA/contract preservation directions adopted as design constraints, NOT approval to edit products. Candidate +4/+20 and 24 nodes remain unapproved.
- StaticTypeSupport.hpp L13–67,89–127,275–345,371–455,464–481: legacy profiles/aliases and default constructor admission, immutable State binding, logical budget, sample pins and selected codec dispatch. TypeSupport.hpp L78–98/143–161 checks identity/control-block and pins weak sample. Existing DAT-free static leaf: CMake adapter L84–104 staged allowlist/generated isolated include; root L366–371 installed wire headers. SUP_STATIC canonical L10,18–46/STAT L7–31/SUP_COMMON L69–80 are not full product equivalents: ValidatedProfile/DecodePolicy, reviewed publish traits, size proof, key/registration/diagnostic and framed prefix need actual mapping. No vtable/layout/installed interface change assumed safe.
- StaticFinalStructCodec.hpp L181–218 explicit field pack proof limited, L65–96/424–475 fixed primitive arrays and nested same CDR origin, L478–490 exact profiles; OMG XTypes1.3 §7.4.3.1 Table35 FINAL XCDR1 PLAIN_CDR/XCDR2 PLAIN_CDR2, APPENDABLE XCDR1 PLAIN_CDR/XCDR2 DELIMITED_CDR, MUTABLE PL_CDR/PL_CDR2. L376–382 exact end+remaining checks intentionally reject mismatched schema; retain exact API, general evolution separate profile/reader semantics. L367–382 budgeted heap candidate + no-throw copy; small stack/reusable candidate proposal only after reviewed size/stack total/ownership/nonalias and allocator proof. L144–156 integral diagnostic and key gate; §7.2.2.4.4.8 primitive key and array/sequence admissibility, §7.6.8 key projection; FP diagnostic and canonical key correctness separate.
- StructureTypeSupportConversion.hpp L19–64 pins two samples, maps actual layout/member descriptors, one StagedWrite or bound revision; L332–337 one checked commit; L356–370 one typed seed candidate and replace_final; L392–463 map validates count, flags/key and aliases, but L440–441 calls ScalarValueTransfer::kind<V>() for array => None (ScalarTypeSupportConversion.hpp L15–27). Existing StaticArrayField supported in codec but unsupported in bridge. Retain exact value transfer; explicit array field branch candidate with rank/extent/Kind/element flags/declared-node/optional/key checks and no raw bool/native representation assumption. L469–569 recursive same stage/candidate. DynamicTypeSupport.cpp L665–806 non-template helper owner; T09b only candidate. Mapping vector creation L407–418 and stage copy cost are hypotheses, no benchmark. Existing child/path/optional flags preserved; full Stage generation/ABA proof OPEN.
- CollectionTypeSupportConversion.hpp L22–55 fixed direct block transfer vs L60–83 one stage resize and write; L88–122 one bound read, static cap then checked multiply, vector candidate and swap. L126–129 uint8_t maps Boolean only; DynamicTypeSupport.cpp L651–663 alias/shape/rank/extent/element Kind. Root uint8_t scalar maps UInt8; semantic descriptor required, keep old Boolean profile behavior. PrimitiveCodecGenerator.hpp L79–107 emits only Boolean/Int32 and existing installed primitive include; native_dynamic_codec_extended_test.cpp L70–80 text parity/DAT-free expectation, native_dynamic_codec_test.cpp L852–859,893–902 rank/bound/budget callers and L934–946,1266–1312,1342–1389 structure callers. native_final_aggregate_codec_test.cpp L793–847,890–936,1135–1204 codec, optional/key/arrays. Existing fixtures only read, never executed. External consumer and full generated code/ABI matrix OPEN.
- AR-A02-01 extended: actual existing byte_ranges_overlap in BulkAccess.hpp L29–36; candidate single definition at neutral ByteView.hpp with old BulkAccess include compatibility, no new helper or DAT dependency. TypeSupport.hpp from_cdr_buffer L172–183 calls create_data (budget debit) before downstream decode, so checking only codec is too late. TypedBlock.cpp L248–288 invokes validate_bulk_request before overlap checks, BulkAccess.hpp L21–26 debits; NativeData.cpp L711–732 locate_block precedes block checks. Check caller entrypoints before first debit affecting admitted spans, preserve valid span precondition and nonrefundable consumed work; actual aliases/status precedence/full call chain OPEN. OperationBudget.hpp L113–118 confirms in-place debit. Do not indiscriminately disallow supported overlapping native memmove.
- AR-A02-02 contract admission ambiguity: SUP_COMMON.hpp L73–74 requires failure written=0 and entire caller span unchanged; TypeSupport.hpp L107–118 rejects output overlapping written/budget/sample before zeroing written. Both guarantees cannot hold simultaneously for arbitrary overlapping written/output. Preserve invalid-call no-write and valid-call failure guarantee, require explicit admission/precondition proof in canonical crosswalk before separate approval; no canonical amendment. Also audit from_cdr_buffer and all serialization entrypoint aliases. Not a normative OMG violation by itself.
- NativeData.cpp L711–732 -> TypedBlock bulk validates then copies/memmoves; NativeDataAccess.cpp L144–150,944–950,978–1006,1093–1119 one bound revision/staged payload, verify then swap, abort drops stage; logical charges not allocator peak and no ABA closure. Existing product exact profiles, not broad conformance claim. OMG 1.3 official PDF text verified §§7.2.2.4.4.8/7.4.1.1.1/7.4.3.1; page screenshots unavailable from official PDF endpoint; 1.4 separately, no new vendor-source equivalence proof.
- Four new partial file rows; 15 SELF_REVIEW_PARTIAL /153 SELF_REVIEW_PRELIMINARY_PLAN, 0 final of168/32/25. Previous 32 issues kept PENDING; related AR-P0-01/P1-03/P1-11/P2-08/P2-10 append. No new product source/contract/fixture, no file moves/merges/splits. WP13/14 G1–G7 OPEN, 008 PARTIAL, 009b HOLD, protected branches/paths unchanged. NOT RUN/NOT MEASURED. Next AR-008A-03 P0 IDL parser actual lexical grammar/primitive aliases/annotations/names/scoping against IDL4.2 and XTypes1.3, exact file paths/issue/contract/caller ledger before approval; remaining static external/ABI/peak/evolution proof OPEN.

