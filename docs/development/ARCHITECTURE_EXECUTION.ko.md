## 2026-12-12 — T0 구조 표본 순서 및 슬롯 조회

- 원격 부모 5ae241ec4a0b666023a9759a0323dc3536c345df. 실제 가시 순서와 선언/슬롯 주소를 분리한 StructureSampleIndexView, 가변 컬렉션과 공유하는 내부 SampleIndex. Optional 생략을 포함해 범위, 중복, 소유권을 검증했다.
- GCC 14.2 및 Clang 19.1.7 ASan/UBSan 증분: 모듈/격리/의존성 각각 3/3, 같은 후보 import/draft 통합 1/1, 내부 모듈 inventory 통과. [근거](../reviews/R0_34_T0_STRUCTURE_SAMPLE_INDEX.md). 전체 회귀/설치/LSan/Windows/vendor/독립 리뷰 미실행.
- T0 OPEN, T1 미착수. 다음은 value/loan 및 Unknown 초기화, native/import 공통 발행 실패와 DAG. 관련 계약 이후 T1 scalar/structure.

---

## 2026-12-12 — T0 배열 주소 계약 / T3 Range 한도 시험

[구현 및 검증](../reviews/R0_34_T0_ARRAY_ADDRESS.md). ArrayIndexLayout, IDL 순서, alias/snapshot, uint64 extent 및 budget, Complete import/draft 연계; GCC/Clang 집중 및 격리/의존성 시험 통과. T0 OPEN, T1 미착수. 기존 SOLID 개발 순서 유지; T4 완료 기준 별도 변경 없음.

---

## 2026-12-12 — SOLID 기반 계약 우선 다중 모듈 개발 (최신 사용자 지시)

AGENTS.md의 SOLID/contract-first multi-module batches를 적용한다. 모듈의 책임·의존·의미 계약·소유권·수명·오류·budget·rollback을 먼저 정의하고 독립 write set을 배치 개발한다. 각 모듈 집중 검증 → 변경 edge의 실제 통합 시험 → 주요 gate 전체 회귀 순서. 계약 변경은 근거/영향 분석 및 소비자 재검증. 독립 기능은 선행 가능하되 미확정 계약의 의존 구현은 차단. 불필요한 추상 클래스/가상 호출/DLL 금지, 단일 의미 모델/고정 CDR 유지. 상세 보고는 저장소에 기록하고 사용자 중간 보고 최소화. T4 1주 목표는 계획이며 완료 보장/검증 면제 아님. [이번 배치 증거](../reviews/R0_34_SOLID_BATCH_UNION_IMPORT.md).

---

## 2026-12-12 — T0 typed range/key 조회 체크포인트

[구현 및 검증](../reviews/R0_34_T0_TYPED_RANGE_KEY_VIEW.md): 기존 의미 권위에 직접 위임, declaring site, typed range 및 default 진단, top-level key projection. GCC 집중 16/16, Clang sanitizer 2/2. T0 OPEN/T1 미착수. NEXT 공통 발행 parity/fault-injection, union/collection 주소, sample index/value/loan 및 DAG, Unknown runtime policy, 최신 전체 Linux/install gate. 15 영역 coverage는 전체 개발 완료율 아님.

---

## 2026-12-12 — 최신 T0 Default provenance 체크포인트

[실제 구현/재검토/검증](../reviews/R0_34_T0_DEFAULT_PROVENANCE.md). 기존 슬롯/독립 TypeView 유지. MemberDefaults Unknown, Complete import/draft remap, exact equality, range 진단 구현. 최신 전체 ZIP tree 일치 및 pinned CDR GCC 연계; 집중 CTest 29/29, Clang sanitizer 4/4. T0 OPEN/T1 미착수. NEXT range/key provenance, common publication parity, union/collection 주소, sample index/value/loan 및 Unknown runtime policy와 draft DAG, 최신 전체 Linux/설치 gate. DSS 범위 제외 유지.

---

## 2026-12-12 — 최신 T0 구조체 슬롯 체크포인트

[구현·검증·잔여 계약](../reviews/R0_34_T0_STRUCTURE_SLOT_CONTRACT.md). StructureSlotLayout 구현 및 격리 GCC/Clang sanitizer 각 1/1. T0 OPEN. 다음은 의미 provenance 및 typed default/range/key, common publish, value/loan/draft DAG와 전체 Linux/설치 gate. 이전 11-module 설명은 아키텍처 반영 시점 기록이며 이후 독립 type_view 추가됨. Native T1 미착수.

---

# XTypes 현재 아키텍처 및 개발 실행 기준 — 통합 리뷰 r2

2026-12-12. Gemini, Claude, 사용자 전달 Codex 리뷰를 통합한 [상세 판정 r2](../reviews/R0_34_ARCHITECTURE_REVIEW_CONSOLIDATED_R2.ko.md)를 보존하고, 사용자 요청에 따라 개발 재개 기준으로 등록한다. 상세 판정의 원본 SHA256: `2b0c9b8126c007022e4bf7fb6210492bcb866ef31c7624c719e7b814b2d74424`.

## 1. 적용 범위 및 기준선

- 활성 개발 브랜치: `ryudegel/dds-xtypes`, `xtypes-redesign-wip-annotation-type`. 아키텍처 반영 전 원격 코드 HEAD `c0cac45b59aaf0c203820b882162ef7374fd25aa`, tree `bb198da0dd5c96214fb31253739747e97cfee9a4`. dds-cdr pin `f9363e7a68124da5746da2ca1a2cc6383116c353`. 이 문서 추가는 설계/개발 관리 변경이며 C++ 구현 변경이나 신규 시험이 아니다.
- 기존 구현과 검증 이력은 보존한다. **기존 Stage 6 모든 잔여 항목의 선행 완료를 요구하던 순서를 T0~T5의 의존 계약 기반 순서로 변경한다.** 기존 Stage 1~8 기록은 역사적 매핑이고 미완료 표준 요구사항을 면제하지 않는다. 이 문서와 r2의 실행 기준이 이전 문서의 NEXT/순서 및 충돌하는 설계 초안보다 우선한다. 표준 준수, 검증, 소유권 및 보안에 관한 기존 필수 계약은 유지한다.
- 세 리뷰는 설계 평가 근거다. 지적 사항을 실제 재현 결함으로 간주하지 않으며, 전체 소스 독립 검증/성능 측정을 대신하지 않는다. DynamicData는 조건부 착수, 제품 출시는 NO-GO. T0 통과는 아직 선언하지 않는다.

## 2. 목표 아키텍처와 책임

아래 화살표는 소비자에서 제공자로 향하는 **논리 의존**이며 모든 계층을 순차 호출하는 런타임 경로가 아니다. 점선은 코드 생성 시점의 입력/출력 관계다. 새 구조의 실제 CMake 전환은 후속 검증된 변경으로 수행한다.

```mermaid
flowchart TD
  subgraph API[표준 공개 API와 제품 경계]
    DDS[DDS 제품 통합 / TypeSupport / Registry / Lookup]
    TR[Traditional C++ facade]
    MD[Modern C++ facade]
  end
  subgraph Sem[독립 의미 및 값 처리]
    BUILD[DynamicType Builder / Factory]
    DATA[DynamicData / Value / Loan]
    DTO[TypeObject DTO / Identifier / Import]
    COMP[Assignability]
    VIEW[Read-only TypeView / TypeRef]
    MODEL[TypeArena / TypeGraph / Semantic metadata]
  end
  subgraph Tools[선택적 개발 도구]
    SRC[IDL / XML / XSD / JSON frontend]
    GEN[Host code generator]
  end
  subgraph Wire[직렬화 및 Key 처리]
    IR[Semantic lowering / Key projection]
    PLAN[Dynamic compiled plan / codec]
    STATIC[Generated static direct codec]
    TW[TypeObject canonical codec]
    KD[Dynamic key adapter]
    KS[Generated static key adapter]
    CDR[공용 dds-cdr Core]
  end
  DDS --> TR & MD & COMP & TW & PLAN & STATIC & KD & KS
  TR --> VIEW & BUILD
  MD --> VIEW & BUILD
  BUILD --> VIEW
  DATA --> VIEW
  DTO --> VIEW
  COMP --> VIEW & DTO
  VIEW --> MODEL
  SRC --> BUILD
  IR --> VIEW
  GEN --> SRC & IR
  GEN -. generation .-> STATIC & KS
  PLAN --> IR & DATA & CDR
  STATIC --> CDR
  TW --> DTO & CDR
  KD --> DATA & IR & CDR
  KS --> CDR
```

TypeSupport의 정적↔동적 변환은 선택한 통합 경계에 위치한다. DynamicData의 표준 facade는 TypeRef/TypeView를 해당 PSM 객체로 변환할 수 있으나 native 값 저장소는 PSM/Builder/Parser/CDR에 의존하지 않는다. Factory의 표준 TypeObject/URI/document 연산은 full 구성에서 실제 importer/frontend를 연결한다. native-only 구성의 독립성을 확보하더라도 해당 구성을 OMG Minimal 프로파일이라고 부르지 않는다.

| 책임 | 설계 계약 |
|---|---|
| 공통 모델 | 단일 권위 있는 타입 의미 체계; 여러 불변 Arena snapshot 허용. TypeRef의 소유권 및 site identity 검증. 해석된 flags/default/range/annotation의 의미 일치, 원본 lexical/선언 정보와 unknown의 구분. 기존 sidecar 유지 가능. |
| 읽기 뷰 / Builder | 읽기 전용 소비자는 가변 Builder/Descriptor 편집에 역의존하지 않는다. 생성·편집·import는 공통 불변식, 실패 시 무발행, 이전 snapshot 불변, 재시도 계약을 만족한다. |
| DynamicData | 저장 layout 및 slot은 schema 의미와 분리. MemberId, declaration index, collection index, slot, NodeId를 혼용하지 않는다. Typed scalar/bulk, optional, union, collection, loan/return/clear/clone/rollback 및 owner/epoch/lifetime 계약. |
| Traditional / Modern | 동일 native TypeRef 및 의미 구현 위에 독립 facade. 각 표준 PSM의 실제 선언, 소유권, nil, 오류 계약 검증. 반대편 PSM을 필수 경유하지 않는다. interop은 선택 확장. |
| TypeObject / Assignability | native 구조/공개 equals, Complete/Minimal equivalence, 방향성 assignability를 분리. DTO/import와 wire codec 분리, native/decoded 호환 규칙 일관성. SCC, TypeInformation, dependency closure, unknown 증거 보존. |
| Frontend / Codegen | parser는 선택적 host 기능. IDL/XML/XSD/JSON type과 data 표현 구분. 소스별 파서가 공통 모델로 lower; 별도 의미 모델/엔진 복제 금지. |
| Serialization / Key | 공유 의미 lowering; static generator가 직접 typed Core 호출 생성, dynamic만 compiled plan과 storage binding 사용. static runtime에 DynamicData 또는 runtime IR/plan 불필요. 공통 KeyHolder/KeyHash 규칙과 독립 접근 어댑터. |
| DDS Integration | 기본 제공 String/KeyedString/Bytes/KeyedBytes, TypeSupport, DynamicTypeSupport, registration 및 TypeInformation/lookup 책임. Discovery/RTPS transport, endpoint QoS, 제품 lifecycle은 DDS 제품 소유. |

### 실제 현재 모듈과 목표의 구분

`cmake/XTypesModules.cmake`는 13개 내부 INTERFACE 모듈을 정의한다. foundation, graph, scope, arena, scope_binding, annotations, model_ref, declaration_model, type_view, dynamic_data, dynamic_type, psm2012_bridge, type_object다. `design/interfaces/`의 21개 선언 초안은 별도 compile-only 검증이다. `TypeView.hpp`는 TypeRef/TypeEquality를 include하고 Builder를 직접 include하지 않는다. 편집 가능한 AnnotationDescriptorCore의 경계와 실제 소비자 include/link closure는 T0에서 검증한다. Traditional preview는 현재 TypeObjectImport를 직접 포함한다. 선택형 Complete binding 확장은 검증된 동일 native TypeRef를 Traditional 및 Modern 뷰에 직접 전달하며, 결합 설치 패키지는 두 매핑을 제공한다. 선택적 XML/TypeObject wire 및 두 PSM preview가 존재하나 최종 ABI는 아니다.

논리 모듈은 독립성/시험을 위해 유지한다. 배포 후보는 core, wire, 선택적 frontend 및 host codegen 도구이며, core/wire를 하나의 제품 바이너리로 합칠 수 있다. 3개 DLL로 확정하지 않는다. 실제 링크 맵, CDR 중복 링크, CRT/allocator/ownership/registry 인스턴스, 단일·복수 라이브러리의 ABI/성능 증거로 결정한다. 모듈 수 자체를 성능 저하로 간주하거나 근거 없이 PIMPL/전역 cache/COW/pool/lock-free 구조를 도입하지 않는다.

## 3. 개발 트랙 및 현재 진척 상태

| 트랙 | 기준선 상태 | 완료 조건 / 독립 착수 조건 |
|---|---|---|
| T0 Model Contract v1 | Arena/Graph/Ref 및 조회/Builder 핵심 존재; 계약 검증 미완료 | 아래 T0 entry 체크리스트, 독립 소비자, bounded semantics/수명/발행/rollback, 현행 Linux 회귀. |
| T1 Native DynamicData | 설계 초안; production storage 미착수 | 필요한 T0 subset 확인 후 작은 수직 구현부터 typed scalar/bulk, optional, union/collections, loan, clear/clone, 실패 및 allocation 증거. |
| T2 DynamicType / PSM | 기존 Stage 3~6의 상당 부분 및 독립 설치 preview | 표준 Descriptor/Annotation 조회/equals/consistency, Factory, 직접 PSM 래핑, ABI 및 설치. T1 구현과 독립 가능한 부분 진행; DynamicData facade는 T1 연계. |
| T3 TypeObject / Assignability / Frontend | ordinary Minimal/Complete wire 및 제한 SCC/호환성/XML 존재 | named collection, Complete SCC, TypeInformation, dependency/identity/provenance, annotation 조회, 나머지 assignability, IDL/XML/XSD/JSON. 모델 결함 외 T1 비차단. |
| T4 Serialization / Key / Codegen | 설계 중심; 기존 CDR Core 재사용 | shared lowering, static direct, dynamic plan, KeyHash, generated code, TypeSupport 변환. static path는 DynamicData 완료와 독립. |
| T5 DDS 통합 / 검증 | 본격 착수 전; 일부 Linux 증거 존재 | 전체 표준 프로파일 통합, Windows, 실제 vendor buffer 및 pub/sub, 성능·ABI, 최종 독립 리뷰. |

기존 Stage 1~2 native 완료 기록은 유지. Stage 3 의미 계약 및 Stage 4 중 모델 자체 비교는 T0 관련 subset, Stage 3 원본/전체 annotation과 Stage 4 공개 비교, Stage 5/6 Traditional/Modern은 T2 및 관련 T3. 기존 Stage 7 설치/공개 경계와 Stage 8 통합 검증은 해당 트랙별 gate와 최종 통합으로 추적한다. 완료율은 요구사항 inventory 및 실제 증거로만 산정하고 종전 임의 추정치를 새 트랙 완료율로 환산하지 않는다.

## 4. 다음 실행 배치 — T0 우선

아래 항목은 **검증 대기**이며 기존 기능이 없는 것으로 간주하지 않는다. 기존 코드/테스트를 조사해 충분한 증거가 있으면 재사용하고 실제 부족한 계약만 보완한다.

1. 최신 원격 HEAD/tree, 로컬 작업 트리, 고정 CDR 입력과 build cache를 검증한다. 이 문서의 기준선보다 새 커밋이 있으면 최신 검증된 코드 기준으로 진행한다.
2. 값 소비자가 요구하는 kind/flags/key/default/range/annotation의 권위 있는 의미 출처 및 source-only/unknown 정보를 속성별로 매핑한다. native Builder와 decoded import의 공통 불변식, 발행 및 snapshot 보존을 대조한다. 저장 위치를 무조건 이관하지 않는다.
3. TypeView/TypeRef 최소 읽기 계약 및 수명, MemberId→slot mapping을 확정하고 Builder/PSM/parser/wire/CDR 없는 독립 소비자/negative dependency 시험을 추가한다. 단순 모듈 이름 변경이나 실제 영향 없는 헤더 이동을 위한 별도 배치를 만들지 않는다.
4. primitive/string/alias, struct/inheritance, union discriminator/branch/default, enum/bitmask/bitset, collection key/value/bounds, typed default/range, optional/key projection의 지원 범위와 unknown 처리를 검증한다. lexical parsing은 값 hot path에 두지 않는다.
5. allocation/budget/rollback/failure-retry, recursion, lifetime 및 native/import 합치에 대한 관련 시험 후 최신 기준의 전체 Linux 회귀를 확보한다. 이전 103/103을 현재 전체 결과로 대체하지 않는다.
6. T0-design: draft DAG를 검토하여 read-only contract, static/dynamic KeyHash, IR/plan, TypeObject DTO/wire, TypeSupport bridge 경계를 일치시킨다. DynamicData value/loan 상태표와 dense slot 후보 ADR을 §7.5.2.11 및 PSM에 대조한다. 구현·측정 전에 최종 ABI/성능을 단정하지 않는다.
7. T0의 관련 subset 통과 후 T1 최소 구현에 착수한다. T2/T3 및 T4 static 설계의 독립 작업을 순차 배치할 수 있다. 전체 Complete SCC 또는 두 PSM의 완료는 native 값 저장소의 선행조건이 아니다. 실제 병렬 실행이나 응답 종료 후 작업을 뜻하지 않는다.

[값·초기화·loan의 T0 상태 계약](DYNAMIC_DATA_VALUE_CONTRACT.ko.md) 및 [T1 Boolean/Int32 첫 실행 증거](../reviews/R0_35_T1_SCALAR_SAMPLE.md)를 참조한다.

## 5. 표준 및 성능 gate

- XTypes 1.3 formal/2020-02-04, C++17, Windows/Linux VS2019/2022, XCDR1/2, 두 C++ mapping 유지. 공식 적합성 프로파일/버전/필수 API 및 network/optional 요구사항 inventory를 G0/T0에서 시작하여 `CONFORMANCE_XTYPES_1_3.md`에 근거와 추적 상태를 유지한다. §2 프로파일, §7.3.3 XSD, §7.6.5 기본 제공 4종, §7.6.6 TypeSupport, §7.6.8 KeyHash, TypeInformation/TypeLookup, DDS 1.4, IDL 4.2, DDS-PSM-Cxx 1.0, C++-MAP 1.2, DDS-XML/JSON 및 RTPS 판본 차이를 누락하지 않는다.
- r2의 모호성 장부(printed Annex B vs machine IDL Int8/UInt8, contextual ANY, lexical vs canonical annotation, owner equality, Bitset, singleton/anonymous/plain SCC, map profile, TypeMapping)와 RTPS 2.3/2.5 차이를 규범 원문/벤더 결과로 대조한다. XTypes 1.4 beta를 기본 규범에 혼입하지 않는다. 현재 wire 정책/고정 CDR Core는 이 문서만으로 변경하지 않는다. r2의 KeyHash 최대 직렬화 크기 경계와 Encapsulation ID 차이의 시험 fixture는 구현 시 원문 및 실제 bytes로 검증한다.
- Static direct Core vs dynamic compiled plan을 동일 표현/검증 조건으로 비교한다. Cold/warm plan·bind, size/encode/decode, allocation/copy/peak memory, p50/p99/max, 1/2/4/8 threads, 10/100/1000+ members, 64KiB/1MiB/10MiB+ 및 UMAA (비공개 corpus), XCDR1/2 LE/BE, optional/union/map/extensibility. wire-plan identity와 layout/access identity 분리; cache reuse/eviction/concurrency 및 rollback 검증. 성능 근거 없는 구조 병합 금지.
- 표준 기능 제외, 최종 프로파일, RTPS 송수신 정책, 물리 배포 및 hard-real-time/allocator budget은 확정 전 별도 결정으로 유지한다. Native Windows, 실제 vendor (RTI/Fast DDS/Cyclone DDS/OpenDDS 해당 범위), 최종 독립 코드 리뷰 및 전체 성능 검증은 면제되지 않는다. DSS는 XTypes 개발 범위 밖이다.

## 6. 실제 최신 검증 증거 (문서 반영 시점)

| 항목 | 확인된 기록 |
|---|---|
| 최신 Complete 적용 annotation wire | `c0cac45`와 동일 tree의 코드, GCC 14.2 Debug 및 Clang 17 ASan/UBSan/LSan 집중 CTest 각 6/6, 독립 설치 각 1/1. [근거](../reviews/R0_34_COMPLETE_APPLIED_ANNOTATION_WIRE.md). |
| 전체 Linux | 이전 local `f491768` 기준 GCC/Clang 각각 103/103. 최신 소스 전체 회귀 미실행. |
| 최신 기능 제한 | outer ann_custom present-empty, non-CompleteHash annotation ID, named collection 및 Complete SCC group/hash 미지원; decoded custom annotation 표준 lexical 조회 및 Modern projection 제한. |
| T0~T5 구조 전환 | 이 문서 시점에는 코드 변경 없음. T0 검증 미완료, T1 native 구현 미착수. |
| 최종 검증 | Windows/vendor/실측/최종 독립 코드 리뷰 미완료. |

## 7. 새 채팅에서 재개하는 방법

활성 브랜치 최신 HEAD와 `AGENTS.md`, `RESUME.md`, 이 문서, 상세 통합 r2, `HANDOFF.md`, `DEVELOPMENT_STATUS.md`, `ARCHITECTURE.md`, `CONFORMANCE_XTYPES_1_3.md`를 읽고 T0의 실제 미검증 계약부터 작업한다. 더 최신 실행 증거가 있으면 그것을 우선하며 과거 검증된 기능을 반복 개발하지 않는다. 변경 영향 기반 incremental 시험, major gate 전체 회귀, 검증된 소스/시험/문서를 함께 커밋. 활성 WIP만 expected HEAD 확인 후 non-force fast-forward 및 원격 확인. main/stable redesign/dds-cdr 변경 및 수동 Actions/외부 리뷰 자동 전송 금지. Codex 잔여 한도는 실제 확인 가능한 경우에만 적용하며 관측 불가 시 추정하지 않는다. 임의 진척률이나 90% 달성 선언 금지.

재개 프롬프트: `ryudegel/dds-xtypes의 xtypes-redesign-wip-annotation-type 최신 HEAD에서 AGENTS.md 및 RESUME.md를 읽고, ARCHITECTURE_EXECUTION.ko.md의 T0~T5 개발 기준에 따라 검증되지 않은 다음 작업부터 실제 개발을 계속해줘.`


## 8. 작업 종료 및 새 채팅 재개 프롬프트

사용자 요구사항(2026-12-12): 매 개발 작업 세션이 끝날 때 복사하여 새 채팅창에 바로 붙여넣을 수 있는 한국어 프롬프트를 최종 응답에 포함한다. 부분 완료, 작업 중단, 차단, 관측 가능한 한도 도달도 포함한다. 작은 내부 체크포인트마다 대화를 종료할 필요는 없다.

종료 순서: (1) 실제 작업 트리/검증 결과 확인, (2) RESUME/HANDOFF/DEVELOPMENT_STATUS에 완료·잔여·근거 갱신, (3) 검증된 소스/시험/문서 WIP non-force checkpoint 및 원격 HEAD 확인, (4) 미반영분이 있으면 복구 자료와 제약 기록, (5) 아래 프롬프트의 자리표시자를 실제 확인된 값으로 치환하여 사용자에게 전달. 미검증을 통과로 표시하지 않는다. 확인 불가능한 한도는 추정하지 않는다.

```text
ryudegel/dds-xtypes 저장소의 xtypes-redesign-wip-annotation-type 브랜치에서 XTypes 개발을 이어서 진행해줘.

마지막 확인 원격 HEAD: [SHA]
현재 개발 트랙/완료 범위: [T0~T5 및 완료 계약]
실제 검증 결과: [시험 대상 SHA/환경/통과 수 및 미검증]
미반영 변경 및 복구: [없음 또는 실제 로컬 SHA/복구 자료/차단 사유]
다음 작업: [구체적인 미완료 구현·검증 배치]

먼저 최신 원격 HEAD를 확인하고 AGENTS.md, RESUME.md, docs/development/ARCHITECTURE_EXECUTION.ko.md, docs/reviews/R0_34_ARCHITECTURE_REVIEW_CONSOLIDATED_R2.ko.md 및 관련 인수인계·검증 문서를 읽어줘. 더 최신 검증된 체크포인트를 우선하고 기존 완료 기능을 반복 개발하지 마.
OMG DDS-XTypes 1.3, C++17, Windows/Linux, Traditional/Modern 공통 모델, 단일 TypeArena 의미 모델 및 고정 dds-cdr Core를 유지해. 최신 T0~T5 기준으로 독립 가능한 모듈을 개발하고 실제 영향 범위 시험을 수행해. 검증된 개발분과 관련 MD를 활성 WIP에 non-force 반영하고 원격 HEAD를 확인해. main, stable redesign, dds-cdr은 변경하지 말고 수동 Actions도 실행하지 마.
작업 종료 시 이번 결과에 맞는 새로운 채팅창용 재개 프롬프트를 다시 생성해줘.
```

실제 사용자에게 제공하는 프롬프트는 위 예시를 그대로 복제하지 말고 당시의 상태로 갱신한다. 원격보다 새로운 로컬 작업이 남아 있다면 원격만으로 재개 가능하다고 주장하지 않는다.


## 9. 최초 T0 실제 전환 체크포인트

T0 TypeView 독립 INTERFACE 타깃 및 30개 헤더 격리 소비자 구현, 내부 논리 모듈 12개(물리 라이브러리 증가 없음). Table 53 삽입 계획은 dynamic_type 책임. GCC/Clang 집중 각각 6/6, GCC 공개 소비자 3/3. 상세 [근거](../reviews/R0_34_T0_TYPE_VIEW_BOUNDARY.md). 이 변경은 T0 전체 계약 완료 또는 T1 착수 판정이 아니다. §2의 11개 모듈 설명은 리뷰 당시 기준선이다. 나머지 T0 순서와 기존 표준/시험 gate 유지.
