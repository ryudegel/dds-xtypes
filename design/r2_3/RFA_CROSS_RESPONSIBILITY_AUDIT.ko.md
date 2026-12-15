# RFA-003l2 — 현행 파일 책임 및 RFA 간 중복·경계 감사

- 제품 기준 `f801854ec515fa93d2b29248409ffa6a6d7b4d51`; 승인 계약 `1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4`; dds-cdr `f9363e7a68124da5746da2ca1a2cc6383116c353`. 현재 동일 제품 필터 143개 경로/blob/bytes 확인. [현행 파일 원장](RFA_CURRENT_SOURCE_AUDIT.tsv)의 8개 핵심 제품은 실제 원문 SHA/byte 일치, lexical 선언/include 확보. 나머지 경로는 tree 기반 및 역사 후보이며 전체 함수 검토 완료 아님. 추가로 아래 명시 파일 및 승인 IR/SUP_COMMON/SUP_DYNAMIC/FRONT_SPI/LOOK/REGISTRY 실제 내용을 읽어 책임 비교했다. 143개 일괄 원문 조회 및 26개 묶음 시도는 도구 호출 한도로 중단; 외부 caller/AST/전체 원문 전수는 OPEN.
- 역사 원장 대비 현재 없는 제품 경로 20개: `adapters/dds_cdr/BooleanArrayXcdr2Binding.hpp`, `adapters/dds_cdr/BooleanSequenceXcdr2Binding.hpp`, `adapters/dds_cdr/FixedScalarKeyHash.hpp`, `adapters/dds_cdr/Int32ArrayXcdr2Binding.hpp`, `adapters/dds_cdr/Int32SequenceXcdr2Binding.hpp`, `include/dds/xtypes/detail/BasicStringSample.hpp`, `include/dds/xtypes/detail/BooleanArraySample.hpp`, `include/dds/xtypes/detail/BooleanSequenceSample.hpp`, `include/dds/xtypes/detail/Int32ArraySample.hpp`, `include/dds/xtypes/detail/Int32DiscriminatedUnionSample.hpp`, `include/dds/xtypes/detail/Int32MapSample.hpp`, `include/dds/xtypes/detail/Int32SequenceSample.hpp`, `include/dds/xtypes/detail/ScalarSample.hpp`, `include/dds/xtypes/detail/String16Sample.hpp`, `include/dds/xtypes/detail/String8Sample.hpp`, `include/dds/xtypes/detail/StructureScalarSample.hpp`, `include/dds/xtypes/detail/TypedArrayLayout.hpp`, `include/dds/xtypes/detail/TypedCollectionReadStorage.hpp`, `include/dds/xtypes/detail/TypedSequenceLayout.hpp`, `include/dds/xtypes/detail/TypedSequenceReadStorage.hpp`. 이름만으로 삭제 가능/중복 판정 금지. 50개 목표 폐기, 실제 독립 책임 유지.

## 1. 003a~k 기능 중복 교차 판단

| 구간 | 현행 기능 소유자 | 중복 관계 및 판정 |
|---|---|---|
| 002a/b + 003f/i/k | NativeData::init_text/assign_text/write_field_text; FixedScalarStorage | 전용 String8/16/BasicStringSample 제거 이후 native text와 exact root copy가 동일 helper 사용. Core wire UTF 및 native no-NUL/owner 검증은 다른 책임. |
| 002b + 003h/i/j/k | NativeData::find_map_entry/write_map_value/prepare_map_child; map_index | 전용 Int32MapSample 없음. existing intent는 검증한 ordinal 재사용. MapInsert key/position 재조회 잔여는 safe same-call 증명 필요, OPEN; sorted index는 runtime value, TypeArena 선언 map과 다름. |
| 003a/g/k | NativeData::union_branch_for/select_prepared_union_candidate/publish_union_local; TypeArena/UnionCases | 단일 의미 branch 선택은 TypeArena; DAT 실제 값 교체/rollback. Union discriminator의 같은 호출 재검증 제거. wire reader/seal 검증은 별도 외부 경계. |
| 003b/c/d/h/i/k | TypedBlock, NativeData, DynamicCodec::PrimitiveBlockCodec | 원소 저장은 단일 TypedBlock, Core는 wire. Array/Sequence count/bound, native/wire widths 및 Endian 책임이 달라 모든 check 삭제 금지. |
| 003e | FixedScalarStorage, NativeData, CanonicalKeyProjection, KeyHash | 동적 ScalarSample/StructureScalarSample/FixedScalarKeyHash 제거. static FixedScalarKeyLayout/Writer와 RelatedKeyView는 DAT 비의존 유지. canonical key 공통 IR은 WP07에서 정합성 검토. |
| 003d/f/g/h/k | NativeData::prepare_payload_candidate, begin_stage, replace_root_record | leaf/collection/fresh decode 및 whole root copy 후보 정책이 상호 보완. generic Edit/partial copy 및 exact RX가 다른 admission을 가지므로 단순 하나로 강제하지 않음. owner/account/ID 공통. |
| 003i/j/k/l1 | ValueLayout, NativeData, BindingDataReference, OperationBudget | MemberId index와 instance value lookup 분리. binary_lookup_steps 공통화, native/owning selector admission 공통화 완료. 이름/present ordinal은 값 유무와 선언 순서 차이 유지. |
| 003j/k | LoanLease, ConstBoundAccess, StagedWrite, AppendJournal | access/authority/transaction의 수명 및 publish contract가 다름. 같은 파일 내부 책임 공통화 가능하되 독립 public/contract class 삭제 금지. |
| 003c/k | SampleStorageAllocator, SampleStorageByteBudget, SampleStorageMemoryResource | 실제 owner allocation 및 PMR adapter는 동일 장부. OperationBudget는 누적 논리 작업량으로 다름. Core guard/transaction도 별도. |

## 2. 파일/클래스 배치 결론 (RFA-004 입력)

- NativeData.hpp (~6200 lines): 단일 저장소/authority 안의 root·private record·stage·loan·bound access 유지. 대형 header의 non-template 구현을 CPP로 이동하는 것이 우선 후보; public/opaque ABI, template instantiation, private friend 및 build/install dependency를 증명 후 이동. 현재 header-only preview 유지. NativeData와 ValueLayout/TypedBlock 합병은 하지 않는다.
- ValueLayout.hpp: immutable declaration/MemberId/NodeId index. TypeArena 자체와 달리 실행용 layout이며 sample과 독립. keep.
- TypedBlock.hpp: typed contiguous storage, native scalar domain, bulk/fill; FixedScalarStorage.hpp: fixed leaf/domain. 독립 책임 유지; public arbitrary T 지원으로 확대 금지.
- BindingDataReference.hpp: 양 PSM 공통 실행 경계, NativeData 값 소유자 복제 금지. Traditional/Modern public API는 independent.
- DynamicCodec.hpp: primitive/flat/graph wire plan 및 encode/decode/size. 1파일 내 여러 실행 경로가 남아 있으므로 WP07의 profile/IR 정합성 선행, 무조건 DAT와 합치지 않음.
- CanonicalKeyProjection.hpp / KeyHash.hpp / FixedScalarKeyLayout.hpp / FixedScalarKeyWriter.hpp / RelatedKeyView.hpp: native projection, digest, static lowering, canonical writer, semantic key-holder 책임 분리. 4개 Boolean/Int32 Array/Sequence Xcdr2 alias 헤더는 공통 PrimitiveArray/SequenceCodec<T,true>로 별도 엔진 없음; static caller/representation 계약 확인 전 삭제 금지.
- BulkAccess.hpp / ScalarValue.hpp / ByteView.hpp / CanonicalBoolean.hpp / SampleStorageAllocator.hpp / OperationBudget.hpp: 기존 공통 DTO 및 검증/장부/단위 책임. 단순 작은 파일 수를 줄이려는 병합 금지. 독립 사용처/CPP placement는 004.
- NativeConversionPlan.hpp/NativeConversion.hpp: source-target assignability/try-construct와 실제 stage 실행. exact copy와 구별, DAT 공통 stage 사용.

## 3. RFA 전체 교차 중복/설계 편차 및 단일 소유자 배정

RFA-005 이후 번호별 세부 범위는 현재 원장에 고정되어 있지 않으므로 WP를 사용한다. 다음 표는 구현 중복이 실제 확인된 것과 경계 편차/검토 후보를 구분한다.

| ID | RFA / WP 교차 | 실제 증거 | 판정/단일 소유자/다음 작업 |
|---|---|---|---|
| X01 | 001/002/003/004 | 역사 inventory, 현행 NativeData | 001 기준/002 역추적/003 코드/004 물리 배치는 같은 일의 서로 다른 산출물. 004에서 이미 제거된 sample 다시 개발 금지. |
| X02 | 003j/k ↔ WP01/004 | lookup_steps/lookup_work 및 selector admission | l1 실제 통합 완료. COMMON binary_lookup_steps, binding common owner. |
| X03 | 003 ↔ WP06/WP07 | SerializationIR.hpp::lower_native(ValueLayout), NativeSchema::from_layout, 승인 IR.hpp::lower(WireSchema, SampleProjection) | **계약 편차 확인**. WireSchema 의미 lowering 단일화, DAT layout은 DYN bind에만 사용. NativeSchema는 projection bridge. WP07/06 공동, 실제 IR owner WP07. |
| X04 | 003e ↔ WP07 | CanonicalKeyProjection, FixedScalarKeyLayout/Writer, RelatedKeyView | 일부 지원 범위 겹침. static/dynamic 실행 분리 유지, WireSchema 기반 canonical projection/proof 공통 후보. WP07. |
| X05 | 003d/f/g/h/i ↔ WP07 | PrimitiveWirePlan/FinalAggregatePlan/WirePlan; GraphSizer/Writer/Reader; PrimitiveArray/SequenceCodec; StaticScalar/TextCodec | **다중 실행 경로 확인**, profile/구체 타입별 동치 및 성능 미검증. graph vs flat fast path 유지 여부를 differential proof로 결정. Core codec 직접 호출, static DAT 비의존. WP07. |
| X06 | 003k ↔ WP06/WP11 | NativeConversion::execute uses stage; NativeData::copy_same_layout; DynamicExecutionTypeSupport::copy_data | exact copy/assignable conversion/neutral dispatch 차이. native storage copy 소유 WP04, plan WP06, dispatch WP11. 불필요한 support 재복제 금지. |
| X07 | 003/004 ↔ WP11 | DynamicTypeSupport final; DynamicExecutionTypeSupport final : TypeSupport; approved SUP_DYNAMIC DynamicTypeSupport final : TypeSupport | **설계 편차 확인**. 하나의 dynamic executable support identity/plan, preview adapter 이관·제거 후보. WP11에서 owner/provenance/registry/PSM 호출자 이관 먼저. |
| X08 | WP02 ↔ WP03 ↔ WP08 | TypeArena/TypeArenaBuilder, TypeGraphDraft, TypeBuilderCore; IdlTypeParser; XmlTypeSource.cpp | immutable arena와 editable draft와 parser는 별도 책임. 선언 검증/alias/default/MemberId가 중복되는지 실제 함수별 비교 후 WP02/03 공통화; parser 별도 모델 금지. |
| X09 | WP08 ↔ WP09 | ExternalTypeSource/ExternalTypeLoading global slot vs TypeParser/TypeSourceResolver/TypeParserBackend; FRONT_SPI injected owning provider | **두 frontend 경계 공존 확인**. global legacy slot 이관 후보, resolver/limits/diagnostic owner WP08; public provider mapping WP09. XML과 IDL grammar 유지. |
| X10 | WP09 ↔ WP04/WP11 | BindingFacade/BindingMapping, Traditional/Modern DynamicData -> BindingDataReference; PsmDynamicCodec | 두 PSM의 ABI/오류 맵은 독립 유지. common value/type operations는 공통화, 두 public namespace를 한 클래스로 강제 금지. WP09. |
| X11 | WP05 ↔ WP10 ↔ WP11 | TypeDiscoveryXcdr2 includes TypeLookupStore, TypeRegistry, NativeSchema/WireAssignability; LOOK/REGISTRY contracts | TypeObject/verified identity WP05, lookup evidence store/participant registration WP10, executable support WP11. evidence/name/owner 서로 다른 authority. duplicate evidence cache/registration dispatch 검토 OPEN. |
| X12 | WP01 ↔ WP04/WP08/WP10 ↔ CDR | OperationBudget vs owner allocator, parser/session limit, lookup retained bytes, Core transactions | 논리 작업·live capacity·retained evidence·wire cursor 분리. 공통 overflow/debit helper는 WP01; 새로운 global storage ledger 강제 금지. |
| X13 | 004 ↔ WP12 | single product contract, header-only preview, CMake target ownership | 한 제품 link/install. 생성/static template 예외 보존. source placement 증명과 link boundary 검사 WP12. |
| X14 | RFA-010/011/012 ↔ 전체 | 승인 42 contracts, WP13/WP14 | 010 기능/설계 감사, 011 독립 리뷰 실제 요청·결과, 012 잔여 개발. 003l lexical review로 대체 금지. |

## 4. 재개 및 검증 기준

- 각 후속 RFA에서 X01~X14를 확인해 이미 통합된 코드를 재구현하지 않는다. 기능별 단일 owner 및 dependent caller, 승인 계약, 실패 정책, source SHA와 DCR을 기록한다. 기존 구현의 불일치는 수정 후보로 기록하고 승인 계약 없이 통합하지 않는다.
- 전체 파일 143개 inventory는 현재 tree에 대한 산출물. 전체 함수 의미·AST, 외부 caller, CMake target 실제 ownership 및 HPP/CPP 배치, standard/interop/independent review 및 benchmark는 미완료. configure/build/compile/test/CI 없음. WP13/WP14/G1~G7 OPEN.
