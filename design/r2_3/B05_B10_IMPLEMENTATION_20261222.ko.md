# R2.3 B05~B10 잔여 구현 — DCR-594~596

2026-12-22 (KST). 기준 `f53b35cc061ba33f6955ef100736c6f766ec544c`.
활성 브랜치 `xtypes-redesign-r2-1-impl-wire`만 변경.
기존 [B05~B10 이력](B05_B10_IMPLEMENTATION_20261220.ko.md) 및 DDS-XTypes 1.3 기준을 유지한다.

## 구현 커밋

| DCR | 배치 | Commit | 실제 변경 |
|---|---|---|---|
| 594 | B08/B09 | eb2b259c8a3676921276cee61f953a733ed00c3d | 복합 collection 원소 및 union 복합 branch 계획/실행, child provenance 확인 |
| 595 | B08/B09 | 794a5d9d189b826c5d6eaa31c2593293b2c54b7b | enum array/sequence 원소 및 map enum/text value USE_DEFAULT 경로 |
| 596 | B08/B09 | 2745be4b25c9b44778c3a90f43c8ebe058bbbb6c | reader-only 하위 tree에 선언 default 전파, PSM clear 정책 유지 |

## 변경 근거 및 함수 단위 설계

- DCR-594: `NativeConversionPlan::compound_step`의 child_step이 양의 WireAssignability verdict 이후 reader/writer 각각의 resolved node로 재귀 action을 구성한다. Map key는 별도 leaf/fit 검사 유지. `copy_collection`은 구조체 외 collection/union/bitset action도 하위 native 인스턴스에 연결한다. Bitset은 기존 local-only admission의 범위를 넓히지 않는다. `copy_union`은 discriminator를 후보에서 선택한 뒤 일치하는 branch의 하위 action을 실행한다. 동일 ID, label, default, reachability, discriminator kind 및 native/wire admission 조건은 유지한다. `execute_step`은 익명 중첩 sequence/map의 알려진 bound 위반에 USE_DEFAULT이면 해당 reader collection을 empty로 복원한다. Map TRIM, 일반 discriminator 진화, 다른 label partition은 지원하지 않는다. `ConstBoundAccess::resolve_child_location`, `StagedWrite::prepare_child`는 기존 compound child의 parent/node 및 단조 ID provenance를 검사한다. 모든 변경은 동일 Edit stage와 단일 checked commit에 남는다.
- DCR-595: `copy_collection`의 reader domain/length 위반을 `StagedWrite::reset_collection_element_for_conversion` 및 `insert_default_map_value_for_conversion`으로 연결한다. enum은 `FixedScalarStorage::default_value`로 선언 default를 구하고 typed block 원래 extent를 유지한다. text는 기존 alias default 및 UTF 검증을 사용한다. map은 `NativeData::write_map_scalar_candidate`에서 기존 key 검증/중복 금지/owner allocator/2-slot 발행을 공유하며 원래 key에 reader enum 또는 text 기본값을 삽입한다. 선언 text 기본값 조회는 `declared_text_default`에서 기존 `text_default`와 공유한다. key 실패, budget, allocation/unknown default, malformed writer 입력은 USE_DEFAULT로 은폐하지 않는다.
- DCR-596: `StagedWrite::clear_member_value`는 더 이상 PSM clear candidate를 호출해 복합 reader 값을 복구하지 않는다. 동일 owner의 해당 child를 출처 확인하고 `NativeData::clear_tree(..., declaration_defaults=true)`에 연결한다. 하위 enum slot은 initialize_field_default, enum 고정 array는 `TypedBlock::reset_values`의 선언 default 경로를 사용한다. PSM ClearMode는 default flag=false로 기존 첫 literal semantics 및 가변 collection 제거를 유지한다. optional은 부재, variable collection은 빈 선언 기본값. 예외/부분 실패의 stage는 poison 또는 폐기되며 reader 값 발행은 checked commit에 한정된다.

## 배치 원장

| 배치 | 진행 상태 | 잔여 조건 |
|---|---|---|
| B05 | PARTIAL, DCR-588 유지 | 기존 stage 복제와 단조 ID; 전체 변경분 journal, generation-slot free chain, 실제 allocator peak coverage |
| B06 | PARTIAL, DCR-590 유지 | XTypes 1.3 Bitset sample wire 규범 근거 부족: XCDR1/XCDR2 Unsupported 유지; 로컬 Bitset과 Annex B를 wire sample로 추정하지 않음 |
| B07 | PARTIAL, DCR-589 유지 | native owning external 이외 remote/ABI/key/recursive 외부 수명 및 예산 |
| B08 | PARTIAL, DCR-595/596 | reader-only compound, enum/text map·collection default 개선; 일반 compound의 오류 경계 전체 및 union discriminator TryConstruct, Map TRIM/관련 규범 검토 |
| B09 | PARTIAL, DCR-594/596 | 복합 collection/union branch 유한 계획 확장; 일반 recursive cycle plan, union label/default 변경 및 key/MU/강한 assignability와 writer scratch owner peak |
| B10 | PARTIAL, DCR-592 유지 | PSM promotion/long double ABI, 문자열 indexed 편집, map ID 수명, SeparateDiscriminator, 미활성 branch, descriptor/compound API 및 loan clone |

## 검증 및 후속

`tests/native_nested_collection_test.cpp`에 sequence→union→sequence 및 no-active branch, 다른 immutable layout, 실패 후 이전 값과 bound read 유지, APPENDABLE enum declaration default, map string alias default, reader-only compound 및 PSM clear와의 차이 fixture를 작성했다. 이는 정적 소스와 미실행 fixture이며 시험 성공 증거가 아니다. DCR-594~596에 대해 expected HEAD 비강제 갱신 후 각각 원격 HEAD와 변경 파일 본문을 재조회했다.
기존 WireAssignability 강한/delimited 조건, pinned dds-cdr, main, DynamicType 및 canonical key 계약 변경 없음. 별도 XCDR 엔진 없음; writer exact decode 후 native 변환 원칙 유지.
B05~B10 전부 PARTIAL, B11~27 OPEN, B28~33 HOLD. AR-008 PARTIAL/009b HOLD/제품 NO-GO/독립 32건 PENDING. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. 배치 B27 이전 실행 금지.
다음 작업: B05 stage registry/journal, B06 규범·Core 계약 검토, B07 외부 수명, B08/B09 discriminator·순환 plan 및 실패 정책 일반화, B10 PSM 격차를 각각 잔여 조건에 맞추어 진행한다.
