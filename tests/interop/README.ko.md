# B31 · OMG Shapes 상호운용성 회귀 시험

기존 예제와 분리된 선택 시험이다. [OMG DDS 저장소의 README](https://github.com/omg-dds/dds-xtypes/blob/master/README.md)가 소개한 25종 예제는 [고정한 과거 버전](https://github.com/omg-dds/dds-xtypes/tree/46581e53a72374cbe0eb6061eb478a403c32f9b1)에 있다. 현재 master의 다른 시험 모음과 구분한다. 외부 소스나 실행 파일을 제품에 포함하지 않는다.

## 입력과 결과

GitHub Actions의 shapes 작업은 ShapeType.idl, ShapeType.xml, compatibility_matrix.xlsx를 별도 경로에 체크아웃한다. prepare_shapes.py는 세 Git blob ID를 확인하고 빌드 디렉터리에만 변환본을 만든다. 구형 주석의 Key·ID·Extensibility를 IDL 어노테이션으로 옮기고 Extensible은 APPENDABLE로 대응한다. 기본 확장성은 APPENDABLE이다. 원본 XML과 IDL의 키, 필드 순서, ID, 종류, 문자열 한도, 확장성을 양쪽 파서로 비교한다.

행은 IDL writer, 열은 XML reader다. 25×25 방향별 WireAssignability 결과와 NativeConversionPlan의 거부 여부를 대조한다. 허용된 경우 NativeConversion을 실행해 키, 서로 다른 좌표 값, 각도 및 누락 필드 기본값을 확인한다. 동형 거부와 불확정 판정은 실패다. 결과는 shapes 작업의 results.tsv에 남긴다.

원본 Sheet1 C14:AA38은 2015년 자료다. 녹색 54칸은 Y, 빨간색 271칸은 N으로 해석한다. 색이 없는 300칸은 ?로 남겨 반대 방향에서 추론하지 않는다. 기존 표와의 차이는 REVIEW로 분리해 DDS-XTypes 1.3 규정과 대조한다. 이 차이만으로 현재 구현의 통과나 실패를 결정하지 않는다. ERROR는 시험 실패이고 UNMARKED는 원본의 판정 부재다.

## 단계별 범위

- B29에서 입력 25종의 IDL/XML 파싱과 모델 정합성을 확인한다.
- B30에서 625쌍의 방향별 판정 및 데이터 변환을 확인한다.
- B31에서 REVIEW 항목을 판본과 정책별로 판단한다. 별도 DDS 실행 환경에서 벤더·버전·QoS·XCDR 표현과 송수신 방향을 기록하고 실제 매칭·수신·값 검증 결과와 대조한다.
- B32에서 동일 입력을 성능 측정 후보로 사용한다. 현재 시험은 시간 측정을 수행하지 않는다.

이 시험은 프로세스 내 모델 회귀 시험이다. 벤더 간 네트워크 상호운용 및 표준 적합성 인증은 별도 증거가 필요하다.

## B31 · 2015년 표와 다른 두 방향

[Actions #82](https://github.com/ryudegel/dds-xtypes/actions/runs/52769099594) (`91db08b5`)의 `omg_shapes/results.tsv`에서 625건 중 MATCH 323건, UNMARKED 300건, REVIEW 2건, ERROR 0건을 확인했다. 두 칸 모두 과거 표는 N이고 현재 모델은 Y다. 원본의 색상과 REVIEW 분류를 유지한다.

[OMG DDS-XTypes 1.3](https://www.omg.org/spec/DDS-XTypes/1.3/PDF) §7.2.4.4.8 표 19의 구조체 규칙을 XCDR2와 기본 할당 정책에 적용하면 두 Y 판정에 근거가 있다. 아래 방향은 IDL writer에서 XML reader로 읽는다.

| Sheet1 | 방향 | 판정 근거와 변환 확인값 |
|---|---|---|
| L20 | Shape2Final → Shape5Final | Shape5Final의 기반형 Shape1Final을 펼치면 양쪽 모두 `color, x, y, shapesize, angle` 순서다. 순차 ID는 기반형의 마지막 ID 다음부터 이어진다(§7.3.1.2.1.1). ID 0~4, 필드 타입과 optional 여부, 키가 같아 FINAL 조건을 충족한다. `angle`은 1.25로 보존된다. |
| S29 | Shape1Mutable → Shape2Mutable | 공통 ID 0~3의 이름과 타입, 키 `color`의 문자열 한도 32가 일치한다. reader에만 있는 ID 4 `angle`은 키도 must_understand 멤버도 아니다. 비선택 float32이므로 기본값 0.0을 받는다(§7.2.2.4.4.4.7 표 9). |

`omg_shapes_test.cpp`는 두 경우 모두 키 BLUE와 x=11, y=22, shapesize=44를 확인한다. S29는 `prevent_type_widening=false`인 경우다. 이 옵션을 켜면 현재 `WireAssignability::extensible_structure`는 reader에만 있는 필수 멤버로 인해 S29를 거부한다. 과거 표의 정책과 N의 원인은 색상만으로 확정할 수 없다.

실제 매칭에는 reader의 타입 일관성 정책과 양측 TypeObject 제공 여부가 관여한다(§7.6.3.4.1~2). B31은 실제 벤더 간 매칭과 수신값 증거를 확보할 때까지 보류한다.

DCR-901은 원래 625개 결과를 먼저 기록한 뒤, 위 두 방향과 역방향 및 FINAL 불일치 대조군(Shape1Final → Shape2Final)을 별도로 확인한다. 기본 정책으로 허용된 방향은 값 변환도 확인한다. `prevent_type_widening=true`에서는 할당 판정만 추가 확인한다. 보조 시험은 과거 표의 분류나 성능 수치를 변경하지 않는다.
