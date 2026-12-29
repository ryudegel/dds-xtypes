# DCR-831 · 버퍼 수명별 P50·P99 및 할당 관측

새 출력 버퍼와 재사용 비용을 혼합한 평균만으로 지연 원인을 판단하기 어렵다.

기존 API를 유지하고 정적 TypeSupport에 serialize_reusing을 추가한다. 직렬화 출력은 신규와 재사용을 나누고 입력·수신 객체는 재사용한다.

umaa-vendors에서만 4회 예열 후 단일 호출 201회씩 5개 프로세스의 P50·P99 중앙값을 구한다. 타이머 비용을 포함한다. 별도 glibc 실행에서 측정 스레드의 malloc·calloc·realloc 호출 수만 8회 평균으로 기록한다. 정렬 할당과 내부 풀은 전수 추적하지 않는다. 할당 조사 실행은 시간 통계에서 제외한다. 메인 표와 별도 CSV의 행 집합이 다르면 실패한다.

[직전 실패](https://github.com/ryudegel/dds-xtypes/actions/runs/52533774151) 이후 검증은 GitHub Actions의 idlgen 성공 후 umaa-vendors 순서로 진행한다. XSD 보류, 전체 CI 제외. 결과는 사용자 확인 예정.
