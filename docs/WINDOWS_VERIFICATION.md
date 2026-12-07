# Windows 수동 검증 — R0.29b-1 (소스·검증 도구 통합 배포)

기준 소스: f7af4f2e1b08e9b7255513cbf0b8e808d8c4a45b

이 배포본은 실행용 CMD 파일을 포함하지 않습니다. 기존 검증 CMake 파일과 전체 C++ 소스 및 시험은 그대로 유지됩니다.

## 준비 및 실행

1. ZIP 전체를 C:\work\xtypes 등 짧은 경로에 압축 해제합니다.
2. Visual Studio 2019 또는 2022의 C++ 데스크톱 개발 워크로드, Windows SDK, CMake/CTest 3.21 이상을 준비합니다. Git for Windows는 원본 파일 해시 검증에 권장합니다.
3. Developer Command Prompt를 열고 CMakeLists.txt가 있는 압축 해제 폴더로 이동합니다.
4. 설치된 Visual Studio 버전에 따라 아래 명령 중 하나를 실행합니다.

VS2022:

```cmd
cmake "-DVERIFY_GENERATOR=Visual Studio 17 2022" -DVERIFY_ARCH=x64 -P tools/verification/RunVerification.cmake
```

VS2019:

```cmd
cmake "-DVERIFY_GENERATOR=Visual Studio 16 2019" -DVERIFY_ARCH=x64 -P tools/verification/RunVerification.cmake
```

Release와 Debug 각각 41개(33개 C++ 시험, 8개 모듈 계약), 총 82개 시험이 실행됩니다. 별도 DDS 라이브러리나 빌드 중 인터넷 연결은 필요 없습니다.

## 결과

- verification/run-*/report.html : 브라우저에서 직접 열어 확인
- verification/run-*/summary.txt : 결과 요약
- verification/run-*/verification-evidence.zip : 상세 로그 및 결과 증적
- PASS 82/82, FAIL 0, NOT RUN 0, Source MATCH와 실제 Windows/MSVC x64를 확인해야 고정 소스의 시험 통과로 판정합니다.
- Git이 없으면 소스 목록만 확인하고 해시 검증은 UNVERIFIED로 표시합니다.
- 실제 Windows 시험은 아직 미실행입니다. 이 배포본은 C++17 Standard Type Model 중간 구현의 시험용이며 전체 표준 적합성이나 벤더 상호운용 통과를 의미하지 않습니다.

메일 전송 및 사내 반입은 해당 서비스와 회사의 보안 정책을 준수합니다. 차단된 실행 스크립트를 다른 확장자로 숨기지 않고 제거한 배포본입니다.
