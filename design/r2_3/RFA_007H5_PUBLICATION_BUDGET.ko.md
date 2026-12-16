# RFA-007h5 — COMMON publication boundary (PARTIAL)

기준 b051f577d1eb465fbeaed4d2c068f2df937d0eaa, DCR-450. 승인 BLD_CORE.hpp/COMMON.hpp 대조. 기존 단일 reachable union / arena / metadata publication 경로를 재사용한다.

## 구현
- detail::publish_draft(TypeGraphDraft&, roots, OperationBudget&, out) noexcept 및 draft publish adapter. 기존 build_many_impl의 선택적 PublicationWork 경로이며 기존 예외 API/size_t overload는 그대로 동작한다.
- 기존 local validation_steps와 caller steps 중 작은 값으로 cumulative freeze/metadata consistency 진행. 명시 COMMON charge 직전 및 종료 시 기존 legacy step delta를 정산한다. explicit charge는 세 카운터 원자 차감; 이전 성공 차감은 환불하지 않는다. 후보 vector만 먼저 완성하고 마지막 정산 성공 후 out.swap.
- 명시 논리 과금: 입력 root/출력 TypeRef 위치, ensure 방문/새 mapping, descriptor 두 복사 단계(기존 Slot item/name bytes 및 sizeof(TypeSpec)), edge copy 및 두 Kahn의 edge scan 예약, node 순회/임시 위치 일부. annotation deps도 보수적으로 edge에 포함. 곱셈 overflow 검사. 이 수치는 실제 할당/RSS나 전체 연산 횟수의 상한을 보장하지 않는다.
- 빈/foreign root InvalidArgument, unresolved Precondition, allocation NoMemory, 명시 caller 부족 BudgetExceeded, 명시 local cap LimitExceeded. 기존 length_error는 work/storage cap 구별 불가능해 LimitExceeded로 보수적으로 매핑. 최초 terminal 실패는 Publication stage로 기록.
- 기존 root 순서/중복 identity/metadata remap/immutable snapshot 유지. 새로운 모델/graph/codec 없음.

## 미완료 및 검증
- legacy length_error 발생 위치별 typed step failure 구분, 실패한 비교의 step 전달, sidecar 내부 방문/복사/검증 items/bytes/steps 및 semantic depth 정책은 OPEN. 현재 adapter를 full COMMON resource bound라고 선언하지 않는다. graph node/edge와 descriptor 논리 charge는 일부 단계의 보수적 예약이며 local validation_steps admission이 기존 예외 API보다 엄격할 수 있다. iterative traversal에서 추가 depth debit을 도입하지 않았다.
- 기존 sidecar 생성자 독립 cap 및 metadata consistency 경로 그대로. A03/A09/A12/A13 잔여, 008 미착수.
- allocation fixture: caller steps/items/bytes 부족, late failure/no refund, empty/foreign/unresolved roots, duplicate order와 metadata 보존, allocation sweep과 diagnostic. 작성만 했고 미실행.
- 제품 152 (142 HPP/10 CPP), 17 modules 유지. canonical/main/DynamicType/pinned Core 변경 없음. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]; WP13/WP14/G1~G7 OPEN; independent review PENDING.
