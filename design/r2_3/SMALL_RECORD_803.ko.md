# DCR-803 · TrackData0 고정 비용과 DynamicData 기본형 입력 개선

[DCR-802](https://github.com/ryudegel/dds-xtypes/actions/runs/52507277594)에서 Modern TrackData0 정적 XCDR2 직렬화 157.82 ns, 역직렬화 176.03 ns, 동적 입력 1283.54 ns, 동적 직렬화 981.73 ns, 역직렬화 1962.36 ns였다. 새 러너에서 기준 커밋도 다시 측정한다.

- Python 생성물의 공용 지원 코드와 동적 graph는 FINAL인 경우 Core 트랜잭션 안에서 본문을 직접 호출한다. 깊이와 실패 롤백은 유지한다. APPENDABLE과 MUTABLE은 기존 Core framing을 사용한다.
- 고정 원소의 빈 XCDR2 시퀀스는 DHEADER 4와 count 0을 Core의 32비트 배열 쓰기 한 번으로 기록한다. 수신은 Core가 확인한 경계 안에서 count만 있는 경우 중복 범위 설정을 피한다. 양쪽 엔디언과 두 버전에서 절단된 입력과 기존 표본 보존을 검사한다.
- 혼합 구조체 기본형은 크기 계산 및 송신 중 고정 슬롯에서 읽는다. 선언과 입력 종류가 일치하고 값이 존재하면 표준 setter에서 공용 기본형 저장 함수를 직접 호출한다. 선택 멤버 최초 생성, Char16 검증, 변환, 예산, revision 및 대여 권한은 유지한다.
- generated-bindings는 Python 생성 및 코덱 → 바인딩 응용 → 동일 runner CPU 교대 5회 중앙값 순서다. 52498597060 compare의 4차 성공만 자동 연결한다. 성능 결과는 미확정이다.
