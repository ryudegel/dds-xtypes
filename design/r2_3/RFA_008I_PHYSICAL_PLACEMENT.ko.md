# RFA-008i — WP08/09 물리 배치 보완 (PARTIAL)

부모 `6ee1f33ec5ca8d322252b27ed0884aaf1d756f05`, DCR-466~469 PENDING. 사용자 008 잔여 구조 최적화 요청으로 009a 유지 후 008i 재개. IDL private Session 및 parse, annotation literal/binary128, DescriptorComparison/BuiltinApplication/BindingFacade 공통 비템플릿 구현, BindingDataReference 복합/조회/loan 경로를 기존 함수 본문 보존 방식으로 각각 4 CPP 이관. 7 HPP 268178→91081 bytes, 99 이동 기록(Session class 1 포함). 작은 scalar/constexpr/templates 및 기존 public PSM facade 유지. CMake module source 단일 소유 11 CPP, 22 modules/93 detail HPP/104 tests 유지. 분리형 build-only runtime과 단일 설치 preview/product archive를 기존 object owner 재사용으로 연결; 실제 compile/link/install/ABI/성능 OPEN. 제품 156(142 HPP/14 CPP), 파일 수 강제 목표 없음. canonical/main/DynamicType/pinned Core/009a 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci]. 남은 008i: 전체 WP08/09 caller/file inventory 및 header include 최소화, DescriptorProperties/Construction/Mapping 및 public Traditional/Modern 비템플릿 배치, 중복 책임/legacy provider 검토, 실제 링크/설치/독립 리뷰 gate; 009b HOLD. 상세 RFA_008I_PHYSICAL_PLACEMENT.ko.md. 사용량 직접 조회 불가.

## HPP 바이트 변화 (UTF-8)

| HPP | 전 | 후 | delta |
|---|---:|---:|---:|
| IdlTypeParser.hpp | 85132 | 968 | -84164 |
| AnnotationLiteral.hpp | 16890 | 9085 | -7805 |
| Binary128Literal.hpp | 12575 | 3988 | -8587 |
| DescriptorComparison.hpp | 46936 | 9856 | -37080 |
| BuiltinApplication.hpp | 22784 | 2780 | -20004 |
| BindingFacade.hpp | 55230 | 44758 | -10472 |
| BindingDataReference.hpp | 28631 | 19646 | -8985 |

## 책임 및 검증 범위

- 기존 private IDL Session 본문을 동일 클래스의 out-of-line nested class로 옮기고 parse override를 CPP에 정의했다. 모든 문법, snapshot 및 budget 처리는 동일. 기존 헤더의 전이 include는 이번에는 호환성을 위해 유지했다.
- 선택한 비템플릿 함수의 본문을 원문에서 직접 추출해 보존하고 기본 인자는 선언에만 남겼다. Binary128Literal::Bits 반환형만 외부 정의에 맞게 qualification했다. template/hot scalar/constexpr 및 공개 facade의 기존 책임을 보존한다. HPP 크기 감소는 관측치이며 compile/runtime 성능 개선 실측이 아니다.
- annotation_literals/type_parser/binding_model/dynamic_type 각각 기존 module source manifest에 1 CPP. 분리형 build-only archive는 독립 target; preview 설치는 기존 dat runtime export 이름과 파일명으로 같은 object 집합을 한 번 담는다. single-product는 기존 wire_core에 같은 object를 포함. DAT 및 CDR 실제 owner/정적 leaf allowlist 유지. 설치 consumer fixture는 기존 parser/comparison/literal 시험을 재사용하도록 등록했다.
- JS 원문 이동 및 source manifest/tree 단일 소유/DAG/신규 CPP direct include 대조만 실행. 실제 CMake configure/compile/link/test/install/CI/benchmark 금지 준수. 전체 WP08/09 AST/외부 호출자/중복/ABI 검증, public wrapper/DescriptorConstruction/Mapping 및 private include 최적화, full FRONT_SPI accounting/diagnostics/PSM composition은 OPEN. RFA-009b는 008i 잔여 소스 감사 전 HOLD.
