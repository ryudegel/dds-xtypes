# DCR-848 · TrackData0의 중첩 FINAL 레코드 처리

빈 이력에서도 PositionData를 쓸 때 첫 스칼라와 나머지를 분리하고 읽을 때 커서를 다시 이동했다.

네이티브 XCDR2에서 첫 필드가 4바이트 이상이고 길이가 4의 배수인 고정 폭 본문을 4바이트 단위로 일괄 송수신한다.

직렬화는 최대 256바이트, 역직렬화는 최대 64바이트까지 적용한다. Core의 정렬·읽기 한도와 트랜잭션을 유지하며 구조체 자체의 패딩을 복사하지 않는다. TrackData 이력 0~100, 양쪽 엔디언과 기존 참조 본문을 대조한다.

기준 [DCR-844 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52631304983) 성공. 표준 API와 Core 508825bf 유지. GitHub Actions 결과 확인 전 성능 판정 보류.
