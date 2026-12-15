## 2026-12-15 — RFA-003j4: 공용 language binding 단일 값 selector allocation 제거 (PARTIAL, 검증 OPEN)

부모 `6846b539ecf5dacff2790b9f71c11c194bbc4c47`. DCR-396 PENDING. BindingDataReference::read/write의 Structure/Array/Sequence single MemberId는 기존 inspect, ID/self/range admission, depth, writable/active view, revision 및 NativeData::find_slot/read_field/write_field/read_collection_element/write_collection_element 직접 재사용. 임시 vector ValueSelector 할당 및 경로 해석 제거; root scalar/unsupported self는 기존 root/loan API 경로 유지. 기존 write_typed_values의 권한 취득을 writable_state로 공통화(추가 inspect 없음). 실제 owning selector 필요한 bulk/loan/complex API는 유지. ReadOnly/revoked/optional/missing ID 및 fixed root/loan allocation failure fixture 추가(미실행). 제품 1/시험 1 수정, 별도 class/file 없음. 기존 native_binding_data_reference_test.cpp의 local check를 기존 allocation_failure_fixture로 대체. canonical/main/DynamicType/pinned Core 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 다음 003j5 cross-layout lookup 및 남은 name/index/reservation 경계 감사. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003j3: member handle 재검색 및 임시 selector 제거 (PARTIAL, 검증 OPEN)

부모 `5973ec6a78da6d200b9274b0041f46c53c799e26`. DCR-395 PENDING. member_index/name에서 이미 찾은 slot을 mint_member→describe_id에 전달하고 기존 active branch/declared provenance/presence 및 예약 검증 유지. describe_handle은 선택적으로 검증된 slot을 private write_handle에 전달, 단일 member/index write에 owning ValueSelector와 두 번째 MemberId 검색을 제거. public resolve_member는 owning selector 반환 및 reserved 거부 유지. 기존 Append 구현을 append_scalar로 추출하여 WriteIntent/handle 공유, 기존 text rebuild/TypedBlock append 의미와 revision 성공 시 증가 유지. existing/optional write depth 확인, reserved append의 기존 depth 정책 유지. root fixed sequence handle 및 nested loan fixed member handle의 일반 allocation 실패 주입, 이름/순번, stale handle fixture 작성(미실행). 제품 1/시험 2 수정, 별도 class/file 없음. public BindingDataReference scalar selector/lookup과 cross-layout remap 및 예약 장부 감사 다음 003j4. canonical/main/DynamicType/pinned Core 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003j2: selector/initial child 및 instance 중복 탐색 제거 (PARTIAL, 검증 OPEN)

부모 `1349182972400f38e097b219babd51aaafff7aaf`. DCR-394 PENDING. follow_child의 collection/map alive/parent 검사 후 record_at 재조회 제거, 이미 해소한 member slot은 private member_child 공유. initial prefix의 optional/required member와 compound Map은 이미 찾았거나 생성한 child ID로 진행하고 follow_child의 MemberId/key 재검색 삭제; append 이후 이전 pointer 재사용 금지, 생성/검증 및 다음 path 단계 유지. prepare_map_child existing child의 이중 record_at, resolve_existing member record 재조회 및 nested collection_size의 block_at→record_at 중복 제거. declaration alias는 일반 selector에서 보존, initial prefix는 declared 출력 미사용 확인. 기존 optional/Map duplicate initial 및 failure 정책 유지. native_nested_structure_test에 2 initial 값이 같은 optional child 사용, 5 live instances, 일반 allocation 실패 주입하의 fixed read, duplicate initial 실패 후 값 보존 fixture 추가(미실행). 제품 1/시험 1 수정, 새 파일/class 없음. canonical/main/DynamicType/pinned dds-cdr 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 다음 003j3 layout remap/handle/lookup 및 전체 j 경계 감사. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003j1: root/child MemberId 역색인 공통화 (PARTIAL, 검증 OPEN)

부모 `bd445df3f6fd4a6f6f2b35533e82678d87949c9a`. DCR-393 PENDING. ValueLayout의 기존 root 전용 정렬 역색인을 private node별 공통 역색인으로 변경하고 NativeData::find_slot 및 resolve_structure_member에 재사용. 선언 slots/MemberId/alias/상속 순서 및 LayoutAddress 의미 유지. 표본별 인덱스 생성 없음. compile 시 index 할당·정렬·검사 작업 차감, 조회 시 비교 상한 일괄 차감 및 실패 출력 보존. nested 64개 sparse 역순 ID/alias, 9 steps 성공·missing, 8 steps 실패 fixture 추가(미실행). 소형 node의 추가 index 메모리/compile 비용과 실제 전후 성능 및 기존 tight-budget fixture 영향 OPEN. 제품 2/시험 1 수정, 신규 파일/class 없음. canonical/main/DynamicType/pinned dds-cdr 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 다음 003j2 selector/instance 중복 탐색 감사 및 제거. 사용량 직접 조회 불가.

## 2026-12-15 — 사용자 지시 정정: 파일 수 목표 폐기, 구조·실행 최적화 우선 (CURRENT, 최우선)

사용자 원문: "목표가 꼭 50개는 아니야 최적화가 필요하다는 얘기야". 기존 제품 50개 이하/46개 후보는 강제 목표·완료 조건·진척률 산식이 아니다. 아래 및 과거 문서의 수치 목표, 목표 대비 감축률/잔여 감축 수는 역사 기록으로만 취급한다. 현재 제품 147개(최초 163개 대비 16개 제거)는 관찰 지표일 뿐 성능 개선 증거나 진척률이 아니다.

- 표준 의미/기능, 정확성, 실패 원자성, 소유권, 자원 한도, wire 호환성 및 승인된 모듈 경계를 보존한다. 승인 canonical 42 계약, 단일 공통 TypeArena/NativeData/registry, Traditional/Modern 독립 binding 및 static DAT 비의존, 고정 dds-cdr 직접 재사용은 그대로 유지한다.
- 실제 중복 책임/상태/변환/검사/호출 경로를 근거로 최적화한다. 파일과 클래스는 응집도, 결합도, 변경 영향, 컴파일 의존성, 테스트 가능성, 공개 API/ABI, 실제 hot path의 시간·메모리 비용을 보고 통합 또는 분리한다. 파일 수 때문에 giant header, 추가 wrapper, 기능 삭제, 성급한 추상화, 불필요한 CPP 분리 등을 하지 않는다. 필요한 경우 파일 증가도 허용한다.
- 각 변경은 기존 main/DynamicType/현행 공통 구현 및 표준/계약을 대조하여 필요성, 중복 여부, 호출자, 비용 가설, 보존 기능 및 회귀시험 계획을 기록한다. 성능은 이후 동일 환경·동일 데이터·동일 설정의 전후 benchmark로 검증한다(생성/접근/대량 collection/직렬화·역직렬화, CPU 시간·할당/복사·peak 메모리·대형 payload). 측정되지 않은 개선은 기대 효과 또는 가설로 명시한다. 파일 수로 성능을 추정하지 않는다.
- 완료 판정은 책임과 의존성의 적절성, 실제 불필요한 중복 제거, 기능/표준 보존, 독립 리뷰 및 기존 승인 검증 gate로 결정한다. 숫자 목표로 batch를 강행하지 않는다. 진행 보고는 완료 책임/구조 변경/미검증/실측 증거 중심으로 한다.
- RFA-003b 실제 제품 커밋 `0ffee45bc2f4c2d0bf87ec22c87a34dd9de06c7d`, 다음 RFA-003c는 TypedCollectionValues/legacy storage/stage의 실제 사용 관계부터 분석하고 이점이 입증 가능한 범위만 변경한다. ScalarSample/StructureScalarSample 등도 실제 책임을 확인 후 유지/통합/분리 판단. 기존 삭제분은 자동 복원하지 않되 기능 보존 및 구조 적정성을 리뷰한다. 이번 DCR-378은 사용자 지시의 정정 문서만 변경한다. 빌드/시험/CI 금지 및 [skip ci], 배치별 nonforce commit, 사용량 규칙, WP13/WP14/G1~G7 OPEN 유지.

# R2.3 구현 구조 정리 RFA-001 — 기준과 전수 파일 후보 매핑

- 승인 설계: `1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4`; 현재 제품 기준 `ef0bd0355153b769ebdcf4f867c6296c3876516f`. 원래 canonical 42개 계약(40 내부 책임 + CDR + GEN 보류), 11 WP, 단일 라이브러리 유지. 이 문서는 canonical 변경이나 독립 리뷰가 아니다.
- 사용자 최신 지시: 기존 코드 재사용은 필요한 알고리즘/구현을 **참조**한다는 뜻이다. 기존 클래스/파일 보존 의무 없음. dds-cdr는 기존 합의대로 고정 엔진 직접 재사용. 승인된 설계의 책임과 인터페이스가 우선한다.
- 전체 기능 추가(064d~064l, 164q 등)는 구조 정리 우선으로 보류. 숫자 목표 강제 금지(83은 제안에 불과). 삭제·통합은 호출자와 기능/실패/owner·budget·PSM·wire 보존 근거로 결정한다.

## 집계 및 근거

동일 기준 두 Git tree 전체 조회(truncated=false). 시험/예제/설계/CMake/외부 Core 제외: 이전 117, 현재 163, 추가 46, 삭제 0. 현재 162 header/1 cpp. 108 내부 header는 XTypesModules.cmake의 16 owner와 대조 가능. 실제 물리 책임과 WP 검증 그룹은 동일하지 않다. [파일 후보 원장](RFA_SOURCE_INVENTORY.tsv)은 163/163 실제 경로, blob, bytes, 기존/추가, 현재 CMake 소유 및 **제안** 설계 책임을 기록한다. 한 파일에 여러 계약이 있을 수 있으며 primary는 파일 배치 후보일 뿐 클래스/함수 전수 매핑을 의미하지 않는다. SELECTED_SOURCE_READ는 이전 대화 및 이번 직접 열람 대상의 일부이고 나머지는 파일명/원장 기반 후보. 클래스/함수 전수 검토, 전 호출자 증명, 컴파일은 아직 OPEN이다.

| 설계 계약 | 승인 direct deps | primary 후보 파일 수 | 판정 |
|---|---|---:|---|
| COMMON | - | 9 | 후보 매핑, 메서드 검증 OPEN |
| CDR | - | 0 | 외부 고정 Core |
| FND_GRAPH | COMMON | 1 | 후보 매핑, 메서드 검증 OPEN |
| MDL | FND_GRAPH,COMMON | 22 | 후보 매핑, 메서드 검증 OPEN |
| VIEW | MDL | 4 | 후보 매핑, 메서드 검증 OPEN |
| BLD_CORE | VIEW,MDL | 4 | 후보 매핑, 메서드 검증 OPEN |
| BLD_SCOPE | BLD_CORE | 10 | 후보 매핑, 메서드 검증 OPEN |
| DAT | VIEW,COMMON | 21 | 후보 매핑, 메서드 검증 OPEN |
| TOBJ_DTO | COMMON | 2 | 후보 매핑, 메서드 검증 OPEN |
| TOBJ_PROJECT | TOBJ_DTO,VIEW | 1 | 후보 매핑, 메서드 검증 OPEN |
| TW | TOBJ_DTO,CDR,COMMON | 4 | 후보 매핑, 메서드 검증 OPEN |
| TYPEID | TW,TOBJ_DTO | 4 | 후보 매핑, 메서드 검증 OPEN |
| TOBJ_IMPORT | TOBJ_DTO,TYPEID,BLD_CORE | 1 | 후보 매핑, 메서드 검증 OPEN |
| WIRE_SCHEMA | COMMON | 1 | 후보 매핑, 메서드 검증 OPEN |
| SCHEMA_NATIVE | WIRE_SCHEMA,VIEW | 1 | 후보 매핑, 메서드 검증 OPEN |
| SCHEMA_EVIDENCE | WIRE_SCHEMA,TYPEID | 0 | 전용 파일 미매핑; 공용 파일 내 구현/누락 여부 조사 OPEN |
| COMP_NATIVE | WIRE_SCHEMA,VIEW | 4 | 후보 매핑, 메서드 검증 OPEN |
| COMP_EVIDENCE | COMP_NATIVE,SCHEMA_EVIDENCE | 0 | 전용 파일 미매핑; 공용 파일 내 구현/누락 여부 조사 OPEN |
| IR | WIRE_SCHEMA,COMMON | 2 | 후보 매핑, 메서드 검증 OPEN |
| SIZE | IR,CDR | 4 | 후보 매핑, 메서드 검증 OPEN |
| DYN | IR,DAT,COMP_NATIVE,CDR,SIZE | 1 | 후보 매핑, 메서드 검증 OPEN |
| STAT | COMMON,CDR | 9 | 후보 매핑, 메서드 검증 OPEN |
| FRONT_SPI | BLD_CORE,COMMON | 2 | 후보 매핑, 메서드 검증 OPEN |
| FRONT_IDL | FRONT_SPI,BLD_SCOPE | 5 | 후보 매핑, 메서드 검증 OPEN |
| FRONT_XML | FRONT_SPI,BLD_SCOPE | 4 | 후보 매핑, 메서드 검증 OPEN |
| GEN | FRONT_SPI,IR,SCHEMA_NATIVE,TOBJ_PROJECT,TYPEID,CDR,SIZE | 0 | 별도 개발 보류 |
| TXT | DAT | 1 | 후보 매핑, 메서드 검증 OPEN |
| API_COMMON | BLD_CORE,DAT,VIEW | 11 | 후보 매핑, 메서드 검증 OPEN |
| API_TRAD | API_COMMON | 2 | 후보 매핑, 메서드 검증 OPEN |
| API_MODERN | API_COMMON | 11 | 후보 매핑, 메서드 검증 OPEN |
| API_INTEROP | API_TRAD,API_MODERN | 1 | 후보 매핑, 메서드 검증 OPEN |
| API_INTEROP_FULL | API_INTEROP,TOBJ_IMPORT,TW,TYPEID | 1 | 후보 매핑, 메서드 검증 OPEN |
| API_TRAD_FULL | API_TRAD,TOBJ_IMPORT,FRONT_SPI | 0 | 전용 파일 미매핑; 공용 파일 내 구현/누락 여부 조사 OPEN |
| API_MODERN_FULL | API_MODERN,TOBJ_IMPORT,FRONT_SPI | 0 | 전용 파일 미매핑; 공용 파일 내 구현/누락 여부 조사 OPEN |
| LOOK | TYPEID | 3 | 후보 매핑, 메서드 검증 OPEN |
| REGISTRY | LOOK,VIEW,TOBJ_PROJECT,TYPEID,SUP_COMMON | 1 | 후보 매핑, 메서드 검증 OPEN |
| SUP_COMMON | COMMON | 1 | 후보 매핑, 메서드 검증 OPEN |
| SUP_STATIC | STAT,SUP_COMMON | 1 | 후보 매핑, 메서드 검증 OPEN |
| SUP_DYNAMIC | DYN,SCHEMA_NATIVE,SUP_COMMON | 7 | 후보 매핑, 메서드 검증 OPEN |
| SUP_CONVERT | DAT,STAT,COMP_NATIVE,SCHEMA_NATIVE | 4 | 후보 매핑, 메서드 검증 OPEN |
| MATCH | LOOK,COMP_EVIDENCE | 2 | 후보 매핑, 메서드 검증 OPEN |
| DDS_COMPOSE | SUP_STATIC,SUP_DYNAMIC,MATCH,REGISTRY,TOBJ_IMPORT,SUP_CONVERT | 1 | 후보 매핑, 메서드 검증 OPEN |

## 확인된 설계 차이

| 항목 | 근거 | 방향 |
|---|---|---|
| DAT 기존 좁은 저장 | Int32MapSample, Int32DiscriminatedUnionSample, StructureScalarSample, String8/16Sample, TypedCollectionReadStorage | NativeData와 TypedBlock의 단일 authority로 수렴. StringSampleStorage 등 실제 공통 helper만 필요한 구현 참조. 기존 lease 동작을 최종 계약으로 채택하지 않음. |
| 기존 adapter | Int32ArrayXcdr2Binding, BooleanSequenceXcdr2Binding이 전용 sample 포함 | NativeData/DynamicCodec 사용으로 caller 이관 후 삭제. 기존 독립 시험 의미 보존. |
| IR | 설계 IR.hpp는 WireSchema 기반; 현재 SerializationIR.hpp는 ValueLayout 직접 include/lower_native | 설계 방향으로 의존성 바로잡기. Static 경로 DAT 비의존 유지. |
| SUP_DYNAMIC | 설계 DynamicTypeSupport : TypeSupport; 실제 DynamicTypeSupport + DynamicExecutionTypeSupport : TypeSupport | 실행/공개 타입 경계 및 registry identity 검증 후 통합 후보. |
| FRONT_SPI | 설계 SourceResolver/ExternalTypeSource/ModelDocument; 현 TypeParserBackend/TypeSourceResolver/ParsedTypeDocument | 기능 보존 및 계약 정합성 확인. |
| 구현 은닉 | NativeData.hpp 약 350KB, 거의 전체 header-only | 비템플릿 CPP 전환, internal state private. 단일 DLL/SO, C++17, 독립 PSM 목표 유지. |
| 소스 오류 | native_data_test.cpp의 064b/c 호출명 2건 | 실제 공개 union_active_member로 수정. 시험 미실행. |

## 구조 정리 순서

1. RFA-001: 기준 동결 및 전수 파일 후보 매핑, 확인된 시험 호출명 수정. 완료는 이 산출물 범위만.
2. RFA-002: WP04 실제 클래스/함수와 DAT 계약 일대일, 전용 Sample/adapter 포함 직접 include 및 실제 caller 역추적. 유지해야 할 구현과 삭제 가능한 클래스를 확정. 기존 테스트를 공통 계약으로 이관.
3. RFA-003: WP04 통합 실제 수정, 중복 저장/레이아웃/codec wrapper 제거. 단일 native owner 유지; 기존 root/stage/loan/rollback/limit 보호.
4. RFA-004: WP04 파일 책임 및 HPP/CPP 배치, single product link/install/update. 생성/static 템플릿 예외는 분리. CMake 실제 ownership 업데이트.
5. RFA-005 이후: WP01~03, WP05~11 클래스/함수 전수 매핑, IR 경계 우선, SUP_DYNAMIC, parser/PSM/lookup 통합. 한 번에 전체 rewrite 금지.
6. 구조 정합성/기능 보존 감사 후 보류 구현 재개. 전체 구현 완료 이후 configure/compile/test/CI 순서 유지. G1~G7 OPEN.

이번에는 소스 삭제 없음. 기존 전체 소스 유지가 목표가 아니라 아직 모든 호출자 증명이 없기 때문이다. Codex 잔여량을 직접 확인할 수 없어 한 소규모 배치 후 중단. main 및 고정 Core 변경 금지. 각 후속 배치 실제 source delta와 검증 미실행 여부, DCR 추적을 남긴다.

## RFA-002a — 제품 50개 이하 목표와 CDR 경계 및 문자열 이관

- 목표: WP01~11 내부 34 + 기존 공개/경계 헤더 16 = 최대 50 제품 파일 후보(시험/설계/CMake/외부 Core 제외). 실제 선언/템플릿 격리 및 컴파일/ABI가 우선이며 50을 달성했다고 주장하지 않는다.
- Core 기준 `f9363e7a68124da5746da2ca1a2cc6383116c353`: `include/dds/cdr/{ValueCodec,CollectionCodec,CdrBuffer}.h`, `docs/integration/MODULE_BOUNDARIES.md` 직접 확인. XTypes의 값 저장/타입 의미/기본값/owner/Loan과 Core의 wire codec/버퍼/정렬/Endian/프레이밍을 분리한다. Static은 사용자 객체 직접 접근 및 Core 호출, NativeData 복사 금지. XTypes native UTF/range/enum 의미 검증은 CDR wire 검사와 별도 필요; UTF 공통 알고리즘은 Core의 지원 공개 경계를 검토하고 private include/reverse dependency 추가 금지.
- String8Sample/String16Sample의 시험 사용을 native_text_test로 이관: 2 octet UTF-8 및 UTF-16 bound, 실패 값 보존, 기본값 및 Unknown alias, owner byte limit와 revision 보존. 기존 scalar_sample_test에서는 문자열 블록 제거. UTF-16 caller unit limit는 선언 bound2 fixture로 검증하며 legacy 독립 limit API는 유지 목표 아님. 공통 root clear가 전체 clone 대신 기존 scalar 후보/같은 allocator 문자열 후보만 사용하도록 변경. 단순 root 외는 기존 경로 유지.
- Code search String8Sample/String16Sample/BasicStringSample가 incomplete=true/0을 반환; 활성 브랜치 전체 300개 관련 source/build 경로에서 직접 grep 수행한 결과는 아님. 17 후보 전수 caller 검사는 OPEN. 파일 삭제 없음; 163개 유지. 기존 legacy header 보존은 안전한 이관 전 임시 상태.
- 리뷰 시점: 구조 정리와 caller/계약 감사 후 독립 리뷰 자료(고정 SHA, 파일/클래스/의존성 매핑, 삭제 이유, DCR, 기능 보존 fixture, 성능/메모리 및 미검증 범위) 준비. 실제 독립 리뷰/compile/test 실행은 아직 없음.

## RFA-002b — 303 경로 참조 감사 및 4개 제품 파일 제거

기준 `61bf65d28653adc17da73579189c7d480eafa50c`. tree recursive truncated=false. 제품/시험/build/tool의 C/C++ 및 CMake/script 303개 직접 fetch_file; 첫 14 경로는 문자 길이 확인, 이후 289개 UTF-8 bytes와 tree size 일치. 식별자 17 후보 및 StringSampleStorage/BasicStringSample/TypedCollectionReadStorage/TypedCollectionValues/ScalarSampleValue/limit를 텍스트 검색. design 원형 계약/역사 및 docs 제외. 매크로 생성 및 외부 고객 호출자, 전체 AST는 검증하지 않음.

| 후보 | 확인된 실제 참조 (본인 선언/원장 제외) | 판정 |
|---|---|---|
| String8Sample, String16Sample | native_text_test 주석만; 별도 legacy 시험 없음 | alias 2개 삭제 |
| BasicStringSample | alias 2개, NativeData include; 실제 공용 StringSampleStorage만 사용 | legacy 클래스/limits 제거, helper NativeData private로 이동 후 파일 삭제 |
| Int32MapSample | 해당 선언과 CMake 목록 이외 없음 | 삭제, 공통 Int32 map fixture 추가. 구형 EntryHandle API는 내부 prototype이며 DAT handle/Map reservation은 별도 OPEN |
| Int32DiscriminatedUnionSample | tests/scalar_sample_test.cpp, ScalarSample friend | 시험 및 friend 이관 후 제거 |
| ScalarSample, StructureScalarSample | Boolean/Int32 array/seq, union, scalar_sample_test, loan_clone_allocation_test, binding_internal_tests/type_object_scalar_sample_test, FixedScalarKeyHash 및 시험 | 호출 경계 이관 필요 |
| Int32/Boolean Array/Sequence 및 4 Binding | 상호 include/friend, adapters/dds_cdr/primitive_collection_decode_test.cpp | 기존 wire/limit/실패/loan fixture를 공통 경로로 이관 후 제거 |
| TypedArrayLayout, TypedSequenceLayout, TypedSequenceReadStorage | 전용 array/seq, sequence alias | 전용 caller 이관 후 제거 |
| TypedCollectionReadStorage | TypedBlock/NativeData의 TypedCollectionValues, 전용 array/seq, scalar_sample_test | 실제 필요한 allocator vector alias와 시험을 공통 엔진으로 이관 후 legacy lease 제거 검토 |

실제 제품 파일 4개 삭제. 이전 163→159; 내부 detail 108→104. CMake owner 원장 동기화. 기존 RFA_SOURCE_INVENTORY는 163 기준 역사 원장이므로 유지하고 이번 삭제는 이 기록으로 추적. 기능 검증 미실행. 기준 설계, dds-cdr, main 변경 없음. 다음 RFA-003a union 전용 경로 이관/삭제.

## 2026-12-15 — main/DynamicType 비교 및 구조 정리 재개

[최신 인계](RFA_RESTART.ko.md). main `465a1db1800869249ad7a7a0b8fae80d394e8c0a` 23개, DynamicType `8cb26cde218ff5fbc67a12ca5886a5c6e9c62d91` 핵심 4개 확인. 활성 제품 159개, 동일 경로/blob 없음은 알고리즘 미재사용 증거가 아니다. 50개 이하 목표 및 46개 후보, main 전체 함수/클래스 추적을 다음 배치의 선행 작업으로 추가. DCR-374 이후 코드 변경 없음; 독립 리뷰 및 시험 미실행.

## 2026-12-15 — RFA-003-pre: 기존 구현 역추적 원장 확보 (최신, PARTIAL)

부모 `8ebdd939943c7f140e3bee07e9d761b7d133f09f`. main 고정 23/23 및 DynamicType 핵심 4/4 파일 본문 전체 fetch, 각 Git tree byte count 일치, blob SHA 및 source line 기록. [역추적 감사](RFA_REFERENCE_AUDIT.ko.md), 3개 TSV(27 FILE + 1540 lexical 후보). lexical 후보는 중복/호출문/누락 가능, 전수 의미 매핑·표준 판정 아님. DAT union의 main/legacy/NativeData 소스 및 승인 DAT 계약 직접 대조, 동일 branch 보존 및 실패 원자성 fixture 이관 계획 기록. DCR-375 PENDING. 제품 소스 변경/삭제 없음(159개 유지), 테스트/CI 미실행, canonical/Core/main/DynamicType 변경 없음. 다음: TSV의 수동 함수/알고리즘·승인 계약·실제 현행 구현·표준 근거·보존/대체/삭제 판정 보완(OPEN), 특히 WP04 union/collection 선행, 이후 RFA-003a 실제 이관·삭제. 사용자 사용량 직접 조회 불가, 소규모 1배치 종료. WP13/WP14/G1~G7 OPEN. [skip ci].

## 2026-12-15 — RFA-003a: 전용 Int32 Union 표본 제거 (PARTIAL/IN_PROGRESS)

부모 `17fd5e140e236e9571d917b7382477eaf9143d8d`. WP04 Union 범위에 한해 main DynamicData/legacy sample/NativeData/FixedScalarStorage 및 승인 DAT를 직접 역추적하여 기존 fixture를 공통 NativeData로 이관했다. Int32DiscriminatedUnionSample.hpp 삭제, ScalarSample의 forward/friend 제거, CMake header 소유 갱신. 기존 시험에서 의미를 이관하고 생성 초기값/동일 branch/비활성 branch/불일치 discriminator/Unknown default/실패 후 값·revision 보존/명시 Unknown 값/no-active item count를 추가 검증하도록 작성(미실행). 후보 tree 비교 5개 실제 source/test/build 경로 delta, 제품 159→158(내부 detail 104→103), 최초 163 대비 5개 삭제. RFA-002b 전수 lexical caller 감사와 이후 부모까지 제품·시험·빌드 경로 변화 없음(문서만 변경)을 확인; 매크로/외부 caller/AST 미검증. DCR-376 독립 리뷰 PENDING. 전체 1540 lexical 후보의 함수별 의미/표준 판정은 OPEN; 범위 한정 선행 감사 후 실제 이관을 수행했으며 나머지 전수 매핑은 계속한다. NativeData 엔진/승인 canonical/고정 dds-cdr/main/DynamicType 불변. configure/build/compile/test/CI 미실행, [skip ci]. 다음 RFA-003b: primitive collection 전용 sample/binding/layout 실제 기능·caller 감사 및 공통 NativeData/TypedBlock/DynamicCodec 이관. 사용량 직접 조회 불가로 1배치 종료. WP13/WP14/G1~G7 OPEN.

## RFA-003a — Union 전용 구현 실제 제거

기준 `17fd5e140e236e9571d917b7382477eaf9143d8d`. 제품 파일 집계 159→158, detail 104→103. 기존 RFA-002b 303 경로 직접 lexical 감사 이후 마지막 제품 커밋 `55045cdf`에서 본 부모까지 compare 결과 문서 변경만 있었다. 삭제 대상 및 알려진 참조 경로(ScalarSample.hpp, scalar_sample_test.cpp, XTypesModules.cmake)를 직접 다시 읽고 후보 변경 후 식별자가 남지 않음을 확인했다. 전체 신규 AST/동적 include/외부 고객 검증은 아니다. 실제 tree delta는 삭제 1, 수정 4이며 NativeData 본체 변경은 없다.

| 기존 함수/책임 | 이관 경로 및 실제 소스 근거(부모 기준) | 상태 |
|---|---|---|
| constructor / model_type | NativeData::create / ValueLayout::compile 및 layout의 TypeRef (NativeData L100–109, 4371–4409, 4412–4485) | 기존 명시 초기값을 InitialValues로 전달. 초기 discriminator는 expand_initial_prefixes L4240–4259, branch 값은 apply_initial_values L4308–4316. fixture 미실행. |
| discriminator / active_branch / item_count / read_branch | NativeData::read L146–176, union_active_member L565–572, count_instance L954–969, read_field L1407–1426 | MemberId와 selector를 사용; no-active count=1, 활성 branch count=2. fixture 미실행. |
| select / supplied value | select_union L582–589, write_union_branch L573–580, verify_union_branch L2928–2943, select_union_instance L3032–3112 | 동일 branch 값 유지, no-active와 명시 값 불일치 구분. publish_union_local L2986–3019가 검증 후 발행. |
| write_branch | NativeData::write L180–216, write_field L1428–1433 | 비활성 branch는 NotFound, 일반 쓰기는 활성 branch만; 전환+값 쓰기는 별도 공통 호출. |
| Unknown default 및 예외 | prepare_field_default L3231–3265, FixedScalarStorage::default_value L85–130 | InsufficientInformation, 기존 예외 기반 내부 prototype API 유지하지 않음. 초기값 누락 생성 실패에서도 기존 root 보존 확인 fixture 추가. |
| revision/owner | NativeData same-owner publish, ConstBoundAccess | 실패 후 기존 bound read 유효, 성공 후 stale Precondition 검사 추가. 기존 large sibling/loan/stage 시험은 유지. |

기존 main의 L103–135, L238–259, L607–644 책임 비교는 RFA-003-pre 기록 유지. 승인 DAT의 NativeData, ValueLayout, selector 기반 접근 및 단일 authority를 채택하며 자체 Union 저장 클래스/새 adapter/새 CDR은 도입하지 않는다. XTypes 1.3 §7.2/7.5 및 Annex C는 추적 대상이며 이번에는 normative 원문 전수 적합성 검토를 완료하지 않았다. Unknown은 현행 내부 metadata 상태이며 공개 PSM 매핑 확정 주장 없음. 기존 테스트의 1→2, 4+명시 값 실패, 비활성 7 쓰기 실패, 3 Unknown default 실패 조건을 이관하고 성공적인 명시 값 쓰기 및 no-active를 추가했다. 제품 158개. DCR-376 PENDING. 전체 함수별 audit는 OPEN; 다음 collection 책임 범위의 수동 매핑과 제거 진행. 테스트/컴파일/CI 미실행.

## 2026-12-15 — RFA-003b: primitive collection 전용 저장/Binding 제거 (PARTIAL/IN_PROGRESS)

부모 `77382b256734239bc74856c8fbaf1c624fd70b08`. Boolean/Int32 Array/Sequence sample 4개, XCDR2 dynamic Binding 4개, TypedArrayLayout/TypedSequenceLayout/TypedSequenceReadStorage 3개 총 11개 제품 헤더 삭제. 기존 fixture를 NativeData/TypedBlock/PrimitiveWirePlan/DynamicEncoder/DynamicDecoder로 이관; 양 endian 독립 bare wire, 초기값/기본값, bound, malformed/trailing/short/noncanonical bool, layout identity, same-owner 실제 charged bytes와 후보 동시 한도, active stage, 성공/실패 revision, 다차원 flat 순서 시험 작성. 실제 공통 strict-descendant array loan 중 decode 거부 및 loan/revision 보존은 native_final_aggregate_codec_test에 추가. 구형 root primitive range loan은 승인 DAT의 strict descendant loan과 다른 내부 prototype으로서 재현하지 않으며 raw pointer 장기 pin API를 새로 만들지 않는다. 직전 RFA-003a fixture의 max_live_instances=0 오류를 1로 수정. 기존 RFA-002b 303 경로 lexical caller 감사와 이후 변경된 제품/시험/build 경로를 다시 비교/검색, 삭제 식별자 직접 잔여 확인; 매크로/외부 caller/AST 검증 OPEN. 제품 158→147 (detail 103→96), 최초 163 대비 16개 삭제. DCR-377 PENDING. static 독립 PrimitiveArray/SequenceXcdr2와 4 typed alias는 이번 삭제 범위에서 제외, TypedCollectionReadStorage 실제 alias 및 scalar fixture 잔존. 전체 함수/알고리즘 의미 매핑 및 normative 판정 OPEN. 다음 RFA-003c: TypedCollectionValues 실제 allocator alias를 공통 엔진에 이관하고 legacy TypedCollectionReadStorage/DecodeStage 및 scalar_sample_test의 storage/loan/owner fixture를 NativeData/TypedBlock의 승인 계약으로 이관·제거; 이후 ScalarSample/StructureScalarSample의 KeyHash/loan/type-object caller 정리. 승인 canonical/NativeData 엔진/고정 dds-cdr/main/DynamicType 변경 없음. configure/build/compile/test/CI 미실행, [skip ci], 사용량 직접 조회 불가로 1배치 종료. WP13/WP14/G1~G7 OPEN.

## RFA-003b — primitive collection 책임별 역추적 및 실제 이관

| 기존 책임/소스 | 현행 공통 구현 및 결정 |
|---|---|
| main PrimitiveCollectionAccess.hpp::set_values (정확한 primitive kind, array extent, sequence bound, per-element variant) | 정확 kind/bound 선검사 개념 참고. TypedBlock 연속 typed storage 및 NativeData bulk를 사용하고 별도 variant 원소 vector 또는 전용 sample 복제 금지. |
| DSS CDynamicInstance.cpp L3252–3278 set_bool_array/set_int64_array/set_uint64_array/set_double_array/resize_sequence | 외부 입력과 내부 저장 분리 및 공통 resize 개념 참고. DSS path/SHM/cond/자체 CDR 엔진 미이관. |
| 4 sample constructors/read/write/append/resize | NativeData::create/resize/read/write 및 TypedBlock::initialize/resize/read/write, common InitialValues, same-owner limits. 전용 class와 3 전용 layout/storage helper 삭제. |
| TypedArrayLayout::flatten/position | 기존 TypeView.hpp L576–635 ArrayIndexLayout::flatten/contains, ValueLayout immutable dimensions/extent, IndexSelector 사용. 별도 layout 불필요. |
| 4 dynamic bindings encode/decode_exact/require_sample + sample scoped access + stage | DynamicCodec.hpp L22–154 PrimitiveWirePlan, L1132 이후 DynamicEncoder, L1613–1673 DynamicDecoder, NativeData L5724 이후 begin_stage/bind_read. pinned Core를 호출하고 동일 layout identity/whole extent/Boolean canonical 검사 및 staged publication 유지. |
| 구형 optional account_control_block / byte cap 및 legacy range loan | 승인 DAT DataAccessLimits/Usage와 실제 same-owner control/payload/candidate 회계로 단일화. root range lease 대신 활성 stage 배타 접근과 실제 strict descendant read-only loan 중 decode 거부/보존 시험. 기존 구형 lease API의 기능 동등성 주장 없음. |
| static codec | PrimitiveArrayXcdr2/PrimitiveSequenceXcdr2 및 typed alias 4개는 DAT 비의존 static leaf; 추후 caller 및 static isolation 감사 후 정리. 이번 변경 없음. |

근거: 실제 main PrimitiveCollectionAccess.hpp 전체, DSS forwarding 및 active sample/Binding/layout 11개 본문, 공통 DAT/DYN 계약과 NativeData/TypedBlock/TypeView/DynamicCodec 실제 함수. XTypes 1.3 §7.2/7.4/7.5의 추적 대상이며 전체 normative 원문 적합성은 OPEN. 기존 prototype의 type snapshot을 현행은 더 강한 immutable ValueLayout identity로 검사한다. Primitive fixture에서 4종 × 2 endian = 8개 경우를 작성하고 primitive array flat/sequence count를 독립 기대 바이트로 비교한다. 실제 owner cap 시험은 초기값 scratch peak와 final allocation을 혼동하지 않도록 동일 default 생성 + resize + scalar write 경로로 baseline/capped 구성. 이전 RFA-003a의 DataAccessLimits 첫 필드가 max_live_instances임을 재확인하여 Union root 생성 cap 0→1 수정. 독립 컴파일 및 실행 검증 미실시.

실제 소스 delta: 11 삭제, primitive_collection_decode_test.cpp/ native_final_aggregate_codec_test.cpp/ native_data_test.cpp/ XTypesModules.cmake 4 수정. TypedCollectionReadStorage와 ScalarSample/StructureScalarSample은 아직 사용 중으로 유지. 147 제품 파일 목표 감축 현황; 50 이하까지 97개 추가 순감축 필요(기능·계약·격리 우선). 모든 source 파일의 함수별 감사 완료 아님. RFA-003c 이후 남은 legacy storage/helper 제거부터 진행.

## 2026-12-15 — RFA-003c: legacy collection storage/stage 의존 제거 (PARTIAL/IN_PROGRESS)

부모 `7d86b0dbe14f0ecc084c21eaba2bfa9522ab0490`. DCR-378 사용자 최적화 방향 유지(파일 수 목표 없음). 기존 TypedCollectionReadStorage/TypedCollectionDecodeStage의 제품 caller가 사라지고 TypedCollectionValues alias만 TypedBlock/NativeData에 사용됨을 직접 확인. alias를 TypedBlock private Values에 응집, NativeData friend가 동일 타입을 참조하도록 수정, allocator 직접 include 및 vector 명시 include. 구형 헤더 삭제와 CMake 소유 갱신. SampleStorageAllocator/MemoryResource/prepare_sample_storage는 실제 사용처(StructureScalarSample 등)가 있으므로 유지. 기존 scalar fixture의 allocator/후보 실패/공유 소유 수명 시험을 실제 allocate_shared/vector/공통 allocator로 이관. 승인 DAT의 실제 StagedWrite allocation 실패 sweep, 부분 fill 실패 poison/commit 차단/abort 시 owner bytes·값·revision 보존 및 성공 발행 시험 추가. root range lease API는 재도입하지 않음. 기존 303경로 lexical 감사 이후 수정된 관련 소스/시험 경로 비교·검색 및 후보 tree delta 확인, AST/외부 caller 미검증. 제품 147→146은 관찰치일 뿐 진척률 또는 성능 증거 아님. DCR-379 PENDING. 전체 함수 의미 감사/표준 적합성 OPEN. 제품 실행 의미는 동일한 allocator vector 타입이므로 이번 변경은 구조/컴파일 의존성 정리이며 런타임 개선 수치 없음. 다음 RFA-003d: bare primitive root exact decode의 실제 전체 old payload 복제(PrimitiveWirePlan/DynamicDecoder→begin_decode→begin_stage→clone_payload→TypedBlock::clone_from)와 후보 재할당/기본값 처리 비용을 감사하여 전체 대체의 경우 기존 데이터 복사 제거 가능성 검토. 안전한 범위에서 구현, 이후 ScalarSample/StructureScalarSample/KeyHash 잔여 caller 정리. 그래프/복합/edit stage, Unknown default 및 budget 의미는 임의 변경 금지. 기존 canonical/고정 dds-cdr/main/DynamicType 유지. 빌드/컴파일/시험/CI 미실행 [skip ci]; 독립 리뷰 및 벤치마크 미실행. 사용량 직접 조회 불가로 1배치 종료. WP13/WP14/G1~G7 OPEN.

## RFA-003c — 실제 저장소/후보 의존 정리

| 기존 책임 | 현행 공통 구현 및 판정 |
|---|---|
| TypedCollectionValues<T> alias (legacy header L16–17) | TypedBlock::Values<T> private, 동일 std::vector<T,SampleStorageAllocator<T>> 타입. NativeData::read_typed_block는 friend로 동일 타입을 조회. 별도 전역 alias/header 불필요. |
| TypedCollectionReadStorage::State/ReadLease/loan_read/return_loan | NativeData StorageState, LoanLease, ConstBoundAccess, scoped block read. 구형 long-lived payload pin과 승인 DAT strict-descendant loan은 동일 계약이 아님. 제품 caller 없음; legacy 클래스 제거. |
| TypedCollectionDecodeStage constructor/commit | 실제 StagedWrite와 DynamicDecoder 사용, 동일 owner에서 후보 생성/검증/발행. 구형 전용 class 제거. |
| SampleStorageAllocator/MemoryResource/prepare_sample_storage | 실제 TypedBlock/NativeData/StructureScalarSample 등 caller 존재. 유지. 기존 allocator의 shared account/rebind 및 PMR 수명/정렬과 후보 실패 시험 유지. |
| main PrimitiveCollectionAccess::set_values | 정확 타입, extent 및 bound 개념 참고. per-element variant vector를 복제하지 않음. 현행 typed storage 유지. |

기존 RFA-003b 이후 제품 참조는 TypedBlock 및 NativeData의 alias와 scalar_sample_test의 prototype fixture. 기존 303 경로 감사 이후 변경 경로의 compare 및 관련 생존 파일 직접 검색, 수정된 5개와 삭제 1개 tree 확인. AST/외부 caller/동적 include 검증 미완료. allocator 직접 fixture는 공유 소유가 실제 charge를 보존하는 조건을 검사하되 DAT loan과 혼동하지 않는다. 실제 NativeData fixture에는 stage allocation failure sweep, 부분 fill callback이 값을 쓴 후 Malformed 반환 시 poison 및 commit 거부, abort 후 실제 owner charge/값/기존 bound revision 유지, 성공 commit_checked 후 새 값 및 stale revision 확인을 추가했다. 기존 nested collection loan/codec 실패 fixture 유지. 시험 미실행. 별도 CDR/새 wrapper/공용 타입 복제 없음.

### 다음 실제 실행 비용 최적화 후보

현재 DynamicDecoder::decode_exact(primitive root)에서 count/extent 검증 후 NativeData::begin_decode가 begin_stage를 통해 기존 payload를 clone하고, TypedBlock::clone_from가 기존 전체 원소를 assign한다. 이후 StagedWrite::prepare_collection은 count가 다르면 resize하고 fill_collection_block이 새 입력으로 채운다. 완전 대체 decode에서 기존 원소 복사와 후보 성장 시 추가 할당·복사가 불필요할 가능성이 있다. 다음 배치는 root primitive exact decode에 한정하여 same-owner fresh candidate의 안전성/지원 kind/extent/Unknown default/strict loan/epoch/cumulative budget/실패 poison과 Core callback 검증을 확인한다. edit/graph/complex path 전체를 일괄 변경하지 않는다. 작은 payload/80KiB 이상/큰 기존 값→작은 값/작은 값→큰 값, owner cap, malformed/Boolean invalid, allocation failure, 성공/실패 revision을 시험하고 향후 동일 환경 benchmark로 old clone copy량·할당·peak owner bytes·시간을 비교한다. 이번 배치에서 이 실행 경로는 변경하지 않았다.

## 2026-12-15 — RFA-003d: primitive root exact decode 기존 원소 복제 제거 (PARTIAL/IN_PROGRESS)

부모 `15e5b374bb3e5585c7173703caa444f0155fe895`. DCR-378 최적화 우선. 실제 DynamicDecoder bare primitive Array/Sequence의 완전 교체 경로에만 동일 owner fresh candidate를 적용. count/extent/exact wire length 검사 후 NativeData private begin_decode_collection→기존 begin_stage→prepare_payload_candidate(기존 clone_payload 명칭 정정; 다른 호출은 동일 clone 경로)→TypedBlock private prepare_decode_extent로 최종 길이 vector 직접 구성. old block의 immutable 선언/해소 type·fixed·bound만 재사용, old 원소 복사와 resize를 위한 기존 값/default 조회 제거. C++17 vector value-init은 유지(무초기화/zero-copy 주장 없음). 기존 same-owner allocator, active loan/stage/identity/serial/revision 검사, Core read/fill/domain validation, seal/commit/RAII abort 유지. 새 데이터가 전체 원소를 채우므로 Unknown default는 조회하지 않음; 일반 resize와 edit/graph/aggregate/text/scalar decode 경로는 그대로 유지. DCR-380 PENDING, canonical 계약/고정 dds-cdr/main/DynamicType 변경 없음. 기존 primitive fixture에 old 20,000 Int32(80,000B)→1 원소 shrink, 실제 owner headroom 및 작은 operation budget, 기존 edit clone 실패 대조, allocation failure sweep, 0 count 및 grow, Unknown alias default Array/Sequence 명시 wire와 일반 resize 실패 비교 추가. 실제 제품/시험 tree 4개 수정, 파일 수 변화 없음(146 관찰치). 컴파일/시험/CI/benchmark/독립 리뷰 미실행, [skip ci]. 전체 normative/AST 감사 OPEN. 다음 RFA-003e: ScalarSample/StructureScalarSample 및 FixedScalarKeyHash 실제 사용 관계와 공통 FixedScalarStorage/NativeData/CanonicalKeyProjection 비교, 구형 scalar loan/clone/TypeObject fixture 의미를 승인 DAT/KEY 계약으로 이관 가능한 범위에서 정리. 이어서 graph/aggregate exact decode의 전체 복제 및 중복 native domain scan/self memmove 비용은 별도 감사(이번 미변경). 사용자 사용량 직접 조회 불가 1배치 종료. WP13/WP14/G1~G7 OPEN.

## RFA-003d — primitive root exact decode 실행 경로 최적화

부모 소스에서 DynamicCodec.hpp L1613–1683 exact decode, NativeData.hpp L4602–4630 clone_payload 및 L5724–5747 begin_stage, TypedBlock.hpp L154–172 clone_from, L454–481 resize_impl 및 DAT L170–245/DYN trusted decoder 계약을 대조. 실제 기존 경로는 old vector assign(원소 수만큼 복제 비용) 뒤 sequence 길이 변경과 default lookup/초기화, 마지막에 Core fill로 새 원소 전체 교체. main PrimitiveCollectionAccess의 exact extent/bound 선검사와 DSS typed array의 직접 접근 개념은 이전 RFA-003b 비교 근거 재사용. 고정 dds-cdr ValueCodec.h/ValueCodec.cpp의 read_primitive_array가 count/width/minimum bytes 및 CdrBuffer read_array를 사용함을 직접 확인; wire 규칙 복제 없음.

- 新 candidate: private begin_decode_collection에 검증된 count만 전달. begin_stage의 기존 authority/identity/revision/serial 선검사 후 optional replacement_count가 있을 때에만 old TypedBlock root 및 empty child registry를 확인하고 같은 owner에서 새 PayloadState 및 TypedBlock을 구성. 기존 immutable declared/resolved/fixed/limit을 재사용. count=0도 engaged optional로 처리한다. 최종 extent/bound/max_size 및 논리 작업량을 검사하고 vector.resize(count) 한 번 수행. 일반 Edit 및 다른 decoder 경로는 optional 미설정으로 기존 clone 동작.
- 전체 exact count fill은 기존 Core/TypedBlock::fill_block 도메인 검사 및 StagedWrite::seal_verified_decode/commit으로 진행. 실패 시 RAII abort, 이전 값과 revision 유지. 동일 account의 old+candidate 동시 charge는 유지. C++17 value-initialization과 기존 후속 검증/자기 memmove 경로는 이번에 제거하지 않았다. 새 후보는 trusted exact root decoder에서만 생성하며 임의 public API 추가 없음.
- 비용 모형: old n 원소 assign과 이후 resize의 old copy/relocation을 제거. 신규 m 원소 value-init 및 실제 Core decode/검증 비용과 기존/신규 동시 보유는 그대로. old≫new에서 old n 비례 복사/operation budget/peak candidate capacity 감소 기대. old≈new는 초기화와 복사 비용의 차이가 플랫폼에 의존. 성능 수치 미측정.
- 추가 fixture: 20,000 Int32의 80,000-byte payload, old charge + 실측 empty stage footprint + 4KiB headroom에서 기존 begin_write clone은 실패하고 1원소 exact decode는 성공하도록 작성. 새 wire 1원소에 대한 제한 budget(4096 steps/items,64KiB), allocation failure sweep의 charge/old revision/값 보존, 0원소 및 20,000원소 grow, Unknown alias의 명시 Array/Sequence wire 전체 교체(일반 resize InsufficientInformation), 기존 4종×2 endian/invalid Boolean/trailing/truncated/foreign layout/stage active/cap fixture 유지. Core heap failure의 기존 bool→Malformed/Error/LimitExceeded 매핑은 별도 개선 대상. 시험 미실행이며 기대 status/실행 환경별 heap 요청량은 gate에서 검증.
- 후속 benchmark 동일 환경 old/new, root Boolean/Int32/Float128, XCDR1/XCDR2 및 endian, old/new 0/1/20,000/large, peak owner bytes, heap alloc count, logical budget, latency/throughput. 독립 리뷰에서 exact whole overwrite invariant/Unknown default/operation budget/동시 charge 검증. graph/aggregate/partial edit는 현 배치 비대상. 표준 원문 전체 적합성 OPEN.

실제 4 경로: TypedBlock.hpp, NativeData.hpp, DynamicCodec.hpp, primitive_collection_decode_test.cpp. 제품 파일 수 동일, 성능 검증 완료 주장 금지.

## 2026-12-15 — RFA-003e1: dynamic KeyHash 공통화 및 TypeObject fixture 이관 (PARTIAL/IN_PROGRESS)

부모 `3487f4a05f345a7d1ee47c55c7d171f04fda13e3`. 사용자 DCR-378 최적화 우선. 기존 FixedScalarKeyHash의 실제 기능(상속된 Boolean/Int32 key, canonical MemberId 순서, schema maximum 8/20, inline/MD5)과 CanonicalKeyProjection/BoundKeyHash의 기능 차이 발견. ValueLayout의 base-first slots 및 원본 declaration site를 재사용하여 기존 canonical root의 상속 blanket reject를 제한적으로 완화(상속된 root의 Boolean/Int32 key만, nested inherited 및 다른 inherited key kind/기존 unsupported flags는 계속 거부). DCR-016의 S07 inherited/nested/general key 표준 판정 OPEN 유지. legacy fixed dynamic hash adapter 및 별도 build-only INTERFACE target 삭제. 실제 NativeData/CanonicalKeyProjection/BoundKeyHash로 기존 fixture 이관: 독립 8-byte/20-byte digest 기대값, nonkey 변경, key 변경, 독립 clone, foreign layout/snapshot 및 slot, cap 실패/출력 보존, active stage 접근 거부. 기존 prototype의 scalar loan 동작은 승인 DAT compound-only loan과 다르므로 재도입하지 않는다. TypeObject import의 alias/required Unknown default, explicit init, clear 실패/optional presence/clone/snapshot 시험을 기존 NativeData로 이관. ScalarSample/StructureScalarSample은 남은 scalar_sample_test 및 loan_clone_allocation_test caller/특수 회계 기능을 검토할 때까지 유지. FixedScalarKeyLayout과 FixedScalarKeyWriter/static allowlist도 독립 static/design/test 책임으로 유지. 전체 external/try_construct 등 기존 preview와 canonical admission 차이는 OPEN; 일반 상속/표준 적합성 확정 아님. 제품 tree 1 삭제 및 4 수정(145개 관찰치), CDR/main/DynamicType/승인 canonical 불변. DCR-381 PENDING. 빌드/컴파일/시험/CI/성능/독립 리뷰 미실행 [skip ci]. 다음 RFA-003e2: ScalarSample/StructureScalarSample 실제 caller 및 공통 allocator/PMR, StructureSlotLayout, scalar/aggregate default/optional/clone/failure sweep fixture 이관을 완료 가능한 범위에서 진행. 이후 003f scalar/text, 003g struct/union, 003h compound collections, 003i 중복 검증/복사, 003j 탐색, 003k clone/transaction/loan, 003l 전체 정합성은 제안 순서이며 증거와 기능 보존에 따라 조정한다. 사용량 직접 조회 불가 1배치 종료. WP13/WP14/G1~G7 OPEN.

## RFA-003e1 — KeyHash 및 imported type caller 이관

| 기존 책임 | 공통 경로/판정 |
|---|---|
| FixedScalarKeyHash constructor: FixedScalarKeyLayout + CdrSizeCalculator | ValueLayout + CanonicalKeyProjection::lower의 원본 slot/declaration provenance 및 Core size; 상속 root의 기존 Boolean/Int32 범위만 추가 admission |
| calculate: StructureScalarSample::read_slot + FixedScalarKeyWriter | BoundKeyHash::calculate, ConstBoundAccess, PrimitiveScalarCodec 및 finish_key_hash; 같은 immutable layout/authority, 실행 cap과 schema maximum 분리 |
| old FixedScalarKeyHash CMake INTERFACE | 기존 xtypes_dynamic_primitive_xcdr2 target 사용, 기존 test 이름/CTest label 유지 |
| static FixedScalarKeyLayout / FixedScalarKeyWriter | 정적 독립 책임과 기존 static staging allowlist 및 key_layout 시험 보존; 이번 삭제 대상 아님 |
| imported alias/struct scalar sample | NativeData::create/read/write/clear/clone, ValueLayout 동일 snapshot, explicit init/Unknown default/optional presence |
| scalar member loan | old prototype은 scalar에 직접 대여하고 root 접근을 허용했지만 승인 DAT는 strict descendant compound only. 구형 API는 재도입하지 않음; stage authority 및 기존 compound loan 시험 유지. |

실제 확인: 기존 FixedScalarKeyHash.hpp 및 fixed_scalar_key_hash_test.cpp 전부; CanonicalKeyProjection.hpp 전체; FixedScalarKeyLayout.hpp/Writer.hpp, SerializationIR.hpp, RelatedKeyView.hpp, ValueLayout.hpp의 base-first slot/원본 선언 site, TypeArena의 derived key 제한 및 NativeData 실제 read_slot/bind/clone, TypeObjectImport의 publish_unknown_defaults. DCR-016은 inherited flattening과 S07 open ambiguity를 함께 기록하고 있으므로 기존 prototype의 지원 사례만 이관하고 일반 inherited key admission을 무조건 활성화하지 않는다. root inherited Boolean/Int32 외와 nested inherited는 계속 Unsupported. optional/nonserialized/external/try_construct gate 불변. legacy key layout의 플래그 admission 차이 및 표준 검토는 OPEN. 별도 canonical wire 구현/해시 알고리즘 추가 없음.

실제 시험 변경: 기존 상속 root 8-byte inline 및 Mutable 20-byte MD5 독립 기대값 유지, non-key 변경/값 변경/clone/다른 layout 및 잘못된 slot/active stage/7-byte 실행 cap 시 output 보존. TypeObject fixture를 NativeData로 전부 이관하여 imported alias와 required scalar의 Unknown default 실패, 명시 init/clear 실패 이후 값 보존, optional 생성/삭제 및 member index, clone/snapshot 독립성 확인. 기존 scalar loan prototype은 동작 그대로 보존하지 않으며 제품 계약으로 대체. Static key layout/writer와 실제 remaining scalar/structure fixture는 보존.

직접 caller 감사: 기존 adapter 및 관련 테스트, DynamicCodec/DynamicTypeSupport/DynamicExecutionTypeSupport/BuiltinExecutionTypeSupport/StaticTypeSupport/StaticFinalStructCodec/StructureTypeSupportConversion/ScalarTypeSupportConversion/PsmDynamicCodec, NativeData, canonical projection, CMake root/adapter/module/verification/check dependency, generator/verification scripts 및 complete consumer 등 관련 생존 경로 직접 검색. 후보 tree의 5경로만 변경, old FixedScalarKeyHash 제품 헤더 1개 제거. 전체 active branch 전수 lexical/AST/외부 caller 감사 미완료. 이번 성능 측정 없음(동일 key engine 재사용 및 의존성 개선). 003e2에서 남은 scalar/structure fixture와 PMR owner/clone의 차이를 다시 점검할 것. 실제 시험 미실행.

## 2026-12-15 — RFA-003e2: scalar/structure prototype 제거 (003e 계획 소스 반영 완료, 검증 OPEN)

부모 `5b3a5851c6e6455a2fe48b4df5e6e700f1634d5b`. 사용자 지시 "003e모두 진행해": 003e1 KeyHash/TypeObject 이관에 이어 나머지 scalar/structure 저장 prototype 및 caller 시험 이관. ScalarSample.hpp와 StructureScalarSample.hpp 삭제 및 CMake module ownership 갱신. 기존 scalar_sample_test와 loan_clone_allocation_test를 실제 NativeData/FixedScalarStorage/ValueLayout/LoanLease/공통 allocator에 이관. Boolean/Int32/Int64, 선언/alias 기본값, base-first inherited field/optional presence, empty struct의 실제 owner cap, duplicate/invalid input, budget, clone/동일 layout copy/foreign snapshot/active stage/revision 보존 및 할당 실패 sweep을 작성. 이전 scalar 직접 loan, 소멸 이후 payload pin 및 root 접근 허용은 승인 DAT와 다르므로 복원하지 않고 strict-descendant compound LoanLease 및 root revocation/독립 clone으로 검증. 단일 member index 조회는 할당 실패 주입으로 일반 new 비호출 확인 예정; owning selector는 실패 시 기존 출력 보존 시험. StructureSlotLayout/StructureSampleIndexView의 독립 TypeView 및 PMR/allocator fixture 유지. SampleStorageAllocator와 보조 PMR/prepare_sample_storage의 범용성/향후 실제 사용 책임은 RFA-004/003k에서 추가 판단(현 단계 재설계하지 않음). 003e1의 inherited key는 Boolean/Int32 root 범위만, broader KEY admission/표준 판정 OPEN. 기존 303경로 lexical 감사 이후 비교된 모든 생존 변경 소스/시험/build 경로를 직접 검색, 제거 식별자 잔여 없음; AST/외부 caller/전체 1540 함수 의미 매핑 OPEN. 실제 소스/test/CMake 3 수정/제품 2 삭제. 제품 145→143은 참고 지표, 성능 실측 없음. DCR-382 PENDING. 003e1+e2 계획의 제품/시험 소스 이관 완료로 다음은 RFA-003f Scalar/String exact decode의 old value 복제 및 중간 문자열/검증 비용 감사와 안전한 최적화. 003g~l은 이전 제안 순서. canonical/main/DynamicType/고정 dds-cdr 불변, [skip ci], configure/build/compile/test/CI/benchmark/독립 리뷰 미실행; WP13/WP14/G1~G7 OPEN. 사용량 직접 조회 불가.

## RFA-003e2 — Scalar/Structure prototype 및 남은 fixture 이관

| 기존 책임 | 현행 승인 공통 경로 및 변경 |
|---|---|
| ScalarSample: bool/int32 값, alias default, type snapshot | NativeData root + FixedScalarStorage; common Kind/range/default 검증, Int64 포함 wider domain, 동일 ValueLayout |
| StructureScalarSample::State/Field, member default/optional, read_slot | NativeData::PayloadState/InstanceRecord/AggregateValueSlots, ValueLayout의 원본 declaring site, ConstBoundAccess/MemberLookup. 별도 owner/field default 캐시 불필요 |
| member_at / sample_indices | NativeData::member_by_index ExistingOnly 및 revision handle; 독립 owning index snapshot은 TypeView의 StructureSampleIndexView에 남겨 직접 시험. 구형 sample wrapper 재도입 없음 |
| clone / replace_values_from | NativeData::clone, copy_same_layout, write_complex_copy, same-owner candidate/commit; source active authority 우회 금지 |
| legacy Loan | scalar 직접 loan, root 소멸 후 payload pin, 대여 중 다른 field 접근 허용은 approved DAT와 다름. 실제 strict-descendant compound LoanLease/read/write/clone, root block 및 revoke 시험으로 이관 |
| legacy payload-only / optional accounting / separate layout cap | DAT 실제 owner cap(control+payload), ValueLayout compile WorkResource/OperationBudget 분리. empty root zero owner cap 거부; 기존 prototype의 비계측 선택 모드는 공통 제품 API 아님. PMR allocator/TypeView의 별도 회계 직접 시험 보존 |
| FixedScalarKeyLayout/Writer, StructureSlotLayout, StructureSampleIndexView | static/design 독립 경계 및 기존 사용처/시험 유지. SampleStorageAllocator 및 범용 helper 유지(향후 RFA-004/003k 별도 검토). |

소스 근거: 기존 ScalarSample.hpp/StructureScalarSample.hpp 전체, scalar_sample_test.cpp/loan_clone_allocation_test.cpp 전체, NativeData의 create_scalar/init_structure/clear_instance/member_index/mint_member/handle_selector/clone/copy_new_root/copy_record_tree/write_complex/LoanLease::clone 등 실제 본문, TypeView::StructureSlotLayout/StructureSampleIndexView, ValueLayout::compile. 기존 main/DynamicType 역추적 원장과 기존 DAT 계약의 원칙 사용. 구형 prototype의 표준 부적합/차이 여부를 전체 판정하지 않고 승인 현행 authority 계약을 유지한다.

시험 이관: 기존 allocator control block/rebind, candidate callback 실패/요청량, PMR 정렬 및 layout/weak ownership 수명 fixture 유지. scalar 기본값, invalid type, full-width 값, inherited declared default, optional 순서, stale handle, no-layout-work, 실제 owner cap, duplicate, clone/clear/replace/self/foreign/active stage 실패 보존. 실제 compound loan의 독립 clone/construction/complex replacement 할당 실패 sweep, 이전 charge/값/권한, existing index zero allocation 및 owning selector 실패 출력 보존, standalone index view 실패, root revoke 및 clone 독립성. 기존 scalar loan과 이전 payload-only/optional accounting은 approved DAT의 계약이 아니므로 정확히 같은 API를 되살리지 않는다. 구현된 시험의 기대 결과 및 전수 표준 적합성은 아직 미검증.

감사: 003e1에서 제거한 FixedScalarKeyHash 및 TypeObject caller 이관에 이어 이번 후보 tree에서 scalar_sample_test/loan_clone_allocation_test/XTypesModules.cmake 3 수정, ScalarSample/StructureScalarSample 헤더 2 삭제 확인. 이전 303경로 lexical 감사 기준 61bf65d 이후 compare에 있는 나머지 생존 변경 제품/test/build 12 경로를 직접 읽어 제거 식별자(ScalarSample, ScalarSampleValue, StructureScalarSample, StructureSampleLimits, FixedScalarKeyHash) 잔여 없음 확인. 변경된 세 경로의 동일 식별자 검색도 수행. 새로운 전체 AST/외부 caller 검증은 아님. 기존 003e1 상속 Key admission 차이 및 S07 OPEN. 제품 143개, 숫자는 목표 아님. RFA-003e 계획 범위의 실제 소스 이관 완료; 시험/CI/성능/독립 리뷰 전부 OPEN. 다음 003f는 bare scalar/text decode의 복제 및 문자열 복사 비용 감사부터 시작한다.

## 2026-12-15 — RFA-003f1: bare scalar/string exact decode 기존 값 복제 제거 (PARTIAL/IN_PROGRESS)

부모 `c7f31ca94e021b813dadb1f36d9dc745990f8e51`. DCR-378 최적화 우선. 기존 DynamicDecoder bare leaf의 Core read→old payload clone→write_root_value→seal/commit에서 old Scalar/String 복제 제거. Core가 읽은 정확한 새 ValueInput을 private begin_decode_leaf→기존 begin_stage→prepare_payload_candidate로 전달하여 동일 owner의 신규 leaf를 init_text/FixedScalarStorage 공통 경로로 직접 초기화; old default/value 조회 생략. 이전 값/authority/layout identity/revision/메모리 동시 한도/검증 및 seal/commit 유지. scalar wire 검증을 stage 생성 전에 마치므로 malformed와 target 상태가 동시에 잘못된 경우 오류 우선순위가 달라질 수 있음(독립 리뷰 대상); 유효 wire의 layout mismatch InvalidArgument와 domain InvalidArgument→Malformed 매핑 유지. 일반 Edit/Graph/Aggregate는 기존 clone 유지. Core ValueCodec::read_string/read_wstring은 std::string/std::u16string&만 지원하므로 수신 scratch와 owner 복사는 유지. Core strict Unicode와 NativeData no-NUL/Unicode 검사 유지(특히 Core wide interior NUL 정책 차이 확인). 중간 버퍼/중복 검사 완전 제거, zero-copy 주장 금지. native_text_codec_test에 String8/16 각각 70,000 units old→1→0→large, XCDR1/2 양 endian, 실제 owner headroom/작은 budget, 기존 edit clone 실패 대조, Unknown alias, trailing, 할당 실패/charge/revision 보존 시험 추가. 제품/test 3 수정, 파일 수 143 참고치. DCR-383 PENDING, canonical/main/DynamicType/고정 dds-cdr 불변. 다음 003f2: root text encode의 owning export와 borrowed/scoped native view, Core std::string API/Unicode policy 차이 및 static/dynamic 재사용 검토, scalar allocation/invalid domain regression 및 f1 시험 감사. 고정 Core에 없는 API를 임의 추가하거나 wire 규칙을 재구현하지 않는다. 개선 실익이 없으면 유지 근거를 기록하고 003g로 넘어간다. 컴파일/시험/CI/benchmark/독립 리뷰 미실행 [skip ci], 전체 normative/AST 감사 OPEN, WP13/WP14/G1~G7 OPEN. 사용자 사용량 직접 조회 불가 1배치 종료.

## RFA-003f1 — bare root leaf decode 기존 값 clone 제거

실제 확인: DynamicCodec.hpp의 PrimitiveScalarCodec::read와 DynamicDecoder::decode_exact L1613–1690, NativeData.hpp의 StringSampleStorage::assign, init_text/assign_text/write_value L1970–2063, PayloadState L818, prepare_payload_candidate L4604–4638, validate_candidate/기존 begin_stage 및 private seal. Core 고정 ValueCodec.h: read_string(CdrBuffer&,std::string&,size_t), read_wstring(CdrBuffer&,std::u16string&,size_t), Strict 정책과 wide marker/내부 NUL 규칙. 실제 old text clone은 owner 문자열을 새 owner 후보의 별도 문자 버퍼로 복사하고 검증한 뒤 새 값으로 다시 교체한다. old와 new가 큰 경우 일시적으로 old 원본+old 복제+new candidate+Core scratch를 보유할 수 있다. old scalar도 불필요한 기존 fixed 값 복제/논리 budget 차감이 존재한다.

- private begin_decode_leaf에 완전 wire extent를 읽은 ValueInput을 전달. begin_stage에서 기존 authority/identity/serial/revision 검사를 수행하고 count와 leaf replacement의 동시 사용, compound/children, kind mismatch를 거부. 실제 새 후보는 기존 공통 PayloadState constructor, init_text(명시 initial, source=nullptr), write_value(FixedScalarStorage::prepare) 사용. immutable layout과 동일 owner만 공유하고 old 데이터/default는 읽지 않는다. 신규 leaf의 native 검증에 성공해야 stage가 publish되며 기존 seal/commit 및 RAII rollback 유지.
- 예전 scalar는 stage 생성 후 Core read, 이번에는 exact extent/read 완료 후 stage 생성. 동시 잘못된 wire와 target의 오류 우선순위 변동 가능, 유효 wire의 layout/authority mismatch 반환 유지. candidate 내부 InvalidArgument는 trusted leaf decode에서 Malformed로 매핑. public API 변경 없음. 일반 edit/graph/aggregate 및 003d collection replacement는 기존 경로 유지.
- Core std::string scratch와 owner custom-allocator basic_string의 복사는 남아 있다. Core Strict와 native no-NUL 검사 정책 차이가 있으므로 재검증을 무조건 제거할 수 없다. Core에 없는 borrowed string read, custom allocator overload 또는 raw wire parsing을 추가하지 않았다. 다음 배치에서 encode/export와 기존 Core 가능 범위를 검토한다.
- 시험: String8/16 70,000 code units를 이전 값으로 설정하고 실제 empty-stage footprint +4KiB headroom에서 기존 clone 실패와 1 unit exact decode 성공을 비교; 4096 steps/items budget, 이전 revision 만료, trailing/할당 실패 시 실제 charged bytes/이전 값 유지, 0 unit 및 grow, Unknown alias explicit data와 clear failure. XCDR1/XCDR2 각각 BIG/LITTLE, 기존 70KB UTF-8, surrogate pair, malformed UTF-8 및 short output fixture 유지. 일반 new 실패 sweep은 Core bool failure mapping도 허용한다. 소스 비교와 candidate tree 3경로 확인만 수행, 기대 status 및 성능 실측 미검증.

비용 모형: 이전 문자열 n units의 clone/재검증 및 기존 복제 후보의 문자 allocation을 제거, 새 문자열 m units Core decode/owner copy/native 검증 유지. n≫m에서 유의미한 owner headroom/논리 작업량 개선 기대. 실제 throughput/latency/allocations/peak bytes는 동일 환경 benchmark 필요. 전체 표준/벤더 interoperability OPEN.

## 2026-12-15 — RFA-003f2: bare root text size/preflight 복제 제거 및 scalar/text 회귀 감사 (003f 소스 범위 종료, 검증 OPEN)

부모 `abc2aeec2b0b4fc429d6bf8f73fb821dee6a0813`. DCR-384 PENDING. 기존 DynamicEncoder::size/bind_sample은 70,000 unit 등의 길이 계산만 위해 owner allocator 문자열을 owning ValueInput으로 복제했다. ConstBoundAccess private root_text_units에서 동일 authority/revision/layout 및 실제 kind/variant 확인 후 count만 반환하고 상수 작업 debit; 기존 PrimitiveWirePlan::measure→고정 CdrSizeCalculator 재사용. serialize_into preflight/size의 문자열 복제와 길이 비례 budget 제거; 실제 encode는 기존 owning export 1회 유지하며 capture를 직접 사용. pinned dds-cdr `f9363e7a68124da5746da2ca1a2cc6383116c353` ValueCodec.h/.cpp 직접 확인: std::string/std::u16string 전용, view/custom allocator overload 없음. NativeData의 SampleStorageAllocator/owner quota를 std::allocator로 변경하거나 Core 우회/별도 wire writer/새 wrapper class를 만들지 않는다. Core Strict는 wire 길이/marker/UTF 검증, native는 별도 no-NUL/도메인 및 owner 후보 검증(특히 wide interior NUL Core 허용, DAT 거부); 양쪽 검사 유지. StaticTextCodec::size/encode/decode는 std allocator 값과 동일 Core 사용, DAT 비의존 유지; 공용 wire 구현은 이미 Core. f1 prepare_payload_candidate/begin_stage/commit 경로 및 fixture 소스 재검토: domain InvalidArgument→Malformed, layout mismatch InvalidArgument, same-owner stage/rollback 유지; malformed와 잘못된 target 동시 발생 우선순위는 DCR-383 리뷰 OPEN. native_text_codec_test에 70,000 unit size와 작은 span preflight의 0 byte budget/ordinary allocation failure, size 출력 보존, 독립 wide interior NUL 실패 후 값/revision/owner charge 보존 추가. native_dynamic_codec_extended_test enum invalid 99 및 valid 7 allocation sweep과 기존 값/charge/revision 보존 추가(양 XCDR/endian 기존 루프). 실제 제품 2/시험 2 수정, 제품 수 143 유지. bare root 003f 계획 소스/감사 범위 종료; graph/aggregate text traversal 및 추가 copy/validation 비용은 003g~i 범위에 남김. 정량 개선, 무할당 encode, zero-copy, 독립 리뷰 통과 주장 금지. 승인 canonical/main/DynamicType/고정 dds-cdr 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], 전체 normative/AST 및 DCR-383/384 독립 리뷰 OPEN, WP13/WP14/G1~G7 OPEN. 다음 RFA-003g: 구조체/Union exact decode의 기존 payload clone 및 신규 후보/기본값/optional/branch 보존 경로 감사; 안전한 전체 교체만 최적화한다. 계정 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003g1: exact aggregate fresh shape 후보 (PARTIAL, 검증 OPEN)

부모 `d5010d4d29522fd29b750b4290cdc91ef34477e7`. DCR-385 PENDING. 기존 flat FINAL/graph decoder가 공통 begin_decode→begin_stage→prepare_payload_candidate→init_structure clone으로 이전 모든 field/children/text를 복제하던 경로를 확인. 전체 교체가 가능한 root Structure(필수 nested Structure 및 scalar/text/optional scalar)와 scalar/text-only root Union에 제한하여 기존 immutable resolved field/slot schema를 검사하고 init_structure/build_record의 defer_initial 경로로 미발행 shape를 직접 준비, 기본값/이전 값 복제 생략. 후보는 동일 owner이며 기존 layout/authority/revision/limits, read_slot/write_slot, Core exact decode, validate_candidate 및 seal/commit/abort 유지. Optional compound, compound Union branch, collection 및 tombstone이 있는 shape는 기존 clone 유지; 기존 일반 Edit/clone 및 leaf/primitive decode 변경 없음. Eligibility scan 작업량 차감, fallback에 추가 debit 가능; 성능 실측 및 구조적 provenance/외부 handle 전체 감사 OPEN. NativeData 제품 1 수정, native_final_aggregate_codec_test에 필수 nested structure의 70,000-byte old text→small, 양 encoding/endian 및 flat/graph, 실제 owner cap에서 Edit clone 실패 대조, trailing 및 allocation failure sweep/값·장부·revision 보존 시험 추가(미실행). 제품 143 유지. 다음 003g2: scalar-only Union 대용량 branch/optional scalar graph regression과 중복 discriminator 검증 및 scalar read 경로 감사·안전한 공통화, file/class 실제 책임 판단. 고정 Core/main/DynamicType/canonical 불변. 컴파일/시험/CI/benchmark/독립 리뷰 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 사용량 직접 조회 불가, 사용자 003g 전체 진행 요청.

## 2026-12-15 — RFA-003g2: aggregate size/Union/read 중복 제거 및 fresh admission 보완 (003g 제한 범위 소스 종료, 검증 OPEN)

부모 `52c4915bb50ea9c4c27b5985be0440f25da668c8`. DCR-386 PENDING. 003g1 감사에서 Graph WirePlan은 @non_serialized 구조체 멤버를 건너뛰므로 fresh candidate가 기존 local 값을 없애거나 seal 실패할 수 있음을 발견; 원본 선언 member_sites(상속 포함)를 확인하여 해당 shape는 기존 clone으로 fallback하도록 수정. 이 예외의 소스 회귀 fixture 추가. StagedWrite::select_union_for_decode의 discriminator FixedScalarStorage::prepare 및 union_branch_for 중복 사전 호출 제거, 기존 select_union_candidate 내부 1회 검증/선택 및 scalar default만 생략하는 옵션 재사용; compound default/descendant 생성 유지, seal의 별도 후보 invariant 검증 유지. Flat/graph의 scalar text prefix probe, scratch budget, Core read를 PrimitiveScalarCodec::read_budgeted 공통 함수로 이관; bare root의 기존 debit은 변경하지 않음. root/slot 문자열 길이 조회를 ConstBoundAccess private text_units로 공통화, graph root/member 및 flat aggregate size에서 owning ValueInput export 제거; actual encode는 Core std::string API 때문에 복사 유지. Graph collection/map sizing은 003h~i OPEN. 70,000-byte required nested structure 및 scalar-only Union의 크기 계산 작은 budget/할당 실패, same-owner cap old→small same branch, 다른 branch/no-active, truncation/fault sweep/장부/revision 보존, @non_serialized local 값 보존 fixture 추가. 양 XCDR1/2/endian, Union FINAL/APPENDABLE/MUTABLE 대상. 기존 optional scalar/compound fixtures 유지. 003g1의 fresh 대상은 필수 nested Structure와 scalar/text field/optional scalar 및 root scalar/text-only Union 중 nonserialized 없는 shape; 복합 branch/collection/optional compound/tombstone은 기존 clone. 제품 2/시험 1 수정, 신규 전용 클래스/파일 및 파일 삭제 없음(143 참고치); flat plan과 graph plan의 admission, budget, framing, prefix semantics 차이로 무근거 통합 금지, 후속 공통 책임 감사 OPEN. 003g 안전 범위 구현 및 소스 감사 종료; 더 넓은 compound fresh construction/Unknown default/optional compound 및 전체 normative/AST/independent review OPEN. 기존 main/DynamicType/고정 dds-cdr/승인 canonical 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci]. WP13/WP14/G1~G7 OPEN. 다음 RFA-003h compound collection: array/sequence/map exact RX의 old elements clone/default/resize 및 same-owner candidate, nested ownership/Unknown default/atomicity 검토. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003h1: root collection fresh decode 후보 (PARTIAL, 검증 OPEN)

부모 `785eb3c7a35cc23fd64961f42afca262b1c86e9e`. DCR-387 PENDING. GraphReader의 root Map은 모든 old entry를 clear하고 unique insert하므로 기존 payload/registry/tombstone clone 없이 기존 init_structure/build_record의 empty map 후보를 동일 owner에 생성. compound Map entry는 기존 default 생성 및 unique/key validation 그대로 유지. root record-backed Array/Sequence는 도달 가능한 immutable layout의 모든 node를 budget 차감하며 검사; scalar/text, nested Array/Sequence, required Structure 및 optional scalar만 허용하고 Union/nested Map/optional compound/nonserialized/기타 미지원 shape는 기존 clone으로 fallback. 후보는 기존 build_record defer_initial로 생성; fresh_collection 전용 stage 상태(이동/재사용 포함)에서 기존 TypedBlock::prepare_decode_extent, rebuild_text 빈 owner slot, resize_elements→grow_compound(defer_initial) 공유; resize_elements 기존 예외 경계 유지. 이전 원소/default 복제 제거, Core count probe/CollectionCodec/element 검증/owner limits/authority/revision/seal/commit/abort 유지. root Map fresh 및 eligible collection의 이전 ID/tombstone 재생성은 revision 경계의 외부 handle 무효화에 의존; 전체 provenance/ID 계약 독립 검토 OPEN. 일반 Edit 및 primitive root count 경로 불변. native_final_aggregate_codec_test에 6개 root array/sequence/map text/structure 값 70,000-byte→small, 양 XCDR/endian/map profile, same-owner cap Edit clone 실패 대조 및 trailing/fault sweep/old value/charge/revision/old key 보존/제거 fixture 추가(미실행). 제품 1/시험 1 수정, 파일 143 유지. 다음 003h2: collection/map sizing의 owning copy 제거, fresh admission/fallback 및 nested collection regression 감사; 안전 범위 외 유지 근거 기록. canonical/main/DynamicType/고정 dds-cdr 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 사용량 직접 조회 불가, 사용자 003h 전체 진행 요청.

## 2026-12-15 — RFA-003h2: collection fresh admission 공통화 및 map/text sizing copy 제거 (003h 제한 범위 소스 종료, 검증 OPEN)

부모 `ebc1316b11907b4e963727083485d12e1109ca8d`. DCR-388 PENDING. 003h1 root Array/Sequence schema admission과 003g aggregate의 old-record scan을 exact_replacement_shape 하나로 통합. 도달 가능한 불변 Layout을 budget 하에 순회하여 required Structure 내부의 Array/Sequence도 fresh shape 허용(primitive fixed/variable block, text, compound child); root scalar/text-only Union은 동일 schema 판정 재사용. root Map은 기존 empty→unique insert 및 compound default 정책 유지. optional compound, compound Union, nested Map 및 @non_serialized(상속 포함)가 있는 Structure/Array/Sequence schema는 clone fallback 유지; old-record scan 제거로 admission은 old 원소 수/registry 크기와 무관하나 실제 생성/검증/파괴는 여전히 값 크기 비용. 성공 revision에서 이전 ID/tombstone 재생성 및 stale handle 무효화는 독립 검토 OPEN. ConstBoundAccess private collection_text_units는 실제 Kind/variant/index 확인 후 길이만 반환; map_measure_entry는 key/value slot provenance 및 kind/variant 또는 child ID/parent/node 확인 후 key/value 길이 또는 fixed count 1 반환. GraphSizer는 기존 PrimitiveWirePlan::advance_size→고정 Core CdrSizeCalculator 호출 유지, map scalar/compound 및 String8/16 collection의 sizing owning export 제거. 실제 GraphWriter의 std::string/ValueInput export는 고정 Core API 및 native owner 정책 때문에 유지, public getter 의미 불변. 새 전용 class/file 없음, 파일 143 유지. 기존 003h1 fixture 확장: nested Structure→Sequence<Structure>와 primitive Array, 큰 값 size/serialize 일치 및 작은 budget/일반 allocation failure, Unknown alias String8/16 array/sequence explicit initial→exact RX, 긴 string map key/value sizing, nonserialized collection local 값 보존. 기존 duplicate key/malformed fixtures 유지, 모든 fixture 미실행. 정량 속도·allocation 감소율·표준 상호운용성·전체 완료 주장 금지. 003h 계획된 안전 범위 소스/감사 종료, 더 넓은 compound/optional/nested Map admission과 normative/AST/independent review OPEN. 고정 dds-cdr/main/DynamicType/승인 canonical 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 다음 RFA-003i: scalar/collection/aggregate 중복 validation 및 copy 전체 경로 감사, native domain과 Core wire validation/owner/atomicity는 구분하여 유지. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003i1: typed block fill의 중복 range/자기 복사 제거 (PARTIAL, 검증 OPEN)

부모 `a024eee8ac06e1643c7711537cdbb1952979e7d0`. DCR-389 PENDING. TypedBlock::fill_block은 이미 미발행 typed vector 범위에 callback이 직접 기록한 뒤 write_block으로 동일 range를 재검사/차감하고 memmove(source==destination)했다. 공통 private validate_block_domain<T>로 native Boolean/Char16/Enum/Bitmask 검사와 기존 raw write budget을 보존하며, fill은 최초 kind/range/width/alignment/overflow/budget 확인 및 callback 성공 뒤 필요한 domain 검사만 수행. 동일 주소 memmove, 두 번째 range 검사, 복사 비용 debit 제거; 일반 숫자/float fill은 추가 domain pass 없음. 외부 raw write는 기존 검증→memmove 및 overlap 허용, 실패 시 값 불변 유지. stage의 scoped authority/poison/abort/commit/seal 및 owner allocator 불변. pinned dds-cdr f9363e7a68124da5746da2ca1a2cc6383116c353 src/ValueCodec.cpp 직접 확인: primitive array는 raw width/read_array 위임, scalar bool은 canonical octet 검사, enum은 저장 폭만 해석, scalar bitmask read는 unused wire bits를 mask. 그러므로 native bulk 검사 전체를 제거하지 않는다. scalar/bulk Bitmask unused-wire-bit 정책 차이는 기존 동작으로 별도 normative 검토 OPEN; 이번 변경에서 의미 변경 없음. Narrow/Wide strict Core와 native no-NUL/default/owner 책임도 유지. Map find_map_entry→validate_key→write_field_value 중복 key validation 및 일부 조회 재실행 확인, 003i2 후보(동일 입력의 domain 검증 및 owner copy 구분, public raw/lookup semantics 유지); 문자열/collection probe와 Core budget 및 추가 경계 감사 OPEN. native_typed_block_extended_test에 Int32 4개 direct fill의 2 steps/4 items/16 bytes 성공, raw write의 별도 copy budget 실패, callback 성공 후 Boolean=2/Char16 surrogate/Enum unknown/Bitmask out-of-bound 검출, stage poison/abort 및 이전 장부/값/revision 보존 fixture 추가(미실행). 제품 1/시험 1 수정, 신규 class/file 없음, 파일 143 유지. 실측 속도 개선/zero-copy/표준 검증 완료 주장 금지. canonical/main/DynamicType/고정 dds-cdr 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 계정 사용량 직접 조회 불가로 소규모 배치 원격 저장 후 종료. 다음 RFA-003i2 Map key 중복 도메인 검증/복제 및 공통 검증 경로 감사.

## 2026-12-15 — RFA-003i2: Map key validation/lookup 중복 제거 (PARTIAL, 검증 OPEN)

부모 `7bd820e444450a4a53e2f150f94b86e4dad5a04a`. DCR-390 PENDING. NativeData::find_map_entry의 기존 validate_key에서 fixed key의 검증된 FixedScalarValue를 선택적으로 전달; 동일 함수 호출 내 NotFound 이후 scalar/compound Map 신규 key slot에 그 값을 저장. String8/16 key는 기존 bound+valid_utf8_no_nul/valid_utf16_no_nul 검증과 동일 입력이며 callback/변경 없이 owner local slot으로 1회 복사, copy work/max_size/cap/할당 실패 유지. NativeData의 StringSampleStorage::assign 원문 확인(동일 Unicode predicate). public validate/parse/format/lookup의 기존 검사 유지. root/loan compound insert의 사전 find_map_entry 제거, prepare_map_child의 unique lookup 사용; 기존 AppendJournal, revision, reserve/index/entry 원자성 및 duplicate 정책 유지. 미사용 private equal_key_text 삭제(파일 내 선언 외 호출 없음). 긴 70,000-unit String8/16 key, scalar/compound map, tight work budget(150k steps/items/bytes), invalid NUL/surrogate, bound 초과, duplicate 및 old revision/count/value 보존 fixture 추가(미실행). 실제 allocator reserve 이후 실패의 retained capacity 정책은 기존과 동일, 일반 실패 시 전체 heap/RSS 불변 주장 금지. 제품 1/시험 1 수정, 신규 class/file 없음, 143 참고치. 다음 003i3: 문자열 저장/복사 경로 공통화 및 동일 schema trusted native copy, Core read/write 검증 경계 감사. canonical/main/DynamicType/pinned Core 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 사용자 003i 전체 요청, 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003i3: native text 검사/복사 공통화 (PARTIAL, 검증 OPEN)

부모 `aca72d312e3e63fb9f16992b2eb185add739017b`. DCR-391 PENDING. StringSampleStorage::assign의 중복 bound/max_size 검사 및 별도 저장 helper를 기존 private NativeData::assign_text에 응집. 직전 동일 key/spec 검증된 map key는 write_field_text→assign_text의 private validated 경로 사용(003i2 전용 store_validated_key_text 제거); external 입력/default는 기존 UTF/no-NUL 검사, bound, two-pass logical debit 유지. 같은 immutable layout의 live root text copy_same_layout는 owning ValueInput export 없이 source owner view를 target의 동일 owner 후보로 1회 복사, revision/limit/allocator/strong guarantee 유지. root init_text source clone은 동일 layout identity일 때만 Unicode 재검증 제거. clone_record의 text vector/field는 기존 same-layout copy(null origin 내부 계약 또는 동일 layout identity)에서만 copy-only debit, 별도 layout remap(origin 지정)에서는 기존 검증 유지. 기존 clone_record callers 확인: init_structure(source) 같은 layout clone/stage, subtree copy는 origin 명시. 다른 native/default/외부/decoded input에는 validated bypass 적용 금지. 기존 StringSampleStorage::assign 및 store_validated_key_text 두 private 함수 제거, 별도 class/file 없음. native_text_test에 양 String8/16 70,000-unit 동일 layout copy의 정확한 1-pass logical budget, clone 작은 예산, no-memory/budget 실패 시 기존 revision/owner/value 및 invalid external Unicode 거부 fixture 추가(미실행). 제품 1/시험 1 수정, 143 참고치. Core ValueCodec read_wstring은 marker/odd bytes/endian/UTF/wire allocation 검사 및 내부 NUL 정책이 native와 다르고 std::basic_string 표준 allocator 출력만 지원, Core strict 및 native 검증/실제 copy 보존. 003i4에서 GraphReader/flat/bare preflight 및 scalar/collection/aggregate 공통 경계 감사 마무리, 남은 위험 기록. canonical/main/DynamicType/pinned Core 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003i4: primitive graph count 중복 읽기 제거 및 검사 경계 감사 (003i 제한 범위 소스 종료, 검증 OPEN)

부모 `8ecca1421eab381ccb11e0c8e1b0a3f39605c2b3`. DCR-392 PENDING. GraphReader::probe_count→collection_extent: primitive array/sequence는 Core ReadTransaction의 count/extent/minimum bytes/budget preflight 성공 후 commit하여 cursor를 보존하고 Core raw block read로 이어진다; primitive Sequence의 prefix 재읽기/재비교 삭제. pinned CdrBuffer.h/src/CdrBuffer.cpp ReadTransaction 생성/commit/소멸 직접 대조: commit은 depth/limit/origin invariant 확인, 상위 transaction은 독립 rollback, primitive는 ScopedReadLimit 미생성. nonprimitive CollectionCodec의 DHEADER/count/framing 소유권과 pre-allocation probe rollback, read count 대조 유지. bare/flat primitive sequence는 기존 단일 count read 유지. graph explicit FINAL structure(sequence<Int32>,tail) 양 XCDR/endian에서 2/0 count, wire 16/8 bytes, next member cursor, bound 초과/truncated 실패 시 이전 값/revision/owner charge 보존 fixture 추가(미실행).

003i 범위별 감사 결론: (1) typed fill→raw write 중복 range/self-copy 제거(003i1), raw external write overlap/atomicity 및 Boolean/Char16/Enum/Bitmask native scan 유지; (2) Map key lookup→insert 동일 검증 값 재사용 및 compound unique lookup 중복 제거(003i2), sorted index/duplicate/bound/key kind/allocator 유지; (3) same-layout native root text copy/clone 및 record text clone의 동일 schema 재검증 제거, checked/validated owner text copy helper 통합(003i3), public/default/decoded/cross-layout Unicode 검사 유지; (4) primitive graph count read 중복 제거. Graph/flat string read_budgeted prefix probe는 Core std::string scratch allocation 전 상위 budget 예약에 필요; Core read_wstring은 wire bytes/endian/marker/UTF 조건과 native no-NUL 조건이 다르므로 blanket validation bypass 금지. Core API는 standard allocator string이므로 실제 native→Core owning export 및 Core→native owner copy 유지. Graph/flat TX pre-size/expected-size 비교는 output cap/atomicity 및 XCDR1 optional member local size에 필요, encode path 무검증 단일 pass 전환 보류. Float128 native Binary128과 Core Float128 array의 C++17 object provenance/aliasing 보장 없이 reinterpret array로 바꾸지 않음; 현재 per-element Core 호출 유지. raw bulk Bitmask vs scalar unused-wire-bit mask 차이 기존 정책, 표준 판정 OPEN. 일반 root fixed scalar read/write 및 추가 탐색/clone/journal 경계는 후속 003j/k에서 실제 호출 책임 확인. 이번 003i 계획 안전 범위 소스 종료, 전체 AST/표준 적합/벤더/독립 리뷰 및 벤치마크는 OPEN. 제품 1/시험 1 이번 수정, 누적 파일 143(관찰치), 신규 전용 class/file 없음. canonical/main/DynamicType/pinned dds-cdr 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 다음 RFA-003j lookup/selector/instance 탐색 최적화; 003k clone/transaction/loan; 003l 전체 구조 감사. 사용량 직접 조회 불가.

