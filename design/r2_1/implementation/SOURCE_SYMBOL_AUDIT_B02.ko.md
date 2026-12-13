# A14-B02 — typed collection owner / allocator / Loan 소스 감사

부모 `bd047fd44d15ca543fb953f0c2e2d8a7df0f2c19`. 9/9 실제 본문 및 인벤토리 blob 일치. [심볼 장부](SOURCE_SYMBOL_AUDIT_B02.tsv). A14-B01 codec 호출 경계에서 미확인했던 실제 DAT replace owner 확인. 수동 declaration inventory 172행 (STRUCT 3, FIELD 30, CLASS 13, METHOD 107, ALIAS 15, CLASS_TEMPLATE 2, ALIAS_TEMPLATE 1, FREE_FUNCTION_TEMPLATE 1). 전방 선언/암시적 특수 멤버/람다/친구 선언은 독립 구현으로 세지 않음; 삭제된 특수 멤버는 명시 선언으로 기록. 전체 AST/ABI 또는 시험 증거 아님.

## 보존할 기존 구현
- TypedArrayLayout / TypedSequenceLayout: TypeRef/element kind, checked index/extent, effective size 및 growth limit. 고정/가변 인덱스 domain 분리. Int32/Boolean 공통 layout 재사용.
- TypedCollectionReadStorage의 State/ReadLease: 단일 active read lease, root_alive/serial 체크, move/RAII return, owner mismatch 거절. root 파괴 후 pin은 payload를 유지하지만 접근은 무효. TypedSequenceReadStorage는 SampleIndex alias이며 신규 저장 엔진이 아님.
- SampleStorageAllocator는 동일 account rebind, count*sizeof(T) overflow 확인, 실제 allocate 전 reserve, exception refund, deallocate refund. replace_sample_storage는 old + candidate의 동시 용량을 같은 account에 charge하고 read 성공 후 swap. 4 typed preview의 실제 replace 경로는 이 helper를 호출. Boolean은 후보 검증 후 publish; 고정 배열 count 및 sequence size cap 검사. reader throw 시 기존 값 유지(유효한 동기 nonreentrant 내부 호출 계약 한정).
- Boolean/Int32 배열·시퀀스는 연속 typed block, ScalarSample default, copy/read/write/resize, loan을 구현. Bool은 canonical byte 저장. 기존 코드를 독립 preview 및 parity oracle로 유지하고 공통 layout/allocator/staging 원리를 범용화. 4개 preview 객체를 새로운 owner 내부에 통째로 중첩하지 않음.

## 신규/보강 대상과 남은 계약
| ID | 직접 확인한 한계 | 승인 후 처리 |
|---|---|---|
| B02-01 | preview storage별 독립 State/allocator; optional 무제한 허용; allocator limit()만 제공 | single root account, 모든 retained payload/record/journal rebind, actual used/peak snapshot 및 typed error; allocator/control block overhead 별도 |
| B02-02 | lease는 단일 read 전용, root_alive/serial; atomic byte counter 외 sample state 동기화 없음 | 기존 preview 유지; generic owner identity/revision, nested read/write authority와 revoke, external synchronization |
| B02-03 | mutable_values 내부 vector ref 및 read callback은 포인터/참조 직접 반환만 차단; capture/side effect/간접 view escape, 재진입 강제 방지는 없음 | private checked access, no escape/reentry; root read/stage/loan scope를 검증하는 wrapper. 새 public raw pointer API 금지 |
| B02-04 | replace_sample_storage는 동일 allocator candidate+swap, 별도 root revision 및 stage poisoning/journal 없음 | affected-container staging + bounded journal; 모든 validation/alloc 선행, no-throw publish 및 stale/reentry 차단. 기존 helper를 typed block reference로 사용 |
| B02-05 | preview의 scalar copy/resize/loan은 해당 타입 범위; recursive values/compound/map/union/optional 전체 지원 아님 | 일반 ValueLayout 및 NativeData, nested compound slots/IDs 및 selector, no per-element heap for primitives |

B02-01~05는 기존 [DAT 설계](COMPOSITE_DATA_DETAIL.ko.md) / [resource 계약](RESOURCE_FAILURE_CONTRACT.ko.md)의 이관 근거이지 신규 중복 기능 요구나 실제 재현된 실행 결함이 아니다. 기존 호출자 계약 아래 관찰한 소스 동작과 범용화 미결을 구분한다. Core/제품/CMake 변경 없음. 컴파일/시험/CI 없음. D1 NO-GO.

## 다음
A14-B01 11 + B02 9 = 20/47 완료. 잔여 신규 14 + 변경 13 = 27. 다음 DAT BasicStringSample/String8Sample/String16Sample, Int32MapSample/Int32DiscriminatedUnionSample 및 변경 ScalarSample/StructureScalarSample; 이후 TypeObject/모델 등. 기존 carry-forward 382 기록과 신규 장부 중복 합산 금지. G1–G7/ABI/원본 리뷰/활성 diagrams 미결.
