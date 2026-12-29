# DCR-839 · DynamicData 대여 객체 재사용

기존 Modern TrackData-0/10/100 필드 입력에서 표본당 4/14/104회 할당을 관측했다.

반환한 LoanLease 중 단독 소유만 표본별 첫 4단계에 보관하고 새 대여 시 토큰을 다시 발급한다.

반환 시 control과 token을 해제하므로 소유 순환이 없다. 복사본이 남은 대여, 깊은 중첩, Traditional 공개 객체는 재사용하지 않는다. 이전 별칭의 쓰기 거부와 반복 대여를 검사한다.

기준 [DCR-838 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52624492585) 성공. GitHub Actions idlgen과 바인딩 시험 성공 후 umaa-vendors 비교. 결과 확인 전 성능 판정 보류.
