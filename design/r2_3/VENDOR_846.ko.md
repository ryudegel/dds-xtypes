# DCR-846 · 생성된 FINAL 시퀀스의 일괄 역직렬화

DCR-844 Modern TrackData100 역직렬화가 360.27 ns에서 400.96 ns로 5회 모두 느려졌다.

Python 생성기가 필수 기본형 레코드 배열의 범위를 일괄 검사하고 필드별 Core 읽기를 같은 반복문에서 실행하도록 한다.

이전 및 변경 후 Modern Release의 read_rows 모두 원소마다 PositionData::xt_unpack을 호출하고 같은 포인터·크기 검사를 반복했다. 공통 비용은 확인했지만 11.3% 차이의 단독 원인으로 확정하지 않았다. 기존 헤더, 비네이티브 바이트 순서, 패딩, 잘린 입력, Boolean 검증과 실패 원자성을 유지한다.

기준 [DCR-844 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52631304983) 성공. 표준 API와 Core 508825bf 유지. GitHub Actions 결과 확인 전 성능 판정 보류.
