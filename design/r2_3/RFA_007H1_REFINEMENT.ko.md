# RFA-007h1 — 007b~g 보완 및 잔여 추적

기준 `d6b5b3c36b27e9e353752750f26fa54fb26666dd`, DCR-446 PENDING. 사용자 전체 007 요청에 따른 추가 source batch.

- A01: 기존 두 Kahn traversal의 scratch는 freeze scope 하나에서만 재사용. incoming assign/ready clear로 매 검사 초기화, graph predicate 및 중복 edge 의미/오류 순서 유지. standalone has_inline_cycle은 독립 scratch. SCC 변경 없음.
- A02: TypeArena::key_projection_status도 resolve_alias_with_budget를 사용, 기존 차감량 유지.
- A03: GEN의 TypeRef variable collection bound는 새 schema-only 함수로 호출하며 legacy VariableCollectionIndexLayout도 동일 bound 계산 사용. ArrayIndexLayout는 GEN, StructureSlotLayout는 FixedScalarKeyLayout가 사용. 선정 15 caller 및 adapter 첫 18개 원문 lexical scan(일부 겹침): ValueLayout/NativeData/BindingDataReference/DynamicCodec는 네 legacy layout/index class 직접 참조 없음. type_view_test는 모든 class fixture 보유. 실제 제품의 live sample 접근은 DAT ValueLayout/NativeData가 소유. 외부 detail header 소비자와 AST 미확인이므로 StructureSampleIndexView 물리 삭제/이관 보류.
- A06/A08: DeclarationMetadata의 tag overload는 caller consistency_steps를 reference로 전달. MetadataContracts의 기존 by-value function은 공유 구현 호출. draft opt-in cumulative path는 metadata consistency의 order/default/range debit을 같은 잔여량으로 사용. 기존 sidecar builder 내부 cap, graph bounded work, items/bytes 및 legacy overload는 변경하지 않음.

type_view_test에 schema-only bound parity 및 wrong-kind/denied work; declaration_metadata_test에 exact remaining=5 success와 remaining=4 failure; metadata_contracts_test에 cumulative explicit ranges debit fixture. 작성 후 미실행. 6 제품 header 수정, GEN 1 header 수정, 3 시험 수정. 신규/삭제 제품 파일 없음: 152 (142 HPP/10 CPP). 그래프 임시 메모리 할당 감소는 구현 의도이며 측정된 성능 수치 아님. 전체 caller/ABI, installed split, actual build/link/compile/test/CI/benchmark OPEN.

남은 007: A03 sample index 물리 ownership 및 실제 caller 전체; A05 named collection draft 완료 범위 외의 requirement/status/validation/view; A07-A09 COMMON OperationBudget/status/graph+sidecar items bytes 및 State copy 최적화; A12 독립 lower layer CPP ownership/link 설계, A13 전체 증거와 독립 리뷰. 008로 전환하지 않음. WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변.
