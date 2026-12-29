# DCR-836 · Python 생성 C++의 FINAL·APPENDABLE 처리

작은 중첩 구조의 필드별 코덱 호출이 반복된다.

기존 Python 생성기의 연속 필드 패킹 정보를 단일 FINAL에도 사용하고 APPENDABLE 쓰기에서 Core 길이 처리를 직접 호출한다.

내림차순 폭이 입증된 네이티브 순서만 사용한다. 헤더 길이, 정렬, 불리언과 트랜잭션 검사는 유지한다. 기존 매핑과 반대 바이트 순서에서 회귀를 확인한다.

기준 [DCR-832 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52541647832) 성공. GitHub Actions idlgen과 바인딩 시험 성공 후 umaa-vendors 비교. 결과 확인 전 성능 판정 보류.
