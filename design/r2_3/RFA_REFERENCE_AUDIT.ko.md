# RFA-003-pre — 기존 main 및 DynamicType 역추적 감사 (PARTIAL)
 
- 기준 active `8ebdd939943c7f140e3bee07e9d761b7d133f09f`; 승인 설계 `1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4`; main `465a1db1800869249ad7a7a0b8fae80d394e8c0a`; DynamicType `8cb26cde218ff5fbc67a12ca5886a5c6e9c62d91`; dds-cdr `f9363e7a68124da5746da2ca1a2cc6383116c353` (고정, 수정 금지).
- 본 배치는 RFA_RESTART §6.1 선행 감사의 실제 산출물이며 제품 변경이나 전체 함수 감사 완료가 아니다. 이전 원장 163개의 역사 후보 및 159개 현행 제품 파일 유지. 단순 확장자 필터 160개에서 외부 consumer fixture `adapters/dds_cdr/complete_binding_consumer.cpp` 1개 제외.
- 고정 Git tree의 main 23개 및 DSS 핵심 4개 본문을 fetch_file로 전체 수신하고 UTF-8 byte count를 tree와 비교하여 27/27 일치했다. 각 원장 FILE 행에 경로/commit/blob/bytes/lines를, 후보 행에 source line과 짧은 lexical 증거를 기록한다. 로컬 Git 해시 재계산, AST, 매크로 전개, overload·scope 정규화, 전체 호출자/실행·표준 적합성 검증은 하지 않았다.
 
| 원장 | 실제 파일 | lexical 후보 | 상태 |
|---|---:|---:|---|
| [A](RFA_REFERENCE_SYMBOLS_A.tsv) | 9 | 314 | OPEN_MANUAL_MAPPING |
| [B](RFA_REFERENCE_SYMBOLS_B.tsv) | 9 | 351 | OPEN_MANUAL_MAPPING |
| [C](RFA_REFERENCE_SYMBOLS_C.tsv) | 9 | 875 | OPEN_MANUAL_MAPPING |
| 합계 | 27 | 1540 | PARTIAL |
 
후보 추출은 문자열/주석 마스킹 후 행 시작의 함수 유사 표현, class/struct/enum/using 선언 패턴이다. 호출문(예: std::memcpy), forward declaration, 반복 alias, 템플릿/다중 행/연산자 누락 등이 포함될 수 있다. 이 숫자는 실제 클래스/메서드 수가 아니다. 각 행의 candidate_contracts는 인계 문서 기반 파일 단위 후보로서 함수별 매핑 결과가 아니다. 잘못된 후보는 NOT_DECLARATION으로 구분하고 누락 선언은 추가하며, scope/signature/알고리즘/actual implementation/표준 조항/중복 및 disposition/검증 상태를 수동 확정한다. GEN은 보류이며 DSS 전용 SHM/UDP/@cond 등은 제외한다.
 
## 실제 소스 기반 선행 판정 — WP04 Union
 
| 기존 구현/함수 | 실제 현행 구현 | 승인 책임 | 방향/판정 |
|---|---|---|---|
| main DynamicData.hpp L103–135 active_union_member_id / get_union_discriminator_as_int64 / set_union_discriminator | NativeData.hpp L565–589, L3021–3063 | DAT, VIEW, API_COMMON | discriminator 및 active branch를 공통 authority에 보유하는 개념만 참고. main은 다른 branch일 때 기존 values_를 먼저 erase하고 이후 기본값을 채우므로 강한 실패 보존의 근거로 사용할 수 없다. |
| main DynamicData.hpp L238–259 set_member_variant | NativeData.hpp L2958–3019 write_union_instance/publish_union_local | DAT | main의 직접 values_ 대입을 복제하지 않는다. 현행은 branch/discriminator 검증, local field candidate, 회수 budget 선검증, 최종 publish. 의미 및 회수의 전체 증명은 OPEN. |
| main DynamicData.hpp L607–644 discriminator 변환 / label 검색 | NativeData.hpp L2839–2859 union_branch_for 및 TypeArena UnionCases | MDL, VIEW, DAT | 하나의 label authority 유지. 별도 Union label 저장소 금지. 실제 kind/range/default 검증은 별도 판정. |
| Int32DiscriminatedUnionSample.hpp L17–61 constructor, model_type/discriminator/item_count/active_branch/read_branch/select/write_branch | NativeData.hpp L565–589, L2958–3113, DAT NativeData::read/write/item_count/select_union 및 layout | DAT | 전용 Int32 owner 제거 후보. 기존 class의 same-branch 보존, no-active + supplied 거부, 비활성 branch write 거부, Unknown default 실패를 공통 fixture로 이관. 기존 exception API를 공용 Status API로 기계적으로 바꾸지 말고 실패 의미 및 구체 Status를 확인. |
| ScalarSample.hpp L10–13, L26–31 friend/forward declaration | NativeData가 자체 고정 scalar 검증과 owner 사용; ScalarSample의 다른 caller 잔존 | DAT | union friend와 forward declaration만 해당 이관 시 제거 후보. ScalarSample 자체 삭제는 collection/key/loan 등의 잔여 caller 감사 전 금지. |
| DSS CDynamicInstance.cpp L74–77 Impl / registry/schema/values; L3216–3227 optional/clear/field 조회 forwarding | NativeData.hpp / ValueLayout / TypedBlock | DAT, VIEW | 하나의 native value authority와 private 구현 책임 배치 참고. string key map, raw schema pointer 및 proxy/SHM 의존을 그대로 복제하지 않음. DSS CdrStream 자체 byte engine은 CDR 경계 중복이므로 재사용 대상 아님. |
| DSS CTypeRegistry.cpp L79–82 Impl; 헤더/CPP 분리 | TypeArena.hpp, TypeView.hpp, parser 및 builder 경계 | MDL, VIEW, BLD_CORE, BLD_SCOPE | 구현 은닉과 책임 응집 참고. 별도 mutable registry/두 번째 TypeArena/제품 전용 binary cache 도입 금지. 실제 함수 매핑 OPEN. |
 
### RFA-003a 시험 이관 체크리스트 (작성 예정; 미실행)
 
기존 `tests/scalar_sample_test.cpp` L23–52의 fixture: Int32 discriminator 1,2 -> MemberId 5, 3 -> MemberId 7 (Unknown default), no-active 4. NativeData의 실제 `write_union_branch({},5,{Kind::Int32,int64_t{1}},{Kind::Int32,int64_t{42}},budget)` 및 `select_union`을 사용한다. `ValueLayout::compile`, `NativeData::create`의 초기 discriminator와 `InitialValues` 경로를 실제 확인하고 root fixture 구성. 확인 사항:
 
1. 1→2 같은 branch에서 값 42 및 MemberId 5 보존, discriminator만 변경.
2. discriminator 4와 명시 값 제공/branch id 불일치는 기존 상태 유지. 일반 no-active 선택 성공과 구분.
3. 3의 Unknown default 선택 실패: 이전 discriminator, branch, 값 및 revision 유지. `prepare_field_default`의 실제 Status를 확인하여 구체 expected 설정.
4. 잘못된 branch에 대한 일반 write 및 explicit branch write의 계약 차이 확인(기존 write_branch 의미를 분리해서 보존). `ConstBoundAccess`로 실패 후 기존 revision 유효함을 확인.
5. 기존 80KB sibling/owner cap/loan/stage fixture 보존, native_data_test의 기존 사례와 중복 피하기. RFA-002b 303 경로 caller 원장과 변경 후 직접 lexical 검사, CMake 소유 갱신. 외부 사용자/AST 및 실행 검증은 OPEN.
 
## 이후 WP 매핑의 현행 실제 경로 탐색 기준
 
활성 트리에서 확인한 경로의 basename만 기재한다. 개별 구현 동일성 또는 삭제 가능 판정이 아니다.
 
| 책임 | 현행 경로 후보 | 검증 방향 |
|---|---|---|
| MDL/VIEW/BLD | detail/TypeArena.hpp, TypeView.hpp, DescriptorConstruction.hpp, DescriptorComparison.hpp, DescriptorContext.hpp, DescriptorProperties.hpp | 단일 TypeArena, annotation/default/scope 책임 응집, 승인 계약 기준으로 중복 여부 |
| DAT | detail/NativeData.hpp, TypedBlock.hpp | native 저장/loan/owner/실패/typed bulk, 전용 sample 이관 |
| TOBJ/TYPEID/TW | detail/TypeObjectDto.hpp, MinimalTypeObject.hpp, TypeObjectImport.hpp | normative DTO와 CDR 실제 wire 분리 |
| COMP/IR | detail/WireSchema.hpp, SerializationIR.hpp | IR의 WireSchema 의존 유지, ValueLayout 직접 의존 감사 |
| DYN/STAT/SIZE | adapters/dds_cdr/DynamicCodec.hpp, FixedScalarKeyHash.hpp, detail/KeyHash.hpp | dds-cdr 실제 Core 호출, static DAT 비의존 |
| FRONT | detail/IdlTypeParser.hpp, TypeParser.hpp, frontend/xml/XmlTypeSource.cpp | 동일 semantic builder, XML 의존 격리 |
| LOOK/REGISTRY | detail/TypeLookupDto.hpp, TypeLookupStore.hpp, TypeRegistry.hpp | participant registry 단일 authority |
| SUP | adapters/dds_cdr/DynamicTypeSupport.hpp, DynamicExecutionTypeSupport.hpp, StaticTypeSupport.hpp, detail/TypeSupport.hpp | 중복 support identity 제거 후보, 공개 PSM/ABI OPEN |
 
표준 근거 기준은 기존 DDS-XTypes 1.3 §7.2/7.3/7.4/7.5/7.6 및 승인 42개 계약이다. 이번 배치에서 normative 원문/벤더 byte 검증을 재실행하지 않았으므로 각 함수의 표준 적합성은 OPEN. 첨부 1.4 beta를 1.3 baseline에 혼입하지 않는다. 현재 RFA_RESTART §6.1에 따라 의미 감사 먼저, RFA-003a 제품 변경은 이후. 제품 159개 그대로. configure/build/compile/test/CI 실행하지 않음. 독립 리뷰 요청 패키지는 구조 정리 이후, Gemini/Claude 결과 미수신.

## RFA-003a — Union 전용 구현 실제 제거

기준 `17fd5e140e236e9571d917b7382477eaf9143d8d`. 제품 파일 집계 159→158, detail 104→103. 기존 RFA-002b 303 경로 직접 lexical 감사 이후 마지막 제품 커밋 `55045cdf`에서 본 부모까지 compare 결과 문서 변경만 있었다. 삭제 대상 및 알려진 참조 경로(ScalarSample.hpp, scalar_sample_test.cpp, XTypesModules.cmake)를 직접 다시 읽고 후보 변경 후 식별자가 남지 않음을 확인했다. 전체 신규 AST/동적 include/외부 고객 검증은 아니다. 실제 tree delta는 삭제 1, 수정 4이며 NativeData 본체 변경은 없다.

| 기존 함수/책임 | 이관 경로 및 실제 소스 근거(부모 기준) | 상태 |
|---|---|---|
| constructor / model_type | NativeData::create / ValueLayout::compile 및 layout의 TypeRef (NativeData L100–109, 4371–4409, 4412–4485) | 기존 명시 초기값을 InitialValues로 전달. 초기 discriminator는 expand_initial_prefixes L4240–4259, branch 값은 apply_initial_values L4308–4316. fixture 미실행. |
| discriminator / active_branch / item_count / read_branch | NativeData::read L146–176, union_active_member L565–572, count_instance L954–969, read_field L1407–1426 | MemberId와 selector를 사용; no-active count=1, 활성 branch count=2. fixture 미실행. |
| select / supplied value | select_union L582–589, write_union_branch L573–580, verify_union_branch L2928–2943, select_union_instance L3032–3112 | 동일 branch 값 유지, no-active와 명시 값 불일치 구분. publish_union_local L2986–3019가 검증 후 발행. |
| write_branch | NativeData::write L180–216, write_field L1428–1433 | 비활성 branch는 NotFound, 일반 쓰기는 활성 branch만; 전환+값 쓰기는 별도 공통 호출. |
| Unknown default 및 예외 | prepare_field_default L3231–3265, FixedScalarStorage::default_value L85–130 | InsufficientInformation, 기존 예외 기반 내부 prototype API 유지하지 않음. 초기값 누락 생성 실패에서도 기존 root 보존 확인 fixture 추가. |
| revision/owner | NativeData same-owner publish, ConstBoundAccess | 실패 후 기존 bound read 유효, 성공 후 stale Precondition 검사 추가. 기존 large sibling/loan/stage 시험은 유지. |

기존 main의 L103–135, L238–259, L607–644 책임 비교는 RFA-003-pre 기록 유지. 승인 DAT의 NativeData, ValueLayout, selector 기반 접근 및 단일 authority를 채택하며 자체 Union 저장 클래스/새 adapter/새 CDR은 도입하지 않는다. XTypes 1.3 §7.2/7.5 및 Annex C는 추적 대상이며 이번에는 normative 원문 전수 적합성 검토를 완료하지 않았다. Unknown은 현행 내부 metadata 상태이며 공개 PSM 매핑 확정 주장 없음. 기존 테스트의 1→2, 4+명시 값 실패, 비활성 7 쓰기 실패, 3 Unknown default 실패 조건을 이관하고 성공적인 명시 값 쓰기 및 no-active를 추가했다. 제품 158개. DCR-376 PENDING. 전체 함수별 audit는 OPEN; 다음 collection 책임 범위의 수동 매핑과 제거 진행. 테스트/컴파일/CI 미실행.

## RFA-003b — primitive collection 책임별 역추적 및 실제 이관

| 기존 책임/소스 | 현행 공통 구현 및 결정 |
|---|---|
| main PrimitiveCollectionAccess.hpp::set_values (정확한 primitive kind, array extent, sequence bound, per-element variant) | 정확 kind/bound 선검사 개념 참고. TypedBlock 연속 typed storage 및 NativeData bulk를 사용하고 별도 variant 원소 vector 또는 전용 sample 복제 금지. |
| DSS CDynamicInstance.cpp L3252–3278 set_bool_array/set_int64_array/set_uint64_array/set_double_array/resize_sequence | 외부 입력과 내부 저장 분리 및 공통 resize 개념 참고. DSS path/SHM/cond/자체 CDR 엔진 미이관. |
| 4 sample constructors/read/write/append/resize | NativeData::create/resize/read/write 및 TypedBlock::initialize/resize/read/write, common InitialValues, same-owner limits. 전용 class와 3 전용 layout/storage helper 삭제. |
| TypedArrayLayout::flatten/position | 기존 TypeView.hpp L576–635 ArrayIndexLayout::flatten/contains, ValueLayout immutable dimensions/extent, IndexSelector 사용. 별도 layout 불필요. |
| 4 dynamic bindings encode/decode_exact/require_sample + sample scoped access + stage | DynamicCodec.hpp L22–154 PrimitiveWirePlan, L1132 이후 DynamicEncoder, L1613–1673 DynamicDecoder, NativeData L5724 이후 begin_stage/bind_read. pinned Core를 호출하고 동일 layout identity/whole extent/Boolean canonical 검사 및 staged publication 유지. |
| 구형 optional account_control_block / byte cap 및 legacy range loan | 승인 DAT DataAccessLimits/Usage와 실제 same-owner control/payload/candidate 회계로 단일화. root range lease 대신 활성 stage 배타 접근과 실제 strict descendant read-only loan 중 decode 거부/보존 시험. 기존 구형 lease API의 기능 동등성 주장 없음. |
| static codec | PrimitiveArrayXcdr2/PrimitiveSequenceXcdr2 및 typed alias 4개는 DAT 비의존 static leaf; 추후 caller 및 static isolation 감사 후 정리. 이번 변경 없음. |

근거: 실제 main PrimitiveCollectionAccess.hpp 전체, DSS forwarding 및 active sample/Binding/layout 11개 본문, 공통 DAT/DYN 계약과 NativeData/TypedBlock/TypeView/DynamicCodec 실제 함수. XTypes 1.3 §7.2/7.4/7.5의 추적 대상이며 전체 normative 원문 적합성은 OPEN. 기존 prototype의 type snapshot을 현행은 더 강한 immutable ValueLayout identity로 검사한다. Primitive fixture에서 4종 × 2 endian = 8개 경우를 작성하고 primitive array flat/sequence count를 독립 기대 바이트로 비교한다. 실제 owner cap 시험은 초기값 scratch peak와 final allocation을 혼동하지 않도록 동일 default 생성 + resize + scalar write 경로로 baseline/capped 구성. 이전 RFA-003a의 DataAccessLimits 첫 필드가 max_live_instances임을 재확인하여 Union root 생성 cap 0→1 수정. 독립 컴파일 및 실행 검증 미실시.

실제 소스 delta: 11 삭제, primitive_collection_decode_test.cpp/ native_final_aggregate_codec_test.cpp/ native_data_test.cpp/ XTypesModules.cmake 4 수정. TypedCollectionReadStorage와 ScalarSample/StructureScalarSample은 아직 사용 중으로 유지. 147 제품 파일 목표 감축 현황; 50 이하까지 97개 추가 순감축 필요(기능·계약·격리 우선). 모든 source 파일의 함수별 감사 완료 아님. RFA-003c 이후 남은 legacy storage/helper 제거부터 진행.

## RFA-003c — 실제 저장소/후보 의존 정리

| 기존 책임 | 현행 공통 구현 및 판정 |
|---|---|
| TypedCollectionValues<T> alias (legacy header L16–17) | TypedBlock::Values<T> private, 동일 std::vector<T,SampleStorageAllocator<T>> 타입. NativeData::read_typed_block는 friend로 동일 타입을 조회. 별도 전역 alias/header 불필요. |
| TypedCollectionReadStorage::State/ReadLease/loan_read/return_loan | NativeData StorageState, LoanLease, ConstBoundAccess, scoped block read. 구형 long-lived payload pin과 승인 DAT strict-descendant loan은 동일 계약이 아님. 제품 caller 없음; legacy 클래스 제거. |
| TypedCollectionDecodeStage constructor/commit | 실제 StagedWrite와 DynamicDecoder 사용, 동일 owner에서 후보 생성/검증/발행. 구형 전용 class 제거. |
| SampleStorageAllocator/MemoryResource/prepare_sample_storage | 실제 TypedBlock/NativeData/StructureScalarSample 등 caller 존재. 유지. 기존 allocator의 shared account/rebind 및 PMR 수명/정렬과 후보 실패 시험 유지. |
| main PrimitiveCollectionAccess::set_values | 정확 타입, extent 및 bound 개념 참고. per-element variant vector를 복제하지 않음. 현행 typed storage 유지. |

기존 RFA-003b 이후 제품 참조는 TypedBlock 및 NativeData의 alias와 scalar_sample_test의 prototype fixture. 기존 303 경로 감사 이후 변경 경로의 compare 및 관련 생존 파일 직접 검색, 수정된 5개와 삭제 1개 tree 확인. AST/외부 caller/동적 include 검증 미완료. allocator 직접 fixture는 공유 소유가 실제 charge를 보존하는 조건을 검사하되 DAT loan과 혼동하지 않는다. 실제 NativeData fixture에는 stage allocation failure sweep, 부분 fill callback이 값을 쓴 후 Malformed 반환 시 poison 및 commit 거부, abort 후 실제 owner charge/값/기존 bound revision 유지, 성공 commit_checked 후 새 값 및 stale revision 확인을 추가했다. 기존 nested collection loan/codec 실패 fixture 유지. 시험 미실행. 별도 CDR/새 wrapper/공용 타입 복제 없음.

### 다음 실제 실행 비용 최적화 후보

현재 DynamicDecoder::decode_exact(primitive root)에서 count/extent 검증 후 NativeData::begin_decode가 begin_stage를 통해 기존 payload를 clone하고, TypedBlock::clone_from가 기존 전체 원소를 assign한다. 이후 StagedWrite::prepare_collection은 count가 다르면 resize하고 fill_collection_block이 새 입력으로 채운다. 완전 대체 decode에서 기존 원소 복사와 후보 성장 시 추가 할당·복사가 불필요할 가능성이 있다. 다음 배치는 root primitive exact decode에 한정하여 same-owner fresh candidate의 안전성/지원 kind/extent/Unknown default/strict loan/epoch/cumulative budget/실패 poison과 Core callback 검증을 확인한다. edit/graph/complex path 전체를 일괄 변경하지 않는다. 작은 payload/80KiB 이상/큰 기존 값→작은 값/작은 값→큰 값, owner cap, malformed/Boolean invalid, allocation failure, 성공/실패 revision을 시험하고 향후 동일 환경 benchmark로 old clone copy량·할당·peak owner bytes·시간을 비교한다. 이번 배치에서 이 실행 경로는 변경하지 않았다.

## RFA-003d — primitive root exact decode 실행 경로 최적화

부모 소스에서 DynamicCodec.hpp L1613–1683 exact decode, NativeData.hpp L4602–4630 clone_payload 및 L5724–5747 begin_stage, TypedBlock.hpp L154–172 clone_from, L454–481 resize_impl 및 DAT L170–245/DYN trusted decoder 계약을 대조. 실제 기존 경로는 old vector assign(원소 수만큼 복제 비용) 뒤 sequence 길이 변경과 default lookup/초기화, 마지막에 Core fill로 새 원소 전체 교체. main PrimitiveCollectionAccess의 exact extent/bound 선검사와 DSS typed array의 직접 접근 개념은 이전 RFA-003b 비교 근거 재사용. 고정 dds-cdr ValueCodec.h/ValueCodec.cpp의 read_primitive_array가 count/width/minimum bytes 및 CdrBuffer read_array를 사용함을 직접 확인; wire 규칙 복제 없음.

- 新 candidate: private begin_decode_collection에 검증된 count만 전달. begin_stage의 기존 authority/identity/revision/serial 선검사 후 optional replacement_count가 있을 때에만 old TypedBlock root 및 empty child registry를 확인하고 같은 owner에서 새 PayloadState 및 TypedBlock을 구성. 기존 immutable declared/resolved/fixed/limit을 재사용. count=0도 engaged optional로 처리한다. 최종 extent/bound/max_size 및 논리 작업량을 검사하고 vector.resize(count) 한 번 수행. 일반 Edit 및 다른 decoder 경로는 optional 미설정으로 기존 clone 동작.
- 전체 exact count fill은 기존 Core/TypedBlock::fill_block 도메인 검사 및 StagedWrite::seal_verified_decode/commit으로 진행. 실패 시 RAII abort, 이전 값과 revision 유지. 동일 account의 old+candidate 동시 charge는 유지. C++17 value-initialization과 기존 후속 검증/자기 memmove 경로는 이번에 제거하지 않았다. 새 후보는 trusted exact root decoder에서만 생성하며 임의 public API 추가 없음.
- 비용 모형: old n 원소 assign과 이후 resize의 old copy/relocation을 제거. 신규 m 원소 value-init 및 실제 Core decode/검증 비용과 기존/신규 동시 보유는 그대로. old≫new에서 old n 비례 복사/operation budget/peak candidate capacity 감소 기대. old≈new는 초기화와 복사 비용의 차이가 플랫폼에 의존. 성능 수치 미측정.
- 추가 fixture: 20,000 Int32의 80,000-byte payload, old charge + 실측 empty stage footprint + 4KiB headroom에서 기존 begin_write clone은 실패하고 1원소 exact decode는 성공하도록 작성. 새 wire 1원소에 대한 제한 budget(4096 steps/items,64KiB), allocation failure sweep의 charge/old revision/값 보존, 0원소 및 20,000원소 grow, Unknown alias의 명시 Array/Sequence wire 전체 교체(일반 resize InsufficientInformation), 기존 4종×2 endian/invalid Boolean/trailing/truncated/foreign layout/stage active/cap fixture 유지. Core heap failure의 기존 bool→Malformed/Error/LimitExceeded 매핑은 별도 개선 대상. 시험 미실행이며 기대 status/실행 환경별 heap 요청량은 gate에서 검증.
- 후속 benchmark 동일 환경 old/new, root Boolean/Int32/Float128, XCDR1/XCDR2 및 endian, old/new 0/1/20,000/large, peak owner bytes, heap alloc count, logical budget, latency/throughput. 독립 리뷰에서 exact whole overwrite invariant/Unknown default/operation budget/동시 charge 검증. graph/aggregate/partial edit는 현 배치 비대상. 표준 원문 전체 적합성 OPEN.

실제 4 경로: TypedBlock.hpp, NativeData.hpp, DynamicCodec.hpp, primitive_collection_decode_test.cpp. 제품 파일 수 동일, 성능 검증 완료 주장 금지.

## RFA-003e1 — KeyHash 및 imported type caller 이관

| 기존 책임 | 공통 경로/판정 |
|---|---|
| FixedScalarKeyHash constructor: FixedScalarKeyLayout + CdrSizeCalculator | ValueLayout + CanonicalKeyProjection::lower의 원본 slot/declaration provenance 및 Core size; 상속 root의 기존 Boolean/Int32 범위만 추가 admission |
| calculate: StructureScalarSample::read_slot + FixedScalarKeyWriter | BoundKeyHash::calculate, ConstBoundAccess, PrimitiveScalarCodec 및 finish_key_hash; 같은 immutable layout/authority, 실행 cap과 schema maximum 분리 |
| old FixedScalarKeyHash CMake INTERFACE | 기존 xtypes_dynamic_primitive_xcdr2 target 사용, 기존 test 이름/CTest label 유지 |
| static FixedScalarKeyLayout / FixedScalarKeyWriter | 정적 독립 책임과 기존 static staging allowlist 및 key_layout 시험 보존; 이번 삭제 대상 아님 |
| imported alias/struct scalar sample | NativeData::create/read/write/clear/clone, ValueLayout 동일 snapshot, explicit init/Unknown default/optional presence |
| scalar member loan | old prototype은 scalar에 직접 대여하고 root 접근을 허용했지만 승인 DAT는 strict descendant compound only. 구형 API는 재도입하지 않음; stage authority 및 기존 compound loan 시험 유지. |

실제 확인: 기존 FixedScalarKeyHash.hpp 및 fixed_scalar_key_hash_test.cpp 전부; CanonicalKeyProjection.hpp 전체; FixedScalarKeyLayout.hpp/Writer.hpp, SerializationIR.hpp, RelatedKeyView.hpp, ValueLayout.hpp의 base-first slot/원본 선언 site, TypeArena의 derived key 제한 및 NativeData 실제 read_slot/bind/clone, TypeObjectImport의 publish_unknown_defaults. DCR-016은 inherited flattening과 S07 open ambiguity를 함께 기록하고 있으므로 기존 prototype의 지원 사례만 이관하고 일반 inherited key admission을 무조건 활성화하지 않는다. root inherited Boolean/Int32 외와 nested inherited는 계속 Unsupported. optional/nonserialized/external/try_construct gate 불변. legacy key layout의 플래그 admission 차이 및 표준 검토는 OPEN. 별도 canonical wire 구현/해시 알고리즘 추가 없음.

실제 시험 변경: 기존 상속 root 8-byte inline 및 Mutable 20-byte MD5 독립 기대값 유지, non-key 변경/값 변경/clone/다른 layout 및 잘못된 slot/active stage/7-byte 실행 cap 시 output 보존. TypeObject fixture를 NativeData로 전부 이관하여 imported alias와 required scalar의 Unknown default 실패, 명시 init/clear 실패 이후 값 보존, optional 생성/삭제 및 member index, clone/snapshot 독립성 확인. 기존 scalar loan prototype은 동작 그대로 보존하지 않으며 제품 계약으로 대체. Static key layout/writer와 실제 remaining scalar/structure fixture는 보존.

직접 caller 감사: 기존 adapter 및 관련 테스트, DynamicCodec/DynamicTypeSupport/DynamicExecutionTypeSupport/BuiltinExecutionTypeSupport/StaticTypeSupport/StaticFinalStructCodec/StructureTypeSupportConversion/ScalarTypeSupportConversion/PsmDynamicCodec, NativeData, canonical projection, CMake root/adapter/module/verification/check dependency, generator/verification scripts 및 complete consumer 등 관련 생존 경로 직접 검색. 후보 tree의 5경로만 변경, old FixedScalarKeyHash 제품 헤더 1개 제거. 전체 active branch 전수 lexical/AST/외부 caller 감사 미완료. 이번 성능 측정 없음(동일 key engine 재사용 및 의존성 개선). 003e2에서 남은 scalar/structure fixture와 PMR owner/clone의 차이를 다시 점검할 것. 실제 시험 미실행.

## RFA-003e2 — Scalar/Structure prototype 및 남은 fixture 이관

| 기존 책임 | 현행 승인 공통 경로 및 변경 |
|---|---|
| ScalarSample: bool/int32 값, alias default, type snapshot | NativeData root + FixedScalarStorage; common Kind/range/default 검증, Int64 포함 wider domain, 동일 ValueLayout |
| StructureScalarSample::State/Field, member default/optional, read_slot | NativeData::PayloadState/InstanceRecord/AggregateValueSlots, ValueLayout의 원본 declaring site, ConstBoundAccess/MemberLookup. 별도 owner/field default 캐시 불필요 |
| member_at / sample_indices | NativeData::member_by_index ExistingOnly 및 revision handle; 독립 owning index snapshot은 TypeView의 StructureSampleIndexView에 남겨 직접 시험. 구형 sample wrapper 재도입 없음 |
| clone / replace_values_from | NativeData::clone, copy_same_layout, write_complex_copy, same-owner candidate/commit; source active authority 우회 금지 |
| legacy Loan | scalar 직접 loan, root 소멸 후 payload pin, 대여 중 다른 field 접근 허용은 approved DAT와 다름. 실제 strict-descendant compound LoanLease/read/write/clone, root block 및 revoke 시험으로 이관 |
| legacy payload-only / optional accounting / separate layout cap | DAT 실제 owner cap(control+payload), ValueLayout compile WorkResource/OperationBudget 분리. empty root zero owner cap 거부; 기존 prototype의 비계측 선택 모드는 공통 제품 API 아님. PMR allocator/TypeView의 별도 회계 직접 시험 보존 |
| FixedScalarKeyLayout/Writer, StructureSlotLayout, StructureSampleIndexView | static/design 독립 경계 및 기존 사용처/시험 유지. SampleStorageAllocator 및 범용 helper 유지(향후 RFA-004/003k 별도 검토). |

소스 근거: 기존 ScalarSample.hpp/StructureScalarSample.hpp 전체, scalar_sample_test.cpp/loan_clone_allocation_test.cpp 전체, NativeData의 create_scalar/init_structure/clear_instance/member_index/mint_member/handle_selector/clone/copy_new_root/copy_record_tree/write_complex/LoanLease::clone 등 실제 본문, TypeView::StructureSlotLayout/StructureSampleIndexView, ValueLayout::compile. 기존 main/DynamicType 역추적 원장과 기존 DAT 계약의 원칙 사용. 구형 prototype의 표준 부적합/차이 여부를 전체 판정하지 않고 승인 현행 authority 계약을 유지한다.

시험 이관: 기존 allocator control block/rebind, candidate callback 실패/요청량, PMR 정렬 및 layout/weak ownership 수명 fixture 유지. scalar 기본값, invalid type, full-width 값, inherited declared default, optional 순서, stale handle, no-layout-work, 실제 owner cap, duplicate, clone/clear/replace/self/foreign/active stage 실패 보존. 실제 compound loan의 독립 clone/construction/complex replacement 할당 실패 sweep, 이전 charge/값/권한, existing index zero allocation 및 owning selector 실패 출력 보존, standalone index view 실패, root revoke 및 clone 독립성. 기존 scalar loan과 이전 payload-only/optional accounting은 approved DAT의 계약이 아니므로 정확히 같은 API를 되살리지 않는다. 구현된 시험의 기대 결과 및 전수 표준 적합성은 아직 미검증.

감사: 003e1에서 제거한 FixedScalarKeyHash 및 TypeObject caller 이관에 이어 이번 후보 tree에서 scalar_sample_test/loan_clone_allocation_test/XTypesModules.cmake 3 수정, ScalarSample/StructureScalarSample 헤더 2 삭제 확인. 이전 303경로 lexical 감사 기준 61bf65d 이후 compare에 있는 나머지 생존 변경 제품/test/build 12 경로를 직접 읽어 제거 식별자(ScalarSample, ScalarSampleValue, StructureScalarSample, StructureSampleLimits, FixedScalarKeyHash) 잔여 없음 확인. 변경된 세 경로의 동일 식별자 검색도 수행. 새로운 전체 AST/외부 caller 검증은 아님. 기존 003e1 상속 Key admission 차이 및 S07 OPEN. 제품 143개, 숫자는 목표 아님. RFA-003e 계획 범위의 실제 소스 이관 완료; 시험/CI/성능/독립 리뷰 전부 OPEN. 다음 003f는 bare scalar/text decode의 복제 및 문자열 복사 비용 감사부터 시작한다.

## RFA-003f1 — bare root leaf decode 기존 값 clone 제거

실제 확인: DynamicCodec.hpp의 PrimitiveScalarCodec::read와 DynamicDecoder::decode_exact L1613–1690, NativeData.hpp의 StringSampleStorage::assign, init_text/assign_text/write_value L1970–2063, PayloadState L818, prepare_payload_candidate L4604–4638, validate_candidate/기존 begin_stage 및 private seal. Core 고정 ValueCodec.h: read_string(CdrBuffer&,std::string&,size_t), read_wstring(CdrBuffer&,std::u16string&,size_t), Strict 정책과 wide marker/내부 NUL 규칙. 실제 old text clone은 owner 문자열을 새 owner 후보의 별도 문자 버퍼로 복사하고 검증한 뒤 새 값으로 다시 교체한다. old와 new가 큰 경우 일시적으로 old 원본+old 복제+new candidate+Core scratch를 보유할 수 있다. old scalar도 불필요한 기존 fixed 값 복제/논리 budget 차감이 존재한다.

- private begin_decode_leaf에 완전 wire extent를 읽은 ValueInput을 전달. begin_stage에서 기존 authority/identity/serial/revision 검사를 수행하고 count와 leaf replacement의 동시 사용, compound/children, kind mismatch를 거부. 실제 새 후보는 기존 공통 PayloadState constructor, init_text(명시 initial, source=nullptr), write_value(FixedScalarStorage::prepare) 사용. immutable layout과 동일 owner만 공유하고 old 데이터/default는 읽지 않는다. 신규 leaf의 native 검증에 성공해야 stage가 publish되며 기존 seal/commit 및 RAII rollback 유지.
- 예전 scalar는 stage 생성 후 Core read, 이번에는 exact extent/read 완료 후 stage 생성. 동시 잘못된 wire와 target의 오류 우선순위 변동 가능, 유효 wire의 layout/authority mismatch 반환 유지. candidate 내부 InvalidArgument는 trusted leaf decode에서 Malformed로 매핑. public API 변경 없음. 일반 edit/graph/aggregate 및 003d collection replacement는 기존 경로 유지.
- Core std::string scratch와 owner custom-allocator basic_string의 복사는 남아 있다. Core Strict와 native no-NUL 검사 정책 차이가 있으므로 재검증을 무조건 제거할 수 없다. Core에 없는 borrowed string read, custom allocator overload 또는 raw wire parsing을 추가하지 않았다. 다음 배치에서 encode/export와 기존 Core 가능 범위를 검토한다.
- 시험: String8/16 70,000 code units를 이전 값으로 설정하고 실제 empty-stage footprint +4KiB headroom에서 기존 clone 실패와 1 unit exact decode 성공을 비교; 4096 steps/items budget, 이전 revision 만료, trailing/할당 실패 시 실제 charged bytes/이전 값 유지, 0 unit 및 grow, Unknown alias explicit data와 clear failure. XCDR1/XCDR2 각각 BIG/LITTLE, 기존 70KB UTF-8, surrogate pair, malformed UTF-8 및 short output fixture 유지. 일반 new 실패 sweep은 Core bool failure mapping도 허용한다. 소스 비교와 candidate tree 3경로 확인만 수행, 기대 status 및 성능 실측 미검증.

비용 모형: 이전 문자열 n units의 clone/재검증 및 기존 복제 후보의 문자 allocation을 제거, 새 문자열 m units Core decode/owner copy/native 검증 유지. n≫m에서 유의미한 owner headroom/논리 작업량 개선 기대. 실제 throughput/latency/allocations/peak bytes는 동일 환경 benchmark 필요. 전체 표준/벤더 interoperability OPEN.

## 2026-12-15 — RFA-003f2: bare root text size/preflight 복제 제거 및 scalar/text 회귀 감사 (003f 소스 범위 종료, 검증 OPEN)

부모 `abc2aeec2b0b4fc429d6bf8f73fb821dee6a0813`. DCR-384 PENDING. 기존 DynamicEncoder::size/bind_sample은 70,000 unit 등의 길이 계산만 위해 owner allocator 문자열을 owning ValueInput으로 복제했다. ConstBoundAccess private root_text_units에서 동일 authority/revision/layout 및 실제 kind/variant 확인 후 count만 반환하고 상수 작업 debit; 기존 PrimitiveWirePlan::measure→고정 CdrSizeCalculator 재사용. serialize_into preflight/size의 문자열 복제와 길이 비례 budget 제거; 실제 encode는 기존 owning export 1회 유지하며 capture를 직접 사용. pinned dds-cdr `f9363e7a68124da5746da2ca1a2cc6383116c353` ValueCodec.h/.cpp 직접 확인: std::string/std::u16string 전용, view/custom allocator overload 없음. NativeData의 SampleStorageAllocator/owner quota를 std::allocator로 변경하거나 Core 우회/별도 wire writer/새 wrapper class를 만들지 않는다. Core Strict는 wire 길이/marker/UTF 검증, native는 별도 no-NUL/도메인 및 owner 후보 검증(특히 wide interior NUL Core 허용, DAT 거부); 양쪽 검사 유지. StaticTextCodec::size/encode/decode는 std allocator 값과 동일 Core 사용, DAT 비의존 유지; 공용 wire 구현은 이미 Core. f1 prepare_payload_candidate/begin_stage/commit 경로 및 fixture 소스 재검토: domain InvalidArgument→Malformed, layout mismatch InvalidArgument, same-owner stage/rollback 유지; malformed와 잘못된 target 동시 발생 우선순위는 DCR-383 리뷰 OPEN. native_text_codec_test에 70,000 unit size와 작은 span preflight의 0 byte budget/ordinary allocation failure, size 출력 보존, 독립 wide interior NUL 실패 후 값/revision/owner charge 보존 추가. native_dynamic_codec_extended_test enum invalid 99 및 valid 7 allocation sweep과 기존 값/charge/revision 보존 추가(양 XCDR/endian 기존 루프). 실제 제품 2/시험 2 수정, 제품 수 143 유지. bare root 003f 계획 소스/감사 범위 종료; graph/aggregate text traversal 및 추가 copy/validation 비용은 003g~i 범위에 남김. 정량 개선, 무할당 encode, zero-copy, 독립 리뷰 통과 주장 금지. 승인 canonical/main/DynamicType/고정 dds-cdr 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], 전체 normative/AST 및 DCR-383/384 독립 리뷰 OPEN, WP13/WP14/G1~G7 OPEN. 다음 RFA-003g: 구조체/Union exact decode의 기존 payload clone 및 신규 후보/기본값/optional/branch 보존 경로 감사; 안전한 전체 교체만 최적화한다. 계정 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003g1: exact aggregate fresh shape 후보 (PARTIAL, 검증 OPEN)

부모 `d5010d4d29522fd29b750b4290cdc91ef34477e7`. DCR-385 PENDING. 기존 flat FINAL/graph decoder가 공통 begin_decode→begin_stage→prepare_payload_candidate→init_structure clone으로 이전 모든 field/children/text를 복제하던 경로를 확인. 전체 교체가 가능한 root Structure(필수 nested Structure 및 scalar/text/optional scalar)와 scalar/text-only root Union에 제한하여 기존 immutable resolved field/slot schema를 검사하고 init_structure/build_record의 defer_initial 경로로 미발행 shape를 직접 준비, 기본값/이전 값 복제 생략. 후보는 동일 owner이며 기존 layout/authority/revision/limits, read_slot/write_slot, Core exact decode, validate_candidate 및 seal/commit/abort 유지. Optional compound, compound Union branch, collection 및 tombstone이 있는 shape는 기존 clone 유지; 기존 일반 Edit/clone 및 leaf/primitive decode 변경 없음. Eligibility scan 작업량 차감, fallback에 추가 debit 가능; 성능 실측 및 구조적 provenance/외부 handle 전체 감사 OPEN. NativeData 제품 1 수정, native_final_aggregate_codec_test에 필수 nested structure의 70,000-byte old text→small, 양 encoding/endian 및 flat/graph, 실제 owner cap에서 Edit clone 실패 대조, trailing 및 allocation failure sweep/값·장부·revision 보존 시험 추가(미실행). 제품 143 유지. 다음 003g2: scalar-only Union 대용량 branch/optional scalar graph regression과 중복 discriminator 검증 및 scalar read 경로 감사·안전한 공통화, file/class 실제 책임 판단. 고정 Core/main/DynamicType/canonical 불변. 컴파일/시험/CI/benchmark/독립 리뷰 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 사용량 직접 조회 불가, 사용자 003g 전체 진행 요청.

## 2026-12-15 — RFA-003g2: aggregate size/Union/read 중복 제거 및 fresh admission 보완 (003g 제한 범위 소스 종료, 검증 OPEN)

부모 `52c4915bb50ea9c4c27b5985be0440f25da668c8`. DCR-386 PENDING. 003g1 감사에서 Graph WirePlan은 @non_serialized 구조체 멤버를 건너뛰므로 fresh candidate가 기존 local 값을 없애거나 seal 실패할 수 있음을 발견; 원본 선언 member_sites(상속 포함)를 확인하여 해당 shape는 기존 clone으로 fallback하도록 수정. 이 예외의 소스 회귀 fixture 추가. StagedWrite::select_union_for_decode의 discriminator FixedScalarStorage::prepare 및 union_branch_for 중복 사전 호출 제거, 기존 select_union_candidate 내부 1회 검증/선택 및 scalar default만 생략하는 옵션 재사용; compound default/descendant 생성 유지, seal의 별도 후보 invariant 검증 유지. Flat/graph의 scalar text prefix probe, scratch budget, Core read를 PrimitiveScalarCodec::read_budgeted 공통 함수로 이관; bare root의 기존 debit은 변경하지 않음. root/slot 문자열 길이 조회를 ConstBoundAccess private text_units로 공통화, graph root/member 및 flat aggregate size에서 owning ValueInput export 제거; actual encode는 Core std::string API 때문에 복사 유지. Graph collection/map sizing은 003h~i OPEN. 70,000-byte required nested structure 및 scalar-only Union의 크기 계산 작은 budget/할당 실패, same-owner cap old→small same branch, 다른 branch/no-active, truncation/fault sweep/장부/revision 보존, @non_serialized local 값 보존 fixture 추가. 양 XCDR1/2/endian, Union FINAL/APPENDABLE/MUTABLE 대상. 기존 optional scalar/compound fixtures 유지. 003g1의 fresh 대상은 필수 nested Structure와 scalar/text field/optional scalar 및 root scalar/text-only Union 중 nonserialized 없는 shape; 복합 branch/collection/optional compound/tombstone은 기존 clone. 제품 2/시험 1 수정, 신규 전용 클래스/파일 및 파일 삭제 없음(143 참고치); flat plan과 graph plan의 admission, budget, framing, prefix semantics 차이로 무근거 통합 금지, 후속 공통 책임 감사 OPEN. 003g 안전 범위 구현 및 소스 감사 종료; 더 넓은 compound fresh construction/Unknown default/optional compound 및 전체 normative/AST/independent review OPEN. 기존 main/DynamicType/고정 dds-cdr/승인 canonical 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci]. WP13/WP14/G1~G7 OPEN. 다음 RFA-003h compound collection: array/sequence/map exact RX의 old elements clone/default/resize 및 same-owner candidate, nested ownership/Unknown default/atomicity 검토. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003h1: root collection fresh decode 후보 (PARTIAL, 검증 OPEN)

부모 `785eb3c7a35cc23fd64961f42afca262b1c86e9e`. DCR-387 PENDING. GraphReader의 root Map은 모든 old entry를 clear하고 unique insert하므로 기존 payload/registry/tombstone clone 없이 기존 init_structure/build_record의 empty map 후보를 동일 owner에 생성. compound Map entry는 기존 default 생성 및 unique/key validation 그대로 유지. root record-backed Array/Sequence는 도달 가능한 immutable layout의 모든 node를 budget 차감하며 검사; scalar/text, nested Array/Sequence, required Structure 및 optional scalar만 허용하고 Union/nested Map/optional compound/nonserialized/기타 미지원 shape는 기존 clone으로 fallback. 후보는 기존 build_record defer_initial로 생성; fresh_collection 전용 stage 상태(이동/재사용 포함)에서 기존 TypedBlock::prepare_decode_extent, rebuild_text 빈 owner slot, resize_elements→grow_compound(defer_initial) 공유; resize_elements 기존 예외 경계 유지. 이전 원소/default 복제 제거, Core count probe/CollectionCodec/element 검증/owner limits/authority/revision/seal/commit/abort 유지. root Map fresh 및 eligible collection의 이전 ID/tombstone 재생성은 revision 경계의 외부 handle 무효화에 의존; 전체 provenance/ID 계약 독립 검토 OPEN. 일반 Edit 및 primitive root count 경로 불변. native_final_aggregate_codec_test에 6개 root array/sequence/map text/structure 값 70,000-byte→small, 양 XCDR/endian/map profile, same-owner cap Edit clone 실패 대조 및 trailing/fault sweep/old value/charge/revision/old key 보존/제거 fixture 추가(미실행). 제품 1/시험 1 수정, 파일 143 유지. 다음 003h2: collection/map sizing의 owning copy 제거, fresh admission/fallback 및 nested collection regression 감사; 안전 범위 외 유지 근거 기록. canonical/main/DynamicType/고정 dds-cdr 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 사용량 직접 조회 불가, 사용자 003h 전체 진행 요청.

## 2026-12-15 — RFA-003h2: collection fresh admission 공통화 및 map/text sizing copy 제거 (003h 제한 범위 소스 종료, 검증 OPEN)

부모 `ebc1316b11907b4e963727083485d12e1109ca8d`. DCR-388 PENDING. 003h1 root Array/Sequence schema admission과 003g aggregate의 old-record scan을 exact_replacement_shape 하나로 통합. 도달 가능한 불변 Layout을 budget 하에 순회하여 required Structure 내부의 Array/Sequence도 fresh shape 허용(primitive fixed/variable block, text, compound child); root scalar/text-only Union은 동일 schema 판정 재사용. root Map은 기존 empty→unique insert 및 compound default 정책 유지. optional compound, compound Union, nested Map 및 @non_serialized(상속 포함)가 있는 Structure/Array/Sequence schema는 clone fallback 유지; old-record scan 제거로 admission은 old 원소 수/registry 크기와 무관하나 실제 생성/검증/파괴는 여전히 값 크기 비용. 성공 revision에서 이전 ID/tombstone 재생성 및 stale handle 무효화는 독립 검토 OPEN. ConstBoundAccess private collection_text_units는 실제 Kind/variant/index 확인 후 길이만 반환; map_measure_entry는 key/value slot provenance 및 kind/variant 또는 child ID/parent/node 확인 후 key/value 길이 또는 fixed count 1 반환. GraphSizer는 기존 PrimitiveWirePlan::advance_size→고정 Core CdrSizeCalculator 호출 유지, map scalar/compound 및 String8/16 collection의 sizing owning export 제거. 실제 GraphWriter의 std::string/ValueInput export는 고정 Core API 및 native owner 정책 때문에 유지, public getter 의미 불변. 새 전용 class/file 없음, 파일 143 유지. 기존 003h1 fixture 확장: nested Structure→Sequence<Structure>와 primitive Array, 큰 값 size/serialize 일치 및 작은 budget/일반 allocation failure, Unknown alias String8/16 array/sequence explicit initial→exact RX, 긴 string map key/value sizing, nonserialized collection local 값 보존. 기존 duplicate key/malformed fixtures 유지, 모든 fixture 미실행. 정량 속도·allocation 감소율·표준 상호운용성·전체 완료 주장 금지. 003h 계획된 안전 범위 소스/감사 종료, 더 넓은 compound/optional/nested Map admission과 normative/AST/independent review OPEN. 고정 dds-cdr/main/DynamicType/승인 canonical 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 다음 RFA-003i: scalar/collection/aggregate 중복 validation 및 copy 전체 경로 감사, native domain과 Core wire validation/owner/atomicity는 구분하여 유지. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003i1: typed block fill의 중복 range/자기 복사 제거 (PARTIAL, 검증 OPEN)

부모 `a024eee8ac06e1643c7711537cdbb1952979e7d0`. DCR-389 PENDING. TypedBlock::fill_block은 이미 미발행 typed vector 범위에 callback이 직접 기록한 뒤 write_block으로 동일 range를 재검사/차감하고 memmove(source==destination)했다. 공통 private validate_block_domain<T>로 native Boolean/Char16/Enum/Bitmask 검사와 기존 raw write budget을 보존하며, fill은 최초 kind/range/width/alignment/overflow/budget 확인 및 callback 성공 뒤 필요한 domain 검사만 수행. 동일 주소 memmove, 두 번째 range 검사, 복사 비용 debit 제거; 일반 숫자/float fill은 추가 domain pass 없음. 외부 raw write는 기존 검증→memmove 및 overlap 허용, 실패 시 값 불변 유지. stage의 scoped authority/poison/abort/commit/seal 및 owner allocator 불변. pinned dds-cdr f9363e7a68124da5746da2ca1a2cc6383116c353 src/ValueCodec.cpp 직접 확인: primitive array는 raw width/read_array 위임, scalar bool은 canonical octet 검사, enum은 저장 폭만 해석, scalar bitmask read는 unused wire bits를 mask. 그러므로 native bulk 검사 전체를 제거하지 않는다. scalar/bulk Bitmask unused-wire-bit 정책 차이는 기존 동작으로 별도 normative 검토 OPEN; 이번 변경에서 의미 변경 없음. Narrow/Wide strict Core와 native no-NUL/default/owner 책임도 유지. Map find_map_entry→validate_key→write_field_value 중복 key validation 및 일부 조회 재실행 확인, 003i2 후보(동일 입력의 domain 검증 및 owner copy 구분, public raw/lookup semantics 유지); 문자열/collection probe와 Core budget 및 추가 경계 감사 OPEN. native_typed_block_extended_test에 Int32 4개 direct fill의 2 steps/4 items/16 bytes 성공, raw write의 별도 copy budget 실패, callback 성공 후 Boolean=2/Char16 surrogate/Enum unknown/Bitmask out-of-bound 검출, stage poison/abort 및 이전 장부/값/revision 보존 fixture 추가(미실행). 제품 1/시험 1 수정, 신규 class/file 없음, 파일 143 유지. 실측 속도 개선/zero-copy/표준 검증 완료 주장 금지. canonical/main/DynamicType/고정 dds-cdr 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 계정 사용량 직접 조회 불가로 소규모 배치 원격 저장 후 종료. 다음 RFA-003i2 Map key 중복 도메인 검증/복제 및 공통 검증 경로 감사.

## 2026-12-15 — RFA-003i2: Map key validation/lookup 중복 제거 (PARTIAL, 검증 OPEN)

부모 `7bd820e444450a4a53e2f150f94b86e4dad5a04a`. DCR-390 PENDING. NativeData::find_map_entry의 기존 validate_key에서 fixed key의 검증된 FixedScalarValue를 선택적으로 전달; 동일 함수 호출 내 NotFound 이후 scalar/compound Map 신규 key slot에 그 값을 저장. String8/16 key는 기존 bound+valid_utf8_no_nul/valid_utf16_no_nul 검증과 동일 입력이며 callback/변경 없이 owner local slot으로 1회 복사, copy work/max_size/cap/할당 실패 유지. NativeData의 StringSampleStorage::assign 원문 확인(동일 Unicode predicate). public validate/parse/format/lookup의 기존 검사 유지. root/loan compound insert의 사전 find_map_entry 제거, prepare_map_child의 unique lookup 사용; 기존 AppendJournal, revision, reserve/index/entry 원자성 및 duplicate 정책 유지. 미사용 private equal_key_text 삭제(파일 내 선언 외 호출 없음). 긴 70,000-unit String8/16 key, scalar/compound map, tight work budget(150k steps/items/bytes), invalid NUL/surrogate, bound 초과, duplicate 및 old revision/count/value 보존 fixture 추가(미실행). 실제 allocator reserve 이후 실패의 retained capacity 정책은 기존과 동일, 일반 실패 시 전체 heap/RSS 불변 주장 금지. 제품 1/시험 1 수정, 신규 class/file 없음, 143 참고치. 다음 003i3: 문자열 저장/복사 경로 공통화 및 동일 schema trusted native copy, Core read/write 검증 경계 감사. canonical/main/DynamicType/pinned Core 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 사용자 003i 전체 요청, 사용량 직접 조회 불가.

