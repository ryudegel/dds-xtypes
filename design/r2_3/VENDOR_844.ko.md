# DCR-844 · 동일 러너 전후 성능 비교

서로 다른 실행의 절대 시간만으로 개선 여부를 판단하기 어렵다.

20d61ed4와 변경본을 같은 러너와 CPU에서 동일 IDL, Core, 측정 코드로 5회 교대 비교한다.

정적과 동적 표를 구분한다. 각 매핑과 Fast DDS, Cyclone을 표시한다. 미지원과 미측정을 구별한다. comparison-trials.csv, comparison-times.csv, comparison-tails.csv 및 양쪽 정적 어셈블리를 보관한다. 단축률은 1−변경 후 시간/변경 전 시간이다.

기준 [DCR-838 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52624492585) 성공. GitHub Actions idlgen과 바인딩 시험 성공 후 umaa-vendors 비교. 결과 확인 전 성능 판정 보류.
