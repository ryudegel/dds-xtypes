# DCR-826 · UMAA 네 토픽 공통 IDL

기존 Block과 TrackData로는 실제 중첩 키와 시각 데이터 비용을 판단하기 어렵다. UMAA 6.0의 DateTimeReportType, HeartbeatPulseReportType, CommsChannelSystemTimeReportType, CommsChannelPowerReportType을 추가한다.

Actions 작업 사본에서 해시가 고정된 594개 IDL 자료의 토픽 문자열을 확인하고 네 루트와 의존 구조체를 추출한다. typedef의 기본형과 배열 차원을 풀고 기본 APPENDABLE을 명시한다. 모듈, 어노테이션, 멤버 ID, 순서, 16바이트 ID 및 parentID, 시각과 전력 값을 보존한다. 벤더별 IDL 수정은 없다.

정적 4개 구현의 본문과 동적 3개 구현의 본문을 대조한다. XCDR1 정렬 패딩과 구현별 캡슐화 헤더는 본문 비교에서 제외한다. 서로 다른 두 입력의 getter와 수신 결과도 확인한다. 원본 파일 트리 파싱, 별칭 이름 보존, optional 및 union 성능은 이 네 표본 범위에 포함하지 않는다.

기준 커밋 58aa081e74bc440a67becda410f0c641b599ad12. DDS-CDR Core 508825bf 고정. GitHub Actions 전용.
