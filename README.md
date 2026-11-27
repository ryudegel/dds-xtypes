# SmartDDS XTypes (`dds-xtypes`)

OMG DDS-XTypes 1.3 (formal/2020-02-04) 표준을 준수하는 C++17 헤더 전용(Header-only) 구현체입니다.

## 구현 현황

- **1단계 (Core & XCDR2):** DynamicType / DynamicData (Struct, Union, Sequence, Array, Map), XCDR2 (Little/Big Endian, `PLAIN_CDR2`, `DELIMITED_CDR`, `PL_CDR2`), RFC 1321 MD5 (`NameHash`, `@hashid`, `EquivalenceHash`), Annex B `MinimalTypeObject` 직렬화
- **2단계 (Discovery & Interoperability):** Clause 7.6.8 `KeyHash`, `TypeRegistry`(의존성 수집 및 원격 `DynamicType` 재구성), `DataRepresentationQosPolicy` / `EndpointMatcher`, Built-in `TypeLookupService`(`getTypes`, `getTypeDependencies`)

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
│   ├── Xcdr2Serializer.hpp      # XCDR2 (PLAIN_CDR2, DELIMITED_CDR, PL_CDR2, LE/BE)
│   ├── TypeObject.hpp           # Annex B TypeIdentifier, MinimalTypeObject, TypeInformation Codec
│   ├── TypeRegistry.hpp         # 로컬/원격 타입 캐시, 의존성 그래프, DynamicType 재구성
│   ├── TypeAssignability.hpp    # Clause 7.2.4 TypeAssignability & Consistency QoS
│   ├── KeyHash.hpp              # Clause 7.6.8 KeyHash (PID_KEY_HASH)
│   ├── DiscoveryTypes.hpp       # DataRepresentationQos, Built-in Topic Data, EndpointMatcher
│   ├── TypeLookupService.hpp    # Clause 7.6.3.3 Built-in TypeLookup Server/Client & XCDR2 Codec
│   └── DynamicTypeSupport.hpp   # Clause 7.6.6 DomainParticipant 등록 브릿지
├── examples/
│   └── example_schema_evolution.cpp
└── tests/
    ├── test_step1_xtypes.cpp
    └── test_step2_discovery_typelookup.cpp
```

## 빌드 및 테스트

```bash
cmake -B build -DCMAKE_CXX_FLAGS="-Wall -Wextra -Werror"
cmake --build build
ctest --test-dir build --output-on-failure
```
