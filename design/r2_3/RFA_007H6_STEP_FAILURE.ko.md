# RFA-007h6 — typed shared validation failure (PARTIAL)

기준 cd984563b6ed263efbe22226085bef7b28ffd042; DCR-451. 승인 COMMON/BLD_CORE 계약에 맞춰 h5의 ambiguity를 줄인다.

- OperationBudget.hpp의 ValidationStepsExceeded는 std::length_error의 하위 타입. debit_validation_steps는 실패한 차감량은 소비하지 않는다. 기존 예외 API는 length_error catch 호환이지만 exact dynamic exception type은 변경된다.
- draft의 명시 step debit, arena alias/constant/semantic validation, exact type comparison, annotation order/metadata consistency/range step을 같은 typed helper로 통일. storage/entry/extent/overflow 한도는 별도 유지.
- publish_draft는 최초 caller steps와 draft validation_steps의 작은 쪽을 기준으로 shared step failure를 분류 (동률 caller). 독립 sidecar add/constructor/freeze에서 같은 typed exception이 발생해도 기존 local length_error로 변환. 에러 메시지 문자열 비교 없음.
- annotation schema 비교가 false/exception으로 중단된 경우에도 comparator remaining을 shared counter에 기록하여 이미 수행된 작업을 환불하지 않는다.
- 기존 root order/duplicate/immutable TypeArena/metadata publication 보존. 8 HPP 수정, 1 test 수정. shared step 부족 sweep와 local cap fixture 작성만.
- 나머지 sidecar logical items/bytes 및 내부 validation work, semantic depth policy, A03/A09/A12/A13 OPEN. 008 미착수. 제품 152(142 HPP/10 CPP), 17 module. canonical/main/DynamicType/pinned Core 불변.
- configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]. WP13/WP14/G1~G7 OPEN; independent review PENDING.
