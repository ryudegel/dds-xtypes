# DCR-837 · DDS-CDR Core 대용량 복사 검토

Block 1 MiB CDR 처리 차이가 복사 횟수 차이인지 확인이 필요했다.

Core 508825bf를 유지하고 기존 native bulk 경로를 재사용한다.

CdrBuffer.cpp의 write_array_ordered는 정렬된 네이티브 배열에 직접 insert하고 copy_validated_array는 memcpy 한 번을 수행한다. 추가 복사를 확인하지 못해 Core 수정은 하지 않는다. Block64 추적과 1 MiB 별도 비교를 유지한다.

기준 [DCR-832 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52541647832) 성공. GitHub Actions idlgen과 바인딩 시험 성공 후 umaa-vendors 비교. 결과 확인 전 성능 판정 보류.
