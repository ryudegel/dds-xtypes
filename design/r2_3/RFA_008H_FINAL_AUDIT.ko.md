# RFA-008e–h — WP08/09 final source disposition (PARTIAL/OPEN)

기준 884474fc762e4cd2356ae71978f016040cc52df7, DCR-461~464. 008a~d source refactor 및 FRONT_SPI, API_COMMON/API_TRAD/API_MODERN/API_INTEROP, FULL contracts, X08~10/X12, STANDALONE_PSM_ABI_DETAIL과 기존 182/73 method mapping overlay를 대조했다. 소스 조치/유지 결정 기록 종료이지 표준/ABI/실행 검증 종료가 아니다.

## 008e Traditional / common mapping
기존 DAT의 COMMON status 변환을 BindingMapping::common_status로 이동하고 data_binding_status 호환 adapter 유지. Traditional numeric ReturnCode 상수는 기존 return_code mapping에서 얻고 실패 역변환 failure_status도 동일 numeric authority 사용. OK를 담은 예외 및 알 수 없는 code는 이전처럼 Error. per-method 결과/exception/nil 선택은 각각 facade에 남긴다. descriptor link, annotation type, explicit interop의 Traditional TypeRef projection은 Access::wrap_model 공유; 기존 immutable arena/node/metadata 유지. 독립 Modern ABI나 public native accessor 추가 없음. binding_mapping_test에 status 전 항목 및 failure mapping static_assert 추가.

## 008f Modern
StructType/UnionType의 add_annotation은 AnnotationAccess::add_root를 공유. 이미 unique 검증된 immutable annotation 목록에서 추가 kind 중복만 확인하고 기존 TypeBuilderFactoryCore::create_type_copy 및 AnnotationInput::apply/TypeBuilderCore::build 재사용. 전체 annotation vector 복사와 hash-set 재검증 및 단일 임시 annotation vector 제거. nil/duplicate/unsupported/target 오류와 이전 snapshot 보존 정책 유지. DynamicData::type은 existing reflect_model 재사용. public aggregate fixture에 nil/duplicate 및 원본 annotation 보존 추가. 새 sample/model engine 없음. 변경된 allocation failure 순서는 review 대상; 측정하지 않았다.

## 008g physical/logical boundary
binding_model INTERFACE는 7 기존 type/descriptor/builtin binding HPP 소유. 13 test owner 이관. DAT reference는 dynamic_type에 남기며 이전 closure 및 CTest label, test selection 유지. psm2012_bridge는 새 direct dependency 명시. 기존 19 module의 transitive header sets 동일, binding_model closure 9 modules/54 HPP, DAT/parser/CDR 없음. 기존 public preview/install 및 DAT 7 CPP object owner, split/single-product archive, optional XML CPP owner 유지. 실제 독립 compile/link/install 이점과 ABI 근거 없이 비템플릿을 임의 CPP로 이동하거나 새로운 archive를 만들지 않는다.
JS manifest/tree 텍스트 검사: 20 modules, 93 detail HPP, 103 tests, 7 DAT CPP 단일 소유/누락 0, DAG 순서 정상; 선택 binding_model/dynamic_type/psm2012_bridge의 11 HPP 직접 include 및 이관 13 test의 transitive include 확인. 전체 AST나 실제 CMake 검증이 아니다.

## 008h method evidence and residuals
RFA_008_METHOD_WITNESSES.tsv: 기존 182 Annex C 및 73 historical Modern 후보의 255 행 각각 현재 선택 public header/lexical token/line witness를 기록. 174 name token, 60 macro invocation, 13 no direct token, 8 selected public class 없음. 같은 이름의 overload/다른 class/호출/필드가 섞일 수 있다. macro invocation은 실제 compile/signature proof 아님. 13 public HPP에서 Traditional↔Modern 직접 cross include 0; optional BindingInterop는 두 preview를 의도적으로 연결한다. 완전한 public class/표준 signature/ABI 지원율로 해석하지 않는다. TypeSupport adapter 등 별도 layer를 public mapping 완료로 보지 않는다.
RFA_008_FINAL_DISPOSITION.tsv에 a–h source change/retained boundary/remaining 기록. full FRONT_SPI diagnostics, source/session peak/depth/complete semantic accounting, full injected PSM composition/global migration, per-method operation-specific status, final _ptr/_var/reference/delegate/allocator/error ABI, verified import 및 007 residuals OPEN. 009 미착수; 다음 활성 WP05/10 범위 확인, 010/011/012 및 승인 gates에서 추적.
제품 152 (142 HPP/10 CPP) 유지. canonical/main/DynamicType/pinned dds-cdr 불변. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN, DCR-458~464 independent review PENDING. 
