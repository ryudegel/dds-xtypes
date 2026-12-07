# Windows 로컬 빌드 및 시험 — R0.29b-1

- 기준 소스: `f7af4f2e1b08e9b7255513cbf0b8e808d8c4a45b` (`xtypes-redesign`)
- 고정 소스 ZIP: https://github.com/ryudegel/dds-xtypes/archive/f7af4f2e1b08e9b7255513cbf0b8e808d8c4a45b.zip (비공개 저장소 접근 권한 필요)
- 검증 대상: C++17 Standard Type Model 중간 구현. 전체 DDS 제품, OMG 전체 적합성 및 벤더 상호운용 시험 아님.

## 준비 및 실행
1. Windows x64, VS2019 또는 VS2022의 C++ Desktop workload, MSVC v142/v143, Windows SDK, CMake/CTest 3.21 이상을 준비한다. Git for Windows는 소스 해시 검증에 권장한다. 빌드 중 인터넷 연결이나 별도 DDS/CDR 라이브러리는 필요 없다.
2. 위 소스 ZIP을 C:\work\xtypes 같은 짧은 경로에 풀고, 별도 검증 키트 ZIP을 CMakeLists.txt가 있는 소스 루트에 풀어 기존 verify_windows.cmd, tools/verification 파일, docs/WINDOWS_VERIFICATION.md를 덮어쓴다. Git 자동 CRLF 변환을 거친 clone보다는 원본 ZIP을 권장한다.
3. verify_windows.cmd 더블클릭. VS2022는 1, VS2019는 2를 선택한다. 선택한 VS에서 x64 Release, Debug 각각 41개(33 C++ + 8 모듈 계약), 총 82개를 실행한다. /W4 /WX /permissive-는 소스 CMake에 유지된다.
4. report.html이 브라우저에 자동 표시된다. verification/run-*/verification-evidence.zip을 전달하면 개별 실패 및 미실행 로그를 분석할 수 있다. 로컬 경로 정보가 로그에 포함될 수 있으므로 공유 범위에 유의한다.

## 판정
- PASS 82/82, FAIL 0, NOT RUN 0, Source MATCH, 실제 Windows/MSVC x64 확인: 해당 고정 소스의 선택 VS Debug/Release 시험 통과. 다른 VS 버전은 별도 실행 필요.
- Git 미설치: 소스 파일 목록만 확인하며 UNVERIFIED 표시. 시험 PASS와 고정 소스 무결성 확인은 구별한다.
- 해시 불일치, 파일 누락, 구성/빌드 실패, 시험 목록 불일치: 해당 시험 NOT_RUN. 개별 시험 실패: FAIL. 실패 시 종료 코드 비정상이며 보고서와 증적 ZIP을 유지한다.
- 모의 결과 보고서는 실행기 동작 설명용이며 실제 XTypes/MSVC 통과 증거가 아니다. Windows 실제 검증은 사용자 실행 후 판정한다.

수동 실행: `cmake "-DVERIFY_GENERATOR=Visual Studio 17 2022" -DVERIFY_ARCH=x64 -P tools/verification/RunVerification.cmake`

VS2019는 생성기 이름을 `Visual Studio 16 2019`로 변경한다. Debug만 실행하려면 `-DVERIFY_CONFIGS=Debug`를 `-P` 앞에 추가한다. 전체 양 구성 검증으로 인정하려면 기본값을 유지한다.
