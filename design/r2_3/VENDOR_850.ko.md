# DCR-850 · DCR-844 기준 동일 러너 검증

서로 다른 러너의 절대 시간 차이와 반복 측정에서 지속되는 성능 저하를 구분해야 한다.

29011007과 변경본을 같은 CPU, IDL, Core, 컴파일 조건으로 5회 교대 측정한다.

생성기 및 코덱 회귀시험 통과 뒤 벤더 비교를 실행한다. 정적·동적 Traditional, Modern, Fast DDS, Cyclone의 지원 범위를 구분한다. Block 1 MiB의 Cyclone 런타임 본문은 캡슐화 제외 표로만 비교한다. TrackData 송수신의 회차별 단축률, 할당 횟수와 P50·P99를 함께 확인한다.

기준 [DCR-844 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52631304983) 성공. 표준 API와 Core 508825bf 유지. GitHub Actions 결과 확인 전 성능 판정 보류.
