# XTypes 내장 XML 리더

> 후속 변경과 검증은 [B43–B51](B43_B51.ko.md)에 기록했다. 아래 내용은 초기 구현 시점의 설계와 측정값이다.

2027-01-01 · 코드 53b8b3a6587b10950694c19a761bfddd02aaef96

## 목적과 사용

외부 XML 라이브러리를 설치하거나 링크하지 않고 기존 XML 타입을 로드한다. 빌드 옵션은 XTYPES_ENABLE_XML_FRONTEND=ON이다. XTypes SDK에서 LocalXmlImport.hpp를 포함하고 XML 문자열은 load_xml_document, 경로는 load_xml_file에 넘긴다. 두 함수 모두 이름이 없거나 잘못된 입력이면 빈 참조를 반환한다. 두 번째 인수는 전체 타입 이름이다. 세 번째 인수는 기본 XmlProfile::Omg 또는 XmlProfile::Rti다. 파일은 해당 디렉터리 아래에서만 include를 해석하고 문자열 간편 함수는 include를 끈다. 별도 루트와 검색 경로를 쓰거나 연속으로 많은 타입을 생성할 때는 기존 ScopedXmlImport와 DynamicTypeBuilderFactory 경로를 사용한다.

```cpp
#include <dds/xtypes/frontend/LocalXmlImport.hpp>
#include <dds/xtypes/traditional/DynamicData.hpp>
#include <iostream>
namespace f = dds::xtypes::frontend;
namespace t = dds::xtypes::traditional;

int main(int argc, char** argv) {
    const std::string xml = R"(<types><module name="Demo">
        <struct name="Reading"><member name="rpm" type="int32"/></struct>
    </module></types>)";
    auto type = argc == 2 ? f::load_xml_file(argv[1], "Demo::Reading")
                          : f::load_xml_document(xml, "Demo::Reading");
    if (!type) return 1;
    auto data = t::DynamicDataFactory::create_data(type);
    if (!data) return 2;
    auto id = data->get_member_id_by_name("rpm");
    if (id == t::MEMBER_ID_INVALID || data->set_int32_value(id, 1500)) return 3;
    std::int32_t rpm = 0;
    if (data->get_int32_value(rpm, id)) return 4;
    std::cout << type->get_name() << " rpm=" << rpm << '\n';
    return rpm == 1500 ? 0 : 5;
}
```

## 구현

- frontend/xml/XmlDocument.hpp의 XmlDocument는 원문이 살아 있는 동안에만 유효한 내부 읽기 전용 트리다. 입력은 변경하지 않는다. 이름과 일반 속성은 string_view로 참조하고 정규화나 문자 참조가 있는 속성만 별도 버퍼에 푼다. XML 1.0 UTF-8, BOM, 주석, 네임스페이스, 내장 엔티티 5종과 10진수·16진수 문자 참조를 처리한다.
- 2 KiB 초기 버퍼에서 시작하는 문서별 C++17 monotonic_buffer_resource에 노드, 속성, 스택, 변환 문자열을 배치한다. open과 close는 반복문에서 자식·형제 링크와 접두사 범위를 관리한다. 노드별 해제와 전역 초기화가 없다. 같은 문서에서 확장 이름이 겹치는 속성, 잘못된 문자, 중복 루트, 태그 불일치를 거부한다.
- XML 트리의 깊이는 256, 요소당 속성과 네임스페이스 선언의 합은 64, 활성 네임스페이스 바인딩은 256으로 제한한다. 기존 원문 크기·요소 수·의미 해석 깊이·include 예산도 적용한다. 입력 크기 제한은 힙 사용량의 절대 상한을 의미하지 않는다.
- frontend/xml/XmlTypeSource.cpp의 Session이 타입 선언, 범위, 상수와 어노테이션을 해석한다. 구문 실패는 가능한 경우 URI와 행 번호를 남기고 직전 문서 결과를 유지한다. XML과 IDL의 해석 경로를 구분하며 기존 팩토리를 그대로 사용한다.
- 타입 선언에 필요한 XML 하위 집합이 대상이다. 일반 텍스트·혼합 콘텐츠를 보존하거나 XML을 작성하는 기능은 없다. RTI copyC의 본문과 CDATA는 검사 후 버린다. DTD와 외부 엔티티는 허용하지 않는다. XSD 힌트는 읽어 오지 않는다. XInclude, XSD 검증, XPath를 제공하지 않는다.
- 설계 참고 자료는 [TinyXML-2](https://github.com/leethomason/tinyxml2), [pugixml](https://pugixml.org/docs/manual.html), [W3C XML 1.0](https://www.w3.org/TR/xml/)이다. 소스와 라이브러리는 포함하지 않았다. 이전 배포본의 고지는 유지한다.

## 로컬 Linux 검증

기존 libxml2 기반 SO(40fb8e97)와 내장 리더 SO를 동일한 소비자 실행 파일로 비교했다. GCC C++17 -O2, Linux x86-64, CPU 2 고정. release/xml.cpp의 --benchmark 경로에서 ScopedXmlImport 설정 후 Demo::Reading 구조체에 int32 멤버를 달리한 원문을 생성했다. 각 크기에서 5회 예열 후 10000/(필드 수+10)의 정수 몫만큼 생성하고 멤버 수를 확인한다. 파일 I/O는 제외했다. 기존 create_type_w_document, build, 멤버 수 확인과 객체 해제가 모두 포함된다. XML 토큰 분석만의 속도가 아니다.

|필드 수|기존 중앙값 µs|내장 중앙값 µs|쌍별 시간 감소 중앙값|내장이 빠른 쌍|
|---:|---:|---:|---:|---:|
|1|18.17|13.83|24.15%|58/60|
|16|90.85|72.68|19.75%|59/60|
|128|630.00|536.95|13.77%|52/60|
|512|2415.35|2169.86|9.39%|54/60|

release/measure.py로 실행 순서를 교대하며 20쌍씩 3회 측정했다. [240개 쌍 원자료](xml-pairs.csv)의 change_pct는 (내장/기존 − 1) × 100이다. 표에는 부호를 바꾼 쌍별 중앙값을 표시했다. 두 시간 열은 독립 중앙값이므로 그 비율과 일치하지 않을 수 있다. 같은 프로그램에서 SO 선택만 바꾸려면 동일한 구버전 공개 팩토리 호출부로 빌드하고 두 런타임 경로를 번갈아 지정한다.

- Linux에서 libxml2 링크 없이 빌드했다. ldd 및 동적 심벌 확인 결과 외부 XML 라이브러리가 필요하지 않다.
- XML 문서·파일·include·동시 세션·RTI·진단 시험과 SDK 소비자 14개 통과. 새 XML 소비자는 공백을 포함하는 경로 및 실패 후 범위 복구도 검사한다.
- xml_reader_stress_test.cpp에서 65,536개 형제 요소와 상한 초과, 고정 시드 변형 입력 100,000건을 ASan·UBSan으로 검사했다. 3,465건은 문법 리더가 수용하고 96,535건은 거부했다. 변형 시험은 문법 적합성 판정용이 아니다. 로컬 ASan의 누수 탐지는 비활성화했다.
- 별도 IDL 회귀로 UMAA 858개 생성과 397개 토픽 전송 12,704건을 통과했다. UMAA XML 전수 결과로 해석하지 않는다. Windows와 최종 Actions는 저장소 담당자가 확인한다.
