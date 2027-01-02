## 2027-01-02 · DDS XTypes v2.4.0-rc.1 · B55

[후보 변경 근거와 B56·B57 실행 방법](design/r2_4/B55.ko.md) · [B54 수정](design/r2_4/B54.ko.md) · [B53 성능 기준](design/r2_4/B53.ko.md)

후보 브랜치는 `release/xtypes-v2.4.0-rc.1`이다. 개발본 05f66974와 main 783cd290을 통합하고 DDS CDR cc73df35를 고정했다. B54 Clang 후속 두 건 통과와 후보 전체 검증을 구분한다. B56 full과 B57 both-vendors는 동일한 40자리 후보 SHA로 별도 수동 실행한다. 두 시험은 결과 대기 중이다. B06 Bitset 샘플 전송과 B33 최종 승인을 보류한다. 독립 검토는 면제했다. B58 베이스라인과 main 병합은 미확정이다.

### 이전 기록

## 2026-12-31 · DCR-933 · 신규 개선 제안만 등록

[A06~A09 검토 문서](design/r2_3/PERFORMANCE_IMPROVEMENTS_A06_A09.ko.md)에 #102 후속 후보와 UMAA 원본 IDL·XML 의존 트리 성능 확인 범위를 기록했다. #102는 완료됐으며 DCR-932 호출 상한 변경 전 결과다. 결합 IDL 단일 문서 측정과 전체 트리 로드를 구분한다. 새 구현·시험·상태 변경 없음.

## 2026-12-31 · DCR-930 · [Standard #102](https://github.com/ryudegel/dds-xtypes/actions/runs/52927729536) 진행 중

기존 연계 실행은 attempt 50에서 startup_failure로 종료되어 main의 단일 요청으로 전환했다. Standard는 404항목 16쌍, 회차당 Release 호출 수 유지. Quick과 같은 ZIP 검증을 거치고 일치하지 않으면 구성요소별 복원을 사용한다. #102에서 새 요청 YAML이 드라이버 빌드 키에 포함돼 양 OS 모두 구성요소별 복원으로 전환됐다. 다음 실행부터 빌드에 관여하지 않는 요청 파일 하나만 제외한다. #97 입력 목록에 해당 파일을 추가해도 동일한 키를 확인했고 로컬 58건 통과. #102에는 키 수정이 소급되지 않는다. B06·B18 보류 유지.

## 2026-12-31 · DCR-929 검증 완료 · Quick [#100](https://github.com/ryudegel/dds-xtypes/actions/runs/52925995565)

검증 소스 006cd19e205218393cc1945d1c2a1f6d1e8bf779. #98 Windows 환경 키 대소문자 문제와 #99 필드 쓰기 0ns 문제를 수정했다. #100에서 Windows GnssFix set_fields 32건 모두 4096회 측정으로 양수였다. 0ns 거부 유지.

- [Windows](https://github.com/ryudegel/dds-xtypes/actions/runs/52925995565/job/163857205308) 측정·검증 78초, [Linux](https://github.com/ryudegel/dds-xtypes/actions/runs/52925995565/job/163857205327) 39초. OS별 #97 실행 파일 8개씩 검증·복원 후 404항목 각 8쌍 새로 측정했다. Linux Block64 메모리 검사는 동일 바이너리와 검사기 확인 후 #99 증거를 재사용했다.
- #99 IDLGen 프로그램 10개와 Shapes 1개를 복원해 생성·빌드 없이 각각 11건과 625건 통과.
- 전체 CI는 #96 45분 24초에서 #100 1분 55초로 단축됐다. 산출물 재사용과 Quick 호출 수 조정이 함께 반영된 진단 결과다. Release 80쌍 기준과 B06·B18 보류 상태 유지.

## 2026-12-31 · DCR-929 · Quick 필드 접근 표본 수 보정

#99 양 OS에서 빌드 ZIP을 재사용했다. Windows DLL 검증은 통과했으나 짧은 필드 쓰기 3건이 0ns라 기각했다. 읽기·쓰기에만 min(4096, max(8, 131072 // bytes))를 적용한다. 크기별 공통 규칙이며 명시한 횟수 우선, 나머지 연산은 DCR-927 유지. Quick 8쌍 404건의 최대 계획은 OS당 16,799,136회이다. 기존 Release와 0ns 거부 유지. #100 양 OS 재시험.

## 2026-12-31 · DCR-928 · Quick Windows 환경 키 정규화

#98 Linux에서 #97 프로그램과 #96 동일 바이너리의 메모리 검사 증거를 검증했고 404개 8쌍 측정 성공. Windows는 #97 프로그램 검증 후 DLL 사전 검사에서 환경 키 대소문자로 중단됐다. 복사한 환경을 대문자로 정규화하고 기존 재귀 DLL 검사를 유지한다. IDLGen·Shapes는 #97 ZIP 재사용을 확인했으며 XML 개발 패키지가 설치돼 있다면 apt 갱신을 건너뛴다. #99 Quick 재검증 대상이다.

## 2026-12-31 · DCR-927 · Quick 전용 실행 시간 단축

#97에서 Windows SDK·JAR·외부 실행 파일, Linux JAR와 #96 IDL 생성물 25개를 재사용했다. Linux SDK는 #92와 다른 설치 환경 키로 재빌드했다. 별도 러너에서 #97 ZIP으로 재컴파일 없이 IDLGen 관련 11개 및 Shapes 625건 통과. #97이 저장한 Linux와 Windows 빌드 ZIP을 검증했다.

Quick은 진단용이다. 8쌍 전체 404행을 유지하고, 기본 호출 수를 크기당 min(256, max(8, 65536 // bytes))로 바꿨다. 호출 수를 명시하면 기존 우선순위를 유지한다. 전체 계획의 API 호출 수는 미지원 제외 전 1,711,952,112에서 4,129,696으로 줄었다. 201회 분포 검사, 할당 측정, 본문 비교, 지원 범위와 호출 수 검증은 유지한다. 기존 Quick과 절대 수치를 합산하지 않는다. 정식 판정에는 종전 Release 80쌍을 사용한다.

Quick은 OS별로 현재 엔진·IDL·코드 생성기·빌드 입력, 기준본, Core와 러너에 맞는 완성 ZIP을 먼저 확인한다. 적중하면 컴파일러 설정, SDK 및 vcpkg 설치를 생략하고 새로 측정한다. 미적중 시 해당 OS의 기존 부분 복원 및 빌드를 사용한다. Linux는 두 바이너리와 검사기 해시가 일치하고 100,008회 전체 바이트 메모리 검사 근거가 있으면 그 근거를 검증해 사용한다. 없으면 동일한 Valgrind 검사를 실행한다. B06·B18 및 출시 상태 유지.

## 2026-12-31 · DCR-926 · Artifact ZIP 우선 복원 후 Quick 검증

#92는 cache write denied 경고와 별개로 양 OS 빌드 ZIP을 보관했다. #96은 비교 모드라 벤더 ZIP을 올리지 않았고 IDL 생성물 25개와 Shapes 결과만 보관했다. #97은 #96에서 검증한 생성물을 우선 복원하고 #92에서 SDK, JAR, 정적 외부 프로그램만 검증 후 가져온다. 이전 Core를 쓴 SMART 실행 파일과 측정 결과는 복원하지 않는다.

이후 주 저장 경로는 main의 XTypes R2.3 verification이 만든 무결성 검증 ZIP이다. 실행 출처와 SHA-256, 파일 목록, 도구·ABI·빌드 입력을 확인하고 불일치하면 기존 캐시와 빌드로 전환한다. Linux와 Windows는 비교 모드에서도 측정 전에 vendor-build-* ZIP을 저장하고 다시 내려받아 검증한다. Windows vcpkg 패키지는 별도 저장한다. IDL 생성물과 실행 파일, Shapes 실행 파일을 별도로 보관한다. #97은 verify-precheck-archives 작업에서 다른 러너로 11건과 Shapes 625건을 재시험한다. 일반 실행에서도 결과를 새로 측정한다. 90일 보관 요청, 만료·환경 변경 시 재빌드 가능.

B06·B18 유지. B32 진행 중, B33 HOLD, 출시 NO-GO. 아래 과거 기록보다 최신 실제 로그를 우선한다.

## 2026-12-31 · DCR-925 · IDL 생성물과 선행 시험 바이너리 재사용

#96(dd3320d6)은 이 변경 전 Quick 실행이다. 다음 both-vendors의 첫 idlgen과 Shapes 성공 시 각 캐시를 저장한다. 같은 입력의 다음 실행에서 작업 요약의 verified cache hit, 생성·빌드 단계 생략, Python 계약 검사, CTest 11건, Shapes 625건의 새 결과를 확인한다. 두 실행의 작업별 소요시간을 비교한다. 캐시에는 이전 시험 결과를 넣지 않는다. 입력·무결성 불일치 시 다시 빌드한다. 손상된 동일 키는 GitHub에서 덮어쓸 수 없어 제거 또는 만료까지 재빌드한다.

벤더 드라이버는 상위 실행 조건 변경만으로 무효화하지 않는다. #96의 빌드가 저장된 경우 SDK, 생성기, Core, 두 리비전의 빌드 입력과 환경이 일치해야 재사용한다. #92 재생은 사용하지 않는다. B06·B18, B32 진행 중, B33 HOLD 및 출시 NO-GO 유지.

## 2026-12-31 · DCR-923 · 일반 시험과 양 OS 벤더 비교에 순수 C++17 CDR 사용

Core b683fa333ba33c096bf668f4371b70cfc4f7d453를 고정한다. 일반 XTypes 시험 빌드는 DDS_CDR_PORTABLE_ONLY=ON이 기본이며 로컬 최적화 비교는 OFF를 명시한다. 제품 빌드의 자동 선택은 유지한다. both-vendors는 Linux와 Windows 모두 DCR-870 기준본과 현재 구현에 같은 순수 C++17 Core를 사용한다. Release 80쌍을 유지하고 기존 SDK 및 생성기 캐시는 검증 후 재사용한다. Core가 바뀌어 #92 실행 파일 재생은 이번 시험에 사용할 수 없다. 새 빌드가 저장되면 이후 동일 조건에서 재사용한다. 결과와 캐시 적중 여부는 Actions에서 확인한다.

## 2026-12-31 · DCR-920 · 빌드 ZIP으로 시험하고 타입별 호출 수 지정

[한 번 빌드한 프로그램의 실행 방법](./design/r2_3/B32_VENDOR_RUNTIME_919.ko.md). `--bundle`로 저장된 빌드를 선택하고 `--repeat`, `--size`, `--type-calls`로 측정 조건을 지정한다. `--dry-run`은 실제 연산별 호출 계획을 표시한다. 네이티브 코드는 e2164a62와 동일하다. Actions 실행·확인은 별도다. B32 진행 중, B33 HOLD, 제품 출시 NO-GO.

## 2026-12-31 · DCR-918~919 · B32 실행 인자 및 빌드 전용 저장

[벤더 시험 명령과 결과 해석](./design/r2_3/B32_VENDOR_RUNTIME_919.ko.md). GitHub Actions의 vendor-builds로 Linux와 Windows 프로그램을 준비하고 검증한 캐시와 아티팩트를 저장한다. 성능 측정은 별도로 실행한다. 같은 빌드에서 타입, 경로, 크기·연산별 호출 수와 반복 쌍을 선택한다. 기본 Release 80쌍 및 404건 판정 유지. B32 진행 중, B33 HOLD, 제품 출시 NO-GO. 아래는 이전 기록이다.

## 2026-12-31 · DCR-916~917 · B32 벤더 빌드 재사용

[외부 SDK와 독립 실행 파일의 저장·복원 조건](design/r2_3/B32_VENDOR_CACHE_917.ko.md). Linux와 Windows의 다음 벤더 비교부터 새 키를 채운다. Linux [#90](https://github.com/ryudegel/dds-xtypes/actions/runs/52879431836)과 Windows [#91](https://github.com/ryudegel/dds-xtypes/actions/runs/52882676321)은 기존 SHA로 별도 확인한다. 80쌍과 필수 검증 유지. B32 진행 중, B33 HOLD, 제품 출시 NO-GO. 아래는 이전 기록이다.

## 2026-12-31 · DCR-915 · B32 Windows 동적 시험 도구 재검증

[#89](https://github.com/ryudegel/dds-xtypes/actions/runs/52876582019/job/163694847345)는 정적 16쌍·바이트 검증을 통과했다. 원시 정적 174건의 단순 승리는 기준본 79건, 후보 96건이다. 후보는 우위 58건, 유사 76건, 열세 40건으로 집계했다. 동적 시험 도구 빌드 중 MSVC 19.44가 Telemetry 읽기 람다의 check를 찾지 못해 C3861 세 건으로 중단됐다. 동적 측정과 전체 404건 점수는 없다.

[#90](https://github.com/ryudegel/dds-xtypes/actions/runs/52879431836)의 1539ab13에도 해당 람다가 남아 있다. 읽기 인자와 검사 함수 캡처를 명시하고 [80쌍 비교](design/r2_3/B32_VENDOR_REPETITIONS_914.ko.md)의 Windows 작업만 새 SHA로 실행한다. 동적·정적 빌드와 링크를 모두 마치고 x64 실행 파일 8개를 확인한 뒤에만 정적·동적 순서로 측정한다. Linux는 #90에서 검토한다. 각 실행 SHA와 OS를 구분하고 이전 16쌍 자료와 합치지 않는다. 제품 코드·반환값 검사·점수 유지. B32 진행 중, B33 HOLD, 제품 출시 NO-GO. 아래는 이전 기록이다.

## 2026-12-31 · DCR-913~914 · B32 정적·동적 호출 수 및 80쌍 비교

[운영체제별 실행 범위와 검토 방법](design/r2_3/B32_VENDOR_REPETITIONS_914.ko.md). 같은 표본·버전의 정적/동적 호출 수를 맞추고, Linux와 Windows에서 각각 80쌍을 실행한다. vendor-precision.csv와 vendor-precision-review.csv를 기존 404건 점수 및 회귀 대조와 함께 검토한다. #89는 이전 16쌍 설정이다. B32 진행 중, B33 HOLD, 제품 출시 NO-GO. Core 508825bf, B06·B18 결정과 RTI 실행 보류 유지. 아래는 이전 기록이다.

## 2026-12-31 · DCR-912 · B32 Windows 비교 재검증

[#88](https://github.com/ryudegel/dds-xtypes/actions/runs/52870784750)에서 Linux 메모리 검사 48건 통과, 벤더 비교 239/404. Windows는 정적 시험 도구의 MSVC C2131과 후속 C2039로 측정 전에 중단됐다. 타입 판별 상수의 람다 캡처를 피하고 보고 시 정적·동적 CPU 기록을 대조한다. GitHub Actions의 windows-vendors로 16쌍을 재검증한다. 공식 시험과 유사 기준 유지. B32 진행 중, B33 HOLD, 제품 출시 NO-GO. 아래는 이전 기록이다.

## 2026-12-31 · DCR-909~911 · B32 릴리스 전 운영체제별 검증

[#87](https://github.com/ryudegel/dds-xtypes/actions/runs/52864782968)은 작업 성공. [확대 검증 범위](design/r2_3/B32_RELEASE_VENDOR_911.ko.md)에 따라 GitHub Actions에서 같은 후보의 Linux 메모리 검사와 Windows·Linux 벤더 비교를 실행한다. OS별 점수와 개별 실측값을 구분하고 미측정은 별도 기록한다. B31 완료와 외부 연동 제약 유지. B32 진행 중, B33 HOLD, 제품 출시 NO-GO. Core 508825bf, RTI 실행 보류, B06·B18 결정 유지. 아래는 이전 기록이다.

## 2026-12-31 · DCR-908 · B32 성능 및 대용량 스트레스 검증

[B32 실행 범위와 확인 항목](design/r2_3/B32_VERIFICATION_908.ko.md). B31 완료 및 외부 연동 제약 유지. B32는 진행 중이다. 실제 실행 SHA의 CTest 16건, 대용량 24조합과 최대 RSS, 응용 지연, 기존 UMAA 벤더 비교 16쌍의 점수·편차·회귀·할당 결과를 확인한다. B33 HOLD, 제품 출시 NO-GO. Core 508825bf, RTI 실행 보류 및 B06·B18 결정 유지. 아래는 이전 기록이다.

## 2026-12-31 · DCR-907 · B31 완료

[상호운용 실패 원인과 근거](design/r2_3/B31_INTEROP_907.ko.md). 사용자 결정으로 B31을 IMPLEMENTED로 종료했다. #85·#86은 각각 정식 8건 통과, 4건 실패다. SMART → Cyclone DDS는 원격 Writer 등록 전 첫 표본 유실, OpenDDS 3.34.0 → SMART는 선언한 패딩 누락이 원인이다. #86 진단 36건은 별도 집계했다. B32·B33은 HOLD, 제품 출시는 NO-GO다. Core 508825bf 고정, RTI 실행 보류, B06·B18 기존 결정을 유지한다. 아래는 이전 기록이다.

## 2026-12-31 · DCR-904~905 · B31 실제 통신 검증

[#84 B28~B30 근거](design/r2_3/VERIFICATION_904.ko.md) 및 [B31 실행 범위](interop/live/README.ko.md). 4c7cbcdd의 네 구성과 메모리 검사가 통과했다. DCR-905의 live 실행에서 directions.csv와 양쪽 로그를 확인한다. Core 508825bf 고정, RTI 실행 보류 유지. B31 진행 중, B32·B33 보류. B06·B18 현행 유지. 제품 NO-GO. 아래는 이전 기록이다.

## 2026-12-31 · DCR-902~903 · B28 전체 재검증

[Actions #83 원인 및 후속 검증](design/r2_3/RELEASE_CHECKS_903.ko.md). 네 구성 공통 실패 2건을 수정하고 독립 PSM과 메모리 검사를 확장했다. DCR-903의 full 결과를 확인한다. Core 508825bf 유지. B28 진행 중, B29~33 승인 전, B06·B18 기존 결정 유지. 제품 NO-GO. 아래는 이전 기록이다.

## 2026-12-30 · DCR-899~901 · R2.3 릴리스 준비

[검증 범위와 남은 작업](design/r2_3/RELEASE_READINESS_901.ko.md). #82 (91db08b5) 공식 283/404, 우위 188·유사 163·열세 29·비교 불가 24. 생성기 이름 충돌 수정, 도구 설치와 외부 소비자, 대용량 및 Shapes 정책 시험 추가. main의 DCR-901에서 full 실행과 결과 대조 필요. Core 508825bf 유지. B06·B18 결정 유지. B28 IN_PROGRESS, B29~33 HOLD, 제품 NO-GO. 아래는 이전 기록이다.

## 2026-12-30 · DCR-898 · 기본값을 검증한 동적 고정 배열의 값 초기화

기준 b1859be4. 64 KiB·1 MiB 생성 시간 32쌍에서 양 매핑 단축. 레이아웃 추가 후보는 보류. design/r2_3/PERF_898.ko.md 참조. Core 508825bf, B06·B18 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-897 · 가변 필드 전후의 정적 직렬화·역직렬화 묶음 처리

기준 8263efcd. 열세 39건의 로컬 중앙값이 두 매핑 모두 단축됐다. PositionData 전용 추가 분기는 보류했다. Traditional Record128 XCDR2 송신 P99 추적 필요. design/r2_3/PERF_897.ko.md 참조. Core 508825bf, B06·B18 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-896 · 생성 타입의 고정폭 본문 처리와 XCDR2 수신 경계 검사 통합

기준 973a0181. ② 원안은 보류하고 두 매핑에서 확인한 고정폭 조합을 채택했다. Traditional XCDR2 5건 단축, 32쌍 평균·P50·P99 통합 경고 0건. design/r2_3/PERF_896.ko.md 참조. Core 508825bf, B06·B18 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-895 · ValueLayout 임시 할당과 중복 검색 감소

기준 782f5cce. 동적 생성 열세 8종의 양 매핑이 48쌍에서 단축됐다. Modern Block64 입력 반복 경고와 스택 증가량을 기록했다. design/r2_3/PERF_895.ko.md 참조. Core 508825bf, B06·B18 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-894 · Modern 고정폭 필드 수신 시 입력 범위 검사 통합

기준 ef388f51. Modern XCDR2 3종의 수신 시간이 26.79~32.14% 단축됐다. Block64 입력과 GnssFix 송신의 회차별 경고를 기록하고 사용자 결정에 따라 후보 ①을 채택했다. design/r2_3/PERF_894.ko.md 참조. Core 508825bf, B06·B18 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-893 · Modern 문자열 필드의 동일 길이 문자 배열 대입에서 저장 공간 재사용

기준 a870c4ba. Actions #78의 57건 중 생성 설정자를 호출한 입력 4건에서 64쌍 로컬 단축을 확인했다. 나머지 53건과 CI 결과는 미확정이다. design/r2_3/PERF_893.ko.md 참조. Core 508825bf, B06·B18 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-892 · 동적 객체 생성 시 구조체 선언 중복 조회 제거

기준 8f926682. 구조체 필드의 ID·타입·키·optional을 같은 선언에서 함께 읽는다. 동적 생성 24종과 정적 80쌍 검토 결과를 기록했다. 벤더 비교에서 Modern Block64 송신 P50과 빈 TrackData 입력 P99를 재확인한다. design/r2_3/PERF_892.ko.md 참조. Core 508825bf, B06·B18 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-891 · 정수 레코드 송신과 정적 입력 인라인 개선

기준 e5dea6d4. 정적 입력 22건을 11개 루프로 추적했다. 로컬 64쌍에서 6건의 입력과 Record128 송신이 개선됐다. 나머지는 미확정이며 벤더 검증이 필요하다. design/r2_3/PERF_891.ko.md 참조. Core 508825bf, B06·B18 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-890 · 동일 매칭의 반복 수신 계획 재사용

기준 4bc894e4. A08을 이름이 있는 DynamicTypeSupport의 선택 경로로 추가했다. 기존 동적 벤치마크 실행 파일 일치. 별도 32건 수신 진단에서 준비 비용 포함 49.1~49.6% 단축. 단건은 기존 API 유지. 다른 후보는 회귀 또는 효과 불확실로 제외. UMAA 벤더 검증 결과 확인 필요. design/r2_3/PERF_890.ko.md 참조. Core 508825bf, B06·B18 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-889 · C++ 매핑 생성 비용 절감

기준 b996dd83. A03 명시적 인스턴스화는 Traditional 입력 저하로 제외했다. 생성기의 모델 복사 범위를 줄였다. 600개 입력에서 C++ 출력 1,224개가 동일했다. 실행 경로 변경 없음. design/r2_3/PERF_889.ko.md 참조. Core 508825bf, B06·B18 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-877~882 · 측정 편차와 정적 비교 범위

기반 bb69b5c1. #75에서 동일 바이너리로 214 → 217/344였다. UMAA 비교는 16쌍, 정적 29종으로 확장한다. 기존 344건과 추가 60건의 점수를 분리한다. Record128 묶음 쓰기 전인 59d09176과 같은 측정 코드로 비교한다. comparison-stability.csv의 same_binary와 전후반 변화율을 먼저 확인한다. design/r2_3/VENDOR_882.ko.md 참조. 제품 코드, Core 508825bf, B06·B18 결정 유지. B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-871~876 · 러너별 재현성 및 정적 송신·동적 생성

59d09176 기준으로 UMAA 벤더 비교 8쌍의 전후 순서를 균등 배정한다. CPU 모델과 측정 구성을 확인한 뒤 같은 러너 안의 comparison-score.csv, comparison-stability.csv, comparison-regressions.csv를 함께 검토한다. 전체 70% 목표 유지. Python 생성기는 같은 폭의 연속 필수 스칼라 8개 이상을 묶는다. ValueLayout 후보는 송신 지연 변동으로 보류했다. Core 508825bf와 공개 API 유지. design/r2_3/VENDOR_876.ko.md 참조. B06·B18 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-865~870 · Traditional 고정 폭 행 수신과 전체 벤더 비교

기준 32058136. Python 생성기에서 Traditional 수신 루프의 벡터 경계를 한 번만 읽는다. DCR-864 직렬화, Modern 생성 결과, 동적 경로와 Core 508825bf 유지. 과거 CI의 정확한 지연 원인은 미확정이다. design/r2_3/VENDOR_870.ko.md 참조. 전체 측정 항목 70%가 1차 목표다. DCR-864는 219/344건이며 미비교 항목도 분모에 포함한다. idlgen → Shapes 625 → 동일 CPU 벤더 비교 후 comparison-score.csv와 회귀 경고를 함께 확인한다. B06·B18 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-864 · 정적 고정 폭 시퀀스의 XCDR2 길이 선기록

하위 함수 진단과 전체 표본 검증을 구분한다. 정적 Traditional 생성 경로에서 정렬 조건이 맞는 행의 DHEADER와 개수를 함께 쓴다. Modern 입력 저하가 재현되어 Python 생성기가 Traditional에만 적용한다. Core 508825bf, 공개 API 및 동적 경로 유지. 기준 80296b85. 설계와 후보별 근거는 design/r2_3/VENDOR_864.ko.md 참조. B06·B18 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-858~863 · 공통 입력·직렬화 및 OMG Shapes 비교

표준 API와 Core 508825bf 유지. 정적 DCR-862 후보는 Block 1 MiB 저하 재현으로 제외했다. 저하는 별도 검토하고 필요 시 정적·동적 내부 함수를 분리한다. 로컬 교대 비교 후 main에서 idlgen → OMG Shapes 625방향 → 동일 러너 벤더 비교 순으로 실행한다. 25종 모델 대조와 4종 공통 성능 표본을 구분한다. 세부 설계·로컬 수치·제약은 design/r2_3/VENDOR_863.ko.md 참조. B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-857 · 정적 XCDR2 고정 폭 구조체 시퀀스 역직렬화

성능 변경은 같은 로컬 CPU와 빌드 조건에서 기준본과 후보를 교대로 반복 측정한다. 개선과 관련 기능시험 통과를 확인한 뒤 main에 [skip ci]로 non-force 커밋하고 GitHub Actions에서 관련 시험 성공 후 벤더를 비교한다. design/r2_3/VENDOR_857.ko.md 참조. Core 508825bf 및 표준 API 유지. B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO 유지.

## 2026-12-30 · DCR-856 · DCR-850 기준 동일 러너 성능 비교

프레임 포함 평균과 본문 단독 평균, P50·P99가 서로 다르게 움직였다. 517268a2와 변경본을 같은 러너·CPU·공통 IDL·Core·컴파일 조건으로 5회 교대 측정한다. design/r2_3/VENDOR_856.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-855 · 정적 APPENDABLE 고정 본문 읽기

UMAA 대표 4종의 정적 수신 시간이 경쟁 벤더보다 길었다. Python 생성기는 256바이트 이하의 적격 XCDR2 고정 본문을 Core의 DHEADER 범위 안에서 필드별 오프셋으로 읽는다. design/r2_3/VENDOR_855.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-854 · 동적 송신의 고정 폭 중복 순회 제거

고정 폭 시퀀스의 크기를 계산할 때와 실제 기록할 때 같은 원소와 필드를 두 번 방문했다. 원자적 송신에서만 고정 폭과 원소 수로 길이를 계산하고 동일 revision의 각 값은 실제 기록 중 확인한다. design/r2_3/VENDOR_854.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-853 · DynamicData 구조체 필드 입력 경로 단축

ID와 슬롯 번호가 같은 구조체도 역색인 탐색과 선언 조회를 반복했다. 선언 슬롯의 ID가 정확히 일치하면 해당 슬롯을 사용한다. 기존 고정 값의 해소된 기본형이 입력과 일치하면 레이아웃의 종류를 사용한다. design/r2_3/VENDOR_853.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-852 · 동적 프레임 수신과 고정 octet 배열

Block 1 MiB 프레임 역직렬화는 5회 평균의 중앙값이 약 24% 증가했다. 개별 호출 P50은 두 매핑 모두 약 28.4 µs로 비슷해 헤더 비용으로 단정할 수 없다. 정확한 길이의 수신에서 prefix 전용 consumed 참조 검사를 분리한다. 고정 octet 배열은 저장 형식을 한 번 선택하고 범위와 예산 검사 후 memmove 한 번으로 갱신한다. design/r2_3/VENDOR_852.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-851 · 정적 시퀀스의 필드별 함수 호출 제거

DCR-850에서 정적 TrackData100 역직렬화 시간이 Traditional 40.6%, Modern 38.4% 증가했다. 양쪽 어셈블리에서 행마다 unpack_at<double> 호출 두 곳이 확인됐다. Python 생성기가 네이티브 순서의 고정 폭 레코드 범위를 한 번 확인하고 각 스칼라를 상수 크기 memcpy로 읽도록 한다. design/r2_3/VENDOR_851.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-850 · DCR-844 기준 동일 러너 검증

서로 다른 러너의 절대 시간 차이와 반복 측정에서 지속되는 성능 저하를 구분해야 한다. 29011007과 변경본을 같은 CPU, IDL, Core, 컴파일 조건으로 5회 교대 측정한다. design/r2_3/VENDOR_850.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-849 · UMAA APPENDABLE 직렬화

대표 토픽의 정적 송신은 Cyclone보다, 동적 송신은 Fast DDS보다 오래 걸렸다. 정적 코드는 작은 기본형·octet 배열 본문과 DHEADER를 묶고 동적 코드는 측정한 루트 크기나 고정 폭 자식 크기로 DHEADER를 먼저 쓴다. design/r2_3/VENDOR_849.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-848 · TrackData0의 중첩 FINAL 레코드 처리

빈 이력에서도 PositionData를 쓸 때 첫 스칼라와 나머지를 분리하고 읽을 때 커서를 다시 이동했다. 네이티브 XCDR2에서 첫 필드가 4바이트 이상이고 길이가 4의 배수인 고정 폭 본문을 4바이트 단위로 일괄 송수신한다. design/r2_3/VENDOR_848.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-847 · 동적 단일 octet 배열의 출력 공간 재사용

Block64KiB와 Block1MiB는 재사용 시험에서도 매번 할당했고 송신 버퍼 상한을 늘리면 스레드당 메모리 보유량이 커진다. FINAL 단일 octet 배열에서 기존 출력 크기가 같고 꼬리 패딩이 없으면 검증된 typed block을 출력 본문으로 한 번 복사한다. design/r2_3/VENDOR_847.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-846 · 생성된 FINAL 시퀀스의 일괄 역직렬화

DCR-844 Modern TrackData100 역직렬화가 360.27 ns에서 400.96 ns로 5회 모두 느려졌다. Python 생성기가 필수 기본형 레코드 배열의 범위를 일괄 검사하고 필드별 Core 읽기를 같은 반복문에서 실행하도록 한다. design/r2_3/VENDOR_846.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-845 · Traditional 대여 객체 할당 재사용

DCR-844에서 TrackData100 필드 입력 시 Traditional은 208회, Modern은 0회 할당했다. 대여용 래퍼와 제어 블록을 allocate_shared로 함께 만들고 해제된 저장 공간을 스레드별로 최대 4개까지 보관한다. design/r2_3/VENDOR_845.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-844 · 동일 러너 전후 성능 비교

서로 다른 실행의 절대 시간만으로 개선 여부를 판단하기 어렵다. 20d61ed4와 변경본을 같은 러너와 CPU에서 동일 IDL, Core, 측정 코드로 5회 교대 비교한다. design/r2_3/VENDOR_844.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-843 · 정적 TrackData 시퀀스 쓰기

DCR-838 Modern TrackData-100 XCDR2 직렬화는 1265.88 ns에서 1323.24 ns로 5회 모두 느려졌다. 고정 폭이며 레코드 사이 패딩이 없는 XCDR2 시퀀스는 1 KiB 이내의 고정 폭 행에 모아 쓴다. design/r2_3/VENDOR_843.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-842 · 정적 APPENDABLE DHEADER 처리

DCR-838 DateTimeReport XCDR2 직렬화 중앙값은 Modern 140.67 ns, Cyclone 70.53 ns였다. Python 생성기가 증명 가능한 XCDR2 본문 크기를 계산해 DHEADER를 먼저 쓰고 실제 길이를 대조한다. design/r2_3/VENDOR_842.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-841 · 중첩 구조체의 동적 직렬화

중첩된 고정 폭 구조체도 멤버마다 레이아웃을 다시 조회했다. 필수 기본형이 폭 내림차순으로 연속 배치된 경우 크기 계산과 쓰기에서 레코드 단위로 방문한다. design/r2_3/VENDOR_841.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-840 · 동적 송신 버퍼 재사용 및 수신 할당 검토

TrackData와 UMAA 4종의 동일 구조 수신은 재사용 시 0회지만 동적 직렬화는 매번 1회 할당했다. 출력 성공 후 교환한 빈 저장소를 스레드당 하나, 최대 64 KiB까지만 보관한다. design/r2_3/VENDOR_840.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-839 · DynamicData 대여 객체 재사용

기존 Modern TrackData-0/10/100 필드 입력에서 표본당 4/14/104회 할당을 관측했다. 반환한 LoanLease 중 단독 소유만 표본별 첫 4단계에 보관하고 새 대여 시 토큰을 다시 발급한다. design/r2_3/VENDOR_839.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-838 · 동일 러너 기준선과 변경본 비교

이전 실행과 CPU가 달라 과거 절대 시간만으로 개선률을 판단할 수 없다. 015a066f와 변경본을 같은 CPU, IDL, Core, 컴파일 조건으로 각 5회 교대 실행한다. design/r2_3/VENDOR_838.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-837 · DDS-CDR Core 대용량 복사 검토

Block 1 MiB CDR 처리 차이가 복사 횟수 차이인지 확인이 필요했다. Core 508825bf를 유지하고 기존 native bulk 경로를 재사용한다. design/r2_3/VENDOR_837.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-836 · Python 생성 C++의 FINAL·APPENDABLE 처리

작은 중첩 구조의 필드별 코덱 호출이 반복된다. 기존 Python 생성기의 연속 필드 패킹 정보를 단일 FINAL에도 사용하고 APPENDABLE 쓰기에서 Core 길이 처리를 직접 호출한다. design/r2_3/VENDOR_836.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-835 · 단일 멤버 대여와 배열 입력 경로

한 단계의 필드 접근에 경로 벡터를 만들고 즉시 파기했다. 구조체·컬렉션 대여와 typed 값 입력은 단일 선택자를 직접 전달한다. design/r2_3/VENDOR_835.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-834 · 중첩 데이터와 동일 길이 컬렉션 처리

필수 필드만 있는 구조체의 값 교체마다 하위 객체를 재구축할 필요가 없다. Core의 기존 프레이밍과 검증을 거쳐 같은 길이의 구조체 배열·시퀀스와 작은 octet·float 배열을 갱신한다. design/r2_3/VENDOR_834.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-833 · 반복 수신 할당과 실패 원자성

DCR-832 정상 수신에서도 TrackData0·100은 9·115회, UMAA는 10~12회 할당이 관측됐다. 기존 저장 구조를 유지할 수 있는 exact 수신만 변경 후보를 지역 저장하고 전체 본문 검증 후 공개한다. design/r2_3/VENDOR_833.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-832 · UMAA 벤더 미지원 경로 분리

[52538163692](https://github.com/ryudegel/dds-xtypes/actions/runs/52538163692) 성공. 생성기·기존 바인딩·코덱 9/9, 정적 84행씩 5회, 동적·P99·할당·Block64 검사 통과. DCR-832 후속 결과는 별도 확인한다. 표현이나 API 하나의 제약이 다른 벤더와 토픽의 시험을 막지 않아야 한다. Cyclone 중첩 APPENDABLE 정적 XCDR1 및 대응 DynamicData 경로를 지원 안 됨으로 명시한다. 외부 벤더 동적 API가 명시적으로 UNSUPPORTED를 반환하면 해당 UMAA 표본의 의존 단계만 제외한다. design/r2_3/VENDOR_832.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-831 · 버퍼 수명별 P50·P99 및 할당 관측

새 출력 버퍼와 재사용 비용을 혼합한 평균만으로 지연 원인을 판단하기 어렵다. 기존 API를 유지하고 정적 TypeSupport에 serialize_reusing을 추가한다. 직렬화 출력은 신규와 재사용을 나누고 입력·수신 객체는 재사용한다. design/r2_3/VENDOR_831.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-830 · 벤더 시험 조건과 Cyclone 표현 지원 범위

실행 52533774151은 정적 시험에서 세 구현 각 22행 이후 Cyclone 실행 중 중단됐다. 출력이 버퍼링되어 실패 표본은 확인되지 않았다. 동일 IDL·CPU에서 Block, TrackData, UMAA의 공통 입력과 패딩을 제외한 본문을 비교한다. Cyclone 중첩 APPENDABLE 네 건은 XCDR1에서 N/A로 표시한다. design/r2_3/VENDOR_830.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-829 · 생성 코드의 컬렉션 예산과 실패 시 출력 보존

연속 메모리 복사 경로에서 원소 수와 저장 공간을 독립적으로 검사할 필요가 있다. 동적 기본형 시퀀스는 resize 전에 잔여 입력과 원소 예산 및 할당 크기를 확인한다. 고정 기본형 배열은 콜백 수와 분리한 누적 바이트 예산을 적용한다. design/r2_3/VENDOR_829.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-828 · Python 생성기와 union 초기 상태

초기 판별자가 선택한 분기와 variant가 달라 기본 생성 직후 직렬화에 실패할 수 있었다. enum 별칭과 첫 리터럴, 0과 default, 활성 분기가 없는 수신을 처리한다. 정수 상수 범위와 sequence<boolean> 특수화를 수정한다. design/r2_3/VENDOR_828.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

[직전 실패](https://github.com/ryudegel/dds-xtypes/actions/runs/52533774151) 이후 검증은 GitHub Actions의 idlgen 성공 후 umaa-vendors 순서로 진행한다. XSD 보류, 전체 CI 제외. 결과는 사용자 확인 예정.

## 2026-12-29 · DCR-827 · 동일 러너 정적·동적 벤더 성능 기준선

과거 실행과 러너 CPU가 달라 절대 시간 비교에 제약이 있었다. umaa-vendors 전용 범위에서 같은 IDL 해시와 CPU를 확인하고 정적 시험 후 동적 시험을 순차 실행한다. design/r2_3/VENDOR_827.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-826 · UMAA 네 토픽 공통 IDL

기존 Block과 TrackData로는 실제 중첩 키와 시각 데이터 비용을 판단하기 어렵다. UMAA 6.0의 DateTimeReportType, HeartbeatPulseReportType, CommsChannelSystemTimeReportType, CommsChannelPowerReportType을 추가한다. design/r2_3/VENDOR_826.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-825 · 벤더 측정 경로 감사

동적 타입 구성과 생성 구조체 접근, 런타임 CDR 비용을 혼합하면 비교 대상이 달라진다. 표준 매핑의 값 입력과 구현별 코덱 측정을 구분하고 동적 객체 생성 시간을 독립 측정한다. design/r2_3/VENDOR_825.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

DCR-823 공식 XSD 검증은 사용자 요청으로 보류한다. DCR-824 미착수. DCR-827 결과는 사용자 확인 예정.

## 2026-12-29 · DCR-823 · UMAA 397개 토픽 전용 OMG 1.3 스키마 검증

실행 52529099140에서 117,512건의 상호운용 검사가 통과했으나 XSD 다운로드 HTTP 404로 적합성 검사가 실행되지 않았다. 공식 배포 자료의 실제 의존성을 확인해 필요한 파일만 확보하고 schema_only에서 C++ 빌드 없이 전체 토픽을 재생성해 검증한다. design/r2_3/UMAA_XML_823.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-822 · 397개 토픽 원본 RTI XML 상호운용

자체 생성기와 파서가 동일하게 잘못 구현된 경우를 검출해야 한다. 기본 16방향에 분리 OMG, 생성 RTI, 원본 RTI 각각의 XML 관련 7방향을 추가한다. design/r2_3/UMAA_XML_822.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-821 · 공식 XML 스키마 판정

자체 파서로 읽어 들이는 시험만으로 스키마 적합성을 확인할 수 없다. Actions에서 OMG 20190301 XSD 두 파일로 OMG 단일·분리 출력을 검사한다. design/r2_3/UMAA_XML_821.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-820 · RTI XML 선택 프로필

벤더별 문서 외피를 기본 파서에서 암묵적으로 수용하면 오류 구분이 어렵다. --profile rti 및 XmlProfile::Rti에서만 dds 문서와 copyC를 허용한다. design/r2_3/UMAA_XML_820.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-819 · XML 상수와 표현식

정수 전용 XML 처리는 문자열 토픽명과 계측 실수 범위를 읽지 못했다. 기존 정수 평가기와 스코프를 유지하고 문자열, 논리값, 유한 실수와 제한된 실수식을 검사한다. design/r2_3/UMAA_XML_819.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-818 · XML 의존 파일 출력

평탄화만으로는 분리된 IDL의 의존 경로를 검증할 수 없다. --xml --flatten을 기본으로 두고 --preserve-includes로 단일 진입 파일의 의존 트리를 생성한다. design/r2_3/UMAA_XML_818.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-817 · IDL 상수 보존과 C++ 선언

기존 정적 헤더와 XML에서 명시적 상수가 빠졌다. Python 생성기에서 선언 순서와 타입을 보존하고 두 C++17 매핑의 상수를 참조한다. design/r2_3/UMAA_XML_817.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-816 · UMAA XML 표준 대조

같은 IDL에서 만든 XML도 문서 루트, 파일 분할, 이름 표기와 선언 누락을 구별해야 한다. OMG DDS-XTypes 1.3 §7.3.2와 Annex A를 기본으로 고정하고 RTI 자료와 별도로 검사한다. design/r2_3/UMAA_XML_816.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-815 · Minimal·Complete 식별자와 TypeObject 및 KeyHash 대조

표본 바이트 일치로는 타입 검색과 키 계산의 일치를 확인할 수 없다. IDL과 생성된 XML을 독립 저장소에 투영해 식별자와 실제 객체 본문을 비교한다. design/r2_3/UMAA_XML_815.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-814 · UMAA 네 경로의 직접 송수신 시험

정적 매핑 간 직접 수신과 XML 송수신이 빠져 있었다. 기존 바이트 파일을 분리하고 각 수신기가 실제로 읽은 결과를 matrix.csv에 기록한다. design/r2_3/UMAA_XML_814.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-813 · IDL·XML 선언 비교

바이트 일치만으로는 타입 이름과 멤버 의미의 차이를 발견할 수 없다. 두 DynamicType을 독립적으로 생성하고 선언 순서대로 비교한다. design/r2_3/UMAA_XML_813.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-812 · XML 입력으로 독립 DynamicType 생성

기존 시험에는 XML 파서가 링크되지 않았다. UMAA XML 모드에서 LibXml2와 XmlParserBackend를 사용한다. design/r2_3/UMAA_XML_812.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-811 · Python XML 생성 시 선언 순서와 열거자 보존

모듈 병합이 선언 순서를 바꾸고 숫자 case가 열거자 해석에 실패할 수 있다. 공통 모듈 경로만 재사용하고 열거자에는 소유 스코프를 명시한다. design/r2_3/UMAA_XML_811.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-810 · UMAA 397개 토픽의 Traditional·Modern C++ 양방향 검증

기존 정적 소비자는 동적 데이터를 다시 쓴 바이트만 대조했고 정적 송신 표본을 독립적으로 만들지 않았다. Python으로 두 매핑과 표본 입력 코드를 생성하고 생성한 C++를 빌드해 양방향으로 검증한다. design/r2_3/UMAA_STATIC_810.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-809 · 397개 토픽별 송수신 단계 분리

기존 통합 판정은 입력 실패와 미실행 프로파일을 구분하지 못했다. 두 표본을 각각 XCDR1·2 LE·BE로 독립 판정한다. design/r2_3/UMAA_STAGES_809.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-808 · UMAA 유니온 전환 및 key·optional 재검증

기존 시험은 유니온을 만나면 입력을 중단했다. 열거 판별자와 분기 값을 함께 설정하고 재조회한다. design/r2_3/UMAA_UNION_808.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-807 · 선언 타입을 유지한 DynamicData 입력과 값 검증

NumericGUID 등 typedef의 원래 타입이 복합 값 입력 전에 사라졌다. 선언 타입으로 객체를 만들고 기저 타입으로 접근자를 선택한다. design/r2_3/UMAA_VALUES_807.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-806 · 이스케이프된 IDL 멤버의 원문 보존

FileSystemReportType의 _readOnly가 재검증에서 예약어로 처리됐다. 이스케이프가 있는 집합에만 원문 토큰을 전달한다. design/r2_3/UMAA_NAMES_806.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-805 · UMAA 6.0 EXP 원본 IDL 파일 기반 동적 토픽 생성

타입 선언 전체를 토픽으로 집계하면 보조 타입이 중복되고 XML 실패가 IDL 검증을 가린다. AUVSI 원본의 Topic 문자열 397개를 기준으로 각 IDL 파일을 직접 열고 include를 따라간다. RTI XML은 후순위로 이관한다. design/r2_3/UMAA_IDL_805.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-804 · UMAA 전체 모델 호환성 시험과 독립 CI

기존 Telemetry 시험만으로는 외부 데이터 모델의 의존성, 어노테이션, 바인딩 간 호환성을 판정할 수 없다. XTypes UMAA model 전용 워크플로에서 원본 실패와 진단용 투영을 구분한다. design/r2_3/UMAA_MODEL_804.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-803 · TrackData0 고정 비용과 DynamicData 기본형 입력 개선

DCR-802에서 빈 이력의 구조체 비용과 기본형 입력 부담이 남았다. main generated-bindings에서 500e9d84와 같은 CPU로 비교하고 정적·동적 표를 분리한다. 결과는 사용자가 확인한다. design/r2_3/SMALL_RECORD_803.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-802 · TrackData 정적 송수신·동적 빈 이력 및 Block64 실측 검증

이력 벡터의 반복 확장과 빈 이력의 중복 처리를 줄이고 러너 간 차이를 통제한다. main generated-bindings에서 aa7cd141과 같은 러너·논리 CPU로 교대 비교한다. 정적과 동적 결과를 분리하고 Block64는 별도로 추적한다. design/r2_3/TRACK_PAIRED_802.ko.md 참조. 결과는 사용자가 확인한다. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-801 · DynamicData 필드 입력 및 TrackData 역직렬화 최적화

구조체 쓰기에서 중복 조회를 줄이고 반복 수신의 child ID 탐색과 고정 구조체 슬롯 처리를 개선한다. main에서 generated-bindings 순차 검증. 정적·동적 표 분리. design/r2_3/DYNAMIC_RX_801.ko.md 참조. 결과는 사용자가 확인한다. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-800 · 벤더 응용 빌드 ccache 및 동적 캐시 비교

DCR-799 정적 비교 52496358006에서 SDK 등 캐시 3종 복원 성공. 반복되는 C/C++ 컴파일 시간을 줄인다. 공통 벤더 작업과 XTypes dynamic cache comparison을 추가했다. 동일 SHA에서 최초·복원 빌드를 순차 실행하고 실제 컴파일 적중을 확인한다. design/r2_3/DYNAMIC_CACHE_800.ko.md 참조. 결과는 사용자가 확인한다. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-799 · 벤더 빌드 캐시 및 저장소 정리 완료

XTypes 2개·CDR 1개 브랜치 유지. 반복 빌드 비용을 줄이고 측정은 매번 새로 수행한다. main에서만 개발하고 검증 브랜치는 만들지 않는다. Actions 수동 실행 static-vendors 2회 성공 후 generated-bindings 진행. design/r2_3/VENDOR_CACHE_799.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-798 · main 통합 및 검증 브랜치 폐기

DCR-797 실행 52490583712에서 gate·idlgen·application-performance·vendor-comparison 성공. 검증마다 브랜치가 쌓여 create 트리거를 제거한다. main에서 개발한다. 기존 구현 브랜치는 전환 시점 보존용이다. Actions → XTypes R2.3 verification → Run workflow에서 main과 suite 선택. source_sha는 선택 입력이다. 검증용 브랜치 생성 금지. maintenance/branches-20261229.tsv의 merged 항목은 main 포함 확인, archive 항목은 archive/20261229/<기존 이름> 태그 보존 후 정리한다. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-797 · XTypes 코드 생성기를 Python으로 통일

두 언어에서 중복 관리하던 생성 규칙을 Python IDL 모델로 통합한다. 호환용 --support와 생성 시험·벤치마크도 Python으로 이전. XTypes 코드 생성은 Python 전용으로 유지하고 C++은 런타임과 소비자에 사용한다. 외부 벤더는 공식 도구 유지. tools/codegen/README.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-796 · TrackData 정적·동적 시퀀스 직렬화 최적화

고정 FINAL 원소의 반복 코덱 진입과 필드별 조회 비용을 줄인다. design/r2_3/TRACK_TX_796.ko.md 참조. 기존 콜백과 전송 바이트 대조 후 벤더 비교. 결과는 사용자 확인. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-795 · 동적 Traditional·Modern 동시 비교

동적 시험에 Traditional만 포함되어 매핑별 필드 입력과 전송 비용을 구분할 수 없었다. Modern 공개 API, 선언 기반 octet 벡터 처리, 두 매핑 간 바이트 대조 및 access.md 비교표 추가. benchmarks/README.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-794 · Python IDL 변환과 C++ 매핑별 비교

타입 정의를 재사용하고 매핑에 따른 비용을 같은 표에서 확인한다. tools/codegen/README.ko.md의 지원 범위와 benchmarks/README.ko.md 참조. 생성기 → 바인딩 → 정적·동적 비교 순서로 사용자 확인. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-793 · 제품·생성기 재감사

기존 호스트 구현과 Python 지원 범위를 분리한다. design/r2_3/RECHECK_793.ko.md 및 두 추적표 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-792 · DynamicData 단일 octet 배열 수신과 성능 기록

[DCR-791](benchmarks/results/DCR791.ko.md) 선택 검증 성공. 동적 1 MiB 수신이 Fast DDS의 1.51배였다. 필수 단일 FINAL octet 배열을 계획에서 판별한다. 정확한 길이와 권한·예산·레이아웃 확인 후 기존 TypedBlock에 한 번만 복사한다. 지연 생성은 기존 경로로 처리한다. 실패 시 값 보존과 XCDR1·2 양쪽 엔디언을 검사한다. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-791 · DynamicData 필드 조회 중복 제거와 Cyclone 동적 타입 비교

스칼라 설정 시 타입 변환과 저장에서 같은 구조체 멤버 위치를 두 번 찾았다. 기존 Cyclone 측정에는 실제 런타임 타입 생성 비용이 없었다. 한 setter 호출 안에서만 검증한 뷰와 구조체 슬롯을 재사용하고 쓰기 권한·깊이·리비전·값 검사는 유지한다. 공통 파서 결과에서 Cyclone C API로 타입을 구성하고 등록·기술자 생성은 별도 계측한다. generated-bindings는 생성기 검증, 바인딩 기능시험, 정적 비교, 동적 비교 순서다. DCR-790과 이번 실행의 결과 확인은 사용자 담당이다. [시험 조건](benchmarks/README.ko.md). Core 508825bf, B18 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-790 · 고정 바이트 배열의 직접 수신

DCR-789 실행 52463830893 성공. XCDR2 Block 1 MiB 수신 94.14 µs에서 임시 객체 할당·초기화와 배열 이동 대입에 따른 복사가 발생한다. FINAL 단일 필수 1차원 uint8_t 배열에 한해 생성 스키마로 판별한다. 버전·엔디언·길이·상한 확인 후 한 번만 복사한다. 다른 타입은 기존 후보 수신을 유지한다. 양쪽 매핑에서 잘린 입력, 긴 입력, 빈 입력 실패 후 대상 전체를 확인한다. [시험 조건](benchmarks/README.ko.md). Core 508825bf, B18 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-789 · 세 생성기 공통 IDL의 PositionData 타입명

DCR-788 실행 52462348714에서 Fast DDS-Gen이 선행 :: 한정자와 Position·position 이름 충돌을 거부해 측정 전에 중단됐다. 세 생성기에 동일한 Telemetry.idl을 전달한다. Bench 모듈 내부에서 PositionData를 직접 참조하고 Cyclone 생성 타입 사용처와 동적 스키마 이름 검사도 갱신했다. position 필드명, 키, 멤버 순서, 이력 상한 100과 전송 레이아웃은 유지한다. 타입명이 바뀌므로 기존 Complete TypeObject의 식별자와 같다고 가정하지 않는다. [시험 조건](benchmarks/README.ko.md). static-vendors 결과 대기. Core 508825bf, B18 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-788 · 동일 IDL 생성 코드의 정적 성능 비교

[구현 범위와 옵션](tools/codegen/README.ko.md). DCR-787 실행 52460947609의 생성기 시험 6건 통과 후 static-vendors를 추가했다. 3개 생성기, 7개 샘플과 XCDR1·2를 대상으로 필드 입력·직렬화·역직렬화를 한 표로 비교한다. 수동 필드 나열에 따른 구현 차이를 제거하고 본문 불일치 시 비교 결과 발행을 막는다. 자세한 조건은 benchmarks/README.ko.md 참조. Core 508825bf, B18 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO. 정적 비교만 재개.

## 2026-12-29 · DCR-787 · Minimal 변환의 컬렉션 작업량 계산

[구현 범위와 옵션](tools/codegen/README.ko.md). DCR-786 실행 52460523045에서 TrackData의 익명 컬렉션 식별자 구성 후 LimitExceeded 발생. MinimalProjection이 차감하는 경계와 자식 식별자 수를 중첩 수준별로 산정해 공통 예산에서 먼저 차감하고 지역 카운터에 반영한다. 기존 멤버당 고정 계산에는 루트 식별자만 포함돼 정상 입력이 거부됐다. 일반 작업량 제한과 깊이 제한은 유지한다. Core 508825bf, B18 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO. 벤더 비교 보류.

## 2026-12-29 · DCR-786 · 생성 IDL의 익명 컬렉션 식별자

[구현 범위와 옵션](tools/codegen/README.ko.md). DCR-785 실행 52459901452에서 TrackData 교차 수신은 성공했으나 메타데이터가 InsufficientInformation으로 중단됐다. 생성기 전용 경로에서 배열·시퀀스·맵의 plain 식별자를 구성한다. 기존 일반 입력 거부 정책과 Block 1 MiB 메타데이터도 검사한다. 일반 경로에서 보존 정보 부재만으로 plain 여부를 추정할 수 없으므로 제한된 IDL 문법을 아는 생성기에서만 선택한다. Core 508825bf, B18 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO. 벤더 비교 보류.

## 2026-12-29 · DCR-785 · Python 생성기 배포와 TrackData 교차 검증

[구현 범위와 옵션](tools/codegen/README.ko.md). DCR-784 Actions 52459215671에서 Python 3.12.3, 신규 2건과 기존 4건 통과. TrackData 스키마 로딩을 분리하고 정적 출력의 동적 수신·재직렬화 바이트, 이력 0·10·100건, XCDR1·2 양쪽 엔디언과 메타데이터를 확인한다. 성공 시 python-idlgen 묶음을 제공한다. 동일 코덱 왕복만으로 놓칠 수 있는 표현 차이를 검출하고 별도 C++ 생성기 빌드 없이 배포하기 위함이다. Core 508825bf, B18 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO. 벤더 비교 보류.

## 2026-12-29 · DCR-784 · Python IDL 생성기와 정적 TypeSupport

[구현 범위와 옵션](tools/codegen/README.ko.md). Python 3.9+ 표준 라이브러리로 생성하고 두 C++17 소비자를 Actions에서 빌드·시험한다. DCR-783 기존 시험 4/4 성공. 유지보수와 응용 타입 재사용을 위해 생성 단계의 호스트 C++ 컴파일 의존성을 제거했다. Core 508825bf, B18 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO. 벤더 비교 보류.

## 2026-12-29 · DCR-783 · IDL → Traditional / Modern C++

[생성 옵션과 지원 범위](tools/codegen/README.ko.md). C 출력은 제외한다. 구조체 octet 거부를 해소하고 IDL 파일에서 두 C++ 매핑의 값 선언을 생성한다. TrackData 정적 TypeSupport는 미완료다. [DCR-782](https://github.com/ryudegel/dds-xtypes/actions/runs/52452906668) 성공. 현재 idlgen 단독 Actions 검증 대기. 생성기 구현과 검증이 끝날 때까지 벤더 성능 비교 보류. Core 508825bf와 B18 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-782 · 캡슐화 식별자 검사 수정

[DCR-781 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52452315841)에서 생성 타입 및 PSM 시험 통과 후 Block 1 MiB XCDR2 헤더 검사 실패, 벤더 생략. set_byte_values 33.7722 µs는 미완료 실행 참고치다. Table 39와 Table 60의 PLAIN XCDR2 LE 식별자를 분리했다. 응용 성공 후 벤더 순차 실행 대기. B28 IN_PROGRESS, B18 유지, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-781 · 고정 octet 배열 입력과 벤더 비교

[DCR-780 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52435776820)은 응용 성공, 벤더 Telemetry XCDR1 직렬화 직후 실패. [변경 및 이유](benchmarks/README.ko.md). 고정 octet 입력의 임시 벡터와 원소별 변환을 제거하고 캡슐화 범위를 통일했다. 벤더별 결과는 한 표로 보고하며 Block 1 MiB XCDR2부터 비교한다. `verify-bindings-then-vendors-r23-<SHA>` 응용 검증 후 벤더 순차 실행, 결과 대기. Core 508825bf, B28 IN_PROGRESS, B18 유지, AR-008 PARTIAL, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-780 · IDL 응용 시험

[측정 경로와 제약](benchmarks/README.ko.md). 공통 IDL 파일 읽기부터 타입 생성, DynamicData 필드 입력, 직렬화, 역직렬화를 분리한다. 생성 타입 필드 접근은 별도 표로 제공한다. Actions `bindings-then-vendors`에서 응용 검증 성공 후에만 동일 SHA 벤더 비교를 진행한다. 사용자가 결과 확인 예정이며 아직 성능 판정을 내리지 않았다. Core 508825bf, B28 IN_PROGRESS, B18 유지, AR-008 PARTIAL, B32 HOLD, 제품 NO-GO. 아래 기록은 이전 시점이다.

## 2026-12-29 · DCR-779 공통 IDL 검증 완료

[소스 52a443ae](https://github.com/ryudegel/dds-xtypes/commit/52a443ae179f76a131315e887f7f1039b1fe601e)에서 [응용 시험](https://github.com/ryudegel/dds-xtypes/actions/runs/52417342096)과 [벤더 시험](https://github.com/ryudegel/dds-xtypes/actions/runs/52417781639)이 순차 성공했다. [공통 IDL](benchmarks/vendors/Telemetry.idl) · [TrackData 결과와 조건](benchmarks/TrackData_DCR779.ko.md). Fast DDS 대비 필드 입력 6/6 우세, 두 벤더 대비 직렬화·역직렬화 0/24 우세. 다음 작업은 빈 이력과 10·100개 이력에서 공통 고정 비용과 Position 원소별 비용을 분리해 최적화하는 것이다. 동일 소스 전체 CI와 Windows 재실행 없음. Core 508825bf, B28 IN_PROGRESS, B18 유지, AR-008 PARTIAL, B32 HOLD, 제품 NO-GO. 아래 대기 표시는 이전 기록이다.

## 2026-12-29 · DCR-779 · 공통 시험 IDL

[시험 구조와 근거](benchmarks/README.ko.md). DCR-778 [실행 52412860485](https://github.com/ryudegel/dds-xtypes/actions/runs/52412860485) 성공. 기본 20/28, 확장 72/112, 센서 24/36 우세. 3필드 XCDR2 bare 송수신 59.927/52.467 ns, Cyclone 39.231/45.770 ns. 이전 러너와 CPU 모델이 달라 절대 차이의 원인을 단정하지 않는다. DCR-779는 공통 IDL에 TrackData를 추가하고 중복된 런타임 선언을 제거했다. 응용 Actions 통과 후 vendors를 실행한다. Core 508825bf, B18 유지, B28 IN_PROGRESS, AR-008 PARTIAL, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · DCR-778 선택 시험 통과 · 벤더 결과 사용자 확인

[실행 52412860485](https://github.com/ryudegel/dds-xtypes/actions/runs/52412860485) 대상은 [XTypes 1143501c](https://github.com/ryudegel/dds-xtypes/commit/1143501cd2449832170e4ab084fa1394e52cbfe5)와 [Core 508825bf](https://github.com/ryudegel/dds-cdr/commit/b683fa333ba33c096bf668f4371b70cfc4f7d453)다. [Ubuntu](https://github.com/ryudegel/dds-xtypes/actions/runs/52412860485/job/162129060222)와 [Windows](https://github.com/ryudegel/dds-xtypes/actions/runs/52412860485/job/162129060257)의 Release archive ON에서 각각 cdr_value, primitive_collection_decode_test, native_dynamic_codec_test, native_final_aggregate_codec_test 4/4 통과. [벤더 비교](https://github.com/ryudegel/dds-xtypes/actions/runs/52412860485/job/162133933408)는 양쪽 통과 후 시작했다. 사용자 요청으로 최종 결과 조회를 중단했다. 새 실행 없이 이 실행의 결과를 우선 반영한다. 전체 CI, 별도 application, Shapes 및 sanitizer 재실행 없음. 직전 전체 기준 52401255910 유지.

다음은 52411872564 대비 혼합형 3필드, Int32 1/8/9/32/128 및 GNSS·IMU·배터리의 같은 러너 내 시간 비율과 회귀 확인이다. B28 IN_PROGRESS, B18 유지, B32 HOLD, AR-008 PARTIAL, 009b HOLD, 제품 NO-GO. 아래 대기 표시는 이전 기록이다.

## 2026-12-29 · DCR-778 · 혼합 기본형 송수신

[설계와 검증 범위](design/r2_3/HOT_PATH_DCR768.ko.md). DCR-776 [선택 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52406333117) 성공. DCR-777 [벤더 비교](https://github.com/ryudegel/dds-xtypes/actions/runs/52411872564) 성공, 기본 22/28, 기존 확장 79/112, GNSS·IMU·배터리 28/36 우세. DCR-778은 Core 508825bf로 3개 pin을 갱신했다. Linux·Windows ON에서 Core cdr_value와 기존 코덱 3종 성공 후 벤더 비교 예정. B28 IN_PROGRESS / B18 유지 / AR-008 PARTIAL / 009b HOLD / B32 HOLD / 제품 NO-GO. 아래 기록은 이전 시점이다.

## 2026-12-29 · DCR-777 · B28 IN_PROGRESS

[실행 52406333117](https://github.com/ryudegel/dds-xtypes/actions/runs/52406333117)은 DCR-776 소스 d164efdd81a34c3840881ec065a68dc07b0e0bf5의 codecs-then-vendors다. gate 성공, Linux·Windows ON 코덱 3종 이후 벤더 조건부 실행. 결과 확인은 사용자 담당이다. DCR-777 [응용 표본](benchmarks/README.ko.md)은 이 실행에 포함되지 않고 미검증이다. 선행 결과 확인 후 실패를 먼저 수정하고 성공 시 최신 HEAD의 vendors만 선택한다. Core 15102fd8, B18 유지, B32 HOLD, 제품 NO-GO.

## DCR-776 · 2026-12-29

[변경 근거](design/r2_3/HOT_PATH_DCR768.ko.md). B28 IN_PROGRESS. 필드 입력 및 고정 Int32 송수신 구현. 실행 대상은 d164efdd다. 아래 DCR-774는 변경 전 기준이다.

# DDS XTypes R2.3 새 채팅 인계 · 2026-12-29

저장소 [ryudegel/dds-xtypes](https://github.com/ryudegel/dds-xtypes), 활성 브랜치 `xtypes-redesign-r2-1-impl-wire`. 먼저 GitHub의 활성 브랜치 HEAD를 조회한다. 이 인계 문서가 들어간 커밋은 문서와 원장만 변경했다. 이후 커밋이 있으면 그 내용을 우선한다. 이전 채팅이나 임시 작업 디렉터리에 의존하지 않는다.

## 바로 이어서 할 일

1. [DCR-774 전체 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52401255910)과 벤더 시험은 모두 성공했다. 새 HEAD와 이후 실행 유무를 확인하고 이미 성공한 작업은 반복하지 않는다.
2. [벤더 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52401257382)의 vendor-comparison-linux 아티팩트에서 comparison.md, matrix.md 및 CSV를 대조한다. 새 개발 우선순위는 **DynamicData 고정형 송수신에서 Cyclone 런타임 기술자와의 시간 차이를 줄이는 것**이다. 동일한 bare 본문을 기준으로 계획 조회, 필드 접근, Core 처리, 수신 후보 검증·반영 비용을 분리한다.
3. [DynamicCodec.cpp](adapters/dds_cdr/DynamicCodec.cpp)의 WirePlan 컴파일 및 DynamicEncoder::encode_sample, [DynamicDecode.cpp](adapters/dds_cdr/DynamicDecode.cpp)의 고정 루트 수신, [NativeDataAccess.cpp](src/NativeDataAccess.cpp)의 commit_decoded_scalars를 함수별로 대조한다. 8필드 이하와 9필드 이상 경로의 차이를 반드시 조사한다. 반복 비용이 확인된 곳부터 구현하고 예산, 실패 시 값·revision 보존, 비정상 입력 회귀 시험을 추가한다. 성능 이득을 측정 전에 확정하지 않는다.
4. 다음 설계 변경 번호는 원장 끝을 다시 확인해 정한다. 인계 시점 마지막 번호는 DCR-775다. 실제 변경 내용과 사유를 설계, DCR, 배치 상태, 인계 문서에 기록한다. 활성 브랜치에 non-force로 커밋하고 메시지에 [skip ci]를 넣는다. 원격 HEAD와 파일을 재확인한다.

## 기준 커밋과 시험 근거

| 구분 | 기준 |
|---|---|
| 소스 DCR-774 | [7486324d](https://github.com/ryudegel/dds-xtypes/commit/7486324d9d2c745bf70371423481a1ad7ba69837) |
| 전체·벤더 실행 대상 | [41a17c34](https://github.com/ryudegel/dds-xtypes/commit/41a17c34e5f851de335596220255f9af4d00ee11) |
| Actions 변경 DCR-775 | [6dca9247](https://github.com/ryudegel/dds-xtypes/commit/6dca924779380b866fb370a94aac826683c29166) · 신규 선택 실행은 아직 미검증 |
| DDS-CDR Core | [15102fd8](https://github.com/ryudegel/dds-cdr/commit/15102fd86e9c7baf4edd62936e40aa9d4d002b79) · xtypes-r23-scalar-performance |

Linux와 Windows의 archive ON/OFF 네 구성 모두 빌드 성공, 각각 CTest 161/161 통과. Shapes 성공. 이전 Windows C4244·C4127 문제는 이 실행에서 재발하지 않았다. [응용 성능](https://github.com/ryudegel/dds-xtypes/actions/runs/52401255910/job/162102462518)도 성공했다. XCDR2 기본 3필드의 송신·수신 평균은 Static 15.70·8.11 ns, Dynamic 55.36·77.04 ns였다. 벤더 실행과 다른 러너의 측정값이다. DCR-775에서 추가한 실행 방식의 성공 여부는 별도로 확인해야 한다.

벤더 실행 성공. 5회 평균의 중앙값 기준 기본 23/28, 확장 XCDR1 30/56 및 XCDR2 29/56 우세. 확장 Fast DDS DynamicData 33/40, Cyclone 런타임 0/40, 고정 배열 송신 14/16 및 수신 12/16 우세다. 확장 Cyclone의 필드 입력 및 왕복에는 직접 메모리 저장이 포함되므로 API 동등 비교에서 제외해 해석한다.

| XCDR2 3필드, ns/sample | 우리 송신 | 상대 송신 | 우리 수신 | 상대 수신 |
|---|---:|---:|---:|---:|
| Static / Fast CDR | 28.712 | 43.662 | 12.301 | 26.612 |
| Static / Cyclone | 28.712 | 37.248 | 12.301 | 38.035 |
| Dynamic RTPS / Fast DDS | 167.420 | 253.080 | 161.478 | 275.344 |
| Dynamic bare / Cyclone runtime | 124.478 | 37.233 | 151.693 | 38.095 |

두 벤더보다 높은 성능이 목표다. 공유 러너 간 절대 시간 차이에 주의하고 같은 실행의 비율을 우선한다. 기본 3필드와 확장 1·8·9·32·128필드, 64 B·1 KiB·64 KiB·1 MiB를 유지한다. 예제는 기존 것을 보존하고 추가한다. 출력 재사용은 신규 할당 기준과 따로 보고한다.

## 사용자 결정과 검증 절차

- 성능 변경은 같은 로컬 CPU와 빌드 조건에서 기준본과 후보를 교대로 반복 측정한다. 개선과 관련 기능시험 통과를 확인한 뒤 main에 [skip ci]로 non-force 커밋하고 GitHub Actions에서 관련 시험 성공 후 벤더를 비교한다. 영향받은 대상만 먼저 실행하고 성공한 뒤 필요한 후속 시험을 진행한다. 전체 CI와 벤더를 동시에 요청하지 않는다. 실행 결과 확인을 사용자가 맡겠다고 하면 새 실행 링크까지 전달한다.
- [워크플로](.github/workflows/xtypes-r23-verification.yml)의 활성 HEAD 전체 SHA를 사용한다. Windows 배열 한정은 `verify-windows-array-r23-<SHA>`, 관련 코덱 3종 Linux·Windows ON은 `verify-codecs-r23-<SHA>`, 이들 통과 후 벤더까지 필요한 경우 `verify-codecs-then-vendors-r23-<SHA>` 하나만 생성한다. 기존 응용·벤더·전체는 각각 `verify-app-r23-<SHA>`, `verify-vendors-r23-<SHA>`, `verify-r23-<SHA>`다. 전체는 영향 범위가 넓을 때 선택한다.
- OMG DDS-XTypes 1.3과 프로젝트 등록 표준 문서, 최신 저장소를 기준으로 한다. Core 엔진을 재사용하고 main, DynamicType, canonical 계약과 기존 핀을 보호한다. Core 최적화는 필요 시 별도 성능 브랜치에서 근거를 남기고 핀 변경을 명시한다. 범용 XTypes와 CDR 명칭을 쓴다. 같은 기능의 헤더·구현 파일은 현황 집계 시 하나로 센다.
- B01~B27 중 B06 HOLD(1.3 Bitset 샘플 전송 미지원), B18 PARTIAL(사용자 요청으로 현 상태 유지), 나머지 IMPLEMENTED. H13-1~3, H15-1, H18-1 기존 결정 유지. B28 IN_PROGRESS, B29~B33 HOLD. 성능 측정 성공으로 B32나 제품 승인을 선언하지 않는다. AR-008 PARTIAL / 009b HOLD / 제품 NO-GO 유지.

## 우선 읽을 자료

[AGENTS](AGENTS.md) · [RESUME](RESUME.md) · [HANDOFF](HANDOFF.md) · [체크포인트](CURRENT_CHECKPOINT.ko.md) · [개발 계획](DEVELOPMENT_BATCH_PLAN.ko.md) · [상태 원장](DEVELOPMENT_BATCH_STATUS.tsv) · [DCR](design/r2_3/DESIGN_CHANGE_REGISTER_R23.tsv) · [아키텍처](ARCHITECTURE.md) · [성능 변경 근거](design/r2_3/HOT_PATH_DCR768.ko.md) · [AR-008](design/r2_3/AR_008_GEMINI_FINAL_168.ko.md) · [B11~16](design/r2_3/B11_B16_DCR638.ko.md)
