# RFA-005b — source member provenance (2026-12-15)

부모 `bcadb7b13418a581a41ca4dbab92b84f75e0fa4a`, DCR-418 PENDING. RFA-005b source provenance 첫 이행: WireAggregateMember에 optional source_declaration_index(base-first, non_serialized 제외 전 순번; native 주소 아님), WireSchemaNode에 optional discriminator_try_construct/union_id_policy 추가. NativeSchema는 검증된 layout 선언 및 UnionSpec에서 보존, OrdinaryRemoteSchema는 실제 discriminator flags action만 기존 flags helper로 해석하며 원격 정규 순서/ID 정책은 Unknown 유지. known declaration index 증가 및 union action/policy 적용 위치 검사. 현재 Arena/Complete validator는 union MU=true를 거부(기존 MU=false 누락은 현행 유효 입력 결함 아님). value_layout_test 상속/local-only gap, signed union label/action/policy, complete_xcdr2_test 원격 Unknown/action fixture 작성(미실행). 제품 151 유지(3 제품 수정, 2 시험 수정), semantic schema 복제/신규 엔진 없음. WirePlan native binding은 아직 기존 layout 경로 유지; provenance만으로 layout 권한을 발행하지 않음. 다음 005c: 동일 source 증거 기반 schema compile/native binding 분리, 기존 profile/cap 및 unsupported 거부 보존. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용량 직접 조회 불가 1배치 종료.

## 원문 근거와 범위

- ValueLayout.cpp: MemberView::index의 base-first ordinal과 dense slot이 동일함을 compile 시 확인한다. member_sites는 별도 실제 owner/local index를 보존한다. NativeSchema.cpp는 non_serialized를 제외하므로 wire member vector position은 native slot과 일치하지 않는다. source_declaration_index는 원래 aggregate의 의미 순번이며 local owner index나 layout authority가 아니다.
- WIRE_SCHEMA.hpp/IR.hpp 승인 계약의 declaration provenance, discriminator flags 및 unknown 의미를 단계적으로 반영한다. base edge, 원격 declaration_order_known의 전 범위, 전체 IRNode/typed label/known masks와 KEY projection은 아직 미완료다.
- TypeArena.hpp는 branch MU=true와 discriminator Trim을 거부한다. CompleteAggregateValidation.hpp는 discriminator action 1/2와 key bit, branch flags 0x47만 허용한다. TypeDiscoveryXcdr2.hpp는 기존 flags helper로 action을 얻으며 canonical branch order 및 ID 0의 존재 여부로 원본 allocation policy를 추정하지 않는다.
- DynamicCodec.hpp WirePlan::compile은 native member_sites/slot 및 UnionSpec admission을 사용한다. 이번 배치는 그 경로를 변경하지 않는다. 향후 compile/bind에서 같은 snapshot 증거 및 slot/member/child 대조가 필요하다. 새로운 provenance만으로 서로 다른 layout의 주소를 생성하지 않는다.
- sizeof(WireSchemaNode)/sizeof(WireAggregateMember) 변화에 따라 기존 budget byte debit이 증가할 수 있다. 별도 allocation/lookup map 없음. 기존 제품 151개 유지. 실제 CPU/메모리 및 ABI/표준 검증 OPEN.

## 파일 구조 최적화 후속

4개 Boolean/Int32 array/sequence alias header는 독립 알고리즘이 없으나 기존 공개/설치/시험 caller 검증 전 제거하지 않는다. WP07 공통 IR/SIZE/DYN/GEN 우선, SUP_DYNAMIC 및 Conversion/Annotation/Builder/PSM/TypeObject 책임 감사 후속. 파일 수 강제 목표 없음.
