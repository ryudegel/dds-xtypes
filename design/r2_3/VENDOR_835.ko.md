# DCR-835 · 단일 멤버 대여와 배열 입력 경로

한 단계의 필드 접근에 경로 벡터를 만들고 즉시 파기했다.

구조체·컬렉션 대여와 typed 값 입력은 단일 선택자를 직접 전달한다.

LoanLease의 생명주기, 권한, 부모와 활성 대여 검사 및 작업 예산을 유지한다. map과 union의 특수 선택자 처리를 보존한다.

기준 [DCR-832 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52541647832) 성공. GitHub Actions idlgen과 바인딩 시험 성공 후 umaa-vendors 비교. 결과 확인 전 성능 판정 보류.
