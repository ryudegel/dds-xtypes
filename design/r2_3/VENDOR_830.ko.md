# DCR-830 · 벤더 시험 조건과 Cyclone 표현 지원 범위

실행 52533774151은 정적 시험에서 세 구현 각 22행 이후 Cyclone 실행 중 중단됐다. 출력이 버퍼링되어 실패 표본은 확인되지 않았다.

동일 IDL·CPU에서 Block, TrackData, UMAA의 공통 입력과 패딩을 제외한 본문을 비교한다. Cyclone 중첩 APPENDABLE 네 건은 XCDR1에서 N/A로 표시한다.

고정 Cyclone e54e991f의 dds_cdrstream.c에서 중첩 DLC 연산은 최소 XCDR2를 요구한다. 이를 직전 실패의 확정 원인으로 단정하지 않는다. FINAL은 두 표현 모두 유지하고 XCDR2는 전 표본을 비교한다. 정적 84행씩 5회, 중단 시 표본과 소스 행을 기록한다. 전송 계층은 제외한다. Cyclone 런타임 기술자와 DynamicData를 분리한다.

[직전 실패](https://github.com/ryudegel/dds-xtypes/actions/runs/52533774151) 이후 검증은 GitHub Actions의 idlgen 성공 후 umaa-vendors 순서로 진행한다. XSD 보류, 전체 CI 제외. 결과는 사용자 확인 예정.
