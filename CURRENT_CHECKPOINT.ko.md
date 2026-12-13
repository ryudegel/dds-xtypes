# XTypes R2.1 — 새 대화창 재개용 현재 체크포인트

저장소: ryudegel/dds-xtypes
활성 브랜치: xtypes-redesign-r2-1-impl-wire
기준: 원격 HEAD (이 파일을 포함한 커밋 또는 이후 커밋). 부모 1a7735a85b3c8298c8b31346d89f0ef5648bf41b. 최초 원격 이관 76c5b43, 기존 base 1e6f1965. 고정 dds-cdr f9363e7a68124da5746da2ca1a2cc6383116c353.

## 새 창 시작 절차 (반복 작업 금지)
1. GitHub 활성 브랜치 HEAD 조회 및 이 파일 확인. AGENTS.md, RESUME.md의 최신 항목, design/r2_1/implementation/RESTART.ko.md, design/r2_1/IMPLEMENTATION_HISTORY.ko.md 읽기. 이전 로컬 ZIP 인계는 역사 기록; 원격 HEAD가 기준. 더 최신 커밋이 있으면 그 이력 확인.
2. 완료된 기존 소스 slice와 아래 설계 완료 범위를 확인. 동일 기능/클래스/다이어그램을 다시 설계하거나 구현하지 않는다. 계약/표준 결함 발견 시 근거·영향·수정 기록.
3. 다음 미완료 상세 설계부터 실제 GitHub 변경. coherent batch마다 계약 헤더/manifest 동일 확인, 변경 파일과 검증 범위 기록, 원격 HEAD 재조회. main/stable/다른 설계 브랜치/고정 Core 변경 금지, force push 금지. [skip ci] 사용, 수동 Actions 금지. 계정/창 잔여 한도를 직접 조회할 수 없으므로 매 배치마다 원격 checkpoint 보존.

## 현재 단계
상세 설계 진행 중, D1 NO-GO. 사용자 지시: 클래스·시퀀스·상태 설계 완료 → 독립 리뷰 및 승인 → 승인된 전체 구현 → 컴파일 → 모듈별 시험 → 통합시험. 컴파일/시험/CI를 먼저 수행하지 않는다. 41 기능 책임/12 관리 모듈 유지, 물리 타깃 수 고정 금지. XTypes의 개별 값 저장과 DDS HistoryCache는 분리; DDS history/instance/QoS/reader loan 중복 금지.

## 이번까지 완료한 설계/미검증 구현
- 기존 TypeArena/Builder/View/typed DAT, ordinary wire DTO/leaf evidence, fixed scalar key, Int32/Boolean array/sequence codec 및 loan, primitive generator: 기존 소스 재사용. 현 R2.1 신규 소스 컴파일/시험 미실행. 이전 시험 결과는 해당 SHA에만 적용.
- DAT 주소/권한/typed block/staging 및 HistoryCache 경계: 설계 동기화. DAT–DYN scalar/compound 접근 바인딩 및 root/union scalar/optional presence 선언 동기화.
- TypeInformation ordinary non-empty closure: 상세 설계 및 TOBJ_DTO/TW/TYPEID 계약 동기화, 기존 evidence 모델 재사용. 실제 구현·SCC·canonical fixture·aggregate budget 미완.

- TypeCompatibility: [WireSchema/Assignability/ConversionPlan 상세](design/r2_1/implementation/TYPE_COMPATIBILITY_DETAIL.ko.md) 및 WIRE_SCHEMA/COMP_NATIVE/COMP_EVIDENCE 선언 동기화. 기존 MinimalAssignability/RelatedKeyView 재사용. 규범 미결, producer/consumer 구현 및 독립 리뷰 남음.

- Serialization: [IR/SIZE/WirePlan 상세](design/r2_1/implementation/SERIALIZATION_DETAIL.ko.md), COMMON/IR/SIZE/DYN 설계 선언 동기화. 고정 Core 헤더 직접 대조. KeySizeProof/typed opcode/COMP-DAT binding/외부 쓰기 버퍼 한계 명시. 실제 구현/표준 미결/독립 리뷰 남음.

- [CodeGenerator 범위 결정](design/r2_1/implementation/CODEGEN_PHASE_BOUNDARY.ko.md): M11 GEN host 도구 최하위 후속 작업, 1차 runtime 자체 개발·독립 리뷰 제외(DEFERRED_GEN). 기존 GEN 소스 보존. STAT/SUP_STATIC/shared IR/SIZE 및 정적 타입 수작업/기존 fixture 검증은 1차 유지. 자동 생성기를 1차 build/test 선행 조건으로 삼지 않는다.

- TypeParser: [runtime 상세 설계](design/r2_1/implementation/TYPE_PARSER_DETAIL.ko.md), FRONT_SPI/FRONT_IDL/FRONT_XML 및 manifest 동기화. 기존 XML/ScopeRegistry/Builder/IntegerExpression 재사용, optional provider, bounded resolver, IDL subset 및 atomic publication 계약. 실제 구현/grammar matrix/독립 리뷰 남음.

- TypeDiscovery: [LOOK/REGISTRY/MATCH 상세](design/r2_1/implementation/TYPE_DISCOVERY_DETAIL.ko.md) 및 3개 계약 선언 동기화. DDS Core 기존 discovery/RPC/registry와 중복 금지, immutable evidence/pagination/assembly correlation 및 registration/endpoint pin, reader policy와 representation/revision 분리. 실제 구현/S05/S09/S12/S13/독립 리뷰 남음.

- TypeSupport: [상세 설계](design/r2_1/implementation/TYPE_SUPPORT_DETAIL.ko.md), SUP_STATIC/SUP_DYNAMIC/SUP_CONVERT/DDS_COMPOSE 동기화. native codec에서 identity/registry 의존 제거, explicit profile/initial values/typed bridge 및 DDS 광고·등록/4 builtin 분리. 기존 typed codec 재사용. 실제 구현/S05/S11 및 독립 리뷰 남음.

- LanguageBinding: [상세 설계](design/r2_1/implementation/LANGUAGE_BINDING_DETAIL.ko.md), DAT 및 7개 API 계약 동기화. 기존 Traditional/Modern type preview/interop/descriptor 재사용, common factory admission/loan/status 및 optional provider/import. 실제 public DynamicData 및 ABI/표준 검증 미완. 11개 runtime 관리 모듈 기본·상세 설계 후보 확보, 동결 아님.

## 다음 배치 (아직 미완료)
1. 1차 runtime 전체 계약 정합성 감사(41 책임의 header/manifest/producer-consumer, DAG, source migration, 미결 S01–S16), 파생 diagram/index 갱신 및 G1–G7 범위별 근거 확인. S05 실제 SMART DDS ABI 등 표준 미결은 근거 확보 전 승인/구현 확대 금지. GEN 전용 지적만 DEFERRED_GEN.
2. 독립 리뷰 제출 가능 gate 확인 및 자료 준비. 모든 gate 상태를 사실대로 기록. D1 승인 뒤 기존 구현 재사용하여 신규 기능 구현, 이후에만 컴파일·시험.

3. 후속 GEN: 1차 runtime 개발·검증 이후 별도 상세 설계/구현/리뷰 및 생성 결과 검증. 기존 gate/지적은 GEN 전용과 공용으로 구분하고 삭제하지 않는다.

현재 체크포인트는 설계이며 제품 소스 변경/컴파일/시험을 주장하지 않는다. 새 창 프롬프트: “ryudegel/dds-xtypes의 xtypes-redesign-r2-1-impl-wire 최신 HEAD에서 CURRENT_CHECKPOINT.ko.md와 AGENTS.md를 읽고 다음 미완료 설계부터 계속 진행해. 원격에 커밋하고 HEAD를 검증해.”
