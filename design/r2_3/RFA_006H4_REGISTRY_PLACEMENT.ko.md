# RFA-006h4 — Registry / Builtin 등록 배치 (2026-12-16)

부모 `4ecc4698f26f04ba8f6006655f9eeef5dac35819`, DCR-436 PENDING. PARTIAL / SOURCE_IMPLEMENTED_TESTS_NOT_RUN. 007 HOLD.

- register_builtin_string의 기존 1049-byte 함수 본문은 기존 DynamicTypeSupport.cpp로 이관. 기존 BuiltinExecutionTypeSupport.hpp는 설치 선언/호환 경로 유지, canonical DynamicTypeSupport include로 변경. 기존 단일 지원 String 등록 및 evidence/status/alias/budget 의미 유지. 전체 builtin set/participant 등록 구현 아님.
- TypeRegistry의 non-template CPP 후보를 실제 CMake module graph와 대조. type_discovery는 foundation/model_ref/dynamic_data/type_object/type_support_contract interface이며 CDR adapter 없이 사용 가능. 기존 wire CPP로 registry 구현을 옮기면 이 경계를 바꾸고, DAT CPP에 합치면 responsibility/dependency 역전이므로 이번에는 독립 header 유지. 별도 discovery implementation owner가 필요한 시점에 WP10/12 배치 재검토. 단순 파일수 목표로 강제 병합 금지.
- pin_execution/find/find_record는 mutex 내 candidate snapshot만 획득하고 이전 caller output의 대입/해제는 unlock 후 수행한다. 실패 시 output 보존. snapshot은 성공 조회 시점의 pin이며 동시 unregister 후에도 유효하나 registry 자체 등록 권한을 연장하지 않는다. register_verified는 삽입/rollback 중 마지막 execution owner가 mutex 내에서 파괴되지 않도록 값 인자 pin을 유지한다(새 등록당 shared_ptr copy 1회 추가, 별도 state clone 없음). 동일 name/evidence/identity, 기존 charge/등록 token 및 이름 cap 유지. caller 안정성 전제 유지.
- complete_xcdr2_test에 이전 shared_ptr custom deleter가 registry를 다시 조회하는 witness 및 not-found에서 이전 output 보존 추가. 기존 006e 다수 생성 fixture의 execution_budget를 늘려 신규 회귀가 누적 cap과 혼동되지 않게 조정. 시험 미실행; deadlock witness는 실제 실행에서 검증 필요.
- BuiltinExecutionTypeSupport.hpp 1604→539, TypeRegistry.hpp 8473→9148, 두 헤더 합 10077→9687 bytes, DynamicTypeSupport.cpp 44733→46226. 기존 파일/target/설치 경로 유지. 제품 152(142 HPP/10 CPP). 실제 compile/link/ABI/성능 미검증.
- 전체 REGISTRY store/closure/lease, static/batch registration 및 DDS_COMPOSE는 OPEN. configure/build/compile/link/test/install/CI/benchmark 금지 유지 [skip ci], WP13/WP14/G1~G7 OPEN, independent review PENDING. 다음 006h5 최종 재감사. canonical/main/DynamicType/pinned Core 불변.
