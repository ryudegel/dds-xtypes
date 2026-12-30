# B32 성능 및 대용량 스트레스 검증 · DCR-908

2026-12-31 기준 [B31 종료 기록](B31_INTEROP_907.ko.md)을 이어받았다. 시작 기준은 [a501dc6d](https://github.com/ryudegel/dds-xtypes/commit/a501dc6d2d827de51a3d1ade5aa2024cacc4b832)다. B32는 진행 중이며 결과 확인 전까지 B33과 출시는 보류한다. 시험 대상은 이 검증 절차를 포함한 실제 Actions 체크아웃 SHA와 Core `508825bf92277186a66655f4fc8790d3aca422ed`다. 각 작업의 `revisions.txt`로 확인한다.

## 실행 범위

[검증 워크플로](../../.github/workflows/xtypes-r23-verification.yml)의 `b32`는 선행 단계가 성공해야 다음 단계가 실행된다. 수동 실행은 main과 검증할 전체 source_sha를 지정한다. 이번 자동 실행은 기존 선행 실행 52498597060의 36회차 성공으로 한정한다.

1. IDL 생성기와 생성 코드 검증 후 기존 Shapes 625방향을 실행한다. 기존 REVIEW 판정을 유지한다.
2. Ubuntu 24.04 C++17 Release, 통합 아카이브 ON, 두 C++ 매핑과 XML 구성을 사용한다. [시험 목록과 결과 검사](../../tools/verification/b32.py)에 명시한 기존 CTest 16건을 실행한다. 대용량, 정적 타입 진화와 매칭 수신, TypeObject·TypeInformation·TypeLookup 및 할당 실패를 다룬다. 이 단계에서 타입 진화와 TypeObject는 기능 검증 대상이다.
3. [대용량 시험](../../adapters/dds_cdr/native_octet_stress_test.cpp)은 64 KiB, 1 MiB, 10 MiB 고정 옥텟 배열에 XCDR1·2, 양쪽 바이트 순서, Table 39·60을 조합한 24건이다. 각 조합은 본문을 세 차례 바꾸며 전송, 수신, 불충분한 예산, 잘린 입력 거부, 기존 데이터 보존과 저장소 사용량을 확인한다. 이 시험을 별도 프로세스에서 한 번 더 실행해 Linux 최대 RSS를 기록한다.
4. 기존 응용 지연 시험을 기본값과 `--matrix`로 실행한다. 평균, 일괄 처리 평균의 P50·P95·P99 및 초당 처리량을 확인한다. 네트워크 전송 시간은 포함되지 않는다.
5. 기존 [벤더 비교 작업](../../.github/workflows/xtypes-vendor-job.yml)에 `umaa-vendors`를 전달한다. [#82 기준](RELEASE_READINESS_901.ko.md)과 동일한 기준본 `59d0917606a41e37c04b4d3bf437aff4716edc83`, 16쌍, 입력, 순서, 측정 및 채점 코드를 유지한다. 할당 호출 측정은 지연 측정과 분리한다.

## 결과 확인

| 산출물 | 확인할 내용 |
|---|---|
| `b32-stress-<SHA>` | `tests.xml`의 16건 통과 여부, `LastTest.log`의 원본 24조합, `storage.csv`의 현재·최대 저장소 계상량(바이트), `rss.csv`의 별도 실행 최대 RSS(KiB), `rss-run.log` |
| `application-latency-linux` | `application-latency.csv`와 `application-matrix.csv`의 두 표현과 API별 지연 분포 |
| 벤더 비교 | `comparison-score.csv`의 공식 점수, `comparison-stability.csv`의 동일 바이너리 편차, `comparison-regressions.csv`의 자체 회귀, `comparison-tails.csv`와 `allocations.csv`의 지연 및 할당 수 |

성공한 CTest의 JUnit 표준 출력은 잘릴 수 있어 조합 누락·중복 여부는 전체 실행 로그에서 확인한다. 저장소 계상량과 별도 프로세스의 최대 RSS는 측정 범위가 다르다. Linux RSS는 대용량 시험의 프로세스 최고치이며 개별 크기나 시스템 전체의 상한으로 해석하지 않는다.

공식 비교는 정적 174, 동적 212, typed 16, bare 2의 총 404개를 기준으로 하며 비교 불가도 분모에 둔다. 공식 1차 목표는 70% 이상이다. 별도 해석에서 가장 빠른 외부 벤더와의 절대 차이가 10ns 이내이거나 해당 벤더 시간 대비 10% 이내이면 유사로 기록한다. 결과 누락을 유사 또는 통과로 간주하지 않는다. 작업 성공 여부, 공식 승률, 자체 회귀와 벤더 대비 분류를 각각 확인한 뒤 B32를 판정한다.

제품 코드, Core, 벤더 비교 방법, OS 설정과 컴파일러 옵션은 변경하지 않았다. [B31](B31_INTEROP_907.ko.md)의 외부 연동 제약, B06·B18 결정 및 RTI 실행 보류를 유지한다.
