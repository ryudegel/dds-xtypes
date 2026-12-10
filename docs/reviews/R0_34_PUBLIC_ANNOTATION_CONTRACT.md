# R0.34 공개 주석 조회 계약

[공식 DDS-PSM-Cxx 1.0](https://www.omg.org/spec/DDS-PSM-Cxx/1.0) ptc/12-10-03 (`274393470373c19257bf1f281616a6027dceeffa3ea07dc0ab429f28090ac44c`)과 ptc/12-10-04 (`d197670bf3818fa4aac515ffdda16d0db78b33f711bb056dfed72b3a4bae8d01`)를 다시 대조했다. `src/hpp/dds/core/xtypes/TDynamicType.hpp`가 선언하는 공통 주석 조회의 반환형, const 지정 및 수명을 프리뷰에 반영했다. 상속된 타입 핸들에서 접근하고 복사나 슬라이싱 이후에도 원래 타입의 불변 주석 벡터를 공유한다. 빈 프로젝션에는 별도 벡터를 할당하지 않는다. 기존 구조체와 공용체는 잘못된 종류의 투영을 검사한다. 일반 타입 참조는 아직 표현할 수 없는 사용자 주석을 보존하고, 2012 PSM API에서 조회할 때 해당 제한을 보고한다. 실제 DDS Core Reference 및 위임자 ABI는 별도 작업이다.

공식 [DDS-XTypes 1.3 Annex B IDL](https://www.omg.org/spec/DDS-XTypes/20190301/dds-xtypes_typeobject.idl) §7.3.4.6.1과 기본형 식별자 표에서 Int8/UInt8은 선언되어 있지 않다. 따라서 Annex C 또는 후속 규격의 값을 현재의 엄격한 Complete 가져오기 프로젝션으로 받아들이지 않는다.

GCC 14.2 Release 및 Clang 19.1.7 Debug ASan/UBSan(`detect_leaks=0`)에서 `XTYPES_TEST_MODULES=type_object`와 두 공개 프리뷰를 설정했다. 각각 27개 빌드 동작, 공개 헤더 독립 번역 단위 포함, CTest 8/8 통과. 부모의 빌드 입력 170개와 현재 7개 변경 경로를 비교했다. GCC 로그 SHA256 `ecd0f7d289c32355b8ae21700e8dbcdbc031d2481b995d37dbdb254b9a537dd0`, Clang 로그 SHA256 `5a90449621a95d38b17b27d4613799942202df3df6d58aae10ece07dc9945ab5`. [Git blob 목록](R0_34_PUBLIC_ANNOTATION_CONTRACT_SOURCE_GIT_BLOBS.txt).
