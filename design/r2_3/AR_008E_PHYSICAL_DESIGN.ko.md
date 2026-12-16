# AR-008E 물리 배치 자체 설계 검토 — DCR-543

기준 b77838a3b219d6f07a485da0602709052d470f4a · 2026-12-16 · CONDITIONAL / 구현 승인 없음

## E-02 Wire와 discovery

1. CompleteXcdr2Wire.hpp:19–155 및 MinimalXcdr2Wire.hpp:17–140은 선언을 두고 이미 TypeObjectWire.cpp에서 양쪽 공개 진입점을 정의한다. Complete:21의 Wire alias와 Minimal:142–145 friend 경계를 유지한다. Complete:156–326 그룹·ordinary 검증은 기존 CPP의 Complete 정의와 함께 배치할 수 있다. Minimal:159–285 검증 본체도 같은 CPP가 우선이다. 새 두 CPP나 통합 헤더는 보류한다. Minimal:296–315와 456·672 부근 template는 인스턴스 집합 확인 전 유지한다. 외부 인스턴스가 없는 경우에만 TU 내부화를 검토한다. private 접근은 멤버로 남기며 단일 TU 자유 함수만 익명 영역에 둔다.
2. adapters/dds_cdr/CMakeLists.txt:7–12,69–81에서 설치 목록과 staged wire leaf, LINK_ONLY archive가 구분된다. OrdinaryTypeInformation.hpp는 두 Wire 헤더를 직접 사용한다. TypeObjectWire.cpp:608–617의 scc_extents 및 SCC 거부, 634 부근 CompleteHash 조건은 검증 범위 제한이다. 함수 위치를 바꿔도 해소되지 않는다. Minimal/SCC 지원을 입증하기 전 기존 evidence 경로를 폐기하지 않는다. 향후 prefix/trailing, 잘못된 DHEADER·hash, SCC 순서·중복·외부 dependency와 budget 한도에서 상태 및 원본 바이트를 대조한다.
3. TypeDiscoveryXcdr2.hpp의 55개 전이 의존과 제품 내부 직접 includer 0을 구분한다. 344의 snapshot 검증은 459·473·756·769에서 호출된다. 638–640, 676–680의 reserve→fill과 883 이후 Projection은 같은 구현에 둔다. S01 이전 시 Projection은 private 중첩 선언만 남기고 이를 생성하는 모든 비템플릿 본체를 함께 옮긴다. 829의 내부 template는 사용 지점과 함께, 260의 외부 template는 정의를 보존한다. 50–85의 SCC 판정과 537·590 양방향 비교는 기존 정책을 호출한다. 새 TU는 discovery 소비자에만 연결하고 wire leaf의 TypeObjectWire.cpp에 흡수하지 않는다. 개별 header 소비자의 신규 링크 요구가 해소되기 전에는 적용하지 않는다.

## E-03 대형 파일 16개

위 3개와 §5.20의 IdlTypeParser.cpp, NativeData.cpp, NativeDataAccess.cpp 외 10개를 다음과 같이 배치한다. 800줄은 검토 문턱이며 분리 기준으로 쓰지 않는다.

| 파일 | 현재 근거와 배치안 | 회귀 조건 |
|---|---|---|
| DynamicCodec.hpp | 175·180·469 template 유지. 697 encode_aggregate와 782 이후 bind_decoder 선언은 기존 TX/RX 구현과 대조하고 헤더에 두 번째 실행 루프를 만들지 않는다. | graph·primitive·aggregate, exact/prefix |
| DynamicCodec.cpp | 7 compile, 402 이후 size와 867 이후 write 경로의 동일 plan 유지. DynamicDecode.cpp는 RX 담당. | XCDR1/2별 지원 범위, size/실제 길이, 실패 시 written |
| DynamicTypeSupport.cpp | 45·77 bind, 280 serialize_into, 529 register_verified. 등록이 registry 의존을 유발하므로 독립 소비자 링크를 먼저 확인하고 필요 시 기존 조립 계층에 등록 호출만 격리한다. | snapshot 동결, key, 버퍼 불변, 이중 등록 |
| MinimalTypeObject.hpp | S05. DTO 투영·검증 및 assignability의 의미를 먼저 분리한다. | Minimal 단독 링크, key와 nested coercion |
| NativeData.hpp | 1238 LoanLease와 1349 StagedWrite는 권한 계약을 유지한다. 구현은 기존 core/access/mutation에 귀속한다. | E-01 abort 후 동일 slot 재발급 금지 |
| TypeArena.hpp | S10. freeze와 검증을 함께 검토한다. | 실패한 freeze의 공개 상태 불변 |
| TypeGraphDraft.hpp | 426·766 State 복사 경로는 기존 TypeGraphDraft.cpp:48–89 import 경계와 함께 검토한다. 사본 비용은 TU 이동만으로 줄지 않는다. | 실패 주입, handle 유효성, publish 전후 동일성 |
| TypeObjectImport.hpp | 27–58 verified 진입과 friend 유지. 228 define·580 component·711 import_bitset은 기존 VerifiedTypeImport.cpp 우선 검토. Traditional DynamicType.hpp의 직접 include와 단독 링크가 제약이다. | 미검증 import 거부, SCC 재귀, bitset |
| BindingModel.cpp | 887–890 current가 build 후 조회한다. D04의 draft handle 우선 검토. 별도 읽기용 arena를 만들지 않는다. | 편집 후 stale 조회, 두 PSM 결과 |
| DescriptorModel.cpp | 177 insertion 계획, 553 link, 1084 finish는 기존 binding 구현 유지. 비교와 삽입의 실패 규칙을 분리한다. | 순환 descriptor, 불완전 정보, 한도 |

## E-04 전수 배치와 FSR

AR_008E_PLACEMENT.tsv는 168개 기존 경로를 모두 유지한다. GitHub blob SHA를 원장과 대조하고 소스의 literal include를 현재 디렉터리·include·adapter 경로로 해석했다. 직접 363개와 각 전이 개수는 008O13과 일치하며 순환은 발견되지 않았다. static 21, wire 21(공통 5)의 제품 include 폐쇄에 NativeData.hpp는 없다. 매크로·생성물·전처리 옵션·링크 심볼의 증명은 별개다. symbol은 줄 번호를 붙인 어휘 표본이며 호출 증명으로 쓰지 않는다. template 열은 행 시작 template만 집계한다. 파일별 실제 호출·기존 판정은 F 번호로 AR_008_FILE_REVIEW.tsv와 연결한다.

- FSR-001/004/010. 100줄 미만 HPP 64개는 자동 병합하지 않는다. R5 KEEP 16, REFACTOR 8, MOVE 철회 92, 설치 MERGE 철회 6, 내부 MERGE 보류 23, REMOVE 보류 3, SPLIT 후보 20. 23개는 resolver·annotation·scope·descriptor의 현재 include 경계를 유지한다. 병합 시 각 소비자에 추가되는 의존과 설치 allowlist 변경을 먼저 비교한다. DynamicExecutionTypeSupport.hpp:3은 이전 경로, AnnotationOrder.hpp는 AnnotationAttachments.hpp의 직접 의존, FixedScalarKeyLayout.hpp는 제한된 key lowering이다. 제품 역참조 0만으로 외부 미사용을 판단하지 않는다.
- FSR-002/003/005/006. 25 CPP의 기존 소유 유지. 단일 TU 보조 구현은 그 TU 안에 두고 private 멤버 및 외부 template를 일괄 이동하지 않는다. AR_008E_SPLIT.tsv는 R5 순서대로 S01–20을 부여했다. P 5개는 분리 실익 우선 검증, H 7개는 기존 헤더 유지 권고, D 8개는 선행 의존 확인 후 재판정이다. P도 생성 승인이 아니다.
- FSR-007/008. 루트 CMakeLists.txt:13–23의 INTERFACE 소비자는 out-of-line 전환 시 새 링크 의존이 생긴다. 먼저 호출 TU가 선언 소유 헤더를 직접 포함하게 한다. 기존 alias와 installed 경로를 유지하고 동일 정의의 inline/외부 중복을 금지한다. DAT OBJECT와 pinned Core는 한 번만 집계한다. S20은 NativeConversion.cpp:25–34가 NativeSchema와 WireAssignability를 호출하므로 헤더 분리 외에도 하위 구현의 DAT-free 링크가 필요하다. S17·S18·layout·NativeSchema 경계를 먼저 확인한다.
- FSR-009. 승인 후 동일 옵션에서 단독/전체 소비자의 전처리 크기·빌드 시간·archive 추출 객체·최종 text 크기, 처리량·최대 메모리·할당·복사 횟수를 전후 비교한다. 호출 비용과 인라인 손실도 포함한다. 크기·성능 개선은 미측정이다.

## E-05 신규 네 역할과 승인 조건

Git 원장 §5.8의 3 HPP + 1 CPP 산술과 AR-P0-03, AR-P1-10의 R5 기록으로 대응시킨 자체 검토다. 오프라인 R5 원문의 정확한 경로 대조는 OPEN이다. 아래 번호는 이 문서의 식별자다.

| ID | 배치 검토 | 대안과 적용 조건 |
|---|---|---|
| N1 | PROJECT 선언 HPP 조건부 | TOBJ_PROJECT 계약의 native→DTO 입력·결과 경계만 둔다. 기존 TypeObjectDto에 arena를 포함시키면 leaf로 역류한다. 독립 소비자가 없으면 비공개 선언으로 축소한다. |
| N2 | PROJECT 구현 CPP 조건부 | TypeGraph::components → 정규 순서·ID 결정 → Complete/Minimal 투영 → 기존 wire hash 검증 → 성공 시 공개. 기존 수신 import·wire leaf에 native 의존을 넣지 않는다. SCC 순서·충돌·budget 실패 및 부분 공개 방지, 009b 범위 승인 필요. |
| N3 | TraditionalDynamicCodec.hpp 보류 | PsmDynamicCodec.hpp:8–36의 null 처리와 서명을 유지한다. Traditional 단독 codec 소비·설치 수요가 확인될 때만 분리한다. |
| N4 | ModernDynamicCodec.hpp 보류 | 같은 파일 40 이하 참조 기반 위임을 유지한다. Modern 단독 사용과 두 preview 동시 사용을 검증한다. 두 브리지 모두 공통 DynamicTypeSupport를 재사용하며 기존 dual 경로를 보존한다. |

승인 후 Windows/Linux C++17에서 기존·단독 소비자, preview 00/01/10/11, staged/install, 단일 archive와 모듈별 링크, 다중 TU ODR·공개 signature·layout·심볼·생성 include를 비교한다. 실패하면 해당 이동을 보류하고 기존 소유로 복귀한다. 현 배치는 설계 검토만 수행했다. 새 타깃 수와 최종 파일 수는 미정이다. F에서 42개 계약 및 표준·벤더 근거를 확인하고 EXIT에서 독립 재검토 및 사용자 승인을 받는다.
