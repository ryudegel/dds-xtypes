# T1 native Boolean/Int32 표본

원격 부모 `30e904b76a89c8a77c7df533dee27080e9ff6589`, 로컬 부모 `0a863d52fc46481595c535507c8e105f41e7f3f2`, 부모 tree `34a376b39b58bc2d76d8f8060fe2b3dd237beab4`.

T0의 표본과 선언 구분 및 [초기화/loan 상태 계약](../development/DYNAMIC_DATA_VALUE_CONTRACT.ko.md) 중 scalar 부분을 사용한다. ScalarSample은 TypeRef의 같은 snapshot을 보관하며 실제 값은 표본에 속한다. 지원 타입은 Boolean/Int32와 그 alias다. 기본값은 규범 type default, 기존 metadata의 alias default 또는 Unknown이다. Unknown을 가진 Complete alias는 명시값으로 생성·덮어쓸 수 있다. 값 생략이나 clear는 domain_error로 기존 상태를 보존한다. 종류가 틀린 입력은 invalid_argument로 기존 값을 보존한다. DynamicData facade, 구조·union·collection, loan 및 promotion은 후속 작업이다.

Linux GCC 14.2 Release와 Clang 19.1.7 ASan/UBSan, C++17 확장 OFF에서 별도 header object 및 CTest 각 4/4. Native scalar, dynamic_data dependency, 실제 Complete import→scalar 및 기존 import/draft 통합. 전체 내부 의존성 inventory 각 통과. TypeView 이하를 사용하는 독립 dynamic_data 경로는 Builder, PSM, CDR, parser를 의존하지 않는다. 테스트가 기록한 헤더 `f503113d7132bc51522bdcc722e114a3c7f4d91b`, 단위 `8d4d8f232a2c9f77f7fb096beb014378bb31b2eb`, 통합 `016773f8e9379ec2b80677437c1f975a4346ee00`와 일치한다.

T0 OPEN, T1 시작. 이 배치에서 전체 Linux 회귀, LSan, Windows, 벤더, UMAA, 성능 또는 독립 구현 리뷰를 실행하지 않았다.
