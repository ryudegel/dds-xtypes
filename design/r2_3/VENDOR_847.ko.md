# DCR-847 · 동적 단일 octet 배열의 출력 공간 재사용

Block64KiB와 Block1MiB는 재사용 시험에서도 매번 할당했고 송신 버퍼 상한을 늘리면 스레드당 메모리 보유량이 커진다.

FINAL 단일 octet 배열에서 기존 출력 크기가 같고 꼬리 패딩이 없으면 검증된 typed block을 출력 본문으로 한 번 복사한다.

Core가 헤더를 만들고 TypedBlock이 중첩·범위·예산 검사 뒤 복사한다. 복사 뒤에는 실패 가능한 발행 조건이 없다. 첫 송신, 크기 변화, 빠듯한 예산과 RTPS 꼬리 패딩은 기존 경로를 사용한다. 두 바이트 순서, XCDR1·2, 출력 주소 재사용과 실패 보존을 시험한다.

기준 [DCR-844 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52631304983) 성공. 표준 API와 Core 508825bf 유지. GitHub Actions 결과 확인 전 성능 판정 보류.
