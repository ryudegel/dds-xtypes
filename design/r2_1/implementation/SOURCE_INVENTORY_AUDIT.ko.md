# A14 최신 소스 인벤토리 및 이관 계획

기준 94dc0f245ae050d65175389b5d1b50fa8c6dd848; 비교 기준 98edc572ca58788be9ca34fec10f1329fbaf7574 (기존 R2.1 설계 기준). Git tree recursive nontruncated와 기존 SOURCE_DISPOSITION 104행 / SOURCE_MIGRATION 104행 / CLASS_MIGRATION 382행을 대조. 이 배치는 전수 **파일 존재 및 Git blob** 확인과 기존 기록 인계이며 모든 함수의 의미·구현 완료 여부를 검증한 것이 아님. 소스 이동·삭제·수정 없음. 컴파일·시험·CI 없음. 기존 자료는 원본 보존, 신규 인덱스가 최신 파일 범위에 우선.

## 결과
- 실제 source path 범위: include/, adapters/, frontend/, tools/의 C/C++/Python 소스 및 헤더, _test/_consumer.cpp 제외, tests/와 별도 public API test 경로 제외. 118개: 117 runtime/optional source candidates + 1 historical C++ host generator. 구 설계 초안 21개 별도. 총 139 경로(현재 118+역사 draft 21). 35개는 기존 목록 누락이지 신규 작성할 파일이 아니다.
- 구 104행 모두 최신 tree에 존재; 83개 실제 경로 중 70개가 기존 설계 기준 blob 동일, 13개 변경. 21개 historical draft는 동일. 변경된 파일은 기존 역할을 보존하고 재스캔/재검토; 동일 blob도 기능 완료/최신 설계 적합성을 뜻하지 않는다.
- 기존 382 클래스/struct 레코드(55 historical, 327 other, 중복 기록 2 포함)는 원본 행 번호와 blob으로 연결. 신규 35 파일의 클래스/자유함수 목록 및 변경 13 파일의 재계수는 아직 필요. 현재 클래스 수를 382로 단정하지 않음. 예전 12 zero-class 파일도 자유함수 검토 유지.
- 15개 SOURCE_MIGRATION 직접 검토 표식 중 9개 정확히 일치, 6개 blob 불일치. 이전 직접 검토 사실과 최신 구현 상태를 혼동하지 않는다. 신규 경로 소유권은 이전 설계/이미 확인된 코드 범위와 파일 역할 기반 후보; 이번 모든 파일 본문 개별 검증은 미실시.

| 인벤토리 상태 | 수 |
|---|---:|
| NEWLY_INVENTORIED_EXISTING_SOURCE | 34 |
| CHANGED_REVIEW_REQUIRED | 13 |
| CARRY_FORWARD | 70 |
| HISTORICAL_DRAFT | 21 |
| HISTORICAL_HOST | 1 |

| 기존 클래스 기록 이관 상태 | 수 |
|---|---:|
| PRIOR_INSPECTED_BLOB_MATCH | 38 |
| PRIOR_RECORD_CARRY_FORWARD | 169 |
| STALE_RECOUNT_REQUIRED | 120 |
| HISTORICAL | 55 |

## 주요 누락 소스 재사용 방향
- Boolean/Int32 XCDR2 array/sequence, PrimitiveArray/Sequence codecs 및 native bindings: 현재 제한 범위의 실제 구현 보존, 일반 STAT/DYN 실행에 연결.
- Complete/MinimalXcdr2Wire, TypeIdentifierWireExtent, OrdinaryWireEvidence/LeafIdentifierMapping: 이미 있는 wire/identity 알고리즘을 다시 쓰지 않는다. full closure/SCC/TypeInformation 추가만.
- Native typed collections, BasicStringSample/String8/16, restricted map/union, allocator/read-storage/layout: DAT 일반화의 재사용 기반. 새로운 전체 저장 엔진으로 대체 금지.
- AnnotationValue, CollectionDeclarationIdentity, TypeObjectDto: 이미 별도 구현된 모델/DTO 기능을 중복 추출하지 않는다.
- PrimitiveCodecGenerator.hpp: C++ history, independent Python ddsgen 후속. No runtime GEN dependency.

## 작업표
[최신 소스](SOURCE_INVENTORY_R21.tsv) 139행, [기존 클래스 행 추적](CLASS_CARRY_FORWARD_R21.tsv) 382행, [기능 책임별 작업표](IMPLEMENTATION_QUEUE_R21.tsv) 41 활성 책임(외부 CDR 포함) + GEN deferred. 작업표에는 실제 재사용 후보와 미구현/일반화/ABI 차단 기능을 분리. 설계 승인 전 신규 구현 착수 금지. 상태는 설계상 작업 분류, 구현 진척률/검증률이 아니다. 
| 작업 분류 | 활성 책임 수 |
|---|---:|
| PARTIAL_REUSE | 26 |
| PINNED_EXTERNAL | 1 |
| REUSE | 2 |
| NEW_CONTRACT | 8 |
| OPTIONAL_SCOPE | 1 |
| REUSE_ADAPT | 2 |
| BLOCKED_ABI | 1 |
총 11 runtime 관리 모듈, 41 활성 논리 책임, 87 직접 의존, CDR external; 42번째 역사 GEN 제외. 기존 CMake 14 owners 및 optional XML/adapter 실제 경계 unchanged. 별도 물리 타깃 확정은 G1.

## 다음 작업 (새 창 즉시 재개)
1. 이 배치 결과가 포함된 원격 HEAD를 기준으로 SOURCE_INVENTORY의 CLASS_FUNCTION_SCAN_REQUIRED 34 runtime 파일과 CHANGED_REVIEW_REQUIRED 13 파일의 실제 본문을 읽어 class/struct/함수 단위 재사용·보강·신규 처분과 current blob 근거를 기록. GEN 1개는 deferred. 작은 coherent batches commit; 이미 완료/근거 있는 행 반복 금지. 기존 382개 중 동일 blob carry-forward는 다시 전부 읽지 말고 미결 의미/경계만 검토. 정확한 public/field/method mapping과 class migration audit는 아직 OPEN.
2. 신규 SUP_COMMON, TypeSupport public/print/CDR 및 최신 계약으로 실제 active class/field/function index, all module class relationships, sequence/state relation checks and derived diagrams regenerate without invoking compile/check mode. Historical review candidate/final archives preserve, mark stale and create current artifact directory. G1 physical allowlist/ABI still unverified.
3. Original review trace 65+18 and G1–G7, S01–S16 cross-check. S03 policy user approved; S02 default unchanged, S05 real DDS Core ABI missing, all remaining normative/fixture acceptance open; beta/deferred tool separate. D1 NO-GO until independent review + approval. 
4. On approval only: implement remaining scope, no compile/test during implementation; once full approved implementation complete, compile → module tests → integration tests. 
