# B32 릴리스 전 운영체제별 벤더 성능과 메모리 검증 · DCR-909~911

2026-12-31. [#84](VERIFICATION_904.ko.md)에서 Ubuntu와 Windows의 기능·설치 시험을 수행했다. [#87](https://github.com/ryudegel/dds-xtypes/actions/runs/52864782968)의 [B32 1차 검증](B32_VERIFICATION_908.ko.md)은 작업 성공으로 종료됐으며 벤더 비교는 Linux에서 실행했다. 이후부터 출시 후보에 Windows 네이티브 비교도 포함한다. B32는 두 플랫폼의 원본과 독립 메모리 검사 결과를 검토할 때까지 진행 중이다. B33과 출시는 보류한다.

## GitHub Actions 실행

[검증 워크플로](../../.github/workflows/xtypes-r23-verification.yml)에서 main, 전체 후보 source_sha, `release-vendors`를 선택한다. 이번 기동은 선행 실행 52498597060의 37번째 성공 시도로 한정한다. 세 검증은 서로 다른 러너를 사용하고 각자 성공 또는 실패를 기록한다. 벤더 빌드와 측정은 GitHub Actions에서만 진행한다.

| 구분 | 범위 | 산출물 |
|---|---|---|
| [Linux](../../.github/workflows/xtypes-vendor-job.yml) | Ubuntu 24.04, 기존 IDL 생성과 Shapes 후 기존 UMAA 비교 | `vendor-comparison-linux` 내 `vendor-Linux.md`, `vendor-Linux.csv` |
| [Windows](../../.github/workflows/xtypes-windows-vendor.yml) | Windows Server 2022 x64, Visual Studio 2022 MSVC, Ninja Release | `vendor-comparison-windows` 내 `vendor-Windows.md`, `vendor-Windows.csv` |
| [독립 메모리 검사](../../.github/workflows/xtypes-release-memory.yml) | Ubuntu 24.04 Debug, ASan·LSan·UBSan | `release-memory-linux-<SHA>` 내 검출 대조 로그, JUnit 및 전체 CTest 로그 |

`windows-vendors`와 `release-memory`는 해당 작업만 별도 실행한다. Linux 단독 비교는 기존 `umaa-vendors`를 사용한다. 이전 실행과 재실행의 SHA를 혼합하지 않는다.

## 벤더별 결과 확인

- Core `508825bf`, Fast DDS `22e61ddb`, Fast-CDR `f55d548e`, Fast DDS-Gen `cc0072b8`, Cyclone DDS `e54e991f`를 고정한다. 양쪽 기준본은 `59d09176`이다. 각 OS에서 후보와 기준본에 같은 입력과 벤더를 사용한다. Windows는 [SDK 빌드](../../tools/verification/windows_vendor_sdk.ps1), [비교 프로그램 빌드](../../tools/verification/windows_vendor.py), [측정 순서 및 검증](../../tools/verification/windows_vendor_trials.py)을 분리한다.
- Linux #82·#87의 합성 IDL SHA-256은 `6b3bc0420eee7ac5365da4d0a7f7322cfede47375039fb3bf0d73ad35790e7b6`이다. Windows는 LF를 유지하고 이 값과 기준본을 대조한다. 범위 이름의 콜론은 Windows 파일명에서만 밑줄로 치환한다. CSV와 IDL의 타입명은 그대로 유지한다.
- 16쌍에서 정적 순환 순서와 동적 ABBA 순서를 유지한다. Linux에서 사용하던 측정 프로세스의 CPU 선택 규칙을 Windows 측정 자식 프로세스에 적용한다. 제품과 러너 전체의 스케줄링 설정은 변경하지 않는다. MSVC에서는 기존 GNU 인라인 어셈블리 대신 컴파일러 장벽을 사용한다. 두 컴파일러의 코드 생성 차이와 각 러너의 CPU 차이가 있으므로 OS별로 해석한다.
- 정적 174, 동적 212, 생성 필드 16, 본문 2의 총 404건을 각 OS에서 독립 집계한다. SMART Traditional·Modern, Fast DDS, Cyclone DDS를 경로별로 구분한다. 모든 구현이 모든 경로를 제공하지는 않는다. Cyclone의 중첩 APPENDABLE XCDR1 등 기존 미지원 표본은 그대로 둔다. RTI와 OpenDDS는 이 성능 프로필에 포함되지 않는다.
- [기존 공식 점수](../../benchmarks/vendors/vendor_score.py)는 두 SMART 매핑 중 최단 시간이 측정된 외부 구현 전부보다 짧으면 승리이며 동률과 비교 불가를 분모에 둔다. [추가 보고서](../../tools/verification/vendor_platform_report.py)는 외부 최단 및 개별 벤더에 대해 차이가 10ns 이내 또는 외부 시간 대비 10% 이내일 때 유사로 표시한다. CSV에는 기준본·후보 시간, 차이와 상대 비율을 보존한다. OS 간 합산 점수는 사용하지 않는다.
- 각 러너의 `revisions.txt`, `comparison-score.csv`, `comparison-times.csv`, `comparison-trials.csv`, `comparison-stability.csv`, `comparison-regressions.csv`, `comparison-tails.csv`를 함께 확인한다. 요약의 시간은 ns 단위다. 같은 실행 파일의 측정 편차와 자체 회귀 경고를 순위와 구분한다. glibc 할당 후킹과 Valgrind Lackey는 Linux에서만 실행한다. Windows의 할당 수 빈칸은 미측정이다.

## 누수 검사

[대상 목록과 실행 코드](../../tools/verification/release_memory.py)는 이전 7건을 포함해 총 48건을 선택한다. 대용량, 동적 객체와 대여 수명, 복합형, 타입 진화·조회, 할당 실패, XML, 두 언어 매핑, 생성 코드와 동시 제공자 교체를 포함한다. 독립 실행 파일에서 23바이트 누수를 의도적으로 만들어 검출 여부를 먼저 확인한다. `lsan-control.txt`는 해당 대조군 전용으로 제품 시험 결과에 포함하지 않는다.

제품 시험은 `detect_leaks=1`로 각 프로세스를 검사하고 누락·건너뜀·오류가 있으면 실패 처리한다. 성능 비교용 Release 실행 파일에는 이 계측을 적용하지 않는다. 이 결과만으로 제품 전체의 무누수나 최종 출시를 승인하지 않는다.
