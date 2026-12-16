# RFA-008l/m/n — FSR 실제 소스 구조 최적화 (PARTIAL)

기준 `6d64c9e877450477560c8c009e1ea602399c1936`. DCR-474~476 PENDING. 008k 전체 후보 원장을 보존하며 이번 배치는 선택된 실제 소스 개선이다. 사용자 008 전체 진행 지시를 받아 008o까지 검토를 계속한다. 전체 적합성/독립 리뷰 종료가 아니다.

## 008l: 공통 보조 로직·구현 은닉

- BindingFacade의 template boundary는 try + catch-all만 유지, 기존 순서 그대로 UnsupportedDescriptorConstruction / UnsupportedAnnotationLiteral / bad_alloc / length_error / invalid_argument / out_of_range / logic_error / unknown을 기존 BindingModel.cpp의 classify_active_exception으로 통합. 오직 active catch 내부에서 호출하는 계약. Modern result는 기존 Error 재throw 우선 후 같은 classifier 직접 호출. 성공 path에 새 동적 할당이나 예외 분류 호출 없음. 기존 test에 정상 status, 표준 및 사용자 정의 예외, unknown, Modern 분류 fixture 추가(미실행).
- IDL Failure/check/require는 private 구현만이 사용하므로 IdlTypeParser.cpp 익명 namespace IdlParseFailure/idl_check/idl_require로 이동. include 및 이름 정규화 후 기존 grammar/parse body 동일 확인. private Session은 기존 nested class 유지.
- CanonicalBoolean/WireLeafAssignment/TopicPolicy/SourceUsage/AnnotationMemberInsertion 원문 확인. 각각 static/DAT 공통, constexpr leaf, arena vs foundation, usage metadata, type_builder/binding_model 공유 계약이라는 실제 분리 근거 후보가 존재한다. 독립 include의 전체 실제 caller 및 외부 설치 경로 미확인으로 병합/삭제 보류. ByteView/ScalarValue 및 5 compatibility alias는 경량 계약/설치 경계 보존. 100줄 미만이라는 이유만으로 제거하지 않는다. GitHub code search는 해당 활성 브랜치 증거를 반환하지 않아 zero-result를 caller 없음으로 해석하지 않았다.

## 008m: 대형 파일 책임 및 실제 분리

- NativeData.cpp의 4539 이후 ConstBoundAccess/LoanLease/StagedWrite 및 NativeData::loan/return_loan/begin_stage/bind_read entry를 기존 DAT owner 내 src/NativeDataAccess.cpp로 이동. private ConstBoundAccess::text_units template도 사용 TU와 함께 이동. 116 정의 항목(템플릿 1 포함)의 두 연속 source segment를 byte-identical로 대조; 나머지 CPP-local template 식별자 crossing lexical 0. free map wrappers 및 underlying mutation/storage/registry/transaction helpers는 원래 NativeData.cpp 유지. NativeData.hpp 변경 없음; 단일 root/storage identity/owner/loan/stage invariant 동일.
- FSR-001/005: 5676줄에서 권한 facade 구현을 분리하는 구체적 이유; 별도 상태, 클래스, HPP, archive 없음. CMake xtypes_sources_dynamic_data에 한 번 추가; xtypes_dat_objects의 split runtime/preview/product 재사용. 실제 archive extraction/link/ABI는 OPEN. 4537줄 core는 계속 크며 내부 template/공통 mutation closure 분석 전 추가 무근거 분리 금지.
- TypeGraphDraft 1845줄과 TypeBuilderCore는 현재 builder-only INTERFACE이며 DAT/parser/CDR와 독립. 무거운 publish/remap을 CPP로 이관할 경우 compiled owner 및 isolated tests/installation 변경이 필요하므로 이번 무검증 배치에서는 유지. 이후 상세 책임 및 실제 caller 근거 필요.

## 008n: HPP/CPP 및 binding 책임

- BindingFacade 45 정의: restore_builtin 1(AnnotationStringDescriptor friend forward declaration의 inline 제거), DynamicType 11, DynamicTypeBuilder 22, FactoryCore 10 + private make template 1. 모두 기존 BindingModel.cpp에 이관. move body 45/45 원문과 동일 확인. default args는 HPP에만, static 정의는 out-of-line static 제거. nil pointer adapters, scalar/constexpr, public Traditional/Modern PSM interface, template query 유지. Factory get_instance inline identity 유지.
- DescriptorComparison 32개 기존 CPP 정의를 DescriptorModel.cpp에 연속 본문 그대로 이동. 동일 binding_model owner, descriptor properties/context/construction/comparison 응집. BindingModel.cpp는 builtin 및 common binding으로 유지. CPP 간 물리 재배치이며 008i의 99개 HPP→CPP 이관을 다시 계산하지 않는다.
- IdlTypeParser.cpp에 문법 구현의 직접 include 명시; 기존 HPP 전이 include는 외부/시험 caller proof 전 제거하지 않는다. Traditional의 TypeObjectImport 및 ExternalTypeSource 연결, Modern independent wrappers의 별도 owner 이관은 full closure와 실제 ABI/링크 근거 OPEN.

| 파일 | 전 | 후 |
|---|---:|---:|
| NativeData.cpp | 5676 | 4537 |
| NativeDataAccess.cpp | 0 | 1146 |
| BindingFacade.hpp | 638 | 434 |
| BindingModel.cpp | 1216 | 910 |
| DescriptorModel.cpp | 459 | 1082 |
| IdlTypeParser.hpp | 32 | 29 |
| IdlTypeParser.cpp | 1450 | 1467 |

줄 수는 물리 관찰치, 속도/메모리 실측 아님. 159 제품(142 HPP/17 CPP); 새 제품 파일 1개, 삭제 없음. 실제 configure/build/compile/link/install/test/CI/benchmark 미실행, [skip ci]. source body/manifest lexical evidence만. 008l/m/n 모두 부분 이행, 008o에서 최신 파일 원장·남은 caller/책임·gate를 명시. 승인 canonical/main/DynamicType/pinned Core/009a 불변, 009b HOLD.
