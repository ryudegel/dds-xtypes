# DCR-842 · 정적 APPENDABLE DHEADER 처리

DCR-838 DateTimeReport XCDR2 직렬화 중앙값은 Modern 140.67 ns, Cyclone 70.53 ns였다.

Python 생성기가 증명 가능한 XCDR2 본문 크기를 계산해 DHEADER를 먼저 쓰고 실제 길이를 대조한다.

필수 기본형, 기본형 1차원 배열, 이미 길이가 결정된 APPENDABLE을 지원한다. 파생형, 선택 필드, 가변 길이 및 XCDR1은 기존 경로를 사용한다. DHEADER 보정 비용은 격차 후보 중 하나다.

기준 [DCR-838 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52624492585) 성공. GitHub Actions idlgen과 바인딩 시험 성공 후 umaa-vendors 비교. 결과 확인 전 성능 판정 보류.
