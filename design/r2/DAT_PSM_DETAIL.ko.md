# R2 DAT / PSM 상세 계약 DCR-001 (검토 후보, D1 No-Go)

- 설계 부모 `d3870f47858d40b2975d123c091f02e7f0016d66`; 기존 구현 `8ba382ce139f1b791b26e330bd7e0680174f4572`; CDR `f9363e7a68124da5746da2ca1a2cc6383116c353`.
- D02/D03/D07/D10/D17 및 S05/S08 관련 설계 후보. 기존 CONTRACTS.md/DAT.hpp 선언과 충돌하는 제안은 본 DCR에서만 추적하며 아직 동결·구현하지 않는다. 생성 헤더와 manifest는 다음 배치에서 함께 갱신한다.
- 규범 근거: OMG DDS-XTypes 1.3 formal/2020-02-04 §7.5.2.2, §7.5.2.9.7, §7.5.2.10, §7.5.2.11.1~.9 및 Annex C. https://www.omg.org/spec/DDS-XTypes/1.3/PDF (PDF 물리 페이지 220~225 부근, 인쇄 205~209). 공식 텍스트를 조회하였고 해당 221~223번 PDF 스크린샷 요청은 접근 오류. 시각 원문 재대조 필요. 1.4 beta를 규범으로 대체하지 않는다.
- Traditional/Modern 간 동작 공유는 필수이나 C++ signature/ownership/exception을 동일하게 강제하지 않는다. Annex C inventory는 기존 182행을 재사용하며 83개 DAT 행을 native 책임별로 분류했다. 이 분류는 C++ mapping 확정이 아니다.

## 1. 주소/식별자/권한

기존 ValueAddress의 node/slot은 layout에서 같은 타입을 재사용하는 두 객체를 구별하지 못할 수 있다. 예: sequence<S>의 S 두 요소에 동일 선언 slot이 존재한다. layout identity가 없는 LayoutAddress는 다른 layout에도 우연히 일치할 수 있다. 따라서 다음 필드/검증을 명시한 후 manifest에 반영한다.

| 후보 상태 | 필드와 권위 |
|---|---|
| ValueLayout::State (immutable) | owning TypeRef, layout_id, root layout node, layout revision, checked declaration-slot tables, child layout refs, extent/bounds, key/default/union selector references; 의미 정보는 TypeArena 참조, 복제 권위 금지 |
| StorageState (mutable, root 단일 권위) | owning ValueLayout, storage_id, root instance_id, next_instance_id, next_serial, revision, root_alive, instance table, per-view active-loan table, member-ID token tables, mutation-in-progress flag |
| InstanceRecord | instance_id, parent_instance_id, layout_node_id, local structural generation, payload index, alive flag; root 또는 각 복합/컬렉션 요소의 실제 instance 식별 |
| LayoutAddress | layout_id + layout_node_id + declaration_slot; 실제 sample 주소가 아님 |
| ValueAddress | storage_id + instance_id + local slot + structural generation; resolution 시 enclosing instance/ancestor 유효성 확인 |
| LookupToken | storage_id + parent_instance_id + collection generation + token serial + selector; 기존 요소/append/map-insert intent 구분; PSM MemberId와 native selector 분리 |
| LoanRecord | token serial, parent view_id, child view_id, target instance/slot, active flag; strong pointer 없음 |
| ConstBoundAccess | storage pin + layout identity + root revision; 변경 후 stale 거부(보수적 후보); hot loop에서 validated view를 재사용하고 외부 동기화 요구 |
| StagedWrite::State | owning target pin, expected storage/layout/revision, candidate value subtree, mutation set, pending token changes, state=Open/Committed/Aborted |

instance_id/token serial 재사용 금지. ID 발급에 실패하면 sample의 논리 값은 불변. 내부 식별자는 외부 PSM MemberId와 별도이며 예약 값과 충돌하지 않는다. 상위 구조 교체로 old instance를 폐기하면 모든 해당 descendant token을 무효화한다. unaffected sibling native address는 유지 가능하나 bound-access root revision은 conservative invalidation. 세대 overflow 전 변경 거부. 기존 일회성 구조 슬롯과 변수 컬렉션 주소 구현은 parity 비교 후 이관.

## 2. 표본 종류별 접근 / 초기화

| 종류 | 선택/가시 index | 저장 및 초기화 후보 |
|---|---|---|
| primitive/enum | self selector와 MEMBER_ID_INVALID의 PSM 문맥을 분리; index 0 | tagged scalar; enum clear는 §7.5.2.11.3 첫 선언 값, 일반 생성 default와 별개 검증 |
| structure/annotation | effective member ID, base-first 선언 슬롯; optional absent 제외 | dense slots + presence; required default provenance 참조, unknown이면 명시 입력 필요 |
| union | discriminator 및 선택 branch; no-branch는 discriminator만 | discriminator scalar + optional branch instance; inactive branch 조회 실패; 전환 시 두 값 동시 검증/발행 |
| array | IDL flatten 순서; 고정 크기 | checked extent product; 모든 요소 존재, clear는 default 복원 |
| string/sequence | 현재 길이와 append intent 구분; index gap 금지 | owning code-unit buffer 또는 element instances, bound/실제 길이 검증; 초기화 시 길이 0 후보 |
| map | typed key selector, PSM 문자열 이름 변환 별도; index 순서 외부 보장 없음 | owning entries + typed key index; 동일 key lookup은 기존 항목, 새 key는 insert intent; PSM name conversion/허용 key kind 미확정 |
| bitmask | named flag 또는 bit-position; get_item_count는 설정된 named flag 수 | unsigned holder + declared bit bound; unnamed bit와 count를 혼동 금지 |
| bitset | IDL/1.3 표준 범위 및 PSM 노출 여부 별도 S05/S08 감사 | bitfield offset/width/holder 후보만; wire/member semantics 미확정 |
| alias | alias identity 유지, 실제 값 접근은 최종 base | base instance 재사용, 별도 중복 값 없음 |

가시 sample index, 선언 index, 실제 storage slot, PSM MemberId는 다른 domain이다. bitmask 가시 count를 모든 bit의 개수로 사용하지 않는다. 기본값이 unknown인 필수값의 생성/clear/union selection/생략 복구는 known 또는 explicit value로 완성되지 않으면 실패. known default와 explicit absent/unknown은 별도 상태. §7.5.2.11.5의 aggregate 비교는 순서 독립이며, default인 required member와 생략된 동일 required member를 동등 처리; 그 외 collection order 관련 map의 unspecified iteration과 equality 관계는 별도 표준 결정 OPEN. alias/enum/bitmask promotion은 assignability와 다른 API 계약.

## 3. Mutable selector 계약 (signature 후보, 구현 없음)

- NativeData와 LoanLease가 같은 내부 access service를 사용한다. Root-only mutation을 LoanLease가 우회하지 않도록 view 권한과 subtree 범위를 먼저 검증.
- resolve_existing(view, selector, address, budget): existing 값만; absent optional, inactive union, out-of-range, 미등록 map key는 주소로 성공하지 않는다.
- resolve_for_write(view, selector, intent, budget): Existing / OptionalCreate / Append / MapInsert / UnionSelect를 별도로 표현. 실제 값 또는 길이를 변경하지 않는다. intent의 storage/layout/parent/generation 및 target kind를 commit 전 재확인한다.
- PSM index/name→MemberId 조회는 기존 항목 또는 예약 intent를 반환할 수 있다. reserved ID는 읽기/loan에서 존재하는 값으로 취급하지 않는다. append index 문언(§7.5.2.11.9의 현재 길이보다 하나 큰 index)과 0-based 관례의 충돌은 S08에서 명시 해결 전 매핑 확정 금지. Native zero-based append 위치는 length이며 PSM 변환과 독립이다.
- 기존 항목을 쓰는 경우에는 duplicate 삽입이 아니며 key 변경은 erase/insert transaction. typed map key를 PSM 문자열로 변환하는 방식은 정확한 허용 domain과 round-trip 규칙 결정 전 OPEN. 이름 조회가 값을 삽입하지 않도록 한다. 예약 table은 별도 bounded resource; 조회 실패/재시도/expiry/reset 계약은 PSM 감사와 함께 확정한다.
- Proposed internal operations: prepare_write, write_scalar, read_scalar_as, read_complex_copy, write_complex_copy, read_collection_as, replace_collection, get_runtime_descriptor, set_runtime_descriptor, resolve_member_id, describe_member_id, publish_mutation. 의미 검증은 기존 TypeView/metadata authority를 참조하며 별도 타입 시스템을 만들지 않는다.
- complex copy는 대상 타입/alias compatibility, root/view identity, capacity 및 loan을 확인한 뒤 candidate subtree에 깊은 값 복사. source/target alias 가능 시 snapshot 후 commit하거나 명시 거부. 선언 타입 호환 범위는 S08 전수 확인 전 OPEN.
- set_descriptor는 존재하는 immutable TypeRef를 변경하지 않는다. 표본별 변경 허용 필드와 metadata의 관계가 확정되기 전 성공하는 API를 제공하지 않는다. get_descriptor는 선언 및 표본 문맥을 투영한 복사; caller descriptor의 실패 보존.

## 4. Promotion, bulk 및 오류

§7.5.2.11.9의 읽기 방향은 declared kind→requested kind, 쓰기 방향은 supplied kind→declared kind이다. unsigned/signed 경계, enum bit_bound, bitmask unsigned bit_bound, Char8/16, Boolean, Byte, Float128을 명시 표로 고정해야 한다. 일반 C++ implicit cast나 CDR numeric conversion으로 대체하지 않는다. 허용된 변환도 표현·범위·문자 제약을 검사한다. Float128은 Windows long double 크기에 의존하지 않는다. Byte의 any 문언 및 enum/bitmask set 유효성의 정확한 범위는 OPEN. R2 내부 ScalarValue variant의 kind와 payload pair를 항상 검증한다.

Bulk public PSM는 컬렉션 값을 전달하는 plural operation이고 native partial-span 읽기는 확장이다. 분리 계약:
- read_collection_as: 대상 배열/sequence의 크기·kind를 먼저 확인, 전체 변환을 candidate buffer에 수행한 뒤 publish. 실패 시 caller output 보존.
- replace_collection: 입력 count를 bound/extent와 비교, 모든 변환 및 budget/loan 검증 후 단일 commit. 배열 길이는 정확히 일치, sequence resize와 원소 대체를 하나로 수행.
- 기존 read_bulk(start,count,capacity)는 native 부분 조회 전용. 필요한 용량과 실제 출력 수 의미, 용량 부족 시 결과 처리의 정확한 Status를 별도 명시한다. PSM inout sequence semantics를 이 API와 동일시하지 않는다.
- nil/invalid input, not-found, stale address, unsupported domain, precondition, exhaustion, bad_alloc, malformed input 구분. PSM 결과 매핑은 각 operation별 규범 및 DDS mapping을 기준으로 결정; 반환 타입 하나에 공통 매핑 강제 금지.

## 5. loan/transaction 및 factory

Loan 상태: Idle → Active → Returned 또는 Revoked. 동일 parent view의 두 번째 direct loan 또는 absent value는 PSM nil. 반환에는 exact parent와 활성 token이 필요하며 wrong parent는 PRECONDITION_NOT_MET(§7.5.2.11.7). Nested child는 parent-view 별로 추적. root destruction/child destruction/nested outstanding 반환 거부/영향 subtree mutation 거부는 R2 lifetime 정책 후보이지 모두 표준의 명시 강제 조건은 아니다. 이를 R1 기존 동작과 비교한다.

Write 상태: Resolve → Validate(타입, bounds, defaults, loan, generation, budget) → Stage(모든 할당) → Publish(no-throw swap/metadata update) 또는 Abort. commit 직전 revision/loan 재검증. 실패 시 target 값·presence·visible order·active token 및 주소 세대 불변; 소비된 work budget은 반환하지 않는다. commit 후 revision advance, 영향 범위 폐기. StagedWrite destructor는 abort, explicit abort 멱등. clone은 independent storage identity, shared immutable layout; active-loan clone policy 아직 parity 필요.

Factory:
- §7.5.2.2.9~.11 및 §7.5.2.10.3~.4: logical singleton, pointer equality 보장 없음, delete 후 재생성 가능. Primitive type과 nil의 delete_type은 no-op 성공. 이전 factory handle 무효화 여부는 구현 재량.
- 후보: factory epoch + registry of live handles; delete_instance는 factory epoch만 advance하고 이미 발행된 owning immutable snapshot 보존. old factory handle 사용은 명시 상태 검사. 데이터 delete/활성 loan의 세부 정책은 norm/기존 parity 감사 후 동결.
- Traditional reference lifecycle와 Modern value/reference/delegate ownership은 서로 분리. API_COMMON은 Status/typed access만 공유하고 공개 PSM signature의 권위가 아니다.

## 6. 검증 매트릭스 (향후 설계 harness/구현 acceptance, 미실행)

| ID | 요구 시험 | 기대 관찰 |
|---|---|---|
| DAT-A01 | 동일 layout의 두 sequence element 및 다른 storage/layout 간 address 사용 | 주소 혼동 없음; foreign/stale 거부 |
| DAT-A02 | optional absent 및 map miss, append 예약 후 read/loan | 값/길이 변화 없음; absent를 값으로 반환하지 않음 |
| DAT-A03 | erase/insert/resize/union 전환, 형제 수정 | old subtree token 무효, unaffected sibling 계약 유지 |
| DAT-A04 | nested loan, 두 번째 direct loan, wrong-parent, 중복 반환, root move/destruction | nil/오류 정확, 권한 및 pin 독립 |
| DAT-A05 | unknown defaults, 명시 초기화, enum clear, key/nonkey clear | unknown 합성 금지, 실패 rollback |
| DAT-A06 | primitive promotion 방향·signed/unsigned·enum/bitmask·Float128 경계 | exact allowlist 및 유효값 검사 |
| DAT-A07 | plural bulk type/길이/capacity/중간 실패, complex self alias | output/target 강한 보장 |
| DAT-A08 | 모든 staging allocation 실패, generation overflow, stale revision | no partial publication; work budget 단조 |
| DAT-A09 | aggregate order/omitted default, array/sequence, map equality | §7.5.2.11.5 및 승인 정책 |
| DAT-A10 | factory delete/recreate, nil/primitive delete, prior snapshot | PSM별 수명·오류 매핑 |
| DAT-A11 | DAT 독립 consumer, Traditional 및 Modern 단독/결합, Windows | native DAT가 CDR/PSM/parser에 의존하지 않음 |

## 7. PSM 규범 자료 및 다음 작업

- Traditional: XTypes 1.3 PDF Annex C + §7.5.2 body + CORBA/IDL applicable mapping. 실제 C++ declarations, sequence mapping, out/inout, local reference ownership, nil, 오류 전수 검증 필요. 182행 원본 inventory 유지; DAT 83행 routing만 정리.
- Modern: 공식 OMG DDS-PSM-Cxx 1.0 formal/13-11-01 및 규범 source archive ptc/12-10-03 (https://www.omg.org/spec/DDS-PSM-Cxx/20121110/sources), API documentation ptc/12-10-04 (https://www.omg.org/spec/DDS-PSM-Cxx/20121110/api-documentation). 공식 목록 https://www.omg.org/spec/DDS-PSM-Cxx/1.0/About-DDS-PSM-Cxx 에서 식별. 압축 아카이브 실제 바이트/헤더/해시 확보 및 전수 비교 미완. 다운로드 가능한 자료 확보 후 확정. Beta PDF나 vendor preview로 대체 금지.
- §7.5.2.9.6의 body/Annex C 누락, equality, bitset, map promotion 등 기존 OPEN 결정 유지. 정확한 대응을 검증하지 않은 operation에는 표준 준수 상태를 부여하지 않는다.
- DCR 반영 순서: PSM 원문 signature 및 오류/수명 inventory → 본 DCR의 state/selector/mutation 선언을 CONTRACTS.md에 동기화 → generate.py 재생성·GCC/Clang 설계 harness → TOBJ/IR/profile/Core와 통합. 선언과 생성 헤더 변경 전까지 G2/G3/G4/G6 모두 OPEN.
- 대안: layout slot을 sample 주소로 재사용하거나 PSM ID를 storage slot로 사용하면 recursive/collection alias 및 stale index 문제가 발생할 수 있어 기각. 모든 읽기마다 문자열 lookup하는 방안도 기각. storage per-instance indexing 비용은 prototype 및 성능 비교 필요. 최종 독립 리뷰와 사용자 승인 전 제품 코드 수정 금지.
