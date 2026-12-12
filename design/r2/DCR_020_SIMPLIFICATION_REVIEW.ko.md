# DCR-020 — 상위 모듈 단순화 및 유지보수성 독립 리뷰 요구사항

## 1. 사용자 요청 및 범위
41개 논리 책임과 41개 물리 타깃 후보는 XTypes 규모에 비해 관리 비용이 높을 수 있다. 모듈화 자체를 목표로 하지 않는다. 기존 코드 최대 재사용, 최소한의 추상화, 간단한 구조, 높은 응집도, 성능 및 표준 준수를 동시에 검토할 것. 독립 리뷰에서 단순화 대안을 반드시 평가한다. **현재 계약과 제품 코드는 변경하지 않으며 아래 구조는 검토 후보일 뿐이다.** 12라는 숫자도 강제 목표가 아니다.

## 2. 타 벤더 비교 — 실제 소스 트리 조사
- Fast DDS [54feba3](https://github.com/eProsima/Fast-DDS/tree/54feba3eb3e9d80f25469a64a5ac2bff8d0a944b): include/fastdds/dds/xtypes 26개, src/cpp/fastdds/xtypes 69개, 합계 95개 C/C++/IDL 파일 (그 중 IDL parser 30개); src/cpp/fastdds/builtin/type_lookup_service 16개 별도. [XTypes 내부](https://github.com/eProsima/Fast-DDS/tree/54feba3eb3e9d80f25469a64a5ac2bff8d0a944b/src/cpp/fastdds/xtypes), [TypeLookup](https://github.com/eProsima/Fast-DDS/tree/54feba3eb3e9d80f25469a64a5ac2bff8d0a944b/src/cpp/fastdds/builtin/type_lookup_service). dynamic_types, type_representation, serializers 등 기능 단위로 구성. Fast CDR/Fast DDS-Gen은 별도 프로젝트.
- Cyclone DDS [42aa6b6](https://github.com/eclipse-cyclonedds/cyclonedds/tree/42aa6b6043308e8c23598fcee4d6f888a34e4604): src/core/ddsc 및 ddsi의 src/include 아래 dynamic_type, typebuilder, typelib, typewrap, typelookup, ddsi_xt_ 등 파일명으로 집계한 핵심 파일 21개. serdata/sertype/qosmatch 관련 파일 21개 별도, src/core/cdr/src 및 include 4개. [DDSI 구현](https://github.com/eclipse-cyclonedds/cyclonedds/tree/42aa6b6043308e8c23598fcee4d6f888a34e4604/src/core/ddsi/src), [CDR](https://github.com/eclipse-cyclonedds/cyclonedds/tree/42aa6b6043308e8c23598fcee4d6f888a34e4604/src/core/cdr), [IDL compiler](https://github.com/eclipse-cyclonedds/cyclonedds/tree/42aa6b6043308e8c23598fcee4d6f888a34e4604/src/tools/idlc). 책임을 DDS Core/DDSI 내부에서 응집도 높게 관리.
- 이 숫자는 동일 기능/언어/표준 지원 범위의 전수 비교가 아니다. 생성 코드 포함, 관련 기능의 파일명·폴더 집계, 외부 compiler/engine 제외 차이가 존재한다. 파일 수 또는 표준 준수 수준으로 우열 단정 금지. 리뷰어는 실제 클래스/호출 경로/빌드 구조를 참조하고 C++17 및 dual PSM 요구 차이를 고려하라. 기존 R2 382 historical declaration records는 파일 수가 아니다.

## 3. 상위 기능 모듈 통합 후보
현재 41개 세부 계약을 12개 관리 그룹 + 외부 CDR로 묶은 예시. 계약 원본으로부터 정확히 41/41 배정, 그룹 사이 35개 고유 의존 간선, 그룹 내부 31개 기존 직접 간선, 그룹 DAG 순환 0건을 확인했다 (원래 92개 직접 간선). 나머지 간선은 동일 그룹 쌍으로 중복 집계되지 않는다. **이 결과는 그룹화 검토에 대한 구조 증거이며 실제 include/link/ABI 격리 증명이 아니다.** 상위 그룹을 한 CMake 타깃으로 강제하지 않는다.

| 관리 그룹 | 세부 계약 | 다른 그룹 직접 의존 |
|---|---|---|
| Common | COMMON | - |
| TypeModel | FND_GRAPH, MDL, VIEW | Common |
| TypeBuilder | BLD_CORE, BLD_SCOPE | TypeModel |
| DynamicData | DAT | Common, TypeModel |
| TypeObject | TOBJ_DTO, TOBJ_PROJECT, TOBJ_IMPORT, TW, TYPEID | Common, TypeBuilder, TypeModel, dds-cdr |
| TypeCompatibility | WIRE_SCHEMA, SCHEMA_NATIVE, SCHEMA_EVIDENCE, COMP_NATIVE, COMP_EVIDENCE | Common, TypeModel, TypeObject |
| Serialization | IR, SIZE, DYN, STAT, TXT | Common, DynamicData, TypeCompatibility, dds-cdr |
| TypeDiscovery | LOOK, REGISTRY, MATCH | TypeCompatibility, TypeModel, TypeObject |
| TypeSupport | SUP_STATIC, SUP_DYNAMIC, SUP_CONVERT, DDS_COMPOSE | DynamicData, Serialization, TypeCompatibility, TypeDiscovery, TypeObject |
| TypeParser | FRONT_SPI, FRONT_IDL, FRONT_XML | Common, TypeBuilder |
| CodeGenerator | GEN | Serialization, TypeCompatibility, TypeObject, TypeParser, dds-cdr |
| LanguageBinding | API_COMMON, API_TRAD, API_MODERN, API_INTEROP, API_INTEROP_FULL, API_TRAD_FULL, API_MODERN_FULL | DynamicData, TypeBuilder, TypeModel, TypeObject, TypeParser |
| dds-cdr | CDR | - |

## 4. 단순화 시 보존할 경계
- TypeArena/DeclarationMetadata 단일 native authority. 중복 모델/빌더/타입 검증 알고리즘 금지. 기존 클래스의 의미적 동작을 최대한 보존한다.
- 정적 codec/TypeSupport leaf는 COMMON/CDR 외 동적 런타임·타입 모델을 끌어오지 않아야 한다. Serialization/TypeSupport 상위 그룹에 함께 표시하더라도 독립 헤더/타깃 또는 검증 가능한 동등 격리를 유지한다.
- Traditional/Modern 각각 단독 사용, optional interop/full provider; API_COMMON에 공개 PSM 타입 역의존 금지. LanguageBinding 한 그룹이 반드시 하나의 타깃/헤더 집합이라는 뜻은 아니다.
- TOBJ_DTO/TW는 builder/VIEW에 의존하지 않는 wire leaf, 검증 전 DTO와 VerifiedTypeEvidence 구분, native import만 builder 접근. TypeObject 그룹 통합 후에도 단독 wire 소비자의 closure를 오염시키면 안 된다.
- parser/GEN의 host와 target 격리; FRONT_SPI의 명시 주입; Core byte engine 단일 사용; 단일 key size authority; staging/loan/unknown evidence와 표준 결정 보존. 상위 그룹의 보이는 의존 관계가 소비자별 실제 closure를 대체하지 않는다.

## 5. 독립 리뷰 필수 질문 및 제출물
1. Fast DDS/Cyclone DDS의 실제 소스 및 빌드 구조를 근거로 41개 세부 책임 각각이 독립 관리/빌드 단위여야 하는지 검토. 내부 class/함수/namespace로 충분한 것은 통합 제안. 중간 인터페이스, wrapper, 별도 state, 변환, 캐시의 필요성을 반례와 함께 판단. 불필요한 클래스/파일/타깃을 구체적으로 식별한다.
2. 현재 41개 구조, 위 12개 관리 그룹 후보, 리뷰어 독자 대안을 비교한다. 표준 기능·경계·기존 코드 재사용·개발 및 유지보수 비용·성능(예상, 측정 아님)·빌드/테스트 격리를 평가하고 더 간단한 선택을 권고한다.
3. 권고 구조의 전체 모듈 목록 및 의존 DAG, 필요한 실제 타깃 및 공개/비공개 헤더 경계, 기존 41→신규 그룹/클래스 mapping, 기존 클래스/함수 유지·이동·제거·신규 여부와 이유를 표로 제출. 별도 구현을 새로 만들 이유가 없는 경우 기존 코드 그대로 또는 최소 수정한다. 모듈별 소스 파일 수는 확인된 현재 수와 예상치를 구분한다.
4. 병합 시 static/dual PSM/TW/host isolation과 wire correctness가 어떻게 보존되는지 제시. 단순화를 위해 표준 기능을 축소하거나 런타임 성능 저하를 받아들이지 않는다. 가능한 경우 과도한 indirection, shared ownership, 복사 및 allocation을 줄이는 대안 제시.
5. 설계 복잡도 자체가 구현 착수 blocker인지, 우선 구조 통합 후 리뷰 재확인 필요한지, 또는 현 구조에서 그룹화만으로 충분한지 명시. 이 검토 결과는 G1/G2/G4/G7 및 전체 D1 권고에 반영. 사용자 승인 전 실제 구조 변경이나 구현 금지.

## 6. 현재 상태
현재 41개 계약과 59개 도식은 그대로 유지되어 독립 비교 기준으로 사용한다. 위 그룹의 DAG만 추가 확인했다. 실제 모듈/클래스 통합, CMake 수정, 빌드, 실행, 성능 비교는 하지 않았다. 독립 리뷰에서 합리적인 최소 구조를 선택한 뒤 사용자에게 승인받아 설계 및 도식을 갱신한다.
