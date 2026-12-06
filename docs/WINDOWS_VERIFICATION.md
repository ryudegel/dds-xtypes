# Windows 로컬 빌드 및 시험 — R0.22
기준 소스: 9157d7652d6bc6c8e0c5fe310f08cea6c2aa722b. XTypes 내부 Standard Type Model 중간 검증용으로 전체 제품 또는 벤더 상호운용 완료를 의미하지 않는다.
- Windows x64, VS2019/2022 (C++ Desktop workload, Windows SDK, MSVC v142/v143), CMake/CTest 3.21 이상. Git 선택 사항.
- 비공개 저장소의 최신 고정 커밋 ZIP을 받아 C:\work\xtypes 같은 짧은 경로에 압축 해제한다. 추가 라이브러리나 빌드 시 인터넷 필요 없음.
- verify_windows.cmd 더블클릭, VS2022(1) 또는 VS2019(2) 선택. Release 및 Debug 각각 15개 시험, 총 30개 실행. /W4 /WX /permissive- 유지.
- 종료 시 report.html 브라우저 자동 표시. verification/run-*/verification-evidence.zip을 공유하면 바이너리 없이 로그 분석 가능. 로그의 로컬 경로에 유의.
- PASS 30/30은 이 버전의 두 구성에 등록된 시험이 모두 통과했다는 의미이며, FAIL/NOT_RUN은 미완료. Git 설치 시 raw blob 무결성 불일치 차단. Git 없으면 UNVERIFIED. CRLF 자동 변환된 clone 대신 원본 ZIP 권장.
- 실제 R0.22 Linux 시험은 신규 aggregate_resolver_test와 기존 Union 관련 4개만 대상으로 각각 GCC 5/5 및 Clang sanitizer 5/5 통과. 나머지 10개 및 MSVC는 미검증. 기존 실행기 시험 증빙과 이번 코드 시험을 구분한다.
수동 실행: cmake "-DVERIFY_GENERATOR=Visual Studio 17 2022" -DVERIFY_ARCH=x64 -P tools/verification/RunVerification.cmake
VS2019는 생성기 이름 Visual Studio 16 2019로 변경. Debug만 실행하려면 -DVERIFY_CONFIGS=Debug를 -P 앞에 추가.
