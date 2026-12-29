# DCR-799 · 벤더 빌드 재사용

## 근거

DCR-797 Actions 52490583712에서 벤더 비교 job 162391077898의 Fast DDS-Gen 준비 시작(09:30:58 UTC)부터 정적 비교 빌드 시작(09:36:10)까지 약 312초가 걸렸다. 패키지 설치도 포함하므로 전부 절약된다는 의미는 아니다.

## 재사용 조건

- SDK 설치 경로를 같은 위치에 복원한다. 정적 전용은 Fast CDR과 Cyclone DDS, 나머지 프로필은 여기에 Fast DDS를 포함한다.
- 고정한 벤더 SHA, runner 이미지·아키텍처, 경로, 컴파일러·CMake, 패키지 목록, 워크플로 해시를 사용한다. 생성기는 Fast DDS-Gen SHA도 확인한다.
- 독립 정적 벤더 실행 파일에는 CMake 설정과 benchmarks/vendors 전체(IDL, 시험 소스 포함)의 해시를 추가한다. 부분 일치를 재사용하지 않는다. 캐시 미적중 시 원본에서 빌드한다.
- XTypes 두 매핑은 항상 생성·빌드한다. vendor_access 및 vendor_latency는 현재 XTypes와 링크되므로 다시 빌드한다. 캐시에는 측정 데이터와 XTypes 바이너리를 넣지 않는다. Git에 실행 파일을 저장하지 않는다.
- 동일 runner에서 매번 기존 순서 교대, 비교 및 측정을 수행한다. Summary와 revisions.txt에 캐시 사용 여부를 기록한다.

## 검증

Actions의 XTypes R2.3 verification에서 main, static-vendors를 선택한다. 성공 후 같은 HEAD로 한 번 더 실행하고 SDK, generator, static 세 항목의 hit 및 전송 바이트 대조를 확인한다. 이어 generated-bindings로 전체 의존성과 동적 비교를 검증한다. runner 이미지가 변경되면 새 키로 다시 빌드할 수 있다. 실제 시간 절감과 적중은 검증 대기다.

## 저장소 정리

XTypes 52495264514에서 56개 삭제 및 3개 태그 보관, CDR 52495038104에서 17개 삭제 및 16개 태그 보관을 확인했다. 앞선 실패는 PR 조회 환경 변수명 치환을 수정했다. maintenance/branches-20261229.tsv에서 archive 항목의 태그는 archive/20261229/<브랜치 이름>이다. merged 항목은 main의 이력으로 복원할 수 있다. 임시 정리 워크플로를 제거했다.
