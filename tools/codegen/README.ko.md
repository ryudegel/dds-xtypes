# xtypes_idlgen

단일 IDL 파일에서 C++17 헤더를 생성하는 호스트 도구다. CMake 대상은 `xtypes_idlgen`이다. 다음 예는 생성할 출력 디렉터리가 이미 있다고 가정한다.

```sh
xtypes_idlgen --traditional benchmarks/vendors/Telemetry.idl traditional/Telemetry.hpp
xtypes_idlgen --modern benchmarks/vendors/Telemetry.idl modern/Telemetry.hpp
xtypes_idlgen --modern benchmarks/vendors/Telemetry.idl modern/BlockSupport.hpp --support Bench::Block1048576
```

두 모드는 동일한 IDL 이름을 사용하므로 한 응용 프로그램에는 한 모드의 선언만 사용한다. Traditional은 `track.position.latitude = 37.5;`, Modern은 `track.position().latitude(37.5);`로 접근한다. 기본 출력은 독립적인 값 선언이다. IDL 모듈, 구조체 의존 순서, 중첩 구조체, 정수, Boolean, float/double, char, octet, 문자열, 배열, 시퀀스, optional 필드를 처리한다. `std::string`과 `std::vector`는 선언만으로 IDL 상한을 강제하지 않는다. 상속·재귀·외부 필드·구조체 이외의 최상위 선언과 외부 include는 이 모드에서 지원하지 않는다. 최대 입력은 1 MiB다.

`--support`는 지정한 구조체 하나에 대해 기존 검토 대상 정적 코덱의 별도 타입과 Support를 생성한다. 위 예의 타입 이름은 `generated::Bench::modern::Type_Block1048576`이다. 기존 생성 타입의 field_ 멤버와 Modern get_/set_ 인터페이스는 호환성을 유지한다. TrackData의 값 선언은 두 모드 모두 생성하지만 문자열과 복합 시퀀스를 포함한 정적 TypeSupport는 후속 구현 대상이다. 전체 OMG C++ 매핑이나 DDS 엔티티 등록까지 보장하는 도구는 아니다.

## DCR-783 변경 근거

기존 생성기는 독립 원시 컬렉션에서 uint8_t를 Boolean 저장소로 사용하며 octet을 std::byte로 매핑했다. 구조체에서는 bool과 uint8_t가 이미 구분되지만 scalar_name에서 Byte를 거부해 octet 필드와 배열이 누락됐다. 구조체의 octet에는 정적 scalar와 고정 배열이 지원하는 std::uint8_t를 사용한다. 독립 컬렉션과 union 판별자 정책은 유지한다.

GitHub Actions idlgen 범위는 두 모드로 공통 IDL을 생성하고 각각 별도 소비자를 컴파일한다. 1 MiB Block, 0~255 octet, Boolean, 잘린 입력과 잘못된 Boolean, XCDR1·2 및 양쪽 엔디언을 시험한다. 생성 헤더와 JUnit 결과를 보존한다. 벤더 비교는 보류한다.
