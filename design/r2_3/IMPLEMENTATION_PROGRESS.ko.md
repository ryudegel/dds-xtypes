# R2.3 implementation progress — owner approved / conditional entry
2026-12-13. Entry review: final_review/INTEGRATED_DESIGN_REVIEW_AND_D1.ko.md. Owner approval recorded; technical scope conditional. Full implementation has NOT completed. No configure/build/compile/test/render/CI started by this session.

| batch | work | production change | commit | status | verification remaining |
|---|---|---|---|---|---|
| IMPL-001 | WP12 / R23-11 / C09 | adapters/dds_cdr/CMakeLists.txt: restrict generated roots, remove stale *.hpp not in exact adapter/detail allowlists before copying | 8a827aae9b949959735b947c955b2c8443ab99d4 | SOURCE_EDITED_NOT_BUILT | configure incrementally after allowlist reduction, compare clean staging, compile leaf consumers, negative include test; no source-tree deletion |
| IMPL-002 | WP05 / R23-08 / C06 | `MinimalTypeObject.hpp`: checked Minimal identifier arms and propagated indeterminate proof; `MinimalXcdr2Wire.hpp`: preserve the checked result after ordinary closure verification. 한글 주석: 지원 arm, 비교 예산, 자식 불확정 및 assignability 단축 조건. | 270c42a0bc5d094a9cb19f1a33a6799b0a8e554c | SOURCE_EDITED_NOT_BUILT | valid direct/nested SCC remains indeterminate, no variant exception; primitive/string/collection/ordinary hash comparison and verified assignability parity at WP14 |
| IMPL-003 | WP01 / WP05 / R23-02 / R23-08 / C05 | Complete evidence의 MD5, 읽기, 정규 재인코딩, exact 비교 및 의존성이 같은 잔여 steps를 사용. `CompleteXcdr2Wire.hpp`, `CompleteXcdr2.hpp`와 기존 fixture에 한글 작업량·실패 주석 추가. | 2fbc89560680f91698da9738dc8c1a757c94f841 | SOURCE_EDITED_NOT_BUILT | 새 alias/sequence 작업량 경계와 기존 Complete 정규 바이트/해시를 WP14에서 검증. 공유 COMMON 계약 및 Minimal 쪽 reset·allocation 계측은 후속. |
| IMPL-004 | WP05 / R23-08 / C02 | `CompleteAggregateValidation.hpp`의 DTO 로컬 ID/이름, 플래그, union label/default 검사를 ordinary root/의존성과 native importer에서 공유한다. wire 전용 include와 설치 목록을 함께 반영했다. 한글 주석과 미실행 범위 fixture 포함. | bc74018f3b6a039f9702b0795b84c980403ad98f | SOURCE_EDITED_NOT_BUILT | raw canonical 왕복, 증거·native 중복 거부, 정상 순서·바이트, leaf include 및 scoped work/할당 확인. 상속 충돌과 해소된 discriminator 도메인은 기존 native 검증 범위. |
| IMPL-005 | WP01 / WP05 / R23-02 / R23-08 / C10 | `CompleteObjectImport::import_annotation`이 code-unit 기반 문자 검증 steps를 유지하고, 명시 기본값을 복제하기 전에 `TypeArenaBuilder` descriptor 장부와 `AnnotationConstant::charge_value`를 재사용해 누적 논리 바이트를 확인한다. `UnionCases.hpp` 직접 include와 한글 주석 보완. | 225a39aa71ef3a1d267c4b876f6d139459912f0c | SOURCE_EDITED_NOT_BUILT | UTF-16 surrogate·누적 바이트·암시 기본값 fixture와 독립 include 컴파일은 WP14. 실제 heap peak와 공개 nil 정책은 별도 미결. |
| IMPL-006 | WP02 / WP03 / R23-08 | `TypeGraphDraft::build_many`와 기존 단일/filtered 발행이 도달 범위, freeze, metadata remap을 공유한다. 입력 순서·반복 ID·owner·실패 시 출력 보존을 명시하고 한글 주석 및 미실행 scope/allocation fixture 추가. | 0c0ab15707e536347028e99c811f5443eb35a05c | SOURCE_EDITED_NOT_BUILT | 단일 호출 parity, 순서/중복/공통 metadata/미정의/foreign root, fail-at sweep은 WP14. BLD_CORE의 누적 COMMON budget/Status adapter는 후속. |
| IMPL-007 | WP03 / R23-08 / C04 | Modern `StructType::make` 선언 목록은 `assign_member_ids`, `add_member` runtime 편집은 기존 `aggregate_insertion`에 연결했다. 독립 plain/single-label preview 및 native `assign_union_branch_ids` 정책 보존. 한글 주석, 소스/공개 진입 fixture 추가. | cd5ded5d945854a2b55190dfdd68f0890187ce9f | SOURCE_EDITED_NOT_BUILT | `[9,2,implicit]`·상속 마지막·기존 runtime max·명시/hash 충돌 및 설치 소비자. 공개 HashId/전체 ABI 검증은 후속. |
| IMPL-008 | WP03 / R23-08 / C07 | `TypeBuilderCore`의 ID/default/range가 `TypeGraphDraft::member_edit_target`을 직접 사용한다. 기존 `annotation_owner`가 StructMember/UnionBranch에서 같은 alias 해소를 수행했으므로 union ID 오동작으로 분류하지 않는다. 타입별 로컬 검사·base 충돌·주석 site 검증을 보존하고 alias/union/공유 base·실패 fixture 추가. | d405e87f09d889432cbb983470a1d5a93f4645a3 | SOURCE_EDITED_NOT_BUILT | alias 및 base/union 실패·발행 parity는 WP14. 직접 draft setter의 최종 타입/범위 검사는 발행에 남고 builtin transaction은 기존 경계를 따른다. |
| IMPL-009 | WP04 / R23-02 / R23-06 | Int32·Boolean sequence exact payload를 private `TypedSequenceDecodeStage`에 준비하고 codec 반환 뒤만 검증 완료 후보를 원래 owner에 교체한다. CDR 및 typed layout 재사용, 동일 allocator의 old+candidate 청구, loan 재확인, 한글 주석·미실행 공개 진입 fixture. | d4651ae4dee4d2074ea2263cbf459778a28112e3 | SOURCE_EDITED_NOT_BUILT | 잘못된 마지막 Boolean, trailing bytes, loan, snapshot 및 old+candidate 예산 실패. Framed/arrays 및 일반 DAT/COMPILE stage는 후속. |
| IMPL-010 | WP04 / R23-02 / R23-06 | Int32·Boolean 배열의 exact decode에 직전 typed 후보 수명·owner allocator·loan 확인·검증 후 발행을 적용했다. 배열 extent 및 값 검사는 기존 경로. 배열/시퀀스 미실행 fixture와 한글 주석을 한 테스트 타깃에 정리. | b66db77f24b366f0c47493bae26e1c303a7761a7 | SOURCE_EDITED_NOT_BUILT | fixed extent·snapshot·loan·flat 순서·비정규 Boolean·동시 보관 예산, 기존 sequence parity. Framed/범용 DAT는 후속. |
| IMPL-011 | WP04 / R23-02 / R23-06 | `StructureScalarSample::replace_values_from`이 기존 owner allocator로 대상의 선언 속성과 원본의 현재 값/optional 존재 상태를 준비한다. 기존 snapshot·loan 검사와 swap 경계를 유지했다. 한글 주석·미실행 기능/할당 실패 fixture. | 6eacbb88fe708973abdcb00297e79a709f960be7 | SOURCE_EDITED_NOT_BUILT | same snapshot·optional 부재/false·clear 기본값·양쪽 대여·할당 실패, 그리고 기존 단일 필드 동작을 검증한다. 범용 stage·복합 loan은 후속. |

## WP04 Int32 Map 소스 점검 · 구현 변경 없음

기준 `6eacbb88fe708973abdcb00297e79a709f960be7`. `Int32MapSample::checked_entry`가 owner·key·serial을 확인한 후에만 read/write/erase가 접근한다. 삭제 후 같은 key를 삽입해도 serial이 진행하므로 기존 핸들은 거부된다. `insert`는 중복·크기·serial 한도를 검사하고, `SampleStorageAllocator`의 rebind가 공유하는 byte 계정으로 실제 노드 요청을 차감한다. 할당 실패 시 차감이 복원되고 serial은 삽입 성공 뒤에만 변경된다. 정적 소스 확인 범위에서 추가할 수정이 확인되지 않았다. 일반 map/복합 loan, stdlib별 allocator 계측, stale/foreign/insert-failure fixture는 별도이며 이 점검은 구현 완료로 세지 않는다.

## WP04 Int32 union 값 보존 fixture · 제품 코드 변경 없음

기준 `f1848f80b3727136941ec6cbe65604e3c4b5ee94`. `Int32DiscriminatedUnionSample::select/write_branch`의 기존 검증과 대입 순서를 검토했다. 같은 가지의 값 유지, 활성 가지가 없는데 값을 전달하는 경우, 다른 branch ID로 쓰기, Unknown 기본값 실패에서 discriminator 및 값이 보존되는 단일 fixture를 `tests/scalar_sample_test.cpp`에 추가했다. 이 fixture는 실행하지 않았다.

Next: WP04 `BasicStringSample::assign` and `clear`. Audit UTF-8/UTF-16 units, Unknown default, and retained/candidate allocator failure; start only after remaining account usage is confirmed. No configure, build, compiler, test, or CI has run. Existing 11 groups remain authoritative; all required WP01–WP12 implementation rows must be implemented or have an explicit reviewed exclusion before WP13 complete and first compile. P0 local admission and own ABI contracts remain open where noted; do not generate unreviewed stubs and call them complete. No global redesign or repeated owner approval needed for ordinary approved implementation scope. Main, pinned dds-cdr unchanged. User wanted design then implementation then compile then module tests then integration; preserve.

## WP04 문자열 단위와 실패 보존 fixture · 1개 배치

부모 `e95e4b8a8feb5ef69bb81ead9585bad71b49a0c4`. `BasicStringSample::assign/clear`의 기존 UTF-8 옥텟/UTF-16 코드 유닛 검증과 같은 allocator 후보-교체 방식을 유지했다. UTF-8 멀티바이트·UTF-16 surrogate unit 경계, Unknown alias 기본값 및 UTF-16 저장 한도 초과 시 값 보존 fixture를 `tests/scalar_sample_test.cpp`에 추가했다. 제품 소스 변경 없음. 컴파일·시험·CI 미실행. 다음은 WP04 typed scalar/collection에서 기존 `SampleStorageAllocator`의 old+candidate 요청 바이트 회계와 일반 DAT Edit/DecodeStage의 실제 할당 위치를 연결하는 범위다. 기존 구체 fixture나 codec을 반복 작성하지 않는다.

## WP04 typed 컬렉션 소유자 장부 연결 · 소스 수정, 미컴파일

부모 `8a64650be5dd2dd9f748866f2c96c5a655289f89`. `TypedCollectionReadStorage::AccountedState`는 명시적으로 전달된 기존 owner allocator를 재바인딩해 제어 블록과 값 벡터를 같은 요청 바이트 장부에 넣는다. 기존 생성 경로는 payload-only 한도를 그대로 보존한다. `SampleStorageAllocator::requested_bytes()`는 같은 장부의 순간값을 제공하고, 미계측은 `nullopt`로 분리한다. 동일 allocator의 기존 값·후보 동시 청구, 후보 실패/초과시 원복, root 파기 뒤 pin의 청구 유지/해제 fixture를 추가했다. 컴파일·시험·CI 미실행. 실제 RSS, CDR·메타데이터·일반 DAT 전체를 제한한다고 주장하지 않는다. 다음은 명시적 한도를 실제 primitive typed array/sequence 생성에 전달하고, strict 정책에서 누락된 요청을 구분하는 작업이다.

## WP04 원시 배열·시퀀스 제어 블록 한도 연결 · 소스 수정, 미컴파일

부모 `23bb58d90ac184a81c034c9c506308ef4eb2a9e0`. `TypedArrayLimits`와 `TypedSequenceLimits`의 명시 `account_control_block` 플래그를 Int32·Boolean 배열(초기값/기본값)과 시퀀스 생성에 연결했다. 기존 3개 필드 초기화와 기본 모드는 원소 저장만 청구한다. 새 모드는 유한 `storage_bytes`를 요구하며 하나의 기존 장부에 제어 블록과 원소·교체 후보가 함께 청구된다. 네 종류 생성/거부/기존 모드와 대표 쓰기 미실행 fixture를 기존 CDR adapter 시험 소스에 추가했다. 컴파일·시험·CI 미실행. layout, CDR scratch, 일반 DAT의 control/metadata까지 전체 제한하는 모드는 아니다. 다음은 `StructureScalarSample`의 기존 소유자 allocator에서 제어·layout·필드·교체 후보의 계정 경계를 확정하고 격리하여 연결하는 작업이다.

## WP04 StructureScalarSample 선택형 control + field 회계 · 소스 구현

부모 `c0d289fd5f7a8c70ada4513d153856353e15b879`. `StructureSampleLimits::account_control_block`를 고르면 기존 allocator rebind 및 allocate_shared로 State/제어 블록과 필드·교체 후보를 같은 유한 장부에 청구한다. clone은 원래 모드와 한도를 가져오되 독립 계정을 만든다. 기본 모드는 기존 payload-only다. 불변 `StructureSlotLayout`과 내부 테이블, 장부 객체 및 CDR scratch의 별도 할당은 미계측이다. 한글 주석과 빈 구조체 zero quota·한도 누락·clone/교체 미실행 fixture를 추가했다. 컴파일·빌드·시험·수동 CI 없음.

첫 후속은 `StructureSlotLayout` 생성자의 owner chain·slot vector·ID lookup table 할당 위치와 C++17 allocator 전달이 가능한 경계를 확인하는 일이다. 이 세션은 사용자 지정 10% 중단 기준을 적용하며, 상시 지침은 그대로다.
