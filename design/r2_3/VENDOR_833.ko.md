# DCR-833 · 반복 수신 할당과 실패 원자성

DCR-832 정상 수신에서도 TrackData0·100은 9·115회, UMAA는 10~12회 할당이 관측됐다.

기존 저장 구조를 유지할 수 있는 exact 수신만 변경 후보를 지역 저장하고 전체 본문 검증 후 공개한다.

후보 생성은 오류 발생 횟수와 무관하다. 비공개 값과 기존 저장을 분리하며 실패 시 이전 값과 revision을 보존한다. 성공 시 revision만 증가한다. 수신 버퍼와 대상 객체는 호출 중 독점 사용한다.

기준 [DCR-832 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52541647832) 성공. GitHub Actions idlgen과 바인딩 시험 성공 후 umaa-vendors 비교. 결과 확인 전 성능 판정 보류.
