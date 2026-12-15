# RFA-004-1 DAT 전체 물리 배치 입력 감사 (2026-12-15)

- 기준 HEAD: `85167238d213a0196eaf7c9df4f6d50f06be4de7`; tree `f4200125430cb3e2ced4d66850d4366cbfeef87e`. 대상은 현재 CMake `xtypes_headers_dynamic_data`에 속하는 10개 제품 헤더 전부. 설계상 DAT 6개와 WP06/07 인접 4개를 구분한다. 이 단계는 004-2 이후 물리 이관의 입력이며 제품 소스/승인 설계/고정 Core를 변경하지 않는다.
- 승인 기준: `1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4`, DAT.hpp 및 DAT_IMPLEMENTATION_ALIGNMENT.ko.md, RFA_REFACTOR_ALIGNMENT.ko.md, RFA_CROSS_RESPONSIBILITY_AUDIT.ko.md의 X01~X14. 기존 DCR-404의 143개 현행 tree 원장과 구별한다.
- 원문 10/10을 해당 HEAD에서 직접 조회해 blob SHA 및 UTF-8 바이트 473683를 tree와 대조. 파일 원장 RFA_004_1_DAT_FILE_AUDIT.tsv, 함수 후보 원장 RFA_004_1_DAT_METHOD_AUDIT.tsv(473행)를 생성했다. 함수 목록은 주석/문자열 제거 및 brace/indent 기반 선언 후보 추출이다. overload, 한 줄 내부 정의, 매크로, constructor initializer, 복잡한 template/람다 등으로 누락·오탐 가능. AST, 실제 caller 전수, 각 함수의 표준 의미 전수 판정 또는 빌드 증거가 아니다.
- 현재 단계에서 파일별 책임/직접 의존 및 물리 배치 후보는 전 10개에 부여했다. 실제 CPP 이관은 아직 0개, 제품 파일 수 143개 유지. 성능 개선을 주장하지 않는다.

## 1. 원문 범위
| 파일 | bytes | newline 수 | lexical method 후보 | 승인 책임 후보 |
|---|---:|---:|---:|---|
| BulkAccess.hpp | 1996 | 37 | 2 | WP04/DAT |
| TypedBlock.hpp | 28482 | 525 | 31 | WP04/DAT |
| FixedScalarStorage.hpp | 10338 | 194 | 7 | WP04/DAT |
| NativeData.hpp | 380103 | 6186 | 371 | WP04/DAT |
| ValueLayout.hpp | 22826 | 428 | 23 | WP04/DAT |
| NativeSchema.hpp | 11260 | 170 | 5 | WP06/SCHEMA_NATIVE |
| SerializationIR.hpp | 5178 | 134 | 7 | WP07/IR |
| NativeConversionPlan.hpp | 4633 | 92 | 8 | WP06/COMP_NATIVE |
| NativeConversion.hpp | 3607 | 69 | 2 | WP06/COMP_NATIVE |
| SampleStorageAllocator.hpp | 5260 | 141 | 17 | WP04/DAT |

## 2. 기능 책임과 HPP/CPP 결정
| 파일 | 유지할 단일 책임 | 다음 이관 후보 및 금지 조건 |
|---|---|---|
| NativeData.hpp | root/record/payload/authority, 값 접근 및 변경, owner accounting, ConstBoundAccess/LoanLease/StagedWrite | NativeData.cpp 우선 후보. public/internal 선언 및 DTO는 HPP, 비템플릿 cold/large 구현과 process-local identity 발급은 CPP. private storage 및 friend 경계 보존. 템플릿은 실제 instantiation 범위 확인 후 HPP 또는 동일 CPP 내부. 임의 PIMPL 추가 allocation 금지. giant CPP 여부는 책임별 실제 의존 및 재빌드 비용으로 판단, 클래스 분리 강제 금지. |
| ValueLayout.hpp | 불변 TypeRef snapshot, layout node/slot/declared provenance, binary lookup 및 layout identity | compile/WorkResource/identity/비템플릿 lookup CPP 후보. 작은 조회 HPP 유지 후보. NativeData/NativeSchema friend 및 nodes() const& 계약 보존. TypeArena/ValueLayout 통합 금지. |
| TypedBlock.hpp | 같은 owner의 contiguous exact typed block 및 native domain | 생성, scalar/bulk read/write/resize/clone 등 비템플릿 CPP 후보. visit_values/replace/initialize_indexed/validate_block_domain 등의 template 인스턴스 가시성 확인. 별도 Bool/Int32 collection 재도입 금지. |
| FixedScalarStorage.hpp | 고정 scalar의 prepare/default/clear/validate/export | 비템플릿 default/validate/prepare CPP 후보. 작은 width/export는 측정 후 HPP 여부 결정. TypeRef/AnnotationConstant 의미 재사용. native logical width와 wire width 혼동 금지. |
| BulkAccess.hpp | BulkRequest/Result, scoped callbacks, 범위/alias helper | 작은 독립 HPP 유지. NativeData와 합쳐 static/low-level consumer의 dependency 증가 금지. |
| SampleStorageAllocator.hpp | 실제 요청 byte 장부 + STL allocator/PMR adapter | template 유지. ByteBudget 및 MemoryResource 비템플릿 함수 CPP 후보는 link 영향 확인. WorkResource와 합치지 않음(누적 작업 vs live bytes). prepare_sample_storage는 확인된 test caller만 있으므로 제품 전수 caller 감사 후 제거/fixture 이관 후보. |
| NativeSchema.hpp | native declaration→WireSchema projection | WP06 SCHEMA_NATIVE 책임 유지, from_type/from_layout/project_bitset/enumerated_entry CPP 후보. native layout의 private friend와 선언/상속 근거 보존. |
| SerializationIR.hpp | 현재 layout-backed wire execution IR | WP07 IR 책임. 승인 WireSchema 기반 lowering으로 변경 전 단순 파일 이동을 강제하지 않음(X03); DYN bind에만 DAT layout 사용하도록 후속 검증. |
| NativeConversionPlan.hpp | immutable assignment/try-construct plan | WP06 COMP_NATIVE. make/resolve/step CPP 후보; execution 및 native copy와 구분. |
| NativeConversion.hpp | plan을 같은 target stage에 실행 | WP06 COMP_NATIVE. execute/trim CPP 후보. WP11 dispatch와 storage 복제를 새로 구현하지 않음. |

## 3. NativeData 책임 구간 (함수 원장과 연결)
| 원문 행 | 책임 |
|---|---|
| 77–145 | root lifecycle and create |
| 146–327 | selector/scalar and write intent |
| 328–408 | member handle and map key public admission |
| 409–477 | clone/copy/equality/count |
| 478–585 | collection read/write/resize |
| 587–667 | union/map/optional/clear mutation |
| 668–705 | bitmask/bitset |
| 706–742 | root authority and stage entry |
| 743–906 | private owner payload/record/journal |
| 907–996 | registry and count |
| 997–1203 | bitmask/bitset native access |
| 1204–1318 | selector and layout lookup |
| 1319–1514 | typed block and scalar/text fields |
| 1515–1924 | map key/domain/index/pair publication |
| 1925–1987 | root lifetime and scoped pin |
| 1988–2313 | text and collection value storage |
| 2314–2776 | relative selector/handle/reservation/write intent |
| 2777–2940 | identity and instance construction |
| 2941–3247 | union discriminator and branch transaction |
| 3248–3410 | record construction/defaults |
| 3411–3798 | reclaim/clear/optional creation |
| 3799–4137 | clone and exact copy/subtree replacement |
| 4138–4303 | value equality |
| 4304–4695 | indexed initialization and root creation |
| 4696–4816 | candidate structural validation |
| 4817–4927 | exact replacement/candidate construction |
| 4928–4995 | resize publication |
| 4996–5274 | ConstBoundAccess revision-bound read |
| 5275–5745 | LoanLease lifetime/relative access |
| 5746–6127 | StagedWrite mutation and commit/abort |
| 6128–6187 | out-of-class authority entries and map facade |
구간은 검토 편의를 위한 원문 분류로 별도 제품 클래스/파일을 강제하지 않는다. 특히 ConstBoundAccess, LoanLease, StagedWrite가 동일 StorageState 및 revision을 사용하므로 authority 복제/독립 sample storage 금지. stage seal/commit과 CDR transaction은 별도 책임. NativeData class 주석의 과거 'loan/stage 후속' 설명은 이미 구현된 scope와 불일치하므로 004-2에서 실제 현재 범위 및 미검증 한계를 반영한다.

## 4. 확인된 호출/의존 및 중복 후보
- CMakeLists.txt → cmake/XTypesModules.cmake: dynamic_data는 현재 INTERFACE, type_view 의존. 각 모듈 standalone header check 및 17 DAT 시험 목록이 존재. Header include 검사와 링크 검사는 다른 증거다.
- BindingDataReference.hpp L91 NativeData::create; L1~517의 공통 값/loan 경계. Modern include/dds/core/xtypes/DynamicData.hpp 및 Traditional include/dds/xtypes/traditional/DynamicData.hpp는 BindingDataReference를 include한다. 양 binding public ABI/오류 매핑 통합 금지. NativeData CPP 배치 시 두 preview의 링크 closure 확인.
- adapters/dds_cdr/DynamicCodec.hpp L392 SerializationIR::lower_native, L1204 bind_read, L1669/1687 stage, L1741/1772 begin_decode; Core ValueCodec, AggregateCodec, CollectionCodec, Xcdr2Codec, CdrSizeCalculator 직접 include. NativeData/BulkAccess의 typed bytes는 wire bytes가 아님. DAT에서 CDR framing/endian/alignment 재구현 또는 역의존 추가 금지.
- NativeData.hpp L1319~1404 typed owning/block entry와 TypedBlock.hpp L240~384: bulk range, holder, alias, charge 및 native domain. read/write/fill에서 range/width 검사 공유 후보가 있으나 const/read vs candidate/fill vs external write의 capacity/overlap/failure 차이 유지. domain 검사와 Core wire 검사는 대체 관계 아님.
- FixedScalarStorage.hpp prepare/default/validate vs TypedBlock.hpp L335~381 validate_block_domain: enum literal/bitmask/Char16의 동일 선언 도메인 검증 후보. 동일 순수 predicate를 재사용할 수 있는지 WP04 후속에 검토하되 variant 변환, per-element charge, memcpy, Boolean octet, 외부 입력 전체 검증 후 publish를 변경하지 않는다.
- ValueLayout.hpp L336~357 및 NativeData lookup은 이미 COMMON binary_lookup_steps를 공유(DCR-403), 다시 통합하지 않음. ValueLayout L371~389 WorkResource의 cumulative debit은 해제 시 환불하지 않음; SampleStorageByteBudget reserve/release와 PMR resource는 live owner 회계. 하나의 ledger로 합치지 않는다. 두 atomic ID 발급기는 각각 layout/storage authority이고 wire identity가 아니므로 공통 ID 공간으로 합치지 않는다.
- tests/scalar_sample_test.cpp L71/77/82 prepare_sample_storage, L175/181~182 SampleStorageMemoryResource, L285 StagedWrite. 조사한 10개 헤더에서 prepare_sample_storage의 정의 외 호출은 확인되지 않았으나 143개 제품 전수 검색은 이번 범위에서 하지 않았다. 따라서 제거 승인 아님. 별도 template/callback test fixture로 이관 가능성만 남긴다.
- NativeConversionPlan::make → NativeSchema::from_layout → WireAssignability::compare; NativeConversion::execute → bind_read/begin_write/clear/write_slot/commit_checked. exact copy와 try-construct conversion을 동일 구현으로 강제하지 않음. structure 대응 index/count, alias traversal 및 trim 정책은 WP06의 별도 기능/표준 검증 대상.
- NativeData map key parse/format은 PSM text conversion과 native domain 책임이며 CDR wire stream이 아님. UTF 변환/검증은 pinned Core의 실제 공개 Unicode API와 DAT 독립성 비교 후에만 재사용 후보 결정. 별도 CDR 엔진 금지.
- DAT 계약의 read_bulk(비자명 출력 제한), 확장 bitfield/selector 등 전체 signature/표준 정합성 및 deprecated entry 삭제는 WP13 및 해당 구현 gate에 남겨 둔다. 이번 단계에서 미확인 메서드가 없다고 주장하지 않는다.

## 5. 단일 제품 링크 계획 입력 (004-6/WP12)
현재 adapters/dds_cdr/CMakeLists.txt는 pinned dds_cdr OBJECT를 xtypes_wire_core STATIC에 한 번 포함하고 opt-in 단일 product에서 dds::xtypes alias/OUTPUT_NAME을 지정한다. standalone preview와 XML frontend의 opt-in/독립 패키징도 있다. DAT 비템플릿 CPP를 단순 xtypes_wire_core에만 추가하면 CDR 미설정 model/DAT tests 및 header-only preview의 링크가 깨질 수 있다.
- 하나의 실제 DAT 구현 소유 target 및 단일 제품에 한 번 포함하는 물리 구성을 먼저 결정한다. CDR 미설정 standalone DAT verification도 해당 구현을 링크해야 한다. 별도 설치 제품이나 중복 DLL/SO를 추가하지 않는다.
- 현재 preview, independent module, adapter, isolated static leaf, XML opt-in 및 install/export closure를 보존. static leaf에 DAT/TypeRef 의존을 끌어들이지 않는다. 독립 헤더 compile check와 실제 다중 TU link/ODR, install consumer, Windows/Linux, shared ABI 검증은 별도 gate.
- 004-2에서 NativeData 비템플릿 이관을 작은 batch로 시작. 각 batch 원문 signature/noexcept/default arg/template/namespace/friend/inline/ODR/owner lifetime과 CMake 링크 소유를 함께 검사. 실제 수정 전 제품 HEAD 재확인. 004-3~7에서 나머지 배치/단일 제품/최종 최적화 진행.

## 6. 상태
004-1의 지정된 10개 제품 헤더 원문, 파일별 책임, lexical 함수 후보, 확인된 주요 caller 및 배치 판단 기록 완료. **전수 함수 의미/AST·외부 caller·실행 성능·표준 적합성 검증 OPEN.** 제품 코드 변경 없음, configure/build/compile/test/CI/benchmark 없음, independent review PENDING, WP13/WP14/G1~G7 OPEN. 파일 수 목표 없음. 승인 canonical/main/DynamicType/pinned dds-cdr 불변. 계정 사용량 직접 조회 불가.
