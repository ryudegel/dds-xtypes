# DCR-849 · UMAA APPENDABLE 직렬화

대표 토픽의 정적 송신은 Cyclone보다, 동적 송신은 Fast DDS보다 오래 걸렸다.

정적 코드는 작은 기본형·octet 배열 본문과 DHEADER를 묶고 동적 코드는 측정한 루트 크기나 고정 폭 자식 크기로 DHEADER를 먼저 쓴다.

정적 본문은 네이티브 XCDR2의 4바이트 배수, 최대 256바이트이며 정렬 간격은 0으로 채운다. 동적 기록 길이는 실제 쓰기 직후 대조한다. 중첩 가변 본문, MUTABLE, XCDR1 등은 기존 규칙을 유지한다. UMAA 대표 4종만 성능 비교에 포함한다.

기준 [DCR-844 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52631304983) 성공. 표준 API와 Core 508825bf 유지. GitHub Actions 결과 확인 전 성능 판정 보류.
