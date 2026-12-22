# B05~B10 추가 구현 및 종료 조건 검토

2026-12-22 · xtypes-redesign-r2-1-impl-wire · 직전 HEAD 4a62fa5e1d5b88fa6d8cad6c530f7b13072c4349

| DCR | 소스 커밋 | 배치 | 실제 변경 | 검토 항목 |
|---|---|---|---|---|
| 597 | [d67d429b](https://github.com/ryudegel/dds-xtypes/commit/d67d429beb4df4848e8e5d26a34a72e29ad365dc) | B05 | 구조체 Edit에서 변경 slot만 저장하고 구조 변경 시 격리 후보로 전환 | 동일 slot 재쓰기, abort, 승격 실패 원자성 |
| 598 | [ff4df602](https://github.com/ryudegel/dds-xtypes/commit/ff4df602978fe20223732c710f6ade70f0c903f7) | B06/B07/B09 | Bitset schema 거절 일치, native external 재귀 및 Union label/default 경로 계획 | 원격 증거, 재귀 깊이 및 양방향 분기 대응 |
| 599 | [8da49eac](https://github.com/ryudegel/dds-xtypes/commit/8da49eac77fd45b5e90fadcc678d0f65ae2b7761) | B10 | 활성 대여 값 직접 비교, 문자열 단위 편집, Union descriptor | 상대 깊이, UTF 유효성 및 대여 권한 |
| 600 | [2be8da89](https://github.com/ryudegel/dds-xtypes/commit/2be8da89bea9247cd297024d1beb5a704144eced) | B08/B09 | 중첩 구성 실패 전파, Map TRIM, enum discriminator default | 원소 순서, 실패 분류, fallback 분기 검증 |
| 601 | [08892e02](https://github.com/ryudegel/dds-xtypes/commit/08892e02e5c553a4aa0b0ac7dca5847905242d0f) | B10 | 양 PSM 스칼라 승격, sequence/string append, 비활성 스칼라 분기 선택 | 범위, Binary128, default label 탐색 예산 |
| 602 | [ab7adc7a](https://github.com/ryudegel/dds-xtypes/commit/ab7adc7a75a184f8154ac3e646082285fb7de3f8) | B05 | 고정 스칼라 검증에 TypeArena enum 정렬 인덱스 사용 | alias 해소, 선언 default와 분리 |
| 603 | [a555d672](https://github.com/ryudegel/dds-xtypes/commit/a555d672e93924aca3b643625b6aa10e7cda1712) | B07 | native 소유 external key projection 및 collection key 증거 처리 | inline과 external의 동일 canonical 4바이트 |
| 604 | [8dcd8e6c](https://github.com/ryudegel/dds-xtypes/commit/8dcd8e6cd4cffa9237e6d858637b321c8605151a) | B05 | 기존 자식 및 활성 Union slot과 검증한 WriteIntent에 journal 적용, 키 fixture int64 holder 정정 | 단일 발행, optional 생성 시 승격 |
| 605 | [fe1dfa92](https://github.com/ryudegel/dds-xtypes/commit/fe1dfa927e5a83276e744b1fa858b0ec54cee68d) | B10 | SeparateDiscriminator에 지역 선택자 제공 | 메타데이터와 wire ID 불변 |
| 606 | [8493502c](https://github.com/ryudegel/dds-xtypes/commit/8493502cf44b63a7a0c7c5e3b86cc207b8e3e03b) | B10 | 없는 Map 키의 소유 예약과 일회성 scalar 삽입 | 대여 회수, revision, 키 중복 및 quota |

파일 경로와 부모 커밋은 [설계 변경 원장](DESIGN_CHANGE_REGISTER_R23.tsv)에 기록했다. 이전 [DCR-594~596 보고서](B05_B10_IMPLEMENTATION_20261222.ko.md)의 미해결 항목 중 아래 범위만 갱신한다.

## DCR-607~609 후속

- [DCR-607](https://github.com/ryudegel/dds-xtypes/commit/e6310fb908d333b4ec65104f4b937f225abdfa7d) B08/B09. reader enum default와 writer 전용 literal이 실제로 선택하는 분기만 비교한다. WireAssignability::compare_branch는 중첩 depth와 원래 XCDR 표현을 유지한다. APPENDABLE 구조체의 XCDR2 분기 사례를 추가했다.
- [DCR-608](https://github.com/ryudegel/dds-xtypes/commit/5e4dc71ce41b1c8f84c453c8986a0399514e1472) B05/B09. ReceivePlan::decode_exact에서 writer scratch의 실제 allocator 요청은 자체 한도와 reader 총한도를 모두 적용한다. 기존 reader 값과 staged candidate, writer scratch 합계가 reader 한도를 초과하면 LimitExceeded로 실패한다. 기존과 같은 한도로 성공하던 호출이 실패할 수 있다. malformed 수신 후 원래 사용량 복원과 peak 기록을 검사하는 fixture를 추가했다.
- DCR-609 B06. 사용자 결정에 따라 XTypes 1.3 기준 유지, XCDR1/2 Bitset 샘플 미지원, B06 HOLD. 원장의 commit_ref는 결정 당시 코드 HEAD다.

## 2026-12-23 · DCR-619~620

- [DCR-619](https://github.com/ryudegel/dds-xtypes/commit/2317205a9aa45c0bc62c9929374784841ca36e64) B10. Traditional과 Modern의 스칼라 및 vector에 long double 수치 변환을 추가했다. IEC 559 이진 표현이고 유효숫자가 113비트 이하인 환경에서 정확히 표현할 수 있는 값만 처리한다. NaN payload와 손실 가능 값은 Binary128 원형 접근자가 필요하다. long double 메모리 배치를 CDR 바이트로 사용하지 않는다.
- [DCR-620](https://github.com/ryudegel/dds-xtypes/commit/79c575f9fc1080b01e4508afa750503799d75d7a) B05/B08. StagedWrite::journal_default에서 optional 스칼라의 부재·생성과 필수 스칼라 기본값을 slot 단위로 보존한다. 없는 필드의 Existing 쓰기 요청은 거절한다. 구조 변경 시 기존 materialize 경로를 유지한다.
- 원격 본문과 커밋만 확인했다. B05, B07~B10 PARTIAL, B06 HOLD. 임의 구조 편집의 전체 복제, 원격 external 증거, 복합 key와 MU 조합, 암묵적 원소 설명자 및 플랫폼별 Float128 검증이 남았다. 이전 절의 항목은 각 DCR 시점의 이력이다.

## 2026-12-23 추가 변경 · DCR-617~618

- [DCR-617](https://github.com/ryudegel/dds-xtypes/commit/eb1be4746a09029a09cb276334481322b3c714ec) B07. StructureTypeSupportConversion::map_field에서 1차원 고정 배열의 길이와 원소 종류를 대조한다. read_field와 write_field는 외부 배열의 부재와 존재를 각각 반영한다. 다차원 배열을 1차원으로 추정하지 않는다.
- [DCR-618](https://github.com/ryudegel/dds-xtypes/commit/d32512072ee164d437371e03e1bf2ea4c92ff600) B10. BindingDataReference::describe_element에서 실제 Array, Sequence, Map 원소의 선언 TypeRef 및 현재 순번을 찾는다. Traditional get_descriptor는 표본 ID와 순번을 구분한다. Modern member_type은 런타임 ID를 보존하며 이 값을 선언 삽입이나 수정에 쓰지 못하게 한다. 별도 판별자 ID도 데이터 접근 범위에 한정한다.
- 잔여 범위는 B05 임의 구조 변경의 복제, B07 원격 external 증거 및 지원 범위 밖 정적 형식, B08/B09 복합 키와 MU 및 기본값 조합, B10 암묵적 원소 타입과 long double ABI다. B06은 사용자 결정대로 HOLD다. 시험과 빌드는 실행하지 않았다.

## 2026-12-23 후속 검토 · DCR-610~616

| DCR | 커밋 | 배치 | 변경 | 적용 조건 |
|---|---|---|---|---|
| 610 | [d795e0ca](https://github.com/ryudegel/dds-xtypes/commit/d795e0ca666754d5d412ce5539e48298b1d9b108) | B07 | 정적 FINAL의 StaticExternal로 스칼라, 하위 구조체와 고정 배열을 보유 | optional은 기존 XCDR2 presence 사용 |
| 611 | [6c1dc737](https://github.com/ryudegel/dds-xtypes/commit/6c1dc73729bdeaf5c9912c987baa321ad2866b49) | B07 | StructureTypeSupportConversion에서 외부 스칼라와 하위 구조체 양방향 전달 | 원시 포인터 ABI 미도입 |
| 612 | [e6b203eb](https://github.com/ryudegel/dds-xtypes/commit/e6b203ebfc8e1b396588157bd01cde789576f75e) | B10 | Map MemberId와 물리적 삽입 순번 분리 | 삭제된 ID는 재사용하지 않음 |
| 613 | [2793e2ba](https://github.com/ryudegel/dds-xtypes/commit/2793e2ba7149f5d3bc448a2cda2973991ab1cef1) | B09 | 중첩 구조체의 data 및 key holder 판정 후 변환 | 재귀 키 경로는 거절 |
| 614 | [c15721fe](https://github.com/ryudegel/dds-xtypes/commit/c15721fed0ce5c78d5efa72d7bec6e77994ff713) | B10 | Map 예약, Sequence append 및 비활성 Union 분기에 복합 값 복사 | 성공 시 한 번만 revision 증가 |
| 615 | [e04fa761](https://github.com/ryudegel/dds-xtypes/commit/e04fa76139449f23715939ad952a8dedab58a882) | B05/B09 | 전체 그래프 변환 시 기존 컬렉션 복제 생략 | non_serialized 존재 시 기존 후보 복제 유지 |
| 616 | [48706a4d](https://github.com/ryudegel/dds-xtypes/commit/48706a4d5e9a57f4b91ec143197319bb7afc2ab6) | B08/B09 | 수신 Map의 문자열 키 길이 실패를 Map 단위로 전파 | 일반 복사에서는 기존 정적 길이 증명 유지 |

- **B05**. 전체 변환 시 NativeData::reserve_root_release로 해제 작업을 사전 차감한다. 작은 필드 편집은 기존 변경분 journal을 사용한다. 임의의 구조 변경은 여전히 전체 후보를 복제할 수 있다.
- **B06**. 사용자 결정으로 HOLD 유지. XTypes 1.3 Bitset 샘플 전송은 Unsupported다.
- **B07**. StaticExternal의 비어 있는 필수 값은 값 초기화로 처리하고 optional은 부재로 처리한다. 보유 객체는 불변으로 공유한다. 정적 FINAL 고정 배열은 코덱에서 처리하며 구조체 변환 브리지는 스칼라와 하위 구조체에 적용한다. 원격 증거와 변환 브리지의 배열 경로는 추가 검토가 필요하다.
- **B08**. [XTypes 1.3 Table 17](https://www.omg.org/spec/DDS-XTypes/1.3/PDF)의 키 구성 실패 규칙을 적용한다. reader 키 길이 초과는 Map 전체의 구성 실패다. 상위 USE_DEFAULT만 Map을 기본값으로 복구할 수 있다. 키 하나를 자르거나 대체하지 않는다. 손상된 writer 데이터와 리소스 오류는 복구하지 않는다.
- **B09**. 중첩 구조체는 선언 키가 없고 상위 필드가 키일 때 모든 하위 멤버의 무손실 변환을 요구한다. 재귀 키, 복합 key holder 및 MU 조합은 추가 검토 대상이다.
- **B10**. 한 저장소에서 Map ID를 단조 증가시키고 기존 항목을 이진 탐색한다. 삽입 예약은 일회용이다. 복합 값 생성은 동일 선언 snapshot을 요구한다. collection descriptor와 long double ABI는 추가 검토 대상이다.

원장에 부모 커밋과 실제 변경 파일을 기록했다. B05 및 B07~B10은 PARTIAL이고 B06은 HOLD다. 원격 소스와 커밋 조회만으로 시험 통과를 판정하지 않는다.

## DCR-609 시점 종료 조건별 판정 (이력)

- **B05 PARTIAL**. NativeData::begin_stage는 Structure/Union Edit에서 빈 journal로 시작한다. StagedWrite::write_slot과 apply는 같은 slot을 덮어쓰며 publish_edits는 모든 대상의 shape를 확인한 뒤 이동한다. materialize는 구조 변경 전 복제 성공 후 편집분을 이전한다. Decode 후보는 격리를 유지한다. FixedScalarStorage::prepare_resolved는 arena enum 인덱스를 사용한다. 물리적 압축과 단조 ID 방식은 유지한다. 구조 변경과 collection 전반의 복제 비용, 반복 삭제와 대여 중 회수 및 peak 상한은 잔여다.
- **B06 HOLD**. DynamicCodec의 native와 schema 경로 모두 Bitset sample을 Unsupported로 처리한다. [OMG DDSXTY15-5](https://issues.omg.org/issues/spec/DDS-XTypes/1.3b1?view=OPEN)의 표현·할당 규칙 공백을 고려했다. BitsetLayout의 메모리 배치와 Annex B의 메타데이터만으로 상호운용을 보증할 수 없다. XCDR1/2에 적용할 승인 규칙 또는 별도 명시적 확장 프로필이 필요하다. holder, 정렬, endian, padding, 상속과 미사용 비트, schema 증거 및 assignability를 정한 후 동일 Core 경로에 codec/size/maximum과 대조 벡터가 필요하다.
- **B07 PARTIAL**. NativeData가 소유하는 값에서만 WireAssignability의 external 제한을 완화했다. CanonicalKeyProjection::append_structure에서 external 저장 위치는 생략하고 optional 등 기존 제한을 유지한다. 키 해시 알고리즘은 동일하다. 외부 포인터 수명·원격 증거와 static optional 조합은 보류한다.
- **B08 PARTIAL**. NativeConversion의 ConstructionFailure를 통해 reader 도메인·길이 위반만 상위 USE_DEFAULT 복구 대상으로 전달한다. Map TRIM은 입력 순서를 보존한다. writer malformed, 예산, 키 오류는 복구하지 않는다. 독립 판정이 불가능한 discriminator 대체 분기와 모든 선언 기본값 조합을 추가 확인해야 한다.
- **B09 PARTIAL**. ancestor_distance와 실행 frame으로 재귀 구조체 쌍을 참조한다. plan 깊이와 실행 깊이는 제한한다. Union의 명시 label과 default 경로를 나누고 writer의 실제 분기를 유지한다. key가 있는 일부 중첩 타입, 일반 Map key 변환, 동시 peak 실측 및 MU 조합은 잔여다.
- **B10 PARTIAL**. BindingDataReference에서 대여 값 직접 비교, 문자열 단위 편집, scalar promotion과 분기 선택을 구현했다. 별도 판별자는 0xfffffffe를 로컬 접근에만 쓰며 선언 ID는 비워 둔다. Map에서 이름으로 없는 키를 조회하면 쓰기 가능하고 예약 한도가 있는 경우에만 키를 소유한다. 삽입 후에는 다시 조회해야 한다. 기존 ordinal의 구조 변경 후 수명, 복합 값 예약·분기 생성, collection descriptor 및 long double ABI는 별도 검토가 필요하다.

## 검증 경계

소스 변경은 expected HEAD 비강제 갱신 후 원격 파일을 재조회했다. 신규 fixture는 미실행이다. B27 이전 configure/build/compile/link/install/test/CI/benchmark 금지. 성능 NOT MEASURED. main, DynamicType, pinned dds-cdr와 canonical 형식 유지. AR-008 PARTIAL, 009b HOLD, NO-GO, 기존 독립 32건 PENDING.
