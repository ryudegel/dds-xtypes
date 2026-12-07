# Windows 검증 — R0.29b-2 MSVC C4456 수정본

기준 소스: e4e0081f8344d3b811044bd50d653afd232b0a3d
사용자 Windows 빌드에서 보고된 TypeArena.hpp(603,34) C2220/C4456을 수정했습니다. 함수 validate_key_shapes의 if/else-if 조건 변수만 이름을 구분했으며 기존 조건과 동작은 유지합니다. /W4 /WX /permissive- 유지. 실제 Windows 재시험은 아직 미실행입니다.

1. ZIP 전체를 C:\work\xtypes 같은 짧은 새 경로에 풀어 기존 빌드와 분리합니다.
2. VS2019 또는 VS2022 C++ 데스크톱 개발 워크로드, Windows SDK, CMake/CTest 3.21 이상을 준비합니다. Git for Windows는 해시 검증에 권장합니다.
3. Developer Command Prompt에서 CMakeLists.txt가 있는 폴더로 이동합니다.
4. 아래 명령 중 설치된 VS에 해당하는 하나를 실행합니다.

VS2022:
```cmd
cmake "-DVERIFY_GENERATOR=Visual Studio 17 2022" -DVERIFY_ARCH=x64 -P tools/verification/RunVerification.cmake
```

VS2019:
```cmd
cmake "-DVERIFY_GENERATOR=Visual Studio 16 2019" -DVERIFY_ARCH=x64 -P tools/verification/RunVerification.cmake
```

Release 및 Debug 각각 42개(34 C++ + 8 계약), 총 84개. 66개 소스/빌드 파일의 원본 해시 목록을 사용합니다. Git이 없으면 무결성 UNVERIFIED. 별도 DDS 라이브러리나 빌드 중 인터넷은 필요하지 않습니다.

시험 결과: verification/run-*/report.html, summary.txt, verification-evidence.zip. 목표 PASS 84/84, FAIL 0, NOT RUN 0, Source MATCH, 실제 MSVC x64. 회사망 보안 정책을 준수하여 자료를 반출하지 말고, 공유가 허용되는 일반 오류 코드와 자체 개발 소스의 파일명/줄 번호만 알려 주세요. C2220일 경우 함께 발생한 실제 warning 코드를 확인합니다.

수동 검증용 배포본은 CMD 실행 파일을 제거하고 원본 C++ 및 CMake 검증 기능을 유지합니다. 메일 서비스의 첨부 성공 여부는 별도 확인이 필요합니다. 전체 OMG 적합성 또는 벤더 상호운용 시험은 아닙니다.
