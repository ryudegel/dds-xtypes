# 공통 IDL 기반 TrackData 측정 결과

[소스](https://github.com/ryudegel/dds-xtypes/commit/52a443ae179f76a131315e887f7f1039b1fe601e) · [선언 원본](vendors/Telemetry.idl) · [비교 방법](README.ko.md) · [응용 시험](https://github.com/ryudegel/dds-xtypes/actions/runs/52417342096) · [벤더 시험](https://github.com/ryudegel/dds-xtypes/actions/runs/52417781639) · [원본 아티팩트](https://github.com/ryudegel/dds-xtypes/actions/runs/52417781639/artifacts/18100794530)

두 실행의 Telemetry.idl SHA-256은 `6ea981bb9718465a5b7032c0a698aa29b92466973a635b1d676e30f494dda225`로 일치했다. Core 508825bf, Fast DDS 22e61ddb, Fast CDR f55d548e, Cyclone DDS e54e991f. Linux Release, little endian. generated_static_consumer와 psm_dynamic_codec_test 통과 후 응용 측정을 완료했다. 별도 벤더 실행에서 TrackData 96행씩 5개 CSV의 평균 시간 중앙값을 대조했다. 기존 기본 21/28, 확장 76/112, 센서 23/36 우세.

## 판정

- XCDR1·2 각각 이력 0, 10, 100개에서 Fast DDS 대비 필드 입력은 6건 모두 우세했다. 직렬화·역직렬화와 왕복은 18건 모두 미달했다. Cyclone 대비 bare 직렬화·역직렬화도 12건 모두 미달했다. Cyclone의 직접 대입과 왕복은 참고치다. TrackData 비교 가능한 36건 중 6건 우세다.
- 각 경로에서 샘플 값을 확인하고 Fast DDS와 Cyclone 출력도 XTypes로 읽어 모든 필드를 검사했다. Fast DDS는 동일 파싱 결과로 생성한 DynamicData이며 Cyclone은 idlc 생성 C 타입이다. 아래 표의 dynamic은 헤더 포함, bare는 본문 전용이다. 같은 열의 시간 비율이 1보다 작으면 XTypes 우세다.
- 빈 이력에서도 비용 차이가 있다. 다음 측정은 구조체 순회와 크기 계산, 이력 원소별 필드 접근, 수신 후보 생성·반영을 구분한다. 현재 합계만으로 개별 함수에 원인을 귀속하지 않는다.

## 벤더 실행의 matrix.md 발췌

### XCDR1 TrackData by history length (generated Cyclone set and round trip excluded)

|Sample|Phase|Bytes|Local|Vendor|Local ns|Vendor ns|Ratio|
|---|---|---:|---|---|---:|---:|---:|
|TrackData0|set_fields|88|dynamic|fastdds|501.00|833.14|0.601|
|TrackData0|set_fields|84|bare|cyclone|566.96|7.28|77.922|
|TrackData0|serialize|88|dynamic|fastdds|1199.80|734.85|1.633|
|TrackData0|serialize|84|bare|cyclone|1158.28|87.02|13.310|
|TrackData0|deserialize|88|dynamic|fastdds|2156.18|966.64|2.231|
|TrackData0|deserialize|84|bare|cyclone|2110.04|124.01|17.016|
|TrackData0|round_trip|88|dynamic|fastdds|4233.40|2743.74|1.543|
|TrackData0|round_trip|84|bare|cyclone|4128.73|208.18|19.833|
|TrackData10|set_fields|328|dynamic|fastdds|2116.95|2403.68|0.881|
|TrackData10|set_fields|324|bare|cyclone|2139.06|13.83|154.621|
|TrackData10|serialize|328|dynamic|fastdds|4354.68|2094.84|2.079|
|TrackData10|serialize|324|bare|cyclone|4241.95|254.76|16.651|
|TrackData10|deserialize|328|dynamic|fastdds|5676.91|3168.16|1.792|
|TrackData10|deserialize|324|bare|cyclone|5577.91|450.05|12.394|
|TrackData10|round_trip|328|dynamic|fastdds|12834.70|8005.46|1.603|
|TrackData10|round_trip|324|bare|cyclone|12644.60|709.64|17.818|
|TrackData100|set_fields|2488|dynamic|fastdds|16377.50|16753.20|0.978|
|TrackData100|set_fields|2484|bare|cyclone|16249.60|88.02|184.618|
|TrackData100|serialize|2488|dynamic|fastdds|31698.00|13816.90|2.294|
|TrackData100|serialize|2484|bare|cyclone|31427.20|1793.01|17.528|
|TrackData100|deserialize|2488|dynamic|fastdds|39199.20|22029.70|1.779|
|TrackData100|deserialize|2484|bare|cyclone|37341.00|3319.60|11.249|
|TrackData100|round_trip|2488|dynamic|fastdds|89569.90|53131.70|1.686|
|TrackData100|round_trip|2484|bare|cyclone|89066.80|5180.81|17.192|

Local faster in 3/18 comparisons.

### XCDR2 TrackData by history length (generated Cyclone set and round trip excluded)

|Sample|Phase|Bytes|Local|Vendor|Local ns|Vendor ns|Ratio|
|---|---|---:|---|---|---:|---:|---:|
|TrackData0|set_fields|88|dynamic|fastdds|499.08|830.45|0.601|
|TrackData0|set_fields|84|bare|cyclone|591.60|7.41|79.814|
|TrackData0|serialize|88|dynamic|fastdds|1240.61|773.85|1.603|
|TrackData0|serialize|84|bare|cyclone|1187.32|87.05|13.640|
|TrackData0|deserialize|88|dynamic|fastdds|2253.29|974.51|2.312|
|TrackData0|deserialize|84|bare|cyclone|2216.03|123.16|17.994|
|TrackData0|round_trip|88|dynamic|fastdds|4359.53|2790.67|1.562|
|TrackData0|round_trip|84|bare|cyclone|4277.80|210.10|20.360|
|TrackData10|set_fields|288|dynamic|fastdds|2113.44|2365.56|0.893|
|TrackData10|set_fields|284|bare|cyclone|2151.02|13.94|154.271|
|TrackData10|serialize|288|dynamic|fastdds|4366.50|2026.92|2.154|
|TrackData10|serialize|284|bare|cyclone|4327.55|250.03|17.308|
|TrackData10|deserialize|288|dynamic|fastdds|5733.84|3255.77|1.761|
|TrackData10|deserialize|284|bare|cyclone|5716.30|441.20|12.956|
|TrackData10|round_trip|288|dynamic|fastdds|12918.60|7988.97|1.617|
|TrackData10|round_trip|284|bare|cyclone|12827.10|700.39|18.314|
|TrackData100|set_fields|2088|dynamic|fastdds|16328.20|16807.50|0.971|
|TrackData100|set_fields|2084|bare|cyclone|16312.90|88.07|185.225|
|TrackData100|serialize|2088|dynamic|fastdds|31886.80|13132.70|2.428|
|TrackData100|serialize|2084|bare|cyclone|31820.20|1689.21|18.837|
|TrackData100|deserialize|2088|dynamic|fastdds|38168.90|22119.30|1.726|
|TrackData100|deserialize|2084|bare|cyclone|37653.80|3325.91|11.321|
|TrackData100|round_trip|2088|dynamic|fastdds|90256.20|52783.10|1.710|
|TrackData100|round_trip|2084|bare|cyclone|91408.00|5088.16|17.965|

Local faster in 3/18 comparisons.
