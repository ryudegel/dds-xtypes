# RFA-008j — Descriptor/Parser/Provider 구조 최적화 (PARTIAL)

부모 `1b6f98440b0869300646f315852716189e27c0a4`, DCR-470~472 PENDING. 기존 99개 이관 원장/009a 유지. DescriptorProperties/Context/Construction의 12 비템플릿 구현을 기존 binding_model 소유 src/DescriptorModel.cpp로, TypeParser의 5 공통 entry/admission/publication 구현을 기존 type_parser 소유 src/TypeParser.cpp로 분리. 중첩 sequence/map 이름 생성의 단일 bound 임시 vector를 call-local pointer/count로 대체하고 자동 이름 검증 시 descriptor 전체 copy 대신 effective name view를 사용(기존 이름 cap/steps/검증 순서 보존, 이름 재계산은 유지). Mapping require의 성공 경로 inline 유지, 실패 exception 생성은 BindingModel.cpp로 이동. Legacy provider의 전체 문서 검증/이름 검색 구현을 TypeParser.cpp로 공통화, 기존 inline global slot/명시 provider 분리 및 예외/문서 순서 유지; Modern TypeProvider 첫 root와 Traditional 공통 named load가 소비된 vector의 TypeRef를 move. ExternalTypeSource의 직접 set include를 CPP로 이동, 나머지 transitive include/외부 caller 감사 OPEN. 3 기존 시험에 nested map name/자동 이름/legacy duplicate/nil/owning move fixture 작성만. 22 modules/93 detail HPP/13 module CPP/104 tests, 정적 manifest ownership/DAG 누락·중복 0; 제품 158(142 HPP/16 CPP), 기존 설치 archive 수 유지 설계. 실제 configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci], independent review/ABI/performance OPEN. BindingFacade 잔여·BindingMapping 및 Traditional/Modern 무거운 공개 method 배치·전체 WP08/09 caller/include 및 FRONT_SPI diagnostics/peak budget/PSM composition OPEN. 009b HOLD, canonical/main/DynamicType/pinned Core 불변. 사용량 직접 조회 불가 1배치 저장. 상세 RFA_008J_DESCRIPTOR_PARSER.ko.md.


## 소스 변경 및 책임

| 파일 | 이전 bytes | 이후 bytes | 조치 |
|---|---:|---:|---|
| DescriptorProperties.hpp | 18268 | 8307 | 이름/멤버 property 평가의 복합 구현은 CPP, from_spec template/값·작은 함수 유지 |
| DescriptorContext.hpp | 9485 | 2220 | map key/enum/member context 평가 CPP |
| DescriptorConstruction.hpp | 13196 | 4379 | construction, flags/context 조합, member insertion CPP |
| TypeParser.hpp | 9040 | 6058 | 공통 URI/document/option/root publication CPP |
| BindingMapping.hpp | 23940 | 23537 | Ok fast path inline, exception construction CPP |
| ExternalTypeSource.hpp | 6825 | 6859 | validation/search CPP, legacy slot inline 유지, 직접 set include 제거 |
| TypeProvider.hpp | 1014 | 1074 | 소비된 첫 root 소유권 이동 및 직접 표준 include |
| src/DescriptorModel.cpp | 0 | 29124 | binding_model 기존 object owner |
| src/TypeParser.cpp | 0 | 4827 | type_parser 기존 object owner |
| src/BindingModel.cpp | 75840 | 76592 | 기존 owner에 modern 예외 생성 추가 |

7 HPP UTF-8 bytes 합계 81768 → 52434 (−29334). HPP 142 유지, CPP 14→16. 파일 수 및 header 크기는 관찰치이며 성능·진척률이 아니다. 기존 99개 이관을 반복하거나 기존 이동 원장을 수정하지 않았다.

## 함수/알고리즘 및 보존 조건

- DescriptorModel: implicit_collection_descriptor_name; TypeDescriptorProperties::check_properties_with_name; MemberDescriptorProperties::from/check_properties; plan_enumerated_insertion; assess_member_insertion; check_existing_member_descriptor; check_type_descriptor_context_with_name 2 overload; check_member_descriptor_properties; create_descriptor_builder; add_descriptor_member. 기존 property/context public-internal entry 시그니처 및 기본 인자 유지. borrowed name은 call-local이며 저장하지 않는다. 빈 자동 이름 preflight와 이후 검증의 순서/두 번째 이름 계산을 유지해 기존 오류 분류를 바꾸지 않는다. 중첩 SequenceSpec/MapSpec의 임시 1-element vector 제거, ArraySpec dimensions는 기존 연속 저장소 직접 순회. 이름 256-byte cap 및 순차 step debit 그대로. 함수 body는 변경한 이름/경계 코드 외 원문 이동.
- TypeParser: load_document/load_uri/check_text/check_options/parse 5 구현 본문 이관. explicit resolver/backend, shared immutable root provenance, OperationBudget charge, success-only output swap 및 기존 error status 그대로. FRONT_SPI 진단/정확 peak budget은 아직 구현되지 않았다.
- Mapping: require(Status,BindingOperation) Ok fast path, 실패 시 기존 classify_operation과 동일 exception 종류/문자열을 throw_binding_error로 전달. 기존 Traditional numeric constexpr mapping 및 template invoke 유지. 예외 호출에서만 새 out-of-line call.
- Legacy provider: ExternalTypeLoading::validate_loaded_types/find_named, 기존 ordered set/string_view와 canonical name 검사, nil/duplicate 및 결과 순서 동일. load는 provider 획득/호출 전에 기존 input/path 검증 유지, explicit provider가 global slot을 참조하지 않음. 전역 slot 및 exchange는 기존 inline 유지(DSO 정책 변경 금지). take_first와 named load는 소비된 vector의 owning TypeRef 이동, 기존 first/named lvalue 복사 계약 그대로. Modern TypeProvider 직접 호출 변경; Traditional create_type_w_uri/document 기존 named load 재사용(공개 signature 불변). 전체 public wrapper 재배치는 미수행.

## 계약 및 검증

기존 approved FRONT_SPI의 explicit resolver 및 success-only owning result 원문, TypeArena의 uint32_t bound 및 vector dimensions, 기존 WP08/09 owner와 설치 packaging 원문을 대조. XTypes 1.3 baseline을 변경하지 않는다. 신규 canonical semantic 권위/저장소/새 archive 없음. 기존 009a 유지.

원격 staged tree와 module manifest를 JS 텍스트로 대조: 22 modules, 93 detail HPP, 13 src CPP, 104 test entries. detail/src 누락·중복 0, dependency DAG 선언 순서 정상, 삭제 0, workflow 경로 0. 기존 build-only runtime object collection 및 single-product/installed preview가 owner manifest를 소비하는 원문 확인. 컴파일러/AST/링커/설치 프로그램은 실행하지 않았으며 외부 caller 전체와 실제 링크 순서·ABI 검증 미완료. 기존 descriptor_properties_test, descriptor_construction_test, type_parser_boundary_test에 회귀 fixture 추가(실행 금지). 예상 효과: 이름 생성시 임시 heap 할당 감소, descriptor copy/refcount 감소, header parsing 반복 및 exception code duplication 감소. 실제 할당 횟수/메모리/실행 시간/compile time은 미측정.

다음 RFA-008k: BindingFacade 남은 DynamicType/DynamicTypeBuilder/FactoryCore의 무거운 공통 구현·중복 책임, BindingMapping의 비템플릿 mapping과 Traditional/Modern public API의 독립 owner/호출 경로, IdlTypeParser 및 WP08/09 include closure/외부 caller lexical inventory. 실제 global provider PSM composition 및 full FRONT_SPI diagnostics/budget은 별도 미완료로 추적. 전체 RFA-008 source disposition 및 최종 감사까지 009b HOLD. WP13/WP14/G1~G7 OPEN, 독립 리뷰 PENDING. 빌드/시험/CI 금지 유지.
