# Python IDL 생성기 · GEN-01~08

단일 생성 명령에 필요한 환경은 Python 3.9 이상과 이 디렉터리의 소스다. 표준 라이브러리만 사용한다. 생성한 C++17 애플리케이션은 Python 런타임을 사용하지 않는다. 기존 C++ 생성기는 호환성을 위해 유지한다.

```sh
python3 tools/codegen/xtypes_idlgen.py --traditional benchmarks/vendors/Telemetry.idl -o out/classic/Telemetry.hpp
python3 tools/codegen/xtypes_idlgen.py --modern benchmarks/vendors/Telemetry.idl --wire -o out/modern/Telemetry.hpp
python3 tools/codegen/xtypes_idlgen.py --modern -I tests/idlgen/shared tests/idlgen/Device.idl --wire --depfile out/dev.d -o out/dev.hpp
python3 tools/codegen/xtypes_idlgen.py --traditional benchmarks/vendors/Telemetry.idl --metadata -o out/types.hpp
```

기본 출력은 독립 헤더다. 같은 프로그램에는 같은 IDL의 매핑 하나만 사용한다. `--wire`는 같은 C++ 타입에 TypeSupport를 연결하고 공통 템플릿 헤더를 복사한다. DDS-CDR Core, XTypes 헤더와 라이브러리가 필요하다. `--metadata`는 wire를 포함하며 추가로 기존 XTypes 파서와 TypeObject 어댑터에 링크한다. 등록 시점에만 포함된 IDL을 읽어 표준 객체를 투영한다. 빌드 예시는 [CMake](CMakeLists.txt)와 [소비자](../../tests/idlgen/use_python_output.cpp)를 참조한다.

## DCR-796 고정 구조체 시퀀스

`--wire` 생성 코드는 같은 버전의 XTypes wire 헤더(NativeSequence.hpp 포함)를 사용한다. 필수 스칼라의 폭이 선언 순서대로 같거나 작아지는 FINAL 구조체를 대상으로 Python이 필드별 저장 위치를 확정한다. 포인터·가상 함수·C++ 구조체 패딩을 전송하지 않는다. 송신 바이트 순서가 호스트와 다르면 기존 원소별 코덱을 쓴다. 사용자 호출은 TypeSupport::serialize로 동일하다.

## 구현 범위와 근거

|단계|구현 및 검증 대상|
|---|---|
|GEN-01|기존 타입 선언과 별도 TypeSupport 타입을 구분했다. Python 출력은 하나의 응용 타입으로 저장·송수신한다. 정적 경로에 DynamicData 변환을 넣지 않는다.|
|GEN-02|Traditional 공개 멤버와 Modern 접근자, 가변 참조, 복사·이동 설정 함수. C++17 대상이다.|
|GEN-03|octet, string/wstring, 중첩 구조체, sequence, 고정 배열, map, optional. 문자열과 컬렉션 상한은 송수신 시점에 검증한다.|
|GEN-04|enum, bitmask, 판별식 union, 구조체 상속, key/id/autoid/optional/must_understand/bit_bound/position/value 및 확장성.|
|GEN-05|생성한 구조체의 TypeSupport가 같은 타입을 직접 처리한다. 필드 ID와 멤버 포인터를 생성할 때 확정한다.|
|GEN-06|기존 Core의 XCDR1·2, 양쪽 엔디언, bare 크기 및 최대 크기, 독립 수신 후보와 완전 소비 검사. 최대 크기가 유한하지 않거나 계산 한도를 넘으면 빈 optional이다.|
|GEN-07|기본 키의 ID순 XCDR2 BE 투영과 기존 KeyHash 정책. publish_metadata는 project_generated_objects로 Complete·Minimal 객체를 조회 저장소에 반영하고 TypeInformation을 반환한다.|
|GEN-08|여러 입력 파일, 중첩 모듈, 상대 include 및 -I 검색 경로, 중복 포함 제거·순환 거부, 의존 파일 목록과 원자적 헤더 교체.|

```cpp
Bench::TrackData sample;
sample.track_id(7);
sample.name("TRK-0001");
xtypes_gen::Bytes body;
using Support = Bench::TrackData::TypeSupport;
bool ok = Support::serialize(sample, xtypes_gen::Version::XCDR2, xtypes_gen::Endian::LITTLE, body);
```

생성된 IDL에서 별도의 선언 정보가 없는 익명 배열·시퀀스·맵은 원소와 키의 식별자, 경계, 플래그를 담은 plain TypeIdentifier로 표현한다. 이미 보존한 TypeObject 결정이 있으면 이를 우선한다. 일반 project_objects의 입력 정책은 그대로 유지한다.

### DCR-794 타입 변환 및 매핑 확장

```sh
python3 tools/codegen/xtypes_idlgen.py --xml benchmarks/vendors/Telemetry.idl -o out/Telemetry.xml
python3 tools/codegen/xtypes_idlgen.py --json benchmarks/vendors/Telemetry.idl -o out/Telemetry.json
python3 tools/codegen/xtypes_idlgen.py --modern --wire -DEXAMPLE_CAPACITY=8 -I tests/idlgen/shared tests/idlgen/Device.idl --manifest out/Device.json -o out/Device.hpp
```

- XML은 XmlTypeSource의 types 문서다. 등록 및 엔티티 생성은 호출자가 담당한다. 숫자 상수는 참조 위치에 반영된다. XML로 표현하지 못하는 사용자 주석 정의, 명시적 union 분기 ID·must_understand, 일부 중첩 컬렉션은 오류로 보고한다.
- JSON은 프로젝트 고유의 dds-xtypes/idl-model-v1이다. 타입 선언과 주석, 상수, 멤버 ID, 분기, 경계를 보존한다. OMG DDS-JSON 호환 및 런타임 JSON 로딩은 제공하지 않는다.
- 객체형 매크로, -D, define/undef, ifdef/ifndef/else/endif를 지원한다. 사용자 주석의 정수·문자열·Boolean 인자는 JSON에 보존한다. 함수형 매크로, 일반 상수식과 주석의 전체 의미 검사는 범위 밖이다.
- struct/union 전방 선언 및 sequence와 shared_ptr 기반 간접 참조를 허용한다. 값으로 미완성 타입을 넣으면 C++ 생성을 거절한다. 순환 경로에는 깊이 제한을 적용하고 재귀 최대 크기는 미정으로 반환한다. 필수 external의 null 송신은 실패한다.
- C++ 키워드에 _cxx_ 접두사를 사용하며 IDL 이름은 유지한다. mutable union의 판별자 ID 0과 분기 ID를 구분한다. 구조체 키는 ID순으로 재귀 투영하며 중첩 키가 없으면 전체를 쓴다. optional·external 중첩 키와 시퀀스·맵·union 키는 지원하지 않는다.
- 생성기 검증은 두 매핑에서 XML 재로딩, XCDR1·2 왕복, mutable optional 멤버 추가 전후 양방향 호환을 포함한다. 메타데이터는 등록 시점에 투영한다.

### 제한

전체 IDL 문법은 지원하지 않는다. 단일 파일과 확장 IDL은 각각 최대 1 MiB, 생성된 wire 샘플은 64 MiB, 비기본 컬렉션 반복은 별도 한도가 있다. 기본 컨테이너 자체는 IDL 상한을 강제하지 않는다. 복합 선언을 모두 등록할 수 있는지는 기존 ordinary projection의 지원 범위에 따른다. 상이한 버전의 스키마 간 진화, 전체 언어 매핑 인증과 DDS 엔티티 통합 검증은 별도다. Bitset 전송은 보류한다. 벤더 비교는 generated-bindings에서 생성기와 바인딩 검증 후 수행한다.

## 이전 C++ 호스트 도구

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
