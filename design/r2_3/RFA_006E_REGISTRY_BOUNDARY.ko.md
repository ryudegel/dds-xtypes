# RFA-006e — REGISTRY 등록 및 실행 경계 (2026-12-16)

부모 `452871126146c73ede635a04b58b0db9a07d24d5`, DCR-430 PENDING. PARTIAL / SOURCE_IMPLEMENTED_TESTS_NOT_RUN.

## 계약 비교
승인 REGISTRY.hpp는 participant scoped registry, 기존 TypeLookupStore 주입, native projection/verified evidence, metadata-only와 execution-bound 충돌, 동일 binding identity의 idempotence, immutable execution copy 및 endpoint evidence/execute pin을 요구한다. 실제 TypeRegistry는 ordinary Complete 증거/native TypeRef 및 optional paired Minimal, names/tokens map, participant/generation/serial, name limits 및 실행 shared_ptr만 구현한다. OrdinaryCompleteRegistration 증거의 private 생성 경계와 동일 native snapshot 검사는 유지한다. SUP_COMMON TypeSupport의 기존 owner_matches가 stored pointer와 control block 동시 확인을 제공한다.

## 실제 반영
- 기존 name record의 중복 등록 판정에 paired Minimal 존재/bytes 및 binding identity 비교 추가. metadata-only/execute 혼합과 서로 다른 state는 충돌; 동일 immutable State의 지원 handle 복사는 동일 token으로 idempotent. native snapshot 및 Complete root 비교 유지. TypeSupport friend TypeRegistry는 private registry 경계에 기존 owner_matches/binding_identity만 사용; public 권한 확대 없음.
- 006b 통합 후 caller의 mutable DynamicTypeSupport handle이 같은 State를 가진 채 등록될 수 있으며 이후 재대입 가능하다. register_execution은 증거 검증 후 std::make_shared<const DynamicTypeSupport>(*support)로 등록 실행 handle을 고정한다. State/codec/native data 복제는 없음. 동일 State는 기존 OwnedSample과 호환. 이전 pin==caller object pointer 보장은 의도적으로 제거; 동일 binding identity가 계약이다. caller는 등록 중 동일 객체를 동시에 재대입하지 않아야 한다.
- 추가 비용: 모든 execution 등록 시도(동일 반복/충돌 포함) 1 step/1 item/sizeof(DynamicTypeSupport) debit 및 const handle allocation. State allocation은 없음. 이 비용과 duplicate preflight/allocator 통합은 추후 review. 실패 시 등록과 token 출력 보존; 실패 debit은 환불하지 않는다.
- 기존 names/tokens map의 metadata-only RegistrationRecord/find_record 추가. token/name/verified evidence snapshot은 기존 TypeRef를 pin하며 실행 권한이나 광고 증거 lease를 제공하지 않는다. name copy debit 및 예외 변환. unregister_type은 node extract로 mutex 해제 이후 retired record를 파괴하여 registry lock 안에서 마지막 실행/arena 소유자 해제하지 않음. 기존 shared execution pin 및 metadata snapshot은 등록 해제와 독립.
- complete_xcdr2_test에 동일 State copy idempotence, 다른 State/metadata-only 충돌, mutable alias 재대입 이후 frozen execution 및 sample borrow, unregister 이후 pin/record 유지와 stale token, paired Minimal snapshot 및 반복 등록 fixture 추가. 기존 builtin 및 ordinary tests 유지. 미실행.

## 제한 및 다음 단계
전체 REGISTRY 계약 달성 아님: participant product integration, injected TypeLookupStore 및 closure verification/advertisement lease, EndpointSupportLease, batch, find_names, token/retained caps, static execution 등록과 paired evidence 충돌 witness 등 OPEN. 현재 pin_execution은 로컬 실행 pin이며 네트워크 endpoint advertisement 권한이 아니다. 외부 caller/ABI/AST/실측 및 전체 SUP_COMMON/SUP_DYNAMIC/SUP_CONVERT/IR/SIZE/KEY/GEN OPEN. 제품 153(142 HPP/11 CPP), 신규 registry/engine 없음. canonical/main/DynamicType/pinned Core 불변. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 다음 006f PSM 연동. 사용자 006d/006e 범위 종료, 사용량 직접 조회 불가.
