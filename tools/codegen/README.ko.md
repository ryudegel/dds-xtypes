# Python IDL 생성기 · GEN-01~08

단일 생성 명령에 필요한 환경은 Python 3.9 이상과 이 디렉터리의 소스다. 표준 라이브러리만 사용한다. 생성한 C++17 애플리케이션은 Python 런타임을 사용하지 않는다. XTypes가 관리하는 IDL 코드 생성기와 시험용 생성 스크립트는 Python으로만 작성한다. C++17은 생성 결과·런타임·소비자에 사용한다.

```sh
python3 tools/codegen/xtypes_idlgen.py --traditional benchmarks/vendors/Telemetry.idl -o out/classic/Telemetry.hpp
python3 tools/codegen/xtypes_idlgen.py --modern benchmarks/vendors/Telemetry.idl --wire -o out/modern/Telemetry.hpp
python3 tools/codegen/xtypes_idlgen.py --modern -I tests/idlgen/shared tests/idlgen/Device.idl --wire --depfile out/dev.d -o out/dev.hpp
python3 tools/codegen/xtypes_idlgen.py --traditional benchmarks/vendors/Telemetry.idl --metadata -o out/types.hpp
```

기본 출력은 독립 헤더다. 같은 프로그램에는 같은 IDL의 매핑 하나만 사용한다. `--wire`는 같은 C++ 타입에 TypeSupport를 연결하고 공통 템플릿 헤더를 복사한다. DDS-CDR Core, XTypes 헤더와 라이브러리가 필요하다. `--metadata`는 wire를 포함하며 추가로 기존 XTypes 파서와 TypeObject 어댑터에 링크한다. 등록 시점에만 포함된 IDL을 읽어 표준 객체를 투영한다. 빌드 예시는 [CMake](CMakeLists.txt)와 [소비자](../../tests/idlgen/use_python_output.cpp)를 참조한다.

## 분할 XML 배포

`--xml --preserve-includes`로 만든 OMG·RTI XML은 진입 파일과 하위 디렉터리를 함께 배포한다. 모든 참조가 같은 디렉터리 또는 그 하위로 향하면 기존 파일 배치를 유지한다. 상위 경로(`..`)를 거쳐야 하는 참조가 있으면 생성기가 의존 파일을 `<출력 파일명>.includes/` 아래에 번호순으로 배치한다. 예를 들어 `model.xml`에서 `model.xml.includes/0001.xml`을 참조한다. 번호는 입력 파일 구성에 따라 달라질 수 있으므로 진입 파일을 통해 읽는다. 이전에 상위 경로 참조로 실패한 XML은 다시 생성한다.

## 설치한 생성기로 빌드하기

네이티브 호스트 빌드에서 전체 설치 또는 `xtypes_idlgen` 구성요소 설치를 선택하면 `share/dds_xtypes/codegen`에 Python 파일 4개와 C++ 템플릿 헤더 2개가 함께 설치된다. 이 디렉터리는 통째로 이동할 수 있다. 교차 컴파일할 때는 같은 커밋의 네이티브 호스트 빌드에서 생성기를 설치한다.

```sh
cmake -S . -B host-tools
cmake --install host-tools --prefix "$PWD/host" --component xtypes_idlgen
python3 -E -B -S host/share/dds_xtypes/codegen/xtypes_idlgen.py --modern tests/installed_codegen/Sample.idl -o out/Sample.hpp
```

생성기만 설치하면 C++ 라이브러리는 포함되지 않는다. [외부 소비자 시험](../../tests/installed_codegen/CMakeLists.txt)은 두 프리뷰를 켠 전체 설치본을 새 위치로 옮긴 후 `XTYPES_INSTALL_PREFIX`에 그 절대 경로를 지정해 실행한다. `XTYPES_EXPECT_PRODUCT`에는 해당 빌드의 `XTYPES_BUILD_SINGLE_PRODUCT_ARCHIVE`와 같은 값을 준다. 두 구성은 각각 다른 설치 경로와 소비자 빌드 디렉터리를 사용한다.

- ON에서는 `dds::xtypes`로 생성된 두 매핑의 XCDR1·2 송수신과 메타데이터 게시를 검증한다.
- OFF에서는 독립 C++ 타입을 생성하고 각 프리뷰가 별도 DAT 런타임을 사용하는지 확인한다. 두 구성 모두 각 매핑의 DynamicData를 생성하고 값을 읽고 쓴다.
- XML을 포함한 설치본은 소비자 구성 시 `-DXTYPES_CHECK_XML=ON`을 지정한다. 두 매핑에서 설치한 생성기로 XML을 만들고 설치한 XML 프런트엔드로 읽는다.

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

## DCR-797 · Python 단일 생성 경로

정적 타입, 호환용 Support, 시험용 헤더 및 벤치마크 필드 호출문을 Python 표준 라이브러리로 생성한다. 기존 두 매핑의 소비자 코드는 그대로 사용한다. 외부 비교 대상은 해당 벤더의 공식 도구로 생성한다.

```sh
python3 -S -B tools/codegen/xtypes_idlgen.py --traditional benchmarks/vendors/Telemetry.idl -o out/Telemetry.hpp
python3 -S -B tools/codegen/xtypes_idlgen.py --modern benchmarks/vendors/Telemetry.idl -o out/BlockSupport.hpp --support Bench::Block1048576
```

- 보통은 같은 타입에 송수신을 연결하는 `--wire`를 사용한다. `--support`는 별도 정적 전용 타입의 기존 field_ 필드, get_/set_ 메서드, Support 또는 Codec 인터페이스가 필요한 경우 사용한다. 두 옵션을 함께 지정하면 오류다.
- 기존 단일 입력의 위치 인자 출력(.h, .hpp, .hxx)도 허용한다. CMake xtypes_idlgen 대상의 빌드 디렉터리에 복사되는 진입점은 xtypes_idlgen.py다. 기존 C++ 실행 파일이나 C++ 메모리 내 생성 API에 의존하는 호출자는 Python 명령 또는 support_emitter.GenerationPlan으로 이전해야 한다.
- 호환 출력은 FINAL 구조체·중첩 필드·1차원 배열·기본형 판별자 union·독립 고정 배열 및 bounded sequence를 처리한다. 이전 C++ 전용 객체 그래프 API와 동일한 모든 기능을 제공하지 않는다. Python Profile은 명시적 생성 조건이다. 네이티브 ValidatedProfile의 증명 객체를 대체하지 않는다. 메타데이터를 별도로 내보낼 때 외부에서 공급한 식별자의 길이만 검사한다.
- [기존 호스트 소스와 시험](https://github.com/ryudegel/dds-xtypes/tree/03482a6604df3ac763c226656bdf10965db4d151/tools/codegen)은 Git 이력에 보존한다.
