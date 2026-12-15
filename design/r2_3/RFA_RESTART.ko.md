# DDS-XTypes R2.3 구조 정리 재개 지침 (2026-12-15 KST)

## 2026-12-15 — RFA-003h1: root collection fresh decode 후보 (PARTIAL, 검증 OPEN)

부모 `785eb3c7a35cc23fd64961f42afca262b1c86e9e`. DCR-387 PENDING. GraphReader의 root Map은 모든 old entry를 clear하고 unique insert하므로 기존 payload/registry/tombstone clone 없이 기존 init_structure/build_record의 empty map 후보를 동일 owner에 생성. compound Map entry는 기존 default 생성 및 unique/key validation 그대로 유지. root record-backed Array/Sequence는 도달 가능한 immutable layout의 모든 node를 budget 차감하며 검사; scalar/text, nested Array/Sequence, required Structure 및 optional scalar만 허용하고 Union/nested Map/optional compound/nonserialized/기타 미지원 shape는 기존 clone으로 fallback. 후보는 기존 build_record defer_initial로 생성; fresh_collection 전용 stage 상태(이동/재사용 포함)에서 기존 TypedBlock::prepare_decode_extent, rebuild_text 빈 owner slot, resize_elements→grow_compound(defer_initial) 공유; resize_elements 기존 예외 경계 유지. 이전 원소/default 복제 제거, Core count probe/CollectionCodec/element 검증/owner limits/authority/revision/seal/commit/abort 유지. root Map fresh 및 eligible collection의 이전 ID/tombstone 재생성은 revision 경계의 외부 handle 무효화에 의존; 전체 provenance/ID 계약 독립 검토 OPEN. 일반 Edit 및 primitive root count 경로 불변. native_final_aggregate_codec_test에 6개 root array/sequence/map text/structure 값 70,000-byte→small, 양 XCDR/endian/map profile, same-owner cap Edit clone 실패 대조 및 trailing/fault sweep/old value/charge/revision/old key 보존/제거 fixture 추가(미실행). 제품 1/시험 1 수정, 파일 143 유지. 다음 003h2: collection/map sizing의 owning copy 제거, fresh admission/fallback 및 nested collection regression 감사; 안전 범위 외 유지 근거 기록. canonical/main/DynamicType/고정 dds-cdr 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 사용량 직접 조회 불가, 사용자 003h 전체 진행 요청.

## 2026-12-15 — RFA-003g2: aggregate size/Union/read 중복 제거 및 fresh admission 보완 (003g 제한 범위 소스 종료, 검증 OPEN)

부모 `52c4915bb50ea9c4c27b5985be0440f25da668c8`. DCR-386 PENDING. 003g1 감사에서 Graph WirePlan은 @non_serialized 구조체 멤버를 건너뛰므로 fresh candidate가 기존 local 값을 없애거나 seal 실패할 수 있음을 발견; 원본 선언 member_sites(상속 포함)를 확인하여 해당 shape는 기존 clone으로 fallback하도록 수정. 이 예외의 소스 회귀 fixture 추가. StagedWrite::select_union_for_decode의 discriminator FixedScalarStorage::prepare 및 union_branch_for 중복 사전 호출 제거, 기존 select_union_candidate 내부 1회 검증/선택 및 scalar default만 생략하는 옵션 재사용; compound default/descendant 생성 유지, seal의 별도 후보 invariant 검증 유지. Flat/graph의 scalar text prefix probe, scratch budget, Core read를 PrimitiveScalarCodec::read_budgeted 공통 함수로 이관; bare root의 기존 debit은 변경하지 않음. root/slot 문자열 길이 조회를 ConstBoundAccess private text_units로 공통화, graph root/member 및 flat aggregate size에서 owning ValueInput export 제거; actual encode는 Core std::string API 때문에 복사 유지. Graph collection/map sizing은 003h~i OPEN. 70,000-byte required nested structure 및 scalar-only Union의 크기 계산 작은 budget/할당 실패, same-owner cap old→small same branch, 다른 branch/no-active, truncation/fault sweep/장부/revision 보존, @non_serialized local 값 보존 fixture 추가. 양 XCDR1/2/endian, Union FINAL/APPENDABLE/MUTABLE 대상. 기존 optional scalar/compound fixtures 유지. 003g1의 fresh 대상은 필수 nested Structure와 scalar/text field/optional scalar 및 root scalar/text-only Union 중 nonserialized 없는 shape; 복합 branch/collection/optional compound/tombstone은 기존 clone. 제품 2/시험 1 수정, 신규 전용 클래스/파일 및 파일 삭제 없음(143 참고치); flat plan과 graph plan의 admission, budget, framing, prefix semantics 차이로 무근거 통합 금지, 후속 공통 책임 감사 OPEN. 003g 안전 범위 구현 및 소스 감사 종료; 더 넓은 compound fresh construction/Unknown default/optional compound 및 전체 normative/AST/independent review OPEN. 기존 main/DynamicType/고정 dds-cdr/승인 canonical 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci]. WP13/WP14/G1~G7 OPEN. 다음 RFA-003h compound collection: array/sequence/map exact RX의 old elements clone/default/resize 및 same-owner candidate, nested ownership/Unknown default/atomicity 검토. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003g1: exact aggregate fresh shape 후보 (PARTIAL, 검증 OPEN)

부모 `d5010d4d29522fd29b750b4290cdc91ef34477e7`. DCR-385 PENDING. 기존 flat FINAL/graph decoder가 공통 begin_decode→begin_stage→prepare_payload_candidate→init_structure clone으로 이전 모든 field/children/text를 복제하던 경로를 확인. 전체 교체가 가능한 root Structure(필수 nested Structure 및 scalar/text/optional scalar)와 scalar/text-only root Union에 제한하여 기존 immutable resolved field/slot schema를 검사하고 init_structure/build_record의 defer_initial 경로로 미발행 shape를 직접 준비, 기본값/이전 값 복제 생략. 후보는 동일 owner이며 기존 layout/authority/revision/limits, read_slot/write_slot, Core exact decode, validate_candidate 및 seal/commit/abort 유지. Optional compound, compound Union branch, collection 및 tombstone이 있는 shape는 기존 clone 유지; 기존 일반 Edit/clone 및 leaf/primitive decode 변경 없음. Eligibility scan 작업량 차감, fallback에 추가 debit 가능; 성능 실측 및 구조적 provenance/외부 handle 전체 감사 OPEN. NativeData 제품 1 수정, native_final_aggregate_codec_test에 필수 nested structure의 70,000-byte old text→small, 양 encoding/endian 및 flat/graph, 실제 owner cap에서 Edit clone 실패 대조, trailing 및 allocation failure sweep/값·장부·revision 보존 시험 추가(미실행). 제품 143 유지. 다음 003g2: scalar-only Union 대용량 branch/optional scalar graph regression과 중복 discriminator 검증 및 scalar read 경로 감사·안전한 공통화, file/class 실제 책임 판단. 고정 Core/main/DynamicType/canonical 불변. 컴파일/시험/CI/benchmark/독립 리뷰 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 사용량 직접 조회 불가, 사용자 003g 전체 진행 요청.

## 2026-12-15 — RFA-003f2: bare root text size/preflight 복제 제거 및 scalar/text 회귀 감사 (003f 소스 범위 종료, 검증 OPEN)

부모 `abc2aeec2b0b4fc429d6bf8f73fb821dee6a0813`. DCR-384 PENDING. 기존 DynamicEncoder::size/bind_sample은 70,000 unit 등의 길이 계산만 위해 owner allocator 문자열을 owning ValueInput으로 복제했다. ConstBoundAccess private root_text_units에서 동일 authority/revision/layout 및 실제 kind/variant 확인 후 count만 반환하고 상수 작업 debit; 기존 PrimitiveWirePlan::measure→고정 CdrSizeCalculator 재사용. serialize_into preflight/size의 문자열 복제와 길이 비례 budget 제거; 실제 encode는 기존 owning export 1회 유지하며 capture를 직접 사용. pinned dds-cdr `f9363e7a68124da5746da2ca1a2cc6383116c353` ValueCodec.h/.cpp 직접 확인: std::string/std::u16string 전용, view/custom allocator overload 없음. NativeData의 SampleStorageAllocator/owner quota를 std::allocator로 변경하거나 Core 우회/별도 wire writer/새 wrapper class를 만들지 않는다. Core Strict는 wire 길이/marker/UTF 검증, native는 별도 no-NUL/도메인 및 owner 후보 검증(특히 wide interior NUL Core 허용, DAT 거부); 양쪽 검사 유지. StaticTextCodec::size/encode/decode는 std allocator 값과 동일 Core 사용, DAT 비의존 유지; 공용 wire 구현은 이미 Core. f1 prepare_payload_candidate/begin_stage/commit 경로 및 fixture 소스 재검토: domain InvalidArgument→Malformed, layout mismatch InvalidArgument, same-owner stage/rollback 유지; malformed와 잘못된 target 동시 발생 우선순위는 DCR-383 리뷰 OPEN. native_text_codec_test에 70,000 unit size와 작은 span preflight의 0 byte budget/ordinary allocation failure, size 출력 보존, 독립 wide interior NUL 실패 후 값/revision/owner charge 보존 추가. native_dynamic_codec_extended_test enum invalid 99 및 valid 7 allocation sweep과 기존 값/charge/revision 보존 추가(양 XCDR/endian 기존 루프). 실제 제품 2/시험 2 수정, 제품 수 143 유지. bare root 003f 계획 소스/감사 범위 종료; graph/aggregate text traversal 및 추가 copy/validation 비용은 003g~i 범위에 남김. 정량 개선, 무할당 encode, zero-copy, 독립 리뷰 통과 주장 금지. 승인 canonical/main/DynamicType/고정 dds-cdr 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], 전체 normative/AST 및 DCR-383/384 독립 리뷰 OPEN, WP13/WP14/G1~G7 OPEN. 다음 RFA-003g: 구조체/Union exact decode의 기존 payload clone 및 신규 후보/기본값/optional/branch 보존 경로 감사; 안전한 전체 교체만 최적화한다. 계정 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003f1: bare scalar/string exact decode 기존 값 복제 제거 (PARTIAL/IN_PROGRESS)

부모 `c7f31ca94e021b813dadb1f36d9dc745990f8e51`. DCR-378 최적화 우선. 기존 DynamicDecoder bare leaf의 Core read→old payload clone→write_root_value→seal/commit에서 old Scalar/String 복제 제거. Core가 읽은 정확한 새 ValueInput을 private begin_decode_leaf→기존 begin_stage→prepare_payload_candidate로 전달하여 동일 owner의 신규 leaf를 init_text/FixedScalarStorage 공통 경로로 직접 초기화; old default/value 조회 생략. 이전 값/authority/layout identity/revision/메모리 동시 한도/검증 및 seal/commit 유지. scalar wire 검증을 stage 생성 전에 마치므로 malformed와 target 상태가 동시에 잘못된 경우 오류 우선순위가 달라질 수 있음(독립 리뷰 대상); 유효 wire의 layout mismatch InvalidArgument와 domain InvalidArgument→Malformed 매핑 유지. 일반 Edit/Graph/Aggregate는 기존 clone 유지. Core ValueCodec::read_string/read_wstring은 std::string/std::u16string&만 지원하므로 수신 scratch와 owner 복사는 유지. Core strict Unicode와 NativeData no-NUL/Unicode 검사 유지(특히 Core wide interior NUL 정책 차이 확인). 중간 버퍼/중복 검사 완전 제거, zero-copy 주장 금지. native_text_codec_test에 String8/16 각각 70,000 units old→1→0→large, XCDR1/2 양 endian, 실제 owner headroom/작은 budget, 기존 edit clone 실패 대조, Unknown alias, trailing, 할당 실패/charge/revision 보존 시험 추가. 제품/test 3 수정, 파일 수 143 참고치. DCR-383 PENDING, canonical/main/DynamicType/고정 dds-cdr 불변. 다음 003f2: root text encode의 owning export와 borrowed/scoped native view, Core std::string API/Unicode policy 차이 및 static/dynamic 재사용 검토, scalar allocation/invalid domain regression 및 f1 시험 감사. 고정 Core에 없는 API를 임의 추가하거나 wire 규칙을 재구현하지 않는다. 개선 실익이 없으면 유지 근거를 기록하고 003g로 넘어간다. 컴파일/시험/CI/benchmark/독립 리뷰 미실행 [skip ci], 전체 normative/AST 감사 OPEN, WP13/WP14/G1~G7 OPEN. 사용자 사용량 직접 조회 불가 1배치 종료.


## 2026-12-15 — RFA-003e2: scalar/structure prototype 제거 (003e 계획 소스 반영 완료, 검증 OPEN)

부모 `5b3a5851c6e6455a2fe48b4df5e6e700f1634d5b`. 사용자 지시 "003e모두 진행해": 003e1 KeyHash/TypeObject 이관에 이어 나머지 scalar/structure 저장 prototype 및 caller 시험 이관. ScalarSample.hpp와 StructureScalarSample.hpp 삭제 및 CMake module ownership 갱신. 기존 scalar_sample_test와 loan_clone_allocation_test를 실제 NativeData/FixedScalarStorage/ValueLayout/LoanLease/공통 allocator에 이관. Boolean/Int32/Int64, 선언/alias 기본값, base-first inherited field/optional presence, empty struct의 실제 owner cap, duplicate/invalid input, budget, clone/동일 layout copy/foreign snapshot/active stage/revision 보존 및 할당 실패 sweep을 작성. 이전 scalar 직접 loan, 소멸 이후 payload pin 및 root 접근 허용은 승인 DAT와 다르므로 복원하지 않고 strict-descendant compound LoanLease 및 root revocation/독립 clone으로 검증. 단일 member index 조회는 할당 실패 주입으로 일반 new 비호출 확인 예정; owning selector는 실패 시 기존 출력 보존 시험. StructureSlotLayout/StructureSampleIndexView의 독립 TypeView 및 PMR/allocator fixture 유지. SampleStorageAllocator와 보조 PMR/prepare_sample_storage의 범용성/향후 실제 사용 책임은 RFA-004/003k에서 추가 판단(현 단계 재설계하지 않음). 003e1의 inherited key는 Boolean/Int32 root 범위만, broader KEY admission/표준 판정 OPEN. 기존 303경로 lexical 감사 이후 비교된 모든 생존 변경 소스/시험/build 경로를 직접 검색, 제거 식별자 잔여 없음; AST/외부 caller/전체 1540 함수 의미 매핑 OPEN. 실제 소스/test/CMake 3 수정/제품 2 삭제. 제품 145→143은 참고 지표, 성능 실측 없음. DCR-382 PENDING. 003e1+e2 계획의 제품/시험 소스 이관 완료로 다음은 RFA-003f Scalar/String exact decode의 old value 복제 및 중간 문자열/검증 비용 감사와 안전한 최적화. 003g~l은 이전 제안 순서. canonical/main/DynamicType/고정 dds-cdr 불변, [skip ci], configure/build/compile/test/CI/benchmark/독립 리뷰 미실행; WP13/WP14/G1~G7 OPEN. 사용량 직접 조회 불가.


## 2026-12-15 — RFA-003e1: dynamic KeyHash 공통화 및 TypeObject fixture 이관 (PARTIAL/IN_PROGRESS)

부모 `3487f4a05f345a7d1ee47c55c7d171f04fda13e3`. 사용자 DCR-378 최적화 우선. 기존 FixedScalarKeyHash의 실제 기능(상속된 Boolean/Int32 key, canonical MemberId 순서, schema maximum 8/20, inline/MD5)과 CanonicalKeyProjection/BoundKeyHash의 기능 차이 발견. ValueLayout의 base-first slots 및 원본 declaration site를 재사용하여 기존 canonical root의 상속 blanket reject를 제한적으로 완화(상속된 root의 Boolean/Int32 key만, nested inherited 및 다른 inherited key kind/기존 unsupported flags는 계속 거부). DCR-016의 S07 inherited/nested/general key 표준 판정 OPEN 유지. legacy fixed dynamic hash adapter 및 별도 build-only INTERFACE target 삭제. 실제 NativeData/CanonicalKeyProjection/BoundKeyHash로 기존 fixture 이관: 독립 8-byte/20-byte digest 기대값, nonkey 변경, key 변경, 독립 clone, foreign layout/snapshot 및 slot, cap 실패/출력 보존, active stage 접근 거부. 기존 prototype의 scalar loan 동작은 승인 DAT compound-only loan과 다르므로 재도입하지 않는다. TypeObject import의 alias/required Unknown default, explicit init, clear 실패/optional presence/clone/snapshot 시험을 기존 NativeData로 이관. ScalarSample/StructureScalarSample은 남은 scalar_sample_test 및 loan_clone_allocation_test caller/특수 회계 기능을 검토할 때까지 유지. FixedScalarKeyLayout과 FixedScalarKeyWriter/static allowlist도 독립 static/design/test 책임으로 유지. 전체 external/try_construct 등 기존 preview와 canonical admission 차이는 OPEN; 일반 상속/표준 적합성 확정 아님. 제품 tree 1 삭제 및 4 수정(145개 관찰치), CDR/main/DynamicType/승인 canonical 불변. DCR-381 PENDING. 빌드/컴파일/시험/CI/성능/독립 리뷰 미실행 [skip ci]. 다음 RFA-003e2: ScalarSample/StructureScalarSample 실제 caller 및 공통 allocator/PMR, StructureSlotLayout, scalar/aggregate default/optional/clone/failure sweep fixture 이관을 완료 가능한 범위에서 진행. 이후 003f scalar/text, 003g struct/union, 003h compound collections, 003i 중복 검증/복사, 003j 탐색, 003k clone/transaction/loan, 003l 전체 정합성은 제안 순서이며 증거와 기능 보존에 따라 조정한다. 사용량 직접 조회 불가 1배치 종료. WP13/WP14/G1~G7 OPEN.


## 2026-12-15 — RFA-003d: primitive root exact decode 기존 원소 복제 제거 (PARTIAL/IN_PROGRESS)

부모 `15e5b374bb3e5585c7173703caa444f0155fe895`. DCR-378 최적화 우선. 실제 DynamicDecoder bare primitive Array/Sequence의 완전 교체 경로에만 동일 owner fresh candidate를 적용. count/extent/exact wire length 검사 후 NativeData private begin_decode_collection→기존 begin_stage→prepare_payload_candidate(기존 clone_payload 명칭 정정; 다른 호출은 동일 clone 경로)→TypedBlock private prepare_decode_extent로 최종 길이 vector 직접 구성. old block의 immutable 선언/해소 type·fixed·bound만 재사용, old 원소 복사와 resize를 위한 기존 값/default 조회 제거. C++17 vector value-init은 유지(무초기화/zero-copy 주장 없음). 기존 same-owner allocator, active loan/stage/identity/serial/revision 검사, Core read/fill/domain validation, seal/commit/RAII abort 유지. 새 데이터가 전체 원소를 채우므로 Unknown default는 조회하지 않음; 일반 resize와 edit/graph/aggregate/text/scalar decode 경로는 그대로 유지. DCR-380 PENDING, canonical 계약/고정 dds-cdr/main/DynamicType 변경 없음. 기존 primitive fixture에 old 20,000 Int32(80,000B)→1 원소 shrink, 실제 owner headroom 및 작은 operation budget, 기존 edit clone 실패 대조, allocation failure sweep, 0 count 및 grow, Unknown alias default Array/Sequence 명시 wire와 일반 resize 실패 비교 추가. 실제 제품/시험 tree 4개 수정, 파일 수 변화 없음(146 관찰치). 컴파일/시험/CI/benchmark/독립 리뷰 미실행, [skip ci]. 전체 normative/AST 감사 OPEN. 다음 RFA-003e: ScalarSample/StructureScalarSample 및 FixedScalarKeyHash 실제 사용 관계와 공통 FixedScalarStorage/NativeData/CanonicalKeyProjection 비교, 구형 scalar loan/clone/TypeObject fixture 의미를 승인 DAT/KEY 계약으로 이관 가능한 범위에서 정리. 이어서 graph/aggregate exact decode의 전체 복제 및 중복 native domain scan/self memmove 비용은 별도 감사(이번 미변경). 사용자 사용량 직접 조회 불가 1배치 종료. WP13/WP14/G1~G7 OPEN.


## 2026-12-15 — RFA-003c: legacy collection storage/stage 의존 제거 (PARTIAL/IN_PROGRESS)

부모 `7d86b0dbe14f0ecc084c21eaba2bfa9522ab0490`. DCR-378 사용자 최적화 방향 유지(파일 수 목표 없음). 기존 TypedCollectionReadStorage/TypedCollectionDecodeStage의 제품 caller가 사라지고 TypedCollectionValues alias만 TypedBlock/NativeData에 사용됨을 직접 확인. alias를 TypedBlock private Values에 응집, NativeData friend가 동일 타입을 참조하도록 수정, allocator 직접 include 및 vector 명시 include. 구형 헤더 삭제와 CMake 소유 갱신. SampleStorageAllocator/MemoryResource/prepare_sample_storage는 실제 사용처(StructureScalarSample 등)가 있으므로 유지. 기존 scalar fixture의 allocator/후보 실패/공유 소유 수명 시험을 실제 allocate_shared/vector/공통 allocator로 이관. 승인 DAT의 실제 StagedWrite allocation 실패 sweep, 부분 fill 실패 poison/commit 차단/abort 시 owner bytes·값·revision 보존 및 성공 발행 시험 추가. root range lease API는 재도입하지 않음. 기존 303경로 lexical 감사 이후 수정된 관련 소스/시험 경로 비교·검색 및 후보 tree delta 확인, AST/외부 caller 미검증. 제품 147→146은 관찰치일 뿐 진척률 또는 성능 증거 아님. DCR-379 PENDING. 전체 함수 의미 감사/표준 적합성 OPEN. 제품 실행 의미는 동일한 allocator vector 타입이므로 이번 변경은 구조/컴파일 의존성 정리이며 런타임 개선 수치 없음. 다음 RFA-003d: bare primitive root exact decode의 실제 전체 old payload 복제(PrimitiveWirePlan/DynamicDecoder→begin_decode→begin_stage→clone_payload→TypedBlock::clone_from)와 후보 재할당/기본값 처리 비용을 감사하여 전체 대체의 경우 기존 데이터 복사 제거 가능성 검토. 안전한 범위에서 구현, 이후 ScalarSample/StructureScalarSample/KeyHash 잔여 caller 정리. 그래프/복합/edit stage, Unknown default 및 budget 의미는 임의 변경 금지. 기존 canonical/고정 dds-cdr/main/DynamicType 유지. 빌드/컴파일/시험/CI 미실행 [skip ci]; 독립 리뷰 및 벤치마크 미실행. 사용량 직접 조회 불가로 1배치 종료. WP13/WP14/G1~G7 OPEN.


## 2026-12-15 — 사용자 지시 정정: 파일 수 목표 폐기, 구조·실행 최적화 우선 (CURRENT, 최우선)

사용자 원문: "목표가 꼭 50개는 아니야 최적화가 필요하다는 얘기야". 기존 제품 50개 이하/46개 후보는 강제 목표·완료 조건·진척률 산식이 아니다. 아래 및 과거 문서의 수치 목표, 목표 대비 감축률/잔여 감축 수는 역사 기록으로만 취급한다. 현재 제품 147개(최초 163개 대비 16개 제거)는 관찰 지표일 뿐 성능 개선 증거나 진척률이 아니다.

- 표준 의미/기능, 정확성, 실패 원자성, 소유권, 자원 한도, wire 호환성 및 승인된 모듈 경계를 보존한다. 승인 canonical 42 계약, 단일 공통 TypeArena/NativeData/registry, Traditional/Modern 독립 binding 및 static DAT 비의존, 고정 dds-cdr 직접 재사용은 그대로 유지한다.
- 실제 중복 책임/상태/변환/검사/호출 경로를 근거로 최적화한다. 파일과 클래스는 응집도, 결합도, 변경 영향, 컴파일 의존성, 테스트 가능성, 공개 API/ABI, 실제 hot path의 시간·메모리 비용을 보고 통합 또는 분리한다. 파일 수 때문에 giant header, 추가 wrapper, 기능 삭제, 성급한 추상화, 불필요한 CPP 분리 등을 하지 않는다. 필요한 경우 파일 증가도 허용한다.
- 각 변경은 기존 main/DynamicType/현행 공통 구현 및 표준/계약을 대조하여 필요성, 중복 여부, 호출자, 비용 가설, 보존 기능 및 회귀시험 계획을 기록한다. 성능은 이후 동일 환경·동일 데이터·동일 설정의 전후 benchmark로 검증한다(생성/접근/대량 collection/직렬화·역직렬화, CPU 시간·할당/복사·peak 메모리·대형 payload). 측정되지 않은 개선은 기대 효과 또는 가설로 명시한다. 파일 수로 성능을 추정하지 않는다.
- 완료 판정은 책임과 의존성의 적절성, 실제 불필요한 중복 제거, 기능/표준 보존, 독립 리뷰 및 기존 승인 검증 gate로 결정한다. 숫자 목표로 batch를 강행하지 않는다. 진행 보고는 완료 책임/구조 변경/미검증/실측 증거 중심으로 한다.
- RFA-003b 실제 제품 커밋 `0ffee45bc2f4c2d0bf87ec22c87a34dd9de06c7d`, 다음 RFA-003c는 TypedCollectionValues/legacy storage/stage의 실제 사용 관계부터 분석하고 이점이 입증 가능한 범위만 변경한다. ScalarSample/StructureScalarSample 등도 실제 책임을 확인 후 유지/통합/분리 판단. 기존 삭제분은 자동 복원하지 않되 기능 보존 및 구조 적정성을 리뷰한다. 이번 DCR-378은 사용자 지시의 정정 문서만 변경한다. 빌드/시험/CI 금지 및 [skip ci], 배치별 nonforce commit, 사용량 규칙, WP13/WP14/G1~G7 OPEN 유지.


## 2026-12-15 — RFA-003b: primitive collection 전용 저장/Binding 제거 (PARTIAL/IN_PROGRESS)

부모 `77382b256734239bc74856c8fbaf1c624fd70b08`. Boolean/Int32 Array/Sequence sample 4개, XCDR2 dynamic Binding 4개, TypedArrayLayout/TypedSequenceLayout/TypedSequenceReadStorage 3개 총 11개 제품 헤더 삭제. 기존 fixture를 NativeData/TypedBlock/PrimitiveWirePlan/DynamicEncoder/DynamicDecoder로 이관; 양 endian 독립 bare wire, 초기값/기본값, bound, malformed/trailing/short/noncanonical bool, layout identity, same-owner 실제 charged bytes와 후보 동시 한도, active stage, 성공/실패 revision, 다차원 flat 순서 시험 작성. 실제 공통 strict-descendant array loan 중 decode 거부 및 loan/revision 보존은 native_final_aggregate_codec_test에 추가. 구형 root primitive range loan은 승인 DAT의 strict descendant loan과 다른 내부 prototype으로서 재현하지 않으며 raw pointer 장기 pin API를 새로 만들지 않는다. 직전 RFA-003a fixture의 max_live_instances=0 오류를 1로 수정. 기존 RFA-002b 303 경로 lexical caller 감사와 이후 변경된 제품/시험/build 경로를 다시 비교/검색, 삭제 식별자 직접 잔여 확인; 매크로/외부 caller/AST 검증 OPEN. 제품 158→147 (detail 103→96), 최초 163 대비 16개 삭제. DCR-377 PENDING. static 독립 PrimitiveArray/SequenceXcdr2와 4 typed alias는 이번 삭제 범위에서 제외, TypedCollectionReadStorage 실제 alias 및 scalar fixture 잔존. 전체 함수/알고리즘 의미 매핑 및 normative 판정 OPEN. 다음 RFA-003c: TypedCollectionValues 실제 allocator alias를 공통 엔진에 이관하고 legacy TypedCollectionReadStorage/DecodeStage 및 scalar_sample_test의 storage/loan/owner fixture를 NativeData/TypedBlock의 승인 계약으로 이관·제거; 이후 ScalarSample/StructureScalarSample의 KeyHash/loan/type-object caller 정리. 승인 canonical/NativeData 엔진/고정 dds-cdr/main/DynamicType 변경 없음. configure/build/compile/test/CI 미실행, [skip ci], 사용량 직접 조회 불가로 1배치 종료. WP13/WP14/G1~G7 OPEN.


## 2026-12-15 — RFA-003a: 전용 Int32 Union 표본 제거 (PARTIAL/IN_PROGRESS)

부모 `17fd5e140e236e9571d917b7382477eaf9143d8d`. WP04 Union 범위에 한해 main DynamicData/legacy sample/NativeData/FixedScalarStorage 및 승인 DAT를 직접 역추적하여 기존 fixture를 공통 NativeData로 이관했다. Int32DiscriminatedUnionSample.hpp 삭제, ScalarSample의 forward/friend 제거, CMake header 소유 갱신. 기존 시험에서 의미를 이관하고 생성 초기값/동일 branch/비활성 branch/불일치 discriminator/Unknown default/실패 후 값·revision 보존/명시 Unknown 값/no-active item count를 추가 검증하도록 작성(미실행). 후보 tree 비교 5개 실제 source/test/build 경로 delta, 제품 159→158(내부 detail 104→103), 최초 163 대비 5개 삭제. RFA-002b 전수 lexical caller 감사와 이후 부모까지 제품·시험·빌드 경로 변화 없음(문서만 변경)을 확인; 매크로/외부 caller/AST 미검증. DCR-376 독립 리뷰 PENDING. 전체 1540 lexical 후보의 함수별 의미/표준 판정은 OPEN; 범위 한정 선행 감사 후 실제 이관을 수행했으며 나머지 전수 매핑은 계속한다. NativeData 엔진/승인 canonical/고정 dds-cdr/main/DynamicType 불변. configure/build/compile/test/CI 미실행, [skip ci]. 다음 RFA-003b: primitive collection 전용 sample/binding/layout 실제 기능·caller 감사 및 공통 NativeData/TypedBlock/DynamicCodec 이관. 사용량 직접 조회 불가로 1배치 종료. WP13/WP14/G1~G7 OPEN.


## 2026-12-15 — RFA-003-pre: 기존 구현 역추적 원장 확보 (최신, PARTIAL)

부모 `8ebdd939943c7f140e3bee07e9d761b7d133f09f`. main 고정 23/23 및 DynamicType 핵심 4/4 파일 본문 전체 fetch, 각 Git tree byte count 일치, blob SHA 및 source line 기록. [역추적 감사](RFA_REFERENCE_AUDIT.ko.md), 3개 TSV(27 FILE + 1540 lexical 후보). lexical 후보는 중복/호출문/누락 가능, 전수 의미 매핑·표준 판정 아님. DAT union의 main/legacy/NativeData 소스 및 승인 DAT 계약 직접 대조, 동일 branch 보존 및 실패 원자성 fixture 이관 계획 기록. DCR-375 PENDING. 제품 소스 변경/삭제 없음(159개 유지), 테스트/CI 미실행, canonical/Core/main/DynamicType 변경 없음. 다음: TSV의 수동 함수/알고리즘·승인 계약·실제 현행 구현·표준 근거·보존/대체/삭제 판정 보완(OPEN), 특히 WP04 union/collection 선행, 이후 RFA-003a 실제 이관·삭제. 사용자 사용량 직접 조회 불가, 소규모 1배치 종료. WP13/WP14/G1~G7 OPEN. [skip ci].


## 1. 시작점 및 우선순위

- 저장소: `ryudegel/dds-xtypes`; 활성 브랜치: `xtypes-redesign-r2-1-impl-wire`.
- 마지막 실제 제품 코드 커밋: `55045cdfa4ec5eabdba3591ef67b951544791ff7` (RFA-002b). 이 인계 문서의 커밋 이후 최신 원격 HEAD가 있으면 최신 HEAD를 먼저 조사한다. main에는 쓰지 않는다.
- 최초 승인 R2.3 canonical: `1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4`. D1 OWNER_APPROVED / TECHNICAL_CONDITIONAL_GO. [통합 결정](final_review/INTEGRATED_DESIGN_REVIEW_AND_D1.ko.md). 역사적 R2/R2.1 NO-GO 문구가 현재 상태를 덮어쓰지 않는다. WP13/WP14/G1~G7 OPEN; 공개 PSM/ABI, 표준 전체 적합성, 상호운용성, 성능, 출시 미검증.
- 읽기 순서: 이 문서 → AGENTS.md 맨 위 → CURRENT_CHECKPOINT.ko.md 맨 위 → [구조 정리 원장](RFA_REFACTOR_ALIGNMENT.ko.md) → [제품 소스 기준 원장](RFA_SOURCE_INVENTORY.tsv) → [DCR 원장](DESIGN_CHANGE_REGISTER_R23.tsv) → 실제 계약 design/r2/contracts/*.hpp 및 필요한 소스. RESUME/HANDOFF/DEVELOPMENT_STATUS의 과거 이력은 필요한 경우에만 읽는다. 현재 단계는 잔여 기능 추가가 아니라 구조 정리이다.
- 사용자 의도: **기존 코드 재사용은 필요한 알고리즘/구현을 참조한다는 뜻이지, 기존 파일이나 클래스 보존이 아니다.** 새 설계 책임 우선. 다만 별도 개발 완료한 dds-cdr 엔진은 실제로 직접 재사용한다. 표준이 요구하지 않는 레이어, wrapper, adapter, 전용 타입 저장소는 줄인다. 무조건 기존 main으로 회귀하거나 새로 전체 rewrite 하지 않는다.

## 2. 비교 기준: 직접 조회된 소스와 남은 감사

| 저장소 및 고정 기준 | 관찰 사실 | 사용 방법 |
|---|---|---|
| dds-xtypes main `465a1db1800869249ad7a7a0b8fae80d394e8c0a` | include/smartdds/xtypes 아래 제품 header 23개. 기존 DynamicType.hpp 616줄, Descriptors.hpp 157줄, DynamicData.hpp 711줄, IdlTypeParser.hpp 632줄, XmlTypeParser.hpp 546줄, TypeDocumentLoader.hpp 73줄. 자체 XCDR1/2 포함. | 파일/클래스/함수/알고리즘 전수 식별; 필요한 구현만 참고. 표준/성능 검증 없이 그대로 채택 금지. |
| DynamicType main `8cb26cde218ff5fbc67a12ca5886a5c6e9c62d91` | CTypeRegistry.h/.cpp 272/2391줄, CDynamicInstance.h/.cpp 556/3356줄. 타입 모델/생성/파싱과 표본 저장/접근/기존 직렬화 핵심 4파일. 별도 tools/dss_idl_gen.py는 host generator. | 단순한 책임 배치, PIMPL, 실제 데이터 접근 및 저장 알고리즘 참고. DSS SHM, UDP, @cond 같은 전용 기능을 XTypes에 포함하지 않는다. |
| dds-cdr `f9363e7a68124da5746da2ca1a2cc6383116c353` | ValueCodec, CollectionCodec, AggregateCodec, CdrBuffer, CdrSizeCalculator 및 XCDR1/2 제공. docs/integration/MODULE_BOUNDARIES.md 소비자 소유 adapter. | 그대로 pinned 실제 엔진 활용. 별도 CDR 엔진, framing, endian, alignment 구현 금지. native 타입 의미/기본값/ownership 검증과 wire 검사는 구분. |
| 활성 구현 `55045cdfa4ec5eabdba3591ef67b951544791ff7` | 제품 159개 = 158 header +1 cpp (tool GEN 별도 제외). 내부 detail 104개. 초기 163개에서 4개 삭제. main 제품과 동일 경로/동일 blob 없음. | 알고리즘 재사용 여부는 파일명/blob으로 단정하지 않고 실제 함수 단위 추적한다. |

집계 기준: include/, src/, adapters/, frontend/의 제품 C/C++ 파일에서 test/consumer fixture 제외. 독립 host codegen, 설계, 문서, CMake, 시험, 외부 dds-cdr 제외. main 23개와 활성 159개는 완전 기능 동등성의 증거가 아니다. RFA 원장 초기 163개는 역사적 snapshot이다. main/active의 전체 트리 직접 조회 및 주요 main 파일 본문 확인은 완료했으나 **main 23개 전체 클래스·함수·알고리즘 전수 매핑 및 표준 적합성 판정은 미완료**. 기존 main의 구조가 단순하다는 사실과 정확성을 구분한다.

## 3. main 23개 파일의 역할 후보 (전수 파일 목록, 함수 감사 아님)

경로는 include/smartdds/xtypes/ 하위이다. 마지막 열은 물리 배치가 아닌 후보 설계 책임.
| 기존 파일 | 재설계 대응 후보 |
|---|---|
| XTypesCommon.hpp | COMMON |
| Md5Hash.hpp | TYPEID/SIZE; 실제 공통 hash 구현 경계 검토 |
| Descriptors.hpp | MDL/VIEW/PSM descriptor |
| DynamicType.hpp | MDL/VIEW/BLD_CORE/PSM |
| DynamicData.hpp | DAT/PSM |
| PrimitiveCollectionAccess.hpp | DAT bulk / typed block |
| BuiltinTypes.hpp | TOBJ/SUP/DDS_COMPOSE |
| TypeObject.hpp | TOBJ_DTO/TOBJ_PROJECT/TW/TYPEID/TOBJ_IMPORT |
| TypeAssignability.hpp | WIRE_SCHEMA/COMP_NATIVE/COMP_EVIDENCE |
| Xcdr1Serializer.hpp | 고정 CDR + DYN semantic traversal |
| Xcdr2Serializer.hpp | 고정 CDR + DYN semantic traversal |
| KeyHash.hpp | IR/SIZE/CDR key projection |
| IdlTypeParser.hpp | FRONT_IDL |
| XmlTypeParser.hpp | FRONT_XML |
| TypeDocumentLoader.hpp | FRONT_SPI |
| DiscoveryTypes.hpp | LOOK/REGISTRY 및 neutral DTO |
| TypeRegistry.hpp | REGISTRY/TYPEID/TOBJ_IMPORT |
| TypeLookupService.hpp | LOOK/MATCH, wire boundary |
| DynamicTypeSupport.hpp | SUP_COMMON/SUP_STATIC/SUP_DYNAMIC/SUP_CONVERT |
| DynamicEndpoints.hpp | DDS_COMPOSE; 외부 DDS endpoint 통합 보류 |
| IdlGenerator.hpp | GEN 별도 개발 보류 |
| JsonDataSerializer.hpp | TXT; canonical 범위/기능 확인 |
| XmlDataSerializer.hpp | TXT; canonical 범위/기능 확인 |

## 4. 구조 목표 (사용자와 논의한 후보, 확정 ABI/파일 배치 아님)

과거 46개 파일 배치 후보(참고용이며 현재 수치 목표 없음): WP01 Common 2, WP02 TypeModel 2, WP03 TypeBuilder 2, WP04 DynamicData 4, WP05 TypeObject 4, WP06 TypeCompatibility 2, WP07 Serialization 4, WP08 TypeParser 3, WP09 LanguageBinding 2, WP10 TypeDiscovery 2, WP11 TypeSupport 3, 공개/경계 header 16. 30 내부 + 16 공개 = 46. 파일 수에 맞춰 기능 삭제하거나 giant umbrella header로 의존성을 무너뜨리지 않는다. 기존 42 계약(40 내부 책임+고정 CDR+GEN 보류), 11 관리 WP, 한 제품 라이브러리, 단일 TypeArena/NativeData/participant registry, Traditional/Modern 독립 바인딩 및 공통 engine, Static의 DAT 비의존 유지. 비템플릿 구현은 CPP, 템플릿/표준 공개 경로 유지, PIMPL 또는 최소 private 구조, 단일 DLL/SO 목표. 공개 ABI는 아직 미확정.

특히 TypeModel/TypeBuilder/TypeParser는 RFA 최초 원장 기준 27/14/11 = 52개 파일 후보로 과도한 분리 여부 우선 검토. Annotation/Builtin/Scope/descriptor 처리의 실제 책임을 확인하여 공통 타입 모델 및 builder 구현 안에서 묶는다. IDL/XML은 parser 공용 인터페이스와 semantic builder 재사용, XML 외부 의존성 격리 유지. 동일한 이름이나 역할이라고 바로 병합하지 않는다.

## 5. 완료/미완료 상태

- RFA-001 `b0c27662`: 전체 163 파일 후보 매핑, DCR-372, union 시험 잘못된 함수명 2개 수정.
- RFA-002a `61bf65d`: String8/16 시험을 NativeData로 이관, root scalar/text clear whole clone 제거, DCR-373.
- RFA-002b `55045cdf`: 303개 product/test/build/tool 경로 직접 lexical scan, 17 후보 및 공통 helper 참조 확인. String8Sample.hpp, String16Sample.hpp, BasicStringSample.hpp, Int32MapSample.hpp 제거. StringSampleStorage 알고리즘 NativeData private 이관, generic Int32 map fixture 추가, CMake 소유 동기화. DCR-374. 실제 4개 제거. AST/외부 고객 호출자/매크로 전체 검증 미완료. 시험/빌드 없음.
- RFA-002b 결과 표는 [구조 정리 원장](RFA_REFACTOR_ALIGNMENT.ko.md)에 보존. 기존 Int32DiscriminatedUnionSample은 scalar_sample_test 및 ScalarSample friend 사용. 네 Int32/Boolean array/sequence 전용 sample 및 네 Xcdr2Binding은 primitive_collection_decode_test에서 사용; TypedArrayLayout/TypedSequenceLayout/TypedSequenceReadStorage 연계. ScalarSample/StructureScalarSample은 KeyHash, loan_clone_allocation_test, type_object_scalar_sample_test 등 이관 필요. TypedCollectionReadStorage의 실제 TypedCollectionValues alias는 TypedBlock/NativeData에서 사용. map reservation 및 PSM map ID/handle 미완료.
- 기존 WP04 IMPL-064a~c local union publish 및 append journal partial. compound→compound 전체 후보, complex copy/clear/stage/WriteIntent/map handle/loan audit 등 064d~l 보류. 064c 실패 fixture가 진짜 journal append 후 rollback인지 검증 필요. 최근 root clear와 문자열 이관의 예외/owner/revision 보존 미검증. WP07 static compound array/sequence IMPL-164q 보류. SCC advertised extent와 bitset wire 독립 근거 미확정. 기존 WP01~11 미완료 기능 및 독립 검토 DCR은 구조 정리로 자동 완료되지 않는다.

## 6. 새 창에서 수행할 실제 다음 작업

1. **RFA-003a 시작 전에 main 기준 역추적을 선행**: main 23개 고정 소스의 모든 클래스/함수/알고리즘, 승인 계약, 현재 대응 구현, 필요성, 중복, 표준 근거, 보존·참고·대체·삭제, 검증 상태를 행 단위로 기록. DynamicType의 CTypeRegistry/CDynamicInstance도 동일 책임 중심으로 비교. 전체를 읽지 않은 것은 OPEN으로 남긴다. 현재 RFA inventory의 primary는 후보일 뿐 전체 클래스/함수 감사 완료가 아니다.
2. WP04 RFA-003a: Int32DiscriminatedUnionSample의 기존 시험 의미를 NativeData로 이관 후 해당 클래스/friend/header 제거; 이어 RFA-003b 이후 4 primitive collection binding과 legacy sample/layout을 공통 NativeData/DynamicCodec/TypedBlock으로 이관한다. 직접 caller/실제 기능/오류/loan/owner/budget 검토 및 CMake 소유·include·test manifest 동시 업데이트. 각 batch 실제 소스 delta 및 제거 수 확인. 고정 Core 변경 금지.
3. WP04 공통 저장소와 HPP/CPP 구조를 확정한 후 다른 WP도 기존 main/DynamicType의 단순한 책임 배치와 승인 계약 중심으로 정리. TypeModel/Builder/Parser 과잉 분리, IR의 ValueLayout 직접 의존(승인 IR은 WireSchema), DynamicTypeSupport와 DynamicExecutionTypeSupport 이중 구조, FRONT_SPI 차이 우선 조사. 정적 직렬화는 DAT/TypeRef 비의존 유지.
4. 전체 정리 후 RFA-010 설계/기능 정합성 감사 → RFA-011 독립 리뷰 요청 자료 준비(Gemini/Claude 별도 전달 가능한 고정 SHA와 읽을 수 있는 소스, class/function 매핑, 삭제·변경 근거, DCR, 기능·실패·메모리·성능·ABI·wire 검증 계획 및 미검증 범위). 독립 리뷰를 실제로 받지 않았으면 완료라고 쓰지 않는다. 이후 잔여 기능 개발 재개(RFA-012), 구현 전체 완료 후 기존 승인 순서대로 configure/build/compile, 모듈 시험, 통합, 벤더 상호운용성/성능 검증. 현재 단계 CI/빌드/시험 실행 금지 및 [skip ci] 유지.
5. C++17, Windows/Linux, OMG DDS-XTypes 1.3 baseline; 1.4 beta 별도 참고, normative 근거 확인. 표준 명칭 및 한국어 주석. 한 배치마다 실제 소스/문서와 DCR 추적 및 nonforce expected HEAD 커밋, 원격 HEAD 검증. 사용자에게 새 질문 반복 금지. 전체 소스 확인할 수 없으면 범위를 명시.
6. 사용자 기존 사용량 제한: 주간 잔여 2% 또는 5시간 잔여 15%에 도달하면 중단·커밋. 직접 계정 잔여량 확인 불가 시 명시적 다중 배치 지시가 없는 경우 소규모 1배치만 저장 후 중단. main, dds-cdr, DynamicType 및 다른 브랜치에는 쓰지 않는다.

## 새 창 요청 예시

DDS-XTypes R2.3 구조 정리 작업을 이어서 진행해줘. 저장소 ryudegel/dds-xtypes, 활성 브랜치 xtypes-redesign-r2-1-impl-wire. 최신 HEAD 및 design/r2_3/RFA_RESTART.ko.md, AGENTS.md, CURRENT_CHECKPOINT.ko.md를 읽고 다음 미완료 작업부터 실제 수행해줘.
