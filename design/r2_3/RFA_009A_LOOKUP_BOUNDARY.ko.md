# RFA-009a — DTO/Lookup 독립 책임 및 조회 발행

부모 `3562b836399162161743201e9a02541e04983b82`, DCR-465 PENDING. WP05/10 TOBJ_DTO/TYPEID/LOOK 계약 및 현행 9 detail HPP 소유권 대조. TypeObjectDto/TypeLookupDto를 type_object_dto INTERFACE(기존 foundation만 의존), TypeLookupStore를 type_lookup INTERFACE로 분리; LOOK closure는 3 modules/21 HPP, DAT/TypeRef/arena/parser/CDR 비의존. 이전 20 module 전이 header closure 동일, 기존 type_object/type_discovery header compile 선택 유지, WP10 lookup 시험 추가. ordinary/SCC/mixed deadline 전후 검사 및 지역 response candidate 발행 공통화, 내부 중첩 vector 후보 제거; 기존 도메인/한도/누적 budget/lock/출력 보존 및 seal authority 유지. TypeLookupDto 직접 표준 include 보강. 새 독립 type_lookup_boundary_test 작성(미등록/잘못된 domain/한도/예산/foreign deadline/만료/역행/continuation/출력 보존). JS manifest/tree 정적 대조 22 modules/93 detail HPP/104 tests/7 DAT CPP 단일 소유 및 DAG/선택 header direct include 정상. 제품 152 유지. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]; WP13/WP14/G1~G7 OPEN; canonical/main/DynamicType/pinned Core 불변. 계정 사용량 직접 조회 불가, 1배치 종료. 다음 RFA-009b TYPEID/TW ordinary/SCC canonical identity 및 projection/import retained collection provenance 교차 책임 감사; 이후 LOOK/REGISTRY/MATCH 및 RFA-010/011/012 OPEN. 상세 RFA_009A_LOOKUP_BOUNDARY.ko.md.

## 근거 및 변경

- 승인 `design/r2/contracts/TOBJ_DTO.hpp`의 단일 decoded DTO 및 native model/CDR 비의존, `TYPEID.hpp`의 검증 증거 분리, `LOOK.hpp`의 신뢰 clock 및 실패 출력 보존을 대조했다. 실제 구현은 preview subset이며 승인 계약 전체를 충족하지 않는다.
- `type_object_dto`: 기존 2 HPP를 그대로 별도 논리 owner로 둔다. `type_object`의 import/projection 및 기존 transitive header 집합은 유지한다. `type_lookup`: 기존 Store 1 HPP, foundation + DTO만 직접 의존. 별도 archive/물리 파일 이동 없음. `type_discovery`는 기존 전체 header closure를 유지한다.
- `get_types_before`, `get_components_before`, `get_mixed_before`는 동일 `read_before`를 사용한다. `read_records`는 공개 함수의 지역 후보만 채우며 실패한 부분 후보는 폐기된다. clock 검사와 store lock 중첩을 피하고 최종 성공에서만 caller reply 전체 move 발행. `get_types`도 동일 지역 후보 사용. seal 생성 경로, canonical bytes, insert/merge, query domain 및 예산 차감 순서 유지. 실측 allocation/latency 개선 주장은 하지 않는다.
- `type_lookup_boundary_test.cpp`는 sealed evidence 위조 금지, empty store negative 경로와 deadline/continuation을 독립 조회 모듈로 검증하도록 작성. positive wire-derived evidence 및 늦은 만료는 기존 `adapters/dds_cdr/complete_xcdr2_test.cpp`의 시험 의미 유지. 실행하지 않았다.

## 증거와 잔여

JS로 고정 부모 recursive tree와 manifest의 detail headers/tests/DAT CPP 일치 및 유일 owner, DAG, 기존 20 모듈의 전이 header 집합 동일, 변경 owner 9 HPP의 직접 include를 대조했다. 실제 CMake/컴파일/링크/설치/실행/AST/ABI 검증이 아니다. 정확한 retained memory, per-peer correlation/assembly/pagination/lease, TYPEID canonical ordinary/SCC closure·pair projection, registry pin 및 full MATCH, 007/008 잔여, 독립 리뷰와 모든 승인 gate OPEN. XTypes 1.3 baseline 유지; 1.4 정책 신규 채택 없음.
