# DCR-800 · C/C++ 컴파일 캐시와 동적 시험

DCR-799 static-vendors 실행 52496358006의 1·2차 로그에서 SDK 등 3종이 복원됐지만 정적 응용 빌드에 약 90초가 남았다. 외부 라이브러리 설치본은 기존 캐시를 유지하고 벤더 시험의 CMake C/C++ 응용 빌드에는 ccache를 추가한다. Fast DDS 등 SDK 자체의 컴파일은 제외한다. 컴파일러는 내용으로 확인하고 헤더·옵션 검사 완화는 사용하지 않는다. 일반 시험은 같은 환경과 suite의 이전 커밋 캐시를 복원하고 변경한 소스를 다시 컴파일한다. XTypes와 링크하는 동적 실행 파일과 측정 결과는 매번 다시 만든다.

## 재현

Actions → XTypes dynamic cache comparison → Run workflow → main. DCR-800 최초 실행은 검증된 정적 실행 52496358006의 세 번째 시도가 성공한 경우에 한해 자동 연결했다. 검증 브랜치는 만들지 않는다. 후속 실행은 수동으로 시작한다.

1. cold에서 이 실행 전용 키로 Fast CDR·Fast DDS·Cyclone DDS와 vendor_access를 빌드한다. 동일 IDL과 기존 Traditional·Modern 공개 API를 사용해 5회 측정한다.
2. 성공 후 warm이 같은 SHA를 새 러너에 받아 같은 키로 SDK와 ccache를 복원한다. CMake를 다시 구성하고 빌드·링크·측정을 반복한다. 정적 생성기 및 별도 전체 CI는 실행하지 않는다.
3. compare에서 준비 및 구성·빌드 구간을 각각 비교한다. 초기 캐시 미적중과 재실행의 두 캐시 복원 및 실제 컴파일 적중을 확인한다. 이미지 변경 등으로 검증이 실패하면 새 실행을 시작한다. 설치·측정·사후 업로드 시간은 합계에서 제외한다. 서로 다른 러너의 변동이 포함되며 한 쌍의 관측값으로 일반 성능을 단정하지 않는다.

SDK 키에는 ABI와 공통 벤더 작업 정의가 포함된다. 비교 캐시는 일반 캐시와 분리한다. 원본 CSV, 환경 정보, ccache 통계는 vendor-comparison-linux-cold 및 vendor-comparison-linux-warm에 보관한다. 결과 판정은 사용자 확인 대기.
