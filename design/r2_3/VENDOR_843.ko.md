# DCR-843 · 정적 TrackData 시퀀스 쓰기

DCR-838 Modern TrackData-100 XCDR2 직렬화는 1265.88 ns에서 1323.24 ns로 5회 모두 느려졌다.

고정 폭이며 레코드 사이 패딩이 없는 XCDR2 시퀀스는 1 KiB 이내의 고정 폭 행에 모아 쓴다.

기존 Release 어셈블리에서 두 매핑 모두 PositionData 3개 필드에 __memcpy_chk 호출 지점이 있다. 재사용 P50도 Modern 1252→1291 ns, Traditional 1292→1252 ns로 변했다. 할당 횟수는 양쪽 0회다. Modern 고유 원인은 미확정이며 보호 옵션은 유지한다. C++ 구조체 자체나 꼬리 패딩은 복사하지 않는다.

기준 [DCR-838 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52624492585) 성공. GitHub Actions idlgen과 바인딩 시험 성공 후 umaa-vendors 비교. 결과 확인 전 성능 판정 보류.
