# R2.3 WP04 구현-설계 정합성 점검 (IMPL-019)
기준 설계: 1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4. 소스 점검 기준: d9489d9d27be97ed8f53cde200739d81279461e0. 이 점검은 ChatGPT 자체 정적 소스 검토이며 독립 리뷰, 표준 전수 감사, 컴파일/AST/시험 결과가 아니다. 해당 두 커밋 비교에서 design/r2/contracts 및 CONTRACTS.md 변경 없음. 기준 tree recursive 목록은 truncated=false. 기존 파일명 검색은 클래스 부재의 완전한 증명이 아니므로 아래는 확인된 소스와 설계 차이 위주로 표시한다.

| 계약 | 기존/현재 소스 | 판정과 다음 구현 |
|---|---|---|
| FND_GRAPH/MDL/VIEW: 단일 불변 타입 모델 | TypeArena.hpp, TypeRef.hpp, TypeView.hpp | 같은 TypeRef/arena snapshot 재사용 방향 일치. 모든 그래프 발행/호출자 확인은 별도. |
| DAT LayoutAddress/ValueLayout | StructureSlotLayout, TypedArrayLayout, TypedSequenceLayout 등 | 전용 layout은 재사용 자산이며 공통 immutable graph layout, identity, node/slot/child, root/alias 계약은 확인되지 않음. 공통 ValueLayout 먼저 구현. |
| DAT SampleIndex/MemberId/SlotIndex 분리 | TypeView.hpp, StructureScalarSample.hpp | 분리 유지. IMPL-019 정렬 snapshot, 직접 조회 추가. 범용 DataMemberHandle storage/view/serial/epoch와 selector/write intent는 별도 구현. |
| DAT NativeData payload and control | ScalarSample, StructureScalarSample, Int32/Boolean typed sequence/array, map/union/string | 기존 좁은 shape별 저장 구현. 공통 root authority, compound instance IDs, nested storage, all type shapes는 미완. 별도 영구 엔진으로 중복 유지하지 않도록 기존 codec/typed block/allocator를 공통 payload로 이관 또는 내부 adapter로 재사용. |
| DAT TypedBlock | TypedCollectionReadStorage.hpp | contiguous primitive vector 및 동일 owner allocator 활용. 범용 block kind/width/Boolean canonical, scoped callback, reentry 제한, nontrivial raw output 제한은 미완. |
| DAT LoanLease root revoke | StructureScalarSample::Loan은 State를 strong pin하여 root 파기 후에도 읽고 씀; tests/scalar_sample_test.cpp가 이를 요구. TypedCollectionReadStorage::ReadLease는 root_alive=false로 사용 차단하나 State/값 vector를 계속 pin | legacy 동작이 최종 DAT 설계와 다름. 새 NativeData에서 control과 payload를 분리하고 root 파기 시 payload reset; scoped access만 일시 pin. legacy lease를 최종 LoanLease로 그대로 노출 금지. nested parent suspension, owner/serial/epoch 검사와 read-only/write 권한 구현. 기존 legacy 시험 계약은 통합 migration 때 명시적으로 정리. |
| DAT StagedWrite | TypedCollectionDecodeStage, StructureScalarSample::replace_values_from | 동일 allocator 후보/교체 재사용. 범용 Purpose::Edit/Decode, private seal, authority/revision, poison/abort, allocation-free commit 및 full-frame validation 아직 없음. |
| R23-02/Common budget | SampleStorageAllocator, 선택 control/layout 장부, 개별 steps | allocator 요청 바이트, 실제 생존 기간 원칙 부분 반영. DataAccessLimits 및 누적 OperationBudget 전 경로 공용 계약 미완. Layout/외부 snapshot은 owner payload cap 외부. strict 전체 cap이라고 광고 금지. |
| R23-13 동시성 | 기존 외부 동기화 주석 | 방향 일치, 범용 authority 내 const/loan/stage/reentrancy의 강제 구현 미완. |
| G1/제품 모듈 | cmake/XTypesModules.cmake의 기존 14 legacy INTERFACE 책임 및 adapter | 최종 11 관리 모듈/단일 제품 물리 패키징 WP12 미완. 설계의 logical DAG와 실제 build graph는 동일하다고 판단하지 않음. |

## 진행 방향
IMPL-019의 좁은 조회 최적화는 기존 VIEW/DAT 재사용을 위한 마지막 독립 보정으로 관리한다. 신규 일반 기능은 각 타입별 별도 public Sample/Loan/Stage를 계속 늘리는 대신 승인된 COMMON/ValueLayout/NativeData/LoanLease/StagedWrite 계약으로 수렴한다. 신규 공통 기능은 실제 타입 모델을 참조하고 동일 기존 allocator를 사용한다. 먼저 COMMON 누적 budget과 공통 ValueLayout을 구현하고, 이어서 root/control/payload 및 기존 typed storage 연계를 진행한다. C++17, one product, 11 management modules, pinned dds-cdr, static/dynamic 독립 및 Traditional/Modern 공통 내부 모델 유지. 다른 WP의 완전한 정합성 검토는 아직 수행하지 않았다. WP13에서 전체 42 계약 및 실제 기능/호출자 검토. G1–G7 OPEN; 새로운 독립 리뷰나 시험 합격 주장 금지.

## IMPL-021 후속 정합성
공통 ValueLayout의 실제 코드가 추가되었다. 기존 좁은 layout과 단일 TypeArena를 그대로 유지하며 공통 projection/lookup 및 graph 재귀 연결을 구현했다. Bitset ID 미확정은 DCR-008, 공통 layout 상세와 discriminator는 DCR-007/009. NativeData 및 기존 typed storage 연결은 다음 배치. 설계 계약과 source signature 비교는 정적 검토이며 컴파일/독립 리뷰 미실행.

## IMPL-022 후속 정합성
NativeData 및 ConstBoundAccess의 실제 Boolean/Int32 root 구현. 기존 ScalarSample payload 재사용, control/payload 분리 및 revision/identity 검사. LoanLease 발행/중첩 및 StagedWrite/compound/collection 실행은 미완료. DCR-010~012로 private placement 및 자원/주소/steps 추적. 독립 리뷰 및 컴파일/시험 없음.

## IMPL-023 후속 정합성
NativeData의 narrow scalar payload를 고정 공통 variant로 교체하여 primitive 15종/Enum/Bitmask의 실제 root 저장/접근을 구현했다. 기존 검증/기본값 모델 재사용, 동일 control/owner 유지. DCR-013/014의 저장 표현과 Enum/Bitmask 로컬 정책은 독립 리뷰 대기. 문자열/복합/LoanLease/Stage 및 표준 공개 API와 wire/변환 미완. 실제 컴파일/시험 없음.

## IMPL-024 후속 정합성
기존 문자열 저장 검증/후보 교체 helper를 공유하며 NativeData fixed/text payload 및 동일 owner 장부에 연결. String8/16 root 및 alias default, 읽기/쓰기/복제 구현. DCR-015: 기존 wrapper의 별도 unit 제한과 NativeData owner/work 제한, clone/output 범위 및 STL 회계 검증. 전체 collection/compound/loan/stage/wire 미완. 독립 리뷰/컴파일/시험 미실행.

## IMPL-025 후속 정합성
기존 typed collection vector 표현/allocator 재사용, 공통 NativeData authority 내부 TypedBlock으로 Boolean/Int32 root Array/Sequence 연결. 별도 legacy lease를 생성하지 않고 root compound instance count/ID 및 revision을 통합. DCR-016 기록. bulk/native block callback, indexed initial, 다른 종류와 nested/loan/stage는 미완. 컴파일/시험/독립 리뷰 미실행.

## IMPL-026 후속 정합성
TypedBlock의 모든 고정 scalar holder 저장 및 root Array/Sequence exact kind 접근 확대. owning read_collection_as/replace_collection 및 measure_bulk 실제 구현, 기존 allocator와 단일 authority 유지. DCR-017. raw block/trusted callback, cross-kind, indexed initial, nested compound/loan/stage/wire는 미완. 컴파일/시험/독립 리뷰 없음.

## IMPL-027 후속 정합성
COMMON ByteView 및 DAT exact native block read/write, validate_bulk_request, ConstBoundAccess read를 실제 소스에 연결. 동일 TypedBlock/authority 사용, caller buffer 계약과 restricted-domain 검증, 결과/값 실패 보존. DCR-018 상세 정책 기록. trusted callback/staged fill, nontrivial read_bulk, compound/loan/stage/wire 미완. 컴파일/시험/독립 리뷰 없음.

## IMPL-028 후속 정합성
DAT trusted scoped block read를 실제 코드에 연결했다. 일시 control/payload pin, callback gate 및 root revoke 방어로 기존 root lifetime 계약 유지. DCR-019, 외부 동기화/no escape 전제 및 실제 codec 연결은 미검증. nontrivial raw read_bulk, staged fill, compound/loan/stage/wire는 미완. 컴파일/시험/독립 리뷰 없음.

## IMPL-029 후속 정합성
root Structure의 fixed scalar/optional 슬롯에 공통 InstanceRecord 및 기존 default/검증을 연결했다. 선언 provenance로 상속 멤버의 실제 선언 위치를 보존한다. DCR-020 기록. 단일 root compound에 한정, 일반 nested instance registry 및 text/collection/union/loan/stage/wire 미완. 컴파일/시험/독립 리뷰 없음.

## IMPL-030 후속 정합성
Structure의 scalar/text 슬롯, 원본 선언 default 및 동일 owner 문자 저장을 연결했다. clone은 대상 owner로 명시 복제하며 독립 control을 유지한다. DCR-021 field footprint/allocator/default 검증 대기. nested compound registry 및 collection member/loan/stage/wire는 미완. 컴파일/시험/독립 리뷰 없음.

## IMPL-031 후속 정합성
필수 중첩 Structure의 flat instance registry를 NativeData에 연결했다. ID 기반 접근, 논리 깊이/개수 제한, 다단계 초기값과 기본값, clone 및 bound child 조회 구현. DCR-022. optional compound 동적 생성/삭제 및 collection child, recursive collection, loan/stage/wire 미완. 컴파일/시험/독립 리뷰 없음.

## IMPL-032 후속 정합성
필수 중첩 고정 원소 Array/Sequence에 기존 TypedBlock 및 공통 registry/authority를 연결. mixed selector, bulk/resize/count/clone 및 bound child/scoped 접근 구현. DCR-023 record footprint/move/allocator 검토 대기. optional compound 동적 생성삭제, indexed initial, 복합 원소 collection/loan/stage/wire 미완. 컴파일/시험/독립 리뷰 없음.

## IMPL-033 후속 정합성
StagedWrite의 같은 owner 후보 및 실제 authority/commit/abort/poison/private seal 구현. DCR-024: 전체 후보 방식은 임시이며 affected-container journal, optional compound 및 미구현 shape, 실제 decoder seal caller가 남아 있다. 검증/독립 리뷰 미실행.

## IMPL-034 후속 정합성
Optional Structure/typed collection 생성·삭제와 stage poison/flat registry live count를 연결. DCR-025 tombstone capacity/churn 및 미발행 ID 정책 검토 대기. 다른 compound 및 loan/stage journal 미완. 컴파일/시험/독립 리뷰 없음.

## IMPL-035 후속 정합성
LoanLease의 actual compound chain/owner authority와 relative 접근을 연결했다. DCR-026, 전체 DAT API/legacy mapping 및 다른 저장 shape, stage journal 미완. 컴파일/시험/독립 리뷰 없음.

## IMPL-036 후속 정합성
Core encode/scoped block 및 decode StagedWrite private seal 경계를 Boolean/Int32 bare XCDR2 root에 실제 연결. DCR-027. 일반 wire plan/profile, DAT 잔여 계약/다른 shape/journal 미완. 컴파일/시험/독립 리뷰 없음.

## IMPL-037 후속 정합성
고정 primitive 15종 bare XCDR1/2 및 XCDR2 Enum/Bitmask root scalar를 실제 Core/Stage 연결에 확대했다. DCR-028. 일반 profile/IR 및 미구현 shape/journal/독립 리뷰/컴파일/시험은 OPEN.

## IMPL-038 후속 정합성
공통 BindingDataReference를 실제 NativeData 및 LoanLease에 연결. DCR-029 preview mapping, 전체 표준 API/ABI 및 remaining DAT 미완.

## IMPL-039 후속 정합성
독립 Traditional/Modern preview DynamicData가 COMMON BindingDataReference를 통해 실제 표본 및 대여에 접근. DCR-030, 최종 표준 PSM ABI와 전체 메서드 미완.

## IMPL-040 후속 정합성
String8/16과 내부 DynamicTypeSupport 및 두 PSM preview→Core wire 실행 경계 연결. DCR-031; 일반 SUP_COMMON/registry/IR/profile/aggregate 및 표준 PSM 전체 검증 미완.

## IMPL-041 후속 정합성
FINAL mandatory aggregate leaf plan/size/Core/Stage 및 DynamicTypeSupport route 연결. DCR-032, 일반 IR/profile과 다른 shape/표준 PSM 전체 미완.

### IMPL-042

공통 BindingDataReference에서 실제 declaring TypeRef/MemberView를 유지하는 선언 설명자 조회를 연결하였다. TR/MO 기존 preview projection을 재사용하며 runtime descriptor/표준 오류 및 비용 정책, collection/map/union descriptor는 아직 미완. 이동 원본 nil 처리와 FINAL leaf plan 접근 및 depth 보강. 소스 변경만 반영; 독립 검토와 빌드/시험 대기.
