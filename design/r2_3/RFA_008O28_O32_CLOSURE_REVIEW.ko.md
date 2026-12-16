# RFA-008o28~o32 — 선정 경계 감사 및 종료 판정 (PARTIAL / HOLD)

기준 `881fa6ccfc9aab5988b36a2926f5a31da6c972a8` 및 이번 TypeGraphDraft HPP/fixture 변경. DCR-518~519 PENDING. 실제 configure/build/compile/link/install/test/CI/benchmark 없음. [skip ci].

## o28 NativeData / TypeGraphDraft

- NativeData.cpp의 clone, copy_same_layout, read/write_complex_copy: 단일 payload/layout 및 available/revision 검사 확인. clone은 기존 create_scalar의 원본 payload→새 owner 경로, fixed scalar는 동일 layout에서 기존 검증된 값 재사용, complex는 기존 copy 경로. 대여 source의 detached sample 제거는 rollback/loan lifetime/aliasing 근거가 충분하지 않아 보류. 전체 private template/mutation/rollback/allocator/동시성 및 실제 성능 미검증.
- TypeGraphDraft.hpp의 stage/stage_slot_transaction: candidate 준비 후 slot/counter commit, 실패 시 displaced slot 및 counter 복원. put_override의 기존 모든 호출은 std::map + immutable shared payload. 기존 find + insert_or_assign의 중복 탐색을 lower_bound/key_comp 및 기존 iterator assignment 또는 emplace_hint로 대체. 신규 override 및 null tombstone의 item/byte 계상, candidate clone 전 limit 검사, 삽입 실패 시 counter 유지, 기존 snapshot 수명 보존. 새 파일/모듈/include/API 없음. 기존 type_graph_draft_test에 range override 교체 및 이전 snapshot 보존 fixture 추가. 실행 및 전체 경계 조건 증명 없음.
- TypeGraphDraft.cpp의 PublicationWork, import_type_impl, publish: caller steps 상한과 명시 item/byte debit 사이의 settle, import appended slot/cache rollback, candidate publish swap 확인. 정확한 모든 map lookup/allocator/sidecar budget 및 외부 caller까지 종료하지 않음.

## o29 wire / TypeObject / Discovery

- VerifiedTypeImport.cpp: CompleteHash+Complete selection만 입장; proof pin과 borrowed DTO pointer index, existing CompleteObjectImport, DepthGuard, caller steps settle, 성공 후 TypeRef 발행 확인. TypeObjectImport.hpp의 storage_budget_는 별도 item/byte charge이며 step counter는 legacy validation과 공유. Minimal/SCC/mixed/복수 root/다른 profile의 새 canonical proof-import 경로는 OPEN. 전체 allocation/metadata/semantic work 미증명.
- VerifiedBindingImport.cpp의 FullBindingContext::import_type은 기존 admission + LimitScope + 기존 import_complete를 사용. TypeDiscoveryXcdr2.hpp의 기존 mixed/SCC/ordinary verification과 lookup 단계는 그대로. wire-core/009a 기능 및 protocol 의미 변경 없음. CMake의 pinned dds_cdr object packaging, wire leaf/static leaf LINK_ONLY, dynamic runtime 의존 선언 확인. 실제 archive extraction/link/install/ABI/타 벤더 interoperability 검증은 별도 gate.
- 기존 code 009a와 새 proof-import 지원 범위를 혼동하지 않음. TypeDiscoveryXcdr2.hpp 1371줄의 전체 기능 및 CDR encode/decode/TypeObject semantic/dependency 수명 감사 잔여.

## o30~o31 감사 범위 및 재현 가능 증거

- 선정 내부 caller/fixture: TypeBuilderCore의 graph member/query 경로, 기존 type_graph_draft_test의 import/annotation/range/snapshot 및 native_binding_data_reference_test, 두 PSM data consumer, 기존 adapters CMake consumer/isolated target 선언. 모든 메서드/외부 고객 코드/전이 include/ABI 감사가 아님.
- o27 원격 tree 기준 RFA_008O_SOURCE_AUDIT.tsv 168/168 path/blob/bytes 일치; RFA_008O13_SOURCE_CLOSURE.tsv 168/168 path/blob 일치. 기존 원장 그래프 재계산: 363 direct product include edges, unknown edge 0, lexical cycle 0, 168개 transitive count 불일치 0, static leaf 21/21 및 wire leaf 21/21 internal include 이탈 0. 승인 canonical 42 blob 시작 HEAD 881ed397 대비 변경 0. 이번 제품 변경은 HPP 함수 본문뿐이며 include 변경 없음, 원장 해당 row 갱신. 최종 tree 재대조를 별도로 수행한다.
- 기존 22 모듈/공개 API 배치 변경 없음. 전체 모듈 manifest owner/reachability, FSR-004/005/006/009 개별 파일 최적화 타당성 및 전체 의미/API/ABI 재감사 미완료. lexical graph는 실제 preprocessing/build/compile 증거가 아니다.

## o32 종료 판정

008 PARTIAL, 009b remainder HOLD. 사용자 요청은 008 종료까지이나 완료를 선언할 근거 부족. o21~24 verified proof 전체 scope, actual allocator peak/strict built-in parser 및 전체 resource accounting; o25~27 full PSM/공통 소유권; o28~31 전체 함수·wire/외부 caller/FSR 감사가 계속 OPEN. WP13/14 G1~G7 및 독립 리뷰 PENDING. 기존 실행 금지 지침과 canonical/main/DynamicType/pinned Core/009a 보존. 다음에는 o21~24 잔여 및 전체 PSM 구현/감사 항목을 실제 소스로 닫고 o28~31 잔여를 재감사해야 한다. 이번 변경을 성능 실측이나 표준 적합성 인증으로 주장하지 않는다.
