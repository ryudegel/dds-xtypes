# DCR-852 · 동적 프레임 수신과 고정 octet 배열

Block 1 MiB 프레임 역직렬화는 5회 평균의 중앙값이 약 24% 증가했다. 개별 호출 P50은 두 매핑 모두 약 28.4 µs로 비슷해 헤더 비용으로 단정할 수 없다.

정확한 길이의 수신에서 prefix 전용 consumed 참조 검사를 분리한다. 고정 octet 배열은 저장 형식을 한 번 선택하고 범위와 예산 검사 후 memmove 한 번으로 갱신한다.

프레임 검증과 본문 디코더는 공유한다. prefix 출력 중첩 검사, 예산 두 단계, 수신 실패 시 기존 값과 revision 보존을 유지한다. 지연 원인 및 개선 여부는 회차별 결과와 백분위수를 함께 확인한다.

기준 [DCR-850 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52635965457) 성공. 표준 API와 Core 508825bf 유지. GitHub Actions 결과 확인 전 성능 판정 보류.
