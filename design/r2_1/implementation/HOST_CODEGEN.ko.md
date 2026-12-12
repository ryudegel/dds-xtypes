# 첫 host primitive codec 산출물

[기존 GEN 설계](../../r2/contracts/GEN.hpp), [직접 Core codec 목록](SERIALIZATION_KEY.ko.md) 및 [정적 plan 경계](WIRE_PLAN_BOUNDARIES.ko.md)를 따른다. 첫 산출물은 Boolean/Int32 array/sequence의 bound·extent를 현재 TypeView에서 구한 static header다. 표준 매핑 코드나 제품 DDS TypeSupport를 생성하지 않는다.

```mermaid
classDiagram
    class PrimitiveCodecGenerator
    class TypeView
    class GeneratedPrimitiveHeader
    class PrimitiveArrayXcdr2
    class PrimitiveSequenceXcdr2
    PrimitiveCodecGenerator ..> TypeView : validates shape and element bound at host
    PrimitiveCodecGenerator ..> GeneratedPrimitiveHeader : relative filename and text
    GeneratedPrimitiveHeader ..> PrimitiveArrayXcdr2 : direct fixed extent
    GeneratedPrimitiveHeader ..> PrimitiveSequenceXcdr2 : direct bounded codec
```

```mermaid
sequenceDiagram
    participant H as Host caller
    participant G as PrimitiveCodecGenerator
    participant M as TypeView
    H->>G: TypeRef, portable stem, local limits
    G->>M: select supported array/sequence and validate resolved element
    alt unsupported kind, name or bound
        G-->>H: explicit error with no generated artifact
    else supported
        G-->>H: deterministic relative header name and owned C++17 text
    end
```

코드 생성자는 native type을 host 호출 중에만 소비한다. 출력은 TypeRef, Builder, DAT, IR 및 parser를 포함하지 않는다. generator는 직접 파일을 쓰지 않는다. class stem은 ASCII letter로 시작하고 이후 ASCII alnum과 single underscore만 허용한다. 고정 prefix로 예약 C++ 식별자와 사용자 문자열 삽입을 피한다. 타입·endian 및 byte cap은 existing codec에 위임한다. 전체 C++ IDE, namespace·IDL generator, dependency graph와 schema-proof manifest 및 코드 생성 결과의 compile/byte 검증은 후속이다.
