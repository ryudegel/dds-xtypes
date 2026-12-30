# DCR-851 · 정적 시퀀스의 필드별 함수 호출 제거

DCR-850에서 정적 TrackData100 역직렬화 시간이 Traditional 40.6%, Modern 38.4% 증가했다. 양쪽 어셈블리에서 행마다 unpack_at<double> 호출 두 곳이 확인됐다.

Python 생성기가 네이티브 순서의 고정 폭 레코드 범위를 한 번 확인하고 각 스칼라를 상수 크기 memcpy로 읽도록 한다.

구조체 메모리나 패딩을 복사하지 않는다. 호스트 필드 폭과 IEEE 표현은 컴파일 시 확인하고 Boolean은 0과 1만 허용한다. 잘린 행, XCDR1 간격, XCDR2 연속 행과 두 바이트 순서를 시험한다.

기준 [DCR-850 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52635965457) 성공. 표준 API와 Core 508825bf 유지. GitHub Actions 결과 확인 전 성능 판정 보류.
