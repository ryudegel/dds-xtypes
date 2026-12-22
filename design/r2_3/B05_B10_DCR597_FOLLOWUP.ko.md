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

## 종료 조건별 판정

- **B05 PARTIAL**. NativeData::begin_stage는 Structure/Union Edit에서 빈 journal로 시작한다. StagedWrite::write_slot과 apply는 같은 slot을 덮어쓰며 publish_edits는 모든 대상의 shape를 확인한 뒤 이동한다. materialize는 구조 변경 전 복제 성공 후 편집분을 이전한다. Decode 후보는 격리를 유지한다. FixedScalarStorage::prepare_resolved는 arena enum 인덱스를 사용한다. 물리적 압축과 단조 ID 방식은 유지한다. 구조 변경과 collection 전반의 복제 비용, 반복 삭제와 대여 중 회수 및 peak 상한은 잔여다.
- **B06 HOLD**. DynamicCodec의 native와 schema 경로 모두 Bitset sample을 Unsupported로 처리한다. [OMG DDSXTY15-5](https://issues.omg.org/issues/spec/DDS-XTypes/1.3b1?view=OPEN)의 표현·할당 규칙 공백을 고려했다. BitsetLayout의 메모리 배치와 Annex B의 메타데이터만으로 상호운용을 보증할 수 없다. XCDR1/2에 적용할 승인 규칙 또는 별도 명시적 확장 프로필이 필요하다. holder, 정렬, endian, padding, 상속과 미사용 비트, schema 증거 및 assignability를 정한 후 동일 Core 경로에 codec/size/maximum과 대조 벡터가 필요하다.
- **B07 PARTIAL**. NativeData가 소유하는 값에서만 WireAssignability의 external 제한을 완화했다. CanonicalKeyProjection::append_structure에서 external 저장 위치는 생략하고 optional 등 기존 제한을 유지한다. 키 해시 알고리즘은 동일하다. 외부 포인터 수명·원격 증거와 static optional 조합은 보류한다.
- **B08 PARTIAL**. NativeConversion의 ConstructionFailure를 통해 reader 도메인·길이 위반만 상위 USE_DEFAULT 복구 대상으로 전달한다. Map TRIM은 입력 순서를 보존한다. writer malformed, 예산, 키 오류는 복구하지 않는다. 독립 판정이 불가능한 discriminator 대체 분기와 모든 선언 기본값 조합을 추가 확인해야 한다.
- **B09 PARTIAL**. ancestor_distance와 실행 frame으로 재귀 구조체 쌍을 참조한다. plan 깊이와 실행 깊이는 제한한다. Union의 명시 label과 default 경로를 나누고 writer의 실제 분기를 유지한다. key가 있는 일부 중첩 타입, 일반 Map key 변환, 동시 peak 실측 및 MU 조합은 잔여다.
- **B10 PARTIAL**. BindingDataReference에서 대여 값 직접 비교, 문자열 단위 편집, scalar promotion과 분기 선택을 구현했다. 별도 판별자는 0xfffffffe를 로컬 접근에만 쓰며 선언 ID는 비워 둔다. Map에서 이름으로 없는 키를 조회하면 쓰기 가능하고 예약 한도가 있는 경우에만 키를 소유한다. 삽입 후에는 다시 조회해야 한다. 기존 ordinal의 구조 변경 후 수명, 복합 값 예약·분기 생성, collection descriptor 및 long double ABI는 별도 검토가 필요하다.

## 검증 경계

소스 변경은 expected HEAD 비강제 갱신 후 원격 파일을 재조회했다. 신규 fixture는 미실행이다. B27 이전 configure/build/compile/link/install/test/CI/benchmark 금지. 성능 NOT MEASURED. main, DynamicType, pinned dds-cdr와 canonical 형식 유지. AR-008 PARTIAL, 009b HOLD, NO-GO, 기존 독립 32건 PENDING.
