# DCR-841 · 중첩 구조체의 동적 직렬화

중첩된 고정 폭 구조체도 멤버마다 레이아웃을 다시 조회했다.

필수 기본형이 폭 내림차순으로 연속 배치된 경우 크기 계산과 쓰기에서 레코드 단위로 방문한다.

네이티브 바이트 순서에서만 적용한다. APPENDABLE은 기존 DHEADER를 포함하며 FINAL 시퀀스 전용 일괄 처리와 구별한다. 결합 예산 차감이 불가능하면 개별 경로를 따른다.

기준 [DCR-838 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52624492585) 성공. GitHub Actions idlgen과 바인딩 시험 성공 후 umaa-vendors 비교. 결과 확인 전 성능 판정 보류.
