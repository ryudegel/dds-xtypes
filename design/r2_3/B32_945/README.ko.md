# DCR-945 로컬 재현 방법

기준 소스는 dds-xtypes 39e1c0dcc1fc2032305d6699b553051b132cee11이다. 비교 기준은 0890e34bad6e97d671ce0114edc04c0a0e9d3eac이다. 두 빌드에서 동일한 portable DDS CDR을 사용했다. 네트워크, 외부 DDS 런타임 및 벤더 채점 단계는 실행하지 않는다.

## Linux 측정 절차

1. 각 소스의 C++17 XTypes·Core를 GCC 14.2.0, -O3 -DNDEBUG -DDDS_CDR_PORTABLE_ONLY=1 -pthread -ffunction-sections -fdata-sections로 빌드하고 정적 아카이브로 묶는다. 실행 파일은 -Wl,--gc-sections로 연결한다. 이번에는 GCC와 ar를 직접 사용했다. 동일 환경을 갖춘 경우 저장소의 CMake 대상도 사용할 수 있다.
2. [B32 목록](../../../tools/verification/b32.py)의 16개 실행 파일을 개별 실행한다. xtypes_type_information_isolated는 adapters/dds_cdr/CMakeLists.txt의 file(GENERATE) 본문을 사용한다. native_octet_stress_test의 전체 로그에 storage()를 적용하고 별도 프로세스에서 b32.py --rss EXECUTABLE OUTPUT_DIRECTORY를 실행한다. 테스트의 표준 출력과 RSS 실행 로그에서 얻은 24개 계상 행을 대조한다.
3. [응용 지연 시험](../../../benchmarks/application_latency.cpp)은 BenchmarkIdl.cmake와 같이 Telemetry.idl 원문과 SHA-256을 benchmark_idl.hpp.in에 넣어 컴파일한다. XTYPES_VENDOR_RUN은 정의하지 않는다. 실행 파일을 app으로 둔다. [octet_latency.cpp](octet_latency.cpp)는 tests, include, adapters/dds_cdr, Core 헤더 경로를 추가해 현재 라이브러리와 연결한다. 파일명은 octet_latency다.
4. [변환 시험](../P1_TIMING_943.cpp) 한 소스를 각 버전의 헤더, 라이브러리와 연결해 baseline과 current를 만든다. 각 버전의 동일한 드라이버 오브젝트에 -Wl,--sort-section=name을 추가로 적용한 대조군은 baseline-sorted와 current-sorted로 둔다. 제품 옵션은 변경하지 않는다.
5. 모든 빌드와 메모리 검사가 종료된 후 Linux에서 아래 명령으로 여섯 실행 파일을 호출한다. 두 번째 인수는 아직 없는 디렉터리다. 마지막 인수는 허용된 CPU 번호이며 이번에는 2를 사용했다.

```sh
python3 design/r2_3/B32_945/measure.py ./bin ./local-results 2
```

## 표 해석

- tests.csv는 각 Release 프로세스 종료 상태와 경과 시간이다. storage.csv와 rss.csv는 원래 검증 코드의 열과 단위를 따른다. storage의 version 0/1은 XCDR1/2, order 0/1은 LE/BE, framing 0/1은 Table 60/39다.
- application-latency.csv와 application-matrix.csv는 5회 독립 실행에서 열별 중앙값을 취했다. latency-runs.csv와 matrix-runs.csv는 원본이다. 각 실행은 4개 준비 배치 뒤 101개 배치를 측정한다. batch_pXX는 배치 내 평균 시간의 분위수다.
- octet-latency.csv는 조합별로 준비 8회 후 128회씩 개별 호출 시간을 기록한 통계다. P50/P95/P99는 최근접 순위법이다. 속도는 본문 크기와 산술평균으로 계산한 MiB/s이며 4바이트 헤더 크기는 제외했다.
- pairs.csv는 링크 방식별 100쌍의 프로세스 CPU 시간(ns/연산)이다. comparison.csv의 paired_pct는 쌍별 (현재/기준 − 1) × 100의 중앙값이다. 음수는 단축이다. 구간은 쌍을 복원 추출한 3,000개 중앙값의 95% 백분위 구간이며 단일 호스트 반복 변동을 나타낸다.
- memory.csv는 [메모리 검사 목록](../../../tools/verification/release_memory.py)을 사용한다. -O0 -g1 -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie를 사용하고 각 실행 파일을 별도 프로세스에서 실행했다. 누수 검출 대조군이 스레드 접근 권한 부족으로 실패해 ASAN_OPTIONS=detect_leaks=0:halt_on_error=1을 적용했다. LSan 통과로 집계하지 않는다.
