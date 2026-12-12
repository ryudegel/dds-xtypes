# T0 구조체 슬롯 및 의미 계약 점검 (2026-12-12)

원격 부모 `eac2c5262dcb39aced38c0213f0445c63cc43114`, tree `257ff1ea8b066f0e1503cdf571e01a957e11cf36`. T0 OPEN, T1 production storage 미착수. 기존 TypeView 분리와 기존 공개 PSM/TypeObject wire 변경 없음.

## 구현 및 범위

- `StructureSlotLayout` (detail/TypeView.hpp): 내부 강타입 MemberId, MemberIndex, SlotIndex 분리. 선언 순서의 base-first 평탄화, optional도 슬롯 예약, 별칭 지원. ID lookup은 std::map, slot lookup은 벡터. 같은 snapshot만 belongs_to로 인정하며 선언이 동등해도 다른 snapshot이나 alias root로 임의 재사용하지 않는다. SlotIndex는 이 layout의 로컬 값으로 다른 layout에 전달하지 않는다. 실제 DynamicData present-item index, NodeId, union discriminator, byte offset과 별개이다.
- 한 번의 member walk에 root resolve와 동일 steps를 공유. 슬롯 수 제한은 삽입 전 적용. work budget은 논리적 방문량이며 map 비용, allocator/RSS 또는 hard-real-time 보장은 아니다. 생성 실패 시 외부에 미발행, 복사/대입 금지, 반환 MemberView는 snapshot 소유. 실제 allocation fault injection, 대규모 layout 성능/메모리, cache 및 layout revision 재사용 계약은 후속. std::map은 correctness-first 후보이지 최종 hot path 설계가 아니다.
- 구조체 이외 kind는 명시적으로 거부; public PSM의 표준 MemberId alias나 기존 조회 동작을 변경하지 않았다. 새 헤더/모듈/설치 allowlist 추가 없이 기존 TypeView 경계 내 구현. union/collection/bitset/value storage 및 key serialization은 미구현.

## 규범 근거

Library의 formal-20-02-04.pdf 원본 SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae 확인; XTypes 1.3 §7.2.2.4.4.3/.4 (선언 index와 ID, p.46), §7.2.2.4.4.9 및 §7.2.2.4.5 (default/상속, pp.46–47), §7.5.2.5 (MemberId, p.189), §7.5.2.11.1/.3/.4/.5/.6/.7 (값 index, clear/clone/equals/count/loan, pp.205–208) 텍스트 확인. 내부 SlotIndex는 구현 결정이며 표준 API가 아니다. 특히 값 index는 optional omission 등으로 type 선언 index와 일치하지 않을 수 있음. 1.4 beta 미적용.

## 속성별 권위 및 공통 발행 초기 정적 점검 (미완료)

| 속성 | 기존 권위/관찰 | 잔여 계약 |
|---|---|---|
| kind, flags, member ID, type link, bounds, union cases | TypeArena의 TypeSpec, freeze의 graph/inheritance/union/key 검증; TypeView는 조회 | native/import provenance 및 unsupported shape별 검증 |
| typed default | MemberDefaults (member/alias), annotation parameter 자체는 AnnotationSpec | TypeView default_selection은 sidecar 부재를 TypeDefault/Absent로 반환. CompleteObjectImport의 finish는 defaults를 만들지 않음. 원본 default 정보가 wire에서 복구되지 않는 경우를 명시적 부재와 구별할 provenance 필요. 이 세션에서 변경하지 않음 |
| typed range | NumericRanges; CompleteObjectImport::publish_builtin이 min/max를 typed range로 lower | source lexical/unknown와 effective constraint 분리; native/import parity 시험 |
| key | StructMember::key, effective union discriminator; TypeArena::key_projection_status 및 RelatedKeyView | value/key projection 계약, 실제 key bytes 별도. slot의 번호로 key 여부 또는 직렬화 순서를 판단하지 않음 |
| custom annotation | AnnotationAttachments typed values; lexical/order optional. BuiltinSiteDetails의 occurrence는 원본 기록 | semantic flag/default/range와 lexical 불일치·unknown 규칙, canonical projection |
| usage/text | TypeUsage, BuiltinSiteDetails | decoded absent와 source absent 구분 및 정책 확정 |
| publish | TypeArenaBuilder::freeze -> immutable arena; DeclarationMetadata ctor가 arena 일치와 order/default-range consistency 검증. CompleteObjectImport::finish도 이 경로를 사용하며 빈 sidecar 경로는 TypeRef 직접 반환 | TypeGraphDraft/native frontend/Complete·Minimal import 전체를 source-specific 검증과 공통 불변식으로 분리, failure/retry 및 budget 실증. 공통 경로 존재를 확인했을 뿐 동일 정책을 증명하지 않음 |

## T0-design 값·Loan 계약 초안 (제안, 구현 아님)

- sample item index를 선언 index/slot에서 분리; optional absent, union inactive, sparse default omission의 count/lookup 정책은 §7.5.2.11.1/.6에 맞추고 두 PSM 공통 구현.
- 값 저장소의 layout은 TypeRef와 함께 유지; slot은 값의 present/absent를 표현하지 않는다. clear는 optional 제거, nonoptional typed default, 배열 reset, 가변 collection erase/shift. clone/equals는 논리적 값 기준이며 원본/clone의 독립 수명.
- §7.5.2.11.7: 동일 부모에서 outstanding loan 1개 정책을 후보로 사용, 추가 loan 또는 존재하지 않는 값의 loan은 nil, 타 owner/반환 완료 loan은 PRECONDITION_NOT_MET. owner identity/epoch, RAII와 Traditional explicit return을 동일 native state에 매핑하는 세부안은 별도 시험 필요. parent storage pin, move, 구조 변경 제한 및 예외 rollback은 구현 계약 후보이지 OMG가 강제한 특정 메모리 레이아웃이 아님.
- 다음: provenance와 typed default/range/key의 지원 subset 확정, allocation fault injection, sample-index/value/loan 상태표 및 draft DAG 확정, 최신 Linux 전체/설치 검증. 해당 subset gate 통과 후 T1 native DynamicData scalar/structure 수직 구현. 전체 SCC/PSM 완료를 선행하지 않음.

## 실제 검증

GitHub 직접 git DNS 실패. Library f491768 recovery bundle에서 복원한 TypeView transitive include 27개와 기존 tests/type_view_test.cpp를 원격 부모의 Git blob SHA와 대조; TypeView는 이전 검증된 annotation insertion 제거 diff 적용 후 정확한 현재 SHA로 일치. 전체 최신 repository tree는 로컬 복원하지 못함. 격리 디렉터리에서 header closure만으로 테스트 실행. 원본 GCC 14.2 및 Clang 17 ASan/UBSan/LSan 각 1/1; 최종 후보도 각 1/1. 기존 시험과 새 assertions 포함. ASAN_OPTIONS=detect_leaks=1:halt_on_error=1, UBSAN_OPTIONS=halt_on_error=1. GCC/Clang 공통 -std=c++17 -Wall -Wextra -Wpedantic -Werror -O0 -g0 -I.; Clang 추가 -fsanitize=address,undefined -fno-omit-frame-pointer. 실행 바이너리 exit 0. 실제 후보 blob: TypeView.hpp 85dd158c5a567ba363f6d5660b42aa2059d2b5db, type_view_test.cpp 46111c06886613e445ff3e9a8b14f3cb7c3af4c9. 시험은 CTest 전체가 아니라 직접 컴파일/실행이다.

포함: ID 7/3/1과 슬롯 0/1/2, 별칭·상속·optional, 잘못된 타입/slot/ID/index, 다른 snapshot/metadata, 7/8 step 및 slot cap 경계, 실패 후 재시도, 복사/대입 금지, 독립 수명, 빈 구조체 내부 fixture. Windows/vendor/설치/공개 PSM 및 전체 Linux 회귀/성능/외부 리뷰는 이번 미실행. 이전 6/6 및 3/3 기록과 혼동하지 않음. main/stable/CDR 수정 및 수동 Actions 없음.
