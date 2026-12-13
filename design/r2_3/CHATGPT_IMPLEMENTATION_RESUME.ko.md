# R2.3 ChatGPT 신규 대화 재개 지침 (2026-12-13)

## 기준 및 상태
- 저장소: ryudegel/dds-xtypes; 브랜치: xtypes-redesign-r2-1-impl-wire. 반드시 최신 원격 HEAD 기준. 이번 인수인계 직전 실제 소스 커밋 c0567d37c1731580f5f2ed6042af1d5f907b2366 (IMPL-023).
- 승인 설계: 1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4. 고정 dds-cdr: f9363e7a68124da5746da2ca1a2cc6383116c353. D1 OWNER_APPROVED / TECHNICAL_CONDITIONAL_GO; G1–G7/WP13 OPEN.
- Codex 중단 후 ChatGPT에서 IMPL-018~023 소스 작업을 원격에 반영했다. 현재 대화 문맥이 길어져 같은 DDS 개발 프로젝트의 신규 ChatGPT 채팅창에서 이어간다. 새로운 구현 승인 불필요. Codex로 자동 전환하지 않는다.
- 구현 코드는 저장소에 있다. 이 문서는 인수인계용이며 별도 모델/소스 복제물이 아니다. 기존 진행표에는 각 배치의 부모 SHA가 기재되므로 그 SHA를 해당 배치 결과 SHA로 오인하지 않는다.

## 재개 시 필독 (실제 원격 파일 열람)
1. AGENTS.md, CURRENT_CHECKPOINT.ko.md, 이 문서, IMPLEMENTATION_PROGRESS.ko.md.
2. final_review/INTEGRATED_DESIGN_REVIEW_AND_D1.ko.md, final_review/IMPLEMENTATION_WORKLIST_R23.tsv, DESIGN_CHANGE_REVIEW.ko.md, DESIGN_CHANGE_REGISTER_R23.tsv, REVIEW_DISPOSITION_R23.tsv.
3. DAT_IMPLEMENTATION_ALIGNMENT.ko.md, TYPE_OPERATION_SUPPORT_R23.tsv, ../r2/contracts/COMMON.hpp, ../r2/contracts/DAT.hpp, ../r2/CONTRACTS.md의 관련 부분과 해당 실제 소스.
4. CODEX_IMPLEMENTATION_RESUME.ko.md는 공통 개발 규칙 및 추후 Codex 전환용. 최신 체크포인트가 과거 착수 위치보다 우선. 이전 채팅 내용을 사용자에게 다시 요구하지 않는다.

## 지금까지 실제 소스 반영 (시험 합격 아님)
- Codex: IMPL-001 이후 기존 결함 C02/C04/C05/C06/C07/C09/C10 일부 및 단일 Arena 다중 root, 기존 narrow storage/allocator/실패 보존 개선. 정확한 범위/부분 상태는 진행표와 원본 코드 확인. 인수인계 기준 2072633f80cdbfc9063cea6f783e42edcf7a3197.
- IMPL-018 d9489d9d27be97ed8f53cde200739d81279461e0: StructureSlotLayout 선택형 PMR 회계, 원본/clone layout 공유.
- IMPL-019 9a358cd1299526c913396c319e355a3fbe0e2f80: sample_indices 정렬 경로, member_at 직접 조회, DAT 정합성 검토.
- IMPL-020 1ed799052321bd476ab9f3c66a3e42cbdc59da8b: 공통 OperationBudget/DepthGuard/Status/진단/Core 예약 후보. 실제 전체 caller 연계 아직 미완. DCR 제도.
- IMPL-021 7e02c96bc965da440d6072bc9ec64a5b28acd72a: ValueLayout compact graph, TypeRef 기반 provenance/alias/recursive graph, root MemberId 조회. Bitset layout은 DCR-008로 보류.
- IMPL-022 4e4c4098aa00720b1037af918cf574ca9308b58b: NativeData root control/payload 분리, scalar authority, ConstBoundAccess, 기존 allocator 장부 및 ScalarValue.
- IMPL-023 c0567d37c1731580f5f2ed6042af1d5f907b2366: FixedScalarStorage/FixedScalarValue로 NativeData 고정 primitive 15종, Enum/Bitmask root, create/read/write/clone/bind/주소/회계 확장. 기존 AnnotationConstant/MemberDefaults 재사용. Float128 canonical bytes, Float32/64 IEEE 조건. 실제 PSM/wire/전체 cross-kind 및 @range 미완.
- 14개 DCR 항목 독립 리뷰 대기. canonical 설계 계약은 IMPL-018~023에서 수정하지 않았다. DCR-005 legacy loan 수명 차이, DCR-008 Bitset 식별자, DCR-014 Enum/Bitmask 정책은 열린 항목이다.
- 전체 구현 완료 감사 전 configure/compile/test/CI 미실행. 테스트 소스는 작성되어 있으나 결과 없음. 제품 릴리스/표준 전수 합격/전체 구현률을 주장하지 않는다.

## 첫 번째 실제 구현 — IMPL-024 String8/String16 NativeData 통합
실제 소스를 열어 정적 검토 후 코드 수정부터 시작한다.
- include/dds/xtypes/detail/NativeData.hpp, FixedScalarStorage.hpp, ScalarValue.hpp, BasicStringSample.hpp, String8Sample.hpp, String16Sample.hpp, SampleStorageAllocator.hpp, MemberDefaults.hpp 및 TypeView/TypeRef의 관련 API.
- 기존 BasicStringSample은 자체 allocator 장부를 생성하며 복사 금지, assign에서 같은 allocator의 후보 string을 생성 후 swap한다. 기존 UTF-8/UTF-16 no-NUL 검사 및 bound, alias 기본값 해석을 재사용하되 NativeData control/payload와 문자열이 **동일 owner 장부**를 사용해야 한다. 두 번째 독립 cap 생성 금지. 공통 text helper 또는 동일 allocator를 주입하는 내부 경로 등 실제 코드를 기준으로 선택하고 중요한 상세 변경은 DCR 기록.
- std::string/std::u16string은 COMMON 전달형이며 owner 저장형과 분리한다. 입력/출력의 소유권, byte/unit 및 곱셈 overflow, bound=0, 기본값 Unknown vs 명시 초기값, UTF 검증, old+candidate+control peak, 실패 시 값/주소/revision/output 보존 및 same-allocator publication을 확인한다. 출력 owning 문자열은 호출자 소유이며 owner cap과 혼동하지 말 것. 실제 allocation 요청과 logical work 구분.
- NativeData::create/read/write/clone/bind_read/storage_usage의 기존 fixed scalar 경로가 깨지지 않도록 하고, 범용 compound/loan/stage를 구현했다고 표시하지 않는다.
- 기존 시험 파일 및 신규 fixture를 CMake 소스 목록에 연결하고 UTF 정상/비정상, bound, alias default, 큰 값, allocator 실패, output/old payload 보존 등의 시험 소스를 작성한다. 실행 금지.
- IMPL-023의 새 header/test도 정적으로 확인하고 문제를 발견하면 근거와 함께 보정한다. 컴파일 없이 빌드 성공으로 기록하지 않는다.

## 후속 구현 순서
WP04: text → 기존 typed collection 통합(정확 폭 연속 메모리; vector<bool> raw 금지) → 공통 compound/collection instance, Structure/Optional/Union/Map 및 nested/recursive → LoanLease 및 StagedWrite(실제 구현 의존성에 맞춰 세분화) → 전체 DAT 계약/API/메모리 및 budget caller 연결. DCR-008 Bitset 및 DCR-005 legacy lifetime은 독립적으로 해결하고 기능 범위에서 삭제하지 않는다.
이후 worklist WP05~WP12 및 미완 WP01~03을 순차 완료. TypeObject/TypeIdentifier/TypeInformation/SCC, compatibility/Conversion, static/dynamic XCDR1/2와 KeyHash, parser, Traditional/Modern, lookup/registry/matching, TypeSupport, 단일 제품 packaging. WP13 실제 전체 소스 완료 감사 후 최초 compile, 모듈별 시험, 통합, 상호운용/성능/ABI 및 매뉴얼. Fast DDS/Cyclone/OpenDDS 우선, 실제 RTI/S05-F 및 ddsgen은 별도 후속 범위. 상세 순서는 worklist와 D1 기준.

## 불변 개발 규칙
C++17, Windows/Linux, OMG DDS-XTypes 1.3 및 관련 표준, 1.4 beta 별도. 단일 TypeArena, 제품 라이브러리 1개/11 관리 및 독립 검증 모듈, 고정 dds-cdr. Static/Dynamic 양쪽과 Traditional/Modern 지원. 기존 코드 재사용, 병렬 저장 엔진 금지. 기능별 한글 주석을 실제 구현과 동시에 작성. 매 배치 설계 정합성 확인 및 변경 사유/대안/영향/검증/독립 리뷰 DCR 기록; 실제 canonical 변경 시 계약/관련 파생 자료 동기화. 새 사용자 승인 없이 일반 구현 계속하되 승인 범위 변경은 재승인.
최신 원격 HEAD 및 충돌 확인 후 작은 논리 단위로 실제 코드/시험 소스/진행표/체크포인트를 commit/push. [skip ci], force push 금지, 동일 브랜치 동시 작업 금지. GitHub 연결에서 가능하면 expected_sha 기반 원자적 tree/commit/ref 갱신, 원격 HEAD와 변경 경로 재확인. 현 대화는 로컬 Codex 변경이나 실시간 사용량을 볼 수 없다. 현재 문맥 잔여량은 수치 확인 불가. 계정 한도와 문맥 한도 구분.

## 신규 ChatGPT 대화용 최소 프롬프트
ryudegel/dds-xtypes 저장소의 xtypes-redesign-r2-1-impl-wire 브랜치 최신 HEAD에서 AGENTS.md, CURRENT_CHECKPOINT.ko.md, design/r2_3/CHATGPT_IMPLEMENTATION_RESUME.ko.md를 읽고 다음 미완료 기능부터 실제 구현을 계속해줘. 전체 구현 전 컴파일·시험·CI 금지, 기능별 한글 주석, 설계 정합성 및 변경 사유/DCR 독립 리뷰 기록, 배치별 GitHub 커밋과 체크포인트 갱신을 유지해줘.
