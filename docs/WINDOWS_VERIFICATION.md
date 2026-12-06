# Windows 로컬 빌드 및 시험
기준 소스: R0.21 190d06ccf99742ceae52241d70daaeb7adab8458. 이 패키지는 XTypes 내부 Standard Type Model의 14개 CTest 실행 파일을 확인하는 중간 개발 검증용이다. DDS 제품, DynamicData, 실제 CDR/벤더 상호운용 검증 완료를 의미하지 않는다.
## 요구 환경
- Windows x64, VS2019 또는 VS2022 (Desktop development with C++ / MSVC v142 또는 v143 / Windows SDK).
- CMake 및 CTest 3.21 이상. PATH 또는 선택한 Visual Studio의 CMake 도구 경로 사용. Git은 선택 사항(정확한 source blob 비교용).
- 현재 모델 빌드에는 추가 라이브러리나 인터넷이 필요 없다. 오프라인 PC는 위 도구를 미리 설치해야 한다.
## 실행
1. 이 커밋의 GitHub ZIP을 다운로드해 압축을 푼다. 비공개 저장소 접근 권한 필요. Windows 경로 길이 문제 방지를 위해 C:\work\xtypes 같은 짧은 경로 권장.
2. CMakeLists.txt와 같은 폴더의 verify_windows.cmd를 더블클릭하고 VS2022(1) 또는 VS2019(2)를 선택한다.
3. Release 및 Debug x64 각각 독립 configure/build 및 14개 시험을 실행한다. 기본 최대 병렬 빌드 2, 시험별 제한 120초. /W4 /WX /permissive- 유지. 각 시험 결과는 콘솔에 표시하고 종료 시 HTML 보고서를 기본 브라우저에서 연다.
4. verification/run-*/report.html 에서 시험별 상태와 로그 확인. verification-evidence.zip만 업로드하면 소스/빌드 바이너리 없이 로그를 전달할 수 있다. ZIP 생성 실패 시 summary.txt, report.html과 로그를 전달한다. 로그에는 로컬 경로가 포함될 수 있다.
## 판정
PASS 28/28은 해당 VS 버전에서 Release 14/14 + Debug 14/14 완료를 의미한다. FAIL 또는 NOT_RUN은 완료가 아니다. 테스트 목록이 기준과 다르거나 Git raw blob 불일치면 시험을 실행하지 않는다. Git 미설치 시 빌드는 가능하지만 소스 동일성은 UNVERIFIED로 기록한다. Git clone 시 CRLF 자동 변환은 raw blob 해시와 달라질 수 있으므로 원본 ZIP을 권장한다. 생성기, 설정, 시험 누락 및 실패를 구분하며 종료코드 0은 전체 통과, 비0은 실패. Windows용 launcher와 MSVC 실제 시험은 아직 실행되지 않았다. Linux CMake 모의 프로젝트에서 실행기 PASS/FAIL/누락/구성오류/해시불일치와 보고서 ZIP을 검증했다.
## 수동 실행
```cmd
cmake "-DVERIFY_GENERATOR=Visual Studio 17 2022" -DVERIFY_ARCH=x64 -P tools/verification/RunVerification.cmake
```
VS2019는 생성기 이름을 Visual Studio 16 2019로 바꾼다. Debug만 실행하려면 -DVERIFY_CONFIGS=Debug를 -P 앞에 추가한다. 스크립트는 고정된 R0.21 소스/시험 목록 검증용이므로 이후 기능 개발 시 baseline, expected tests, manifest를 함께 갱신해야 한다.

R0.21 추가 시험 union_member_ids_test. 신규 모듈은 Linux GCC Release와 Clang ASan/UBSan에서 독립 통과했으며, 갱신한 실행기는 신규 시험만 포함한 CMake 프로젝트로 Release/Debug 2/2 확인했다. 최신 전체 14개 시험 및 MSVC는 아직 미검증이다.
