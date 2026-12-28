# DDS-CDR Adapter 책임 재설계

2026-12-24 · DCR-672~673 · [소스 7cfe5e05](https://github.com/ryudegel/dds-xtypes/commit/7cfe5e05666ec18ee04aa8f7180e7ca0de561200) · [소유권 선언](../../cmake/XTypesWireComponents.cmake) · [파일별 원장](B27_PRODUCT_INVENTORY.tsv)

## DCR-770 · 정적 소비 경계

정적 모듈은 ByteView의 바이트 범위 검사만 사용한다. BulkAccess와 TypeMetadata를 정적 독립 헤더 목록에 추가하지 않는다. 템플릿 본문은 include만으로 검증되지 않으므로 static_evolution_test에서 Union과 Appendable을 인스턴스화한다. [실패 원인과 변경 사유](HOT_PATH_DCR768.ko.md).

## 현재 샘플 처리 설계 · DCR-765~769

기존 11개 그룹의 의존 방향은 유지한다. 필드마다 반복하던 작업을 줄이기 위해 불변 정보는 계획을 만들 때 계산하고, 표본마다 달라지는 값과 실행 권한은 처리 시점에 확인한다.

- **static_codec**은 고정형 크기를 버전별로 보관한다. 송신자가 선택한 ReusableEncoder가 Core 버퍼를 소유한다. 전역 쓰기 버퍼나 공유 가변 상태는 추가하지 않는다.
- **dynamic_codec**은 WirePlan에서 실제 전송 필드와 저장 슬롯이 모두 대응하는지 확인한다. 고정형에서는 길이를 재사용한다. 가변 길이나 멤버 생략 가능성이 있으면 GraphSizer를 유지한다.
- **DAT**가 수신값 반영 권한을 갖는다. 소형 고정형은 검증을 마친 후보만 반영해 전체 payload 생성 비용을 줄인다. 자식이 있거나 일부 필드를 보존해야 하는 경우에는 기존 staging을 사용한다.
- **support**는 출력 보존과 프로파일 선택을 담당한다. 프레임과 본문을 한 버퍼에 기록하되 정렬, 바이트 순서와 프레임 처리는 Core가 맡는다.

[변경 전후·함수·근거와 검증 한계](HOT_PATH_DCR768.ko.md) · [전체 구조](../../ARCHITECTURE.md)

## DCR-673 당시 결정

기존 wire 설치 경로와 하나의 코덱 모듈을 동일시하지 않는다. 37개 헤더의 책임을 11개 그룹으로 나눈다. 그룹은 소스와 직접 include의 경계이며 별도 배포 라이브러리가 아니다. 실제 CDR 바이트 처리는 고정 dds-cdr 엔진이 소유한다. 값 코덱 6개가 공통 하위 계층이다. TypeObject와 동적 실행도 필요한 Core API를 직접 사용한다. 별도 직렬화 엔진이나 강제 공통 래퍼는 만들지 않는다.

| 그룹 | 헤더 | CPP | 책임 | 직접 참조 허용 그룹 |
|---|---:|---:|---|---|
| value_codec | 6 | 0 | Core 값·길이·배열·시퀀스 호출 및 스칼라 출력 | 없음 |
| static_codec | 2 | 0 | 정적 구조체와 union 실행 | value_codec |
| dynamic_codec | 1 | 2 | 동적 실행 계획·크기·송수신 | value_codec |
| key_projection | 3 | 1 | 선언 기반 키 투영과 고정 스칼라 키 기록 | static_codec dynamic_codec |
| support | 3 | 1 | 정적·동적 표본 소유권과 실행 등록 | value_codec static_codec dynamic_codec key_projection |
| conversion | 4 | 1 | 정적·동적 값 변환과 중첩 경로 | support |
| psm | 3 | 0 | Traditional·Modern 개별 진입과 명시적 연결 | support |
| object_wire | 6 | 1 | TypeIdentifier·TypeObject·광고 형식 및 증거 | 없음 |
| object_native | 2 | 3 | native projection·검증된 import | object_wire |
| discovery | 2 | 2 | 발견 증거, 조회 세션·조립·취소 | object_native object_wire |
| compat | 5 | 0 | 이전 include 및 타입 이름 유지 | value_codec support |

직접 참조는 이 목록 안의 어댑터 헤더만 센다. detail, 외부 Core 및 표준 라이브러리 의존은 별도다. object_wire는 native 구현을 포함하지 않는 헤더 경계를 유지한다. OrdinaryTypeInformation.hpp의 native 호출 구현인 OrdinaryTypeInformation.cpp는 object_native에 둔다. VerifiedTypeImport와 VerifiedBindingImport도 별도 기능으로 가산하지 않는다.

## 실제 소스 이동

| 기존 위치 | 새 소유자 | 유지한 동작 |
|---|---|---|
| DynamicCodec.cpp | [CanonicalKeyProjection.cpp](../../adapters/dds_cdr/CanonicalKeyProjection.cpp) | lower, lower_graph, append_structure와 BoundKeyHash::visit·calculate. 기존 GraphMaximum, GraphSizer, GraphWriter 사용 |
| DynamicTypeSupport.cpp | [TypeSupportConversion.cpp](../../support/TypeSupportConversion.cpp) | 스칼라·컬렉션 검사와 구조체 경로 관련 함수 10개. Mutable은 기존 실패 분기를 명시적으로 유지 |
| TypeLookupService.hpp | [TypeLookupService.cpp](../../discovery/TypeLookupService.cpp) | 비템플릿 함수 27개. peer·deadline·예산, 조립과 게시, 취소 순서 보존. 상태와 내부 템플릿은 헤더에 유지 |

- DynamicCodec.cpp 1,151→856줄, DynamicTypeSupport.cpp 935→768줄, TypeLookupService.hpp 431→145줄. 본문 이동량이며 실행 속도·메모리 개선 근거는 아니다.
- 구조체 변환의 공용 CPP는 U032에 한 번 배정한다. U005와 U153도 같은 방식으로 별도 단위 증가 없이 CPP를 연결한다. 기존 U001~U153을 유지한다. 제품 범위는 헤더 153개와 구현 30개다. 127단위가 헤더 단독이고 26단위는 구현이 분리됐다. 내부 직접 include 403건, 직접 유입 없는 헤더 13개다.
- Boolean/Int32 배열·시퀀스 네 헤더는 기존 범용 구현으로 연결된다. DynamicExecutionTypeSupport도 이전 이름을 유지한다. 이 다섯 경로는 호환 전용으로 분류하며 신규 구현에서 역참조하지 않는다.
- TypeLookupService의 헤더는 여전히 TypeDiscoveryXcdr2.hpp에 의존한다. RPC 매핑과 광고 크기 정책은 기존 H15-1이다. 조회 세션 실행을 분리했으며 독립 배포 가능한 Discovery 패키지까지 분리하지는 않았다.

## 조립·호환성

XTypesWireComponents.cmake에서 원본 목록, 설치 대상과 두 격리 헤더 집합을 구성한다. 기존 공개 경로, 두 PSM 옵션에 따른 설치 필터와 dds::xtypes_type_object_xcdr2, dds::xtypes_dynamic_primitive_xcdr2 등 소비자 타깃은 유지한다. xtypes_wire_core가 11개 구현과 고정 Core 객체를 한 번씩 포함한다. static과 object wire의 격리 헤더 수는 각각 15개와 6개다.

기존에 TypeLookupService의 인라인 구현만 사용한 소비자는 이제 라이브러리에 링크해야 한다. 개발 트리는 dds::xtypes_type_object_xcdr2, 단일 제품은 dds::xtypes를 사용한다. 직접 소스 목록을 관리한다면 새 CPP 세 개를 추가한다. 기존 객체 파일과의 혼용은 검증하지 않았다.

## 후속 검증

1. [경계 검사 소스](../../cmake/CheckWireComponents.cmake)는 헤더 소유권 누락, 미등록 직접 참조 및 격리 헤더 경계를 확인하도록 작성했다. CMake 등록 시 중복 소유와 선행 그룹 순서도 검사한다. 매크로로 만들어진 include나 링크 심벌은 대상 밖이다.
2. B27 판정 후 xtypes_wire_component_boundaries, 격리 소비자, minimal_xcdr2_test, complete_xcdr2_test, native_dynamic_codec_test, static_evolution_test와 두 PSM 구성·단일/분리 archive를 확인한다. 조회 서비스의 이전 인라인 호출과 신규 링크 경로를 비교한다.
3. AR-P1-02의 실행 계획 동등성, AR-P0-01의 profile·SizeProof와 조회 사용량, AR-P1-08 키 투영 지원 범위는 미결이다. B06, H13-1~3, H15-1, H18-1 유지. B27 PARTIAL / NOT RUN / 성능 NOT MEASURED / 독립 승인 0건 / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO.
