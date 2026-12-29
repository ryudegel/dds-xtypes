# DCR-796 · 고정 구조체 시퀀스 송신

## 측정 근거

TrackData 이력 100개 XCDR2 직렬화, 단위 µs. 정적·동적은 별도 실행이다.

|경로|XTypes Traditional|XTypes Modern|Fast DDS|Cyclone DDS|
|---|---:|---:|---:|---:|
|[정적 DCR-794](https://github.com/ryudegel/dds-xtypes/actions/runs/52485228930)|3.13305|3.21086|3.06461|1.09016|
|[동적 DCR-795](https://github.com/ryudegel/dds-xtypes/actions/runs/52486104226)|23.3764|23.5260|15.6386|—|

## 변경 근거

기존 정적 송신은 점마다 CollectionCodec 콜백과 AggregateCodec 진입을 거쳐 스칼라 세 개를 개별 기록했다. 동적 경로는 크기 계산과 송신에서 각 필드의 주소 확인과 ValueInput 구성을 반복했다. PositionData처럼 구조가 일정한 경우 시퀀스 안에서 이 작업을 반복할 필요가 없다.

- Python 생성기는 두 매핑에서 동일한 필드별 저장 코드를 생성한다. WirePlan은 동적 시퀀스 원소의 필수 슬롯 순서와 폭, 저장 형식을 바인딩한다. 모두 최대 32필드이며 폭이 증가하지 않는 FINAL 스칼라에만 적용한다. 중간 패딩이 필요하거나 가변 필드, 선택 필드가 있으면 기존 경로를 사용한다.
- 동적 송신은 원소마다 소유자·리비전·부모·레이아웃 노드·필드 수와 실제 저장 값을 확인한다. 깊이 한도와 논리적 작업·바이트 차감을 유지한다. 크기 계산은 최초 정렬과 원소 간격을 이용한다.
- NativeSequence는 동일 엔디언에서 1 KiB 단위로 묶어 전송 버퍼에 쓴다. 첫 8바이트 필드의 XCDR1 정렬은 버퍼의 실제 원점을 사용한다. XCDR1 이력은 점 사이 4바이트를 0으로 채우며 끝에 추가하지 않는다. XCDR2는 Core의 DHEADER 처리와 20바이트 원소 크기를 사용한다. 반대 엔디언은 기존 쓰기 경로를 유지한다.
- Core 508825bf의 WriteTransaction, Xcdr2Codec, ValueCodec::write_native_at 및 write_bytes로 충분하여 Core 변경은 없다. 기존 표본과 공개 API, 시험 데이터와 시간 측정 구간은 동일하다.

## 검증 범위

generated-bindings에서 Traditional·Modern 코드 생성 후 이력 0, 1, 10, 42, 43, 51, 52, 100개를 양쪽 엔디언과 XCDR1·2에서 시험한다. 기존 원소별 Core 콜백 출력과 정적·동적 결과를 대조한다. 부족한 깊이 예산에서 출력 보존과 101개 상한 위반을 확인한다. 바인딩 시험 후 정적·동적 벤더 비교를 수행한다. 성공 및 성능 향상 여부는 Actions 결과 확인 전까지 미정이다.
