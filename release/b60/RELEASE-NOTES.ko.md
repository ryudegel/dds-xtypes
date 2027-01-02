# DDS XTypes v2.4.0 릴리스 노트

2027-01-02 · Windows x64 / Linux x86-64 · C++17

## 설치와 호환성

- Windows는 `lib/dds_xtypes.lib`와 링크하고 `bin/dds_xtypes.dll`을 실행 파일 옆에 둡니다. x64 MSVC의 Release 런타임을 사용합니다.
- Linux는 `-Iinclude -Llib -ldds_xtypes`로 연결합니다. 실행 시 `libdds_xtypes.so.2`를 찾도록 런타임 경로를 설정합니다. SDK의 두 SO 파일은 같은 바이너리입니다.
- 이번 SDK의 21개 공개 헤더를 함께 사용합니다. 내부 엔진 헤더, 테스트 전용 코드와 IDL 생성기는 배포 구성에서 제외했습니다. 다른 빌드의 헤더·라이브러리·C++ 런타임을 섞지 마세요.
- 공개 ABI 버전은 `0x00020004`입니다. 이전 정적 라이브러리로 빌드한 애플리케이션은 새 SDK로 다시 빌드합니다. 기존 공유 SDK의 공개 심볼은 B53 대비 Linux 459개, Windows 508개가 일치했습니다.

## 변경 사항

Traditional 및 Modern C++ API에서 DynamicType과 DynamicData를 사용할 수 있습니다. 공개 API에서 원본 IDL 또는 XML을 읽습니다. 내장 XML 리더는 외부 XML 라이브러리를 요구하지 않습니다. XML 분할 처리, Clang C++17 빌드와 메모리 할당 실패 시험을 보완했습니다. 순수 C++17 DDS CDR을 사용합니다.

## 검증된 범위

| 시험 | 결과 |
|---|---|
| [B56 전체 회귀](https://github.com/ryudegel/dds-xtypes/actions/runs/53234626953) | GCC·MSVC·Clang 각 170/170, Linux·Windows SDK 소비자 각 20/20, 메모리 48/48, UMAA 397/397 |
| [B57 벤더 비교](https://github.com/ryudegel/dds-xtypes/actions/runs/53239466697) | 80쌍 측정. 우세·유사 Linux 289/404 (71.53%), Windows 346/404 (85.64%) |
| [B58 베이스라인](https://github.com/ryudegel/dds-xtypes/blob/fad20fb4e3b6dd6be50913be289261c09b5d4585/design/r2_4/B58.ko.md) | B53 대비 SDK 경고 OS별 0/27. 별도 대조군 `59d09176` 대비 반복 지연 경고 Linux 70건, Windows 25건의 원인은 미확정 |
| [B59 예제 검증](https://github.com/ryudegel/dds-xtypes/actions/runs/53272668705) | Windows MSVC 스크립트와 파일 44개 검증 통과. Windows·Linux CMake Release 빌드와 CTest 각각 2/2 통과 |

## 예제 실행

압축을 푼 후 `index.html`을 엽니다. Linux에서는 `sh examples/run-linux.sh`로 동봉된 예제를 실행합니다. Windows PowerShell에서는 `.\examples\run-windows.cmd`로 Visual Studio 2022 x64 C++ 빌드 도구를 사용해 예제를 빌드하고 실행합니다. 별도 예제 EXE는 Windows ZIP에 포함하지 않습니다.

## 알려진 제약

- OMG DDS XTypes 1.3의 지원 범위에 한합니다. Bitset 샘플 와이어 전송은 지원하지 않습니다. XML 타입 선언을 처리하며 OMG XSD 검증은 제외합니다.
- 과거 실시간 통신 시험에서 초기 샘플 유실과 프레임 패딩 관련 제약 4건을 기록했습니다. 이번 회귀시험과 벤더 성능 비교에서 실시간 통신은 재시험하지 않았습니다.
- 예제는 로컬 타입과 메모리상의 데이터 처리를 보여 줍니다. DDS 네트워크 송수신이나 벤더 런타임은 포함하지 않습니다.

## 출처와 사용 조건

- [DDS XTypes](https://github.com/ryudegel/dds-xtypes/commit/daa6eb0015d5419a65d68b5e7d22867d9bf0124f) `daa6eb0015d5419a65d68b5e7d22867d9bf0124f`
- [DDS CDR](https://github.com/ryudegel/dds-cdr/commit/cc73df350accb257f7ae67bb81c49b812f474cde) `cc73df350accb257f7ae67bb81c49b812f474cde`
- Copyright (c) 2026–2027 ryudegel. All rights reserved.
- [DDS XTypes 라이선스](share/licenses/dds_xtypes/LICENSE.ko.md) · [DDS CDR 라이선스](share/licenses/dds_cdr/LICENSE.ko.md) · [DDS XTypes 제3자 고지](share/licenses/dds_xtypes/THIRD_PARTY_NOTICES.md) · [DDS CDR 제3자 고지](share/licenses/dds_cdr/THIRD_PARTY_NOTICES.md). 각 디렉터리의 영문 LICENSE와 NOTICE를 함께 확인하세요.
