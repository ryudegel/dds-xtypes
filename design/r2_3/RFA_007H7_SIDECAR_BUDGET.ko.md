# RFA-007h7 — sidecar publication accounting (PARTIAL)

기준 1cd5ad3e10f815f739d8d09e9fc4dc348daf658a; DCR-452. COMMON/BLD_CORE/MDL의 단일 snapshot 및 누적 work 계약.

- with_validation_step_limit: 기존 local cap과 caller shared steps 중 작은 값으로 실행, 성공/실패 실제 소비를 양쪽 후보 카운터에 정산. local cap이 원인이면 기존 length_error, shared 부족이면 typed ValidationStepsExceeded. 동일 counter를 두 인자로 전달하지 않는 내부 전제.
- 기존 AnnotationDeclaration initialize/indexed apply, MemberDefaultBuilder add/unknown, NumericRangeBuilder add/freeze의 COMMON 전용 shared 경로. 기존 공개 overload, 로컬 retained caps 및 기존 size_t build_many 경로 유지. AnnotationDeclaration alias walk는 기존 resolve_alias_node 재사용.
- copy_metadata는 mapping/source metadata 방문 및 건너뛰는 record도 item/step 차감. 선택된 annotation schema/application/values/lexical/origin, defaults, ranges, usage, builtin text/occurrences/enums, collection identity insertion 및 snapshot 논리 비용을 차감. 공유 문자열/원본 증거는 처리 비용이며 실제 heap 할당과 다르다. sizeof 기반 일부 charge는 ABI에 따라 달라짐.
- 명시 logical record/payload reservation과 validator legacy steps를 중복 포함할 수 있으므로 기존 local validation_steps보다 엄격한 COMMON admission. 모든 internal lookup, implicit default bytes, temporary graph/semantic/comparator allocation, sidecar 컨테이너 overhead 등을 정확히 계측하지 않으며 실제 RSS/CPU 상한이 아니다. iterative publication에 별도 semantic-depth debit 없음; depth 정책 독립 리뷰 필요.
- 원래 TypeArena/metadata remap, ordered duplicate roots, owner identity, failure output 보존. test fixture: successful logical item/byte exact threshold, 1 부족, preserved default, h6 shared step sweep 유지. 작성만, 실행 안 함.
- 제품 152(142 HPP/10 CPP), 17 modules 유지. canonical/main/DynamicType/pinned Core 불변. A03/A09/A12/A13와 남은 accounting disposition OPEN; 008 미착수.
- configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]. WP13/WP14/G1~G7 OPEN; independent review PENDING.
