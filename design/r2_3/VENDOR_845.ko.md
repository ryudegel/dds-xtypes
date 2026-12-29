# DCR-845 · Traditional 대여 객체 할당 재사용

DCR-844에서 TrackData100 필드 입력 시 Traditional은 208회, Modern은 0회 할당했다.

대여용 래퍼와 제어 블록을 allocate_shared로 함께 만들고 해제된 저장 공간을 스레드별로 최대 4개까지 보관한다.

공개 DynamicDataRef와 반환 계약을 유지한다. 마지막 weak_ptr 해제 전에는 제어 블록의 메모리를 회수하지 않는다. 이전 별칭의 읽기 거부, 약한 참조 만료 및 반복 대여를 검사한다. 원본 생성과 clone은 기존 경로를 유지한다.

기준 [DCR-844 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52631304983) 성공. 표준 API와 Core 508825bf 유지. GitHub Actions 결과 확인 전 성능 판정 보류.
