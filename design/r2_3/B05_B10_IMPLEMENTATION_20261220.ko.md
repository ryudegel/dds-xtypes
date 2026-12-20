# R2.3 B05~B10 구현 재개 및 소스 감사

2026-12-20, 기준 9adad6c003c87f64fe4b8ae98dfdc5471839e2da. 활성 브랜치 xtypes-redesign-r2-1-impl-wire에서만 변경했다. 표준 기준 DDS-XTypes 1.3 및 기존 승인 계약 유지. 1.4 ptc 문서는 참고 자료이며 이번 변경에서 승인 기준을 교체하지 않았다.

## 실제 커밋

| DCR | 배치 | commit | 변경 영역 |
|---|---|---|---|
| 588 | B05 | 1d018c068e4c8a6d18be7b6e419db86ec2289e0c | allocator peak 및 scalar clear |
| 589 | B07/B08 | 646518f2acee2933425ab1b213512e031ce36f9f | external owner, writer annotation 처리 |
| 590 | B06/B08/B09 | 2136d8684de819bcc50ef6ec3fefbd89013e94f8 | native 변환 계획·실행 |
| 591 | B10 | 0d1fcb7bc963fd6c3ed9c40161858662236d68f5 | equals/clear/type/Binary128 |
| 592 | B10 | 2c07de2e460f28cb1a98c239fd426b58c15f2174 | sequence clear·map·union·bit |
| 593 | B08/B09 | 15b01b38d88f6f83d606beafaa1951799aafec66 | enum domain 및 선언 기본값 |

## 배치별 판정 (소스 단계)

| 배치 | 이번 구현 | 남은 완료 조건 | 상태 |
|---|---|---|---|
| B05 | 기존 DCR-586 tombstone/ID 하한 유지. 동시 예약 포함 owner 요청량 peak 장부 및 단일 구조체 scalar/text clear의 지역 후보 구현. | 전체 stage 변경분 journal, generation-slot free chain, 전체 allocator peak coverage 및 enum 인덱스 감사 잔여. | PARTIAL |
| B06 | 양쪽 native Bitset의 선언 extent·위치·폭·holder·이름 검증 및 DAT 논리 필드 복사. DCR-587 Annex B holder 검증 유지. | XCDR1/2 샘플 전송 계약은 표준 1.3 §7.4에서 확인되지 않아 WirePlan Unsupported 유지. TypeObject 전체 discovery 연계는 B11~16. | PARTIAL |
| B07 | native owning compound external structure/union/array/sequence/map value의 wire plan 허용. static owning value descriptor 및 native non-key 대응 지원. | 원격 external, external map key, canonical key, 포인터 PSM ABI 및 재귀 external 전체 수명 증명 잔여. | PARTIAL |
| B08 | DCR-589/590/593 writer 원 선언 검증과 reader 정책 분리. UTF 안전 trim, bounded sequence의 DISCARD/USE_DEFAULT/TRIM, text sequence/array element, union scalar branch, enum domain과 선언 기본값. | Map value USE_DEFAULT 길이 위반, enum collection USE_DEFAULT, 일반 복합 owner 복구, union discriminator 진화 및 정책 전체 검증 잔여. | PARTIAL |
| B09 | DCR-590/593 깊이 제한 다단계 구조체, reader-only 초기화, primitive/text 및 structure element collection, scalar union 동일 label partition, 같은 폭 enum/bitmask. primitive root 기존 block clone 생략. | 다른 union label/default partition, compound union branch, 재귀 타입의 순환 plan, 복합 collection 일반화, key/MU 및 writer scratch owner peak 잔여. 기존 strong/delimited 판정 유지. | PARTIAL |
| B10 | DCR-591/592 독립 arena 깊은 비교, 양 PSM clear/equals, Traditional get_type, Binary128 scalar/bulk, map ordinal 및 명시 삽입, ReserveZero union, bitmask/bitset 로컬 접근, sequence 제거. | PSM 표준 promotion/long double ABI, 문자열 indexed 편집, map ID 수명 전체 규범 검토, SeparateDiscriminator numeric ID, 미활성 branch 자동 선택, descriptor/compound API 전체 및 loan clone 비용 잔여. | PARTIAL |

## 함수 단위 근거 및 변경된 설계 계약

- B05: `SampleStorageByteBudget::reserve`에서 동일 계정의 예약 요청량 peak를 단조 증가시킨다. `NativeData::storage_usage`는 순간 요청량과 peak를 분리한다. 실제 heap/RSS 및 별도 allocator 실측으로 해석하지 않는다. `NativeData::clear_instance`의 단일 구조체 비-enum leaf는 지역 슬롯 후보만 만들고 기본값 조회/할당 성공 후 revision과 값을 발행한다. 일반 Edit stage의 전체 복제는 유지한다.
- B06: `NativeConversionPlan::make/compound_step`의 root Bitset 전용 native 경로는 writer_encoding이 없을 때 NativeSchema에서 확인한 동일 전체 논리 배치만 허용한다. `execute_step`은 DAT bitfield 읽기/쓰기를 호출한다. Annex B TypeObject holder 정보에서 sample 정렬/폭을 도출하지 않는다. `DynamicCodec.cpp`의 Bitset WirePlan Unsupported 유지. OMG DDS-XTypes 1.3 §7.4 및 Annex B, https://www.omg.org/spec/DDS-XTypes/1.3/PDF 참조.
- B07: `WirePlan` native graph compile에서 external storage 판정을 포인터가 아닌 owning slot/tree로 처리한다. `WireAssignability::final_structure/extensible_structure/union_partitions`에서는 native non-key 관계의 external 제한을 완화했다. `StructureTypeSupportConversion::map_field/select_child`는 exact owning descriptor의 external 값을 전달한다. remote schema, key holder 및 raw pointer 처리 계약은 변경하지 않았다. §7.3.1.2.1.4 근거.
- B08: `NativeConversionPlan::leaf_step`, `apply_reader_policy`, `execute_step`, `copy_collection`, `copy_union`에서 reader의 선언 위반만 처리한다. 예산/할당/잘못된 writer 데이터를 복구하지 않는다. `DynamicTypeSupport::ReceivePlan::decode_exact`는 기존 writer exact decode 후 reader 변환 경계 유지. `StagedWrite::clear_member_value`에서 enum 선언 기본값 선택은 PSM clear의 최초 literal 규칙과 구분한다. alias 및 member default의 기존 NativeData 경로 재사용.
- B09: `NativeConversionPlan::structure_steps/compound_step`은 bounded depth 및 대응 layout 주소마다 하위 계획을 구성한다. `NativeConversion::execute`는 하나의 Edit stage를 시작하고 `execute_step` 전체 성공 후 commit_checked 1회 호출한다. primitive root replacement count를 기존 후보 생성 경로에 전달한다. 배열 차원, union label/default partition 및 map key의 증명 조건 유지. 일반 recursive schema의 순환 그래프를 유한 계획으로 해소하는 구현은 미완료.
- B10: `NativeData::equal_payload`는 별도 arena일 때 `ResolvedTypeComparison`으로 선언 동등성을 먼저 확인하며 숫자 NodeId의 동일성을 가정하지 않는다. 같은 타입의 native 값 순회 사용. 양 PSM은 `BindingDataReference::equals/clear`를 호출한다. DDS-XTypes 1.3 §7.5.2.11.3에 따라 `TypedBlock::erase_element` 및 `NativeData::clear_candidate`에서 가변 sequence 원소를 제거하고 나머지를 이동한다. array clear는 기본값 복원. native Bitmask ID는 bit position, Bitset의 위치 ID는 로컬 preview, map ID는 현재 insertion ordinal로 구조 변경 후 재조회해야 한다. `UnionIdPolicy::ReserveZero`만 discriminator ID 0을 사용하며 SeparateDiscriminator 정책 유지. Binary128은 canonical bit 저장 preview이며 host long double ABI 보장 없음.

## 검증 및 다음 작업

- GitHub 각 commit은 비강제 expected HEAD 갱신 후 head와 변경 파일 본문을 재조회하였다. 위 커밋의 내용을 원격에서 확인했다.
- 기존 fixture 보완 및 추가: native_data_test, native_binding_data_reference_test, native_final_aggregate_codec_test, 양 PSM data consumer. 컴파일·링크·시험은 실행하지 않았다.
- 소스 정적 검토에 따른 판정으로 빌드 성공이나 시험 성공을 주장하지 않는다. 모든 B05~B10은 PARTIAL. 독립 AR 판정 P0 5/P1 13/P2 12/P3 2 PENDING. 008 PARTIAL/009b HOLD/제품 NO-GO.
- 다음은 B05 일반 stage journal/ID registry, B06 Bitset 규범 근거 및 Core 계약, B07 외부 수명, B08/B09 전 범위 정책·변환, B10 PSM 격차의 잔여 구현. B11~B27 기존 계획 OPEN. B28~B33 HOLD. B27 구현 완료 전 configure/build/compile/link/install/test/CI/benchmark 금지. 성능 NOT MEASURED. main, DynamicType, pinned dds-cdr 변경 없음.
