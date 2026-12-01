# SmartDDS XTypes (`dds-xtypes`)

OMG DDS-XTypes 1.3 (formal/2020-02-04) 표준을 준수하는 C++17 헤더 전용(Header-only) 구현체입니다.

## 구현 현황

- **1단계 (Core & XCDR2):** DynamicType / DynamicData (Struct, Union, Sequence, Array, Map), XCDR2 (Little/Big Endian, `PLAIN_CDR2`, `DELIMITED_CDR`, `PL_CDR2`), RFC 1321 MD5 (`NameHash`, `@hashid`, `EquivalenceHash`), Annex B `MinimalTypeObject` 직렬화
- **2단계 (Discovery & Interoperability):** Clause 7.6.8 `KeyHash`, `TypeRegistry`(의존성 수집 및 원격 `DynamicType` 재구성), `DataRepresentationQosPolicy` / `EndpointMatcher`, Built-in `TypeLookupService`(`getTypes`, `getTypeDependencies`)
- **3단계 (Parsers & Built-in Types):** Annex E Built-in Types (`DDS::String`, `DDS::KeyedString`, `DDS::Bytes`, `DDS::KeyedBytes`), Clause 7.3.2 XML Type Representation 파서, Clause 7.3.1 OMG IDL 4.2 파서, `create_type_w_document` / `create_type_w_uri` (`file://`) 로더
- **4단계 (Wire Interoperability & Hardening):** `PL_CDR2` Length Code `LC 0..7` 전체 지원 (`LC 0..3` 축약 + `LC 5..7` `NEXTINT` 재사용), `WireContext`(RTPS vs XTypes VM) 구분, `max_size` 버퍼 오버플로 방어, XCDR1 호환 레이어(`PLAIN_CDR` 8B 정렬 + 표준 `PL_CDR` 패딩 규칙)

## 디렉터리 구조

```text
.
├── .github/workflows/ci.yml
├── .gitignore
├── CMakeLists.txt
├── README.md
├── include/smartdds/xtypes/
│   ├── XTypesCommon.hpp         # Annex B/C TypeKind, Flags, RTPS Encapsulation IDs
│   ├── Md5Hash.hpp              # RFC 1321 MD5, NameHash(4B), @hashid, EquivalenceHash(14B)
│   ├── Descriptors.hpp          # TypeDescriptor, MemberDescriptor, Annotation/Verbatim Descriptors
│   ├── DynamicType.hpp          # DynamicType, DynamicTypeMember, DynamicTypeBuilder & Factory
│   ├── DynamicData.hpp          # Struct, Union, Sequence, Array, Map DynamicData & Factory
│   ├── Xcdr1Serializer.hpp      # Clause 7.4.1 XCDR1 (PLAIN_CDR 8B align, PL_CDR + PID_EXTENDED)
│   ├── Xcdr2Serializer.hpp      # Clause 7.4.2 XCDR2 (LC 0..7, WireContext, max_size guard)
│   ├── TypeObject.hpp           # Annex B TypeIdentifier, MinimalTypeObject, TypeInformation Codec
│   ├── TypeRegistry.hpp         # 로컬/원격 타입 캐시, 의존성 그래프, DynamicType 재구성
│   ├── TypeAssignability.hpp    # Clause 7.2.4 TypeAssignability & Consistency QoS
│   ├── KeyHash.hpp              # Clause 7.6.8 KeyHash (PID_KEY_HASH)
│   ├── DiscoveryTypes.hpp       # DataRepresentationQos, Built-in Topic Data, EndpointMatcher
│   ├── TypeLookupService.hpp    # Clause 7.6.3.3 Built-in TypeLookup Server/Client & XCDR2 Codec
│   ├── DynamicTypeSupport.hpp   # Clause 7.6.6 DomainParticipant 등록 브릿지
│   ├── BuiltinTypes.hpp         # Clause 7.6.5 & Annex E Built-in Types
│   ├── XmlTypeParser.hpp        # Clause 7.3.2 & Annex A XML Type Representation 파서
│   ├── IdlTypeParser.hpp        # Clause 7.3.1 OMG IDL 4.2 + XTypes 어노테이션 파서
│   └── TypeDocumentLoader.hpp   # Annex C create_type_w_document / create_type_w_uri 로더
├── examples/
│   └── example_schema_evolution.cpp
└── tests/
    ├── test_step1_xtypes.cpp
    ├── test_step2_discovery_typelookup.cpp
    ├── test_step3_parsers_builtins.cpp
    └── test_step4_xcdr_interop.cpp
```

## 빌드 및 테스트

```bash
cmake -B build -DCMAKE_CXX_FLAGS="-Wall -Wextra -Werror"
cmake --build build
ctest --test-dir build --output-on-failure
```
