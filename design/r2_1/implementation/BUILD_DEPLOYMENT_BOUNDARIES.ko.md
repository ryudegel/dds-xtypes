# R2.1 빌드와 배포 경계 분리 — 설계 결정 후보

기준 9ba7762. [통합 설계](../DESIGN.ko.md)의 41개 책임(외부 CDR 포함), 12개 관리 그룹은 유지. 9개 CMake 후보를 숫자 목표나 DLL 수로 해석하지 않는다. 직전 대화의 단일 제품 라이브러리 권장안을 검토 후보로 기록하며 실제 CMake/export/ABI는 변경하지 않는다.

```mermaid
flowchart TD
    APP[SMART DDS / DSS] --> FULL[dds-xtypes 통합 런타임 후보]
    FULL --> N[Native model / builder / data / compatibility]
    FULL --> W[TypeObject wire / dynamic wire]
    FULL --> P[Traditional / Modern facade]
    FULL --> D[TypeSupport / Discovery 선택]
    STATIC[Static only consumer] --> S[Generated typed codec / static runtime leaf]
    S --> C[고정 dds-cdr]
    W --> C
    H[Host parser + generator] --> N
    H --> I[Host semantic IR / size / metadata]
    H -. generated source .-> S
```

| 구분 | 후보 정책 | 검증할 조건 |
|---|---|---|
| 기본 배포 | dds-xtypes 통합 런타임 1개 + 독립 dds-cdr | 실제 SMART DDS ABI/CRT 및 symbol visibility; 내부 코드 재사용 |
| static-only | 별도 선택 경량 source set/target 또는 생성 codec + Core | 통합 DLL만 사용하면 불필요한 load/link 비용이 남을 수 있으므로 독립 빌드 소비자 유지 |
| typeobject_wire | private source set 또는 독립 선택 leaf | native/header closure 없음, 별도 link 검증 |
| traditional / modern | 각각 독립 facade source set | 상대 PSM의 include/link 없음, 명시 interop에서만 결합 |
| dynamic_wire | native data + neutral IR/COMP + Core | TypeObject/lookup/parser 역의존 금지 |
| host | IDL/XML frontend 및 generator, 필요 시 host model/semantic source 재컴파일 | target runtime 전체 의존 금지, cross-build에서 host 실행 파일 사용 |
| runtime XML/IDL | 실제 동적 타입 사용 사례가 있는 경우 별도 선택 parser provider | 기존 XML frontend 및 ExternalTypeSource 재사용; host backend 강제 금지 |

CMake OBJECT/STATIC/INTERFACE 또는 일반 source set 중 어떤 것을 채택할지는 독립 소비자·설치·링크 및 ODR/CRT 확인 후 결정. 같은 비-inline 구현을 aggregate와 leaf에 중복 링크하지 않는다. public install/export의 단일 진입 후보와 내부 dependency proof는 분리. 9개 이름은 기존 문서 추적용이며 통합 DLL 배포나 신규 target 생성 승인이 아니다. 실험용 static/wire 격리 include root를 삭제하지 않는다. G1/ABI/설치 시험은 구현 완료 후. S05 및 D1 OPEN.

## 사용자 범위 조정: GEN은 후속 host 도구

[CodeGenerator 범위 결정](CODEGEN_PHASE_BOUNDARY.ko.md) 적용. 1차 runtime은 GEN 실행·설치·빌드를 전제하지 않는다. 기존/수작업 typed fixture로 static runtime을 검증하고 host dependency isolation은 1차 gate에 남긴다. GEN 자체 구현·리뷰 및 자동 출력 검증은 후속이며 별도 저장소/배포 형식 확정은 보류. 실제 CMake 수정 없음.
