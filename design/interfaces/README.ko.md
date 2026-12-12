> **T0 KeyHash DAG (2026-12-12)**. 현재 21개 헤더와 compile-only 예제. 공통 KeyHash 입력, 정적 typed access, 동적 storage 어댑터를 분리했다. 정적 KeyHash의 동적 read-only/data/codec 및 runtime plan 전이 의존은 구성 실패다. 소스 manifest와 [검증 근거](../../docs/reviews/R0_34_T0_DRAFT_KEY_BOUNDARY.md)를 참조한다.

> **R0.34-EqualityBuiltin:** Native exact resolved comparison and major builtin edit paths implemented; see [checkpoint](../../docs/reviews/R0_34_EQUALITY_BUILTIN.md). Public standard equals and remaining operation mapping still pending.

> **R0.34-BuilderMetadata:** Native custom annotations, member defaults and incomplete-draft descriptor queries implemented. See [metadata checkpoint](../../docs/reviews/R0_34_BUILDER_METADATA.md). Exact standard facade, builtin annotations and equality remain pending.

> **R0.34-BuilderCore:** Native TypeGraphDraft, TypeBuilderCore and TypeBuilderFactoryCore implemented. See [builder checkpoint](../../docs/reviews/R0_34_BUILDER_CORE.md). The draft standard facade still requires full operation mapping and native metadata editing. Do not equate native factories with standard API.

> **R0.34-ReadOnly:** Current implementation and dependent module design gates are in [combined review disposition](../../docs/reviews/R0_34_ARCHITECTURE_REVIEW_DISPOSITION.md). This draft remains isolated; conflicting original signatures are superseded by the gates and will be replaced during each implementation batch. Production internal TypeRef and TypeView now exist; raw graph Builder candidate is not promoted.

> **Latest R0.34-Design-r1 (2026-12-08):** The original R0.34-Design baseline below is historical. Current files and review decisions are in [Dot disposition](../../docs/reviews/R0_34_DESIGN_DOT_DISPOSITION.md) and SOURCE_GIT_BLOBS.txt. 19 draft headers, not separate product DLLs. Current compile graph is design/interfaces/CMakeLists.txt. ModelAccess is internal, ModelDocument opaque, Buffer separate. SerializationPlan.hpp replaces Serialization.hpp; TypeFrontend.hpp and TextDataCodec.hpp replace Frontend/TextData. TextSource.hpp shares diagnostics without parser dependency. TypeRegistration, TypeLookupStore, KeyHash replace DdsIntegration. Mandatory wire options validation is only a draft contract. MapProfile::NotApplicable is explicit for non-profile-sensitive use; no arbitrary compatibility selection. Public install/export policy pending. Prior 13-header names/counts/manifest/test results below describe the original baseline, not current source.

# R0.34-Design: XTypes 전체 인터페이스 선행 설계

## 목적과 상태
사용자 지시에 따라 대단위 기능 모듈 전체의 선언과 연결 계약을 먼저 정한다. 이전 하위 모델 미세 개선 중심 작업에서 전환한다. 이 디렉터리는 **설계 초안**, 설치/배포 API가 아니다. dds::xtypes::draft 네임스페이스를 사용하고 루트 CMake 및 제품 런타임과 연결하지 않는다. 선언-only 함수의 링크/실행은 미구현이다. OMG 표준 IDL과 Traditional/Modern C++ 최종 시그니처는 각 모듈의 구현 단계에서 대조하고 필요한 변경을 반영한다. 현재 13개 헤더, 461라인, 하나의 compile-only 예제, 독립 CMake 검증. P0/P1는 후속 사용 전에 수정하고, 비차단 P2/P3는 이슈 장부에 유지한다. 기능을 생략하거나 표준 위반을 승인하는 전환은 아니다.

## 단일 모델 및 의존성
기존 TypeArena, DeclarationMetadata, ScopedDeclarationModel이 실제 권위 있는 모델이다. TypeRef는 동일 snapshot의 소유권을 유지하고, arena-local node와 metadata 일치를 검증한다. ModelAccess는 내부 연결점이다. 경계의 TypeKind/descriptor/Scalar/DraftTypeDescriptor는 일시적 표현 또는 입력 DTO이지 두 번째 검증 그래프나 값 저장소가 아니다. 다른 arena/빌더의 숫자 ID를 묵시적으로 가져오지 않는다. same_node는 위치 동등성, equals는 표준 의미 동등성, assignability는 방향성 있는 호환성으로 구분한다. draft의 TypeRef는 생산 모델 소유권 설계안이며 아직 bridge implementation이 없다.

직접 header edge (consumer -> dependency):
| Header | Direct dependencies | 역할 |
|---|---|---|
| Model | 없음 (내부 model forward declarations) | 타입 참조, 경계 값, 작업 예산 |
| DynamicType | Model | 읽기 전용 descriptor/member, 예약/정의/import/build |
| DynamicData | DynamicType | scalar/complex/collection/union/loan |
| StaticBinding | Model | 생성된 typed metadata 및 access traits |
| Serialization | Model | semantic lowering/IR와 wire-plan facade |
| DynamicCodec | DynamicData, Serialization | runtime layout 검증 및 bind, size/encode/decode |
| StaticCodec | StaticBinding, Serialization | 생성된 direct Core codec |
| TypeObject | Model | Annex B identity/projection 및 canonical codec 경계 |
| Assignability | Model, TypeObject | target <- source, strong, indeterminate |
| Frontend | Model | IDL/XML/JSON type source parse/lower |
| TextData | DynamicData, Frontend | XML/JSON data codec, diagnostics |
| Codegen | Model, StaticBinding, Serialization | 모델 기반 typed code generation |
| DdsIntegration | Assignability, DynamicCodec | local type lookup/registration/key hash |

실제 구현에서 TypeObject canonical codec과 StaticCodec은 dds-cdr Core에 연결되며, Serialization의 WirePlan은 공통 framework의 facade가 된다. 이 CMake 그래프는 선언 include/compile DAG만 검증한다. 실제 링크/런타임 의존성은 각 모듈 승격 시 추가 검증한다. StaticCodec/StaticBinding의 동적 데이터 역의존 금지. 파서, codegen, DDS product 의존성은 core에 역전하지 않는다. DSS는 범위 밖이다.

## 공통 계약 후보
- 읽기 전용 snapshot/plan은 수명 유지, 변경 불가. immutable publication 이후 동시 읽기 가능하게 설계한다. builder와 mutable DynamicData는 단일 작성자 또는 호출자 동기화; 공유 mutable 데이터의 동시 쓰기 보장 없음. TypeLookupStore의 동시성/잠금 계약은 구현 시 확정.
- Status는 내부 경계용 의미 상태이며 DDS ReturnCode_t의 숫자/ABI가 아니다. 실패 시 기존 out 및 publish된 값은 변경하지 않는다(진단 목록 예외). 예외 변환 및 allocation 실패, invalid handle, failed bind, retry 동작은 구현 시험으로 확인한다. Status 없는 getter의 precondition/exception 정책은 표준 매핑 시 명시한다. 현재 선언은 실패 계약 구현 증거가 아니다.
- MemberId, member index, enum/bit positions, discriminator는 서로 다른 개념이다. discriminator ID/profile 모호성을 임의 숫자로 숨기지 않는다. alias 직접 descriptor와 해석된 base, 선언 순서/상속 조회와 canonical TypeObject 정렬을 별도 의미로 다룬다.
- builder draft ID는 소유자 token으로 검증하고, 예약/정의 후 aggregate members를 추가하는 내부 transaction API로 설계한다. build는 전체 의미 검증 후 불변 snapshot을 만든다. import 시 arena-local ID의 재매핑, SCC, sidecars, limits는 후속 구현에서 검증한다. Draft descriptor의 TypeRef 필드는 비어 있어야 한다. 사용자 공개 Annex C Builder의 단일 root 방식으로의 매핑은 별도다.
- DynamicData는 dense slot/contiguous primitive buffer 후보를 사용한다. Scalar variant는 일반 경계값일 뿐 per-element 저장/dispatch 강제가 아니다. typed bulk API 추가 예정. MemberId/collection index/map key/discriminator selector를 명확히 구분한다. Loan은 move-only, 소유자와 generation을 확인하고, 활성 loan 중 storage 무효화 구조 변경을 차단한다. clone은 깊은 복제 계약. recursive runtime values, optional presence, union default, TryConstruct, map uniqueness, bounds/ranges, nonkey clear는 실제 구현 전 정확한 semantics를 검증한다.
- WireOptions는 XCDR version, endian, framing, sample/key, map profile의 명시적 선택을 요구한다. RTPS encapsulation과 non-RTPS profile을 구분한다. 예제의 PrintedV13은 명시적인 예시 선택이지 벤더 기본값이 아니다. 실제 dds-cdr options/representation constraints와 대응 검증. output vector의 rollback 및 caller-buffer 경로, borrowed input lifetime/no pointer retention, consumed bytes/framing/extra bytes 처리, resource budgets는 구현 계약으로 보강한다.
- 한 semantic lowering(SerializationIR)을 codegen 및 runtime plan이 재사용. dds-cdr framework는 generic execution mechanics를 소유, XTypes는 semantic lowering과 binding 소유. WirePlan identity와 storage layout revision/access binding identity 분리. bind는 instance pointer를 무기한 저장하지 않고 호출 대상 schema/layout/lifetime를 검증하는 설계 후보. static codegen은 IR을 direct typed access + Core 호출로 특수화. 동적 코덱은 prebound slot path; obligatory callback/문자열 lookup 없음. 현재 opcode/handler/storage layout/zero-copy 성능은 미확정이며 측정 없이 최적화 완료를 주장하지 않는다.
- TypeObject opaque handle은 최종 Annex B union/sequence 구조를 대체하지 않는다. Minimal만으로 complete metadata 복원 불가; plain identifier, SCC, equivalence hashes, dependency graph, union inheritance projection/label/ID 정책과 canonical encoding을 실제 Annex B에 대조한다. TypeIdentifierPair의 빈 handle 의미, missing dependencies, import completeness와 identity 비교를 검증한다. TypeLookupStore는 로컬 저장소일 뿐 discovery/RTPS endpoint를 구현하지 않는다.
- Assignability target<-source, strong 및 일반 구분, 정보 부족은 Indeterminate. representation/QoS selection, force validation와 exact-type consistency 등 DDS endpoint policy는 DDS product에 남긴다. 표준 default QoS를 현재 draft bool default와 동일시하지 않는다.
- Frontend는 source text와 diagnostic, optional caller-owned synchronous include resolver로 분리. 자동 network fetch 없음. IDL scope/completeness 및 XML/JSON schema presence를 공통 모델에 lower. XML/JSON type vs data는 별도. Codegen은 relative path/content 반환, 사용자 지정 저장 경로 및 traversal 검증은 실제 generator delivery에서 정의. 데이터 파서/코드 생성기 runtime 필수 의존 없음.
- Traditional/Modern C++ mapping: 공통 구현을 유지하고 façade에서 표준 타입/descriptor 접근 방식, typed get/set, sequence mapping, error/exception 및 ownership을 변환한다. 현재 draft signatures는 어느 vendor ABI나 완전 OMG PSM API도 아니다. Annex C 이름과 대응 관계는 아래 참조. 표준에 없는 convenience/extension은 분리. C++ PSM 및 Traditional/Modern IDL mapping exact version/operation audit pending. TypeSupport 정적 key path와 모든 primitive typed bulk/access, annotation redefinition/presence, enum/bitset roles 등은 구현 단계에 추가할 계약 항목이다.

## 표준 및 구현 참조
- OMG DDS-XTypes 1.3 formal/2020-02-04 https://www.omg.org/spec/DDS-XTypes/1.3/PDF : §7.2 type system/compatibility, §7.3.1/2/4 type representation, §7.4 serialization, §7.5.2 dynamic binding, §7.6 DDS integration, Annex B/C. 이번 단계 Annex C pp291–306 (PDF indices306–321) 주요 DynamicType/Builder/Data 선언 및 kind code 직접 확인; 문서 전체 함수별 검증은 아직 안 함. PDF screenshot index192 요청 실패. Owner exact 1.3 file 미마운트; 1.4 beta 미채택.
- Annex C get_descriptor/get_member/get_member_by_name/get_member_by_index/get_member_count/get_annotation/equals, add_member/apply_annotation/build, DynamicData typed get/set/clear/loan/clone, factories는 operation inventory의 근거. 위 draft는 내부 error/argument order와 group builder 등을 포함하므로 동일 ABI/정확한 표준 시그니처가 아님. get_all_members_by_name, member get_id/get_name/equals, descriptor mutation, 전체 typed access와 collection semantics 포함 완전한 mapping은 구현 시 진행.
- Annex B normative machine-readable https://www.omg.org/spec/DDS-XTypes/20190301/dds-xtypes_typeobject.idl ; schema discrepancy ledger 유지. IDL4.2 formal/22-06-02, DDS-XML, DDS-JSON, DDS 및 RTPS, C++ mapping의 정확한 절/버전은 해당 구현 시 확인. 이번 설계는 새 frontend grammar/conformance 판정이 아니다.
- dds-cdr pinned f9363e7a68124da5746da2ca1a2cc6383116c353의 docs/integration/MODULE_BOUNDARIES.md (blob 4a6f0caf101c971c4ba5f0c3d07a5a438a48410e)와 root CMake (235a6fa13a600d2076c0edf3bfabfce383a7446b) 확인. Core byte engine, consumer-internal object target, explicit profile, offline dependency 정책 유지. dds-cdr source 미변경, adapter implementation/link 미검증. Vendor reference 기존 VENDOR_REFERENCES.md pin 유지, 이번 신규 vendor code review/runtime 없음.

## 사용 예제와 검증
examples/usage.cpp의 example_dynamic, example_static, example_frontend는 실제 호출 흐름을 보여주는 compile-only 예제다. 링크/실행하지 않는다. Builder/ValueLoan/DynamicData noncopyable, DynamicType copyable, WireOptions 명시 선택, const/mutable static member 접근 compile assertion 포함.
재현:
    cmake -S design/interfaces -B build-design -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build build-design
    CXX=clang++ cmake -S design/interfaces -B build-design-clang -G Ninja -DCMAKE_BUILD_TYPE=Debug
    cmake --build build-design-clang
실제 clean design builds GCC14.2 Release/Clang17 Debug 각각 14/14 object compile tasks (13 independent header TUs + usage). Strict -Wall -Wextra -Wpedantic -Wshadow -Werror, C++17. DAG declaration order 및 canonical include ownership 구성 검사 통과. Disposable copy StaticCodec -> DynamicData forbidden include negative configure rejected. Not a complete preprocessor audit. Local logs /tmp/r034-design-logs; SHA256 gcc-final dd9146b63c44d112df272eb85271bd4f746c31c945db93a3021d7ca2e09b98b0, clang-final 4f67beb2cf9a28b5e15f727425fc9e3270f583f963e4888fe03492552d617127, negative ca504442dbbe0385065cbde24605663825ffca811a80560552c31561df27b663. 15 exact draft source/build blobs in design/interfaces/SOURCE_GIT_BLOBS.txt, blob 14d2fe9c021d415b8a6eb4dd3adf1d472010ba56. Production parent manifest docs/reviews/R0_33c_20_SOURCE_GIT_BLOBS.txt (3888b74ae96de9da6665e21e8a13bb412b59560e): 88/88 local hashes matched and unchanged. Existing full regression c-20 57/57 each; not rerun, no new runtime/sanitizer/Windows/benchmark/vendor or independent-review claim. No Actions, main/CDR changes.

## Next: 대단위 구현
R0.34 implementation batch: TypeRef/ModelAccess and read-only DynamicType/Member/descriptor plus graph builder/import/freeze over existing model. Validate each kind, identity/provenance, aliases/inherited member views, recursion, metadata/annotation presence, builder transaction and retry, and direct standard operation map. Promote only implemented APIs out of draft, add production CMake logical target and focused tests. Fix newly reproduced model blockers only before dependent use. Keep existing c-17/c-18/c-19/c-20 review ledger and open F03/R33C16-01 related types, F09, R33C16-07/08/10/11/14, independent delta/50 test files; no full model GO claim. Batch module work, then full regression and major module review. R0.35 DynamicData and typed storage/loan; StaticBinding/IR and static/dynamic prototypes; TypeObject/Identifier, Assignability; frontend and codegen; integration/performance/vendor. Exact order may adapt to real dependency needs. No speculative performance tuning before measured bottleneck unless bounded safety/correctness issue.
