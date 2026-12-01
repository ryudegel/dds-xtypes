# SmartDDS XTypes (`dds-xtypes` v1.0.0)

OMG DDS-XTypes 1.3 (formal/2020-02-04) 표준을 준수하는 외부 의존성 없는(Zero-dependency) C++17 헤더 전용 구현체입니다.

## 구현 완료 범위 (1~7단계 전체 스택)

- **1단계 (Core & XCDR2):** DynamicType / DynamicData (Struct, Union, Sequence, Array, Map), XCDR2 (Little/Big Endian, `PLAIN_CDR2`, `DELIMITED_CDR`, `PL_CDR2`), RFC 1321 MD5 (`NameHash`, `@hashid`, `EquivalenceHash`), Annex B `MinimalTypeObject` 직렬화
- **2단계 (Discovery & Interoperability):** Clause 7.6.8 `KeyHash`, `TypeRegistry`(의존성 수집 및 원격 `DynamicType` 재구성), `DataRepresentationQosPolicy` / `EndpointMatcher`, Built-in `TypeLookupService`(`getTypes`, `getTypeDependencies`)
- **3단계 (Parsers & Built-in Types):** Annex E Built-in Types (`DDS::String`, `DDS::KeyedString`, `DDS::Bytes`, `DDS::KeyedBytes`), Clause 7.3.2 XML Type Representation 파서, Clause 7.3.1 OMG IDL 4.2 파서, `create_type_w_document` / `create_type_w_uri` (`file://`) 로더
- **4단계 (Wire Interoperability & Hardening):** `PL_CDR2` Length Code `LC 0..7` 전체 지원 (`LC 0..3` 축약 + `LC 5..7` `NEXTINT` 재사용), `WireContext`(RTPS vs XTypes VM) 구분, `max_size` 버퍼 오버플로 방어, XCDR1 호환 레이어(`PLAIN_CDR` 8B 정렬 + 표준 `PL_CDR` 패딩 규칙)
- **5단계 (CompleteTypeObject & Recursive SCC):** Clause 7.3.4.3 `CompleteTypeObject` XCDR2 직렬화/역직렬화 및 완전한 이름 복원, Clause 7.3.4.8~7.3.4.9 Kosaraju 알고리즘 기반 순환 참조(`TI_STRONGLY_CONNECTED_COMPONENT`) `TypeIdentifier` 산출, `TypeLookupService`의 `EK_COMPLETE`·`complete_to_minimal`·Whole-SCC 원자적 조회 지원, CI `actions/checkout@v5` 업그레이드
- **6단계 (SmartDDS Integration Layer):** Clause 7.6.6 `TypeSupport` / `FooTypeSupport<Foo>` 정적↔동적 샘플 변환 어댑터, `DynamicDataWriter` / `DynamicDataReader` (XCDR1/XCDR2/XML 자동 디스패치, `KeyHash` 기반 `InstanceHandle_t`, `register_instance`/`write`/`dispose`/`read`/`take`), `IWireTransport` 및 `InMemoryTopicBus`
- **7단계 (XML/JSON Data Representation & IDL Generator):** Clause 7.4.4 XML Data Representation (`Valid` / `Well-formed` 및 RTPS `{0x00, 0x04}` 인캡슐레이션), JSON 직렬화/역직렬화(`JsonDataSerializer`), `DynamicType` → OMG IDL 4.2 역생성기(`IdlGenerator`)

## 빌드 및 테스트

```bash
cmake -B build -DCMAKE_CXX_FLAGS="-Wall -Wextra -Werror"
cmake --build build
ctest --test-dir build --output-on-failure
```
