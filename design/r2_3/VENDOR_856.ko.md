# DCR-856 · DCR-850 기준 동일 러너 성능 비교

프레임 포함 평균과 본문 단독 평균, P50·P99가 서로 다르게 움직였다.

517268a2와 변경본을 같은 러너·CPU·공통 IDL·Core·컴파일 조건으로 5회 교대 측정한다.

생성기 및 바인딩 시험 성공 후 umaa-vendors를 실행한다. 정적·동적 표를 분리하고 Block 1 MiB 프레임과 본문 각각의 회차 평균 중앙값, 단축 횟수, 별도 P50·P99를 나란히 표시한다. Cyclone 런타임 본문은 DynamicData API 결과와 구분한다.

기준 [DCR-850 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52635965457) 성공. 표준 API와 Core 508825bf 유지. GitHub Actions 결과 확인 전 성능 판정 보류.
