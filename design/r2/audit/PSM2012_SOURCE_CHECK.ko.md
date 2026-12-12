# Modern C++ 원문 대조 — 초기 설계 감사

2026-12-12 제공한 ptc-12-10-03.tar.gz 및 ptc-12-10-04.tar.gz의 실제 원본 해시 확인: 274393470373c19257bf1f281616a6027dceeffa3ea07dc0ab429f28090ac44c / d197670bf3818fa4aac515ffdda16d0db78b33f711bb056dfed72b3a4bae8d01. tar의 ../ prefix는 추출하지 않고 member text를 읽음. source ../src/hpp/dds/core/xtypes/{TDynamicData,TDynamicType,TCollectionTypes,TAnnotation,TMemberType,TStructType,TTypeProvider,TypeKind}.hpp 직접 대조, API doc ../../apidocs/html/classdds_1_1code_1_1xtypes_1_1_t_dynamic_data.html 확인. Annex C formal/2020-02-04 인쇄 p.291–306와 동일 API가 아님.

| 원문 위치 | 관찰 | R2 설계 후보 |
|---|---|---|
| TDynamicType.hpp | Reference<DELEGATE>, kind/name/annotations/operator==, protected constructors, DyamicType 오타 | API_MODERN wrapper + VIEW; equality는 native 계약 명시; mutable builder와 immutable handle 분리 |
| TCollectionTypes.hpp | UNBOUNDED=0xFFFFFFFF, DyanmicType 오타, sequence key_type(), TStringType delegate 선언 불일치 | API_MODERN boundary에서 sentinel→native bound 명시 변환; sequence element 접근을 임의로 표준 key_type으로 단정하지 않음 |
| TypeKind.hpp | 구형 category bit flags, CHAR_32_TYPE, UINT_8_TYPE 등 1.3 Annex C와 값/종류 불일치 | enum explicit mapping, 지원 불가 종류 Unsupported, 숫자 cast 금지 |
| TAnnotation.hpp | AnnotationKind와 kind() 반환 TypeKind, EXTENSIBLE 명칭, TBitBoundAnnotation | API_MODERN legacy annotation mapping, APPENDABLE 및 annotation kind와 native kind 구분 |
| TMemberType.hpp | constructor overload 4개, name/type, add/remove annotation; free helpers | immutable VIEW 조회와 BLD_CORE metadata edit 분리; 원문 반환/참조 수명 정확한 감사 필요 |
| TStructType.hpp | parent/member/members/annotation, add/remove return TStructType const, iterator overload duplicate parameter names | API_MODERN mutation semantics 별도 결정; sealed TypeArena 수정 금지, draft/publish 후보 |
| TTypeProvider.hpp | 3개 load_type/load_types overload | API_MODERN_FULL 명시 provider 주입 FRONT_SPI; URI 접근 policy 및 오류 매핑 |
| TDynamicData.hpp + API doc | namespace dds::code::xtypes, uint32_T 오타, setter const, name+value getter signature; 9 public declarations | 원문과 보정안 별도 기록; 1.3 Annex C operation 자동 복제 금지 |

TDynamicData 9개 public declarations의 native routing 후보:
1. constructor DynamicType → ValueLayout::compile + NativeData::create
2. value(id,value) const → typed MemberId write; const reference handle의 mutable data 의미는 review decision
3. value(name,value) const returns T → 원문 모호; 보정안 확정 전 표준 setter라고 주장하지 않음
4. value<T>(id) const → NativeData::read with typed conversion
5. value<T>(name) const → VIEW name lookup at API boundary then NativeData::read
6. type() const → ValueLayout::model_type
7–8. member_type(id/name) const → VIEW; map/sequence public member lookup semantics 별도
9. member_id(name) const → VIEW declaration lookup; sample-index와 구분.
Free value overloads도 동일 원문 결함/의미를 갖는 별도 매핑 대상.

원문 자체 결함은 수정된 표준으로 단정하지 않는다. 원문 선언, 최소 보정 proposed signature, 1.3 대응, extension 여부, error/nil/ownership policy를 구분해 별도 리뷰 결정으로 기록. 현재 초기 대조이며 182 Annex C rows와 모든 Modern source/doc declarations의 전수 매핑 완료 아님. S05/S08 OPEN. 제품 코드/컴파일 없음.
