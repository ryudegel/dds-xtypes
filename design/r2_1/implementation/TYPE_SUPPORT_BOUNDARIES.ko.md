# TypeSupport·Discovery 및 실제 제품 ABI 경계

[R2.1 통합 설계](../DESIGN.ko.md), [T4 plan](WIRE_PLAN_BOUNDARIES.ko.md)과 [TypeInformation evidence](TYPE_INFORMATION.ko.md)를 연결한다. S05 DDS 공개 ABI와 독립 표준 판정이 없는 단계에서는 제품 PSM과 등록을 구현하지 않는다.

| 담당 | 현재 재사용 | 새 책임 |
| --- | --- | --- |
| SUP_STATIC | direct primitive codec와 fixed scalar key writer | host generator가 생성한 typed metadata와 명시 profile을 들고 static 경로에서만 typed call. native DAT/IR/product endpoint와 분리. |
| SUP_DYNAMIC | native sample와 snapshot-bound primitive 계층 | native schema, profile, 초기값과 owner budget을 처리. Unknown 기본값·외부 plan의 상태는 명시 오류로 보존. |
| SUP_CONVERT | 동일 typed access와 retained schema | 별도 static↔dynamic 변환. destination staging과 exact profile에서 최종 commit. 암묵적 등록·변환이 아니다. |
| TypeDiscovery | 검증된 ID, canonical body 크기 및 제한 equivalence | 순수 불변 evidence lookup, peer/scope/session/continuation과 부분 결과. 광고 중인 객체의 lifetime pin은 실제 owner가 보관. |
| DDS_COMPOSE | Complete preview의 선택적 조합과 두 분리 PSM | 실제 제품 ABI 자료·승인 후 participant 등록, 네 Builtin Type, endpoint/QoS 및 discovery. 실패는 동일 publication transaction에서 복원. |

```mermaid
classDiagram
    class StaticTypeSupport
    class GeneratedStaticCodec
    class DynamicTypeSupport
    class BoundDynamicPlan
    class ConversionBridge
    class VerifiedTypeEvidence
    class LookupStore
    class ProductRegistry
    StaticTypeSupport --> GeneratedStaticCodec : typed samples and profile
    DynamicTypeSupport --> BoundDynamicPlan : native sample
    ConversionBridge ..> StaticTypeSupport : explicit conversion
    ConversionBridge ..> DynamicTypeSupport : staged native values
    LookupStore --> VerifiedTypeEvidence : immutable catalog and pin
    ProductRegistry ..> LookupStore : explicit advertisement
    ProductRegistry ..> StaticTypeSupport : product composition
    ProductRegistry ..> DynamicTypeSupport : product composition
```

```mermaid
sequenceDiagram
    participant U as Application
    participant P as Product registry
    participant E as Verified evidence
    participant L as Local lookup
    U->>P: explicit register after product ABI approval
    P->>E: verify scoped profile, type and identity
    P->>L: prepare lookup record and pin
    alt duplicate conflicting identity or any failure
        P->>L: discard unpublished stage
        P-->>U: prior registry state retained
    else verified admission
        P->>P: publish registration and keep pin
        P-->>U: new handle scoped to participant
    end
```

Static generated code의 lifetime/allocator ABI는 내부 template의 소유 방식을 숨기지 않는다. 각 PSM 연동은 실제 제품 header/CRT/allocator/exception mapping 및 독립 설치가 필요하다. Remote lookup의 partial count, SCC size·group ID와 continuation을 독립 증거로 취급한다. 기존 native preview의 성공을 제품 match/pub-sub 검증으로 사용하지 않는다. 이 문서의 설계와 어느 제품 런타임도 이번 커밋으로 발행되지 않는다.

## 2026-12-13 상세 계약 조정

[TypeSupport 상세 설계](TYPE_SUPPORT_DETAIL.ko.md)가 이전 경계 도식의 상세 선언을 보강한다. SUP_DYNAMIC은 native codec only, TypeInformation 및 registry/TOBJ_PROJECT 의존은 DDS_COMPOSE로 이동. GEN 없이 기존/hand-authored static fixtures 검증. paired advertisement는 양 root pin 필요. 실제 제품 ABI 및 dual-root 등록 조립은 S05 검토 전 미확정.

## 2026-12-13 공통 TypeSupport 및 명칭 변경

[공통 TypeSupport](TYPE_SUPPORT_COMMON.ko.md)가 최신 계약. M09 내부 SUP_COMMON, StaticTypeSupport<T>/DynamicTypeSupport 상속, checked sample references and owning lifecycle; public OMG get_type/registration/conversion separate from internal execution, RTI compatibility wrappers optional. 11 관리 모듈 유지, 활성 41/87 incl CDR, 전체 42/94 incl historical GEN. S05 actual ABI 및 A05/A07/A09 잔여. 신규 개발 문서/코드/보고는 DDS/DDS Core/dds-xtypes/dds-cdr/ddsgen 중립 명칭. 제품/CMake/Core 불변, compile/test 없음. D1 NO-GO.
