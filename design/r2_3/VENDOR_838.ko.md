# DCR-838 · 동일 러너 기준선과 변경본 비교

이전 실행과 CPU가 달라 과거 절대 시간만으로 개선률을 판단할 수 없다.

015a066f와 변경본을 같은 CPU, IDL, Core, 컴파일 조건으로 각 5회 교대 실행한다.

정적 Fast DDS와 Cyclone 실행 파일은 재사용한다. 두 측정군의 동적 비교 프로그램은 해당 XTypes 버전으로 각각 빌드한다. 본문 검증, P50·P99, 별도 스레드 할당 호출 관측, 양쪽 미지원 범위 일치 검사를 적용한다. 시간 단축률은 (1−현재/이전)×100이다.

기준 [DCR-832 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52541647832) 성공. GitHub Actions idlgen과 바인딩 시험 성공 후 umaa-vendors 비교. 결과 확인 전 성능 판정 보류.
