# T1 고정 구조의 scalar·optional 저장

원격 부모 `a8f2f182f4bb68bed89f26789d725d0705a77867`, 로컬 부모 `356024cbed88d28eb21f0b49324de5b320491440`, 부모 tree `087c28c652acca64e8b5de879a7ff2b87abf3773`.

StructureScalarSample은 기존 StructureSlotLayout의 동일 schema snapshot에 Boolean/Int32 선언과 alias, optional 존재, 실제 값을 대응시킨다. 생성 시 기본값 결정과 명시 입력을 준비하고 모든 필수 값을 확보한 뒤 표본을 제공한다. Unknown 기본값은 필수 명시 입력을 허용하며 clear에서 이전 값을 보존한다. 선언·슬롯 검증과 값 검증에 각각 제한된 work budget을 적용한다. 기존 MemberView 기본값 조회에 shared budget 경로를 추가하여 반복 alias 조회가 전체 값 예산을 소비하게 했다. 이 저장소의 현재 노출 순서는 base-first 슬롯에서 존재하는 값만 포함한다. 인덱스 snapshot은 필요할 때 생성하며 현재 구현의 linear scan과 할당은 hot-path 성능 증거에 해당하지 않는다.

Native 시험은 상속된 명시 기본값과 alias, optional 삽입/삭제에 따른 인덱스 이동, 기존 인덱스 snapshot의 독립성, 중복·종류·범위·한도 오류를 확인했다. Complete import 통합은 필수 Unknown의 생략 및 clear 실패, 명시값과 optional 보존을 시험했다.

Linux GCC 14.2 Release와 Clang 19.1.7 ASan/UBSan에서 같은 후보의 standalone header checks, TypeView 모듈 및 격리 소비자, dynamic_data, 두 import 통합을 포함한 CTest 각 7/7. 전체 내부 의존성 inventory 통과. Windows, LSan, 전체 회귀와 다시 설치, vendor, UMAA, 성능, 독립 구현 리뷰는 이 배치에서 실행하지 않았다. Loan, 구조 안의 composite, promotion, clone·clear_all, CDR 및 공개 PSM은 후속 범위다.
