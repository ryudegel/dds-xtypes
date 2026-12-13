# R2.1 구현 체크포인트 인계

2026-12-12/13 KST 작업. 5시간 잔여량 5%가 부모 작업에서 관측되어 20% 중단 조건을 적용했다. 이 환경에는 계정 한도 조회 도구가 없다. 로컬 기준 부모는 `1e6f196597b302ab97cc63497c6a3914b030da0d`, 마지막 소스 커밋은 `fdc5242569fc866e779623b5c6ca5ad69530866a`다. 최신 설계 branch 읽기 기준은 `6008d1a89e148a60ec54e3b0ebe74e19bd3145db`다. `xtypes-redesign-r2-1-impl-wire`는 이 체크포인트에서 로컬 전용이며 GitHub에서 미생성으로 확인했다. 고정 Core는 `f9363e7a68124da5746da2ca1a2cc6383116c353`다.

[구현 이력](../IMPLEMENTATION_HISTORY.ko.md)이 기존 구현, 과거 검증 SHA, 새 변경과 남은 기능의 기준이다. wire DTO 분리, ordinary Minimal/Complete root·크기 증거와 leaf 매핑 및 named collection opt-in을 이어 쓴다. DAT는 allocator/typed storage와 Int32·Boolean sequence read lease까지, T4는 fixed scalar key, Int32·Boolean exact array/sequence의 static/dynamic 경계와 첫 host header 생성까지 저장했다. 실제 컴파일·빌드·시험·CI를 시작하지 않았다. 이번 변경의 행동은 모두 미검증이며 diff와 literal include/Git inventory만 확인했다. 디자인 다이어그램은 구현 이력에서 연결한다.

다음 창에서는 새 한도와 승인 범위를 확인하고, 이 체크포인트를 새로운 경로에 복원한다. T0/T1의 배열·복합 대여, 재귀값 및 일반 staging 계약과 T3 TypeInformation pair/표준 판정, T4 일반 profile-aware IR/key/codegen의 남은 항목을 확인한다. 확정된 내부 계약부터 이어가고 완료된 slice를 반복하지 않는다. S05 공개 DDS ABI와 S09 등 미결 표준, D1 제품 승인은 각각 보류다. 승인된 전체 구현을 마친 뒤 컴파일·빌드, 모듈별 시험, 통합시험 순서로 진행한다. main/stable, 기존 WIP, 설계 브랜치와 고정 Core를 수정하지 않는다. 수동 Actions, force push와 미검증 소스 push를 금지한다.

## 2026-12-13 KST · 복원 이후 최신 체크포인트

`aa48bb60`을 ZIP의 RESTORE.sh로 정확히 복원하고 고정 Core source ZIP을 별도 경로에 풀었다. 신규 설계 `668f0dc`, 마지막 소스 `a69455cbad6607f8d43513128730c6c32a0aae93`에서 Int32/Boolean 고정 배열의 read lease와 기존 sequence owner 공용화를 반영했다. 다음은 map/복합·nested storage/loan 및 staging 계약, TypeInformation ordinary pair/비어 있지 않은 closure, T4 일반 profile-aware IR/key/codegen 중 승인된 내부 단위다. 완료 slice는 재작성하지 않는다. 계정 잔여량은 이 환경에서 조회 불가. 이번 배치 컴파일/시험 없음, D1 NO-GO, 원격 push 없음.

## 2026-12-13 · 상세 설계 재개 (최신)

9ba7762 복구본에서 [COMPOSITE_DATA_DETAIL.ko.md](COMPOSITE_DATA_DETAIL.ko.md), [BUILD_DEPLOYMENT_BOUNDARIES.ko.md](BUILD_DEPLOYMENT_BOUNDARIES.ko.md)를 추가했다. 제품 코드/빌드 변경 없이 상세 설계 진행. 기존 R2 DAT 선언과 manifest를 신규 설계 델타(typed payload, selector width, nested loan 권한 및 revoke, journal, allocator error)와 동기화하기 전 범용 DAT 구현 확대 금지. 독립적으로 TypeInformation ordinary closure 및 COMP/IR/SIZE/DYN/GEN 설계를 진행한다. 기존 고정 slices 유지. 공개 ABI/S08/S09 등 미결과 D1 No-Go 유지. 승인 전체 구현 → 컴파일 → 모듈 시험 → 통합시험 순서 유지.

## 2026-12-13 · GitHub 기준 재개 및 HistoryCache 경계 (최신)

사용자가 `76c5b43005c62eec6b6fa27840028c1e6d52a93c`까지 기존 73개 커밋을 원격 `xtypes-redesign-r2-1-impl-wire`에 보존했다. 이제 ZIP 복원이 기본 경로가 아니다. 활성 원격 브랜치의 HEAD를 확인하고 기존 이력/승인 범위를 확인하여 동일 브랜치에 직접 커밋한다. 로컬 전용/미검증 push 금지의 과거 지시는 활성 작업 브랜치의 명시 승인된 체크포인트 저장에 한해 대체한다. 변경의 미검증 여부는 유지한다. [DDS 표본 소유권 경계](DDS_HISTORY_BOUNDARY.ko.md): DAT는 개별 객체 값/수명만, DDS Core가 history/instance/QoS/reader loan 소유. 다음 DAT 계약 동기화 및 TypeInformation ordinary closure. 제품 소스/ABI/고정 Core 변경 없음, D1 NO-GO, 컴파일·시험 보류.

## 2026-12-13 · DAT 선언 동기화 및 ordinary closure 설계 (최신)

원격 부모 `e67d3f0c99eac85d650526773a604eebd42cb8d7`. DAT.hpp와 CONTRACTS.md의 DAT 선언 본문을 동일 갱신했다. [복합 상세](COMPOSITE_DATA_DETAIL.ko.md) §7의 scalar vs compound 접근, selector/epoch, nested LoanMode 및 journal 정책을 적용한다. [TypeInformation](TYPE_INFORMATION.ko.md)의 ordinary closure mapping 설계는 기존 evidence/leaf/projection을 재사용한다. 다음: DYN scalar/compound binding 선언 및 TYPEID/TW/TOBJ_DTO evidence 계약 동기화, COMP/IR/SIZE/GEN 상세 설계. 독립 리뷰 및 S05/S08/S09, D1 승인 미완. 제품 소스·빌드 변경 없음, 컴파일/시험 없음. GitHub 동일 브랜치 원격 HEAD를 기준으로 재개.

## 2026-12-13 · DAT–DYN 및 TYPEID/TW 상세 계약 동기화 (최신)

부모 `a0fa96283030ca2c7e831ede80f3b31bc5813c0d`. [새 창 현재 체크포인트](../../../CURRENT_CHECKPOINT.ko.md) 우선. 5개 계약 헤더 및 manifest 동기화; DAT scalar root/union/presence, DYN bound access kind, TOBJ_DTO ordinary edge, TYPEID verified closure/pair, TW TypeInformation exact/explicit extent 설계. 기존 evidence 및 CDR 재사용. COMP/WIRE_SCHEMA 다음, 이후 IR/SIZE/DYN 상세 보강. 컴파일/시험 미실행; 실제 source/ABI/standard gates 및 독립 리뷰 미완. GitHub 활성 브랜치 최신 HEAD 기준으로 재개.

## 2026-12-13 · TypeCompatibility 상세 (최신)

부모 `3bf0a756e0c74cbb9077c5c4527f06ad98fca697`. [현재 체크포인트](../../../CURRENT_CHECKPOINT.ko.md) 우선. [상세 설계](TYPE_COMPATIBILITY_DETAIL.ko.md)와 WIRE_SCHEMA/COMP_NATIVE/COMP_EVIDENCE 계약 동기화. 기존 typed/Minimal 구현 보존. 다음 IR/SIZE/DYN: recursive size/profile/key proof, conversion context 소비 및 static parity. 실제 구현/표준 판정/독립 리뷰 미완. D1 NO-GO, 컴파일·시험 없음.

## 2026-12-13 · Serialization 상세 (최신)

부모 bc5405337baeb13467860c104ab74c2bfecd41b6. [현재 체크포인트](../../../CURRENT_CHECKPOINT.ko.md) 우선. [상세 설계](SERIALIZATION_DETAIL.ko.md)와 COMMON/IR/SIZE/DYN 계약 동기화. 기존 typed/key/Core 재사용, exact proof/threshold witness 및 opcode/COMP-DAT 연동, 외부 direct-write Core 지원 미확정. 다음 TypeParser/GEN → Discovery/Support → LanguageBinding. 실제 구현/표준 판정/독립 리뷰 미완. D1 NO-GO, compile/test 없음.

## 2026-12-13 · GEN 후순위 범위 조정 (최신)

부모 b32f7bf1b367941b68a3c313c8d36b927192f861. [범위 결정](CODEGEN_PHASE_BOUNDARY.ko.md), [현재 체크포인트](../../../CURRENT_CHECKPOINT.ko.md). M11 자체 1차 개발·독립 리뷰 제외(DEFERRED_GEN), 최하위 별도 후속. STAT/SUP_STATIC/shared IR/SIZE 및 정적 타입 fixture 검증은 1차. 다음 TypeParser(runtime 범위), Discovery/Support, LanguageBinding. 기존 제품 코드·Core 불변, compile/test 없음, D1 NO-GO.

## 2026-12-13 · TypeParser runtime 상세 (최신)

부모 99242f09e8dc9f4c159b917036fa550ab4139a8a. [현재 체크포인트](../../../CURRENT_CHECKPOINT.ko.md) 우선. [상세 설계](TYPE_PARSER_DETAIL.ko.md)와 FRONT_SPI/FRONT_IDL/FRONT_XML 선언 동기화. 기존 XML/Builder/Scope/constant 재사용. optional provider 및 source budget/IDL subset/immutable atomic publication. 실제 구현 및 grammar/PSM/독립 리뷰 미완, GEN 후속. 다음 TypeDiscovery→TypeSupport→LanguageBinding, D1 NO-GO. compile/test 없음.

## 2026-12-13 · TypeDiscovery 상세 (최신)

부모 f68e04deb443dd2dd02f129fdb2cc85465b32e5d. [현재 체크포인트](../../../CURRENT_CHECKPOINT.ko.md) 우선. [상세](TYPE_DISCOVERY_DETAIL.ko.md), LOOK/REGISTRY/MATCH 및 manifest 동기화. Core 기존 discovery/RPC/등록 adapter 경계, bounded correlated assembly/pagination, registration 및 endpoint 독립 pin, match snapshot/reader policy. 다음 TypeSupport→LanguageBinding, GEN 후속. 실제 구현/표준/ABI/독립 리뷰 미완. D1 NO-GO, compile/test 없음.

## 2026-12-13 · TypeSupport 상세 (최신)

부모 a3f1b7a56c734e7dc4f6d60b41d53d7d1c162e90. [현재 체크포인트](../../../CURRENT_CHECKPOINT.ko.md) 우선. [상세](TYPE_SUPPORT_DETAIL.ko.md), SUP_STATIC/SUP_DYNAMIC/SUP_CONVERT/DDS_COMPOSE 및 manifest 동기화. native codec identity/registry 독립, profile/initial value/typed bridge, optional DDS metadata/registration 및 4 builtin. 다음 LanguageBinding → runtime 계약/diagram/gate 감사. 실제 구현/표준/ABI/독립 리뷰 미완. D1 NO-GO, GEN 후속, compile/test 없음.

## 2026-12-13 · LanguageBinding 상세 (최신)

부모 1a7735a85b3c8298c8b31346d89f0ef5648bf41b. [현재 체크포인트](../../../CURRENT_CHECKPOINT.ko.md) 우선. [상세](LANGUAGE_BINDING_DETAIL.ko.md), DAT/7 API 계약 및 manifest 동기화. 기존 type preview/interop 재사용, factory/loan/error 및 optional provider/import. 11개 runtime 설계 후보 확보. 다음 전체 contract audit/derived diagram refresh/G1–G7 evidence 및 review scope. 실제 public DynamicData/ABI/S05/S08/독립 리뷰 미완. GEN 후속, D1 NO-GO, compile/test 없음.

## 2026-12-13 · GEN 상세 및 전체 자체 감사 (최신)

부모 81252ac68cac31fd2e18cfb25f8760cc16f3e174. [현재 체크포인트](../../../CURRENT_CHECKPOINT.ko.md), [GEN](CODE_GENERATOR_DETAIL.ko.md), [전체 감사](INTEGRATED_DESIGN_AUDIT.ko.md). GEN 상세 설계와 전체 감사 포함, 구현/자체 독립 리뷰 후속. 41/89 DAG, 10 assertions, header/manifest delta 및 closure 수정, A01–A15. 다음 A04/A05/A07/A08/A12/A13, source/class/review trace 및 전체 derived artifacts, S01–S16/G1–G7. D1 NO-GO, compile/test 없음.

## 2026-12-13 최신 설계 방향: ddsgen

사용자 확정 명칭은 **ddsgen**. [DDSGEN_DECISION](DDSGEN_DECISION.ko.md)이 이전 명칭/언어/GEN 공용 IR 의존 설명에 우선한다. Python 기반 독립 개발 도구 방향이며 기존 C++ GEN 상세 계약은 역사적 후보로 보존. 공통 C++ IR 및 WirePlan 재사용을 강제하지 않는다. runtime 11개 모듈 및 도구 별도 관리, 정적·동적 wire parity 검증 유지. D1 NO-GO.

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
