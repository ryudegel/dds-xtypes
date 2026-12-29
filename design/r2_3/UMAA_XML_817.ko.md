# DCR-817 · IDL 상수 보존과 C++ 선언

기존 정적 헤더와 XML에서 명시적 상수가 빠졌다. Python 생성기에서 선언 순서와 타입을 보존하고 두 C++17 매핑의 상수를 참조한다.

문자열은 inline const std::string, 수치와 논리값은 inline constexpr로 생성한다. typedef는 using, enum은 enum class를 유지한다. 열거 리터럴을 별도 상수로 중복 출력하지 않는다. IDL 파서는 같은 종류의 앞선 실수와 문자열 상수를 세션에서 참조한다. 상수는 DynamicData 필드와 TypeObject 멤버에서 제외한다.

기준 커밋은 c5789450b5ba525f671e0607338e5b731e87a475이다. DDS-CDR Core 508825bf 고정. GitHub Actions의 XTypes UMAA model에서 검증하며 결과는 대기 중이다.
