# DDS XTypes R2 — 3개 독립 리뷰 통합 및 설계 결정 후보

기준 HEAD `8ba382ce139f1b791b26e330bd7e0680174f4572`, Core `f9363e7a68124da5746da2ca1a2cc6383116c353`. 작성: 2026-12-12.
**상태: D1 No-Go 유지.** 3개 보고서 원본 65개 지적을 21개 주제별 작업 묶음에 연결했다. 21은 고유 결함의 개수가 아니라 primary 분류 수다. 모든 항목 OPEN. 구현·GitHub 변경 없음.

## 1. 원본 입력과 추적

- A: `XTypes_Design_R1_Review.md` (SHA-256 `c97b6ca85b9005c546d06f82071e51207e1831970dad14db41942e0bb878bed8`)
- B: `DDS_XTypes_Design_R1_Independent_Review_8ba382c.ko.md.txt` (SHA-256 `0ccd4172113dddbcfeb81a55328adc419f36970e9b76e2cfebfc8f54b29d18ae`)
- C: `DDS XTypes 목표 상세 설계 R1 독립 아키텍처 설계 검토 보고서.md` (SHA-256 `f2cfce9a2de81cb9e9c1048671ba54a141bf4f48b6a70bb2c3117dca042a9caa`)

`REVIEW_TRACE.tsv`에 원본 ID 및 심각도 보존. 복합 지적은 관련 묶음도 연결. 이전 A 단독 대응 자료를 대체하는 통합 추적 기준 후보.

## 2. 통합 조치 및 완료 조건

| 묶음 | 우선순위 | 주제 | 설계 결정 후보 | 검증 게이트 | 원본 ID (primary) |
|---|---|---|---|---|---|
| D01 | P0 | 모듈 의존성과 실제 설치 경계 | COMMON과 그래프, BLD_CORE/SCOPE, DTO/PROJECT/IMPORT, COMP 분리. 두 PSM 및 조립 루트 독립. 실제 헤더·CMake·링크 폐포는 별도 증명. | negative include/link, 독립 설치 소비자, DAG/manifest 일치 | A:P1-01, A:P1-02, A:P1-07, A:P2-14, B:R1-04, C:R1-F01, C:R1-F02, C:R1-F07 |
| D02 | P0 | DAT 소유권과 loan 수명 | NativeData 소유 루트와 내부 move-only LoanLease 구분. storage pin과 논리 접근 권한 분리. owner/view/parent token, descendant 반환 검사. 루트 파괴 시 revoke, pin으로 메모리 보존. | nested, wrong owner/parent, double return, move/destroy, OOM, ASan | A:P0-01, B:R1-01, C:R1-F03 |
| D03 | P0 | 주소·selector·변경 계약 | opaque owner-bound ValueAddress(storage_id,node,slot,node_epoch); 선언 슬롯/가시 index/삽입 intent 분리. const 읽기와 staged write 분리. bulk needed/actual 정의. | mutation table, stale/cross-sample, optional, map, union, bitset, bulk | A:P0-02, A:P2-09, B:R1-06 |
| D04 | P0 | Minimal writer 역직렬화 | 검증된 evidence에서 이름 없는 WireSchema를 projection. 부족 정보 시 보류. 단일 TypeArena 유지. Encoder/Decoder 분리하고 Decoder는 writer plan/reader layout/mapping에 바인딩. | Minimal-only writer→reader, 부족 evidence 거부, 방향 및 바인딩 검사 | A:P0-03, A:P1-05, B:R1-09, C:R1-F05 |
| D05 | P0 | TypeObject 검증·발행 경계 | Parsed DTO와 VerifiedTypeEvidence 타입 분리. ordinary/fully descriptive/SCC/closure 증명 분리. Complete 변환 및 store 발행에 검증된 capability만 허용. TYPEID가 canonical encode를 사용. | 불완전 closure, SCC index/count/order/hash, 충돌, 부분 publish 금지 | A:P1-04, B:R1-02, B:R1-08 |
| D06 | P0 | Core 재사용 및 비용 계약 | 고정 Core capability 매트릭스 유지 및 확대. FINAL fast-path는 적합 layout만. CDR size API와 wire parity, Core budget bridge. 기존 해시 유틸 단일 권위. | 핀 검증, 12개 encoding/ext/endian 독립 golden, >64KiB, plan parity | A:P0-04, C:R1-F09 |
| D07 | P0 | 정확한 표준 PSM | Annex C 182개 항목을 Traditional, 공식 Modern PSM, 확장/미지원으로 각각 매핑. 같은 API 이름을 가정하지 않음. 오류/nil/promotion 및 singleton lifecycle 정의. | 원문 행 대조, 정확한 타입 선언 및 독립 두 PSM 소비자 | A:P0-05, B:R1-03, C:R1-F11 |
| D08 | P0 | 공유 budget 및 오류 계약 | 외부 Limits→operation당 단일 OperationBudget. 하위 모듈은 remaining 전달, depth RAII. 실패한 시도도 작업량에 포함. noexcept/예외 번역, 상태와 판정 분리. | nested total budget, zero, overflow, OOM, error mapping | A:P1-03, A:P2-07, A:P2-08, C:R1-F04 |
| D09 | P0 | wire profile·프레이밍·실패 원자성 | sample encode/decode, key canonical, TypeObject canonical을 별도 계약. exact/prefix, RTPS header 허용 정책, XCDR1 compatibility, map profile. atomic bytes와 direct buffer 실패 의미 분리. | profile table, header mismatch, trailing, capacity±1, alias, rollback | A:P1-06, B:R1-05, C:R1-F17 |
| D10 | P1 | 대형 데이터 staging 및 성능 | Strong 기본 후보, 재사용 가능한 caller staging/workspace; Basic/partial은 명시 내부 opt-in. 비용 없는 보장 주장 금지. | allocation count, >64KiB/10MiB, target unchanged, capacity reuse | A:P1-08 |
| D11 | P1 | KeyHolder 단일 의미/크기 권위 | KeyHolder/KeyErased 별도 의미. Core 기반 최대 크기 단일 계산, static 생성 상수와 dynamic 공유; Unknown≠Unbounded. | 16/17B, nested, union, inherited, bounded strings, static/dynamic equality | A:P1-09, B:R1-10 |
| D12 | P1 | Native model 발행·Named Collection·default | graph+metadata 동일 snapshot으로 발행. non-plain collection은 alias로 대체하지 않음. recursion/closure remap 규칙, Unknown 전파 5연산. | named FQN/flags, alias 비교, recursion, default/rollback | B:R1-07, C:R1-F08 |
| D13 | P1 | TypeLookup·registry·MATCH | registry participant scope, immutable owning record, SCC 단위 pinning, continuation TTL/cap, complete/minimal mapping, pending endpoint revision. DDS built-in 4종 책임 지정. | partial SCC, pin, TTL/evict, stale reply, re-registration, built-ins | B:R1-11, C:R1-F10 |
| D14 | P1 | 표준 불일치·프로파일 결정 | XTypes 1.3 baseline, 1.4 비교 별도. SCC 및 order, map, RTPS IDs, flags/label/IDL discrepancy 원문 감사. 자동 fallback 금지. | 결정 등록부 원문/독립 golden/vendor evidence |  |
| D15 | P1 | ABI·스레드·배포 | 논리 모듈≠DLL. STATIC/OBJECT 기본 후보, 단일 통합 shared 또는 명시 ABI facade; immutable 공유, mutable sample 외부 동기화. | MSVC CRT/visibility, OOM, TSan, export/link map | A:P2-10, C:R1-F12 |
| D16 | P2 | 핸들·클래스 단순화·캐시 | 상태 없는 책임 자유 함수. 단일 shared state 값 핸들, cache는 명시 소유 컨텍스트 또는 초기 미사용. no hidden globals. | 책임 audit, allocation/handle size, cache policy | A:P2-01, A:P2-02, A:P2-03, A:P2-04, B:R1-13, C:R1-F13 |
| D17 | P2 | Bitset 및 범용 저장/IR 필드 | Bitset, ScalarValue, MapKey, ValueSelector, IR node/opcode/DTO 등 실제 필드·불변조건을 동결. 표준 지원 범위 별도 확인. | 전 타입 저장/IR coverage, bitset inherited/wire fixture | A:P2-05 |
| D18 | P2 | FRONT/TXT 및 선택 프로파일 | resolver SPI는 명시 주입, I/O 및 include 한도. IDL/XML와 XSD/JSON 선택 범위 구분. TXT는 typed target. | resolver/limit, disabled profile, staging | A:P3-05, C:R1-F14 |
| D19 | P0 | 설계 단일 기준과 다이어그램 정합 | 분리 C++ 헤더 + 의미 계약 manifest로부터 문서/도식 생성. qualified name+path ID, 누락·고립 audit, 전체 함수 계약 ID. | 문서-헤더 diff, 그래프 일치, 독립 syntax | A:P2-06, A:P3-06, B:R1-12, C:R1-F06, C:R1-F15, C:R1-F18 |
| D20 | P2 | 기존 소스 매핑·전환 관리 | 83개 기존 파일 및 21 draft 인벤토리 검토, 0-record 자유함수 포함, XML 중복 실소스 확인. old/new parity 이전 삭제 금지. DCR 변경 승인. | 파일 전수 매핑, differential, reviewer gate | A:P2-11, A:P2-12, C:R1-F16 |
| D21 | P2 | 진단·명명·빈 핸들 | ErrorContext 옵션, preview 승격 경로, 빈 핸들 Precondition, 식별자 폭/overflow 및 정확한 status 의미. | error context, API compile, stale/empty, overflow | A:P2-13, A:P3-01, A:P3-02, A:P3-03, A:P3-04 |

## 3. 상충 제안의 선택 및 이유

| 쟁점 | R2 채택 후보 | 이유/미확정 |
|---|---|---|
| NativeData subview vs 독립 LoanLease | 내부 root와 move-only LoanLease 분리. PSM facade만 표준에 맞춰 loan 반환 형태를 변환 | 저장소 접근 권한과 물리 수명 분리; 기존 internal scalar loan의 owner 파괴 후 접근 허용과 차이가 있어 parity가 아닌 명시 정책 변경 리뷰 필요 |
| Clone during loan | 읽기 전용 독립 snapshot clone 허용 후보, 구조 변경/루트 교체 금지 | clone 자체가 원본을 바꾸지 않음. PSM 표준과 일치 검토 필요 |
| Factory 유지 vs 제거 | 내부 생성 자유 함수, 실제 필요할 때 별도 명시 cache context; 표준 facade factory는 유지 | 숨은 캐시/전역상태 방지 |
| CanonicalBytesProvider vs TYPEID | 기본은 TYPEID→TW 직접 호출, 순수 graph plan과 byte finalization 분리 | provider는 다중 실제 구현이 필요한 경우에만 DCR; SCC encode_seq 별도 계약 |
| Minimal 정책 | Verified evidence → WireSchema, 불충분 시 Complete resolve 보류 | 이름/기본값 생성 금지, native model 복제 금지 |
| DynamicCodec 하나 vs Encoder/Decoder | 별도 상태 핸들; 공통 IR·Core helper 공유 | writer plan / reader layout / conversion 방향을 명시; API facade는 묶을 수 있음 |
| Strong vs Basic / raw output | 기존 sample과 owning Bytes에 Strong 기본 후보. 직접 buffer API는 부분 쓰기 허용·written=0, atomic은 scratch/owning overload. Basic은 내부 명시 옵션 후보 | 대용량 복사 비용 및 호출자 기대 구분. PSM 적용 전 검증 필요 |
| DLL 분리 | 논리 모듈은 STATIC/OBJECT 또는 헤더; 통합 shared 또는 명시 ABI facade 검토 | STL/CRT 경계를 무심코 공개하지 않음; 배포 ABI는 별도 승인 |
| 모듈 개수 | 책임·negative dependency 기준으로 세분화, 실제 배포 단위와 분리 | 숫자가 목표가 아님. 새 분할은 설계 후보 |

## 4. DAT 수명/변경 정책 후보

소유권: SampleStorage::State는 sample당 하나. root/lease는 상태를 pin하되 lease record는 pin을 역참조하지 않는다. owner ID 재사용/epoch wrap 금지. ViewId 및 parent token으로 view당 하나의 outstanding child를 제한한다. ValueAddress는 생성·검증이 DAT 내부에만 있는 opaque 값이며 layout fingerprint는 bind 시 검증한다. `read`와 `begin_write`를 분리하여 const_cast를 금지한다. 실패 시 out/owner/epoch 보존.

| 이벤트 | 정책 후보 | 유효성 |
|---|---|---|
| root move | owner identity 유지, 이동 원본 무효 | 기존 lease 유지 |
| root destroy | 전체 lease revoke, pin은 유지 | 모든 lease 접근 Precondition |
| 명시 root delete | 활성 lease 존재 시 거부 | 기존 상태 유지 |
| parent return | descendant 존재 시 거부 | parent/child 유지 |
| parent lease destructor | descendant subtree revoke, own lease 해제 | 해당 subtree 접근 거부 |
| child-first return | 해당 lease 해제 | parent 유지 |
| wrong owner/parent 또는 double return | 거부 | 기존 상태 유지 |
| sibling scalar write | loan 대상/조상 구조를 바꾸지 않는 경우 허용 | 무관한 주소 유지 |
| resize/map erase/union switch/clear | 영향 subtree에 lease가 있으면 거부, 아니면 epoch 갱신 | 영향을 받는 주소만 stale |
| deserialize root replace | 활성 lease 존재 시 거부 | 성공 시 모든 이전 주소 stale |
| clone | 독립 저장소 ID, layout만 공유 | 원본 lease 및 주소 변화 없음 |
| OOM/epoch 소진 | commit 이전 거부 | 기존 상태 유지 |

Map의 MemberId 생성/재삽입, optional presence, bulk promotion, bitset layout, Unknown 기본값 다섯 연산의 구체적 표준 매핑은 아직 OPEN. 위 표는 R2 검토용 정책이지 이미 구현된 계약이 아니다.

## 5. 검증 증명과 TypeObject 경계

ParsedTypeObjectSet → 검증(ordinary/fully-descriptive/SCC/closure 구분) → VerifiedTypeEvidence → VerifiedCompleteEvidence 또는 VerifiedMinimalEvidence. 단순 decode 결과를 native import 또는 lookup store에 직접 넣지 않는다. identity 일치와 canonical ordering 근거는 별도 증명. SCC 원자 발행, hash 충돌(동일 hash·상이 canonical bytes) 거부, closure pin. Minimal evidence로 생성된 WireSchema는 이름/metadata 권위가 아니며 부족한 의미는 Indeterminate.

## 6. 수정 모듈 그래프

논리 노드 39개(외부 CDR 포함), 직접 간선 84개. 이전 28개 후보에서 두 PSM별 독립 조립, BLD scope, frontend SPI, 검증/스키마 경계와 registry를 분명히 했다. 이 개수는 설계 후보이며 DLL/물리 타깃 개수가 아니다. `DDS_COMPOSE`는 조립 경계이고 핵심 알고리즘이 아니다.

| 대상 | 전이 의존성 |
|---|---|
| STAT | CDR, COMMON |
| SUP_STATIC | CDR, COMMON, STAT |
| DYN | CDR, COMMON, COMP_NATIVE, DAT, FND_GRAPH, IR, MDL, VIEW, WIRE_SCHEMA |
| TW | CDR, COMMON, TOBJ_DTO |
| LOOK | CDR, COMMON, TOBJ_DTO, TW, TYPEID |
| MATCH | CDR, COMMON, COMP_EVIDENCE, COMP_NATIVE, FND_GRAPH, LOOK, MDL, SCHEMA_EVIDENCE, TOBJ_DTO, TW, TYPEID, VIEW, WIRE_SCHEMA |
| API_TRAD_FULL | API_COMMON, API_TRAD, BLD_CORE, BLD_SCOPE, CDR, COMMON, DAT, FND_GRAPH, FRONT_IDL, FRONT_SPI, FRONT_XML, MDL, TOBJ_DTO, TOBJ_IMPORT, TW, TYPEID, VIEW |
| API_MODERN_FULL | API_COMMON, API_MODERN, BLD_CORE, BLD_SCOPE, CDR, COMMON, DAT, FND_GRAPH, FRONT_IDL, FRONT_SPI, FRONT_XML, MDL, TOBJ_DTO, TOBJ_IMPORT, TW, TYPEID, VIEW |

Python DFS 및 금지 폐포 assertion 통과. 실제 헤더·링크 경계를 확인한 것이 아니다. `R2_modules.svg`는 논리 블록도이며, 목표 전체 클래스 다이어그램은 R2 헤더 및 manifest 확정 후 재생성한다. 시험/소비자/예제 제외.

## 7. D1 승인 게이트

1. G1: 전체 모듈·빌드 DAG와 독립 include/link/install 검증.
2. G2: 모든 cross-module DTO·IR·instruction·layout 필드와 불변조건 정의.
3. G3: DAT 전 타입 저장, loan, selector, mutation, default, promotion 계약 확정.
4. G4: 예산/오류/ABI/동시성, 출력·실패 계약 확정.
5. G5: 고정 Core capability/골든, key-size authority, dynamic/static wire 계획 계약.
6. G6: PSM 182개 IDL 항목에 두 언어 매핑, 표준 불일치·프로파일 원문 검증.
7. G7: 전체 클래스/함수/모듈 간 인터페이스, 원본 83+21 파일 추적, 단일 기준 manifest, old/new parity 및 DCR.

현재는 통합 대응과 논리 DAG 후보 검증만 완료. G1~G7 승인 미완료. 표준 충돌에 대한 리뷰어 서술은 원문 대조 전 채택 확정하지 않는다. 기존 소스 및 원격 브랜치 변경 없음. dds-cdr는 기존 Space 핀 자료 활용, 중복 첨부 없음.
