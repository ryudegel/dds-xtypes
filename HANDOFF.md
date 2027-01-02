## 2027-01-02 · DDS XTypes v2.4.0 · B60 배포 준비

[B60 배포 기록](design/r2_4/B60.ko.md) · [B59 패키지와 검증 범위](design/r2_4/B59.ko.md) · [B58 결과와 원본 증적](design/r2_4/B58.ko.md) · [B55 후보 구성](design/r2_4/B55.ko.md) · [B56 #104](https://github.com/ryudegel/dds-xtypes/actions/runs/53234626953) · [B57 #105](https://github.com/ryudegel/dds-xtypes/actions/runs/53239466697)

두 시험은 `release/xtypes-v2.4.0-rc.1`의 `daa6eb0015d5419a65d68b5e7d22867d9bf0124f`와 순수 C++17 DDS CDR `cc73df350accb257f7ae67bb81c49b812f474cde`로 통과했다. 문서 커밋은 시험 대상에서 구분한다. B53 대비 SDK 경고는 두 OS 모두 0/27이다. 벤더 비교에서 우세와 유사의 합은 Linux 289/404, Windows 346/404다. `59d09176` 대비 지연 경고 95건은 유지하며 사용자 결정으로 추가 원인 분석은 생략한다.

[B59 추가 검증](https://github.com/ryudegel/dds-xtypes/actions/runs/53272668705)에서 Windows 예제 스크립트와 Windows·Linux CMake Release 및 CTest가 통과했다. 검증한 B59 패키지 커밋은 `3f6556e808f76aefce1aaefbd096b693d53f05b0`이다. B60은 라이브러리, 공개 헤더, 입력 파일, 예제와 라이선스를 그대로 두고 배포용 버전 표기와 문서, [체크섬](release/b60/SHA256SUMS.txt)을 갱신했다. B06 Bitset 샘플 전송 미지원, B31 제약, 독립 검토 면제 결정을 유지한다. B33 최종 승인과 B60 병합·태그·공개 범위는 저장소 관리자의 결정을 따른다.

### 이전 기록

## 2027-01-02 · B54 후속 · Clang C++17 단독 재시험

[B54 #11](https://github.com/ryudegel/dds-xtypes/actions/runs/53145997524)에서 Linux·Windows SDK, CRT, 메모리, UMAA가 통과했다. B53 대비 SDK 측정은 플랫폼당 27개 지표에서 경고가 없었다. 정적·공유 라이브러리 간 비교 경고는 플랫폼당 4건으로 구분한다. [Clang 작업](https://github.com/ryudegel/dds-xtypes/actions/runs/53145997524/job/164574198079)은 시험용 `Select::discriminator_key` 미사용 경고로 중단됐다.

`0610a12d`의 제품 코드와 경고 설정은 유지했다. `static_evolution_test`에서 복원한 유니온의 키 크기가 판별자 크기와 같은지 18개 조합으로 검사한다. 로컬 libclang 19에서 진단 1건이 해소됐고 GCC 14 실행이 통과했다. `[r24-clang-only]`로 시작하는 커밋은 Clang 작업만 실행하며 `[r24-regression]` 전체 회귀 표시가 우선한다. 새 실행 결과는 사용자가 확인한다. 베이스라인과 main 병합은 보류한다.

## 2027-01-01 · B54 · Clang C++17과 분할 XML

[수정·회귀시험](design/r2_4/B54.ko.md) · [로컬 측정 원자료](design/r2_4/b54-pairs.csv)

개발 브랜치 `ci/xtypes-r24-shared`의 B53 `36062b99`에서 시작했다. Clang C++17의 구조적 바인딩 캡처와 map 키 예약 오류를 수정했다. 로컬 XML 로더의 경로 제한과 공개 API는 유지했다. 분할 XML의 의존 파일 배치를 보완하고 중복 토큰화를 없앴다. 기존 B53 Linux SO로 UMAA 397개 토픽을 읽어 OMG·RTI 각각 231개에서 397개까지 성공했다. GCC 네이티브 회귀 9개와 Python 생성기 검사가 통과했다.

사용자가 B54 Actions에서 양 플랫폼 SDK, Clang, 메모리, UMAA 교차 읽기 및 B53 대비 성능을 확인한다. OMG XSD 검증은 제외했다. B53 기본 실행에는 벤더 비교가 빠졌다. 별도 벤더 결과와 후속 시험 결과를 모두 취합한 뒤 베이스라인을 작성한다. main 병합과 배포는 보류한다.

## 2027-01-01 · B53 · Windows SDK 경로와 XCDR 측정

[설계·검증](design/r2_4/B53.ko.md) · [측정 원자료](design/r2_4/b53-wire.csv) · [사용자](docs/manual/XTypes-User-R2.4.ko.html) · [개발자](docs/manual/XTypes-Developer-R2.4.ko.html)

[B52 #9](https://github.com/ryudegel/dds-xtypes/actions/runs/53121650442)의 Linux 전수·LSan과 Debug CRT는 성공했다. Windows Release는 `PREVIOUS_SDK`의 역슬래시 해석 오류로 구성 단계에서 중단됐다. B53은 `release/CMakeLists.txt`에서 두 SDK 경로를 정규화하고 혼합 경로 회귀시험을 추가했다. Linux 내부 170개와 SDK 소비자 20개가 통과했다. Windows 대상에서는 20개 소비자 객체의 생성과 빌드 규칙을 확인했다.

B53 Actions는 사용자가 직접 확인한다. Windows의 `Compile against extracted SDK only` 단계와 이전 헤더 소비자 5개, 실제 DLL 로드와 Release 힙, 별도 Debug CRT, Linux LSan, 전수시험과 성능 경고를 확인한다. 추가 비교는 Linux에서 `sdk_public_static`을 빌드한 뒤 `release/measure_wire.py`로 실행한다. 벤더 재시험, 독립 리뷰, main 병합은 제외했다.

## 2027-01-01 · B52 · 키 주석과 SDK 설치 검증

[설계·시험 결과](design/r2_4/B52.ko.md) · [측정 원자료](design/r2_4/b52-pairs.csv) · [사용자 매뉴얼](docs/manual/XTypes-User-R2.4.ko.html) · [개발자 매뉴얼](docs/manual/XTypes-Developer-R2.4.ko.html)

B52는 `ScopeDefaults.hpp`의 불리언 주석을 네 상태로 저장한다. 키 충돌 검사를 완화하지 않았다. 패키저는 Linux 설치본의 두 상대 링크를 각각 확인하고 설치본과 ZIP 추출본을 현재 파일 내용으로 대조한다. GCC 14.2 Linux에서 내부 170개와 추출본 SDK 20개, 설치 검사 9개를 통과했다.

사용자가 Actions를 직접 확인한다. B51의 실패 또는 경고와 같은 현상인지 확인하려면 작업명, 실패 단계 또는 경고 항목과 측정값이 필요하다. 로컬 LSan은 양성 대조에서 스레드 검사 권한 문제로 중단됐다. Linux 137 B 양성 대조와 SDK LSan, Windows 버전·DLL·Release 힙·Debug CRT, 양 플랫폼 전체 시험 및 측정 결과를 출하 전에 확인한다. 벤더 재시험, 독립 리뷰, main 병합은 진행하지 않았다.

## 2027-01-01 · B43–B51 · 공개 SDK와 XML · b5262965

[설계·측정·잔여 확인](design/r2_4/B43_B51.ko.md) · [사용자 매뉴얼](docs/manual/XTypes-User-R2.4.ko.html) · [개발자 매뉴얼](docs/manual/XTypes-Developer-R2.4.ko.html)

컬렉션·유니언·이동 후 상태와 템플릿 처리를 수정했다. ParserContext로 기존 파서 함수 6개를 사용하고 승인 헤더 21개와 라이브러리 및 고지만 배포한다. Linux 신규 소비자 15개, 이전 바이너리 14개와 이전 헤더 재빌드 5개가 통과했다. 기존 심벌 420개를 유지했고 UMAA 858개 타입 경로와 생성, 397개 토픽 두 구성의 전송 12,704건을 확인했다. 사용자가 Actions를 직접 확인한다. 워크플로의 후보 ZIP은 해당 플랫폼 내부 시험 후에 게시된다. 별도 CRT 작업과 성능 경고를 확인한 후에 출하 여부를 정한다. main 병합과 타 벤더 재시험은 수행하지 않았다.

## 2027-01-01 · 내장 XML 리더 · 53b8b3a6

[설계·측정·시험](design/r2_4/XML_READER.ko.md). 외부 XML 설치 및 링크 제거. 기존 팩토리 유지, SDK에 load_xml_document와 load_xml_file 추가. Linux 소비자 14개와 XML 통합·스트레스 통과. 60쌍씩 측정한 XML 파싱 및 타입 생성 시간 중앙값이 쌍별로 9.39~24.15% 감소했다. Windows와 Actions 판정은 사용자 확인 대기. 개발 브랜치 유지.

## 2027-01-01 · R2.4 공유 SDK 후보 · B34–B42

개발 브랜치 ci/xtypes-r24-shared, 코드 34fe7c08. [설계 및 검증 범위](design/r2_4/SHARED_SDK.ko.md) · [사용자](docs/manual/XTypes-User-R2.4.ko.html) · [유지보수](docs/manual/XTypes-Developer-R2.4.ko.html). HTML은 내려받아 브라우저로 연다. 사용자 배포 ZIP에는 개발자 문서와 소스를 포함하지 않는다.

로컬 SO는 UMAA 경로·생성 858/858, 397개 토픽 전송 12,704/12,704 통과. 정적 대비 27개 중 26개 시간 감소, 단일 필드 IDL 파싱·빌드 +0.353%. Windows 할당 실패 주입은 내부 시험 DLL에 한정했다. 최종 DLL·SO 소비자, 내부 전수, LSan 및 CRT 결과는 사용자 확인 대기다. main 병합 및 공개 설정 변경은 수행하지 않았다.

## 2027-01-02 · 공개 명칭 정리

소스 고지와 문서의 제품명을 중립 표기로 정리했다. 저작권자 ryudegel, 허용 범위, 제3자 조건, 기존 허가와 커밋 이력은 유지했다. SPDX 식별자는 `LicenseRef-ryudegel-Proprietary`로 통일했다.

## 2027-01-01 · ryudegel 라이선스 1.0

공개 상태에서 개인 비상업 학습을 허용하고 제품 편입·상업 이용·재배포는 별도 서면 허가 대상으로 정했다. 기존 허가와 제3자 조건은 보존한다. LICENSE 및 THIRD_PARTY_NOTICES.md 참조. 이번 변경은 라이선스 고지와 설치 범위에 한정한다. Windows 및 전수 시험은 수행하지 않았다. 기존 개발·검증 계획은 그대로 유지한다.

Linux에서 xtypes_idlgen 단독 설치본의 고지 4개와 원문 일치를 확인했다. 기존 MIT 본문은 이전 허가 기록으로 보존한다.

## 2026-12-31 · DCR-938 · IDL 타입 경로 검색

[구현 및 로컬 실측](design/r2_3/IDL_INDEX_938.ko.md). ebda5b8f 기반 IdlTypeIndex 추가. UMAA 594개 IDL의 858개 선언 경로와 기존 공개 API 생성 결과 모두 일치. 다음 확인은 설치본 헤더와 CMake 대상 빌드다. B06·B18, B32 HOLD 및 기존 Core 설정 유지.

## 2026-12-31 · DCR-937 · 동적 타입 입력 조사 및 Standard 요청

[조사 기록](design/r2_3/DYNAMIC_INPUTS_937.ko.md) 참조. 66a0d90a의 UMAA #48과 설치본 #2 성공. #102는 결합 IDL을 사용했다. DCR-936 기반 양 OS 신규 드라이버 비교를 요청하며 결과는 미확정이다. 다음 확인은 compiled SHA와 OS별 비교 결과다. B06·B18, B32 HOLD 및 Core 고정 유지.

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

[실행 52412860485](https://github.com/ryudegel/dds-xtypes/actions/runs/52412860485) 대상은 [XTypes 1143501c](https://github.com/ryudegel/dds-xtypes/commit/1143501cd2449832170e4ab084fa1394e52cbfe5)와 [Core 508825bf](https://github.com/ryudegel/dds-cdr/commit/508825bf92277186a66655f4fc8790d3aca422ed)다. [Ubuntu](https://github.com/ryudegel/dds-xtypes/actions/runs/52412860485/job/162129060222)와 [Windows](https://github.com/ryudegel/dds-xtypes/actions/runs/52412860485/job/162129060257)의 Release archive ON에서 각각 cdr_value, primitive_collection_decode_test, native_dynamic_codec_test, native_final_aggregate_codec_test 4/4 통과. [벤더 비교](https://github.com/ryudegel/dds-xtypes/actions/runs/52412860485/job/162133933408)는 양쪽 통과 후 시작했다. 사용자 요청으로 최종 결과 조회를 중단했다. 새 실행 없이 이 실행의 결과를 우선 반영한다. 전체 CI, 별도 application, Shapes 및 sanitizer 재실행 없음. 직전 전체 기준 52401255910 유지.

다음은 52411872564 대비 혼합형 3필드, Int32 1/8/9/32/128 및 GNSS·IMU·배터리의 같은 러너 내 시간 비율과 회귀 확인이다. B28 IN_PROGRESS, B18 유지, B32 HOLD, AR-008 PARTIAL, 009b HOLD, 제품 NO-GO. 아래 대기 표시는 이전 기록이다.

## 2026-12-29 · DCR-778 · 혼합 기본형 송수신

[설계와 검증 범위](design/r2_3/HOT_PATH_DCR768.ko.md). DCR-776 [선택 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52406333117) 성공. DCR-777 [벤더 비교](https://github.com/ryudegel/dds-xtypes/actions/runs/52411872564) 성공, 기본 22/28, 기존 확장 79/112, GNSS·IMU·배터리 28/36 우세. DCR-778은 Core 508825bf로 3개 pin을 갱신했다. Linux·Windows ON에서 Core cdr_value와 기존 코덱 3종 성공 후 벤더 비교 예정. B28 IN_PROGRESS / B18 유지 / AR-008 PARTIAL / 009b HOLD / B32 HOLD / 제품 NO-GO. 아래 기록은 이전 시점이다.

## 2026-12-29 · DCR-777 · B28 IN_PROGRESS

[실행 52406333117](https://github.com/ryudegel/dds-xtypes/actions/runs/52406333117)은 DCR-776 소스 d164efdd81a34c3840881ec065a68dc07b0e0bf5의 codecs-then-vendors다. gate 성공, Linux·Windows ON 코덱 3종 이후 벤더 조건부 실행. 결과 확인은 사용자 담당이다. DCR-777 [응용 표본](benchmarks/README.ko.md)은 이 실행에 포함되지 않고 미검증이다. 선행 결과 확인 후 실패를 먼저 수정하고 성공 시 최신 HEAD의 vendors만 선택한다. Core 15102fd8, B18 유지, B32 HOLD, 제품 NO-GO.

## 2026-12-29 · 새 채팅 시작점

[최신 인계와 다음 작업](NEXT_CHAT.ko.md). DCR-774 전체·벤더 실행 완료. Linux와 Windows ON/OFF 네 구성 각각 161/161 통과, Shapes와 응용 성능 성공. 벤더 기본 23/28, 확장 59/112 우세. 다음은 DynamicData 고정형 송수신과 Cyclone 런타임 경로 비교다. DCR-775 선택 실행은 아직 미검증이며 빌드와 시험은 GitHub Actions에서만 순차 진행한다. 아래 이전 진행 중 표시는 당시 기록이다.

## 2026-12-29 · DCR-775 · GitHub Actions 단계별 실행

사용자 지시에 따라 빌드·시험은 GitHub Actions에서 수행한다. 변경에 해당하는 빌드와 시험을 먼저 실행하고 성공 후 필요한 후속 작업만 시작한다. 같은 변경의 전체 검증과 벤더 비교를 동시에 요청하지 않는다. [실행 설정](.github/workflows/xtypes-r23-verification.yml).

- windows-array는 Windows archive ON에서 primitive_collection_decode_test만 빌드·실행한다.
- codecs는 Linux와 Windows archive ON에서 위 시험과 native_dynamic_codec_test, native_final_aggregate_codec_test를 실행한다.
- codecs-then-vendors는 codecs 두 구성이 모두 성공한 경우에만 벤더 비교를 이어서 실행한다. 실패·취소 시 후속 시험을 건너뛴다.
- 각 범위는 verify-범위-r23-전체SHA 브랜치로 선택한다. 기존 application, vendors, full과 기존 브랜치 명칭은 유지한다. 전체 CI는 영향 범위가 넓을 때만 사용한다.

DCR-774 [전체 CI](https://github.com/ryudegel/dds-xtypes/actions/runs/52401255910)와 [벤더 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52401257382)은 기존 설정으로 시작했다. B28 검증 대상은 7486324d로 유지한다. 새로운 범위의 실제 동작은 다음 해당 실행에서 확인한다. AR-008 PARTIAL / 009b HOLD / B32 HOLD / 제품 NO-GO 유지.

## 2026-12-29 · DCR-774 · Windows 상수 분기와 배열·동적 송신

[구현](https://github.com/ryudegel/dds-xtypes/commit/7486324d9d2c745bf70371423481a1ad7ba69837) · [설계 변경과 측정](design/r2_3/HOT_PATH_DCR768.ko.md). MSVC C4127 발생 지점을 컴파일 시점에 분기한다. 1바이트 고정 배열 송신과 동적 고정 필드 처리를 단순화했다. 로컬 배열·스칼라 집중 시험 통과. 다음은 Windows 빌드 복구와 전체·벤더 CI 결과 확인이다. B18 및 Core 15102fd8 유지. AR-008 PARTIAL / 009b HOLD / B32 HOLD / 제품 NO-GO.

## 2026-12-28 · DCR-773 · Windows 시험 코드 수정과 배열 수신

[구현](https://github.com/ryudegel/dds-xtypes/commit/153520b810abd19a1bb4cbf6608d78239b973f98) · [변경 근거와 측정](design/r2_3/HOT_PATH_DCR768.ko.md). MSVC C4244 발생 지점의 바이트 타입을 명시했다. 고정 기본형 배열은 전체 검사 후 대상에 직접 쓰며 기존 논리 예산을 유지한다. 동적 필드 조회는 node_spec을 재사용한다. 로컬 배열 집중 시험 Release 및 ASan/UBSan 통과. 다음은 Windows 빌드 복구와 전체 CI 및 벤더 결과 확인이다. Core 15102fd8 유지. B18 유지. AR-008 PARTIAL / 009b HOLD / B32 HOLD / 제품 NO-GO.

## 2026-12-28 · DCR-772 · 정적 고정형 송수신 레이아웃 공유

[구현](https://github.com/ryudegel/dds-xtypes/commit/2f470e046f6f7c95c48896de39be97c297af2aab) · [설계 변경 근거와 측정](design/r2_3/HOT_PATH_DCR768.ko.md) · [Core](https://github.com/ryudegel/dds-cdr/commit/15102fd86e9c7baf4edd62936e40aa9d4d002b79). 기본 출력은 새 벡터에 쓰고 ReusableEncoder는 기존 출력 용량을 사용한다. 네이티브 순서의 고정 스칼라 FINAL에 한정한다. Linux 로컬에서 두 출력 경로를 예상 바이트 16,384건과 대조했다. 다음은 Linux/Windows 전체와 벤더 CI 결과 확인이다. B18 유지. AR-008 PARTIAL / 009b HOLD / B32 HOLD / 제품 NO-GO.

## 2026-12-28 · DCR-771 · 고정형 수신과 샘플별 벤더 비교

[구현](https://github.com/ryudegel/dds-xtypes/commit/96717fa6dcada0513755d9b03643b80a9515fee7) · [변경 이유와 측정 근거](design/r2_3/HOT_PATH_DCR768.ko.md) · [Core 후보](https://github.com/ryudegel/dds-cdr/commit/8ebe96b9aacfc687ea880626dc5c4a283a39dc61). 정적 수신에 Core 오프셋을 재사용하고 고정형 입력에서 할당자 조회를 줄였다. 기존 예제와 28개 목표를 유지하고 동적 필드 수와 정적 배열 크기에 따른 비교 112개를 별도로 추가했다. 로컬 XTypes 관련 시험 6종 통과. 다음은 Linux/Windows 전체 CI와 벤더 결과 확인이다. B18 유지. AR-008 PARTIAL / 009b HOLD / B32 HOLD / 제품 NO-GO.

## 2026-12-28 · DCR-770 · 정적 독립 빌드 복구와 고정형 송신 비용 절감

[구현](https://github.com/ryudegel/dds-xtypes/commit/2c518e55e9494be9b41e514984431a20d007b65c) · [Union과 Appendable 호출부](https://github.com/ryudegel/dds-xtypes/commit/e95afa21dd8b6fb84465dfd6814736f10298051d) · [변경 근거와 측정](design/r2_3/HOT_PATH_DCR768.ko.md). 정적 모듈의 DAT 의존을 제거하고 단일 멤버 입력과 고정형 TX에서 반복 조회를 줄였다. 정적 재사용은 별도 참고 행으로만 측정한다. Core pin은 214d2103이다. 전체 및 벤더 CI 대기. AR-008 PARTIAL / 009b HOLD / B32 HOLD / 제품 NO-GO 유지.

## 2026-12-28 · DCR-769 · 샘플 처리 설계와 구현 대조

[변경 전후와 선택 근거](design/r2_3/HOT_PATH_DCR768.ko.md) · [아키텍처](ARCHITECTURE.md). DCR-765~768의 고정형 크기 계산, Core pin, 값 입력, 송수신 경로를 대조했다. 소형 동적 수신은 StagedWrite 생성 대신 지역 후보를 검증해 반영한다. 실패 시 기존 값 보존은 유지한다. 기본 API의 부분 쓰기 허용은 미채택이다. 설계 기록만 변경했으며 제품 소스는 f043bda4다. [전체 CI](https://github.com/ryudegel/dds-xtypes/actions/runs/52276765944) 및 [벤더 비교](https://github.com/ryudegel/dds-xtypes/actions/runs/52276768506)의 대상은 62bb9342다. AR-008 PARTIAL / 009b HOLD / B32 HOLD / 제품 NO-GO 유지.

## 2026-12-28 · DCR-768 · FINAL 기본형 샘플 처리

[동작 계약, Gemini 제안별 판단 및 실측](design/r2_3/HOT_PATH_DCR768.ko.md). f043bda4에서 필수 기본형만 있는 조밀한 FINAL 루트의 크기를 Core로 미리 계산하고 8필드 이하 수신에 스택 후보를 쓴다. 정적 송신 버퍼 재사용은 선택 경로다. 기존 실패 시 원본 보존, 수신 검증, canonical 및 Core pin 유지. Linux 관련 시험 6개와 별도 ASan/UBSan 집중 시험 통과. ptrace에서 LSan 미확인. 전체 CI 및 벤더 재비교 대기. AR-008 PARTIAL, 009b HOLD, B32 HOLD, 제품 NO-GO 유지.

## 2026-12-28 · DCR-767 · DynamicData 기본형 입력 비용 절감

[이전 벤더 시험](https://github.com/ryudegel/dds-xtypes/actions/runs/52242446755)에서 XCDR2 동적 프레임 3필드 입력은 260.510 ns, Fast DDS는 66.627 ns였다. 89c74472에서 NativeData::write_field_value의 고정형 선언 재조회와 중복 폭·종류 검사를 줄였다. FixedScalarStorage::prepare는 일반 기본형을 AnnotationValue로 변환하지 않고 저장한다. [DDS-XTypes 1.3](https://www.omg.org/spec/DDS-XTypes/1.3/PDF) §7.5.2.11.1과 Annex C의 멤버 및 타입 계약을 유지한다. 응용 의미는 응용SW가 판단한다. 넓은 정수 전달형의 축소 범위, Char16, enum, bitmask, 예산, 실패 시 원본 보존 및 수신 검증은 유지한다.

Linux 로컬 관련 시험 6개 통과. application_latency.cpp, CPU 2 고정, 변경 전후 10회씩 순서 교대, 256개 배치 p50의 중앙값으로 동적 3필드 입력 XCDR1 121.37 → 84.86 ns, XCDR2 119.99 → 84.68 ns. 벤더 CI와 별도 측정이다. 벤더 재비교 대기. B32 HOLD, AR-008 PARTIAL, 009b HOLD, 제품 NO-GO 유지.

## 2026-12-28 · DCR-766 · DDS-CDR 스칼라 경로 최적화 후보

[이전 벤더 CI 52241379708](https://github.com/ryudegel/dds-xtypes/actions/runs/52241379708)는 DCR-765 및 이전 Core로 실행 성공, 직접 비교 28건 목표 미달, 참고 4건이다. XCDR2 정적 직렬화 49.819 ns, Fast-CDR 27.944 ns, 동적 프레임 직렬화 362.690 ns, Fast DDS 249.478 ns였다. 러너 간 절대 시간 차이를 변경 효과로 단정하지 않는다.

사용자 승인에 따라 dds-cdr의 별도 xtypes-r23-scalar-performance 브랜치에서 고정 폭 복사, 1바이트 append, 읽기 범위 조회, 정렬 계산을 최적화했다. Core main은 변경하지 않았다. 9816a5d6에서 XTypes 빌드·응용·벤더 CI의 Core pin을 f9363e7a68124da5746da2ca1a2cc6383116c353에서 9bf67f579e0abb821f5bec50bad4392ba93e4fac로 변경했다. 문제 발생 시 세 경로를 함께 이전 SHA로 복원한다.

- [Core 원본 및 재현 방법](https://github.com/ryudegel/dds-cdr/tree/1ea43a3dc4216c42c046117fe97c39baeadb796d/evidence/xtypes-r23-scalar). Linux GCC 14.2.0 기능 36개 및 XTypes 코덱 6개 통과, ASan+UBSan 6개 통과. ptrace 환경에서 LeakSanitizer는 실행 실패로 미확인.
- 고정 CPU에서 순서를 교대한 6회 스칼라 측정의 조건별 중앙값 평균은 쓰기 25.84 → 21.99 ns, 읽기 20.45 → 13.67 ns였다. 응용 전체 또는 벤더 대비 속도 개선은 새 CI에서 판정한다.

공통 직렬화 엔진 변경이므로 전체 및 벤더 CI 결과 확인 대기. B32 정식 판정 보류, AR-008 PARTIAL / 009b HOLD / 제품 NO-GO 유지.

## 2026-12-28 · DCR-765 · 정적 크기 계산 재사용과 동적 프레임 복사 제거

[벤더 기준 실행 52238656293](https://github.com/ryudegel/dds-xtypes/actions/runs/52238656293)은 실행 성공, 비교 28건 목표 미달, 참고 4건이다. cb460735에서 다음 두 경로를 변경했다.

- StaticFinalStructCodec::size는 최상위 필수 스칼라의 비구분 본문에 한해 Core CdrSizeCalculator 결과를 필드 구성과 XCDR 버전별로 재사용한다. 호출별 상한, 깊이, 작업량 검사는 유지한다. 중첩, 배열, optional, external, DHEADER 및 mutable 계산은 기존 경로를 사용한다.
- DynamicTypeSupport::serialize_framed는 DynamicEncoder::encode_sample에 프레임 조건을 전달한다. Core write_encapsulation이 설정한 원점에서 본문을 기록해 별도 본문 벡터와 전체 복사를 제거했다. 전체 길이가 한도를 초과하면 쓰기 전에 거부한다. 성공 경로의 본문 및 프레임 예산 차감, RTPS 종료 처리와 마지막 출력 교환을 유지한다. pinned Core 변경 없음.
- 로컬 Linux GCC C++17 직접 빌드에서 native_final_aggregate_codec_test, native_dynamic_codec_test, native_dynamic_codec_extended_test, native_text_codec_test, primitive_collection_decode_test, static_evolution_test 6건 통과. 초기 구버전 시험 2건의 실패는 HEAD 시험 소스 동기화 후 재실행으로 해소했다. 버전·엔디언 전환, 상한과 예산 부족, 잘못된 Boolean 및 실패 시 결과 보존 검사를 포함한다.

벤더 CI 재측정 전이며 속도 개선 폭과 목표 달성 여부는 미확정이다. B32 정식 판정 보류, AR-008 PARTIAL / 009b HOLD / 제품 NO-GO 유지.

## 2026-12-28 · DCR-764 · 벤더 비교 시험과 성능 목표

09e4c69c에서 [벤더 비교](benchmarks/README.ko.md)를 선택 경로로 추가했다. vendors 또는 verify-vendors-r23-<전체 SHA>로 요청한다. 기존 application, full과 분리하며 제품 target에는 벤더를 연결하지 않는다.

- XCDR1/2 FINAL Telemetry를 Fast-CDR 2.3.0, Fast DDS 3.2.2 DynamicData, Cyclone DDS 11.0.1 IDL 생성 및 런타임 타입 경로와 비교한다. Fast DDS 동적 비교는 양쪽 모두 4바이트 헤더를 포함한다. Cyclone 런타임은 descriptor 기반이며 직접 필드를 대입하므로 입력 및 왕복은 참고치다.
- 각 비교 가능한 항목에서 5회 평균 시간의 중앙값이 각 벤더보다 작아야 목표 달성이다. 같은 값은 미달이다. 미달과 실행 실패를 구분한다. 소형 고정형 하나의 결과를 다른 데이터나 플랫폼으로 일반화하지 않는다.
- 기존 응용 시험 [52235726554](https://github.com/ryudegel/dds-xtypes/actions/runs/52235726554)는 기능 2건 및 측정 16행 성공. 새 벤더 시험 컴파일과 결과는 대기 중이다.

B32 정식 판정 보류, AR-008 PARTIAL / 009b HOLD / 제품 NO-GO 유지.

## 2026-12-28 · DCR-763 · 변경 영향에 따른 CI 선택

795380a9부터 [응용 시험과 전체 시험](benchmarks/README.ko.md)을 구분한다. 매번 전체 CI를 실행하지 않는다. 변경에 직접 관련된 시험을 우선하고, 공통 코드·wire·공개 API·플랫폼·패키징 영향이 넓거나 불확실하면 전체 CI를 선택한다.

- application은 Ubuntu Release에서 생성된 정적 코드와 두 C++ 동적 바인딩의 기능시험을 통과한 후 응용 성능을 측정한다. 수동 실행 기본값이며 verify-app-r23-<전체 SHA>로도 요청한다.
- full은 기존 verify-r23-<전체 SHA> 경로로 Linux와 Windows의 archive ON/OFF와 Shapes를 모두 검사한 뒤 성능을 측정한다. 두 경로 모두 활성 HEAD와 B27 판정 확인을 유지한다.

응용 시험 통과만으로 전체 회귀시험이나 B32를 완료 처리하지 않는다. AR-008 PARTIAL / 009b HOLD / 제품 NO-GO 유지.

## 2026-12-28 · DCR-762 · 응용 성능시험 예산 분리

[실행 52231331554](https://github.com/ryudegel/dds-xtypes/actions/runs/52231331554)에서 gate, Shapes 및 Linux·Windows archive ON/OFF 각각 CTest 161/161 통과. XCDR1 Dynamic 역직렬화 측정에서 BudgetExceeded로 중단했다. 일부 출력은 정식 성능 결과로 사용하지 않는다.

81cd5665에서 256회가 공유하던 예산을 샘플별로 분리했다. DynamicDecoder::decode_sample의 Core 예약은 남은 steps와 items에 비례한다. 측정 전에 예산을 준비하며 한 샘플의 왕복 작업은 누적 차감을 유지한다. 실패 시 단계, 묶음, 샘플 및 잔여 예산을 출력한다. 제품 코드와 Core는 변경하지 않았다.

로컬 성능시험은 실행하지 않았다. 전체 CI 재실행 및 CSV 16개 측정 행 확인 대기. B32 정식 판정 보류, AR-008 PARTIAL / 009b HOLD / 제품 NO-GO 유지.

## 2026-12-28 · DCR-761 · B28 로컬 회귀시험 7/7 통과

사용자 승인 범위에서 [실행 52225102765](https://github.com/ryudegel/dds-xtypes/actions/runs/52225102765)의 실패 7종만 로컬 실행했다. 기준 33602b4b, Core f9363e7a68124da5746da2ca1a2cc6383116c353, Linux x86_64 GCC 14.2.0 C++17 -O0 -DNDEBUG 직접 빌드. 로컬 CMake가 없어 정식 구성과 XML 통합은 전체 CI에서 확인한다.

- 첫 실행 6/7. 5cdba97c에서 complete_xcdr2_test만 수정했다. 상속 ID 충돌과 enum 범위 밖 label은 Minimal 인코딩과 Complete import에서 거부되는지 확인한다. 정상 상속과 APPENDABLE/MUTABLE enum union은 원격 조회까지 확인한다.
- 기본 분기의 플래그는 두 Minimal 마스크가 불일치하므로 기본 정책의 투영 거부와 선언 근거가 있는 네이티브 기본 분기 도달성을 분리했다. DCR-622에 맞춰 external의 저장 방식과 원소 타입 불일치를 구분했다. 제품 코드 변경 없음.
- 최종 재실행에서 type_graph_draft_test, type_object_import_test, type_object_metadata_copy_test, traditional_public_consumer, minimal_xcdr2_test, complete_xcdr2_test, complete_binding_consumer 모두 종료 코드 0.

B28 IN_PROGRESS. 전체 CI 및 성능 측정 결과 미확정. B32 정식 판정 보류, AR-008 PARTIAL / 009b HOLD / 제품 NO-GO 유지.

## 2026-12-28 · DCR-760 · B28 익명 컬렉션 import 및 IDL 시험 수정

[실행 52225102765](https://github.com/ryudegel/dds-xtypes/actions/runs/52225102765)에서 gate, Shapes 및 네 구성의 빌드 성공. Linux와 Windows 모두 archive ON/OFF 각각 154/161 통과. application-performance는 선행 CTest 실패로 건너뛰었다. 수정 커밋 9953f678.

- DCR-759에서 보존한 익명 Complete 컬렉션 기록을 이름 전용 생성자에 전달해 5개 시험에서 collection declaration name 예외가 발생했다. Traditional consumer 121행도 같은 재귀 sequence import에 의존한다. TypeObjectImport에서 RetainedFormsTag를 지정하고 SCC 자식의 익명 기록과 부모의 기록 부재를 검사한다. 기존 이름 전용 생성자의 검증은 유지한다.
- type_graph_draft_test의 중첩 모듈 별칭을 LocalNumber로 변경했다. IDL 예약어 Local의 거부와 이전 결과 보존은 별도로 확인한다.

로컬 빌드·시험 없음. 재실행 결과는 사용자가 확인한다. B28 IN_PROGRESS, B32 정식 판정 보류, AR-008 PARTIAL / 009b HOLD / 제품 NO-GO 유지.

## 2026-12-28 · DCR-759 · B28 CTest 후속 수정 및 응용 성능 측정 준비

[실행 52204636109](https://github.com/ryudegel/dds-xtypes/actions/runs/52204636109)에서 gate, Shapes와 네 구성의 빌드 성공. archive ON/OFF 각각 Linux 157/161, Windows 156/161 통과. 5d38342e에 다음 수정을 반영했다.

- complete_xcdr2에서 Complete sequence/map/array를 import할 때 이름이 없어도 선언 기록을 보존한다. 수신한 TypeObject가 근거이며 plain identifier만으로 추정하지 않는다. 광고 재생성 전에 익명 선언 보존도 검사한다.
- type_graph_draft에서 원시 그래프의 enum 이름 무시 정책 위조를 종류 지원 여부보다 먼저 거부한다. 두 native codec 시험의 key에 must_understand를 지정했다. Windows value_layout에서 PMR 초기 할당과 단계 예산 고갈을 분리해 기존 결과 보존을 검사한다.
- 네 구성과 Shapes 모두 성공해야 application-performance를 실행한다. [측정 범위](benchmarks/README.ko.md) 참조. B32 정식 판정은 보류한다.

로컬 빌드·시험 없음. 재실행 결과는 사용자가 확인한다. B28 IN_PROGRESS, AR-008 PARTIAL / 009b HOLD / 제품 NO-GO 유지.

## 2026-12-28 · DCR-758 · B28 공통 CTest 실패 8건 수정

[실행 52201195556](https://github.com/ryudegel/dds-xtypes/actions/runs/52201195556)에서 gate 및 Shapes 성공. Windows와 Ubuntu의 archive ON/OFF 모두 빌드 성공, 구성별 153/161 통과. 455834e4에 다음 변경을 반영했다.

- minimal_type_object에서 KeyErased 비교가 중첩 union 분기 아래에서 일반 비교로 전환되던 문제를 WireAssignability::union_partitions에서 수정했다. KeyHolder의 분기별 키 보존 검사와 추가 must_understand 거부 시험을 유지한다.
- value_layout은 FINAL 명시 label 불일치를 거부한다. native_nested_collection은 복사 시험의 읽기 loan 한 개를 허용한다. type_graph_draft는 예약어 Fixed를 음성 사례로 분리하고 여러 IDL 문서의 누적 작업량을 반영한다.
- native_final_aggregate_codec은 DCR-645에 따라 float 키의 최대 크기, 한도 실패와 canonical 바이트를 확인한다. native_dynamic_codec은 표본 저장 한도를 wire 제한과 구분하고 128바이트 저장 한도 실패를 별도 검사한다.
- complete_xcdr2의 원격 alias는 기본값을 알 수 없다. 자동 생성의 InsufficientInformation 및 출력 보존을 검사하고 명시적으로 초기화한 root를 바인딩해 등록 해제 후 값까지 읽는다. minimal_xcdr2는 SCC 준비와 크기 불일치·만료 검사의 작업 예산을 분리했다. 기존 복합 조건에서 반환 코드가 기록되지 않아 예산 소진 여부는 재실행 확인이 필요하다.

로컬 빌드·시험 미실시. 새 실행 결과는 사용자가 확인한다. B27 IMPLEMENTED / B28 IN_PROGRESS / B29~33 HOLD / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO 유지.

## 2026-12-28 · DCR-757 · B28 Windows 및 Linux 시험 수정

[실행 52195999917](https://github.com/ryudegel/dds-xtypes/actions/runs/52195999917)에서 네 구성 모두 빌드 성공. Ubuntu archive ON/OFF는 각각 150/161, Windows ON/OFF는 각각 142/161 통과. Gate와 별도 Shapes 성공. 이전 실행의 실패 19종에 대한 수정 커밋은 93129db7이다.

- Windows 전용 8건 중 고정값 쓰기 4건은 기본형 검증 시 빈 열거형 집합 생성을 제거했다. 나머지 4건은 종료 코드 0xc0000409만 남아 원인 추정이다. 멤버 삽입과 복구의 noexcept 경로에서 임시 map 생성을 없애고 기존 노드를 인덱스 순서에 따라 이동한다. 연속 기본값의 복구 및 재삽입 시험을 추가했다.
- 공통 11건은 IDL 도입 이름과 선언 개수, 주입한 파서의 메모리 정책, DCR-655 바인딩 비교, 키와 must_understand, 중첩 유니온 양측 키, 정적 코드 생성 시험 두 파일의 소유권, 문자열 단위 한도, 샘플 저장 한도와 SCC 작업 예산을 대조했다. 직전 로그에는 일부 복합 조건의 반환 코드가 없어 재확인이 필요하다. 저장소 용량 경계와 잘못된 입력 거부 시험은 유지한다.

로컬 빌드 및 시험 미실시. 새 GitHub Actions 결과는 사용자가 확인한다. B27 IMPLEMENTED / B28 IN_PROGRESS / B29~33 HOLD / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO 유지.

## 2026-12-28 · DCR-756 · B28 재실행 대기

[실행 52185894620](https://github.com/ryudegel/dds-xtypes/actions/runs/52185894620)에서 gate 및 별도 OMG Shapes 625 시험 통과. Windows 양 구성은 C4389와 C4702로 빌드 실패. Ubuntu 양 구성은 빌드 후 각각 145/161 통과, 동일한 16건 실패.

37d35317에서 부호가 맞는 비교와 정상 반환 경로를 포함한 예외 시험을 적용했다. 경고 정책은 유지한다. Linux 9건의 수정 근거는 다음과 같다.

- value_layout은 멤버 64개와 alias 및 외부 참조에 간선 66개가 필요하다. native_nested_collection은 메모리 실패 주입 전에 selector를 준비한다. native_dynamic_codec_extended는 기본 분기를 파생 유니온에 둔다.
- native_typed_block_extended, loan_clone_allocation, native_final_aggregate_codec, native_text_codec, primitive_collection_decode는 지연 복사 구현에 맞춰 변경 시점에 복사 비용과 한도를 검사한다.
- module_inventory는 별도 Shapes 시험과 진단 헤더를 등록하고 포함 의존성을 확인한다.

나머지 type_parser_boundary, enumerated_binding, type_graph_draft, minimal_type_object, native_dynamic_codec, minimal_xcdr2, complete_xcdr2 시험 7건은 직전 로그에 실패 지점이 없어 미해결이다. 공통 검사에서 호출 파일과 행을 출력한다. 다음 실행 로그에서 실패 위치와 기대값을 대조한다.

로컬 빌드·시험 미실시. 새 실행 결과는 사용자가 확인한다. B27 IMPLEMENTED / B28 IN_PROGRESS / B29~33 HOLD / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO 유지.

## 2026-12-28 · DCR-754~755 · B28 빌드 수정 및 범용 표기

[직전 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52182671845)에서 Linux와 Windows의 archive ON/OFF 네 빌드가 컴파일에 실패했다. 0678ef4c에서 누락된 선언, 이름 가림, 정수 변환과 템플릿 진단 등을 수정했다. MSVC C4702 예외는 psm2012_consumer.cpp의 헤더 두 개를 포함하는 구간으로 한정했다.

별도 Shapes 시험 625쌍 중 변환 계획 오류 36건에 대해 송신자와 수신자 간 판정 및 변환 계획에 XCDR2를 명시했다. Shape2Final → Shape5Final은 과거 N과 현재 Y가 달라 REVIEW 유지. 기존 예제는 유지한다.

프로젝트 표기는 DDS XTypes와 CDR로 통일한다. 과거 참조 경로는 포함 디렉터리 기준이며 원본은 기록된 커밋과 blob으로 식별한다. CDR 문서 변경은 [별도 브랜치](https://github.com/ryudegel/dds-cdr/tree/docs/general-purpose-cdr-naming)에만 적용했다. main과 고정 Core는 유지한다.

B28 IN_PROGRESS · 재실행 결과는 사용자가 확인한다. 로컬 빌드와 시험은 수행하지 않았다. B18 및 기존 HOLD, 제품 NO-GO 유지.

## 2026-12-28 · DCR-753 · B28 빌드 및 OMG Shapes 추가

[별도 Shapes 시험](tests/interop/README.ko.md) · 대상 f8a309e6d2181d456c456d9f85d36bbbf10ad96a · [실행 52182671845](https://github.com/ryudegel/dds-xtypes/actions/runs/52182671845)에서 Shapes 입력 준비 성공까지 확인했다. 625쌍 결과와 전체 빌드·시험 결과는 사용자 확인 대기다. 과거 표의 325개 색상 셀만 대조하며 미표시 300개는 역방향 추론하지 않는다. 기존 예제와 B18은 변경하지 않았다. B27 IMPLEMENTED / B28 IN_PROGRESS / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO. B29~33 정식 판정은 대기한다. 빌드·시험은 GitHub Actions 전용이다.

## 2026-12-27 · DCR-749 · B27 구현 완료 및 B28 진입

[20건 처리 근거와 검증 조건](design/r2_3/B27_DCR749.ko.md). B27 IMPLEMENTED는 소스 범위 판정이다. Gemini 32건 중 해결 10, 부분 20, 승인 보류 2 유지. B28부터 GitHub Actions에서만 빌드·시험을 진행한다. 최초 실행 결과 대기. B18 현 상태와 B06, H13-1~3, H15-1, H18-1 유지. main, DynamicType, pinned Core, canonical 계약 보호. AR-008 PARTIAL / 009b HOLD / 제품 NO-GO. B33 최종 독립 검토 유지. 아래 이전 차단 기록은 당시 상태다.

## 2026-12-27 · B27 DCR-747~748 · Gemini 4건 처리

[반영 여부와 종료 근거](design/r2_3/B27_DCR748.ko.md) · 소스 d14134dae8d977fd51f7fcd136b1cb073bb02918. NEW-04 RESOLVED_SOURCE, NEW-05 OPEN → PARTIAL. 별칭 중복 동결 제거와 음수·octet 시험 소스 보강 완료. 이번 회신에 대한 즉시 수정은 종료한다. AR-P1-04/11은 PARTIAL 유지, 실행 근거는 B28 이후에 수집한다. AR-008 해결 10, 부분 20, 보류 수용 2. B18 및 B06, H13-1~3, H15-1, H18-1 유지. B27 PARTIAL / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO. B28~33 HOLD. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 GitHub Actions 사용.

## 2026-12-27 · B27 DCR-744~746 · Gemini 재검토 대기

[소스 변경 및 재검토 범위](design/r2_3/B27_DCR746.ko.md) · [판정 양식](design/r2_3/review_DCR746/01_REVERIFY.tsv) · 대상 9ba43e1183239860da1307dca6c1895c9cb866d5. NEW-05 구조체 필드 직접 조회, NEW-04 프로파일 지정 생성물의 실행 시 불일치 거부를 반영했다. 직전 독립 판정 NEW-05 OPEN / NEW-04 PARTIAL 및 AR-008 해결 10, 부분 20, 보류 수용 2건을 유지한다. B18 및 B06, H13-1~3, H15-1, H18-1 유지. B27 PARTIAL / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO. B28~33 HOLD. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 GitHub Actions 사용.

## 2026-12-27 · B27 DCR-743 · Gemini 재검토 회신

[누적 판정과 후속 조치](design/r2_3/B27_DCR743.ko.md). 소스 451ba0a15694d4a7b33e3c5c9cc229a68f295b44. AR-P3-02가 소스상 해결로 변경되어 AR-008 누적 해결 10, 부분 20, 보류 수용 2건이다. 별도 신규 지적은 소스상 해결 6건, NEW-04 PARTIAL, NEW-05 OPEN이다. P0-01~03과 두 신규 미결을 유지한다. B18 현 상태와 기존 HOLD 유지. B27 PARTIAL / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO. B28~33 HOLD. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지.

## 2026-12-27 · B27 DCR-741~742 · Gemini 독립 검토 회신

[판정 및 후속 조치](design/r2_3/B27_DCR742.ko.md) · 검토 대상 c43088155fedc8f6f2e2a7d4ae07e89d07d97110. 32건 회신 중 소스상 해결 9, 부분 해결 21, 보류 수용 2. 후속 소스 451ba0a15694d4a7b33e3c5c9cc229a68f295b44는 재검토 전이다. NEW-05와 기존 미결, 특히 P0-01~03을 계속 추적한다. B18 현 상태와 B06, H13-1~3, H15-1, H18-1 유지. B27 PARTIAL · AR-008 PARTIAL · 009b HOLD · 제품 NO-GO. B28~33 HOLD. B27 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 GitHub Actions 사용.

## 2026-12-27 · B27 DCR-740 · 독립 검토 인계

검토 대상 HEAD c43088155fedc8f6f2e2a7d4ae07e89d07d97110 (제품 소스 DCR-738). [검토 지시서](design/r2_3/review_DCR740/00_REVIEW_REQUEST.ko.md) · [32건 판정 양식](design/r2_3/review_DCR740/01_REVIEW_RESULTS.tsv) · [신규 결함 양식](design/r2_3/review_DCR740/02_NEW_FINDINGS.tsv) · [표준 출처](design/r2_3/review_DCR740/03_STANDARD_REFERENCES.md). 검토 자료와 양식만 추가했다. 검토자는 작성자와 구분하며 독립 판정 0/32. B18 현 상태 및 B06, H13-1~3, H15-1, H18-1 유지. B27 PARTIAL / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO. B28~33 HOLD, configure/build/compile/link/install/시험/CI/benchmark NOT RUN. 검토 완료 후 구현 판정을 별도로 처리한다.

## 2026-12-27 · B27 DCR-738~739 · 독립 검토 대기

대상 소스 2e407abcd0fec6b1e47675dbb292b823d0a6ec35. [독립 검토 자료 32건](design/r2_3/B27_INDEPENDENT_REVIEW_DCR739.ko.md) · [판정 원장](design/r2_3/B27_AR008.tsv). 프레임 헤더보다 작은 송수신 한도와 실패 시 출력 보존을 반영했다. 다음은 작성자와 독립된 검토자의 항목별 판정이다. B18과 B06, H13-1~3, H15-1, H18-1 유지. B27 PARTIAL · AR-008 PARTIAL · 009b HOLD · 독립 판정 0/32 · 제품 NO-GO. B28~33 HOLD. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 GitHub Actions 사용. 공개 전환은 사용자 결정.

## 2026-12-27 · B27 DCR-735~737

소스 86b83d6627ba457e8b0f23a36b9ced8798b49ca5. [GEN 중첩 타입과 소비 시험](design/r2_3/B27_DCR737.ko.md). render_record의 깊이 오류 전달과 중첩 타입명 충돌을 수정했다. generated_static_consumer는 두 매핑의 헤더와 Union 왕복을 다루는 미실행 시험이다. B18 현 상태 유지. B06, H13-1~3, H15-1, H18-1 유지. B27 PARTIAL · AR-008 PARTIAL · 009b HOLD · 독립 판정 0/32 · 제품 NO-GO. B28~33 HOLD. B27 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 GitHub Actions 사용. 공개 전환은 사용자 결정.

## 2026-12-27 · B27 DCR-731~734

소스 63e3fa47f539b3a049901e2280c953d4b8716440. [변경 근거](design/r2_3/B27_DCR734.ko.md) · [GEN 호스트 6건](design/r2_3/B27_GEN_HOST.tsv). 별도 등록 헤더 선택, 혼합 XCDR 수신 정책과 프로파일 지정 생성 진입점을 반영했다. B18은 사용자 지시로 현 상태 유지. 다음은 독립 검토에서 GEN 범위와 AR-008의 잔여 조건 대조. B06, H13-1~3, H15-1, H18-1 유지. B27 PARTIAL · AR-008 PARTIAL · 009b HOLD · 독립 판정 0/32 · 제품 NO-GO. B28~33 HOLD. B27 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 GitHub Actions 사용, 공개 전환은 사용자 결정. NOT RUN.

## 2026-12-27 · B18 및 B27 DCR-720~730 · GEN·TXT 구현과 기준 대조

소스 30aec213d76b464700b5de53ab9431bc51d472dd. [변경 근거 및 재개 조건](design/r2_3/B27_DCR730.ko.md) · [124건 추적](design/r2_3/B27_DCR685_OPEN124.tsv). GEN의 문서·프로파일·등록 증거·상속 경로와 TXT의 유한 Float128·XML 컬렉션·네임스페이스·Union을 추가했다. NAME 371 / RELATED 162 / 제품 OPEN 6 (호스트 GEN 6) / BOUNDARY 4. 제품 154단위·185파일. H18-1은 XTypes 1.3 Annex A에 bitset 선언이 없어 미지원 진단만 보강했다. B18·B27 PARTIAL, B28~33 HOLD. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 GitHub Actions, 공개 전환은 사용자 결정. B06, H13-1~3, H15-1 유지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 독립 판정 0/32 / 제품 NO-GO.

## 2026-12-27 · B27 DCR-714~719 · XML 표본, JSON Map·Union 및 GEN

소스 fa2cc8f43db30cc3899b90ec64bc25f8b3d3f08e. [변경 근거와 잔여 범위](design/r2_3/B27_DCR719.ko.md) · [124건 추적](design/r2_3/B27_DCR685_OPEN124.tsv). TXT는 비한정 XML 구조체 문서 일부와 JSON Map·Union, GEN은 선언 scope 선택과 FINAL 스칼라 Union 헤더를 지원한다. B18 타입 정의 XML과 구분한다. NAME 369 / RELATED 162 / OPEN 8 (GEN 6, TXT 2) / BOUNDARY 4. 제품 154단위·185파일. B27 PARTIAL, B28~33 HOLD. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 GitHub Actions, 공개 전환은 사용자 결정. B06, H13-1~3, H15-1, H18-1 유지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 독립 판정 0/32 / 제품 NO-GO.

## 2026-12-27 · B27 DCR-710~713 · 상속 필드 및 복합 컬렉션

소스 f6cdca91b1e9403a6dd02b4521fffd13859f287d. [변경 근거와 잔여 범위](design/r2_3/B27_DCR713.ko.md) · [124건 추적](design/r2_3/B27_DCR685_OPEN124.tsv). GEN은 FINAL 부모 필드를 단일 구조체에 먼저 배치하고 명시적 namespace를 지원한다. TXT는 JSON 복합 컬렉션과 다차원 배열을 처리한다. NAME 369 / RELATED 162 / OPEN 8 (GEN 6, TXT 2) / BOUNDARY 4. 제품 154단위·185파일. B27 PARTIAL, B28~33 HOLD. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 GitHub Actions, 공개 전환은 사용자 결정. B06, H13-1~3, H15-1, H18-1 유지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 독립 판정 0/32 / 제품 NO-GO.

## 2026-12-27 · B27 DCR-704~709 · GEN 및 TXT 후속 구현

소스 dfaa24aee4e7832583b0a2f61962fbb6f03daa0a. [변경 근거와 잔여 범위](design/r2_3/B27_DCR709.ko.md) · [124건 추적](design/r2_3/B27_DCR685_OPEN124.tsv). GEN 중첩 FINAL과 스칼라 배열 필드, 선택형 manifest, TXT 중첩 JSON·스칼라 컬렉션과 XML 단순 내용 처리를 확장했다. NAME 369 / RELATED 162 / OPEN 8 (GEN 6, TXT 2) / BOUNDARY 4. 제품 154단위·185파일. B27 PARTIAL, B28~33 HOLD. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 GitHub Actions, 공개 전환은 사용자 결정. B06, H13-1~3, H15-1, H18-1 유지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 독립 판정 0/32 / 제품 NO-GO.

## 2026-12-24 · B27 DCR-697~703 · 미결 계약 후속 구현

소스 fc4bc268f9d2e220128094ad4b2fe3710666b6d2. [구현 근거와 잔여 범위](design/r2_3/B27_DCR703.ko.md) · [124건 추적](design/r2_3/B27_DCR685_OPEN124.tsv). NAME 369 / RELATED 162 / OPEN 8 / BOUNDARY 4. 정적 등록·변환 3건과 ordinary identity 1건은 대체 구현 경로로 연결했다. 남은 GEN 6, TXT 2. 제품 154단위·185파일. NativeDataText.cpp는 NativeData와 같은 단위. B27 PARTIAL, B28~33 HOLD. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 GitHub Actions, 공개 전환은 사용자 결정. B06, H13-1~3, H15-1, H18-1 유지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 독립 판정 0/32 / 제품 NO-GO.

## 2026-12-24 · B27 DCR-686~696 · 설계 미결 124건 대조

소스 b2e07dd615c681e1c700dc471152207de7f8a505, 중간 저장 848447bdc29322783506f21e4758f33c44718bd8. [구현과 잔여 범위](design/r2_3/B27_DCR696.ko.md) · [124건 상세](design/r2_3/B27_DCR685_OPEN124.tsv). NAME 369 / RELATED 158 / OPEN 12 / BOUNDARY 4. 112건은 구현 위치 또는 대체 경로를 연결했으며 검증 완료 판정이 아니다. 다음 GEN 6, 정적 복합 등록·변환 3, TXT 2, TYPEID 1 및 대체 경로 독립 검토. 제품 154단위·184파일. B27 PARTIAL, B28~33 HOLD. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 컴파일과 시험은 GitHub Actions. 공개 전환은 사용자 결정. B06, H13-1~3, H15-1, H18-1 유지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 독립 판정 0/32 / 제품 NO-GO.

## 2026-12-24 · B27 DCR-682~685

소스 4ee337bcb8d7dd7be342fc02c330a202e353d92a. [수신 정책·광고 수명·호스트 생성기](design/r2_3/B27_DCR685.ko.md). 동적 graph 복수 수신, paired endpoint와 양쪽 의존 본문 보호, 원시 컬렉션 헤더 생성 확장. 다음 정적·동적 공통 정책, GEN 전체 모델, TXT·DDS_COMPOSE 계약 및 독립 검토. OPEN 124건(삭제 선언 24 포함). B27 PARTIAL, B28~33 HOLD. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 컴파일·시험은 GitHub Actions. 공개 전환은 사용자 결정. B06, H13-1~3, H15-1, H18-1 유지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 독립 판정 0/32 / 제품 NO-GO.

## 2026-12-24 · B27 후속 구현 · DCR-674~681

소스 b9f6022151545c6f2a10e679a0cff37a62647b4e. [구현·남은 계약·GitHub Actions 실행 조건](design/r2_3/B27_DCR681.ko.md). 프로필·크기 증명·키 해시·진단 출력, 조회 사용량·매핑·삭제, 일괄 등록 보완. OPEN 126건은 삭제 선언 24건 포함. 다음 공통 프로필/수신 정책, lease, GEN·TXT·DDS_COMPOSE의 범위 대조 및 독립 검토. B27 PARTIAL. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 컴파일 및 시험은 GitHub Actions로 진행한다. 저장소 공개 전환은 사용자가 결정한다. B06, H13-1~3, H15-1, H18-1 유지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO / 독립 검토 PENDING.

## 2026-12-24 · DDS-CDR Adapter 책임 재설계 · DCR-672~673

소스 HEAD 7cfe5e05666ec18ee04aa8f7180e7ca0de561200. [설계·이관·링크 영향](design/r2_3/CDR_ADAPTER_DCR673.ko.md) · [원장](design/r2_3/B27_PRODUCT_INVENTORY.tsv). 기존 wire 헤더 37개를 11개 책임 그룹으로 관리한다. 키 투영·표본 변환·조회 서비스 구현 분리. 기존 공개 경로 유지. TypeLookupService 사용자는 기존 wire 라이브러리에 링크한다. 제품 153단위(183파일). B27 PARTIAL, 다음 COMMON·DYN·SIZE·SUP_COMMON 및 LOOK·REGISTRY 잔여 계약. 기존 HOLD 유지. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO / 독립 검토 PENDING.

## 2026-12-24 · B27 정합성 및 결함 감사 · DCR-669~671

소스 HEAD 86403a842a3c979cc07d79d83fc4e671ae3871f0. [B27 판정](design/r2_3/B27_DCR671.ko.md) · [32건 근거](design/r2_3/B27_AR008.tsv) · [계약 대조](design/r2_3/B27_METHOD_TRACE.tsv) · [제품 원장](design/r2_3/B27_PRODUCT_INVENTORY.tsv). TypeLookupService 설치 목록 누락 정정으로 153단위(180파일). 루트 키·표본 크기 공통 질의와 LOOK clock 접근 보완. 기존 OPEN 162건 중 18건 대응 후보, 잔여 144건. B27 PARTIAL, 독립 판정 0/32. 다음은 COMMON·DYN·SIZE·SUP_COMMON과 LOOK·REGISTRY 계약 차이 보완. B06, H13-1~3, H15-1, H18-1 유지. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO.

## 2026-12-24 · B26 계약 추적 · DCR-667~668

소스 HEAD ff16cabb51e8e97c0a0ec78a34758c39979b4cc8. [B26 감사](design/r2_3/B26_DCR668.ko.md) · [메서드별 대조](design/r2_3/B26_METHOD_TRACE.tsv) · [제품 원장](design/r2_3/B26_PRODUCT_INVENTORY.tsv). 앞으로 규모는 같은 기능의 헤더와 분리된 구현을 한 단위로 집계한다. 제품 152단위(물리 파일 179개). 계약 42개에서 선언 539건과 경계 4건 추적. OPEN 162건은 삭제 선언을 포함한 미대응 후보이며 B27에서 정합성을 재검토한다. APPENDABLE 상한 질의의 MUTABLE 오인 수정. 기존 B06, H13-1~3, H15-1, H18-1 유지. 다음 B27 AR-008 32건 감사. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO / 독립 검토 PENDING.

## 2026-12-23 · B25 모듈 의존성 및 파일 구조 · DCR-664~666

소스 HEAD 8ed2b7640d2b9de1f6546f8d52661bb647031223. [감사 근거 및 변경된 링크 경계](design/r2_3/B25_DCR666.ko.md) · [모듈 의존성](design/r2_3/B25_MODULE_DEPENDENCIES.tsv) · [배치 상태](DEVELOPMENT_BATCH_STATUS.tsv). B25 소스 구현 및 정적 검토 반영. wire_schema, native_schema, binding_full 분리. FullBindingContext 소비자는 dds::xtypes_binding_full을 사용한다. 다음 B26은 계약 42개와 제품 코드의 메서드별 정합성 감사다. B06, H13-1~3, H15-1, H18-1 유지. B27 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO / 독립 검토 PENDING.

## 2026-12-23 · 추가 구현 6건 · DCR-653~663

소스 HEAD 1718cb515a5d0963264930d63956e5ff2cbb6fc0. [함수별 근거와 범위](design/r2_3/B18_B23_DCR663.ko.md) 및 [배치 원장](DEVELOPMENT_BATCH_STATUS.tsv)을 우선한다. H18-2, H19-1, H19-2, H21-1, H22-1, H23-1의 소스와 회귀 사례를 반영했다. DCR-657로 조건부 union 상속 유지, DCR-662로 APPENDABLE 송신 스키마 필수화. B18은 H18-1로 PARTIAL, B19·B21·B22·B23은 보고 범위 IMPLEMENTED. B06, H13-1~3, H15-1 유지. 다음 B25 의존성 감사. B27 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO / 독립 검토 PENDING.

## 2026-12-23 · B17~B24 · DCR-639~652

소스 HEAD fa2939ec0ac8ed95d4b2ee58b344a94bc38e038e. [함수별 변경·세부 HOLD·재개 조건](design/r2_3/B17_B24_DCR652.ko.md)과 [원장](DEVELOPMENT_BATCH_STATUS.tsv)을 우선한다. B17·B20·B24는 보고 범위 IMPLEMENTED, B18·B19·B21·B22·B23은 PARTIAL이다. 다음 B25 의존성 감사에서 미완 범위를 함께 추적한다. B06, H13-1~3, H15-1 유지. B27 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO / 독립 32건 PENDING.

## 2026-12-23 · DCR-628~638 · B11~B16 TypeObject 및 Discovery

코드 HEAD 752dbf0dc9c5e0a4fe172dd6d0fcf00dca48cda0. [구현 근거와 세부 HOLD](design/r2_3/B11_B16_DCR638.ko.md) 및 [상태 원장](DEVELOPMENT_BATCH_STATUS.tsv)을 우선한다. B11~B16은 명시된 지원 범위에서 IMPLEMENTED. H13-1~3 및 H15-1 제외. B06 Bitset 샘플 전송 HOLD 유지. 다음 B17 IDL Parser. B27 구현 판정 전 빌드·시험·CI 금지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO / 독립 32건 PENDING.

## 2026-12-23 · DCR-621~627 · B05 및 B07~B10 구현 보고

코드 HEAD 10b01b1720f46a6bb901a216eb4ed01cef3b23d7. [구현 근거 및 한계](design/r2_3/B05_B10_DCR627.ko.md)와 [상태 원장](DEVELOPMENT_BATCH_STATUS.tsv)을 기준으로 재개한다. B01~B05 및 B07~B10 IMPLEMENTED, B06 HOLD. XTypes 1.3 Bitset 샘플 전송 Unsupported 유지. 다음은 B11 TypeObject 송신 Projection이다. B27 구현 판정 전 빌드·시험·CI 금지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO / 독립 32건 PENDING.

## 2026-12-16 — RFA-008o24 (SOURCE MATERIALIZATION ADMISSION, PARTIAL)

부모 `c58746975c785e4f12d868d50537cb1a6f56522d`, DCR-514 PENDING. 기존 resolve_parser_source의 root/include 요청 cap에 caller remaining logical bytes 및 session extent 연결; zero allowance 사전 거부, 응답 URI+text extent는 pre-call allowance와 비교하여 이미 debit한 provider의 이중 차감 없음. 초과/실패 output 보존, provider 소비 환불 없음. Strict AccountedPeakRequired의 기존 built-in IDL/XML 미지원 유지. 전체 allocator peak와 libxml2 DOM/STL/type arena allocation coverage는 구현되지 않음; 외부 capability는 신뢰 계약. 168 product, 22 modules, canonical42 및 include363 유지. fixture 작성만, configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci]; WP13/14 G1~G7 OPEN, 독립 리뷰 PENDING, 008 PARTIAL, 009b remainder HOLD. 다음 o25. 상세 design/r2_3/RFA_008O24_SOURCE_MEMORY_ADMISSION.ko.md.

## 2026-12-16 — RFA-008o23 (FRONT_SPI SHARED SEMANTIC STEPS, PARTIAL)

부모 `48130d17349666c84bf3913b2a0eca604d91dbf6`, DCR-513 PENDING. ParserSemanticWork는 destructor 사후 차감 대신 동일 OperationBudget의 steps를 동기식 borrow; nested/direct 소비 누락 방지. IDL type/enumerator/annotation/boolean lookup을 기존 ScopeRegistry의 local+shared 검증에 연결, typed budget 진단 보존. XML aggregate/enum 조회 연결 및 canonical URI active→loaded set node 이동, lookup/retained logical charge, 최종 scope 검증 count 수정. 신규 엔진/파일 없음. 전체 parser exact semantic/items/bytes/depth 및 실제 peak는 미완료, 008o21~22 scope/ABI 등 OPEN. fixture 작성만, configure/build/compile/link/install/test/CI/benchmark 금지 유지 [skip ci]; 009a 불변, 009b remainder HOLD, WP13/14 G1~G7 OPEN. 다음 o24. 상세 design/r2_3/RFA_008O23_FRONT_SPI_ACCOUNTING.ko.md.

## 2026-12-16 — RFA-008o22 (VERIFIED_NATIVE_IMPORT / FULL_CONTEXT, PARTIAL)

부모 `57c264ccc4aec7b5e5b7a5b57a3f843345ffb156`, DCR-510~512 PENDING. 기존 CompleteObjectImport에 immutable VerifiedTypeEvidence의 단일 ordinary Complete root를 연결하는 import_complete: evidence pin, borrowed dependency pointer index(중복 DTO 복제 없음), 기존 semantic import/freeze/metadata 발행, caller steps 정산 및 선정 item/byte/depth, typed missing source witness→InsufficientInformation, root mismatch/실패 output 보존. Traditional/Modern FullBindingContext::import_type에 factory admission/limit 적용, 기존 optional VerifiedCompleteType receive overload가 evidence+native snapshot 함께 보유하고 양 PSM에 동일 TypeRef 투영. 신규 CPP 2개는 native-only와 optional context 링크 경계를 분리하기 위해 기존 wire_core owner에 등록; 새 archive/module 없음. 기존 legacy overload 유지, extension layout/exception ABI 및 실제 link 검증 OPEN. 168 product(143 HPP/25 CPP), direct include 363, static/wire leaf closure 불변, lexical cycle 0, canonical 42 hash 동일. fixture 작성만, configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci]. 008o21 미지원 Minimal/SCC/mixed/profile과 exact accounting, full public PSM/allocator/semantic/caller/ABI/독립 리뷰 OPEN, 009a 불변/009b 나머지 HOLD, 008 PARTIAL, WP13/14 G1~G7 OPEN. 다음 o23 FRONT_SPI. 상세 design/r2_3/RFA_008O22_VERIFIED_NATIVE_IMPORT.ko.md.

## 2026-12-16 — RFA-008o21 (ORDINARY_COMPLETE_IDENTITY_EVIDENCE, PARTIAL)

부모 `79686460fe4cfe4b2917e258174b019702ba8f8c`, 사용자 008o21~o32 순차 실행 승인. DCR-508~509 PENDING. 009b의 선행 TYPEID 범위 중 명시 PDF Annex B 1.3 profile/단일 ordinary Complete root 및 exact reachable graph만 불변 VerifiedTypeEvidence 발행: 기존 CompleteXcdr2Wire DFS 재사용, 수신 body 정규 대조/hash, supplied DTO wire 대조, fresh decode로 non-wire witness 배제, record index edge 대조, root/extent/ownership/atomic output, caller logical work 및 closure depth. Minimal/SCC/mixed/multiple roots/다른 profile Unsupported 또는 기존 malformed 경계; 전체 TYPEID 계약/정확 allocator 계상 미완료. 009a 불변, 009b 나머지 HOLD. 제품 166(143 HPP/23 CPP), 22 modules, direct include 359, wire allowlist 21(새 DTO-only 계약 1개 정당화), static leaf 변경 0, lexical cycle 0, canonical 42 hash 동일. fixture 작성만, configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci]. WP13/14 G1~G7 OPEN, 독립 리뷰 PENDING, 008 PARTIAL. 상세 design/r2_3/RFA_008O21_IDENTITY_EVIDENCE.ko.md; 실행계획 design/r2_3/RFA_008O21_O32_EXECUTION_PLAN.ko.md.

## 2026-12-16 — RFA-008o20 (FACTORY_LIMITS / IMPORT_DIAGNOSTICS, PARTIAL)

부모 `fd95a7b08d0c65fc98b76eced4cc5fe8186f4474`, DCR-506~507 PENDING. explicit FullBindingContext 생성/URI/document/native DAT 생성 시 admitted FactoryContext per-call limits를 기존 caller OperationBudget에 직접 적용: private LimitScope는 초과 allowance만 잠시 보류하고 종료 시 보류분만 복원, 소비 steps/items/bytes 및 최초 실패 진단은 유지. 동일 NativeData/BindingDataReference와 configured DataAccessLimits 재사용, retire 이후 신규 생성 거부 및 기존 sample/snapshot 수명 보존. Traditional import의 실제 caller budget 부족에 Binding 진단 추가(기존 PSM status 및 local limits 유지). 제품 5개/fixture 2개 변경, 신규 제품 파일/모듈/archive 없음. 165 product SHA/bytes, canonical 42 hash 일치, 356 include edges 기존 원장 유지/lexical cycle 0. fixture 작성만; configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci]. Canonical VerifiedTypeEvidence/verified import, 전체 공개 PSM/ABI, 정확한 전체 semantic/allocation accounting 및 allocator peak, 내장 warning 정책, 전체 함수/외부 caller/독립 리뷰 OPEN. 008 PARTIAL, 009b HOLD, WP13/14 G1~G7 OPEN. main/DynamicType/pinned Core/009a/승인 canonical 보존. 상세 design/r2_3/RFA_008O20_FACTORY_LIMITS.ko.md.

## 2026-12-16 — RFA-008o19 (TRAD_IMPORT_STORAGE_WORK, PARTIAL)

부모 `abc8cd24c6feeba3db80325e7d0d480466086b77`, DCR-505 PENDING. Traditional explicit FactoryCore type copy에 builder/graph 및 신규 slot/import key/work TypeRef, descriptor 논리 item/name byte, custom annotation dependency/legacy schema 선택적 사전 debit 추가. 기존 TypeGraphDraft import transaction/rollback 및 TypeArenaBuilder::charge_descriptor 재사용, 기존 step settlement와 items/bytes 분리, 기존 미계상 overload 유지. allocator control block/vector capacity/map overhead/전체 work·peak 보장 아님. 기존 fixture exact logical budget 및 item/byte -1 실패·기존 output 보존 사례 추가, 실행 없음. 제품 4개/fixture 1개 수정, 신규 파일/모듈/archive 없음(감사 문서 제외). 165 product SHA/byte 및 canonical 42 hash 일치, lexical include topology 356 유지. 008 PARTIAL: verified import 선행 proof 부재, full PSM/strict allocator/정확 work 및 warning policy, 전체 semantic/caller/ABI/실측/독립 리뷰 OPEN. configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci]; WP13/14 G1~G7 OPEN, 009b HOLD, canonical/main/DynamicType branch/pinned dds-cdr/009a 보존. 상세: design/r2_3/RFA_008O19_TRAD_IMPORT_STORAGE_WORK.ko.md.

## 2026-12-16 — RFA-008o18 (OWNING_PARSER_CONTEXT / STRICT_ADMISSION, PARTIAL)

부모 `e4af85100db4425b60dc8d5c943fdf8afb1cef51`, DCR-502~504 PENDING. 기존 dynamic_type 모듈에 FullBindingContext.hpp/.cpp 추가: FactoryContext epoch/retire/admission, 단일 immutable owning parser composition 및 Traditional/Modern tag context, caller budget 유지, legacy singleton/global 경로 유지. TypeParser configuration 검증 및 resolver/backend strict capability 기본 false, 미지원 AccountedPeakRequired는 I/O 전 거부. capability는 신뢰 계약이지 실제 peak 증명 아님. factory config는 보존/복사하되 별도 작업량 강제 cap으로 적용하지 않음. VerifiedTypeEvidence 기반 import 미구현, PSM 전체 계약 완료 아님. 제품 165(142 HPP/23 CPP), module owner 111, 22 modules, fixture 105; direct include 356, 기존 전이 closure 변경 0, lexical cycle/direct owner violation 0, canonical 42 blob 동일. annotation_literals→foundation 직접 manifest edge 누락 수정(008o17 OperationBudget include, 기존 전이 의존). 신규 HPP/CPP는 composition 독립 책임과 parser/DAT/type-only 의존 차단 정당화; 새 module/archive 없음. fixture 작성만, configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci]. full accounting/semantic/caller/ABI/실측/독립 리뷰 및 WP13/14 G1~G7 OPEN; 008 PARTIAL, 009b HOLD. main/DynamicType branch/pinned dds-cdr/009a 보존. 상세: design/r2_3/RFA_008O18_FULL_PARSER_CONTEXT.ko.md.

## 2026-12-16 — RFA-008o17 (MODERN_PROJECTION / EXPRESSION_WORK, PARTIAL)

부모 `8c127e7e3a3d0d312f55b0f067379d0b46a69322`, DCR-499~501 PENDING. Modern explicit TypeProvider root/name/annotation projection logical work와 Binding failure 연결, native-name lvalue borrow. IDL IntegerExpression+lexical lookup 단일 active counter 및 parenthesis COMMON depth, ScopeRegistry/Session/Arena opt-in work, XML constant/type lookup 공유 counter. 제품 11개/기존 fixture 2개 변경. 신규 제품 파일/모듈/archive 없음. 직접 product include 349→353, 전이 closure 변경 1(XML private 범위), static/wire leaf 전이 변경 및 lexical cycle 0; changed blob/byte 원장 갱신. full PSM context의 FactoryContext/VerifiedTypeEvidence 구현 부재; hard peak/accounting·warning policy·전체 semantic/외부 caller/ABI/실측 OPEN. configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci]; WP13/14 G1~G7 OPEN, 독립 리뷰 PENDING, 008 PARTIAL, 009b HOLD. canonical/main/DynamicType branch/pinned Core/009a 불변. 상세 design/r2_3/RFA_008O17_MODERN_EXPRESSION_WORK.ko.md. 실제 HEAD는 브랜치 조회로 확인.

## 2026-12-16 — RFA-008o16 (PSM_SELECTION / IMPORT_WORK, PARTIAL)

부모 `fef71d49a44318611217a101661c41eef5fa30eb`, DCR-497~498 PENDING. 명시 Traditional parser URI/document의 named lookup에 COMMON steps/items 및 Binding failure, 기존 find_named legacy symbol/정규화/예외 유지. TypeGraphDraft import transaction 재사용 + with_validation_step_limit, TypeBuilderCore/FactoryCore additive overload의 실제 legacy step 정산 및 성공에만 handle swap. 제품 8개/기존 fixture 3개 변경, 신규 제품 파일/모듈/archive 없음. 직접 product include 348→349(기존 전이 foundation), 163개 전이 closure 동일 및 lexical cycle 0, changed blob/byte 원장 갱신. exact import allocation/items/bytes/peak 및 unmetered steps, Modern individual projection, full PSM composition, FRONT_SPI built-in diagnostics/provider/peak/depth/work, per-method/외부 caller/ABI/실측 OPEN. configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci]; WP13/14 G1~G7 OPEN, 독립 리뷰 PENDING, 008 PARTIAL, 009b HOLD. canonical/main/DynamicType branch/pinned Core/009a 불변. 상세 design/r2_3/RFA_008O16_PSM_IMPORT_WORK.ko.md. 실제 HEAD는 브랜치 조회로 확인.

## 2026-12-16 — RFA-008o15 (OWNING_DIAGNOSTICS / XML_DEPTH, PARTIAL)

부모 `3960811b2199f39b2b4240f459e84ba64dbc246f`, DCR-495~496 PENDING. FRONT_SPI owning success diagnostics vector, count/누적 URI+message cap/UTF-8 validation/caller traversal debit, root+diagnostics atomic swap; 기존 failure witness 및 provider materialization 책임 유지. IDL/XML direct 성공도 stale diagnostics 제거. XML injected module/include COMMON DepthGuard 연결, legacy 경로 및 local limit 유지. 제품 4개/기존 fixture 2개 수정, 제품 파일 수/모듈/프로젝트 include 변경 없음. 변경 제품 blob/byte 원장 갱신, 전체 semantic/외부 caller 재감사 아님. DTO layout/backend ABI, provider 사전 allocation, built-in diagnostics 생성, exact peak/work/depth 및 full injected PSM accounting OPEN. configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci]; WP13/14 G1~G7 OPEN, 독립 리뷰 PENDING, 008 PARTIAL, 009b HOLD. canonical/main/DynamicType/pinned Core/009a 불변. 상세 design/r2_3/RFA_008O15_FRONT_DIAGNOSTICS_DEPTH.ko.md. 실제 HEAD는 브랜치 조회로 확인.

## 2026-12-16 — RFA-007h9 (A01–A13 소스 disposition 기록, 전체 검증 PARTIAL/OPEN)

부모 `960e7c7d29a261bd35b3f424dd4b8d715af0809f`, DCR-455~457 PENDING. 사용자 007 전체 요청: h6 typed step 분류, h7 sidecar 누적 예산, h8 sample boundary/import/topic rollback, h9 최종 소스 재감사. builtin optional/custom shared_ptr lexical 계상 타입 불일치 수정, caller/local 동시 부족 시 더 엄격한 cap/동률 caller, 동일 counter alias 중복 차감 방지; 회귀 시험 작성만. A12 lower model header-only 유지 결정: builder-only INTERFACE 및 isolated no-CDR view 유지, DAT 7 CPP 기존 object owner, split/single-product archive 경계 보존. A13 Git tree/manifest 텍스트 대조 17 modules, 93 detail headers, 102 tests, 7 DAT CPP, 누락/중복 0 및 DAG 순서 정상. 제품 152(142 HPP/10 CPP) 유지. [최종 감사](design/r2_3/RFA_007H9_FINAL_AUDIT.ko.md), [A01–A13 원장](design/r2_3/RFA_007_FINAL_DISPOSITION.tsv). 전체 caller/AST/API/ABI, 성능, 완전 예산 계측, 복합 mutation journal 및 A05 wire projection 잔여 OPEN. 007 소스 배치별 조치/유지 결정 기록 종료, 적합성 완료 선언 아님. 008 미착수; 다음 활성 계획의 008 범위 확인, 기존 OPEN 항목 010/011/012 및 승인 gate에 추적. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]; WP13/WP14/G1–G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 계정 사용량 직접 조회 불가. 원격 HEAD는 실제 branch 조회로 확인한다.

## 2026-12-15 — RFA-003l 교차 책임 및 구조 감사 체크포인트 (소스 개선 반영, 전수 검증 OPEN)

시작 `5f41f90733b9e8cdb65c75fee98f79be4d9f9592`, l1 `f801854ec515fa93d2b29248409ffa6a6d7b4d51` DCR-403, l2 감사 원장 `4a80d676236a5f23090042317f37f3279373a528` DCR-404 PENDING. 사용자 요청에 따라 RFA 간 중복 기능 검토를 추가. [교차 책임 감사](design/r2_3/RFA_CROSS_RESPONSIBILITY_AUDIT.ko.md) 및 [현행 제품 파일 원장](design/r2_3/RFA_CURRENT_SOURCE_AUDIT.tsv)에 143개 tree 경로/현재 blob/bytes와 기존 WP 후보를 기록, 핵심 8개 파일은 원문 SHA/byte 일치 및 lexical include/class 목록 확보. 추가 선정 인접 소스와 IR/SUP/FRONT/LOOK/REGISTRY 계약 실제 열람. 역사 inventory 대비 제거 20개, 신규/삭제 제품 없음. l1에서 COMMON binary_lookup_steps와 PSM scalar/owning selector admission 공통화, collection selector view 재조회 삭제, 003k fixture의 deleted OperationBudget 대입 수정; 제품 4/시험 2 수정. X01~X14 책임/중복·계약 편차 원장: RFA-001/002/003/004 산출물 분리, IR WireSchema 의존 전환 WP07, DynamicTypeSupport/ExecutionTypeSupport 단일 실행 책임 WP11, legacy global frontend와 injected parser 이관 WP08/09, type model/builder/PSM/lookup/registry/owner 경계 보존. RFA-004는 DAT HPP/CPP 배치 및 single product ownership; 005 이후 WP별 상세 실제 함수 감사 및 중복 이관, 010~012 별도 게이트. 143개 일괄 및 26개 원문 조회는 도구 호출 한도에 실패; 전체 함수/AST/외부 caller/링크/ABI/표준·독립 리뷰는 OPEN. 003l 요청 범위의 확인된 중복 수정 및 구조 후보 원장 작성 완료이나 전체 함수 전수 완료를 주장하지 않는다. 다음 RFA-004에서 X01~X14와 현행 원장을 재사용하고 미검토 함수는 해당 WP에서 증명; 독립 책임 파일 유지, 파일 수 목표 없음. canonical/main/DynamicType/pinned dds-cdr 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci]; WP13/WP14/G1~G7 OPEN. 계정 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003k 소스 범위 종료 및 원격 인계 (검증 OPEN)

기준 `1a9cc5b212479d21b6bbefa2a2ca9df37bdd46a3`, 마지막 제품 커밋 `fe386691445a44dfac2bef8f71fea931a1d93510`. 003k1 `2dbbb66` DCR-398, k2 `512c0f0` DCR-399, k3 `283fbfa` DCR-400, k4 `504907a` DCR-401, k5 `fe38669` DCR-402. 원격 compare ahead=5/behind=0 확인. 제품 NativeData.hpp 1개 수정, 시험 7개 수정, 신규/삭제 파일 없음. fixed/typed/compound root exact copy 및 registry reserve, WriteIntent/Union validation 재사용, loan/reservation lookup, stage bitmap/cleanup 및 journal 경계 감사. 인계 시 loan_clone_allocation_test의 대형 old text fixture에서 owner cap과 이전 누적 OperationBudget 실패를 혼동하지 않도록 별도 edit_work 및 이후 work reset을 적용했다(미실행). 동일 제품 집계 143개. 모든 DCR PENDING, configure/build/compile/test/CI/benchmark 미실행 [skip ci]. 실제 성능·peak memory·소형/대형 budget·fault sweep·외부 caller/AST·표준/벤더/독립 리뷰 OPEN. 전체 Edit와 비root compound replacement/clear, compound→compound Union은 기존 same-owner 후보 유지, journal capacity retained 정책 및 ID/tombstone 계약 유지. canonical/main/DynamicType/pinned dds-cdr 불변. 사용자 사용량 직접 조회 불가. 다음 RFA-003l: 003 전체 관련 제품/시험/의존성/승인 책임과 최적화 후보 감사; 독립 책임 파일은 유지하고 파일 수 목표 없음. WP13/WP14/G1~G7 OPEN.

## 2026-12-15 — RFA-003j 소스 범위 종료 및 원격 인계 (검증 OPEN)

기준 `bd445df3f6fd4a6f6f2b35533e82678d87949c9a`, 확인된 마지막 제품 커밋 `da0d4c8c19339b5d5f0074635eeddfae1f9e252a`. 원격 compare ahead=5/behind=0, 제품 3개 수정(ValueLayout.hpp, NativeData.hpp, BindingDataReference.hpp), 시험 5개 수정(value_layout_test.cpp, native_nested_structure_test.cpp, native_data_test.cpp, native_binding_data_reference_test.cpp, loan_clone_allocation_test.cpp), 신규/삭제 제품 없음. 동일 파일 집계 filter include/src/adapters/frontend C/C++ excluding test/consumer 결과 143. j1 `1349182` DCR-393, j2 `5973ec6` DCR-394, j3 `6846b53` DCR-395, j4 `eea4f73` DCR-396, j5 `da0d4c8` DCR-397. 상세는 CURRENT_CHECKPOINT.ko.md 및 design/r2_3/RFA_RESTART.ko.md 최신 기록. 모든 DCR PENDING. immutable flat MemberId/NodeId index, initial prefix 및 native record 재검색 제거, handle/PSM 단일 값 임시 selector 제거, name/present lookup 공유. 추가 name index 및 mutable reservation index는 검증 없이 도입하지 않음. 원격 tree/byte count 및 변경 경로 확인, 실제 configure/build/compile/test/CI/benchmark 미실행 [skip ci]. 기존 코드 전체 AST/외부 호출자, 소형/대형 layout 비용, tight budget, fault injection, 표준/벤더/독립 리뷰와 성능은 OPEN. canonical/main/DynamicType/pinned dds-cdr 불변. 사용량 직접 조회 불가. 다음은 RFA-003k clone/transaction/loan 실제 책임과 비용을 감사하고 안전한 변경만 배치별 커밋; 이후 003l 전체 003 관련 파일별 유지/통합/제거 필요성 최종 판단. 독립 책임 파일은 유지하고 파일 수 목표 없음. WP13/WP14/G1~G7 OPEN.

## 2026-12-15 — RFA-003i4: primitive graph count 중복 읽기 제거 및 검사 경계 감사 (003i 제한 범위 소스 종료, 검증 OPEN)

부모 `8ecca1421eab381ccb11e0c8e1b0a3f39605c2b3`. DCR-392 PENDING. GraphReader::probe_count→collection_extent: primitive array/sequence는 Core ReadTransaction의 count/extent/minimum bytes/budget preflight 성공 후 commit하여 cursor를 보존하고 Core raw block read로 이어진다; primitive Sequence의 prefix 재읽기/재비교 삭제. pinned CdrBuffer.h/src/CdrBuffer.cpp ReadTransaction 생성/commit/소멸 직접 대조: commit은 depth/limit/origin invariant 확인, 상위 transaction은 독립 rollback, primitive는 ScopedReadLimit 미생성. nonprimitive CollectionCodec의 DHEADER/count/framing 소유권과 pre-allocation probe rollback, read count 대조 유지. bare/flat primitive sequence는 기존 단일 count read 유지. graph explicit FINAL structure(sequence<Int32>,tail) 양 XCDR/endian에서 2/0 count, wire 16/8 bytes, next member cursor, bound 초과/truncated 실패 시 이전 값/revision/owner charge 보존 fixture 추가(미실행).

003i 범위별 감사 결론: (1) typed fill→raw write 중복 range/self-copy 제거(003i1), raw external write overlap/atomicity 및 Boolean/Char16/Enum/Bitmask native scan 유지; (2) Map key lookup→insert 동일 검증 값 재사용 및 compound unique lookup 중복 제거(003i2), sorted index/duplicate/bound/key kind/allocator 유지; (3) same-layout native root text copy/clone 및 record text clone의 동일 schema 재검증 제거, checked/validated owner text copy helper 통합(003i3), public/default/decoded/cross-layout Unicode 검사 유지; (4) primitive graph count read 중복 제거. Graph/flat string read_budgeted prefix probe는 Core std::string scratch allocation 전 상위 budget 예약에 필요; Core read_wstring은 wire bytes/endian/marker/UTF 조건과 native no-NUL 조건이 다르므로 blanket validation bypass 금지. Core API는 standard allocator string이므로 실제 native→Core owning export 및 Core→native owner copy 유지. Graph/flat TX pre-size/expected-size 비교는 output cap/atomicity 및 XCDR1 optional member local size에 필요, encode path 무검증 단일 pass 전환 보류. Float128 native Binary128과 Core Float128 array의 C++17 object provenance/aliasing 보장 없이 reinterpret array로 바꾸지 않음; 현재 per-element Core 호출 유지. raw bulk Bitmask vs scalar unused-wire-bit mask 차이 기존 정책, 표준 판정 OPEN. 일반 root fixed scalar read/write 및 추가 탐색/clone/journal 경계는 후속 003j/k에서 실제 호출 책임 확인. 이번 003i 계획 안전 범위 소스 종료, 전체 AST/표준 적합/벤더/독립 리뷰 및 벤치마크는 OPEN. 제품 1/시험 1 이번 수정, 누적 파일 143(관찰치), 신규 전용 class/file 없음. canonical/main/DynamicType/pinned dds-cdr 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 다음 RFA-003j lookup/selector/instance 탐색 최적화; 003k clone/transaction/loan; 003l 전체 구조 감사. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003i3: native text 검사/복사 공통화 (PARTIAL, 검증 OPEN)

부모 `aca72d312e3e63fb9f16992b2eb185add739017b`. DCR-391 PENDING. StringSampleStorage::assign의 중복 bound/max_size 검사 및 별도 저장 helper를 기존 private NativeData::assign_text에 응집. 직전 동일 key/spec 검증된 map key는 write_field_text→assign_text의 private validated 경로 사용(003i2 전용 store_validated_key_text 제거); external 입력/default는 기존 UTF/no-NUL 검사, bound, two-pass logical debit 유지. 같은 immutable layout의 live root text copy_same_layout는 owning ValueInput export 없이 source owner view를 target의 동일 owner 후보로 1회 복사, revision/limit/allocator/strong guarantee 유지. root init_text source clone은 동일 layout identity일 때만 Unicode 재검증 제거. clone_record의 text vector/field는 기존 same-layout copy(null origin 내부 계약 또는 동일 layout identity)에서만 copy-only debit, 별도 layout remap(origin 지정)에서는 기존 검증 유지. 기존 clone_record callers 확인: init_structure(source) 같은 layout clone/stage, subtree copy는 origin 명시. 다른 native/default/외부/decoded input에는 validated bypass 적용 금지. 기존 StringSampleStorage::assign 및 store_validated_key_text 두 private 함수 제거, 별도 class/file 없음. native_text_test에 양 String8/16 70,000-unit 동일 layout copy의 정확한 1-pass logical budget, clone 작은 예산, no-memory/budget 실패 시 기존 revision/owner/value 및 invalid external Unicode 거부 fixture 추가(미실행). 제품 1/시험 1 수정, 143 참고치. Core ValueCodec read_wstring은 marker/odd bytes/endian/UTF/wire allocation 검사 및 내부 NUL 정책이 native와 다르고 std::basic_string 표준 allocator 출력만 지원, Core strict 및 native 검증/실제 copy 보존. 003i4에서 GraphReader/flat/bare preflight 및 scalar/collection/aggregate 공통 경계 감사 마무리, 남은 위험 기록. canonical/main/DynamicType/pinned Core 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003i2: Map key validation/lookup 중복 제거 (PARTIAL, 검증 OPEN)

부모 `7bd820e444450a4a53e2f150f94b86e4dad5a04a`. DCR-390 PENDING. NativeData::find_map_entry의 기존 validate_key에서 fixed key의 검증된 FixedScalarValue를 선택적으로 전달; 동일 함수 호출 내 NotFound 이후 scalar/compound Map 신규 key slot에 그 값을 저장. String8/16 key는 기존 bound+valid_utf8_no_nul/valid_utf16_no_nul 검증과 동일 입력이며 callback/변경 없이 owner local slot으로 1회 복사, copy work/max_size/cap/할당 실패 유지. NativeData의 StringSampleStorage::assign 원문 확인(동일 Unicode predicate). public validate/parse/format/lookup의 기존 검사 유지. root/loan compound insert의 사전 find_map_entry 제거, prepare_map_child의 unique lookup 사용; 기존 AppendJournal, revision, reserve/index/entry 원자성 및 duplicate 정책 유지. 미사용 private equal_key_text 삭제(파일 내 선언 외 호출 없음). 긴 70,000-unit String8/16 key, scalar/compound map, tight work budget(150k steps/items/bytes), invalid NUL/surrogate, bound 초과, duplicate 및 old revision/count/value 보존 fixture 추가(미실행). 실제 allocator reserve 이후 실패의 retained capacity 정책은 기존과 동일, 일반 실패 시 전체 heap/RSS 불변 주장 금지. 제품 1/시험 1 수정, 신규 class/file 없음, 143 참고치. 다음 003i3: 문자열 저장/복사 경로 공통화 및 동일 schema trusted native copy, Core read/write 검증 경계 감사. canonical/main/DynamicType/pinned Core 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 사용자 003i 전체 요청, 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003i1: typed block fill의 중복 range/자기 복사 제거 (PARTIAL, 검증 OPEN)

부모 `a024eee8ac06e1643c7711537cdbb1952979e7d0`. DCR-389 PENDING. TypedBlock::fill_block은 이미 미발행 typed vector 범위에 callback이 직접 기록한 뒤 write_block으로 동일 range를 재검사/차감하고 memmove(source==destination)했다. 공통 private validate_block_domain<T>로 native Boolean/Char16/Enum/Bitmask 검사와 기존 raw write budget을 보존하며, fill은 최초 kind/range/width/alignment/overflow/budget 확인 및 callback 성공 뒤 필요한 domain 검사만 수행. 동일 주소 memmove, 두 번째 range 검사, 복사 비용 debit 제거; 일반 숫자/float fill은 추가 domain pass 없음. 외부 raw write는 기존 검증→memmove 및 overlap 허용, 실패 시 값 불변 유지. stage의 scoped authority/poison/abort/commit/seal 및 owner allocator 불변. pinned dds-cdr f9363e7a68124da5746da2ca1a2cc6383116c353 src/ValueCodec.cpp 직접 확인: primitive array는 raw width/read_array 위임, scalar bool은 canonical octet 검사, enum은 저장 폭만 해석, scalar bitmask read는 unused wire bits를 mask. 그러므로 native bulk 검사 전체를 제거하지 않는다. scalar/bulk Bitmask unused-wire-bit 정책 차이는 기존 동작으로 별도 normative 검토 OPEN; 이번 변경에서 의미 변경 없음. Narrow/Wide strict Core와 native no-NUL/default/owner 책임도 유지. Map find_map_entry→validate_key→write_field_value 중복 key validation 및 일부 조회 재실행 확인, 003i2 후보(동일 입력의 domain 검증 및 owner copy 구분, public raw/lookup semantics 유지); 문자열/collection probe와 Core budget 및 추가 경계 감사 OPEN. native_typed_block_extended_test에 Int32 4개 direct fill의 2 steps/4 items/16 bytes 성공, raw write의 별도 copy budget 실패, callback 성공 후 Boolean=2/Char16 surrogate/Enum unknown/Bitmask out-of-bound 검출, stage poison/abort 및 이전 장부/값/revision 보존 fixture 추가(미실행). 제품 1/시험 1 수정, 신규 class/file 없음, 파일 143 유지. 실측 속도 개선/zero-copy/표준 검증 완료 주장 금지. canonical/main/DynamicType/고정 dds-cdr 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 계정 사용량 직접 조회 불가로 소규모 배치 원격 저장 후 종료. 다음 RFA-003i2 Map key 중복 도메인 검증/복제 및 공통 검증 경로 감사.

## 2026-12-15 — RFA-003h2: collection fresh admission 공통화 및 map/text sizing copy 제거 (003h 제한 범위 소스 종료, 검증 OPEN)

부모 `ebc1316b11907b4e963727083485d12e1109ca8d`. DCR-388 PENDING. 003h1 root Array/Sequence schema admission과 003g aggregate의 old-record scan을 exact_replacement_shape 하나로 통합. 도달 가능한 불변 Layout을 budget 하에 순회하여 required Structure 내부의 Array/Sequence도 fresh shape 허용(primitive fixed/variable block, text, compound child); root scalar/text-only Union은 동일 schema 판정 재사용. root Map은 기존 empty→unique insert 및 compound default 정책 유지. optional compound, compound Union, nested Map 및 @non_serialized(상속 포함)가 있는 Structure/Array/Sequence schema는 clone fallback 유지; old-record scan 제거로 admission은 old 원소 수/registry 크기와 무관하나 실제 생성/검증/파괴는 여전히 값 크기 비용. 성공 revision에서 이전 ID/tombstone 재생성 및 stale handle 무효화는 독립 검토 OPEN. ConstBoundAccess private collection_text_units는 실제 Kind/variant/index 확인 후 길이만 반환; map_measure_entry는 key/value slot provenance 및 kind/variant 또는 child ID/parent/node 확인 후 key/value 길이 또는 fixed count 1 반환. GraphSizer는 기존 PrimitiveWirePlan::advance_size→고정 Core CdrSizeCalculator 호출 유지, map scalar/compound 및 String8/16 collection의 sizing owning export 제거. 실제 GraphWriter의 std::string/ValueInput export는 고정 Core API 및 native owner 정책 때문에 유지, public getter 의미 불변. 새 전용 class/file 없음, 파일 143 유지. 기존 003h1 fixture 확장: nested Structure→Sequence<Structure>와 primitive Array, 큰 값 size/serialize 일치 및 작은 budget/일반 allocation failure, Unknown alias String8/16 array/sequence explicit initial→exact RX, 긴 string map key/value sizing, nonserialized collection local 값 보존. 기존 duplicate key/malformed fixtures 유지, 모든 fixture 미실행. 정량 속도·allocation 감소율·표준 상호운용성·전체 완료 주장 금지. 003h 계획된 안전 범위 소스/감사 종료, 더 넓은 compound/optional/nested Map admission과 normative/AST/independent review OPEN. 고정 dds-cdr/main/DynamicType/승인 canonical 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 다음 RFA-003i: scalar/collection/aggregate 중복 validation 및 copy 전체 경로 감사, native domain과 Core wire validation/owner/atomicity는 구분하여 유지. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003h1: root collection fresh decode 후보 (PARTIAL, 검증 OPEN)

부모 `785eb3c7a35cc23fd64961f42afca262b1c86e9e`. DCR-387 PENDING. GraphReader의 root Map은 모든 old entry를 clear하고 unique insert하므로 기존 payload/registry/tombstone clone 없이 기존 init_structure/build_record의 empty map 후보를 동일 owner에 생성. compound Map entry는 기존 default 생성 및 unique/key validation 그대로 유지. root record-backed Array/Sequence는 도달 가능한 immutable layout의 모든 node를 budget 차감하며 검사; scalar/text, nested Array/Sequence, required Structure 및 optional scalar만 허용하고 Union/nested Map/optional compound/nonserialized/기타 미지원 shape는 기존 clone으로 fallback. 후보는 기존 build_record defer_initial로 생성; fresh_collection 전용 stage 상태(이동/재사용 포함)에서 기존 TypedBlock::prepare_decode_extent, rebuild_text 빈 owner slot, resize_elements→grow_compound(defer_initial) 공유; resize_elements 기존 예외 경계 유지. 이전 원소/default 복제 제거, Core count probe/CollectionCodec/element 검증/owner limits/authority/revision/seal/commit/abort 유지. root Map fresh 및 eligible collection의 이전 ID/tombstone 재생성은 revision 경계의 외부 handle 무효화에 의존; 전체 provenance/ID 계약 독립 검토 OPEN. 일반 Edit 및 primitive root count 경로 불변. native_final_aggregate_codec_test에 6개 root array/sequence/map text/structure 값 70,000-byte→small, 양 XCDR/endian/map profile, same-owner cap Edit clone 실패 대조 및 trailing/fault sweep/old value/charge/revision/old key 보존/제거 fixture 추가(미실행). 제품 1/시험 1 수정, 파일 143 유지. 다음 003h2: collection/map sizing의 owning copy 제거, fresh admission/fallback 및 nested collection regression 감사; 안전 범위 외 유지 근거 기록. canonical/main/DynamicType/고정 dds-cdr 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 사용량 직접 조회 불가, 사용자 003h 전체 진행 요청.

## 2026-12-15 — RFA-003g2: aggregate size/Union/read 중복 제거 및 fresh admission 보완 (003g 제한 범위 소스 종료, 검증 OPEN)

부모 `52c4915bb50ea9c4c27b5985be0440f25da668c8`. DCR-386 PENDING. 003g1 감사에서 Graph WirePlan은 @non_serialized 구조체 멤버를 건너뛰므로 fresh candidate가 기존 local 값을 없애거나 seal 실패할 수 있음을 발견; 원본 선언 member_sites(상속 포함)를 확인하여 해당 shape는 기존 clone으로 fallback하도록 수정. 이 예외의 소스 회귀 fixture 추가. StagedWrite::select_union_for_decode의 discriminator FixedScalarStorage::prepare 및 union_branch_for 중복 사전 호출 제거, 기존 select_union_candidate 내부 1회 검증/선택 및 scalar default만 생략하는 옵션 재사용; compound default/descendant 생성 유지, seal의 별도 후보 invariant 검증 유지. Flat/graph의 scalar text prefix probe, scratch budget, Core read를 PrimitiveScalarCodec::read_budgeted 공통 함수로 이관; bare root의 기존 debit은 변경하지 않음. root/slot 문자열 길이 조회를 ConstBoundAccess private text_units로 공통화, graph root/member 및 flat aggregate size에서 owning ValueInput export 제거; actual encode는 Core std::string API 때문에 복사 유지. Graph collection/map sizing은 003h~i OPEN. 70,000-byte required nested structure 및 scalar-only Union의 크기 계산 작은 budget/할당 실패, same-owner cap old→small same branch, 다른 branch/no-active, truncation/fault sweep/장부/revision 보존, @non_serialized local 값 보존 fixture 추가. 양 XCDR1/2/endian, Union FINAL/APPENDABLE/MUTABLE 대상. 기존 optional scalar/compound fixtures 유지. 003g1의 fresh 대상은 필수 nested Structure와 scalar/text field/optional scalar 및 root scalar/text-only Union 중 nonserialized 없는 shape; 복합 branch/collection/optional compound/tombstone은 기존 clone. 제품 2/시험 1 수정, 신규 전용 클래스/파일 및 파일 삭제 없음(143 참고치); flat plan과 graph plan의 admission, budget, framing, prefix semantics 차이로 무근거 통합 금지, 후속 공통 책임 감사 OPEN. 003g 안전 범위 구현 및 소스 감사 종료; 더 넓은 compound fresh construction/Unknown default/optional compound 및 전체 normative/AST/independent review OPEN. 기존 main/DynamicType/고정 dds-cdr/승인 canonical 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci]. WP13/WP14/G1~G7 OPEN. 다음 RFA-003h compound collection: array/sequence/map exact RX의 old elements clone/default/resize 및 same-owner candidate, nested ownership/Unknown default/atomicity 검토. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003g1: exact aggregate fresh shape 후보 (PARTIAL, 검증 OPEN)

부모 `d5010d4d29522fd29b750b4290cdc91ef34477e7`. DCR-385 PENDING. 기존 flat FINAL/graph decoder가 공통 begin_decode→begin_stage→prepare_payload_candidate→init_structure clone으로 이전 모든 field/children/text를 복제하던 경로를 확인. 전체 교체가 가능한 root Structure(필수 nested Structure 및 scalar/text/optional scalar)와 scalar/text-only root Union에 제한하여 기존 immutable resolved field/slot schema를 검사하고 init_structure/build_record의 defer_initial 경로로 미발행 shape를 직접 준비, 기본값/이전 값 복제 생략. 후보는 동일 owner이며 기존 layout/authority/revision/limits, read_slot/write_slot, Core exact decode, validate_candidate 및 seal/commit/abort 유지. Optional compound, compound Union branch, collection 및 tombstone이 있는 shape는 기존 clone 유지; 기존 일반 Edit/clone 및 leaf/primitive decode 변경 없음. Eligibility scan 작업량 차감, fallback에 추가 debit 가능; 성능 실측 및 구조적 provenance/외부 handle 전체 감사 OPEN. NativeData 제품 1 수정, native_final_aggregate_codec_test에 필수 nested structure의 70,000-byte old text→small, 양 encoding/endian 및 flat/graph, 실제 owner cap에서 Edit clone 실패 대조, trailing 및 allocation failure sweep/값·장부·revision 보존 시험 추가(미실행). 제품 143 유지. 다음 003g2: scalar-only Union 대용량 branch/optional scalar graph regression과 중복 discriminator 검증 및 scalar read 경로 감사·안전한 공통화, file/class 실제 책임 판단. 고정 Core/main/DynamicType/canonical 불변. 컴파일/시험/CI/benchmark/독립 리뷰 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 사용량 직접 조회 불가, 사용자 003g 전체 진행 요청.

## 2026-12-15 — RFA-003f2: bare root text size/preflight 복제 제거 및 scalar/text 회귀 감사 (003f 소스 범위 종료, 검증 OPEN)

부모 `abc2aeec2b0b4fc429d6bf8f73fb821dee6a0813`. DCR-384 PENDING. 기존 DynamicEncoder::size/bind_sample은 70,000 unit 등의 길이 계산만 위해 owner allocator 문자열을 owning ValueInput으로 복제했다. ConstBoundAccess private root_text_units에서 동일 authority/revision/layout 및 실제 kind/variant 확인 후 count만 반환하고 상수 작업 debit; 기존 PrimitiveWirePlan::measure→고정 CdrSizeCalculator 재사용. serialize_into preflight/size의 문자열 복제와 길이 비례 budget 제거; 실제 encode는 기존 owning export 1회 유지하며 capture를 직접 사용. pinned dds-cdr `f9363e7a68124da5746da2ca1a2cc6383116c353` ValueCodec.h/.cpp 직접 확인: std::string/std::u16string 전용, view/custom allocator overload 없음. NativeData의 SampleStorageAllocator/owner quota를 std::allocator로 변경하거나 Core 우회/별도 wire writer/새 wrapper class를 만들지 않는다. Core Strict는 wire 길이/marker/UTF 검증, native는 별도 no-NUL/도메인 및 owner 후보 검증(특히 wide interior NUL Core 허용, DAT 거부); 양쪽 검사 유지. StaticTextCodec::size/encode/decode는 std allocator 값과 동일 Core 사용, DAT 비의존 유지; 공용 wire 구현은 이미 Core. f1 prepare_payload_candidate/begin_stage/commit 경로 및 fixture 소스 재검토: domain InvalidArgument→Malformed, layout mismatch InvalidArgument, same-owner stage/rollback 유지; malformed와 잘못된 target 동시 발생 우선순위는 DCR-383 리뷰 OPEN. native_text_codec_test에 70,000 unit size와 작은 span preflight의 0 byte budget/ordinary allocation failure, size 출력 보존, 독립 wide interior NUL 실패 후 값/revision/owner charge 보존 추가. native_dynamic_codec_extended_test enum invalid 99 및 valid 7 allocation sweep과 기존 값/charge/revision 보존 추가(양 XCDR/endian 기존 루프). 실제 제품 2/시험 2 수정, 제품 수 143 유지. bare root 003f 계획 소스/감사 범위 종료; graph/aggregate text traversal 및 추가 copy/validation 비용은 003g~i 범위에 남김. 정량 개선, 무할당 encode, zero-copy, 독립 리뷰 통과 주장 금지. 승인 canonical/main/DynamicType/고정 dds-cdr 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], 전체 normative/AST 및 DCR-383/384 독립 리뷰 OPEN, WP13/WP14/G1~G7 OPEN. 다음 RFA-003g: 구조체/Union exact decode의 기존 payload clone 및 신규 후보/기본값/optional/branch 보존 경로 감사; 안전한 전체 교체만 최적화한다. 계정 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003f1 최신 재개/개발 상태

[CURRENT_CHECKPOINT.ko.md](CURRENT_CHECKPOINT.ko.md) 및 [RFA_RESTART](design/r2_3/RFA_RESTART.ko.md) 우선. 부모 `c7f31ca94e021b813dadb1f36d9dc745990f8e51`; bare scalar/string exact decode의 old clone 제거, 동일 owner와 기존 검증/commit 재사용. Core scratch 및 native Unicode 검증 유지. DCR-383 PENDING. 다음 RFA-003f2 text encode owning export/borrowed view 및 Core API/검증 경계 감사, scalar regression과 f1 fixture 검토; 안전한 실익 있는 최적화만 수행. 컴파일/시험/CI/benchmark/독립 리뷰 미실행. 최신 원격 HEAD 확인 후 재개. main/고정 CDR 변경 금지, 파일 수 목표 없음.

## 2026-12-15 — RFA-003e2 최신 재개/개발 상태

[CURRENT_CHECKPOINT.ko.md](CURRENT_CHECKPOINT.ko.md) 및 [RFA_RESTART](design/r2_3/RFA_RESTART.ko.md) 우선. 부모 `5b3a5851c6e6455a2fe48b4df5e6e700f1634d5b`; ScalarSample/StructureScalarSample 제품 prototype 삭제, 남은 scalar_sample_test 및 loan_clone_allocation_test 공통 NativeData/LoanLease/ValueLayout/TypeView로 이관. 003e1+003e2 계획 소스 반영 완료, DCR-381/382 PENDING 검증. 정적 KeyWriter/Layout 및 allocator/PMR/TypeView 유지, 상속 일반 Key 표준 판정 OPEN. 다음 RFA-003f scalar/string exact decode 복제/중간 버퍼/검증 비용 감사 및 최적화. 컴파일/시험/CI/benchmark/독립 리뷰 미실행. 최신 원격 HEAD 확인 후 재개. main/고정 CDR 변경 금지, 파일 수 목표 없음.

## 2026-12-15 — RFA-003e1 최신 재개/개발 상태

[CURRENT_CHECKPOINT.ko.md](CURRENT_CHECKPOINT.ko.md) 및 [RFA_RESTART](design/r2_3/RFA_RESTART.ko.md) 우선. 부모 `3487f4a05f345a7d1ee47c55c7d171f04fda13e3`; dynamic FixedScalarKeyHash 제거, 기존 CanonicalKeyProjection/BoundKeyHash로 상속 root Boolean/Int32 범위 이관, TypeObject import NativeData fixture 이관. Static writer/layout 및 남은 ScalarSample/StructureScalarSample 유지. DCR-381 PENDING. 다음 RFA-003e2 legacy scalar/structure와 owner/loan/clone/failure fixture의 실제 기능·caller 감사 및 공통화. 전체 inherited key/플래그 표준 판정 및 전체 caller 감사 OPEN. 컴파일/시험/CI/benchmark/독립 리뷰 미실행. 최신 원격 HEAD를 확인해 재개. main/고정 CDR 변경 금지. 파일 수 목표 없음.

## 2026-12-15 — RFA-003d 최신 재개/개발 상태

[CURRENT_CHECKPOINT.ko.md](CURRENT_CHECKPOINT.ko.md) 및 [RFA_RESTART](design/r2_3/RFA_RESTART.ko.md) 우선. 부모 `15e5b374bb3e5585c7173703caa444f0155fe895`; bare primitive root exact Array/Sequence decode의 old 원소 전체 복제 제거, 동일 owner final-extent candidate와 기존 검증/commit 사용. 일반 edit/graph/aggregate 경로 불변. DCR-380 PENDING. 다음 RFA-003e scalar/structure/key 실제 caller 정리 및 기능 보존 이관; 이후 graph/aggregate 복제/중복 domain scan 비용 감사. 컴파일/시험/CI/benchmark/독립 리뷰 미실행. 최신 원격 HEAD를 확인해 재개. main/고정 CDR 변경 금지. 파일 수 목표 없음.

## 2026-12-15 — RFA-003c 최신 재개/개발 상태

[CURRENT_CHECKPOINT.ko.md](CURRENT_CHECKPOINT.ko.md) 및 [RFA_RESTART](design/r2_3/RFA_RESTART.ko.md) 우선. 사용자 DCR-378 지침에 따라 파일 수 목표 없음. 부모 `7d86b0dbe14f0ecc084c21eaba2bfa9522ab0490`; legacy TypedCollectionReadStorage/DecodeStage 제거, TypedBlock private alias, 공통 stage/allocator 시험 이관. 제품 146개는 관찰치. DCR-379 PENDING. 다음 RFA-003d primitive root exact decode의 기존 전체 payload 복제 제거 가능성 감사 및 안전한 최적화, 이후 scalar/structure/key caller 정리. 컴파일/시험/CI, 벤치마크, 독립 리뷰 미실행. 원격 HEAD를 확인하여 재개. main/고정 CDR 변경 금지.

## 2026-12-15 — 사용자 지시 정정: 파일 수 목표 폐기, 구조·실행 최적화 우선 (CURRENT, 최우선)

사용자 원문: "목표가 꼭 50개는 아니야 최적화가 필요하다는 얘기야". 기존 제품 50개 이하/46개 후보는 강제 목표·완료 조건·진척률 산식이 아니다. 아래 및 과거 문서의 수치 목표, 목표 대비 감축률/잔여 감축 수는 역사 기록으로만 취급한다. 현재 제품 147개(최초 163개 대비 16개 제거)는 관찰 지표일 뿐 성능 개선 증거나 진척률이 아니다.

- 표준 의미/기능, 정확성, 실패 원자성, 소유권, 자원 한도, wire 호환성 및 승인된 모듈 경계를 보존한다. 승인 canonical 42 계약, 단일 공통 TypeArena/NativeData/registry, Traditional/Modern 독립 binding 및 static DAT 비의존, 고정 dds-cdr 직접 재사용은 그대로 유지한다.
- 실제 중복 책임/상태/변환/검사/호출 경로를 근거로 최적화한다. 파일과 클래스는 응집도, 결합도, 변경 영향, 컴파일 의존성, 테스트 가능성, 공개 API/ABI, 실제 hot path의 시간·메모리 비용을 보고 통합 또는 분리한다. 파일 수 때문에 giant header, 추가 wrapper, 기능 삭제, 성급한 추상화, 불필요한 CPP 분리 등을 하지 않는다. 필요한 경우 파일 증가도 허용한다.
- 각 변경은 기존 main/DynamicType/현행 공통 구현 및 표준/계약을 대조하여 필요성, 중복 여부, 호출자, 비용 가설, 보존 기능 및 회귀시험 계획을 기록한다. 성능은 이후 동일 환경·동일 데이터·동일 설정의 전후 benchmark로 검증한다(생성/접근/대량 collection/직렬화·역직렬화, CPU 시간·할당/복사·peak 메모리·대형 payload). 측정되지 않은 개선은 기대 효과 또는 가설로 명시한다. 파일 수로 성능을 추정하지 않는다.
- 완료 판정은 책임과 의존성의 적절성, 실제 불필요한 중복 제거, 기능/표준 보존, 독립 리뷰 및 기존 승인 검증 gate로 결정한다. 숫자 목표로 batch를 강행하지 않는다. 진행 보고는 완료 책임/구조 변경/미검증/실측 증거 중심으로 한다.
- RFA-003b 실제 제품 커밋 `0ffee45bc2f4c2d0bf87ec22c87a34dd9de06c7d`, 다음 RFA-003c는 TypedCollectionValues/legacy storage/stage의 실제 사용 관계부터 분석하고 이점이 입증 가능한 범위만 변경한다. ScalarSample/StructureScalarSample 등도 실제 책임을 확인 후 유지/통합/분리 판단. 기존 삭제분은 자동 복원하지 않되 기능 보존 및 구조 적정성을 리뷰한다. 이번 DCR-378은 사용자 지시의 정정 문서만 변경한다. 빌드/시험/CI 금지 및 [skip ci], 배치별 nonforce commit, 사용량 규칙, WP13/WP14/G1~G7 OPEN 유지.

## 2026-12-15 — RFA-003b 최신 재개/개발 상태

[CURRENT_CHECKPOINT.ko.md](CURRENT_CHECKPOINT.ko.md) 및 [RFA_RESTART](design/r2_3/RFA_RESTART.ko.md) 우선. 부모 `77382b256734239bc74856c8fbaf1c624fd70b08`; Boolean/Int32 Array/Sequence 전용 sample/binding 및 helper 11개 삭제, 공통 NativeData/DynamicCodec fixture 이관, Union instance cap fixture 수정. 제품 147개. DCR-377 PENDING. 다음 RFA-003c TypedCollectionValues alias 이관과 legacy storage/loan/stage 및 ScalarSample/StructureScalarSample 잔여 caller 정리. 컴파일/시험/CI 및 독립 리뷰 미실행. 실제 원격 HEAD를 확인하여 재개. main/고정 CDR 변경 금지.

## 2026-12-15 — RFA-003a 최신 재개/개발 상태

[CURRENT_CHECKPOINT.ko.md](CURRENT_CHECKPOINT.ko.md) 및 [RFA_RESTART](design/r2_3/RFA_RESTART.ko.md) 우선. 부모 `17fd5e140e236e9571d917b7382477eaf9143d8d`; Int32DiscriminatedUnionSample 삭제 및 NativeData fixture 이관, 제품 158개, DCR-376 PENDING. 다음 RFA-003b primitive collection sample/binding/layout 공통 이관; 나머지 함수/알고리즘 의미 감사 OPEN. 컴파일/시험/CI 및 독립 리뷰 미실행. 실제 원격 HEAD를 확인하여 재개. main/고정 CDR 변경 금지.

## 2026-12-15 — RFA 구조 정리 재개 (최신; 과거 NO-GO/다음 작업보다 우선)

[새 창 인계 문서](design/r2_3/RFA_RESTART.ko.md) 필독. 최신 HEAD 확인 후 현재 RFA 작업을 진행한다. 마지막 실제 코드 `55045cdfa4ec5eabdba3591ef67b951544791ff7` (RFA-002b, 제품 159개, 초기 163개에서 4개 삭제). main `465a1db1800869249ad7a7a0b8fae80d394e8c0a` 23파일과 DynamicType `8cb26cde218ff5fbc67a12ca5886a5c6e9c62d91` 핵심 4파일을 비교했다. 현재 전수 함수/알고리즘 추적은 OPEN. 기존 코드는 필요한 구현 참조용이며 파일/클래스 보존 의무 없음. dds-cdr `f9363e7a68124da5746da2ca1a2cc6383116c353` 실제 공통 Core 재사용 및 변경 금지. 제품 50개 이하 목표(46개 후보, 기능/격리/ABI 우선), 승인 R2.3 `1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4` 42 계약/11 WP 유지. 다음: main 23파일 및 DynamicType 핵심 책임을 실제 클래스·함수·알고리즘 기준으로 추적한 뒤 RFA-003a union/collection 전용 구현 이관 및 제거. 구조 정리 후 독립 리뷰 준비; 잔여 기능 개발은 보류. D1 OWNER_APPROVED/TECHNICAL_CONDITIONAL_GO, G1~G7/WP13/WP14 OPEN. 전체 구현 후 빌드/시험/CI, 현재 [skip ci]. 배치마다 커밋 및 HEAD 확인. 사용량 직접 확인 불가 시 명시적 다중 배치 지시 없는 경우 1배치. 이번 인계는 문서만 변경.

## 2026-12-13 — R2.1 복구 및 공용 collection read lease (최신)

- 복구 입력 `aa48bb60`, SHA256SUMS 11/11 및 Git tree 일치. 설계 `668f0dc`, 소스 `a69455c`에서 Int32/Boolean 고정 배열과 기존 시퀀스 read lease owner를 공용화. [재개](design/r2_1/implementation/RESTART.ko.md), [이력](design/r2_1/IMPLEMENTATION_HISTORY.ko.md).
- 신규 소스는 미검증. 승인된 전체 내부 구현 → 컴파일/빌드 → 모듈별 시험 → 통합시험. 전체 D1 NO-GO, 공개 ABI와 표준 미결 사항 보류, 고정 Core/main/stable/설계 브랜치 수정 및 미검증 push 금지.

## R2.1 첫 구현 배치 및 이력 (2026-12-12 KST)

- 별도 `xtypes-redesign-r2-1-impl-wire`에서 기존 TypeObject wire/DTO의 native 경계를 옮기는 첫 배치만 승인했다. 전체 D1 NO-GO를 유지한다. [구현 이력과 검증 범위](design/r2_1/IMPLEMENTATION_HISTORY.ko.md).
- 사용자 지시로 컴파일·시험은 후속 배치로 미뤘다. 역사적 검증은 각 기준 SHA로 추적한다.

## DCR-020 — 사용자 요청: 구조 단순화 필수 독립 리뷰
- 현재 41개 계약/92 edges 및 제품 코드는 그대로. Fast DDS/Cyclone DDS 실제 고정 소스 트리 비교, 12개 관리 그룹+외부 CDR의 41/41 매핑 및 그룹 DAG(35 edges, cycle 0) 추가. [검토 요구](design/r2/DCR_020_SIMPLIFICATION_REVIEW.ko.md). 최종 리뷰 README/PROMPT/GATE에 반영. 숫자 강제 금지, static/dual PSM/TW/host 격리 및 기능 보존. 독립 리뷰 결과와 사용자 승인 전 실제 구조 변경/구현 금지. D1 No-Go.

## R2 독립 리뷰 제출 자료 (DCR-019 및 최종 도식)
- 계약 기준 50ec0378906a75bc53b4d3284e39fed93d0cc083; 도식 생성 07d4260557d4b6b2755cc2966c429d1a692f1e98. 41 modules/92 edges, no cycle; 41/41 header blob agreement; 59 SVGs; 325 canonical existing records, 104 source paths, 182 Traditional rows/51 flagged choices, 73 Modern documented entries plus source-only; 65 findings = 59 REVIEW + 6 REVIEW_WITH_LIMITATION; all independent disposition OPEN. Product/build/test source 215 paths unchanged.
- 현재 **REVIEW_READY_WITH_LIMITATIONS / D1 NO-GO**. [최신 리뷰 패키지](design/r2/review_final/README.ko.md), [G1~G7 간소화 점검](design/r2/review_final/GATE_STATUS.ko.md), [프롬프트](design/r2/review_final/REVIEW_PROMPT.ko.md). 독립 리뷰에서 설계 적절성 판단, 기존 지적사항 확인, 표준 해석 선택. 실제 DDS Core public PSM ABI headers 미확보, 완전한 source method parity 및 AST 검증 아님; exact ABI freeze 아직 아님. 사용자 D1 Go 전 구현/컴파일 금지. 이전 review_candidate/diagrams/기존 상태 항목은 역사적 자료. A/B/C 원본 지적사항 확인 완료. G1~G7은 제출 전 간소화된 누락·일치 점검이며 별도 컴파일 게이트 없음.

## DCR-018 — model/default 및 XML inventory 정밀 대조
- [설계](DCR_018_MODEL_DEFAULT_INVENTORY.ko.md): actual TypeRef/Metadata/Arena/MemberDefaults and XML source inspected. Named collection sidecar, bare arena provenance invariant, Unknown default 5-operation matrix, FactoryContext lifecycle. XML 4 historic rows = 2 declarations; 2 duplicate aliases explicitly marked, raw 382 records retained. Original audit 59 REVIEW/6 GAP, independent closure none. 4 header groups synchronized, DAG unchanged. Old review candidate explicitly stale, final diagrams deferred. D1 No-Go, no production edits.

## DCR-017 — 원본 리뷰 대조 및 파일 전환 원칙
- R1 A/B 사용자 업로드 원본, C Library의 18 findings 원문 확인; 65/65 original IDs matched; 56 review candidates, 9 design gaps. Independent closure 없음.
- DCR-017: framed prefix requires explicit transport extent; receive-only compatibility, optional allocation-free diagnostics, bulk capacity measurement, Core symbol routing and concurrency/cache policies. 5 contract headers + manifest synchronized. Existing candidate diagrams stale, final freeze 후 재생성. [파일 역할/구현 전환](design/r2/README.md). D1 No-Go. 제품 소스 및 컴파일 없음.

## 2026-12-12 — R2 DCR-013~016 및 독립 리뷰 후보 패키지

- DCR-013 0db74a5dee6a65c41b5d2719d3eb4cd54125a63d (recursive execution/SIZE), DCR-014 e92b62bc4cbdf0693d6e1bbbefadf7d706366b0f (class migration/optional interop), DCR-015 431a406cdcc69ff9104626a1c23ed50789c00fb0 (canonical identity profile/standard decisions), DCR-016 aae04ae61971af7b6644d71cce60bdb85317ce16 (key proof/PSM/built-ins). 41 logical nodes/94 edges; 41 physical target rows; 41/41 exact Git blob agreement, 252 draft declaration/alias records. 382/382 class candidate dispositions (140 records in 14 directly inspected files, 327 product +55 draft); 104/104 source paths, 65/65 finding evidence links (OPEN). Product/build/test comparison 215 paths, 0 changes. 
- 도식 생성 c26f8dd6234cf27fd0c68baf0d4e08524cfa69e3: 53 SVGs (41 module declaration/migration + 2 overview + 6 sequence + 4 state), source DOT/index/HTML and reproducible JS generator. Latest candidate diagrams in design/r2/review_candidate; old diagrams historical. [review packet](design/r2/review_candidate/README.ko.md), [G1–G7](design/r2/review_candidate/GATE_STATUS.ko.md). Independent architecture/gap review candidate only, NOT final closed detailed design. D1 No-Go; exact S05 PSM ABI/API docs, remaining class/method and original A/B report verification, detailed Core/rule contracts remain. Original A/B exact raw files not found via Library search, C found. No implementation/compile/test. Final diagram regeneration and identical final review commit only after remaining full design freeze per owner. 

## 2026-12-12 — DCR-011/012 PSM 및 wire binding 상세 보강

- DCR-011 e67b0ea33ea4c9463081bb83bca361364d53d902: Annex C 182/182 normalized count/checksum, Traditional 182 signature candidates (51 flagged), Modern 17 source surfaces. Exact ABI/API docs/semantic decisions OPEN.
- DCR-012: WireSchema/ConversionPlan/DYN/SUP_DYNAMIC private states, DAT binding/transaction boundary 및 quota propagation; 5 headers + manifest synchronized. Annex B mask conflict S04 and DTO legality audited. 65 review rows linked to candidate design evidence, status unchanged OPEN. DAG 39 modules/85 edges, acyclic; static and TW closures checked. No compilation/implementation. D1 No-Go; final diagrams not regenerated yet. Remaining: exact PSM/ABI, standard decisions, recursive execution/binding, 382 class disposition, individual review original comparison and final G1–G7 audit.

## 2026-12-12 — DCR-009/010 DAT 및 Beta 확장 설계

- DCR-009 83a7a6f4d8161ce8d2ba5176216fad6e1c1c5fdc: DAT contract/header, native MemberId handle/selector, map key domain, explicit promotion allowlist, storage quota, 83 PSM rows의 의미 근거 보강. 1.3 p39/205–209 및 Beta p255–256 실제 첨부 확인. S08/PSM exact mapping OPEN.
- DCR-010: 1.4 changebar 63/63 issue별 영향 모듈/대응 후보 매트릭스; clean Beta의 fixed decimal, key payload, QoS 옵션, RTPS ID 차이, discriminator, XML/profile 원문 주요 부분 대조. S14–S16 OPEN_BETA. 1.3 정식 기준 유지; 1.4 전체 규범 및 IDL exact mapping 미완. 독립 리뷰 제출 전 G1~G7 미결 및 최종 도식 재생성 필요. D1 No-Go, 제품 코드/컴파일 없음.

## 2026-12-12 — DCR-007/008 독립 리뷰 설계 보강

- DCR-007 (0018148c6b2046a0c2dfb4d9a8f4dbeedad42c27): TW/TYPEID/LOOK/REGISTRY/MATCH 설계 계약 5개와 manifest 동기화; 39 modules/85 edges, no cycle. DCR-008: physical target 39개 후보, baseline source tree 경로 104/104 및 382 class record path coverage, 대상 제품 소스 baseline 차이 0. Modern 2012 원본 source/doc 초기 대조, 정확한 전체 매핑은 OPEN. Changebar 63 issue markers 확보. 독립 리뷰 요청서 초안: design/r2/INDEPENDENT_REVIEW_REQUEST_DRAFT.ko.md. D1 No-Go: G1~G7 전체 상세 설계 완성/최종 다이어그램 재생성 후 단일 commit 리뷰. 실제 구현/컴파일은 D1 Go 이후. 새 파일: design/r2/DCR_008_PHYSICAL_BOUNDARIES.ko.md, audit/PHYSICAL_TARGETS.tsv, audit/PSM2012_SOURCE_CHECK.ko.md. 기존 도식 및 dependency_closure.json은 이전 기준이며 최종 갱신 전 최신 증거로 사용 금지.

## 2026-12-12 — 원본 기준 자료 재확보 및 1.4 Beta 추적

- 사용자 업로드 XTypes 1.3 PDF 및 Modern PSM 소스/API 아카이브 SHA-256 기존 기준과 3/3 일치. 기존 프로젝트 1.4 Beta PDF도 해시 확인. [자료 확인 및 버전 추적 방침](design/r2/audit/REFERENCE_INPUTS_2026-12-12.ko.md). 1.3 정식 적합성 유지, 1.4 Beta 변경 영향은 별도 추적하고 기존 동작 변경은 승인 후 결정. 원본은 Git에 복제하지 않았으며 새 작업 환경은 첨부 접근 확인 필요. G6 전체 매핑/버전 차이 감사 미완료, D1 No-Go. 설계 완료 및 독립 리뷰 직전 전체 다이어그램 생성, D1 Go 이후 실제 구현/컴파일.

## 2026-12-12 — 최신 사용자 지시: R2 설계/구현 검증 분리 (D1)

- R2 상세 설계 완료 → G1~G7 설계 관점 검증 → 전체 모듈/클래스/시퀀스/상태 다이어그램 일괄 재생성 → 동일 설계 기준 독립 리뷰 → 리뷰 반영 및 사용자 D1 Go 승인 → 실제 구현 및 컴파일/시험 순서. 이 지시가 기존의 독립 리뷰 전 컴파일/물리 빌드/실행 요구에 우선한다.
- 설계 단계는 계약 선언, 상태/수명/오류/예산/ABI 방침, 논리 DAG, 표준 조항 추적, 클래스별 이관, 검증 시나리오 및 CMake target/include/link/install 경계의 설계 명세를 감사한다. 구현 코드를 만들거나 컴파일/링크/설치/실행/골든 바이트/벤치마크를 수행할 필요 없다. 설계 선언도 컴파일 선행 조건이 아니다. 미실행 시험은 구현 검증 단계로 명시 이관하며 PASS로 기록하지 않는다. 설계 증거와 구현 검증 증거를 분리한다. 기존 G1~G7의 설계 미결 항목은 그대로 해결해야 한다.
- 전체 다이어그램은 상세 설계 완료 후 독립 리뷰 직전에 한 번 일괄 갱신; 제품 소스 및 설계 인터페이스만 포함하고 시험/예제 제외. D1 승인 전 제품 구현 변경 금지. 필요한 원본 표준/자료를 확보할 수 없으면 정확한 파일명/버전/링크/필요 이유를 사용자에게 알려 업로드 요청하고 독립적으로 진행 가능한 설계를 계속한다.
- DDS-XTypes 1.3 formal/2020-02-04 및 Annex B/C normative IDL, DDS-PSM-Cxx 1.0 ptc/12-10-03 sources / ptc/12-10-04 API documentation은 정확한 PSM 검토에 우선 확보. 1.4 beta는 별도 참고. 고정 Core/제품 소스는 우선 GitHub/Space 활용. main/stable/CDR 및 수동 Actions 변경 금지.

## 2026-12-12 — R2 DCR-006 규범 및 게이트 상세 후보

- [DCR-006](design/r2/DCR_006_NORMATIVE_GATE_DETAIL.ko.md) (commit `34642ba6972075ce93b8084dc5c65d36402a88ff`): XTypes 1.3 TypeLookup 다중 root/opaque continuation/SCC 및 MATCH reader policy, writer offered representation 대조. 인터페이스와 상태/시퀀스 상세 후보, FRONT/GEN/SUP 계약 및 G1~G7 종료 근거 추가. 논리 DAG 39 nodes/84 edges, 선택 헤더 10/10 manifest 본문 일치, Annex C inventory 157 operations+25 properties 확인. 컴파일/런타임 검증 아님.
- D1 No-Go. 다음: DCR-006 선언 동기화 → 정확한 PSM/archive/remaining DAT/Core 설계 → 물리 target/클래스별 이관 및 전체 generator 검증 → 동일 review candidate 동결. 제품 소스 수정 및 독립 리뷰 제출 금지. Codex 사용량 직접 확인 불가.

## DCR-005 — LOOK/REGISTRY/MATCH declaration synchronization
- Added store incarnation and retained-byte/pinned-snapshot limits, explicit registration root, endpoint participant incarnation and pending policy revision/requested root. Manifest and three header bodies checked for exact agreement. These fields are design candidates; native-evidence proof, token uniqueness, normative QoS/wire mapping and implementation semantics remain OPEN. No compiler/runtime test in this batch. D1 No-Go.

## DCR-004 — 상태 계약 후보
- [LOOK/REGISTRY/MATCH 상세 설계](design/r2/LOOK_REGISTRY_MATCH_DETAIL.ko.md) 추가. 선언 보강 및 표준 대조/검증 미완. D1 No-Go, 제품 변경 없음. 다음: 계약 manifest 동기화 및 G1~G7 잔여 설계.

## 2026-12-12 — R2 DCR-003 TypeObject 독립 DTO 설계

- 부모 `2c5e05fa91901f46ee31b2d780619954cf58225c`. [DCR-003](design/r2/TYPEOBJECT_DTO_DETAIL.ko.md): Complete/Minimal 각 10개 wire record 및 TypeIdentifier/Annotation/TypeInformation leaf 선언, optional absent/present-empty 분리, non-wire provenance 분리 후보. 실제 제품 헤더 수정 없음.
- 새 설계 TOBJ_DTO는 COMMON만 include. 정확한 8개 설계 헤더를 별도 디렉터리에서 GCC14.2/Clang17 각각 8/8 C++17 strict syntax 통과, 제품/CDR include path 없음. CDR placeholder이므로 link/codec 시험 아님. 전체 generator/도식·물리 target/PSM/remaining contracts 및 독립 리뷰 OPEN, D1 No-Go.

---

## 2026-12-12 — R2 DCR-002 DAT/Wire/Core 상세 설계 후보

- 부모 `749a1ad6ee61bac2da0d909d38d2aab7f50c5952`. [DCR-002](design/r2/WIRE_DAT_DETAIL.ko.md) 및 CONTRACTS.md/생성 헤더 8개 갱신. DAT instance/intent/state, WireSchema/IR/plan, evidence scope, bare decode, explicit profile, Core allowance 후보 반영. XTypes 1.3 Table 60 vs RTPS 2.5 Table 10.3 식별자 불일치 확인; 고정 Core 5개 헤더 원문 확인. 논리 39개/84개 및 필수 폐포 재검사.
- 기존 Modern 원문 감사 기록 재발견. 이번 환경 원본 archive 확보 못함. exact PSM, DTO actual leaf, 표준 OPEN 결정, 물리 target/클래스 이관/생성 도식·컴파일 검증 남음. D1 No-Go, 리뷰 준비 완료 아님. 제품 소스/main/stable/CDR 및 수동 Actions 변경 금지.

---

## 2026-12-12 — R2 DCR-001 DAT/PSM 상세 계약 후보

- 부모 `d3870f47858d40b2975d123c091f02e7f0016d66`. [DCR-001](design/r2/DAT_PSM_DETAIL.ko.md): instance/layout/address identity, collection insertion intent, storage/loan/staging state, promotion/bulk/factory/error 경계 및 DAT-A01~A11 acceptance 명세를 추가했다. 기존 선언은 동결되지 않았으며 다음 manifest 동기화 대상으로 남겼다.
- [PSM mapping](design/r2/audit/PSM_MAPPING.tsv)의 182행(157 operations/25 attributes) 중 DynamicData 83행을 native 책임별로 정리. C++ signature/오류/수명 전수 매핑은 OPEN. [검증 기록](design/r2/audit/VERIFICATION.md): 현행 manifest 39 nodes/84 edges DAG 및 SUP_STATIC/DAT/TW 논리 전이 경계 재검사 통과; 생성 헤더/컴파일/런타임 재시험 없음.
- Modern 규범 archive ptc/12-10-03, ptc/12-10-04의 공식 위치 확인, 실제 archive 전수 검증 미완. D1 No-Go 유지. 다음: exact PSM source audit → DAT manifest/생성 선언 동기화 → DTO/IR/profile/Core/physical DAG 및 이관 감사. 제품 코드/main/stable/CDR 및 수동 Actions 변경 금지.

---

## 2026-12-12 — 최신 사용자 지시: R2 전체 상세 설계 우선, 구현 보류

- 기존 제품 구현 기준 `8ba382ce139f1b791b26e330bd7e0680174f4572` 유지. 3개 R1 독립 리뷰 65건/21묶음 통합. R2 상세 설계 후보와 선언은 [design/r2/TARGET_DESIGN.ko.md](design/r2/TARGET_DESIGN.ko.md), [계약 manifest](design/r2/CONTRACTS.md), [재개 지침](design/r2/RESUME.ko.md).
- D1 No-Go 유지. 전체 모듈/클래스/함수/인터페이스 및 표준 PSM·Core 계약을 먼저 확정하고, 동일한 완성 설계로 독립 리뷰를 다시 받은 뒤 사용자 승인 후 구현 시작. 신규 기능 구현 및 제품 소스 수정 금지. 이 최신 지시는 아래 이전 기능 구현 순서에 우선한다.
- dds-cdr은 Space 보관 자료의 고정 `f9363e7a68124da5746da2ca1a2cc6383116c353` 우선 활용. 기존 검증 소스 삭제 금지. 설계 변경은 활성 브랜치에 커밋하고 root 재개 문서 갱신. main/stable/CDR 및 수동 Actions 변경 금지.
- 39개 논리 경계/84개 간선 후보, 논리 DAG 검사 통과. GCC/Clang 조립 헤더 및 Static Support 문법 검사 통과. R2 PSM 정확한 매핑, DTO 분리, 내부 상태·IR·wire profile·Core budget·실제 target 경계, class-level 이관 감사와 D1 승인 미완. 현재 재리뷰 완료본 아님.

---

## 2026-12-12 — T1/T3 복구 반영 및 T4 제한된 실제 KeyHash 구현

- 복구 후보 tree `22c99904f1bfc4001781500050e6f61d77287c50`를 검증 후 원격 `2c4d1481fefedbafbd10289b551fac510e7de2d4`에 반영했다. GCC 14.2 Release 전체 110/110, Clang 17 ASan/UBSan 영향 범위 10/10, 독립 설치 소비자 4/4, 설계 컴파일 22/22 통과.
- T4 소스 커밋 `b171b0121230fe8440d51b39482f2cc30c68cf0c`, tree `1779fe0c9a2b45cfdc95aa62454a251ee03e6452`. 공통 KeyHash 마무리, 독립 key_layout 모듈, Boolean/Int32 고정 구조체 동적 KeyHash adapter, 동일 snapshot dense slot 읽기 및 loan 할당 실패 회귀 추가. 기존 TypeArena 및 고정 dds-cdr `f9363e7a68124da5746da2ca1a2cc6383116c353` 재사용.
- 최종 GCC 14.2 Release 전체 116/116, 영향 범위 Clang 17 ASan/UBSan 10/10 및 마지막 수명 계약 수정 후 관련 2/2 통과. 전체 신규 sanitizer, Windows, vendor, UMAA, 성능, 독립 리뷰는 미검증. 표준 §7.6.8의 세 가지 이미 lowering된 fixture 바이트 시험 통과(예제 3 bound 불일치는 두 최대 크기 모두 MD5 선택함을 시험); 일반 lowering 완료를 의미하지 않는다.
- T0 OPEN(나머지 IR/plan/TypeSupport DAG), T1/T2 진행 중(다른 타입 저장 및 공개 PSM), T3 진행 중(named collection wire-only 완료, native 의미/TypeInformation/SCC 미완료), T4 진행 중(일반 recursive KeyHolder, 정적 생성/동적 plan/TypeSupport 연결 미완료). 다음은 남은 계약과 의존 DAG를 준수해 위 항목을 독립 배치로 구현하고 모듈 및 통합 검증한다. T4 전체 완료를 선언하지 않는다.
- main/stable/dds-cdr 변경 및 수동 Actions 없음. 클래스/블록 다이어그램은 독립 리뷰 직전에 실제 라이브러리 소스와 설계 인터페이스만 대상으로 갱신하며 시험/소비자/사용 예제는 제외한다.

---

## 2026-12-12 — Codex 5시간 잔여 20% 인계

- 이 시점에 신규 구현을 멈췄다. 신호 전에 시작한 소스 후보 원격 `4001290652c41bc18b4fd16c15fc89652226e346`, 로컬 `01592aafb89547b9b348df7917cd30731a75febf`, 공유 tree `06489c7eacb507ca8940717cf0c4637492ae9559`의 실행 결과를 회수했다.
- 전체 현행 Linux CMake/CTest GCC 14.2 Release 110/110 통과, Clang 19.1.7 ASan/UBSan 110/110 통과. 공개 preview, 고정 CDR 및 LibXml2를 활성화했다. [검증 기록](docs/reviews/R0_35_20_PERCENT_CHECKPOINT.md).
- T0 OPEN, T1·T2 진행 중, T3·T4 OPEN. 다음은 실제 loan/epoch와 나머지 DAG, T3 named collection의 wire-only 및 TypeInformation, 관련 계약을 기반으로 한 T4다. 재개할 때 새 한도 신호와 원격을 확인한다.

---

## 2026-12-12 — T1 고정 구조의 scalar·optional 저장

- 원격 부모 `a8f2f182f4bb68bed89f26789d725d0705a77867`. 동일 TypeRef의 기존 StructureSlotLayout과 MemberView 선택을 재사용했다. Boolean/Int32 필드, 상속 기본값, optional 유무와 현재 표본 인덱스를 실제 저장 값에 연결했다. Complete Unknown 필수 필드의 명시 입력과 실패 후 값 보존을 검증했다.
- Linux GCC 14.2 Release 및 Clang 19.1.7 ASan/UBSan 집중 CTest 각 7/7, 두 모듈 header check 및 전체 내부 의존성 inventory 통과. [근거](docs/reviews/R0_35_T1_STRUCTURE_SCALAR_SAMPLE.md).
- T0 OPEN, T1·T2 진행 중. 다음은 현재 전체 Linux 및 설치 회귀, 실제 loan·epoch, 나머지 설계 DAG. T3·T4 OPEN.

---

## 2026-12-12 — T0 값·loan 계약 및 T1 native Boolean/Int32 시작

- 원격 부모 `30e904b76a89c8a77c7df533dee27080e9ff6589`. 초기화/clear/Unknown·loan 상태와 수명은 [T0 계약](docs/development/DYNAMIC_DATA_VALUE_CONTRACT.ko.md)에 기록했다. 독립 dynamic_data 내부 모듈에 Boolean/Int32 scalar 읽기·쓰기·clear를 연결했다. Complete alias의 Unknown 생략과 clear를 거부하고 명시값 사용을 검증했다.
- Linux GCC 14.2 Release 및 Clang 19.1.7 ASan/UBSan: 독립 헤더 빌드, CTest 각 4/4와 전체 내부 의존성 inventory 통과. [근거](docs/reviews/R0_35_T1_SCALAR_SAMPLE.md).
- T0 OPEN, T1·T2 진행 중. 다음은 고정 구조 scalar·optional presence, 실제 loan/epoch, 나머지 설계 DAG, 전체 현행 Linux 회귀다. T3·T4 OPEN.

---

## 2026-12-12 — T0 설계 DAG의 정적·동적 KeyHash 경계

- 원격 부모 `39706a782bf8f951a504e0782c16719835ee7ed5`. 공통 hash 마무리 계약은 canonical 바이트와 schema 최대 크기만 받는다. 정적 typed access와 동적 storage 접근을 별도 초안으로 나누고 정적 경로의 동적·plan 전이 의존을 금지했다.
- 독립 draft CMake에서 Linux GCC/Clang 각 22/22 컴파일 완료, 격리 복사본에 주입한 동적 전이 포함을 구성 단계에서 거부. [근거](docs/reviews/R0_34_T0_DRAFT_KEY_BOUNDARY.md). 실제 KeyHash 바이트 실행은 T4 범위다.
- T0 OPEN, T1 미착수, T2 진행 중. 다음은 Unknown 초기화, value/loan·epoch 및 나머지 read-only, IR/plan, TypeObject DTO/wire, TypeSupport DAG. 관련 계약 확보 후 T1 scalar/structure.

---

## 2026-12-12 — T0 Complete import·draft 발행 실패와 재시도

- 원격 부모 `e6a585c08140fc6950fd0a66f4bfb83156767106`. 기존 발행자의 통합 시험에서 이전 TypeRef snapshot 보존, 동일 입력 재시도, 새 arena 및 typed range·기본값 provenance를 확인했다.
- Linux GCC 14.2 Release 및 Clang 19.1.7 ASan/UBSan 집중 CTest 각각 4/4. 컴파일러별 Complete import 실패 92개 및 동일 draft build 실패 99개 위치 검증. [근거](docs/reviews/R0_34_T0_PUBLICATION_RETRY.md).
- T0 OPEN, T1 미착수, T2 진행 중. 다음은 Unknown 초기화, value/loan·epoch와 draft DAG. 관련 T0 계약 뒤 T1 scalar/structure. 전체 회귀는 주요 gate에서 수행한다.

---

## 2026-12-12 — T2 Complete import의 Modern 직접 투영

- 원격 부모 f7a654c06716fbc562b6c50e14712067c1389344. 검증된 Complete import에서 동일한 native TypeRef로 Modern generic/typed view를 생성한다. 독립 Traditional/Modern 설치와 선택적 결합 확장의 경계를 보존했다.
- GCC 14.2 Release와 Clang 19.1.7 ASan/UBSan에서 관련 CTest 각각 5/5. Clang의 별도 설치 소비자 Traditional 1/1, Modern 2/2, Complete 확장 1/1. 전체 회귀, LSan, Windows 및 독립 구현 리뷰는 이 배치에서 미실행. [근거](docs/reviews/R0_34_T2_DIRECT_MODERN_PROJECTION.md).
- T0 OPEN, T1 미착수, T2 진행 중. T0의 Unknown 초기화, 값과 loan, native/import 발행 실패 및 DAG부터 이어 간다.

---

## 2026-12-12 — T0 구조 표본 순서 및 슬롯 조회

- 원격 부모 5ae241ec4a0b666023a9759a0323dc3536c345df. 실제 가시 순서와 선언/슬롯 주소를 분리한 StructureSampleIndexView, 가변 컬렉션과 공유하는 내부 SampleIndex. Optional 생략을 포함해 범위, 중복, 소유권을 검증했다.
- GCC 14.2 및 Clang 19.1.7 ASan/UBSan 증분: 모듈/격리/의존성 각각 3/3, 같은 후보 import/draft 통합 1/1, 내부 모듈 inventory 통과. [근거](docs/reviews/R0_34_T0_STRUCTURE_SAMPLE_INDEX.md). 전체 회귀/설치/LSan/Windows/vendor/독립 리뷰 미실행.
- T0 OPEN, T1 미착수. 다음은 value/loan 및 Unknown 초기화, native/import 공통 발행 실패와 DAG. 관련 계약 이후 T1 scalar/structure.

---

## 2026-12-12 — T0 가변 컬렉션 표본 주소

- 원격 부모 f081588bf61af94b4f7b594f312bbce0415bbda9. TypeView 가변 컬렉션 순서 주소의 실제 길이, 선언/로컬 한도 및 map 키 경계를 확인했다. TypeArena와 공개 API/CDR 경계는 유지된다.
- GCC Release와 Clang ASan/UBSan 각각 TypeView/독립 소비자/의존성 3/3, 같은 후보 import/draft 연결 1/1, 전체 의존성 inventory 스크립트 통과. 전체 회귀/설치/LSan/Windows/vendor/독립 리뷰 미실행. [근거](docs/reviews/R0_34_T0_VARIABLE_COLLECTION_ADDRESS.md).
- T0 OPEN, T1 미착수. 다음은 sample-index/value/loan, Unknown 초기화, publication failure와 DAG. 필요한 subset 검증 뒤 native scalar/struct. 독립 트랙의 기존 우선순위 유지.

---

## 2026-12-12 — T0 fixed-array addressing / T3 range cap test

- Parent 8f07192bfd4f39b03d1094c6cb0f80402804ba8b. ArrayIndexLayout uses existing ArraySpec checked extent and original snapshot, bounded rank/element cap and IDL-order coordinate/flat conversion. Runtime sample IDs/sequence/map storage remain separate. T3 range-only import cap regression, native/Complete import/draft integration. [Evidence](docs/reviews/R0_34_T0_ARRAY_ADDRESS.md).
- GCC direct TypeView and Complete import 2/2, Clang direct TypeView 1/1, Clang ASan/UBSan/LSan integration 1/1, CMake isolated consumer 1/1, module dependency/inventory 13/13 PASS. Previous GCC import direct verification gap addressed (not full Release CMake). Changed blobs verified. Whole current suite/install/Windows/vendor/performance/independent review not rerun.
- T0 OPEN, T1 not started. NEXT sequence/string/map runtime addresses, sample index/value/loan, Unknown initialization, common publication/failure and DAG, relevant subset before T1 scalar/structure. Existing SOLID multi-module plan unchanged; accidental T4 criteria request does not change scope or order. No main/stable/CDR modifications or manual Actions.

---

## 2026-12-12 — SOLID multi-module batch / Union view and import limits

- Parent f03848c13c1d58e346c0e459296bb11f8e7b4793. Owner-approved SOLID/contract-first batch rules in AGENTS.md and execution guide: module-local validation first, then changed-edge integration on same candidate; no unnecessary stage serialization or gate waiver.
- T0 TypeView: union discriminator selection delegates to existing normalized arena case table, resolves aliases, maps effective base-first index to owning MemberView; no branch vs invalid domain vs budget failure distinct. T3 Complete import: caller metadata_items bounds custom application count, builtin text site count and numeric range entries (each separate sidecar cap, maximum existing 100000); final DeclarationMetadata receives remaining import steps. No shared semantic authority/wire/public API/CDR changes. [Evidence](docs/reviews/R0_34_SOLID_BATCH_UNION_IMPORT.md).
- GCC Release rebuilt type_view_test and isolated consumer, both PASS; 13 dependency/inventory checks PASS. GCC type_object_import_test rebuild timed out, old binary not counted. Clang17 direct strict fresh import test 1/1 and fresh combined metadata copy/Union selection integration ASan/UBSan/LSan 1/1 PASS. Broader GCC import consumers, full 107/107, install, Windows, vendor, performance and independent review not rerun. T0 OPEN, T1 not started.
- NEXT: resume remaining T0 contracts (collection addresses, sample index/value/loan, publication/fault-injection, Unknown initialization), independently advance T3 named collection/TypeInformation and T4 semantic lowering where required contracts are established. T1 scalar/structure slice after relevant prerequisites; no requirement to finish unrelated T3 before it. No main/stable/CDR changes or manual Actions.

---

## 2026-12-12 — T0 typed range/key read contract

- Parent 4ddf78857aa969665449a61bed602f47ac63bd92. TypeView delegates typed member/collection range, default range diagnostic and top-level key projection to existing authorities. Inherited declaring-site, optional/unknown/unconstrained, alias range and Complete import/draft copy tests. No public PSM or CDR change. [Implementation/evidence](docs/reviews/R0_34_T0_TYPED_RANGE_KEY_VIEW.md).
- GCC14.2 Release focused CTest 16/16 (3 executables + 13 dependency/inventory), Clang17 ASan/UBSan/LSan direct 2/2; tested changed blobs verified in remote tree. Whole latest 107/107, install, Windows/vendor/performance and independent review not run.
- Progress: current 15-area conformance ledger 10 partially implemented/evidenced, 1 boundary only, 4 without completed implementation evidence; this is not project percent. T0 OPEN, T1 not started; no final track closure.
- NEXT common publication parity/fault-injection, union/collection addresses, sample-index/value/loan and DAG, Unknown runtime policy, full Linux/install; relevant subset before T1 scalar/structure. Main/stable/CDR and manual Actions prohibited.

---

## 2026-12-12 — T0 Default provenance 및 이전 작업 재검토

- 부모 35d80d38cdaa2608ed8e99c794d82f04b22a189f, 전체 ZIP 515 files의 raw Git tree e8a6bf4a5d0cd7f9eebcfdcbf23e863acc73bb75 정확히 일치. 기존 pinned CDR f9363e7a 사용. 전체 소스 복원 장애 해소. [상세 재검토/시험/정확한 blob](docs/reviews/R0_34_T0_DEFAULT_PROVENANCE.md).
- MemberDefaults 내부 Unknown, Complete import의 원본 default 정보 유실 보존, optional Absent, draft remap/override, exact declaration equality 및 range diagnostic. 새로운 PSM/wire/CDR 변경 없음. Native TypeArena/TypeView/StructureSlotLayout 유지. DSS 범위 제외 재확인.
- 최종 GCC Release CTest 29/29 (16 executable, 13 module/inventory), Clang17 ASan/UBSan/LSan direct 4/4, TypeView header isolation 및 allocation failure retry PASS. 최신 전체 107/107/설치/Windows/vendor/성능/독립 리뷰 미실행. T0 OPEN, T1 미착수.
- NEXT: typed range/key provenance, common publication parity/fault-injection, union/collection 주소, sample index/value/loan 및 draft DAG, Unknown runtime initialization policy 확정, 최신 전체 Linux/설치 gate. 필요한 subset 확보 후 T1. main/stable/CDR 수정·수동 Actions 금지.

---

## 2026-12-12 — T0 구조체 슬롯 계약 (집중 시험)

- 부모 `eac2c5262dcb39aced38c0213f0445c63cc43114` / tree `257ff1ea8b066f0e1503cdf571e01a957e11cf36`. StructureSlotLayout 내부 MemberId/MemberIndex/SlotIndex 강타입 분리, base-first/alias/optional 슬롯, snapshot identity, bounded build 및 failure-retry. 공개 PSM/CDR 변경 없음. [구현·정적 의미 점검·시험](docs/reviews/R0_34_T0_STRUCTURE_SLOT_CONTRACT.md).
- 최신 HEAD의 TypeView 직접 include closure 27 headers 및 기존 시험 blob 일치 확인. 최종 후보 GCC14.2 및 Clang17 ASan/UBSan/LSan 직접 격리 컴파일·실행 각 1/1 PASS. 전체 최신 tree 로컬 복원 불가(DNS); 전체 CTest/설치/Windows/vendor/성능/독립 리뷰 미실행. 이전 결과는 역사적 증거.
- T0 OPEN. NEXT: native/import metadata authority 및 unknown/explicit absence, typed default/range/key 및 공통 발행 parity/fault-injection, union/collection 주소 계약, draft DAG 및 value/loan 상태표 확정, 최신 전체 Linux/설치 gate. 관련 subset 통과 후 T1 native scalar/structure부터. std::map/슬롯은 초기 correctness-first 후보; sample index와 slot을 동일시하지 말 것. main/stable/CDR 및 수동 Actions 금지.

---

## 2026-12-12 — T0 TypeView 독립 경계 구현 및 집중 검증

- 원격 부모 `c1b00824466637d8dded40db2c5cba9cee5c7321`와 동일 tree 로컬 부모 `5a723cf`. `dds::xtypes_type_view` 독립 INTERFACE 모듈과 실제 30-header 격리 소비자 추가. 기존 Table 53 삽입 계획은 dynamic_type 소유 헤더로 이동; TypeArena, CDR, 공개 API 의미 변경 없음. 기존 설치 allowlist 갱신. [검증 근거](docs/reviews/R0_34_T0_TYPE_VIEW_BOUNDARY.md).
- GCC14.2/Clang17 ASan/UBSan/LSan 집중 CTest 각각 6/6, 독립 헤더와 전체 dependency inventory 통과. GCC Traditional/Modern/Complete 공개 소비자 재빌드 3/3. 초기 Complete build 시간 제한 중단 후 재개 성공. 최신 전체 CTest, Clang 공개/wire 재검증, 설치 재시험, Windows/vendor/성능/최종 독립 리뷰 미실행. T0 OPEN; T1 아직 미착수. 기존 TypeObject 일반 wire 재개발 없음.
- NEXT T0 속성별 의미 권위·source/unknown, native/import 발행 불변식, MemberId/index/slot 및 typed default/range/key, 수명/budget/rollback 계약, 설치와 전체 Linux gate, draft DAG/value/loan 계약. 필요한 subset 통과 후 T1 native DynamicData. 최신 실행 기준과 T0~T5 유지, 작업 종료 시 새 채팅용 실제 재개 프롬프트 제공. main/stable/CDR 및 수동 Actions 금지.

---

## 2026-12-12 — 아키텍처 리뷰 r2 반영 / 재개 기준 (현재 우선 적용)

- 사용자 요청에 따라 Gemini·Claude·Codex 전달 리뷰 통합 결과를 [상세 판정 r2](docs/reviews/R0_34_ARCHITECTURE_REVIEW_CONSOLIDATED_R2.ko.md)와 [현재 아키텍처 및 실행 기준](docs/development/ARCHITECTURE_EXECUTION.ko.md)에 등록했다. 기존 Stage 6의 모든 잔여 기능을 선행 완료하는 방식 대신 T0 공통 모델 계약 → T1 DynamicData / T2 PSM / T3 TypeObject·Assignability·Frontend의 독립 작업 → 관련 T4 serialization/key/codegen → T5 통합 검증 순서를 적용한다. 기존 Stage 기록 및 미완료 요구사항은 유지한다.
- 실제 다음 작업: T0의 필요한 read-only TypeView/TypeRef, 의미 속성 권위, typed default/range/key, MemberId/index/slot, lifetime/rollback/publish, 독립 소비자 및 최신 Linux baseline 검증. T0 subset 확보 후 Native DynamicData를 시작하며 Complete SCC/양쪽 PSM 완료를 무조건 선행하지 않는다. T0-design에서 draft DAG 및 value/loan 계약을 정리한다.
- 코드 기준 `c0cac45b59aaf0c203820b882162ef7374fd25aa`, tree `bb198da0dd5c96214fb31253739747e97cfee9a4`; CDR pin `f9363e7a68124da5746da2ca1a2cc6383116c353`. 이번 반영은 문서 전용이며 새 C++ 빌드/시험/아키텍처 구현 없음. 최신 집중 CTest 6/6 및 독립 설치 1/1 각 toolchain; 전체 103/103은 이전 f491768. Windows/vendor/성능/최종 독립 코드 리뷰 미검증. T0 gate 미완료, 제품 NO-GO.
- 아래 기존 Stage 6 체크포인트의 NEXT는 과거 순서이며 최신 실행 기준이 우선한다. 새 창에서는 실제 원격 HEAD를 확인하고 AGENTS.md, RESUME.md, 실행 기준, 상세 r2, HANDOFF/DEVELOPMENT_STATUS/ARCHITECTURE/CONFORMANCE를 읽어 재개한다. main/stable/CDR 변경·수동 Actions 금지, 검증된 개발분만 활성 WIP non-force fast-forward 및 원격 확인.

---

## Stage 6 — Complete 적용 Annotation wire 및 설치 소비자 검증 (2026-12-12)

- 원격 부모 `f04cd927b2a2304b1ce20f7629f8520d405edd11`, 로컬 부모 `8ce4133`. Complete builtin/custom 적용 주석의 XCDR2 LE encode/decode, canonical/hash/ordinary dependency/TypeArena 연계. Alias·Struct·Union·Collection·Enum·Bitmask·Bitset의 기존 DTO 적용 위치에 공통 codec, parameter 순서/optional presence, UTF-8/budget 검증. Core/Minimal 변경 없음. Named collection 및 Complete SCC group/hash는 미완료. Outer ann_custom present-empty와 non-CompleteHash annotation identifier는 현재 거부.
- GCC 14.2 Debug 및 Clang 17 ASan/UBSan/LSan 집중 CTest 각 6/6, 설치 소비자 각 1/1 PASS. 독립 Python golden Alias 122B/Struct 140B. 공개 API custom annotation 보존은 확인했으나 source lexical 정보가 없어 Traditional 조회 RETCODE_UNSUPPORTED 및 Modern typed annotation projection 거부는 유지. [근거](docs/reviews/R0_34_COMPLETE_APPLIED_ANNOTATION_WIRE.md). 전체 회귀 최신 소스 미실행; 과거 103/103은 f491768 기준. Windows/vendor/최종 독립 리뷰 미검증.
- Stage 6 OPEN, 90% 달성 주장 없음. NEXT named collection, Complete SCC group/hash/이름/재귀, decoded annotation 표준 조회 및 provenance, 전체 Traditional/Modern PSM, 통합 시험. 활성 WIP에 검증된 변경만 non-force fast-forward, main/stable/CDR 변경 및 수동 Actions 금지.

---

## Stage 6 — Complete wire Traditional/Modern 설치 소비자 검증

- 부모 `4bf012a`. 기존 고정 dds-cdr Core OBJECT를 한 개의 선택적 static archive로 링크. `complete_binding_preview` 설치 컴포넌트 및 relocatable CMake target `dds::xtypes_complete_binding_preview`, 독립 설치 소비자 시험 추가. 기존 독립 preview는 CDR 불필요. 표준 공개 ABI 완성이나 wire 전체 지원을 주장하지 않는다.
- GCC14.2 Debug 및 Clang17 ASan/UBSan/LSan 집중 CTest 각 6/6; relocation 후 독립 설치 각 1/1. 헤더 바이트 동일 및 export 경로 확인. [근거](docs/reviews/R0_34_COMPLETE_BINDING_INSTALL.md). 전체 회귀·Windows·벤더·독립 리뷰 미검증. Stage 6 OPEN. 다음: present builtin/custom annotation 및 named collection, Complete SCC group/hash 및 source provenance/recursive 규칙, 공개 API 전체 및 통합 시험.
- 최신 지시: 활성 WIP 브랜치 검증분 fast-forward push 허용; main/stable/CDR 변경 및 수동 Actions 금지. 로컬 직접 git 네트워크 DNS 실패; 원격 반영은 확인된 경우에만 성공 표시. Codex 잔여량 확인 불가.

---

## Stage 6 — Complete ordinary enum/bitmask/bitset/annotation wire 및 명시적 원본 증거

- 부모 `44b3cec`. 10개 ordinary Complete 변형의 제한된 wire 경로, root-only canonical/hash와 semantic import를 분리. `verify_projected_type_ref` 및 Traditional/Modern preview `receive_projected`로 원본 선언 증거와 wire 일치를 대조하고 동일 TypeRef 사용. wire에 없는 원본 속성은 추정하거나 인증하지 않음.
- GCC·Clang ASan/UBSan/LSan 집중 CTest 6/6씩, 독립 Python golden 4종. [근거](docs/reviews/R0_34_COMPLETE_WIRE_ENUMERATED.md). Stage 6 OPEN. 다음: present builtin/custom annotation, named collection 정책, Complete SCC group/hash/재귀 및 이름 규칙, 공개 API/설치/전체 시험. Windows/벤더/독립 리뷰 미검증. No push/Actions/main/stable/CDR change.

---

## Stage 6 — 검증된 ordinary Complete TypeRef / 공개 binding preview

- 부모 `09d0de4`. 검증된 ordinary Complete 수신 결과의 TypeRef를 재사용하는 선택적 Traditional/Modern build-tree 확장. GCC·Clang ASan/UBSan/LSan 집중 CTest 각각 6/6. [근거](docs/reviews/R0_34_COMPLETE_WIRE_BINDING.md). 일반 Minimal 재개발 없음.
- Stage 6 OPEN. 공개 API 전체 및 설치 완료를 주장하지 않음. 다음: Complete enum/bitmask/bitset/annotation wire와 명시적 provenance → applied annotations → Complete SCC group/hash/재귀 및 이름 규칙 → 공개 API 확장/설치/전체 시험. Windows/벤더/독립 리뷰 미검증. push/Actions/main/stable/CDR 변경 없음.

---

## Stage 6 — Complete ordinary collection wire

- 부모 `0a97e53683c1897a31d297235554c301b76cd7f7`. 부모 복구 SHA256 37/37, Git tree/blob 일치, dds-cdr Core 23/23. `CompleteXcdr2` 주석 없는 익명 Sequence/Array/Map XCDR2 LE 송수신과 canonical/hash 검증, 기존 TypeArena 의미 검증 및 ordinary dependency closure 연계. CompleteArrayType 자체 APPENDABLE, Array 필수 빈 이름 detail, Map key→element 순서. named collection 및 present annotation은 손실 없이 거부. Core/Minimal 코드 변경 없음.
- GCC 14.2 Debug 및 Clang 17 ASan/UBSan/LSan 집중 CTest 각각 5/5, 독립 Python golden Sequence 43B/Array 67B/Map 55B 및 MD5 prefix 대조. [근거](docs/reviews/R0_34_COMPLETE_WIRE_COLLECTIONS.md). 전체 CTest/설치 시험은 이번 소스에서 미실행; 기존 f491768 과거 결과 유지. Stage 6 OPEN **70%**.
- 다음: Complete enum/bitmask/bitset/annotation wire 및 source provenance 정책(선언 순서/extensibility/extent/default 존재 추정 금지) → present builtin/custom annotations → Complete SCC group hash/실제 Complete 증거와 잔여 SCC 규칙 → TypeRef 및 Traditional/Modern API. Windows/벤더/최종 독립 리뷰 미검증. push/Actions/main/stable/CDR 변경 없음. Codex 잔여 한도 직접 확인 불가.

---

## Stage 6 — Complete TypeIdentifier 및 ordinary alias/struct/union wire

- 부모 `29faeb92d6175fb41bb4a6a9225d5e412d37dcce`. 복구 ZIP 29/29 및 부모 Git blob, dds-cdr Core 23/23 검증. `CompleteXcdr2`에서 primitive/string/plain collection/Complete hash/resolved SCC member identifier, 주석 없는 ordinary Alias/Struct/Union XCDR2 LE 송수신, canonical bytes/EquivalenceHash 및 ordinary catalog hash 검증 구현. Root 의미는 기존 Complete importer/TypeArena 사용. Core 변경 없음. SCC identifier의 대상 hash, present annotations, 나머지 Complete 객체 변형, SCC group wire는 미지원. Minimal 공개 계약 유지, 공통 helper만 확장.
- GCC 14.2 Debug, Clang 17 ASan/UBSan/LSan 집중 CTest 각각 5/5; 독립 Python golden Alias 37B/Struct 97B/Union 80B 및 MD5 prefix 대조. 기존 Minimal 영향 시험 통과. [근거](docs/reviews/R0_34_COMPLETE_WIRE_ORDINARY.md). 전체 CTest 103/103 및 설치 소비자 시험은 f491768 과거 결과. Stage 6 OPEN **70%**.
- 다음: Complete collection/enum/bitmask/bitset/annotation wire 및 present builtin/custom annotations → SCC group hash/실제 Complete 증거 연계와 잔여 SCC 규칙 → TypeRef, Traditional/Modern 공개 API. Windows/벤더/최종 독립 리뷰 미검증. 푸시/Actions 없음, main/stable/CDR 변경 없음. Codex 잔여량 직접 확인 불가.

---

## Stage 6 — Complete decoded SCC / Minimal wire projection 연계

- 부모 `1f4a0fa8529ea1482f0fd35c39fd8ef9e1a34519`. 외부 TypeObject 의존성 없는 단일 resolved SCC의 Complete 이름 순서·기존 TypeArena 재귀 검증과 Minimal projection/정규 wire/hash 검증을 연계했다. 순서 보존 공유 projection 작업량 예산을 추가했다. Complete identity는 호출자 검증 계약이고 SCC equivalence는 계속 Indeterminate. singleton/anonymous ambiguity/external flag-mask 불일치/다른 그룹 의존성은 범위 제한 유지.
- GCC 14.2 및 Clang 17 ASan/UBSan/LSan 집중 CTest 각각 4/4, header/module 검사 통과. 독립 Python fixture MD5 및 128-byte wire 대조. [근거](docs/reviews/R0_34_SCC_COMPLETE_PROJECTION.md). 전체 CTest 103/103 및 설치 소비자 시험은 f491768 과거 결과만 존재.
- Stage 6 OPEN **70%**. 다음: Complete wire TypeIdentifier/TypeObject codec 및 hash, 실제 Complete 증거 연계, 잔여 SCC 정책, Complete TypeRef, Traditional/Modern API. Windows/벤더/최종 독립 리뷰 미검증. 푸시/Actions 없음. Codex 잔여량 직접 확인 불가.

---

## Stage 6 — Minimal SCC aggregate recursion gate

- 부모 8829f1f6039d7581a42a19a8b15cc8504b9b54bf. `MinimalDependencyValidator::validate_objects` 및 resolved wire receiver에 SCC의 aggregate 없는 cycle 거부를 추가했다. 기존 forward graph의 non-aggregate induced subgraph를 bounded iterative Kahn 검사한다. 구조체/Union 종류만 확인하며 Minimal에서 사라진 FQN/external 정보나 inline cycle의 완전한 합법성을 증명하지 않는다. Graph-only `validate` 및 ordered hash 검증 기본 계약은 보존하며, SCC equivalence는 계속 Indeterminate.
- 기존 두 Sequence golden은 wire/hash mechanics 시험에 보존하고 strict receiver에서는 거부한다. 독립 Python 128바이트 Struct–Sequence golden hash `8d009b29a698a411b3656bad4429` 수신, 128개 prefix truncation, byte/work budget, 패딩, 연결성, hash, rollback, duplicate 검증 통과. plain array/map 중첩 재귀 검증도 통과.
- GCC 14.2 Debug 및 Clang 17 Debug ASan/UBSan/LSan type_object 집중 CTest 각각 4/4, 독립 헤더 및 module dependency 통과. 초기 GCC 테스트 fixture의 map key/element 순서 오류 수정 후 재검증. [근거](docs/reviews/R0_34_SCC_AGGREGATE_RECURSION.md). 전체 회귀 및 별도 공개 API 설치 시험은 f491768 과거 결과만 존재. 현재 Stage 6 OPEN **70%**.
- 다음: Complete 측 이름/재귀 증거 및 Minimal projection 연계(순서의 독립 증명과 singleton/inline/external/anonymous ambiguity 처리), Complete wire/TypeRef, Traditional·Modern 공개 API. Windows/벤더/최종 독립 리뷰 미실행. 원격 push/Actions 없음. Codex 5시간 잔량과 High 설정 직접 확인 불가.

---

## Stage 6 — SCC ordered sequence resolved 수신 집중 검증 완료

- 기존 복구 HEAD e0316cdc46d93bd908ff07a30734e481199ebad5, 후보 tree 5600d8fafbec736d169bea8ac74badbb647a00f8. ZIP 17개 체크섬 및 고정 dds-cdr Core 입력 23/23 Git blob 일치.
- GCC 14.2 Debug, Clang 17 Debug ASan/UBSan/LSan 각각 type_object 집중 CTest 4/4, 독립 헤더 컴파일 통과. resolved 112바이트 golden, zero form/잘림/해시/패딩/연결성/예산/롤백/중복 테스트 통과. [시험 근거](docs/reviews/R0_34_SCC_RECEIVER.md).
- Stage 6 OPEN 70%. 현재는 ordered decoded graph 및 hash 검증이며 정규 이름 증명과 재귀 타입의 합법성(특히 aggregate 없는 cycle, inline cycle, 소실된 external 정보) 검증은 별도 과제. 다음 SCC 재귀 정책/이름 → Complete wire/TypeRef → PSM. 전체 회귀는 f491768의 과거 103/103; Windows/벤더/독립 리뷰 미검증. 푸시 및 Actions 없음.

---

## Stage 6 — SCC ordered sequence resolved 수신 구현 후보 (미검증)

- 기준 로컬 HEAD `e0316cdc46d93bd908ff07a30734e481199ebad5`, tree `894b983f353b1422ab45be6b0c2071797be3b48a`; 원격 WIP `9977f25eedea26349c989bcf3f0498d6c41c9a58`. 기존 12개 로컬 커밋 보존. 새 변경은 미커밋이며 복구 ZIP의 `unstaged.patch`에 포함한다.
- `adapters/dds_cdr/MinimalXcdr2.hpp`: 기존 §7.3.4.9.2/.3 감사 및 제한된 resolved 입력 정책을 따르는 `receive_ordered_component` 후보. 단일 dds-cdr XCDR2 LE Core reader, sequence DHEADER/count, length/index, Strict 문자열, 전체 입력 소진 검사. 기존 validator로 SCC 연결성 및 도달 일반/SCC 해시 검증; canonical resolved 재직렬화 대조. 검증 중 예외 발생 시 새 카탈로그 항목을 제거한다. 카탈로그 배타적 접근은 호출자 책임이며 중복 수신은 교체하지 않고 거부한다. singleton, hash-input zero form 수신, 이름 정렬 증명, 재귀 합법성 확대 및 SCC equivalence 승격은 이번 후보에서 제외한다. 이 제한은 완전한 1.3 수신 규격이라고 주장하지 않는다.
- `adapters/dds_cdr/minimal_xcdr2_test.cpp`: resolved 112바이트 golden, zero form, 모든 prefix truncation, byte/work budget, trailing byte, count, hash, padding, SCC 비연결, 기존 항목 보존과 중복 거부 시험 후보를 추가했다. Python 독립 fixture 검사에서 DHEADER/count, 112바이트, 두 SCC 참조의 hash/length/index와 zero-hash MD5 prefix `27389d781f71b4a7d3c88bacf0e2` 일치. C++ 실행 결과가 아니다.
- 차단: 복구 ZIP에 dds-cdr `f9363e7a68124da5746da2ca1a2cc6383116c353`의 실제 Core 파일은 없고 23개 입력 Git blob 목록만 존재한다. Git clone은 DNS 실패, 기존 GitHub Actions artifact 조회 결과 0개. CMake configure는 지정된 CDR 디렉터리 부재로 실패(exit 1). 새 C++ 후보 컴파일/CTest/ASan/UBSan은 미실행이다. 원격 변경, Actions 및 CDR 수정 없음. Codex 사용량 및 High 설정 확인/변경 불가.
- Stage 6 OPEN, **70% 유지**. 다음: 정확한 고정 CDR 소스와 23개 blob 대조 → 이 패치 적용 → GCC/Clang ASan/UBSan 집중 SCC wire 시험 및 관련 dependency/header 시험 → 통과 시 로컬 커밋. 일반 Minimal 기능은 재개발하지 않는다. 이후 SCC 이름/재귀 규칙 → Complete wire/TypeRef → Traditional/Modern PSM 계약. Windows, 벤더, 최종 독립 리뷰는 여전히 미검증.

---

## 2026-12-11 — ordinary Minimal 전체 Linux 게이트

- 원격 WIP 9977f25eedea26349c989bcf3f0498d6c41c9a58, 실행 로컬 f491768694eaf1ee93cc898702f8d8e70d8d4d19, tree 2043ad2cd100a22fd37173b5b81b6108afc1a43f. 푸시 없음.
- GCC 14.2 및 Clang 19.1.7 ASan/UBSan 전체 CTest 각각 103/103, 최종 Ninja no-op. 두 도구 체인에서 별도 Traditional 1/1 및 Modern 2/2, 설치 헤더 46/56개 바이트 일치. [근거](docs/reviews/R0_34_MINIMAL_ANNOTATION_RECEIVER.md).
- Stage 6 OPEN, 70%. 다음은 SCC ordered sequence 수신 및 이름/재귀 정책, Complete wire/TypeRef 및 PSM 계약. LSan 환경 차단, Windows/벤더/독립 리뷰 미실행.

---

## 2026-12-11 — 전체 ordinary Minimal TypeObject encode/decode 경로

- 원격 WIP 9977f25eedea26349c989bcf3f0498d6c41c9a58, 로컬 부모 01d275e23df255907350509f5dfc5b7943f3715f. 푸시 없음.
- Minimal Annotation 기본값 18개 XCDR2 LE 읽기를 추가해 제한 정책의 ordinary 열 가지 TypeObject 변형 encode/decode를 연결했다. GCC/Clang ASan/UBSan 집중 CTest 각각 5/5. [근거](docs/reviews/R0_34_MINIMAL_ANNOTATION_RECEIVER.md).
- Stage 6 OPEN, 70%. 다음은 SCC sequence 수신 및 이름/재귀 정책, Complete wire/TypeRef 및 PSM 계약. Windows/벤더/독립 리뷰 미실행.

---

## 2026-12-11 — Minimal Enum/Bitmask/Bitset XCDR2 수신

- 원격 WIP 9977f25eedea26349c989bcf3f0498d6c41c9a58, 로컬 부모 7336d6e82ae150daf0fb6b3eb10e907f699a8ef1. 푸시 없음.
- Enum/Bitmask/Bitset XCDR2 LE 수신. GCC/Clang ASan/UBSan 집중 CTest 각각 5/5. [검증 근거](docs/reviews/R0_34_MINIMAL_ENUMERATED_RECEIVER.md).
- Stage 6 OPEN, 70%. 다음은 Minimal Annotation, SCC/Complete wire 및 TypeRef, PSM 계약. Windows/벤더/독립 리뷰 미실행.

---

## 2026-12-11 — Minimal Struct/Union XCDR2 수신

- 원격 WIP 9977f25eedea26349c989bcf3f0498d6c41c9a58, 로컬 부모 8f7ee60df0b9943c8543d2b7df832c5272123adf. 푸시 없음.
- Struct/Union XCDR2 LE 수신 및 정규 본문/의존성 hash 검사. GCC/Clang ASan/UBSan 집중 CTest 각각 5/5. [근거](docs/reviews/R0_34_MINIMAL_AGGREGATE_RECEIVER.md).
- Stage 6 OPEN, 70%. 다음은 Minimal Enum/Bitmask/Bitset/Annotation 수신, SCC/Complete 및 PSM 계약. Windows/벤더/독립 리뷰 미실행.

---

## 2026-12-11 — Minimal Alias 및 collection TypeObject 수신

- 원격 WIP 9977f25eedea26349c989bcf3f0498d6c41c9a58, 로컬 부모 59d2301c4a425ddea82521646a922fe32523e29d. 푸시 없음.
- Alias/Sequence/Array/Map XCDR2 LE 수신 및 본문/일반 의존성 해시 검증. GCC/Clang ASan/UBSan 집중 CTest 각각 5/5. [검증 근거](docs/reviews/R0_34_MINIMAL_COLLECTION_RECEIVER.md).
- Stage 6 OPEN, 70%. 다음은 Minimal Struct/Union/Enum/Bitmask/Bitset/Annotation 수신, SCC/Complete wire/TypeRef 및 PSM 계약. LSan 환경 차단, Windows/벤더/독립 리뷰 미실행.

---

## 2026-12-11 — Stage 6 Minimal TypeIdentifier 수신기

- 원격 WIP 9977f25eedea26349c989bcf3f0498d6c41c9a58, 로컬 부모 e8668759f0f6f929a7d47623506d7bb3315becb0. 푸시 없음.
- 정규 XCDR2 LE Minimal TypeIdentifier 수신 및 재직렬화 대조. GCC/Clang ASan/UBSan 집중 CTest 각각 5/5. 마지막 전체 CTest 및 독립 설치 92855bf. [시험 근거](docs/reviews/R0_34_MINIMAL_IDENTIFIER_RECEIVER.md).
- Stage 6 OPEN, 70%. 다음은 TypeObject 수신기, Complete wire/TypeRef, SCC/PSM 계약. Windows/벤더/독립 리뷰 미실행.

---

## 2026-12-11 — 수신 Minimal XCDR2 체계 전체 Linux 게이트

- 원격 WIP 9977f25eedea26349c989bcf3f0498d6c41c9a58, 실제 실행 로컬 92855bfb0fc82e969c904d6c38068a032be4c2e1, tree 1e0c85ac9e8271ae04e2829848ac41420e2e7a42. 푸시 없음.
- GCC 14.2 Debug 및 Clang 19.1.7 Debug ASan/UBSan 전체 CTest 각각 103/103 및 최종 Ninja no-op. 독립 설치 Traditional 1/1과 Modern 2/2가 양쪽에서 통과했고 헤더 46/56개를 대조했다. [근거](docs/reviews/R0_34_MINIMAL_RECEIVED_BYTES.md).
- Stage 6 OPEN, 70%. 다음은 수신 TypeIdentifier/TypeObject decoder, Complete wire/TypeRef, SCC 정규 순서/재귀 정책과 PSM 계약. LSan 환경 차단, Windows/벤더/독립 리뷰 미실행.

---

## 2026-12-11 — Stage 6 Minimal 수신 본문 대조

- 원격 WIP 9977f25eedea26349c989bcf3f0498d6c41c9a58, 로컬 부모 4d7f6bab372f76aa658617d4010b14840939e35f. 푸시 없음.
- 이미 해석한 ordinary TypeObject의 XCDR2 LE 본문, EquivalenceHash 및 도달 의존성 대조. GCC/Clang ASan/UBSan 집중 CTest 각각 5/5. 마지막 전체 CTest 및 별도 설치는 24c7a9d. [검증 근거](docs/reviews/R0_34_MINIMAL_RECEIVED_BYTES.md).
- Stage 6 OPEN, 70%. 다음은 XCDR2 decoder, Complete wire/TypeRef, SCC/PSM 잔여 계약. LSan 환경 차단, Windows/벤더/독립 리뷰 미실행.

---

## 2026-12-11 — Stage 6 MINIMAL Linux 전체 검증

- 원격 WIP 9977f25eedea26349c989bcf3f0498d6c41c9a58, 실행 로컬 24c7a9d219c4f5339f73cceb0847c61e2915116c. 푸시 없음.
- GCC 14.2 / Clang 19.1.7 ASan/UBSan 전체 CTest 각각 103/103. 독립 설치 Traditional 1/1, Modern 2/2 각각 통과 및 헤더 46/56개 바이트 확인. LSan 환경 차단. [검증 근거](docs/reviews/R0_34_MINIMAL_LINUX_GATE.md).
- Stage 6 OPEN, 70%. 다음은 수신/Complete XCDR2, Complete TypeRef, SCC/PSM 잔여 계약. Windows/벤더/독립 리뷰 미실행.

---

## 2026-12-11 — Stage 6 검증된 일반 MINIMAL strong assignability

- 원격 WIP 9977f25eedea26349c989bcf3f0498d6c41c9a58, 로컬 부모 f3aa319e9a59d17f5b929fa26e1637f9dc2743c1. 원격 푸시 없음.
- Origin 양쪽 도달 ordinary hash가 검증된 동등성을 strong/nested 호환성에 연결. GCC 14.2 및 Clang 19.1.7 ASan/UBSan 집중 CTest 각각 5/5, 헤더/전체 모듈 dependency 통과. 마지막 전체 회귀 e1d5338에서 GCC/Clang 각각 103/103, separate Traditional 1/1 및 Modern 2/2 각각 통과. LSan 환경 차단. [검증 근거](docs/reviews/R0_34_VERIFIED_MINIMAL_ASSIGNABILITY.md).
- Stage 6 OPEN, 70%. 다음은 receiver 및 Complete wire, SCC 이름/재귀 정책과 남은 Complete TypeRef/PSM 계약. Windows/벤더/독립 리뷰 미실행.

---

## 2026-12-11 — Stage 6 Minimal Annotation 및 순서가 주어진 SCC XCDR2

- 원격 WIP 9977f25eedea26349c989bcf3f0498d6c41c9a58, 로컬 부모 e1d5338adfe9b2a7d28e22be7d7194e9a323f16a. GitHub 푸시 없음.
- Minimal Annotation 값 18종의 XCDR2 LE와 §7.3.4.9.2의 순서가 주어진 SCC TypeObjectSeq hash, 내부 참조 zero-hash, string width 검증. GCC 14.2 / Clang 19.1.7 ASan/UBSan 집중 CTest 각각 5/5, 독립 헤더와 dependency inventory 통과. LSan 환경 차단. [검증 근거](docs/reviews/R0_34_MINIMAL_ANNOTATION_SCC_XCDR2.md).
- Stage 6 OPEN, 70%. 다음은 검증된 일반 동등성과 strong assignability 연결, 수신/Complete wire, SCC 이름 순서 검증과 남은 Complete TypeRef/PSM 계약. 전체 회귀와 설치 결과는 실행 SHA별로 구분한다.

---

## 2026-12-11 — Stage 6 MINIMAL 동등성과 일반 XCDR2 체크포인트

- 원격 WIP 확인 SHA `9977f25eedea26349c989bcf3f0498d6c41c9a58`, 원격 tree `cb2706dd840e004eda00cfc1d2471ca67a83ce49`. 같은 tree를 가진 로컬 재구성 부모 `80e4ac3f66913e634e9dcb56ef9455bbaa947dbe`. 소스/시험 변경은 로컬 전용이다.
- Fully-descriptive MINIMAL 동등성 및 dds-cdr XCDR2 LE의 9개 일반 Minimal TypeObject, 14바이트 hash와 전이 의존성 검증. GCC 14.2 및 Clang 19.1.7 ASan/UBSan 집중 CTest 각각 5/5, 독립 헤더 및 전체 모듈 의존성 통과. LSan 환경 차단. [검증 근거](docs/reviews/R0_34_MINIMAL_XCDR2_EQUIVALENCE.md).
- Stage 6 OPEN, 70%. 다음은 SCC TypeObjectSeq/정규 순서, Annotation 값 wire, Complete wire 및 strong assignability 연결. 전체 회귀와 별도 설치 및 Windows/벤더/독립 리뷰는 이 검증 배치 범위 밖이다.

---

## 2026-12-11 — Stage 6 union key coverage and witnessed enum comparison
- 부모 `d6e1f59ce82bf8d83bc15c6b2f7c2e35475756df`, tree `b26e2ece95c234383974dd0e71fb8df81ead2ba6`. Union KeyHolder 및 기본형 discriminator 전체 case/default coverage, branch KeyHolder 구현. Enum은 별도 caller-supplied source evidence catalog의 extensibility/ignore_literal_names를 이용해 비교하며 key literal inclusion 검사 추가. 원본/해시 인증 아님. Bitset 및 enum discriminator union key coverage는 Indeterminate 유지.
- GCC14.2 / Clang17 ASan/UBSan/LSan 집중 직접 시험 각각 2/2, 독립 헤더 및 전체 module inventory 통과. [시험 근거](docs/reviews/R0_34_MINIMAL_UNION_KEY_ENUM.md).
- Stage 6 OPEN, 70%. NEXT: enum discriminator union key coverage, MINIMAL equivalence, recursive storage/assignability, Complete witness-free TypeRef/optional provenance, dds-cdr XCDR2/MD5 및 SCC/PSM 잔여 계약. Bitset 일반 assignability는 1.3 규칙/동등성 근거 필요. 전체 회귀/설치/Windows/벤더/독립 리뷰 미완료. 기존 금지사항 유지.

---

## 2026-12-11 — Stage 6 nested Minimal assignability subset
- 부모 `0f01d6919821f49bfa1283333f631904d2ba1450`, tree `9d7a1b02015880c66d8cfea91f351df491a7966f`. `MinimalAssignability::check_nested`에서 nested Struct/Union, KeyErased, Struct KeyHolder, XCDR1/2별 delimited/strong 규칙 일부 구현. 원본 metadata 변경 없음. 동일 비교 쌍 재진입 및 깊이 제한은 Indeterminate; 미검증 MINIMAL 동일성으로 승인하지 않음.
- GCC14.2 / Clang17 ASan/UBSan/LSan 각각 집중 직접 시험 2/2, 독립 헤더 및 전체 module inventory 통과. [시험 근거](docs/reviews/R0_34_MINIMAL_ASSIGNABILITY_NESTED.md).
- Stage 6 OPEN, 70%. NEXT: Union KeyHolder/domain coverage, Enum/Bitset 및 verified MINIMAL equivalence, recursive storage/assignability, Complete witness-free TypeRef/optional provenance, dds-cdr XCDR2/MD5, SCC/PSM 잔여 계약. 전체 회귀/설치/Windows/벤더/독립 리뷰 미완료. 기존 금지사항 유지.

---

## 2026-12-11 — Stage 6 decoded aggregate assignability subset
- 부모 `97201f6a0e94ecf94c0696340c230a59a249b59e`, tree `20e9a05b3f0fb2bd7514b1f934b6c31a26c01be2`. `MinimalAssignability::check_aggregate`로 Struct/Union의 FINAL/APPENDABLE/MUTABLE 일부 규칙, 상속 확장, MemberId/NameHash, 필수 멤버, 직접 key bound, discriminator 및 case/default 대응 검사. 원본 순서 또는 default 플래그 해석 불명 시 Indeterminate. 기존 non-aggregate API 유지.
- GCC14.2 / Clang17 ASan/UBSan/LSan 집중 CTest 각각 5/5, 독립 TypeObject 헤더/전체 module inventory 통과. [시험 근거](docs/reviews/R0_34_MINIMAL_ASSIGNABILITY_AGGREGATES.md).
- Stage 6 OPEN, 70%. NEXT: nested aggregate KeyErased/KeyHolder/strong 및 재귀/enum/bitset 규칙, storage provenance, Complete witness-free TypeRef 및 optional provenance, dds-cdr XCDR2/MD5, SCC/PSM 잔여 계약. 전체 회귀/설치/Windows/벤더/독립 리뷰 미완료. 기존 금지사항 유지.

---

## 2026-12-11 — Stage 6 non-aggregate Minimal assignability
- 부모 `3b8e7542892bd09b4ee22d72d36cee327c140494`, tree `e9e04ee72ba8c826de50d18d747b70a5d596b9fc`. `MinimalAssignability::check_non_aggregate`로 reader <- writer Primitive/Alias/String/Sequence/Array/Map/Bitmask의 decoded 일반 할당 가능성 검사. 확인되지 않은 hash 동일성으로 승인하지 않음. Struct/Union/Enum/Bitset/Annotation 등 잔여 규칙은 Indeterminate. 실제 sample construction/QoS/wire 검증과 분리.
- GCC14.2 / Clang17 ASan/UBSan/LSan 집중 CTest 각각 5/5, 독립 헤더/전체 module inventory 통과. 기존 소스 467개와 빌드 캐시 재사용, 컴파일 대상 2개 및 링크 1개씩. [시험 근거](docs/reviews/R0_34_MINIMAL_ASSIGNABILITY_LEAVES.md).
- Stage 6 OPEN, 70%. NEXT: aggregate/key/recursive assignability 및 storage provenance, Complete witness-free TypeRef 및 optional provenance, dds-cdr XCDR2/MD5, SCC/PSM 잔여 계약. 전체 회귀/설치/Windows/벤더/독립 리뷰 미완료. 기존 금지사항 유지.

---

## 2026-12-11 — Stage 6 decoded Minimal object validation
- 부모 `d61c0a407029eac67de569fb6d82bced1d02c4d8`, tree `16d024460231cf3085f845a226d9ed92c3f95f72`. `MinimalDependencyValidator::validate_objects`로 10개 Minimal 변형의 decoded 필드와 선택된 참조 대상 의미 검증을 추가. 기존 closure-only API 유지. 1.3 정렬/마스크 모호성의 기존 명시적 정책 유지. Alias/base 순환, 상속 ID, union label, annotation default 및 지원 map key 검사.
- GCC 14.2 / Clang 17 ASan/UBSan/LSan CMake/Ninja 집중 CTest 각각 5/5, 독립 헤더 컴파일 및 전체 module inventory 통과. [시험 근거](docs/reviews/R0_34_MINIMAL_OBJECT_VALIDATION.md).
- Stage 6 OPEN, 70%. NEXT: Minimal 재귀 storage/assignability, Complete witness-free TypeRef 및 optional provenance, dds-cdr XCDR2/MD5, SCC/PSM 잔여 계약. 해시/전체 의미/전체 회귀/설치/Windows/벤더/독립 리뷰 미완료. 기존 금지사항 유지. 다음 세션에서 동일 source/build snapshot 및 Git blob 목록 재사용 시 반복 패치 복원 생략 가능.

---

## 2026-12-11 — Stage 6 Minimal decoded dependency closure
- 부모 `678ea725e62c241e9b4485605cf2c76de7dae22d`, tree `bbcc1d97dba635982eec88ca6985b45c18c98eff`. 독립 Minimal 수신 참조 closure, EK 도메인, plain collection 식별자, SCC 길이/인덱스/강연결성 및 그룹 간 순환 거부, 작업량/재귀 제한. 원본 IDL/Complete 불필요. 전체 객체 의미 및 wire/hash 검증 아님.
- GCC 14.2 / Clang 17 ASan/UBSan/LSan 집중 직접 시험 각각 2/2, 전체 모듈 의존성 검사 통과. [시험 근거](docs/reviews/R0_34_MINIMAL_DEPENDENCY_CLOSURE.md).
- Stage 6 OPEN, 70%. NEXT: Minimal 객체 의미 검증/assignability, Complete witness-free TypeRef 및 optional provenance, dds-cdr XCDR2/MD5, SCC/PSM 잔여 계약. 전체 회귀/설치/Windows/벤더/독립 리뷰 미완료. 기존 금지사항 유지.

---

## 2026-12-11 — Stage 6 Minimal decoded projection
- 부모 `0edde59da822aed3bd1d2c21967b1e7ea4568327`, tree `ad790309e0d02d9a555b67f13b1aeaa0735195d9`. Complete→Minimal 10개 변형의 decoded 투영, 원본 선언 witness 불필요. Minimal hash/SCC와 Complete domain 분리, 호출자 제공 identity mapping, 1.3 정렬/마스크 불일치는 기본 거부 및 명시적 비교 정책. 실제 wire/hash/assignability 아님.
- TypeObject 독립 모듈 시험의 기존 역방향 include 결함 수정: metadata copy는 결합 시험으로 분리, 생산 모듈 의존성 불변. GCC/Clang sanitizer 집중 CTest 각각 5/5, 전체 module inventory 통과, 설치 신규 헤더 smoke 통과. [근거](docs/reviews/R0_34_MINIMAL_DECODED_PROJECTION.md).
- Stage 6 OPEN, 70%. NEXT: Minimal 수신/의존성 검증 및 assignability, Complete witness-free TypeRef와 optional provenance, dds-cdr XCDR2/MD5, SCC/PSM 잔여 계약. 전체 회귀/Windows/벤더/독립 리뷰 미완료. 기존 금지사항 유지.

---

## 2026-12-11 — Stage 6 decoded custom annotation provenance
- 부모 `aae7d9377965b4d97c179a9c5fdd81063291680f`, tree `f521332031c4fabdc80dfc34b2a6b793ad15764a`. 수신 Complete annotation 해시, param_seq 누락/빈 목록/명시 인덱스 보존, 기존 불변 sidecar 재사용, 그래프 복사/정확 비교/예산 반영. 원본 IDL 및 실제 wire/hash 검증 아님.
- GCC 14.2 / Clang 17 ASan/UBSan/LSan 각각 11/11 집중 시험 통과. Ninja 증분 재사용, 분할 빌드 및 no-op 확인. [시험 근거](docs/reviews/R0_34_CUSTOM_ANNOTATION_ORIGIN.md).
- Stage 6 OPEN, 70%. NEXT: builtin optional/custom-list presence 및 source-witness-free Complete, Minimal, dds-cdr XCDR2/MD5, SCC/PSM 잔여 계약. 전체 회귀/설치/Windows/벤더/독립 리뷰 미완료. 기존 금지사항 유지.

---

## 2026-12-11 — Stage 6 collection numeric ranges
- 부모 `6651922289be741a52c5b5552cdb5638e15d3195`, tree `0760d112e0ea3034b7eab428704af29f3061adee`. Sequence/Array element 및 Map key/value 범위 보존, Alias 교집합, 타입/범위/예산 검증, 그래프 복사/비교 반영. 열거/비트 필드의 range 및 원본 구문은 미투영.
- GCC 14.2 / Clang 17 ASan/UBSan/LSan 각각 10/10 집중 시험 통과. Ninja 증분 재사용 및 no-op 확인. [시험 근거](docs/reviews/R0_34_COLLECTION_NUMERIC_RANGES.md).
- Stage 6 OPEN, 70%. NEXT: decoded optional/custom provenance 및 원본 보충 정보 없는 Complete, Minimal, dds-cdr XCDR2/MD5, SCC/PSM 잔여 계약. 전체 회귀/설치/Windows/벤더/독립 리뷰 미완료. 기존 금지사항 유지.

---

## 2026-12-11 — Stage 6 decoded hash_id retention
- 부모 `5b4e89aa80e45b205d68273fce401f3c7159959f`, tree `35190f9658da6611203d8245981f4ca52ead561a`. Annex B decoded hash_id의 빈 값/누락 구분, 기존 sidecar 보존, 복사/비교/텍스트 편집 및 입력 예산 반영. MemberId 재산출 및 원본 IDL 발생 복원 아님.
- GCC/Clang sanitizer 집중 시험 각각 5/5, 증분 재빌드 1개 및 최종 no-op 확인. [시험 근거](docs/reviews/R0_34_DECODED_HASH_ID.md).
- Stage 6 OPEN, 70%. NEXT: 미지원 range site 및 wire optional/custom provenance, 원본 보충 정보 없는 Complete, Minimal, dds-cdr XCDR2/MD5 검증, SCC/PSM 잔여 계약. 전체 회귀/설치/Windows/벤더/독립 리뷰 미완료. 기존 금지사항 유지.

---

## 2026-12-11 — Stage 6 builtin unit sites and incremental build
- 부모 `f157970bfb5c1e5ff4271465114c0ba5c9f41045`, tree `beefc682ce5e270d2b961fea82775f8cec80488d`. Collection element/Map key/Enum literal/Bitflag/Bitfield unit 투영, 미지원 range/hash_id 명시적 거부. GCC/Clang 집중 시험 각각 2/2, 증분 Ninja 재사용 가능. [시험 및 빌드 근거](docs/reviews/R0_34_BUILTIN_UNIT_INCREMENTAL.md).
- Stage 6 OPEN, 70%. NEXT: hash_id/범위/provenance 및 원본 보충 정보 없는 Complete, Minimal, dds-cdr XCDR2/MD5 검증, SCC/PSM 잔여 계약. 기능 배치별 시험 및 커밋, 변경 없는 입력/빌드 재사용. 전체 회귀/설치/Windows/벤더/독립 리뷰 미완료. 기존 금지사항 유지.

---

## 2026-12-11 — Stage 6 decoded builtin annotation projection
- 부모 `a453b7079af6a756bd2630ecf6f897303524092a`, tree `650bcb19af28e40987bfcd09ca02e1c676cd3c86`.
- Annex B type verbatim 및 Struct/Union member/Alias body unit/min/max의 기존 BuiltinSiteDetails/NumericRanges 투영. hash_id 및 미지원 사이트는 거부, 원본 lexical/occurrence/optional presence 미복원.
- GCC 14.2 및 Clang 17 ASan/UBSan/LSan 직접 집중 시험 각각 2/2. [시험 근거](docs/reviews/R0_34_BUILTIN_ANNOTATION_IMPORT.md), [173개 입력 Git blob](docs/reviews/R0_34_BUILTIN_ANNOTATION_IMPORT_SOURCE_GIT_BLOBS.txt).
- Stage 6 OPEN, 70%. NEXT: builtin 잔여 사이트/hash_id/provenance, 원본 보충 정보 없는 Complete, Minimal, dds-cdr XCDR2 및 hash 검증, SCC/PSM 잔여 계약. DEF-15 집중 수정 및 DEF-17 최신 추적표 유지. 전체 CTest/설치/Windows/벤더/최종 독립 검증 미완료. main/안정화 브랜치/dds-cdr 변경 및 Actions 실행 금지.

---

## 2026-12-11 — Stage 6 shared MD5 / EquivalenceHash bytes
- 부모 `d1c00fb5c6eeb13a5df4b5ededa8d6e71da2e1d1`, tree `b48007be5417a5aed6b949d2618ad1c27a84b272`.
- 기존 MD5 전체 16바이트 digest 재사용, NameHash/MemberId 유지, EquivalenceHash 14바이트 helper 추가. 호출자 제공 정규 XCDR2 LE 범위만 해시하며 wire/encapsulation/closure 검증 아님.
- Python hashlib 13개 독립 골든 벡터, GCC 14.2 및 Clang 17 ASan/UBSan/LSan 집중 직접 시험 각각 2/2. [시험 근거](docs/reviews/R0_34_EQUIVALENCE_HASH_BYTES.md), [173개 입력 Git blob](docs/reviews/R0_34_EQUIVALENCE_HASH_BYTES_SOURCE_GIT_BLOBS.txt).
- Stage 6 OPEN, 70%. NEXT: builtin/provenance, 원본 보충 정보 없는 Complete, Minimal, dds-cdr XCDR2 실제 직렬화 및 해시 검증, SCC 및 PSM 잔여 계약. DEF-15 집중 수정 및 DEF-17 최신 추적표 유지. 전체 CTest/설치/Windows/벤더/최종 독립 검증 미완료. main/안정화 브랜치/dds-cdr 변경 및 Actions 실행 금지.

---

## 2026-12-11 — Stage 6 custom annotation site expansion
- 부모 `7e313de679ba56c5b5b29c6093bd4addcacb1a88`, tree `3b45fbc79acec3a3d0bf9c3eb036db3058b372ea`.
- Alias/Sequence/Map/Array/Enum/Bitmask/Bitset의 Annex B custom 적용 사이트 확장. Enum/Bitmask 선언 순서 매핑 및 동일 TypeArena 보존, 기존 이름/원본 보충 정보 제한 유지.
- GCC 14.2 및 Clang 17 ASan/UBSan/LSan 집중 직접 시험 각각 2/2. [시험 근거](docs/reviews/R0_34_CUSTOM_ANNOTATION_SITES.md), [173개 입력 Git blob](docs/reviews/R0_34_CUSTOM_ANNOTATION_SITES_SOURCE_GIT_BLOBS.txt).
- Stage 6 OPEN, 70%. NEXT: builtin/provenance, 원본 보충 정보 없는 Complete, Minimal, dds-cdr XCDR2/MD5, SCC 및 PSM 잔여 계약. DEF-15 집중 수정 및 DEF-17 최신 추적표 유지. 전체 CTest/설치/Windows/벤더/최종 독립 검증 미완료. main/안정화 브랜치/dds-cdr 변경 및 Actions 실행 금지.

---

## 2026-12-11 — Stage 6 DEF-15 formatter / DEF-17 trace
- 부모 `770bca64c4b279566522763d519d787e27410743`, tree `170cf4fcd8254fafee94e03ac46c91190a78036e`.
- DEF-15: 기존 짧은 전개와 정확한 36자리 유리수 계산을 결합. 3003 finite 입력 기존 출력 일치/round-trip, 극단 지수 작업량 감소, 낮은 예산에서 typed fallback 유지.
- GCC 14.2 및 Clang 17 ASan/UBSan/LSan 집중 직접 시험 각각 2/2. GCC -O2 비교와 로그는 [시험 근거](docs/reviews/R0_34_DEF15_DEF17.md), [173개 입력 Git blob](docs/reviews/R0_34_DEF15_DEF17_SOURCE_GIT_BLOBS.txt).
- DEF-17: CONFORMANCE_XTYPES_1_3.md 최신 영역/DEF 추적표와 이력 분리. 전 조항 감사 및 최종 후보 증거 미완료. Stage 6 OPEN, 70%. NEXT: custom 나머지 사이트/builtin/provenance, 원본 보충 정보 없는 Complete, Minimal, dds-cdr XCDR2/MD5, SCC 및 PSM 잔여 계약. 전체 CTest/설치/Windows/벤더/최종 독립 검증 미완료. main/안정화 브랜치/dds-cdr 변경 및 Actions 실행 금지.

---

## 2026-12-11 — Stage 6 applied custom annotation projection
- 부모 `6c3379f368205a95aff95fe321f281e07d8b53a0`, tree `1ceb20dcbe68cedd553ca0d492597fddb5ec540c`. 기존 173개 빌드 입력 중 의도한 두 파일만 변경.
- Annex B decoded ann_custom을 Struct/Union 타입, 멤버, discriminator에 투영. NameHash 충돌/미등록/중복 및 값 종류, 순서, 의존성, 작업량 검증. 기존 AnnotationAttachments와 단일 TypeArena 사용. 원본 IDL lexical/order 미확인, built-in 및 wire 원형 미보존.
- GCC 14.2 직접 집중 시험 2/2, Clang 17 ASan/UBSan/LSan TypeObject 시험 1/1; Clang 소비자 컴파일은 실행 제한 중단, 미검증. [시험 근거](docs/reviews/R0_34_APPLIED_CUSTOM_ANNOTATION.md), [173개 입력 Git blob](docs/reviews/R0_34_APPLIED_CUSTOM_ANNOTATION_SOURCE_GIT_BLOBS.txt).
- Stage 6 OPEN, 70%. NEXT: custom 나머지 사이트/builtin/provenance, 원본 보충 정보 없는 Complete 표현, Minimal, dds-cdr XCDR2/MD5, SCC 잔여 계약, PSM/DEF-15/17. 전체 CTest/설치/Windows/벤더/최종 독립 검증 미완료. main/안정화 브랜치/dds-cdr 변경 및 Actions 실행 금지.

---

## 2026-12-11 — Stage 6 decoded enumerated/bitset/annotation projection
- 부모 `5edea1aa11bb64a42db11765d7def23cde58e480`, tree `1078fb264fd1a8909cc266b56029a63d31ff1061`.
- Complete Enum/Bitmask/Bitset/Annotation decoded preview 추가. 호출자가 제공하는 원본 선언 순서/extensibility/extent/default 증거를 검사하며 누락 시 거부. Enum discriminator 지원. 단일 TypeArena 유지.
- GCC 14.2 및 Clang 17 ASan/UBSan/LSan 각각 집중 직접 시험 2/2. [시험 근거](docs/reviews/R0_34_COMPLETE_ENUMERATED_ANNOTATION.md), [173개 입력 Git blob](docs/reviews/R0_34_COMPLETE_ENUMERATED_ANNOTATION_SOURCE_GIT_BLOBS.txt).
- Stage 6 OPEN, 70%. NEXT: 원본 정보 없는 TypeObject의 안전한 표현 및 적용 Annotation/provenance, Minimal, dds-cdr wire/hash, DEF-01/02/04/05/06 잔여 계약, PSM/DEF-15/17. 전체 CTest/설치/Windows/벤더/최종 독립 검증 미완료. main/안정화 브랜치/dds-cdr 변경 및 Actions 실행 금지.

---

## 2026-12-11 — Stage 6 SCC decoded input policy
- 부모 `e19f1b6d66a20df3c483aa69e5a8d0f537f4c9dd`, 복원 tree `e1d59f1c4c28e2e91b38bad444cb2ab136214936`. 기존 173개 입력 blob 일치.
- DEF-04/05/06 부분: HashInput/Resolved 참조 정책 분리, 선택적 정규 문자열 bound 및 확인 가능한 SCC 정렬 검사. 기존 decoded preview 유지. DEF-02/VAL-01 singleton 제한 유지; 1.3 모호성 및 실제 수신/wire/hash 미해결.
- GCC 14.2, Clang 17 ASan/UBSan/LSan 각각 집중 직접 시험 2/2. [시험 근거](docs/reviews/R0_34_SCC_INPUT_POLICY.md), [173개 입력 Git blob](docs/reviews/R0_34_SCC_INPUT_POLICY_SOURCE_GIT_BLOBS.txt).
- Stage 6 OPEN, 70%. NEXT: Complete Enum/Bitmask/Bitset/Annotation의 보존 가능한 decoded 형태 및 provenance, Minimal, dds-cdr wire/hash, DEF-01/02/04/05/06 잔여 계약, DEF-15/17. 전체 CTest/설치/Windows/벤더/최종 독립 검증 미완료. main/안정화 브랜치/dds-cdr 변경 및 Actions 실행 금지.

---

## 2026-12-11 — Stage 6 decoded Complete Array
- 부모 `f137a8c19846fb56fecd9b58ff8b8dc9245a3a6c`, tree `b63e4393a1126f77cf5541d5938f4d6c8a52d4f5`, ZIP SHA256 `589417a0193c74c6122322cb7456760fe257bef4aa2fd4757c63651b1ab2a5f1`.
- Annex B CompleteArrayType decoded preview 추가: 다차원 경계 및 원소 flags 보존, 빈 mandatory detail의 익명 배열만 지원, 이름/주석 손실 방지 및 잘못된 flags/차원/작업량 거부. 직접 멤버 SCC 정렬 검증을 ArraySpec까지 확장. 단일 TypeArena 유지.
- GCC 14.2 및 Clang 17 ASan/UBSan/LSan 직접 집중 시험 각각 2/2, 실제 source hash 및 로그는 [시험 근거](docs/reviews/R0_34_COMPLETE_ARRAY.md), [173개 입력 Git blob](docs/reviews/R0_34_COMPLETE_ARRAY_SOURCE_GIT_BLOBS.txt). CTest 전체 및 설치 재시험 아님.
- Stage 6 OPEN, 70%. NEXT: DEF-02/04/05 수신 및 canonical 계약 검증, DEF-01/06 나머지 SCC 모호성, Complete Enum/Bitmask/Bitset/Annotation 및 annotation fidelity, Minimal, dds-cdr wire/hash, DEF-15/17. Enum 선언 순서/default와 미투영 ext/provenance를 추측하지 말 것. 마지막 동일 SHA 전체 CTest/설치/Windows/벤더/독립 검증 미완료. main/안정화 브랜치/dds-cdr 변경 및 Actions 실행 금지.

---

## 2026-12-11 — Stage 6 SCC 직접 멤버 정렬 검증
- 부모 `1643f7b3bd5c8f4014b16150f52cbe0eb5f739f6`, tree `44fdf3636142a421446f087bc56c3e164b28c88c`.
- DEF-06 부분 수정: 동일 SCC 내부 참조가 하나이고 명명된 구조체/공용체의 직접 멤버인 익명 Sequence/Map에 대해서만 1.3 §7.3.4.9.2 Step 4(b)의 ContainingFQN.member 정렬 이름을 도출해 검증한다. 역순 입력을 거부하며 typedef·복수 참조 등 불명확한 이름을 추측하지 않는다. 추가 순회/이름 작업량 차감, 기존 그래프 불변성 및 이름 검증 유지.
- GCC 14.2 및 Clang 17 ASan/UBSan/LSan CTest 집중 시험 각각 2/2, 별도 역순 재현은 부모 ACCEPTED → 수정본 REJECTED. [시험 근거](docs/reviews/R0_34_SCC_DIRECT_ORDER.md), [173개 입력 Git blob](docs/reviews/R0_34_SCC_DIRECT_ORDER_SOURCE_GIT_BLOBS.txt).
- Stage 6 OPEN, 70%. NEXT: DEF-02/04/05 수신/정규 표현 계약, DEF-01/06 나머지 표준 모호성 및 wire/hash 경계, Complete/Minimal TypeObject 잔여 개발, DEF-15/17. 현재 전체 CTest/최종 설치 재시험/Windows/벤더 시험 미완료. 1.4 임의 채택 및 main/검증 브랜치/dds-cdr 변경, Actions 실행 금지.

---

## 2026-12-11 — Stage 6 독립 리뷰 3차 수정 체크포인트
- 부모 `50283f2c5801d13f269e7d6eff9ed873fdec57e7`, 원본 ZIP SHA256 `c7c35315fa936f31327bf134616cd95c4713e96e31489f7f6fd02793825cbd21`, Git tree `2f45f9a508a6a4d59c909c8a4f6fcf68499cd96b` 일치.
- DEF-16: 내부 투영/할당 실패 시험은 binding_internal_tests로 이동(내용 동일), 독립 설치 소비자 폴더에 미설정 TypeProvider 및 실제 XML 파일/문서 로딩 시험 추가. 기존 XML 등록 훅만 내부 의존, 최종 공개 ABI는 미완료. 복사한 소비자 폴더만으로 빌드 가능.
- GCC 14.2 내부 시험 2/2, 결합 설치 CTest 4/4, Modern 설치 실행 2/2(전체 Modern 헤더 빌드는 중단). Clang 17 ASan/UBSan/LSan 활성화 별도 설치 신규 소비자 2/2. [판정 및 시험](docs/reviews/R0_34_STAGE6_REMEDIATION3.md), [173개 입력 Git blob](docs/reviews/R0_34_STAGE6_REMEDIATION3_SOURCE_GIT_BLOBS.txt).
- OMG DDSXTY14-35는 1.3 PlainCollection과 SCC 알고리즘의 모순 및 익명 정렬 이름 공백을 직접 기록한다. DEF-01/06은 표준 모호성/상호운용 검증 대상으로 유지, 무조건 PlainCollection 슬롯 제외하지 않음. DEF-02/04/05 및 VAL-01 미확정. XTypes 1.4 임의 채택 금지.
- Stage 6 OPEN, 70%. NEXT: SCC 단일 자기 루프/해시/정규 표현 정책 및 확정 가능한 DEF-06 정렬 검증, Complete 잔여 변형/Minimal, dds-cdr wire/hash, DEF-15 formatter, DEF-17 추적표. 전체 CTest/설치 최종 동일 SHA/Windows/벤더/독립 검증 미완료. main/검증 브랜치/dds-cdr 및 Actions 변경 금지.

---

## 2026-12-10 — Stage 6 독립 리뷰 2차 수정 체크포인트
- 부모 `8235c796ebf2fb85e1ed90fa0511f2dff97cff2a`, 원본 ZIP SHA256 `0956960d5a6d255eec0781133d439075cff238b551088342a8c286feae6ba50d`, 원본 tree `9e42fa8c956d90787d0f09bfe00ebee1d089b5f6` 일치.
- DEF-09: 확정적인 표준 aggregate/member 속성 불일치는 NotEqual; provenance 부족 및 내부 subset 비교 정책 유지. DEF-08: PSM 전용 헤더/테스트를 psm2012_bridge로 분리. DEF-13: XML backend 생성 시 libxml2 초기화 및 이전 버전 main-thread 선행 생성 계약, Threads 의존성 전달. DEF-13 TSan/전역 cleanup 검증은 미완료.
- GCC 14.2 Debug 집중 CTest 8/8 및 descriptor 직접 시험 1/1; Clang 17 ASan/UBSan/LSan descriptor/XML 직접 시험 2/2. GCC 별도 설치 Traditional 1/1, Modern 2/2, XML standalone 1/1; 헤더 45/56/44개 바이트 일치. 모듈 전체 inventory 검사 통과. [판정 및 시험](docs/reviews/R0_34_STAGE6_REMEDIATION2.md), [170개 입력 Git blob](docs/reviews/R0_34_STAGE6_REMEDIATION2_SOURCE_GIT_BLOBS.txt).
- Stage 6 OPEN, 70%. NEXT: DEF-16 독립 결합 소비자 테스트 경계, DEF-01/02/04/05/06 SCC와 TypeObject 표준 계약, DEF-15 formatter, DEF-17 추적표, 잔여 Complete/Minimal 및 dds-cdr wire/hash. VAL-01~05, 최종 동일 SHA 전체 CTest/설치/Windows/벤더/독립 검증 미완료. main/검증 브랜치/dds-cdr 및 Actions 변경 금지.

---

## 2026-12-10 — Stage 6 독립 리뷰 1차 수정 체크포인트
- 부모 `4f35b259f699f755131b460e33f75162e9dad4a3`, WIP 전용. Gemini 170/170 정적 감사(직접 실행 없음), Claude 부분 실행 리뷰 수신. 보고서 DEF-01~17 및 VAL-01~05를 [판정표](docs/reviews/R0_34_STAGE6_REVIEW_TRIAGE.md)에 기록했다.
- DEF-03(Int8/UInt8), DEF-07(미정의 SCC 판별자 예외), DEF-10(이름 경계), DEF-11(Map const), DEF-14(미완성 Enum bound), DEF-15(선택적 lexical 변환 실패 시 정확한 typed 값 보존) 수정. DEF-15 포매터 최적화 및 전체 표준/설치 게이트는 미완료다.
- GCC 14.2 및 Clang 17 ASan/UBSan/LSan 활성화, 각각 3/3 직접 컴파일·실행 통과. CTest 전체 및 설치 시험 아님. [170개 입력 Git blob](docs/reviews/R0_34_STAGE6_REVIEW_TRIAGE_SOURCE_GIT_BLOBS.txt). Stage 6 OPEN, 70%. NEXT: DEF-09의 명확한 속성 불일치, DEF-08/13/16 패키징·XML 안전성, DEF-01/02/04/05/06 SCC/표준 및 잔여 기능, DEF-17 추적표 정리. Annex A 인쇄 XSD는 unionMemberDecl에 id 속성을 명시하지 않으므로 DEF-12의 직접 속성 패치는 보류(VAL-02). Windows/벤더/wire/full regression 미실행. main/검증 브랜치/dds-cdr 및 Actions 변경 금지.

---

# DDS XTypes — 새 대화 인수인계 (2026-12-07)

## 1. 시작 기준
- Private repository: https://github.com/ryudegel/dds-xtypes
- Development branch: xtypes-redesign
- Latest checkpoint: R0.34-EqualityBuiltin; read live HEAD, RESUME.md and docs/reviews/R0_34_EQUALITY_BUILTIN.md. Native comparison and major builtin edits implemented; last full regression c-20, standard facade pending.
- Legacy main must remain frozen at 465a1db1800869249ad7a7a0b8fae80d394e8c0a.
- dds-cdr main is a separate project; functional core baseline f9363e7a68124da5746da2ca1a2cc6383116c353; architecture-only commit ca72e43a1d5086970b1f3336dcf70099e3afd8bd. Do not change core absent demonstrated defect/required gap. DSS is excluded from this project.
- Read AGENTS.md (owner directives), DEVELOPMENT_STATUS.md (historical checkpoint evidence and next items), ARCHITECTURE.md, CONFORMANCE_XTYPES_1_3.md, docs/SCHEMA_DISCREPANCIES.md and vendor-reference documentation before implementation. The latest owner directive overrides earlier per-stage packaging/review instructions.
- C++17, Windows/Linux, VS2019/2022, offline builds, strict warnings. Primary normative baseline OMG DDS-XTypes 1.3 formal/2020-02-04 (owner supplied PDF SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae), applicable IDL 4.2, DDS, RTPS, DDS-XML/JSON and C++ mappings. Beta separate. Reference Fast DDS/Cyclone/OpenDDS and RTI 7.7 with pinned revisions/licenses. Do not upload private source or supplied standards to external services.

## 2. Historical R0.26 scope and caveats (not current status)
R0.26 is internal Standard Type Model foundation, NOT a complete XTypes product or even a fully validated type model.
- TypeMetadata/TypeGraph/TypeArena: primitives, strings, collections, aliases, enum/bitmask, structures/unions/bitsets, dependency graph, inheritance, selected key shape validation and bounded graph/metadata checks. Existing TypeNode legacy model still present.
- MemberId/UnionMemberIds/UnionCases/BitsetLayout: allocation, name hash, union labels/default and inheritance, bitfield positions. SeparateDiscriminator vs ReserveZero are explicit local policies, not a settled wire discriminator ID. Annex B wide union label conversion, recursive wire inhabitation, map/key profile and bitset wire semantics need audit.
- Annotation/AnnotationAttachments/BuiltinResolver/EnumeratedResolver/AggregateResolver: source-presence-aware annotation values and attachments, member ID resolution, declaration order and inherited base metadata. Full parser/frontend applicability and scope binding not done.
- MemberDefaults: sparse arena-bound explicit scalar/string/enum values, distinguishes Absent/TypeDefault/Explicit; optional explicit values rejected. Typedef defaults, composite runtime initialization, TryConstruct and wire projection pending.
- TypeUsage: topic/nested lowering and representation mask metadata; module intersection is provisional; alias topic, recursive representation restrictions and actual QoS/codec negotiation pending.
- NumericRanges: exact numeric endpoints including uint64 and canonical binary128; alias and member restrictions combined by intersection, provisional precedence; explicit checks only. Default consistency, other sites and full grammar pending.
- BuiltinDetails R0.26: unit and repeated verbatim strings/placement/language with logical budgets; enum name/value correspondence helper, both policies true to suppress checks. Not attached to TypeArena; no full Assignability, code emission, typedef unit propagation or TypeObject conversion. Do not silently collapse repeated verbatim records into bounded Annex B single record.
- Keep one authoritative semantic model. Existing sparse sidecars are preliminary, must be bound to matching arena and unified before stable public APIs; no new parallel semantic type system.

## 3. R0.27 next implementation (start here)
R0.27a through R0.27c-1 are implemented and scoped-tested. Resume at R0.27c-2: IDL source-order incomplete-type legality and remaining scope rules, then unified metadata and regression. ScopeArena is the actual provenance-checked composition; ScopeSession alone provides only syntactic snapshots. Product-neutral namespaces and module test/dependency policy now apply. First independent Gemini/Claude review at mature Standard Type Model checkpoint; see latest AGENTS.md (overrides final-only timing). Read the latest DEVELOPMENT_STATUS.md entry. R0.27 is not complete. The historical R0.26 baseline and Windows delivery pins below remain valid.
1. Namespace/Scope registry and qualified type names. Audit applicable IDL name resolution and case rules, distinguish source identifier grammar from complete wire name/hash. Support module reopen, nested scopes, relative/absolute resolution, declaration collisions and forward-reference lifecycle as allowed by the standard. Preserve exact names and deterministic identity; avoid unbounded recursion/work; integrate existing NodeId/TypeArena rather than duplicating descriptors. Add positive/negative and budget/retry tests. Record unresolved frontend policy explicitly.
2. Unified declaration-site metadata binding and scope propagation: integrate BuiltinDetails and enum policy, existing AnnotationAttachments, MemberDefaults, NumericRanges, TypeUsage; preserve source absence/bare/explicit distinction and arena identity. Avoid forcing extra per-member runtime memory for absent annotations. Audit all supported sites and typedef/default/range consistency, and avoid treating optional absence as numeric zero.
3. Audit existing provisional policies (see status and conformance log) against supplied normative standards, fix confirmed defects. Migrate and retire TypeNode only after replacement tests establish parity. Full original CMake regression across GCC and Clang Sanitizers; preserve all relevant historical regression cases. Mark model complete only with documented acceptance evidence; native Windows remains open.
4. Hybrid serialization prototypes after model checkpoint: one CDR core + minimal shared execution IR, generated direct static and TypeObject codecs, immutable DynamicData compiled plans with prebound checked slots. Compare opcode vs prebound handlers and existing plan/direct core for equal semantics. XCDR1/2 LE/BE, scalar/nested/optional/union/map, 64KiB/1MiB/10MiB+ UMAA; size/encode/decode, cold compile/bind and warm, allocations/peak memory, p50/p99/max. Preserve transactions and untrusted budgets.
5. Remaining product roadmap: DynamicType/Builder/Factory, DynamicData, CDR integration, TypeObject/Identifier, assignability, IDL/XML/JSON frontend, Traditional/Modern C++ code generation, TypeSupport/TypeLookup/key, UMAA, bidirectional vendor interoperability, performance/stability, final independent review and Korean comments/manual. Follow dependency order and existing architecture; no premature conformance claim.

## 4. Test status, environment limitations
- R0.26 actual scoped Linux test builtin_details_test: GCC14.2 Release 1/1; Clang17 Debug ASan/UBSan/leak checks 1/1. New tested blobs BuiltinDetails.hpp 81c028447ffce039361086c8b37332f2fa38d531; builtin_details_test.cpp be5def98ed96d8b2c4590eab07464d1dbeb05f22. Prior R0.25 scoped tests 8/8 per compiler are historical, not R0.26 full regression.
- 19 test targets in original CMakeLists.txt, 18 existing not rerun at R0.26. Latest full original tree build not verified. Windows/MSVC, vendor runtime, wire interoperability and final independent review not run. Linux fixture runner Release/Debug 2/2 is a scoped tooling check, not native Windows.
- Container state may reset. GitHub connector can fetch private files and write blobs/trees/commits, but full private archive transfer to local container has not been established. Prefer actual complete source with matching manifest; otherwise reconstruct exact needed files and verify git hash-object against pinned tree before testing. Do not report nonexistent files or tests. Ask owner for authenticated full ZIP only when truly necessary to unblock full regression, not as a substitute for available work.
- Commit only verified changes where possible; log compiler/configuration, exact test count, commands, source hashes and unresolved scope. If tests cannot run, label untested explicitly. Use no GitHub Actions (quota exhausted), paid services, external publication or unapproved reviewer submissions. Use [skip ci]. Keep legacy main unchanged.
- Final Gemini/Claude independent reviews only after overall implementation candidate complete; identical frozen private source, owner transfers and returns reports, no invented approvals.

## 5. Latest Windows delivery rule (owner request)
Windows test environment and downloads are ON REQUEST ONLY. Continue C++17 cross-platform development and CMake test registration normally. Do not regenerate or provide Windows kit/report/demo/evidence archives or run Windows-specific packaging fixtures at every checkpoint. Last kit R0.26, delivery commit 9b726946a83d84e22e5795c57bf68a255a36458c, 19 Release + 19 Debug = 38 runs per selected VS version. Not executed natively. Runner/manifest intentionally pinned until requested; on demand regenerate against actual selected current tree and verify exact test inventory and Git blobs, then supply source ZIP + verify_windows.cmd, HTML report/log/evidence ZIP instructions. Do not waive native Windows release verification.

## 6. 새 창에 입력할 요청
"ryudegel/dds-xtypes 저장소의 xtypes-redesign 브랜치에서 HANDOFF.md, AGENTS.md, DEVELOPMENT_STATUS.md, ARCHITECTURE.md 및 CONFORMANCE_XTYPES_1_3.md를 읽고 최신 실제 커밋을 확인한 후 R0.27부터 계속 개발해줘. Windows 시험 환경은 내가 요청할 때만 제공하고, 기존 개발 규칙을 유지해 실제 개발·시험·커밋까지 진행해줘."

## Latest owner direction (2026-12-07)
General-purpose DDS XTypes, no product-specific namespace. Preserve dds::xtypes and user IDL names. Modular design, narrow acyclic dependencies and per-module verification; test partitions now selectable by XTYPES_TEST_MODULES, default all 21 tests; real separate target boundary checks and full regression still pending. First external review after mature Standard Type Model checkpoint, not every small increment and not final-only. Windows kits remain on request.

## Latest checkpoint R0.27b-2a
ScopeSession and read-only lookup implemented, 3/3 scope tests pass GCC Release and Clang ASan/UBSan. Default all 22 tests registered, other 19 not rerun. Actual TypeArena binding still next. Product-neutral rules unchanged; use latest DEVELOPMENT_STATUS.md and AGENTS.md; no Windows kit unless requested.

## Latest checkpoint R0.27b-2b
Actual ScopeArena composition and dependency witness checks implemented. Scope + scope_binding + arena 8/8 GCC Release and Clang ASan/UBSan, all 23 registered, remaining 15 not rerun. Actual TypeArena dependency closure reconstructed and hash-verified. Next R0.27c, then unified metadata and review gate. See latest DEVELOPMENT_STATUS.md. No external review yet or Windows kit unless requested.

## Latest checkpoint R0.27c-1
Enum literal injection, exact named category and atomic declaration/arena finalization complete for supported subset. Scope+scope_binding+arena 9/9 per compiler; default all 24 registered, remaining 15 not rerun. Next incomplete source type legality, metadata integration, migration and review gate. See latest DEVELOPMENT_STATUS.md.

## Latest checkpoint R0.27c-2
SourceCompleteness strict IDL source-time legality implemented and tested with actual graph and arena. GCC Release and Clang ASan/UBSan 11/11 each (scope;scope_binding;arena;graph), 25 total registered; 14 not rerun. Review gate remains blocked by source naming audit, unified metadata, TypeNode migration, module boundaries, full regression and 1.3 clause audit. Continue per latest DEVELOPMENT_STATUS.md. No Windows kit unless requested.

## Latest checkpoint R0.27d
Six logical CMake module targets plus direct-include ownership/acyclic dependency contract. Selected scope;scope_binding;arena;graph 15/15 per GCC and Clang (11 C++ + 4 CMake tests). Default all 32 registered (25 executable + 7 contract); remaining 17 not run. Next unified declaration metadata, source-name audit, TypeNode migration and full regression/1.3 audit before first independent Standard Type Model review. Existing Windows kit is pinned historical and not updated. See latest DEVELOPMENT_STATUS.md.

## Latest checkpoint R0.28a
Immutable DeclarationMetadata composition of four sidecars and sparse explicit-default/range consistency implemented. Actual direct GCC and Clang sanitizer 5/5 per compiler (2 new, 3 original), 34 registered total, remaining 29 not rerun. Full CMake/contract regression pending. Next R0.28b arena-bound text and enum source policy, scoped composition/propagation, TypeNode migration and full clause/regression gate. See latest DEVELOPMENT_STATUS.md. Independent review not ready; no Windows kit unless requested.

## Latest checkpoint R0.28b
BuiltinSiteDetails fifth sidecar binds text and enum settings to exact TypeArena; 4/4 direct GCC/Clang sanitizer per compiler, 35 default registered (28 C++ + 7 contract); remaining 31 not rerun at this checkpoint. Prior R0.28a 5/5 confirmed. Next scoped model composition and module default propagation R0.28c, source-name audit, TypeNode migration and full clause/regression gate. See DEVELOPMENT_STATUS.md. No Windows kit unless requested; independent review not yet ready.

## Latest checkpoint R0.28c-1
ScopedDeclarationModel and seventh independent declaration_model target complete. Actual CMake 2/2 per GCC Release and Clang sanitizer, existing scope_arena_test PASS per compiler, direct 5 contract checks PASS (one overlaps CTest). 7 unique registrations exercised, 37 total; 30 not rerun. Next R0.28c-2 module defaults and actual aggregate source lowering, source-name audit, legacy parity/migration and full regression/1.3 audit. See DEVELOPMENT_STATUS.md. Independent review not ready; no Windows kit unless requested.

## Latest checkpoint R0.28c-2a
Shared ScopeDefaults + actual ScopeRegistry/Session module defaults implemented and tested; GCC Release/Clang sanitizer scope CMake 5/5 each, original member_id_test direct PASS each. Six unique of 38 registered; other 32 not rerun. BuiltinResolver shared-helper extraction downstream compile unverified. Next R0.28c-2b ScopeArena annotated module entry and Struct/Union lowering with actual inherited IDs/handles, downstream regression, name audit, legacy migration and full clause/regression gate. Conservative reopen policy documented. Independent review not ready; Windows kit on request only.

## Latest checkpoint R0.28c-2b
Actual scoped aggregate lowering connected to module policy and shared aggregate resolver; 4/4 direct GCC/Clang sanitizer, 5/5 CMake scope per compiler, 4 additional module contract checks. 13 unique of 39 registrations, other 26 not rerun. Prior BuiltinResolver downstream compile gap closed. Next source-name audit/member registration and collision/rollback, remaining source annotation propagation, TypeNode migration, full regression and XTypes1.3 clause audit. See DEVELOPMENT_STATUS.md. Independent review not ready; no Windows kit unless requested.

## Latest checkpoint R0.29a
SourceNames and atomic aggregate local member scope registration implemented. Actual 6/6 direct GCC/Clang sanitizer each, scope CMake 5/5 each, additional four dependency contracts. 15 unique of 40 registered, remaining 25 not rerun. Explicit source member tokens and folded ancestor collision checks, local bitflag/bitfield lexical checks; late registration, inherited nested lookup and flag/field scope integration still pending. Next R0.29b source order/remaining name scope audit, then topic/representation, TypeNode migration, full clause/regression gate. See DEVELOPMENT_STATUS.md. Independent review not ready; Windows kit only on request.

## Latest checkpoint R0.29b-1
Ordered local member declarations added without changing batch-only compatibility or raw TypeArena. GCC/Clang sanitizer direct 11/11 each; CMake scope;scope_binding 10/10 each; five direct module contracts PASS. 18 unique of 41 registered, remaining 23 not rerun. Prior names intentionally retained after failed finalization; parser must supply ordered events, final descriptor and tokens. Next R0.29b-2 remaining scope/name audit (bitflag/bitfield and inherited nested/qualified visibility; distinguish standard from profile), topic/representation, legacy TypeNode migration, full clause/regression gate. See DEVELOPMENT_STATUS.md. Independent review not ready; Windows kit only on request.

## Windows verification delivery R0.29b-1 (owner request)
Pinned source f7af4f2e1b08e9b7255513cbf0b8e808d8c4a45b, 41 tests each Release/Debug, 65 raw source/build blobs. Updated runner, guide and manifest; Linux synthetic driver fixtures and actual partial-source rejection verified, native Windows NOT RUN. Source/test files unchanged; next development R0.29b-2. See DEVELOPMENT_STATUS.md and docs/WINDOWS_VERIFICATION.md. User runs verify_windows.cmd and returns verification-evidence.zip.

## Latest checkpoint R0.29b-2
Explicit type-local bitflag/bitfield lookup, alias/base owner resolution and bit value/position implemented on immutable ScopedTypeModel; no new lexical namespace assumption. Actual GCC/Clang CMake scope;scope_binding 11/11 each, direct 5/5 each and three additional contracts; 19 unique of 42 registrations, 23 not rerun. Remaining lexical grammar/inherited nested name decisions tracked in clause audit. Next R0.30 topic and representation source policy, then legacy TypeNode migration and full clause/regression gate. Windows package remains pinned R0.29b-1; manual delivery 28a5a0c unchanged; refresh only on request. Independent review not ready.

## Windows C4456 remediation / R0.29b-2 delivery
Owner confirmed C4456 at TypeArena.hpp line 603; rename duplicated condition variables in source commit e4e0081f8344d3b811044bd50d653afd232b0a3d. Actual GCC 4/4, Clang sanitizer 2/2 strict shadow checks; remaining Clang work interrupted, MSVC not rerun. Current kit pinned to this source, 42 tests/config, 66 manifest files; manual-only delivery for Naver mail. See DEVELOPMENT_STATUS.md and docs/WINDOWS_VERIFICATION.md. Continue R0.30 after owner-requested Windows delivery; Windows acceptance open.

## Latest checkpoint R0.30a
Owner reports previous Windows build succeeds, tests running; native acceptance still pending final counts. Shared representation policy, module mask propagation and owner-checked declaration scope query bridged to TypeUsage. GCC 3/3, Clang 2/2 (new test sanitizer, original module_defaults normal), 5 direct contracts PASS, 2 contracts blocked missing local baseline headers. 8 successful unique of 43 registered, 35 not passed/verified at checkpoint. Next R0.30b topic priority and complete scoped TypeUsage snapshot (avoid silently dropping inherited mask), then TypeNode migration and full clause/regression gate. See DEVELOPMENT_STATUS.md. Windows kit only on request, manual delivery 81499d7 unchanged; no confidential log export. Independent review not ready.

## Latest checkpoint R0.30b
Actual source @topic lowering and explicit settings rollback, automatic complete named declaration TypeUsage derivation on same arena implemented. GCC 7/7 direct, Clang sanitizer new test 1/1; five module contracts PASS after correcting direct dependency; two blocked missing baseline headers. 12 successful unique of 44 registrations, 32 not passed/verified in this checkpoint. Next R0.30c final ScopedDeclarationModel composition and usage consistency, then TypeNode migration and full clause/regression gate. Windows manual delivery 81499d7 remains unchanged; previous build reported successful, test counts pending. See DEVELOPMENT_STATUS.md. Independent review not ready.

## Latest checkpoint R0.30c
Final scoped declaration usage construction/consistency complete for current named declaration profile, old all-default constructor compatibility preserved. GCC Release declaration_model CTest 6/6 after fixing checked union witness reserve; original type_usage direct PASS; Clang sanitizer three tests PASS; five direct contracts PASS. 11 unique of 44; three contracts blocked missing TypeNode/EnumeratedResolver headers, 30 not rerun. Local /tmp/r030c has 52/72 original+changed source/build files, newly acquired eight dependency headers match Git blobs. Next R0.31 legacy TypeNode parity/migration, missing source acquisition, complete clause and regression gate. Existing Windows package 81499d7 unchanged, test result pending. See DEVELOPMENT_STATUS.md. Independent review not ready.

## Latest checkpoint R0.31a
Legacy TypeNode usage audited across 69 baseline headers/tests; only self and model_test (new comparison test added). Shared alias query and string element kind on arena; new differential test GCC and Clang sanitizer PASS, three downstream GCC tests PASS; all eight module contracts PASS after acquiring exact missing headers. 12 unique of 45 tests, 33 not rerun. Local /tmp/r031a now 55/73 source/build files, all headers available, 18 original tests missing including model_test. Keep legacy until original test/full regression and permanent migrated assertions verified. Next R0.31b source acquisition and migration; full clause/regression gate then independent review. Windows manual delivery 81499d7 unchanged. See DEVELOPMENT_STATUS.md.

## Latest checkpoint R0.31b-1
Original model test recovered and passes; permanent arena-only regression added, legacy and differential retained. GCC foundation;graph CTest 8/8, GCC direct new/differential PASS; Clang sanitizer old/new/differential 3/3 PASS; 8/8 direct contracts. 16 unique of 46 registered, 30 not rerun. Local /tmp/r031b 61/74 source/build files, all headers and 25/38 tests, 13 original tests missing (see DEVELOPMENT_STATUS.md). Next acquire missing tests and full regression before retirement, then post-retirement regression and clause audit. Existing Windows manual kit 81499d7 unchanged. Independent review not ready.

## Latest checkpoint R0.32 — first independent review candidate
Legacy TypeNode retired. Full pre/post GCC and Clang sanitizer regressions passed: 46/46 before, 44/44 after, each compiler; 71/71 post-retirement source/build files exact. Pinned source 68a1851bba8826d67dad3a85ab2e1b9619650bcd. Read docs/reviews/STANDARD_TYPE_MODEL_R0_32.md, R0_32_SOURCE_GIT_BLOBS.txt and separate Gemini/Claude requests. This is review entry of implemented profile, not acceptance. Remaining normative questions explicit; do not begin dependent public binding/serialization until both actual review results and verified P0/P1 dispositions. Owner transfers private bundle; no external automatic submission. Windows delivery remains separately pinned; final current MSVC not verified. Owner prefers no routine intermediate reports until review checkpoint. No background execution claim.

## Latest checkpoint R0.33a
Gemini review received and initially dispositioned in docs/reviews/R0_33a_GEMINI_DISPOSITION.md. Five targeted reproduction groups fail baseline and pass fixed GCC/Clang; full 45/45 both. 01,03 optional projection,06 fixed; 04 external subset and 11 source name subset fixed; reject blanket 02 union inheritance removal and 05 topic conflict rule on 1.3 primary text. IDL octet default and normative last+1 kept. Remaining findings and required audit in disposition. Claude unavailable (usage cap), independent review pending; internal review separate. Next R0.33b outstanding issues, then gate; no current GO. Existing Windows package unchanged, do not refresh absent explicit request.

## Latest checkpoint R0.33b
Owner explicitly directs continued development with Claude review incorporated later; no wait for independent Claude feedback, do not confuse own checks with independent approval. See AGENTS.md latest directive. R0.33b follow-up disposition and manifest docs/reviews/R0_33b_GEMINI_FOLLOWUP.md / R0_33b_SOURCE_GIT_BLOBS.txt. 46/46 GCC +46/46 Clang sanitizer; 20k targeted fuzz inputs, no failures. All source/build files verified, 73 final. Remaining range/default, annotation source namespace/applicability, empty key projection and broader safety audit; explicit profile and wire/frontend gaps preserved. Next R0.33c address these, then intended model gate. Local /tmp/r033 modified from exact R0.33a backup; /tmp/r033b-logs. Existing Windows kit unchanged; no dependent expansion until verified intended-model defects addressed, Claude not a standalone blocker.

## Latest checkpoint R0.33c-1
Scoped UTF-16 string constant validation implemented; GCC/Clang sanitizer direct new foundation test PASS 1/1 each with exact remote blob hashes, annotation integration/CMake not executed due unavailable local full source recovery. 47 intended registrations, 46 not rerun. See DEVELOPMENT_STATUS.md and docs/reviews/R0_33c_1_WIDE_CONSTANT_VALIDATION.md. Next R0.33c-2 actual source closure and integration/full regression, outstanding range/default, annotation source namespace/applicability, empty key, robustness and model gate. Claude deferred, no Windows delivery unless requested.

## Latest checkpoint R0.33c-2
IDL default reachability source check implemented. GCC and Clang sanitizer direct foundation 2/2 each; ScopeArena/TypeArena/Annotation integration not executed. 48 intended registrations, 46 not rerun. See DEVELOPMENT_STATUS.md and docs/reviews/R0_33c_2_IDL_UNION_DEFAULT.md. Next exact source acquisition, full regression and outstanding model gate. Owner directs all modules developed until independent review request; no routine review interruption. Windows only on request.

## Latest checkpoint R0.33c-3
Implemented explicit annotation omission policy and allocation-failure-safe internal constant copies. Recovered exact 13 headers and 6 tests, direct GCC and Clang sanitizer 6/6 each, 97 injected failures per compiler. TypeArena and Annotation integrations now verified in recovered closure; ScopeArena and full CMake not run (49 intended tests, 43 not rerun). See DEVELOPMENT_STATUS.md and docs/reviews/R0_33c_3_ANNOTATION_AND_FAULT_INJECTION.md. Continue R0.33c-4: remaining scope and declaration-model closure, range/default, annotation source scope and key audit, full regression. Owner directs all module development before independent review request, no routine review interruption, no Windows environment unless requested.

## Latest checkpoint R0.33c-4
NumericRanges default assessment implemented with no clamping or implicit publication rejection. GCC and Clang sanitizer direct 8/8 each, exact 22 local files verified, 97 allocation failures each retested. 50 intended registrations, 42 not rerun. ScopeArena and DeclarationMetadata integration pending. Continue R0.33c-5: recover exact remaining closure, test scope and declaration metadata, annotation namespace/applicability, empty key and full regression. No independent review request or Windows package unless explicitly requested. See DEVELOPMENT_STATUS.md and docs/reviews/R0_33c_4_DEFAULT_RANGE_ASSESSMENT.md.

## Latest checkpoint R0.33c-5
Structural key projection diagnostic implemented and tested (NoKey/EmptyProjection/ValueProjection), existing freeze validation unchanged. GCC and Clang sanitizer direct 9/9 each, previous allocation failure 97 sites each, 23 exact local files. 51 intended registrations, 42 not rerun. Continue R0.33c-6: remaining exact closure, annotation source namespace/applicability, ScopeArena and DeclarationMetadata integration, full regression. No independent review interruption or Windows environment delivery. See DEVELOPMENT_STATUS.md and docs/reviews/R0_33c_5_KEY_PROJECTION.md.

## Latest checkpoint R0.33c-6
Annotation named/bare/positional application forms implemented at resolved declaration/attachment boundary; actual DeclarationMetadata and MetadataContracts regression passed. GCC and Clang sanitizer direct 12/12 each, previous 97 injected allocation sites each, exact local 34-file source closure. 52 intended tests, 40 not rerun. Continue R0.33c-7: actual annotation name namespace distinct from ordinary identifiers, lexical normalization and remaining applicability, exact ScopeArena/ScopedDeclarationModel closure and full regression. No review interruption, no Windows delivery unless requested. See DEVELOPMENT_STATUS.md and docs/reviews/R0_33c_6_ANNOTATION_SOURCE_FORMS.md.

## Latest checkpoint R0.33c-7
Separate annotation lexical namespace and owner-checked SourceAnnotationRef implemented. ScopeArena and ScopedDeclarationModel actual integration now pass. 19/19 executable tests per compiler (7 fresh builds + 12 exact unchanged-closure binary reruns); CMake scope 6/6 and scope_binding contract PASS. Exact local closure 51 files, remaining 29 remote files to recover, 53 intended tests, 32 not rerun. Continue R0.33c-8: semantic AnnotationDeclaration binding/composition, consistent redefinition, remaining source applicability, recover whole source and full regression. See DEVELOPMENT_STATUS.md and docs/reviews/R0_33c_7_ANNOTATION_NAMESPACE.md. No independent review interruption or Windows delivery unless requested.

## Latest checkpoint R0.33c-8
Resolved scoped annotation declaration binding and composition complete for supported constant parameter profile. Fresh 20/20 executables per compiler, existing 97 allocation failures each, all 8 module contracts/inventory pass. Exact local closure 56/82 files, all 33 headers; 26 missing local test sources (present remotely), 54 intended registrations. Continue R0.33c-9 full test restoration/CMake regression and remaining applicability/lexical redefinition before dependent expansion. See DEVELOPMENT_STATUS.md and docs/reviews/R0_33c_8_SCOPED_ANNOTATION_BINDING.md. No external review interruption or Windows delivery unless requested.

## Latest checkpoint R0.33c-9
Owner ZIP fully restored and verified, 82/82 source/build blobs, 0 missing files. Baseline full 54/54 GCC Release and Clang sanitizer; explicit annotation lexical definition occurrences and consistent ordinal binding implemented; changed full CMake regression again 54/54 each. Existing 97 allocation failure points each and targeted 20k graph/union fuzz PASS. Local exact source /tmp/r033c9-full/dds-xtypes-xtypes-redesign and builds/logs /tmp/r033c9-full (availability across turns not guaranteed). Final manifest docs/reviews/R0_33c_9_SOURCE_GIT_BLOBS.txt, evidence R0_33c_9_FULL_REGRESSION_AND_REDEFINITION.md. Continue R0.33c-10 remaining annotation sites/applicability, alias policy and gap audit; retain actual internal model gate and proceed all modules before requested external review. No full model GO, no independent review interruption, no Windows environment unless requested.

## Owner testing policy update (2026-12-07)
Follow the latest AGENTS.md impact-based testing rule: routine changes test affected modules and relevant downstream contracts/integration only; full regression at development-stage gates including before independent review, not at every checkpoint. Last full regression remains R0.33c-9 source 8e450cc2a70e5bd167618558d68b67e86a1134e2 (54/54 GCC and 54/54 Clang sanitizer). This is a documentation-only policy update; no code or tests changed. Resume R0.33c-10 as recorded above.

## Latest checkpoint R0.33c-10
Alias defaults implemented (direct member > nearest alias > type default; optional absent). Direct alias range consistency at publication, inherited range diagnostic at use site. GCC/Clang targeted 10/10 each; 103 allocation sites each; 44 of 54 registrations intentionally not rerun. All 82 source/build files exact, local source /tmp/r033c9-full/dds-xtypes-xtypes-redesign, builds same parent directory, evidence /tmp/r033c10-logs (session persistence not guaranteed). Last full regression R0.33c-9 8e450cc2a70e5bd167618558d68b67e86a1134e2. See docs/reviews/R0_33c_10_ALIAS_DEFAULTS.md and R0_33c_10_SOURCE_GIT_BLOBS.txt. Continue R0.33c-11 remaining source applicability/module metadata and robustness. Use change-impact tests and stage-level full regression per AGENTS.md. No routine independent review interruption or Windows delivery.

## Latest checkpoint R0.33c-11
Module custom annotation sidecar implemented via shared storage, exact source snapshot and canonical declaration catalog. Targeted 11/11 each compiler, existing 103 allocator failure positions each; 44/55 registrations not rerun. Exact 84 source/build files. Last full regression R0.33c-9 (8e450cc2a70e5bd167618558d68b67e86a1134e2). Local source /tmp/r033c9-full/dds-xtypes-xtypes-redesign, evidence /tmp/r033c11-logs (session persistence not guaranteed). See docs/reviews/R0_33c_11_MODULE_ANNOTATIONS.md and R0_33c_11_SOURCE_GIT_BLOBS.txt. Continue R0.33c-12 additional applicable source sites, module/catalog allocation safety and intended-model gate audit. Latest AGENTS policy: impact-based tests and bounded module/risk independent review packets with explicit coverage ledger; full stage automated regression remains separate. No automatic external review or Windows delivery.

## Latest checkpoint R0.33c-12
New-window quick entry: RESUME.md. Test-only shared allocation fixture and new scoped annotation failure injection verified 38 additional sites, prior 103 retained, 141 per compiler. GCC Release and Clang ASan/UBSan/LSan targeted 4/4 each, 52 of 56 registrations not rerun. Exact 86 source/build files, manifest docs/reviews/R0_33c_12_SOURCE_GIT_BLOBS.txt; evidence R0_33c_12_SCOPED_ALLOCATION_SAFETY.md. Local source /tmp/r033c9-full/dds-xtypes-xtypes-redesign, logs /tmp/r033c12-logs (may not persist). Last full regression R0.33c-9 8e450cc2a70e5bd167618558d68b67e86a1134e2. Continue R0.33c-13 consolidate model requirement/disposition gate, fix necessary semantic defects and distinguish parser/runtime/wire later work. Follow impact-based tests, stage full regression and bounded review packets; no routine review interruption, Windows only on request.

## Latest checkpoint R0.33c-13
R0.33c-13: strict Char16 scalar validation in Foundation, shared by Union and Annotation; 4 files changed, 86 source/build files verified; GCC14.2 Release and Clang17 ASan/UBSan/LSan clean full regression 56/56 each (48 executables + 8 contracts), 141 ordinary allocation failure positions each. Last full regression now R0.33c-13 (this checkpoint). Model disposition/gate and bounded review packet ledger: docs/reviews/R0_33c_13_MODEL_GATE.md; exact manifest docs/reviews/R0_33c_13_SOURCE_GIT_BLOBS.txt (1fa1f658286e64ec8e69ce213311c26d81481358). No model GO or independent review; Windows/vendor/wire/performance and fresh fuzz not run. NEXT R0.33c-14: key semantic views, alias effective metadata and representation requirements audit; implement verified necessary model gaps, preserve one arena; do not extend parser-only features indefinitely. No main/CDR/Actions/Windows package changes.

## Latest checkpoint R0.33c-14
R0.33c-14: added arena-owned RelatedKeyView (KeyHolder/KeyErased semantic member views), separate from serialized key projection. Alias resolution, inherited base-first locations, effective key flags and union discriminator-only view, bounded traversal and retained immutable arena. New header/test and two CMake registrations; all 86 parent blobs verified, final 88 entries. GCC14.2 Release and Clang17 ASan/UBSan/LSan selected 16/16 each (one fresh executable, seven unchanged arena executables, eight fresh contracts), 41/57 registrations not rerun. Last full regression R0.33c-13 2d9635ec0d882ee569e83b89b96a6061440e9de1 56/56 each. See docs/reviews/R0_33c_14_RELATED_KEY_VIEW.md and docs/reviews/R0_33c_14_SOURCE_GIT_BLOBS.txt (0e6551247b73ab03bbff92d3ebb1feb557a2d8f9). NEXT R0.33c-15 alias effective metadata and representation requirements; assignability integration later. Model gate NOT GO, independent review pending (D/H delta), no new Windows/vendor/wire/performance/fuzz/allocation-sweep claim; no main/CDR/Actions/Windows package changes.

## Latest checkpoint R0.33c-15
R0.33c-15: TypeUsage::resolve_alias_usage and AliasUsageResolution provide bounded same-arena alias/base lookup, opt-in conservative declaration-mask intersection and separate known/implemented availability. Source metadata, base topic query and strict direct topic policy unchanged; no normative transitive member/codec/QoS claim. Three source files changed, 88/88 parent manifest matched, final 88 entries docs/reviews/R0_33c_15_SOURCE_GIT_BLOBS.txt (df657abe4509c1c519b9a0dc3902cd74834e3e35). GCC Release and Clang ASan/UBSan/LSan targeted 18/18 each (9 rebuilt executable tests, 1 unchanged module_defaults_test, 8 contracts); 39/57 not rerun. Last full R0.33c-13 2d9635ec0d882ee569e83b89b96a6061440e9de1 56/56 each. See docs/reviews/R0_33c_15_ALIAS_USAGE.md. NEXT R0.33c-16 consolidate intended model gate, fix confirmed required model gaps, full stage regression and justified DynamicType/Builder entry. Model NOT GO, independent review pending F/H delta; no fresh fuzz, Windows/vendor/wire/performance or main/CDR/Actions changes.

## Latest checkpoint R0.33c-16
R0.33c-16: fixed reproduced P1 RelatedKeyView alias-base inheritance exception (GCC exit134 before fix); bounded shared alias resolution retains actual owner. Two source files changed, all 88 parent source/build blobs matched, final manifest docs/reviews/R0_33c_16_SOURCE_GIT_BLOBS.txt (ebcf649005bf630138493a2049ed28ee76f50745). Full incremental builds and fresh complete regression GCC14.2 Release + Clang17 ASan/UBSan/LSan 57/57 each (49 executables+8 contracts), existing 141 ordinary allocation-failure positions each. Last full regression now R0.33c-16. Internal entry CONDITIONAL GO only for read-only dynamic binding foundation over validated descriptor subset, not model conformance or independent-review approval. Remaining profile/runtime/wire/frontend limitations and packet ledger in docs/reviews/R0_33c_16_MODEL_ENTRY_GATE.md. NEXT R0.34a: normative binding descriptor/lifetime audit and minimal read-only DynamicType foundation, separate builder transaction/import later; fix new model blockers before expansion. Independent review pending; no fresh fuzz/Windows/vendor/wire/performance, no main/CDR/Actions/Windows package changes.

## R0.33c-16 Gemini review delivery
R0.33c-16 review delivery: owner clarified major functional module granularity; entire Standard Type Model is one Gemini review, seven internal modules are categories only, split only on actual limits. Frozen review source 6b7d978f6244b5e3d6eef97ce2a48c6bbd383ac4, 88 exact files; integrated plain-text request/source/evidence and verified ZIP delivered in chat. Review pending; no submission or approval. Existing 57/57 each full regression, 141 ordinary allocation positions each rerun for packaging. Source unchanged. See docs/reviews/R0_33c_16_GEMINI_DELIVERY.md. Next evaluate returned findings, fix confirmed blockers and retest; then R0.34a.

## Latest checkpoint R0.33c-17
R0.33c-17: Gemini R0.33c-16 PARTIAL review received (18/88 inspected, 70 omitted, no independent test execution). Disposition all 14 findings in docs/reviews/R0_33c_17_GEMINI_DISPOSITION.md. Fixed module-reopen mask asymmetry (baseline abort134), reserved discriminator case consistency, added effective related-key must-understand query and alias-keyword regression. Retained normative union inheritance, last-base-member ID+1, alias keyword, octet holder; IDL inherited names already checked in SourceNames; strict DDS topic profile retained. 8 changed files, final 88 manifest docs/reviews/R0_33c_17_SOURCE_GIT_BLOBS.txt (c28e8870f437376c32ec4e5a6287d1f227d8737b). GCC/Clang full incremental build and CTest 57/57 each, 141 existing allocation positions each. Last full regression R0.33c-17. Overall model PENDING; open semantic/robustness/build/consumer issues tracked, follow-up Gemini coverage 70 omitted files plus changed paths and disposition; Claude deferred not waived. No independent full approval, no main/CDR/Actions/Windows changes. NEXT remaining model review and confirmed issue remediation, then R0.34a under established conditional binding scope.

## Latest checkpoint R0.33c-18
R0.33c-18: second c-16 report claims all 35 production headers static-reviewed, not CMake/test execution. Disposition F01-F09 in docs/reviews/R0_33c_18_GEMINI_STATIC_DISPOSITION.md. Reproduced F01 null-catalog unbound attachment bypass and F04 NaN redefinition failure (GCC baseline 0/2); fixed both, F02 c-17 fix verified with zero-mask edge tests. Float equality local policy preserves NaN payload/sign and treats signed zeros equal. Strict source recursive Map profile retained; F03 and remaining budget/lifetime/contract improvements open. Five changed files, 88-entry manifest docs/reviews/R0_33c_18_SOURCE_GIT_BLOBS.txt (4c2011d0e735ecdbff5f5c950051a13ceaeb4afe). GCC/Clang selected 13/13 each (5 rebuilt executable tests+8 contracts), 44/57 not rerun; last full R0.33c-17 178508cd9f72bd87dec79ed553fb653b0cfba3f2 57/57 each. No independent approval of deltas or independent review of 50 test files. NEXT R0.33c-19 remaining verified robustness/contract defects, full stage gate thereafter; model PENDING. No main/CDR/Actions/Windows changes.

## Latest checkpoint R0.33c-19
R0.33c-19: F07 bounded repeated incomplete roots and scoped usage scan work; F06 borrowed token callback boundary; F09 partial allocation-free source lookup and checked struct witnesses. Eight changed files, final 88/88 verified, docs/reviews/R0_33c_19_SOURCE_GIT_BLOBS.txt (594562bcd5bc13b9a5097f89a2f620a1aba1a2db). Baseline focused 0/2, GCC and Clang sanitizer selected 27/27 each (19 executables+8 contracts), 30/57 not rerun. Last full c-17 57/57 each. See docs/reviews/R0_33c_19_BOUNDED_SOURCE_WORK.md. NEXT R0.33c-20 build/header/test boundary checks and remaining verified contract issues. Model gate pending, no new independent approval, Windows/vendor/wire/performance/fuzz, main/CDR/Actions changes.

## Latest checkpoint R0.33c-20
R0.33c-20: R33C16-13 build hardening, F08 noncopyable builders, F09 direct algorithm include. Seven source/build changes; all 88 manifest docs/reviews/R0_33c_20_SOURCE_GIT_BLOBS.txt (3888b74ae96de9da6665e21e8a13bb412b59560e). GCC14.2 Release + Clang17 sanitizer full 133/133 build steps incl. 35 standalone headers each, 57/57 CTest each, 141 ordinary allocation sites each. Separate foundation GCC 9 header checks and 7/7 CTest; 3 disposable negative dependency probes rejected. Last full regression c-20. See docs/reviews/R0_33c_20_BUILD_CONTRACTS.md. NEXT R0.33c-21 remaining confirmed semantic/contract and union scaling issues, then model gate. No independent delta approval or full model GO; no native Windows/vendor/wire/performance/fresh fuzz or main/CDR/Actions changes.

## Latest checkpoint R0.34-Design
R0.34-Design: owner requested top-down interface-first development and faster major-module batches. Added design/interfaces with 13 draft headers (461 lines), standalone CMake and compile-only usage. 15 exact design source/build blobs design/interfaces/SOURCE_GIT_BLOBS.txt (14d2fe9c021d415b8a6eb4dd3adf1d472010ba56); production 88/88 baseline hashes unchanged, last full runtime regression c-20 57/57 each. GCC14.2/Clang17 clean design builds 14/14 each (13 headers+example); forbidden StaticCodec->DynamicData probe rejected. Declaration-only, no runtime implementation/ABI/standard mapping approval. See design/interfaces/README.ko.md. NEXT actual R0.34 TypeRef/read-only DynamicType/Member and builder/import/freeze batch over existing arena; promote only implemented API, impact tests and commit. Model review pending; retain and fix confirmed blockers, defer nonblocking P2/P3. No main/CDR/Actions/Windows changes.

## Latest checkpoint R0.34-Design-r1
R0.34-Design-r1: owner supplied Dot naming/boundary review. Applied draft-only ModelAccess/opaque ModelDocument and Buffer separation, SerializationPlan/TypeFrontend/TextDataCodec renames, TextSource diagnostic sharing, TypeRegistration/TypeLookupStore/KeyHash split, explicit wire validation contract. 19 draft headers; 21 source/build blobs, design/interfaces/SOURCE_GIT_BLOBS.txt (fc3e4bc1a58ace04606792440f44d53470a438e6); GCC/Clang 20/20 compile-only each, illegal TextDataCodec->TypeFrontend probe rejected. Production model unchanged, last full c-20 57/57 each. Naming-only production cleanup deferred, public/install boundary pending. See docs/reviews/R0_34_DESIGN_DOT_DISPOSITION.md. Actual dynamic binding candidate still uncommitted, recover/test/commit next; prior selected 7/7 and 26 import allocation positions each are historical. Dot review is targeted design feedback, not full normative API/architecture approval. No main/CDR/Actions/Windows changes.

## Latest R0.34-ReadOnly
R0.34-ReadOnly: consolidated Gemini+Claude CONDITIONAL GO architecture reviews and Dot r1. Implemented production model_ref TypeRef and dynamic_type TypeView/MemberView, named kind codes, ScopedDeclarationModel owning metadata_ref/type_ref with lifetime/provenance tests. Raw graph builder candidate NOT promoted. Nine source/build changes, 93-entry manifest docs/reviews/R0_34_READONLY_SOURCE_GIT_BLOBS.txt (12fafeacd1f950eeda0f63afbb34d64c4d7ab43d); 38 baseline production/build hashes and all nine new/changed hashes verified locally, unchanged tests not all rehashed/rerun. GCC/Clang targeted 8/8 build tasks and 6/6 CTest each, last full c-20 only. See docs/reviews/R0_34_ARCHITECTURE_REVIEW_DISPOSITION.md. Gates supersede conflicting drafts; next Builder/Factory and metadata-preserving import batch plus standard operation mapping, then DynamicData. No full standard/independent/ABI approval; no Windows/vendor/performance/wire/Actions/main/CDR changes.

## Latest checkpoint R0.34-BuilderCore
R0.34-BuilderCore: implemented internal TypeGraphDraft/TypeBuilderCore/TypeBuilderFactoryCore: owner-bound staged graph, root reachable freeze, transactional import with exact snapshot dedup, all five resolved sidecars including cross-arena annotation parameters, append/undo and native repair, nine native factory operations. Native core only, not final OMG API. Nine source/build changes; 97-entry manifest docs/reviews/R0_34_BUILDER_SOURCE_GIT_BLOBS.txt (d7b306abc23b7977f6070057da8a35ab316dc3d8), parent tested closure 52 exact files; all delta hashes matched. GCC/Clang selected 18/18 each, new ordinary allocation sites 10+45 and existing model 103 each. Full regression not rerun, last c-20. See docs/reviews/R0_34_BUILDER_CORE.md. NEXT native metadata editing/apply_annotation, incomplete-builder descriptor/member queries, deep equality and exact Annex C/PSM mapping and factory contracts; then DynamicData. No independent approval, Windows/vendor/wire/benchmark/Actions or main/CDR changes. Owner authorizes selective read-only main reference if useful; not needed for this batch.

## Latest checkpoint R0.34-BuilderMetadata
R0.34-BuilderMetadata: native custom type/member annotations, transactional parameter import and reachable application remap, explicit member default editing/override, owning incomplete-draft descriptor and local kind/name/count. Reuse existing semantic validators, stable sites, old snapshots. Seven source/build changes; 98-entry manifest docs/reviews/R0_34_BUILDER_METADATA_SOURCE_GIT_BLOBS.txt (c50f47ebf83953794359b3b1a69878c577d27491); tested 51-file closure exact e11b295462c0cea2993e37658c59834232e4cb64. GCC/Clang selected 13/13 each, ordinary allocation sweep 10+45+14+1=70 each. Last full c-20, not rerun. See docs/reviews/R0_34_BUILDER_METADATA.md. NEXT semantic equality, builtin lowering, remaining descriptor/member and standard facade/factory mappings; no full DynamicType module completion, independent/PSM/ABI approval. No main/CDR/Actions/Windows/vendor/wire/benchmark changes.

## Latest checkpoint R0.34-EqualityBuiltin
R0.34-EqualityBuiltin: bounded recursive resolved-type/member comparison over one model and all five reachable sidecars; native builtin aggregate/struct/collection/union edit paths share source lowering. Internal exact-retained comparison NOT normative public equals. 10 source/build changes, 101-entry docs/reviews/R0_34_EQUALITY_BUILTIN_SOURCE_GIT_BLOBS.txt (703cd0937f06baff7e382dcda787e41a071290fc), final tested closure 50 exact files (6961490ccd615143378a2b5a76c3955eca4b9caa). GCC/Clang each 19/19 build tasks and 12/12 selected CTest. Last full c-20, not rerun. See docs/reviews/R0_34_EQUALITY_BUILTIN.md. NEXT coherent remaining descriptor/member query/update and exact public standard operation/equals/factory mapping batch, remaining builtin/catalog semantics; module gate then DynamicData. No complete standard/independent/ABI approval; no main/CDR/Actions/Windows/vendor/wire/benchmark changes.

## R0.34-MemberQueries
R0.34-MemberQueries: native incomplete-draft local member lookup (index/name/aggregate ID), Enum/Bitmask append and protected undo, scalar bound editing and immutable descriptor bound read. Five changed/new source/build files; 102-entry manifest docs/reviews/R0_34_MEMBER_QUERIES_SOURCE_GIT_BLOBS.txt (01efee6fa2bbf869eaad54db04fd1b5146b66879). Parent ZIP 101+21 entries and both manifest blobs matched; all 102 updated source entries verified locally, five remote delta blobs matched. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan dynamic_type module 8/8 CTest each (7 executables + dependency contract); all three module standalone headers built. Last complete repository regression c-20 57/57 each remains historical. See docs/reviews/R0_34_MEMBER_QUERIES.md. This is an internal implementation checkpoint, not DynamicType completion. NEXT effective inherited/alias draft queries and live member handles, annotation/catalog/text/metadata edit/read semantics, exact public PSM and equals/factory mapping, module/full regression and bounded independent review; then DynamicData. No Actions, paid resources, external review, Windows package, main or dds-cdr changes.

## R0.34-EffectiveMembers
R0.34-EffectiveMembers: native effective base-first inherited/Alias member queries over defined incomplete drafts; shared work budget and owner-bound graph references, cycle/wrong-kind rejection. Native DraftMemberHandle observes current declaration fields, with weak graph and epoch, invalidated on builder destruction or successful destructive native replace/undo (conservative all-handle invalidation), stable on ordinary append/flag edits and failed edits. Local identity not normative equals. Four changed source/test entries, 102-entry manifest docs/reviews/R0_34_EFFECTIVE_MEMBERS_SOURCE_GIT_BLOBS.txt (bd8f2c34b0800bb2e7e47d625e7fbcc67608858f); all 102 parent source bytes verified locally, all four delta remote blobs match locally tested bytes. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan dynamic_type 8/8 CTest each. 14 incremental build tasks each for headers/consumers; final 4 tasks each and 8/8 rerun after adding undo allocation-failure sweep (3 positions each, total 73 existing+new positions). Last full repo regression c-20 57/57 each historical. See docs/reviews/R0_34_EFFECTIVE_MEMBERS.md. NEXT annotation descriptor/catalog lookup and native metadata read/edit, exact public facade/equals/factory mapping including live annotation visibility and alias add semantics, module/full regression and bounded independent review; then DynamicData. No complete PSM/independent approval, no Actions/paid resources/external review/Windows package/main/dds-cdr changes.

## R0.34-AnnotationDescriptors
R0.34-AnnotationDescriptors: native owning typed AnnotationDescriptorCore, validated copy-on-write parameter updates, live Builder/member custom annotation queries including inherited/imported/staged values, direct explicit default access, immutable builtin text read. Reuse existing declaration and sidecars, no duplicate published arena. Five changed source/test entries; 102-entry manifest docs/reviews/R0_34_ANNOTATION_DESCRIPTORS_SOURCE_GIT_BLOBS.txt (6b8d97ff39b4d41626164102c2a82361f99b75ad); all 102 parent source bytes verified locally and five uploaded delta blob hashes match tested files. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan each 8/8 dynamic_type and 10/10 selected affected annotations/model_ref/declaration_model tests (18/18 each). Last full repository regression c-20 remains historical. See docs/reviews/R0_34_ANNOTATION_DESCRIPTORS.md. NEXT implement native builtin catalog/remaining metadata editing and exact public descriptor/factory/equals mapping as coherent module; Annex C annotation explicit string map presence and nil type must not be collapsed into native fully resolved values. Standard facade, full module gate and independent review still pending; DynamicData only after required gates. No Actions, paid resources, external reviewer submissions, Windows package, main or dds-cdr changes.

## R0.34-FactoryBuilders
R0.34-FactoryBuilders: native editable builder creation paths for string/wstring (kind), sequence, array, map and bitmask; reuse one TypeGraphDraft and existing TypeArena publication. Existing string/sequence/array/map TypeRef convenience operations delegate to the builder paths. Early kind/dimension/bitmask validation, nil TypeRef rejection, mutable bounds/flags and immutable published snapshots tested. Native exceptions and name/ext parameters are NOT the final Annex C PSM. Two changed source/test entries; all 102 parent bytes verified and two changed remote blob hashes match local tested bytes. Manifest docs/reviews/R0_34_FACTORY_BUILDERS_SOURCE_GIT_BLOBS.txt (8e62a9fe90f9b7091bfde72c2cfbe254b36b3f18). GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan dynamic_type 8/8 CTest each; initial test-only compile failure due to intentionally deleted rvalue spec accessor corrected by retaining TypeRef, final builds 8/8 and 9/9 incremental tasks. Full repository regression remains historical c-20. See docs/reviews/R0_34_FACTORY_BUILDERS.md. NEXT native builtin text/enum/usage metadata editing and built-in catalog (not implemented in this batch), exact descriptor and public PSM including equality and consistency, factory lifecycle/TypeObject/document integration when dependencies permit, full module regression then DynamicData. Independent Gemini/Claude full candidate review only according to latest AGENTS directive; existing review gates remain open. No Actions, paid resources, external reviewer submissions, Windows package, main or dds-cdr changes.

## R0.34-BuiltinCatalog
R0.34-BuiltinCatalog: native name/signature catalog for 28 XTypes/IDL annotations, 22 materializable typed declaration signatures, six recognized but not materialized (value/default/min/max/range/data_representation). No automatic catalog-based application dispatch or normative annotation identity. Native text (unit/verbatim) replacement/clear, enum ignore_literal_names setting and default literal edit with imported snapshot isolation, staged quota/owner checks and publication remapping. Six changed/new source/build/test files, 103-entry manifest docs/reviews/R0_34_BUILTIN_CATALOG_SOURCE_GIT_BLOBS.txt (8dee58e47591f9656124f77e134f971aefb612af); all 102 parent entries verified before editing, all unchanged entries reverified and six uploaded delta blobs match locally tested bytes. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan each 8/8 dynamic_type + 2/2 selected annotations tests (10/10 each). Final full dynamic_type incremental build and header checks successful in both environments; initial GCC shadow warning fixed, two parallel build attempts interrupted by execution time limits and resumed in smaller targets. Last full repository regression c-20 historical. See docs/reviews/R0_34_BUILTIN_CATALOG.md. NEXT complete usage/range/alias metadata edits and annotation applicability/typed dispatch including target-dependent any and bitmask forms, then standard descriptor equality/consistency and public Traditional/Modern PSM/factory mapping; full module gate then DynamicData. Do not infer full conformance from native catalog. Independent full-candidate review per latest AGENTS. No Actions, paid resources, external reviewer submissions, Windows package, main or dds-cdr changes.

## R0.34-UsageRange
R0.34-UsageRange: native editable alias explicit default and numeric range, aggregate member declared range, topic/representation usage; owning live reads and imported override/clear. Topic lowering is transactional, topic takes precedence over later nested flags; clearing topic leaves previously resolved nested flag unchanged. Reuse existing numeric range/default/usage sidecars, alias intersections and build-time validation. Four changed source/test entries; 103-entry manifest docs/reviews/R0_34_USAGE_RANGE_SOURCE_GIT_BLOBS.txt (19325dc6028067f9a86123b491f77f0fc855f9a9); all 103 parent bytes checked before editing and all four remote delta hashes match tested files. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan dynamic_type 8/8 CTest each. New topic allocation-failure sweep 7 positions per compiler; 80 total existing+new positions per compiler. Parallel module rebuild interrupted by execution timeout; remaining targets built separately; final header checks and CTest passed. Last full repository regression c-20 historical. See docs/reviews/R0_34_USAGE_RANGE.md. NEXT target-dependent builtin typed application/dispatch and applicability rules including six previously unmaterialized names; public descriptor explicit-string presence, normative equals/consistency, Traditional/Modern PSM and factory mapping; full module regression then DynamicData. No claim of complete annotation model, runtime range enforcement, full regression or independent review. Independent full-candidate review per latest AGENTS. No Actions, paid resources, external reviewer submission, Windows package, main or dds-cdr changes.

## Development efficiency policy (2026-12-08)
Owner requested Git/OBJ reuse and broader development efficiency. AGENTS.md and docs/development/INCREMENTAL_WORKFLOW.ko.md now define incremental source/build synchronization, dependency-aware test scope, measured header/CPP optimization and checkpoint/review workflow. Source baseline unchanged: R0.34-UsageRange, 54e60df83d8941881530b6b7743b6b865d2f8506, 103/103 local source verified; both retained GCC/Clang dynamic_type Ninja dry-runs report no work to do (10 objects each). Local partial mirror checkpoint c22dd8e1acc94f6781e4dfc4bbeed1a815947d95 is not upstream history. ccache/sccache not found on PATH; no install, new compile or test, Actions or paid resource. Next functional work remains builtin typed application/dispatch, public descriptor/PSM and module gate.

## R0.34-BuiltinApplication
R0.34-BuiltinApplication: explicit native dispatch of resolved builtin names and typed indexed arguments to existing Builder operations; 23 catalog names have dispatch branches for a supported subset of sites, five (id/hashid/value/position/default_nested) explicitly unsupported. Five previously unmaterialized names (default/min/max/range/data_representation) have native value-based application paths, not generic any/bitmask declaration materialization. Unknown names and unsupported edits do not fall back to custom storage in this function; existing custom-only APIs and parser are not automatically wired to this dispatcher. Native local site checks, argument validation, range update preserving opposite bound, topic/representation preservation, enum/bitmask bound checks. Added independent BuiltinApplication.hpp and builtin_application_test.cpp plus CMake inventory. Parent source 103/103 verified; three changed Git blobs match actual tested bytes; new 105-entry source manifest docs/reviews/R0_34_BUILTIN_APPLICATION_SOURCE_GIT_BLOBS.txt (3f5d4f48d7f322f6680f7e803adb8c07f29516b8). GCC Release and Clang Debug ASan/UBSan/LSan dynamic_type 9/9 CTest each (8 executables and dependency check), final no-op dry-run both. Incremental efficiency: retained previous 10 objects per configuration, initial only two new compile tasks and one link, subsequent test edit one compile and one link, no old target recompilation. Last whole repository regression c-20 historical. See docs/reviews/R0_34_BUILTIN_APPLICATION.md. NEXT complete safe identity/value/position edits and scope-aware default_nested and applicability gaps, public descriptor lexical/presence semantics and normative equals/consistency, Traditional/Modern PSM and factory mapping, full module gate then DynamicData. No complete annotation/PSM or independent review claim. No Actions, paid resources, external reviewer submissions, Windows package, main or dds-cdr changes.

## R0.34-BuiltinIdentity
R0.34-BuiltinIdentity: native single resolved member ID/hashid, enum value and bitflag position edits; preserve declaring indices and live handles, sidecar metadata and immutable snapshots. Validate local/base member ID conflicts, configured ID range and reserved union zero; enum holder and duplicate values; bit bound and duplicate positions. Native dispatch now branches for 27/28 registered names over supported sites, NOT complete applicability or standard descriptor API. Module-level default_nested remains explicitly unsupported in root dispatcher; existing ScopeDefaults resolves module defaults separately. Resolved single edits do not recompute implicit subsequent source IDs/values/positions or preserve original lexical annotation presence. Four changed source/test blobs matched locally tested bytes; 105-entry source manifest docs/reviews/R0_34_BUILTIN_IDENTITY_SOURCE_GIT_BLOBS.txt (44d82ca35ea3e6fc147fded739b9e14839cfa5f2). GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan dynamic_type 9/9 CTest each, final no-op dry-run both. Incremental 10 object compile +7 link tasks per compiler (two unaffected objects reused); bounded batches resumed after tool timeout, no clean build. Last full repo regression c-20 historical. See docs/reviews/R0_34_BUILTIN_IDENTITY.md. NEXT public descriptor explicit string presence, lexical conversion/consistency and normative equality, standard Traditional/Modern facade and factory mapping; keep scope-aware frontend/default_nested, bitset position, any/bitmask declaration materialization and full applicability tracked separately. Full module integration/regression gate then DynamicData. Independent review not waived. No Actions, paid resources, external submissions, Windows package, main or dds-cdr changes.

## R0.34-AnnotationString
R0.34-AnnotationString: native lexical staging descriptor retaining nullable declaration reference and exact explicit string map, transactional map edits/copy, explicit omission, integer/Boolean conversion through existing constant validation, tri-state comparison and consistency check. Distinct declarations require future normative type equality; unsupported literal forms return explicit unsupported, not valid/invalid. Not public PSM, not attached lexical round-trip. Three changed/new source/build/test files; 107-entry manifest docs/reviews/R0_34_ANNOTATION_STRING_SOURCE_GIT_BLOBS.txt (f74b4bc36ab498b5a2fb3a7f3493c2e0fd76e175); all 105 parent and 107 candidate hashes matched locally, three remote delta blobs match tested bytes. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan dynamic_type 10/10 CTest each; existing 12 objects reused, only two new compile tasks and one link per compiler, final Ninja no work. Last full repo regression c-20 historical. NEXT complete IDL literal codec including strings/chars/enum/floats, explicit lexical attachment round-trip, normative TypeDescriptor/MemberDescriptor/DynamicType equality/consistency and Traditional/Modern facade/factory, module gate then DynamicData. No complete standard descriptor/equality or independent review claim. No Actions, paid resources, external reviewer submissions, Windows package, main or dds-cdr changes.

## R0.34-AnnotationLiteral
R0.34-AnnotationLiteral: reusable native evaluated literal parser extracted from lexical descriptor; integer/Boolean reuse, Char8/16 and String8/16 decoding with escapes and existing UTF-8/UTF-16 model profile, finite Float32/64 decimal grammar with from_chars, enum simple names and known enclosing qualified names. Reuses existing constant validation for bounds and type constraints; bounded byte/alias/scalar/enum work. Float128 and unresolved enum scope deliberately unsupported; full IDL grammar, literal formatting, lexical attachment persistence and normative public descriptor equality/consistency remain open. Four changed/new source/build/test files, 108-entry manifest docs/reviews/R0_34_ANNOTATION_LITERAL_SOURCE_GIT_BLOBS.txt (2bd710e901851b98946abe0b6a33eddba5795b41), exact local/remote hash match. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan dynamic_type 10/10 CTest each; retained 12 of previous 14 objects, rebuilt two affected objects and added one standalone header object, one link each; final Ninja no work. Last full repo regression c-20 historical. NEXT complete literal formatting and binary128/scoped binding where supported, lexical annotation attachment round-trip, normative TypeDescriptor/MemberDescriptor/DynamicType equality/consistency and Traditional/Modern facade/factory; full module gate then DynamicData. No complete PSM, Windows/vendor/independent review claim, Actions, paid resources, external submissions, Windows package, main or dds-cdr changes.

## R0.34-Binary128Literal
R0.34-Binary128Literal: portable C++17 exact finite decimal -> canonical MSB-first IEEE binary128 bits, integer rational quotient and round-to-nearest ties-to-even, reverse 36-significant-digit decimal formatting with exact expansion/decimal rounding; no long double, compiler-specific 128-bit integer or production third-party dependency. AnnotationLiteral now parses Float128 and formats supported scalar/string/enum/alias values via existing constant validation; preserves value, not original lexical spelling. Work budget, 256-byte binary128 input cap, finite-only grammar and rejected nonzero underflow-to-zero. Independent Linux x86_64 libquadmath oracle (test only) matched 2992 finite nonzero decimal inputs and 1000 finite raw-bit cases in deterministic run, including reverse round-trip; portable boundary/midpoint fixtures included. Four changed/new source/build/test files; 109-entry docs/reviews/R0_34_BINARY128_LITERAL_SOURCE_GIT_BLOBS.txt (ffd3b5f51652180d951823106d7e4ec46149613d), locally calculated actual-byte manifest matches remote candidate. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan dynamic_type 10/10 CTest each; three old affected objects rebuilt, one new header object, 12 old objects reused, one link each, final Ninja no work. Last whole repository regression c-20 historical. See docs/reviews/R0_34_BINARY128_LITERAL.md. NEXT lexical annotation attachment persistence and reconstruction, full scoped enum/IDL lexical audit, normative TypeDescriptor/MemberDescriptor/DynamicType equality/consistency and Traditional/Modern facade/factory; full module gate then DynamicData. No complete public PSM, Windows/vendor/independent/fuzz/performance approval. No Actions, paid resources, external submissions, Windows package, main or dds-cdr changes.

## R0.34-LexicalAttachments
R0.34-LexicalAttachments: immutable optional explicit lexical map on existing AppliedAnnotation sidecar distinguishes unknown provenance, known omission and explicit spelling. Validated token binds declaration, resolved typed values and map; native Builder/attachment application, live and frozen descriptor access, restoration, copy/reapplication preserve lexical provenance. Native typed edits conservatively discard entire lexical map for edited descriptor, preserving original snapshot. Publication remaps declaration into existing root arena; conservative bounded exact parameter-schema comparison rejects changed lexical resolution (enum names/values etc.). Exact native retained comparison includes map presence and strings, NOT normative equals. Eight changed/new source/build/test files; 110-entry docs/reviews/R0_34_LEXICAL_ATTACHMENTS_SOURCE_GIT_BLOBS.txt (298a5bb7d9733eca2b9e60c63136028d3d2c98ce); 109/109 parent, 110/110 candidate hashes verified locally and all eight uploaded source delta blobs match. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan dynamic_type 11/11 plus 14/14 selected reverse-dependent annotations/model_ref/declaration_model (25/25 each, 21 executables and four dependency checks). New lexical draft failure injection 8 positions per compiler; prior draft sweep 80 also passes. Retained build trees, 14 old dynamic objects recompiled, two old literal header objects reused, one new test object, ten links per compiler, final Ninja no work. Additional reverse-dependent 11 compile and 11 link tasks per compiler. Last full repo regression c-20 historical. See docs/reviews/R0_34_LEXICAL_ATTACHMENTS.md. NEXT standard descriptor properties/consistency and normative type/member/annotation equality (including annotation-type model gap), then Traditional/Modern facade/factory and full DynamicType module gate before DynamicData. Scoped source/builtin lexical reconstruction not complete; do not invent provenance for typed-only paths. Independent review and native Windows/vendor gates remain open. No Actions, paid resources, external submissions, Windows package, main or dds-cdr changes.

## R0.34-DescriptorProperties
R0.34-DescriptorProperties: internal Table 50/53 value-property projection from existing TypeView/MemberView with fixed primitive/string names, enum bit_bound excluded from Table 50 bound, implicit primitive links for string and bitmask, existing owning TypeRef for actual types; native member ID/index/type/label/default_label and evaluated default string projection. Local subset validation and tri-state property comparison (distinct type references explicitly require future deep comparator); NOT normative equals/is_consistent or public PSM. No new arena or change to TypeView/Builder. Anonymous collection naming, complete identifier/scope validation, map key policy, union discriminator label domain and sibling/owner checks, enum/bitmask value mapping, unsupported discriminator/bitfield sites, annotation-type model, full deep equality, descriptor-driven factory/add_member and PSM remain open. Three changed/new source/build/test files; 112-entry docs/reviews/R0_34_DESCRIPTOR_PROPERTIES_SOURCE_GIT_BLOBS.txt (c3e8a4bda28695509bc7fd2e63de98000cbbff08); 110/110 parent and candidate manifest locally calculated, three uploaded delta hashes match tested bytes. GCC Release and Clang Debug ASan/UBSan/LSan dynamic_type 12/12 CTest each; 17 existing objects reused, only two new objects and one link per compiler, final Ninja no work. Last full repository regression c-20 historical; preceding LexicalAttachments 25/25 selected per compiler remains prior evidence. See docs/reviews/R0_34_DESCRIPTOR_PROPERTIES.md. NEXT complete descriptor context/default/enumerated mapping and normative recursive comparison, annotation-type integration, descriptor-driven factory/add_member and Traditional/Modern public API then full module integration gate before DynamicData. No independent review/Windows/vendor claim, Actions, paid resources, external submissions, Windows package, main or dds-cdr changes.

## R0.34-DescriptorContext
R0.34-DescriptorContext: read-only contextual validation/planning for insertion of aggregate member descriptors: local and inherited ID/name conflicts, strict V1.3 max+1 automatic ID, effective/local index normalization, inherited-prefix insertion explicitly unsupported, union discriminator label domain and sibling/default conflicts, reserved zero and discriminator name. Map-key assessment matches existing arena-supported integer/string subset. ValidSubset is NOT graph-wide publication success or a public is_consistent/add_member implementation; no mutation. Three changed/new source/build/test files; 114-entry docs/reviews/R0_34_DESCRIPTOR_CONTEXT_SOURCE_GIT_BLOBS.txt (1fbd390b9aafa49a39bf2454a948be9eec7e9473), 112/112 parent and 114 candidate actual source hashes verified, three final uploaded delta blobs match local candidate. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan dynamic_type 13/13 CTest each. Existing 19 objects retained per compiler, initial two new compilations and link, two subsequent test-only compile/link iterations. Initial added inherited-union test used an invalid ancestor default; corrected fixture, both final tests pass. Final Ninja no work. Last full repo regression c-20 historical. See docs/reviews/R0_34_DESCRIPTOR_CONTEXT.md. NEXT implement transactional descriptor-driven construction and member insertion preserving metadata/index semantics (including empty union draft, insertion remap, enum/bitmask and alias behavior), normative recursive equality with annotation-type integration, public Traditional/Modern facade/factory and full module gate before DynamicData. No complete standard comparison/consistency, independent review/Windows/vendor claim, Actions, paid resources, external submissions, Windows package, main or dds-cdr changes.

## R0.34-DescriptorConstructionBinding
R0.34-DescriptorConstructionBinding: actual native descriptor construction and transactional local aggregate member insertion including middle indices and imported/staged metadata remap. Existing graph transaction uses shared descriptor/sidecar state copy, import, shift, publication check and rollback. 109 ordinary allocation failure positions per compiler. Common binding candidate with Traditional pointer-argument and Modern reference-argument call paths over exactly the same TypeBuilderCore/TypeView, factory/create-copy, add_member, build and queries; candidate live member uses stable unique name under supported edit operations and weak builder lifetime. Frozen snapshot unaffected. NOT full standard Traditional/Modern C++ PSM, not installed public ABI. Native status/shared ownership, descriptor properties and same_resolved_type retained; do not claim standard equals/is_consistent, complete flags, lifecycle or mappings. Seven source/build/test changes; docs/reviews/R0_34_DESCRIPTOR_CONSTRUCTION_BINDING_SOURCE_GIT_BLOBS.txt (fe3c49637d0c76c90009705b241f6012afff4d55), 114 parent and 118 candidate actual-byte hashes verified and all seven remote delta blobs match. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan dynamic_type 15/15 CTest each, final Ninja no work. Reused 21 existing objects except 13 affected; two new construction objects and two new binding objects, incremental links; no clean rebuild. Last full repo regression c-20 historical. See docs/reviews/R0_34_DESCRIPTOR_CONSTRUCTION_BINDING.md. NEXT finish normative comparison and consistency with annotation type/provenance, complete enum/bitmask/alias/annotation member semantics, exact standard mapping profiles (Annex C differences, IDL C++ mapping, descriptor value/ref types, return codes and factory lifecycle), public install/export and integration tests, full module/stage gate before DynamicData. Owner requested continuous development through both mappings; this checkpoint is partial completion, not the requested final gate. No Actions, paid resources, external submissions, Windows package, main or dds-cdr changes.

## R0.34-BindingQueriesComparison
R0.34-BindingQueriesComparison: shared internal C++ binding candidate expanded with collection factory methods (string/wstring/sequence/array/map), builder and frozen descriptor projections, member maps and name/ID queries, lexical custom annotation retrieval/application to local aggregate member, and index error handling. Both pointer and reference call paths reuse the same native implementation. New DescriptorComparison provides bounded iterative recursive property projection comparison (EqualSubset/NotEqual/Unavailable), handles recursive graphs and known lexical maps, conservatively leaves incomplete annotations/flags/enumerated/bitset kinds unavailable. NOT normative equals/is_consistent, public PSM or ABI. Five changed/new source/build/test files, 120 actual-byte source manifest docs/reviews/R0_34_BINDING_QUERIES_COMPARISON_SOURCE_GIT_BLOBS.txt (798b1b5b61ea9d9866d064a9af9b2d6eae25f1a2); all five uploaded delta hashes match tested files. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan dynamic_type 16/16 CTest each; final Ninja no work, retained incremental build. Last full repo regression c-20 historical. See docs/reviews/R0_34_BINDING_QUERIES_COMPARISON.md. Owner goal remains full Traditional/Modern mapping, not yet achieved. NEXT complete annotation type model and normative property/annotation comparison/consistency; all member kinds and built-in annotation mapping, exact Annex C/IDL Traditional and Modern types/signatures/status/ownership/lifecycle, public install/export, integration and full stage regression before DynamicData. No Actions, paid resources, external submissions, Windows package, main or dds-cdr changes.

## R0.34-EnumeratedBinding
R0.34-EnumeratedBinding: shared transactional resolved-member insertion now handles EnumLiteral and BitFlag, not only structure/union. Existing imported/staged annotation/text site remap, immutable snapshot and rollback preserved. Candidate Traditional pointer and Modern reference styles expose native add_enum_literal/add_bit_flag and corresponding resolved-value queries. Member descriptor projection supplies enclosing enum/Boolean type, index and absent MemberId; no invented numeric default mapping. Recursive projection detects differing enumerated member names/count, but still Unavailable for distinct otherwise-matching enum/bitmask snapshots because builtin provenance is incomplete. NOT standard enum/bitmask add_member or public PSM. Six source/build/test delta files, 121-entry docs/reviews/R0_34_ENUMERATED_BINDING_SOURCE_GIT_BLOBS.txt (cf83850a997c8ec4b6e88a8b17b78a26b3869320), 120 parent and 121 candidate actual-byte hashes verified, six uploaded delta hashes match. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan dynamic_type 17/17 each; new enum insertion allocation failure sweep 73 positions each; final Ninja no work. Per configuration 19 affected existing objects rebuilt and one new test object, 14 links total; eight existing objects reused, no clean build. Last whole-repo regression c-20 historical. See docs/reviews/R0_34_ENUMERATED_BINDING.md. NEXT ANNOTATION_TYPE representation in one existing semantic model, descriptor-driven enum/bitmask and alias mapping, standard builtin annotation reconstruction, normative equality/consistency, exact Traditional/Modern IDL mapping and public API/lifecycle/export, full module/stage gate before DynamicData. Owner requests continuous development through both mappings; final integration remains incomplete. No Actions, paid resources, external submissions, Windows package, main or dds-cdr changes.

## R0.34-AnnotationTypeView
R0.34-AnnotationTypeView: recovered a narrow exact-hash source closure after runtime reset; prior uncommitted cross-arena draft and build objects unavailable and NOT recovered. Native owning AnnotationTypeView/AnnotationMemberView and same-arena AnnotationTypeBuilder reuse immutable AnnotationDeclaration, with name/index access, explicit/implicit typed defaults, copy, transactional insertion/default edit, preserved snapshots and rejected foreign arena. No MemberId invented, no TypeRef/BindingFacade public integration or multi-root import yet. Three source/build/test deltas match actual tested bytes. Candidate remote-tree-derived manifest docs/reviews/R0_34_ANNOTATION_TYPE_VIEW_SOURCE_GIT_BLOBS.txt (089b9129017c66ff3c5ad7d9aac400567f77e6bb, 123 paths); ONLY 18-file local tested closure verified, not a fully synchronized local tree. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan CMake/Ninja selected annotation_test + annotation_type_view_test 2/2 each, independent new header compile, allocation sweeps 15 insertion and 11 default edits each, target-specific no-op rebuild. Full annotations/dynamic_type module tests and dependency contract NOT rerun. See docs/reviews/R0_34_ANNOTATION_TYPE_VIEW.md. Durable WIP branch checkpoint before updating verified native development branch. NEXT restore full source incrementally (connector-only; direct git DNS unavailable); cross-arena import/publication, standard annotation MemberId semantics and TypeRef/Descriptor/BindingFacade integration, normative equals/is_consistent, exact Traditional/Modern mapping, public export and module/stage gate. Do not claim prior uncommitted test results or full API completion. No Actions, paid resources, external submissions, Windows package, main or dds-cdr changes.

## R0.34-AnnotationArenaImport
R0.34-AnnotationArenaImport: native plain annotation declaration import across data arenas, reusing TypeArenaBuilder/TypeGraph validation and publishing all parameter constant roots into one immutable arena, without synthetic aggregate root. Bounded iterative alias closure import and source arena+node dedup within one operation, preserve enum/alias/string types and defaults, validate before publication and roll back on failure. Same-arena add_member unchanged. No metadata-bearing TypeRef import or cross-operation source identity registry; MemberId, public annotation type representation and normative equals/is_consistent remain unresolved. Exact owner-supplied DDS-XTypes1.3 PDF formal-20-02-04 SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae available from Library; printed p193/PDF209 rendered and visually inspected. Two changed source/test blobs match actual tested bytes, 18-file parent closure verified. Remote-tree-derived manifest docs/reviews/R0_34_ANNOTATION_ARENA_IMPORT_SOURCE_GIT_BLOBS.txt (d4bcd22fca5c2d90a21a749c17e1f83c4285f660, 123 paths), NOT full local source synchronization. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan targeted CTest 2/2 each, new foreign import allocation failure sweep 63 per compiler plus prior 26, independent header compile, two affected objects recompiled and one link each; annotation_test object/executable reused; target-specific Ninja no work. Full module/regression and standard public Traditional/Modern API integration still pending. NEXT restore current TypeGraphDraft/TypeRef/TypeBuilderCore and relevant dependencies; integrate multi-root metadata-preserving publication rather than duplicate general graph engine, annotation member ID storage/remap and public descriptor/TypeRef/BindingFacade semantics, normative equality/consistency and both exact C++ mappings/export/lifecycle. Preserve partial verified builds, WIP checkpoint before advancing branch. No Actions, paid resources, main or dds-cdr changes.

## R0.34-AnnotationMemberId (WIP)
R0.34-AnnotationMemberId WIP: native optional MemberId stored in AnnotationParameter and immutable AnnotationDeclaration, strict 1.3 range and duplicate validation. Builder same/foreign-arena insertion auto max+1, explicit ID, stable identity under index shifts/default edits/copy, lookup by ID. Unknown source/TypeObject ID provenance retained; explicit assign_missing_member_ids policy creates local IDs, never claims reconstruction. Native scoped declaration consistency includes known/absent ID; tested. Patched both TypeGraphDraft declaration remap paths to retain ID and TypeEquality native exact retained comparator to include it; extended lexical attachment integration test, THESE THREE FILES REMAIN UNCOMPILED/UNTESTED on exact current graph source. Candidate 8 source/test deltas, remote-tree manifest docs/reviews/R0_34_ANNOTATION_MEMBER_ID_SOURCE_GIT_BLOBS.txt (dd59c8f6fe9489c83d0e02400975f07c3bcc815f, 123 paths). 40 actual locally hashed files in selected three-test closure match candidate, five of eight delta blobs tested, three remote-only deltas not tested. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan selected annotation_test + annotation_type_view_test 2/2 and scoped_annotation_declarations_test 1/1 each (3/3 per compiler); ordinary allocation failure sweep 19+14+67+13=113 each. Independent Annotation.hpp and AnnotationTypeView.hpp header compiles pass. Retained targeted annotation builds, new scoped-only configs. Full module/regression and graph tests not rerun. WIP branch xtypes-redesign-wip-annotation-type ONLY; xtypes-redesign remains 52081174276a9e2acaae65e645c8d47903032823 until verified integration, not complete. NEXT read WIP HEAD/RESUME and reconcile with stable HEAD; restore exact current graph/related headers and tests from remote source deltas; build/run annotation_lexical_attachment_test and full impacted modules, promote verified candidate without force if parent still matches. Then shared metadata-bearing graph import, annotation DynamicType/TypeRef/Descriptor mapping, normative equality/consistency and exact Traditional/Modern public API/export. No Actions, paid resources, main or dds-cdr changes.

## Latest R0.34-AnnotationMemberId model_ref gate (WIP)
R0.34-AnnotationMemberId WIP — independent model_ref gate verified on exact candidate headers. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan each built 4/4 tasks and passed 2/2 CTest (standalone TypeRef/TypeEquality headers, extended type_ref_test and model_ref dependency contract). Added direct equality regression at type and struct-member sites across independent arenas (same/different/unknown/zero IDs, symmetry and budget exhaustion). This is internal exact retained equality, NOT public normative equals. No production changes in this checkpoint. TypeGraphDraft and annotation_lexical_attachment_test still not built; full affected module regression and stable promotion remain blocked. See docs/reviews/R0_34_ANNOTATION_MEMBER_ID_MODEL_REF_GATE.md. Old ZIP is 21 commits behind, direct Git DNS failure, previous OBJ absent; only selected source closure restored. Next recover exact graph and dependent headers/tests and run integration; do not promote before full gate. No Actions, paid resources, main or dds-cdr changes.
Current candidate source manifest: docs/reviews/R0_34_ANNOTATION_MEMBER_ID_MODEL_REF_SOURCE_GIT_BLOBS.txt.


## Latest R0.34-AnnotationMemberId graph gate (WIP; supersedes earlier recovery notes)
Exact TypeGraphDraft restored and tested: new annotation_member_id_graph_test covers both graph remapping paths, type/member attachments, 17/0/absent IDs, 88 allocation failure positions. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan each 3/3 tasks, 1/1 CTest, independent header compile. Both dependency closures match all 27 source blobs. Added dynamic_type registration, but external targeted CMake/Ninja harness only; full module registration and integration remain untested. See docs/reviews/R0_34_ANNOTATION_MEMBER_ID_GRAPH_GATE.md and docs/reviews/R0_34_ANNOTATION_MEMBER_ID_GRAPH_GATE_TESTED_CLOSURE.txt; candidate manifest docs/reviews/R0_34_ANNOTATION_MEMBER_ID_GRAPH_GATE_SOURCE_GIT_BLOBS.txt. Prior model_ref gate remains valid. NEXT restore exact TypeBuilderCore/TypeView/lexical headers and remaining files, run annotation_lexical_attachment_test and full impacted module gate; do not promote stable yet. Public normative equals/is_consistent and PSM remain incomplete. No production change, Actions, paid resources, main or CDR changes.

## Latest R0.34-AnnotationMemberId lexical gate (WIP; supersedes earlier recovery notes)
R0.34-AnnotationMemberId lexical gate (WIP): restored exact TypeView, TypeBuilderCore, AnnotationStringDescriptor, AnnotationLiteral, Binary128Literal and lexical test. Original lexical test failed GCC compile at two calls to AppliedAnnotation.declaration() (a field, not method); corrected two test expressions only, no production API change. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan each PASS 2/2 targeted CTest (annotation_lexical_attachment_test plus retained graph test); new test 2 build tasks each, existing graph objects reused, Ninja final no-op. Eight lexical allocation failure positions; prior 88 graph positions rerun. Compiler dependency closures equal, 33 source blobs (32 unchanged match parent tree; corrected test blob matches local). External targeted harness only, complete affected modules and full repository gate still outstanding; do not promote stable until required module gates pass. Continue restore exact remaining headers/tests, run affected annotations/model_ref/declaration_model/dynamic_type and integration, then promote and proceed with unified Annotation TypeRef. No Actions, paid resources, main or dds-cdr changes.
See docs/reviews/R0_34_ANNOTATION_MEMBER_ID_LEXICAL_GATE.md and docs/reviews/R0_34_ANNOTATION_MEMBER_ID_LEXICAL_GATE_SOURCE_GIT_BLOBS.txt.

## Latest R0.34-AnnotationMemberId lower-module regression (WIP; 2026-12-08)
Actual repository CMake/Ninja annotations + model_ref + declaration_model: GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan each 71/71 build tasks, 30/30 CTest PASS (17+2+11 including three module contracts), final Ninja no-op. Both dependency closures equal, 69/69 blobs match fb48b0c06603337f573b29f4ceb2353d22425e35. No production/test changes in this documentation checkpoint. Prior lexical/graph targeted gates remain valid. Dynamic_type full gate/integration not yet verified; do not promote stable. Recover exact remaining descriptor/binding/builtin headers and tests (six missing headers, nine missing and three stale tests), then execute actual CMake dynamic_type and integration; see docs/reviews/R0_34_ANNOTATION_MEMBER_ID_LOWER_MODULE_GATE.md and companion TESTED_CLOSURE. Candidate source manifest remains docs/reviews/R0_34_ANNOTATION_MEMBER_ID_LEXICAL_GATE_SOURCE_GIT_BLOBS.txt. No Actions, main or dds-cdr changes.

## R0.34-AnnotationMemberId full integration gate (2026-12-08)
- Tested source commit: cde45caa114229cdf44b71fa24f91dc53fae451b. Exact 124/124 source/build Git blobs, manifest `docs/reviews/R0_34_ANNOTATION_MEMBER_ID_LEXICAL_GATE_SOURCE_GIT_BLOBS.txt` (blob 8698809e3a133ce53a1644a8c0a02488d4ef2623); both full Ninja dependency closures cover all 124 entries including build configuration.
- GCC 14.2 Release and Clang 17 Debug ASan/UBSan/LSan: actual repository CMake all modules, each 114/114 incremental build tasks and 79/79 CTest PASS (69 executable tests + 10 module contracts), 51 independent header checks covered by full build, final Ninja no work, exit 0. No sanitizer diagnostics. Allocation failure test positions agree in both configurations. No Actions or paid resources.
- AnnotationMemberId internal integration gate PASS, eligible for fast-forward promotion of xtypes-redesign from 52081174276a9e2acaae65e645c8d47903032823 to this evidence checkpoint after ref verification. No production/test changes in this evidence commit. Earlier targeted test-only lexical field-access correction is included in tested source. No main or dds-cdr changes.
- NEXT: unify annotation type in common TypeRef/TypeArena semantic model, not a parallel public hierarchy; preserve absent-vs-present IDs, typed default values, metadata provenance and remapping. Original formal/2020-02-04 PDF pp.185,189 (§7.5.2.3.2–4 and Table 51) visually checked. Current separate AnnotationDeclaration/AnnotationTypeView remains internal and does not yet satisfy the common DynamicType annotation interface. Then descriptor/builtin integration, normative equals/is_consistent, Traditional/Modern bindings, lifecycle and final review.
- Full details: `docs/reviews/R0_34_ANNOTATION_MEMBER_ID_FULL_GATE.md`. Native Windows, vendor interoperability, public PSM/ABI and independent final review remain open; do not infer final standard conformance from this gate.

## R0.34 Annotation TypeRef integration candidate (2026-12-08)
- Owner requested continuation through Modern C++ API (stages 2–6). This checkpoint is partial, not completion of stages 2–6. Parent and retained stable HEAD: 664f4510a8510328a01d97d00143ac30fa4c05ea.
- One TypeArena: add AnnotationSpec to TypeSpec; ordered parameters with explicit optional IDs, validated types and typed defaults; common TypeRef/TypeView lookup, draft insertion, import, attachment closure and native comparison. Node-backed AnnotationDeclaration adapter retains actual arena parameter storage; legacy source-only declarations remain. No annotation as ordinary data dependency. Preserve absent IDs; reject new insertion when existing IDs unknown. Scope source integration rejects the new node until source migration.
- Native lexical descriptor TypeRef bridge accepts bare schema snapshots only, rejects metadata-bearing input rather than dropping sidecars; descriptor construction and conservative comparison extended. 22 supported builtin declaration signatures materialize canonical annotation nodes, newly assigned local sequential IDs not recovered wire IDs. Six unresolved signatures and complete lexical applicability/provenance remain.
- Existing binding_candidate pointer/reference call styles exercise annotation construction, add-member, lookup and application. Not the exact standard Traditional or Modern PSM. EqualSubset/Unavailable remain internal results, not normative equals/is_consistent.
- Exact local source 125/125 Git blobs; 18 changes (17 replacements + 1 new test). Full actual CMake all-module regression: GCC 14.2 Release 80/80 PASS, Clang 17 Debug ASan/UBSan/LSan 80/80 PASS; 133 allocation-failure positions each in new annotation insertion test; final Ninja no work, no sanitizer diagnostics. Both dependency closures match the full manifest. Source manifest: docs/reviews/R0_34_ANNOTATION_TYPEREF_WIP_SOURCE_GIT_BLOBS.txt; details docs/reviews/R0_34_ANNOTATION_TYPEREF_WIP.md.
- WIP only; do not promote stable until complete schema/legacy source migration and metadata/provenance gates. Next: source declaration -> canonical TypeRef, safe metadata-bearing schema descriptor/attachment closure across snapshots, remaining builtin cases, normative equality/consistency, exact Traditional and Modern mapping. Windows/vendor/independent acceptance open. No main/CDR/Actions/paid resources changes.

## R0.34 canonical source annotation and schema provenance (2026-12-08)
- Parent WIP 4d4669beda006c662c8ac3a3a52dcc49e3193289; stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. Owner target still stages 2–6 through Modern C++ API, not yet complete.
- Source canonical path: ScopeArenaBuilder::define_annotation_node publishes AnnotationSpec in a caller-reserved node using owner-checked dependency witnesses, constant/default validation and rollback; separate annotation symbol-to-node index preserves the IDL orthogonal name space. ScopedAnnotationDeclarationBuilder::bind_canonical binds node-backed declaration; rejects competing first schemas; later occurrences checked by existing semantic redefinition contract. ScopedDeclarationModel::type_ref(SourceAnnotationRef) retains arena and metadata. Legacy first-binding path for source declarations without a canonical node remains transitional; no claim full frontend migration.
- AnnotationStringDescriptor now owns complete schema TypeRef; restore/copy/compare preserve identity. Schema-aware lexical/typed application imports schema and parameter closure with metadata. Frozen and live draft annotation queries return owning schema references. Distinct metadata snapshots sharing one declaration adapter do not collapse. Lower-layer resolve_application rejects a metadata-bearing schema to prevent silent loss; use resolve_with_schema + core import. No metadata-to-itself ownership cycle introduced.
- 11 changed files (8 headers, 3 tests), exact 125/125 candidate source/build blobs and both dependency closures. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan: affected scope_binding/declaration_model 17/17 each; then incremental all-module 46/46 build tasks and 80/80 CTest each, no sanitizer diagnostics, final Ninja no work. New allocation-failure sweeps: 13 canonical source definition positions, 34 schema-aware application positions, both compilers. Existing annotation member insertion 133 positions retained. Manifest docs/reviews/R0_34_SOURCE_SCHEMA_PROVENANCE_WIP_SOURCE_GIT_BLOBS.txt; report docs/reviews/R0_34_SOURCE_SCHEMA_PROVENANCE_WIP.md.
- Normative local XTypes 1.3 pp54 Figure 19 and p90 Tables 22/23 visually inspected; IDL4.2 formal/22-06-02 §§8.3.1.5,8.3.3.1–4 text inspected, XTypes §7.3.1.2.1.15 p87 inspected as text. Remaining six builtin signatures use context-dependent any or DataRepresentationMask, not ordinary user-defined annotation parameter domains. Do not invent a generic ANY data kind or silently substitute integer for bitmask. Next: complete legacy source migration policy and builtin-special projection/descriptor consistency, then normative equals/is_consistent and exact Traditional/Modern PSM. Native Windows, vendor interoperability, independent review open. WIP only; no main/CDR/Actions/paid resources changes.

## R0.34 contextual builtin argument resolution (2026-12-08)
- WIP parent 2b7bb53ffb10b66d89fe24556d74a567a5efe44e, stable unchanged. Native evaluated lexical adapter resolves all 6 special signature forms (@value, @default, @min, @max, @range, @data_representation) and ordinary catalog arguments before using existing typed lowering. TypeGraphDraft/TypeBuilderCore::annotation_constant_type obtains actual alias/member dependency snapshot, not containing root. Typed defaults/ranges now reject incompatible constants before staging. Numeric ranges restricted to existing numeric profile; final whole-draft cross-range/metadata consistency remains build gate. No new ANY data kind or fabricated integer schema for bitmask.
- Native mask argument is fully evaluated unsigned 32-bit mask or single defined flag, preserves future bits, rejects expressions and overflow; IDL source expression evaluation remains frontend work. @range min/max, @data_representation allowed_kinds, required arguments, target domain, bounds and budget validated. Ordinary catalog argument parsing uses same AnnotationLiteral, IDL42 omissions. Catalog still materializes 22 concrete declaration signatures; 6 contextual forms not standard DynamicType schemas. No standard AnnotationDescriptor get_annotation/equals/is_consistent or Traditional/Modern PSM completion claimed.
- Exact 125 source/build blobs, 6 replacements (5 headers, 1 test); GCC focus 2/2, then GCC Release 43/43 incremental tasks and 80/80 CTest; Clang Debug ASan/UBSan/LSan 47/47 tasks and 80/80, both no-op final Ninja, no diagnostics. Both source closures 125/125. Manifest docs/reviews/R0_34_BUILTIN_CONTEXT_WIP_SOURCE_GIT_BLOBS.txt; report docs/reviews/R0_34_BUILTIN_CONTEXT_WIP.md.
- Next: enforce canonical source declaration publication and migrate old standalone paths; complete builtin applied-annotation provenance and schema/property projection, normative comparisons, exact Traditional/Modern mapping. WIP only. No main, dds-cdr, Actions, paid resources or external publication.

## R0.34 canonical source annotation publication (2026-12-08)
- WIP parent 24b9485275b339b346d7145d220e1cb54ffa1262, stable unchanged. First source annotation binding now requires an existing canonical AnnotationSpec node; legacy standalone declarations cannot be retained as a resolved source catalog. Temporary equivalent declarations remain legal for checking subsequent source definition occurrences. Lexical symbol-only ScopeArena snapshots remain legal for scope inspection but cannot publish a resolved source catalog. ScopedDeclarationModel::annotation_site(SourceAnnotationRef, kind, index) resolves owning canonical node, verifies provenance and validates member/site. All published source annotation catalog fixtures migrated, including module applications, ID presence, redefinition and NaN/signed-zero tests.
- 5 modified files (2 headers and 3 tests); 125/125 exact source and both dependency closures. GCC targeted 3/3, remaining 7/7 incremental tasks, full 80/80. Clang Debug ASan/UBSan/LSan 13/13 incremental tasks and 80/80 full CTest; no sanitizer diagnostics, final no-op Ninja. Allocation sweeps: first 7, repeat 4, bind_first 3, bind_repeat 2, catalog_freeze 3, module_new 5, module_existing 4, module_freeze 6, composition 4, canonical source definition 13, identical both compilers. Manifest docs/reviews/R0_34_CANONICAL_SOURCE_PUBLICATION_WIP_SOURCE_GIT_BLOBS.txt; report docs/reviews/R0_34_CANONICAL_SOURCE_PUBLICATION_WIP.md.
- Source publication migration gate validated; stage 2 overall remains open because standalone native annotation editor and legacy custom graph application publication still accept non-node-backed schemas. Stage 3 native builtin contextual argument resolution committed in parent; complete builtin descriptor/provenance projection open. Next: canonicalize graph legacy declaration imports and retire/bridge standalone editor without losing test coverage, then complete builtin descriptor projection and normative equals/is_consistent, exact Traditional/Modern PSM. No claim completion of stages 2–6; WIP only. No main/CDR/Actions/paid resources/external review.

## R0.34 canonical annotation graph and editor (2026-12-08)
- WIP parent 6664f5c9935ce6ef9ab84f6592aa085e475af36a; stable unchanged. TypeGraphDraft publishes legacy direct/imported annotation inputs as canonical AnnotationSpec nodes, preserving parameter dependency closure, typed defaults, optional IDs, metadata context and lexical provenance. Repeated same declaration/context reuses its schema. Pending applications retain mandatory schema node; frozen declarations are node-backed. Live legacy queries build owning canonical schema handles. Native TypeEquality compares legacy/canonical storage representations when schema-local sidecars are empty; not normative equals.
- Common TypeBuilderCore/TypeGraphDraft now provide transactional annotation default mutation and explicit missing-ID assignment (after maximum known ID); removed redundant internal AnnotationTypeView.hpp and standalone builder, migrated full editor tests to TypeView/TypeBuilderCore with owning TypeRef imports. Dynamic-type test ownership reflects actual dependencies. Legacy raw declarations remain transitional import/comparison inputs, not a public parallel editor. Cold query cost and specific legacy metadata-import allocation sweep not separately measured.
- 9 replacements + 1 deletion; 124/124 source/build blobs and both active Ninja dependency closures match; 120 live objects each (70 test executables, 50 standalone headers). GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan all 80/80 CTest, final no-op Ninja, no sanitizer diagnostics. Canonical editor allocation failure sweeps insertion 64, default 55, foreign import 92, missing ID 43 (254 total per compiler). Graph import 10/build 45/apply 19/edit 1/undo 3/topic 7, lexical apply 13, descriptor insertion 122, enum insertion 90, annotation insertion 133, schema-aware apply 33. Manifest docs/reviews/R0_34_CANONICAL_GRAPH_EDITOR_WIP_SOURCE_GIT_BLOBS.txt, report docs/reviews/R0_34_CANONICAL_GRAPH_EDITOR_WIP.md.
- Native stage-2 source/graph/editor consolidation verified. Full standard Descriptor projection and normative equals/is_consistent remain open; native contextual builtin argument handling alone does not provide standard annotation schema/query or all applied occurrence provenance. Next stage 3: retain builtin explicit occurrence/lexical provenance with transactional semantics and canonical schema/query projection; then exact comparisons and Traditional/Modern C++ PSM. No claim completion of stages 3–6; WIP only. No main/CDR/Actions/paid resources/external review.

## R0.34 builtin occurrence retention and C++ mapping candidates (2026-12-08)
- Parent WIP 8582940db2f559b071fb5028edc881c16535eaa5; stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. Owner explicitly requests completion through stage 6 Modern C++; this coherent batch advances stages 3–6 but does not meet the complete gate.
- Native builtin occurrence metadata preserves explicit evaluated lexical maps (typed input uses canonical formatting, unavailable literal map stays unknown), per-site order, graph import/remap and insertion shifts. Transaction includes semantic lowering plus occurrence publication; failed allocation or metadata quota rolls back. Native retained equality now includes occurrence records. Existing direct resolved-source flag/text setters do not invent original annotations. Standard projection is partial: ordinary 22 catalog signatures reconstructed on query, six contextual signatures counted/retained but descriptor query returns Unsupported; cross-category ordering and complete source provenance not recovered.
- BindingFacade candidate adds common apply/get_annotation/count, validates builtin schema identity, Member/Type VerbatimText descriptor projection (Annex C placement/text, language retained internally), conservative descriptor/member comparison and consistency checks. BindingMapping.hpp adds DDS 1.4 ReturnCode mapping and Modern candidate RAII reference/value/exception adapters, factory/build/member queries/maps/annotation operations, value descriptor flags. No final public PSM names, ABI, factory lifecycle or normative equals/is_consistent claim. Member projection comparison excludes unrelated siblings and therefore is not normative DynamicTypeMember::equals (which also requires same type).
- 10 replacements + 3 additions, exact 127/127 source/build blobs, 123 active objects per compiler (72 executables + 51 standalone headers). GCC14.2 Release 70/70 final incremental tasks, Clang17 Debug ASan/UBSan/LSan 75/75 tasks including reconfigure; full CTest 82/82 each, new transactional builtin occurrence allocation sweep 82 positions each, no sanitizer diagnostics, final Ninja no work, dependency closures exact. Manifest docs/reviews/R0_34_BUILTIN_BINDING_MAPPING_WIP_SOURCE_GIT_BLOBS.txt; report docs/reviews/R0_34_BUILTIN_BINDING_MAPPING_WIP.md.
- Next gate: finish contextual builtin schema and complete annotation coverage, normative type/member/descriptor equality and consistency, exact Traditional/Modern declaration and operation coverage. Official DDS-PSM-Cxx 1.0 PDF formal/13-11-01 text consulted; normative headers ptc/12-10-03 and api docs ptc/12-10-04 inaccessible in this environment, so exact public mapping cannot be certified. Do not treat inaccessible archive as the only remaining implementation issue. Continue until owner target stage 6 actual completion, then stage 7/8 separately. Native Windows/vendor/independent review remain open. No main/CDR/Actions/paid resources/external publication.

## R0.34 checked equality and representation mask (2026-12-08)
- Parent WIP 49c0c6909d93e9b06711d20941ef67e7b688968d; stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. Owner completion target through stage 6 remains open.
- DescriptorComparison distinguishes EqualityDecision Equal/NotEqual/Unavailable from projection EqualSubset. Owner-aware member equality, type and descriptor/annotation equality and budget/cycle checks, status and exception adapters on common Traditional/Modern candidates, strong descriptor copy and validation of flag options. Missing member ID/name/index maps to BadParameter without changing outputs; unresolved member-ID map not silently truncated. Independent incomplete provenance, anonymous collections and most enum/bitmask/bitset comparisons remain unavailable. Owner deep-type comparison is a candidate interpretation of same-type rule, not final all-kind normative proof.
- Concrete builtin schema count 23/28: data_representation uses actual 32-bit DataRepresentationMask with XCDR1=0, XML=1, XCDR2=2. Only exact reserved signature admits mask constants, not general user annotation bitmask domain. Evaluated numeric/single-flag literals and full uint32 bits, explicit occurrence map retained, query and reapply supported. Omitted required attributes in XTypes descriptor application use implicit type default without inventing explicit args; native IDL4.2 lexical adapter remains strict. Present empty mask uses zero as an explicit implementation interpretation because XTypes1.3 Table9 omits bitmask; absent annotation remains all bits allowed. Five contextual any signatures still not projected as standard schemas.
- 17 replacements (13 headers, 4 tests); 127/127 exact source/build blobs, 123 active dependency-valid objects each (72 executables and 51 header checks). GCC14.2 Release 146/146 incremental tasks, Clang17 Debug ASan/UBSan/LSan initial 49 tasks then deliberately interrupted for parallelism and completed remaining 101/101 tasks, both full CTest 82/82, allocation sweeps builtin occurrence 82 and descriptor copy 1 each; final Ninja no work, no sanitizer diagnostics. Manifest docs/reviews/R0_34_EQUALITY_REPRESENTATION_WIP_SOURCE_GIT_BLOBS.txt; detailed evidence docs/reviews/R0_34_EQUALITY_REPRESENTATION_WIP.md.
- Next: complete contextual any schema/projection and source/cross-category annotation provenance, remaining full descriptor equality/consistency context and public PSM declaration coverage. Exact ISO C++ normative header archive remains unavailable; no final standard API compliance claim. Stages 1–2 native gates verified; 3–6 partial. Stage 7/8 not entered. No main/CDR/Actions/paid resources/external review.

## R0.34 contextual builtin descriptors and member-kind consistency (2026-12-08)
- Parent WIP ded10b221fee3b3fc9ffadfe2ac3752632a1fcbe; stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. Owner completion target through stage 6 remains open.
- Native contextual projections for value/default/min/max/range use the actual constant domain, no invented ANY kind. 23 concrete signatures plus 5 contextual native query/reapply forms, not 28 normative generic signatures. Context marker retained on descriptor copy, checked normative equality stays unavailable. Native enum literal index operation distinct from standard MemberId. Typed provenance, source/cross-category occurrence order and generic any declaration projection remain open.
- Checked equality detects resolved enum values/bound/extensibility/default and bitmask position/extensibility differences without claiming independent equal when provenance incomplete. Descriptor validation rejects annotation schemas as ordinary data dependencies and nonempty aggregate/collection literals, checks primitive implicit defaults and exact enum/bitmask member contexts. Candidate API excludes bitset fields from standard member surface per Table51; native field view retained. Memberless add_member maps Precondition; alias and generic enum/bitmask standard add_member still open. Modern candidate member consistency and native enumerated methods added.
- 13 replacements (8 headers, 5 tests), exact 127/127 source/build blobs and active dependencies, 123 valid objects per compiler. GCC14.2 Release 67/67 final tasks, Clang17 Debug ASan/UBSan/LSan first 28/77 tasks then deliberate parallelism restart, 49/49 remaining. Full CTest 82/82 each, contextual query allocation sweep 52 and reapply 104, existing builtin occurrence 82 each; final Ninja no work, no sanitizer diagnostics. Manifest docs/reviews/R0_34_CONTEXTUAL_DESCRIPTOR_WIP_SOURCE_GIT_BLOBS.txt; report docs/reviews/R0_34_CONTEXTUAL_DESCRIPTOR_WIP.md.
- Stages 1–2 native complete; stages 3–6 partial. Full standard annotation projection/provenance, all-kind equality and normative is_consistent, exact public mapping and operation coverage remain. Modern normative headers still unavailable from prior audit, not the sole blocker. No stage 7/8 entry, stable promotion, main/CDR/Actions/paid resources or external review.

## R0.34 descriptor member construction and transitional lookup (2026-12-08)
- Parent WIP d577311119c56ec4e59282236f7087be9990fff7, stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. Owner target actual completion through stage 6; this is partial advancement of stage 5/6, not full closure.
- Descriptor add_member resolves Alias in the same TypeGraphDraft, edits the base and validates the original root transactionally; no separately selectable validation target or second model. Supports tested structure/union/enum/bitmask aliases, source snapshots and sidecars retained. Nonmember base maps Precondition. Native enum/bitmask descriptor insertion uses preceding declaration value/position + 1 (zero at first index), distinct from declaration order, retains existing values and rejects collisions/exhaustion; implementation policy, not proven generic normative mapping. Enum requires existing nonempty same-resolved owner TypeRef; first literal still native explicit insertion; nonempty enumerated default strings unsupported. Alias member annotation mutation not yet forwarded.
- Empty Enum/Union Builder get_descriptor no longer requires publication; share from_spec projection and project only direct descriptor links. Valid complete roots retain common arena snapshot identity. Incomplete linked dependency may still fail; no invented invalid DynamicType. No arbitrary build failure suppression.
- 9 replacements (5 headers/4 tests), 127/127 source/build exact and both active Ninja dependency closures, 123 active valid objects each. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan full CTest 82/82 each on final candidate. Alias insertion allocation recovery 164 and empty union descriptor query recovery 18, both compilers; original tests unchanged in coverage. Final no-op Ninja, no sanitizer diagnostics. Manifest docs/reviews/R0_34_DESCRIPTOR_MEMBER_CONSTRUCTION_WIP_SOURCE_GIT_BLOBS.txt; report docs/reviews/R0_34_DESCRIPTOR_MEMBER_CONSTRUCTION_WIP.md.
- Next coherent batch: alias member annotation apply and complete descriptor-context operation mapping, explicit source/annotation provenance and supported normative equality/consistency; then exact Traditional/Modern declarations and complete supported operations. Modern normative source archive previously unavailable; remaining implementation gaps independent of archive. Stage 7/8 separate. No main/CDR/Actions/paid resources/external submission; stable not promoted.

## R0.34 alias member annotation delegation (2026-12-08)
- Parent WIP f61dcdd0c684a8eed19ee56f325ae27ce242eb0f; stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. Stage 6 completion remains the owner target, not yet achieved.
- Common TypeGraphDraft resolves member annotation sites through alias chains; Type and AliasBase sites stay on original declaration. Builtin semantic edit and occurrence publication and custom schema import/publication validate original alias root transactionally, restoring prior state on failure. TypeBuilderCore member-local setters and builtin target queries use resolved owner. Both candidate C++ conventions support alias struct/union member ID application and native index-addressed enum/bitflag application. Inherited nonlocal member mutation remains unsupported; native index is not a MemberId. Raw native staged setters retain build-time consistency validation.
- 5 replacements (4 headers/1 test), exact 127/127 source/build blobs, both active Ninja closures 127/127 and 123 valid objects each. Focused GCC binding_mapping_test PASS; final incremental GCC and Clang17 Debug ASan/UBSan/LSan each full CTest 82/82, alias builtin allocation recovery 149 and custom 106 positions per compiler, no diagnostics, final no-op Ninja. Manifest docs/reviews/R0_34_ALIAS_MEMBER_ANNOTATION_WIP_SOURCE_GIT_BLOBS.txt; report docs/reviews/R0_34_ALIAS_MEMBER_ANNOTATION_WIP.md.
- Next: unified annotation occurrence order/provenance (including imported legacy unknown order), standard equality/consistency closure and supported operation/PSM signatures; first enum generic construction and inherited member mutation still open. No claim stage 3–6 completion. Stage7/8 separate. No stable promotion, main/CDR/Actions/paid resources or external submission.

## R0.34 annotation occurrence order (2026-12-09; integration UNVERIFIED WIP)
- Parent WIP 7511ea29066edf17eb2f2e1cb3c7b812375fd062, stable stays 664f4510a8510328a01d97d00143ac30fa4c05ea. Stage 6 remains open. Site-local optional ordinal stored in custom/builtin sidecars; new common graph applications record order, preserve through remap and alias/local insertion; legacy unknown stays unknown, custom-before-builtin only fallback for unknown prefix. Candidate Traditional/Modern facade query shares allocation-free bounded merge, same native arena; exact retained equality includes ordinal, normative equality remains separate. No claim standard mandates chronological order.
- Original Library XTypes1.3 PDF materialized SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae; printed pp196,201 rendered and visually inspected; §§7.5.2.6.1, 7.5.2.8.1/.5/.6, 7.5.2.9.5–.7/.10/.11 text. No 1.4 rules used.
- New order helper/test ONLY exact bytes GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan isolated CMake/Ninja CTest 1/1 each, 256 interleavings plus unknown prefix, bounds, duplicates and work budget. Initial GCC optional-copy warning fixed. Graph/storage/facade/equality integration and extended binding_mapping_test **NOT compiled or run**; direct Git DNS failure, prior OBJ/cache not mounted, recovered older ZIP not current closure. Last full 82/82 each remains parent evidence only. Candidate source manifest docs/reviews/R0_34_ANNOTATION_ORDER_WIP_SOURCE_GIT_BLOBS.txt (129 paths, Git blob 0c655976499209dc7889529229818d0b780c0262); report docs/reviews/R0_34_ANNOTATION_ORDER_WIP.md.
- NEXT restore exact manifest source closure (changed blobs only), compile annotations/model_ref/dynamic_type and declaration_model downstream, run mixed order/legacy/alias/rollback allocation sweeps and full stage regression; resolve any compile or behavior failures before stable promotion. Then complete direct source occurrence provenance, normative equals/is_consistent, first generic enum insertion, inherited mutation, exact Traditional/Modern PSM. No main/CDR/Actions/paid resources or independent review.

## R0.34 source annotation order invariant (2026-12-09; lower-module gate verified)
- Parent WIP 8981a4d252c912e992ba0e028fbf85a8df1f4d0c; stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. Stage 3 advanced; full Stage 3–6 closure still open.
- Optional shared site-local ordinal accepted by native custom typed/bare/named/positional/lexical attachment APIs. Legacy omission remains unknown. Both storage classes reject nonincreasing/duplicate ordinals and unknown after known before mutation, reserved max/exhaustion rejected. DeclarationMetadata validates cross-category disjointness using the shared consistency work budget and no additional allocated order index. Existing TypeArena and candidate facade model unchanged. The lexical overload is compiled in its header but actual token integration not exercised in this gate. Source parsers and module-level cross-category application are still open; chronology is native policy, not an extra OMG requirement.
- Exact parent manifest reconstructed from older owner ZIP and changed Git blobs, 129/129 remote entries matched. Seven replacements; local exact candidate 97/129, both active Ninja dependency closures 95/95 and 91 valid objects each. Direct Git DNS unavailable; previous whole-build OBJ absent, retained new GCC/Clang builds, incremental rebuild 64 tasks each after focused tests. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan actual repository CMake/Ninja eight lower modules (foundation, graph, scope, arena, scope_binding, annotations, model_ref, declaration_model): 60/60 CTest each, no sanitizer diagnostics, final Ninja no work. Ordered allocation recovery 2+1+3+5=11 per compiler, previous canonical source definition sweep 13 each. Manifest docs/reviews/R0_34_SOURCE_ORDER_INVARIANT_WIP_SOURCE_GIT_BLOBS.txt (129 entries, Git blob 138987cbf9c2b4bf4210b5c5632409464de247f1); tested closure docs/reviews/R0_34_SOURCE_ORDER_INVARIANT_WIP_TESTED_CLOSURE.txt (95 entries, Git blob fcdd58b52b7273eeb67c9f37c7ad06110e11d36f); report docs/reviews/R0_34_SOURCE_ORDER_INVARIANT_WIP.md.
- NEXT restore exact remaining 32 changed/new dynamic_type headers/tests (2 other dynamic tests already exact), build full dynamic_type module incrementally on retained lower caches. Run previous AnnotationOrder graph/facade/alias/legacy/rollback regressions and the full 83-test gate; fix failures before claiming integration. Then normative equality/consistency, first generic enum insertion, inherited member mutation, exact Traditional/Modern PSM. No stable promotion, main/CDR/Actions/paid resources, external review or Windows/vendor verification.

## R0.34 native graph annotation-order integration (2026-12-09; native gate verified)
- Parent WIP 8d1299dec972152dcf70432e8b44a097b88c1ead; stable unchanged 664f4510a8510328a01d97d00143ac30fa4c05ea. Previous occurrence-order implementation now exercised at the actual native graph/view/builder boundary. This is a validation and regression-test batch, not a new public binding implementation.
- Restored exact TypeGraphDraft.hpp, TypeView.hpp, TypeBuilderCore.hpp and two existing graph test sources from parent Git blobs; reused retained lower module caches. Added annotation_order_graph_test to dynamic_type module registry. Native source mixed known/unknown order and gaps, alias member application (custom then builtin with actual key lowering), root rollback after semantic mutation, imported index shift, frozen snapshot immutability, reimport and exact native equality, independent alias type site, ordinal exhaustion, allocation failure/retry verified. Each compiler recovered 151 custom and 151 builtin allocation positions; existing graph test sweeps 10 import,45 build,22 apply,1 edit,3 undo,7 topic. No new production header changes.
- Final GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan lower repository CMake/Ninja CTest 60/60 each (CMake regenerated after test registration, zero recompilation); separate focused CMake/Ninja harness over exact native graph/view/builder dependency closure 5/5 each (four existing repository executables plus new test, no sanitizer diagnostics). Combined 65 passing tests per compiler across two scopes; NOT a full dynamic_type module run. Graph harness 35 exact repository dependency paths, 5 compiled test OBJ per compiler; union with lower gate 103/103 exact. Candidate manifest docs/reviews/R0_34_ANNOTATION_ORDER_GRAPH_WIP_SOURCE_GIT_BLOBS.txt (130 entries, Git blob d655ce11c94bd008716df13be628445c2cb32e1e); tested closure docs/reviews/R0_34_ANNOTATION_ORDER_GRAPH_WIP_TESTED_CLOSURE.txt (103 entries, Git blob c001ee074359bb23370406a5536264a599922fe9).
- NEXT restore remaining 27 exact dynamic_type files: AnnotationLiteral/Binary128Literal/AnnotationStringDescriptor, BuiltinApplication, DescriptorProperties/Context/Construction/Comparison and BindingFacade/BindingMapping and their tests. Run entire module and all 84 tests (previous 83 + new graph test), especially lexical source path and mixed order facade both conventions. Native graph gate complete for tested cases, Stage 3–6 remain open. No main/stable/CDR/Actions/paid resources/external review or native Windows/vendor verification.

## R0.34 complete WIP integration gate and empty-builder member maps (2026-12-09)
- Parent WIP fdbf27b6ed371382ced305a49a3ff76b8b6c0a91; stable unchanged 664f4510a8510328a01d97d00143ac30fa4c05ea. Owner supplied exact GitHub source ZIP; all 130 source/build blobs verified, remaining 27 restored without overwriting 103 matching files. Retained GCC/Clang CMake/Ninja caches. Parent complete Linux gate 84/84 each, resolving the previous unverified annotation-order graph/facade integration and lexical attachment test scope.
- Reproduced empty enum and non-inheriting empty union builder get_member_count()==0 yet get_all_members and get_all_members_by_name returned BAD_PARAMETER (3) because of attempted publication. Original Library XTypes 1.3 SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae, printed p200 (physical page 216) visually checked, §§7.5.2.9.2/.3 and §7.5.2.9.4. Current member maps are empty before insertion; immutable publication still rejects incomplete types. Shared BindingFacade handles only these known transitional root forms, preserving weak ownership/null checks, output-on-failure and all other publication checks. Regression covers both candidate conventions, prepopulated map replacement, nil outputs, build failure preservation and post-first-member ID/name behavior. No generic first enum insertion claim.
- Final exact candidate GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan full actual CMake/Ninja CTest 84/84 each, no diagnostics; 12 incremental tasks each after the two-file fix; 130/130 exact active source/build paths, 126 valid objects and 74 executable/link records each, final no-op Ninja. Alias builtin/custom allocation recovery 151/108 and graph order custom/builtin 151/151 each compiler. Manifest docs/reviews/R0_34_EMPTY_BUILDER_MEMBER_MAPS_SOURCE_GIT_BLOBS.txt (Git blob bc1bd7de682c27514bfee600f543074d6aac46cd); report docs/reviews/R0_34_EMPTY_BUILDER_MEMBER_MAPS.md.
- NEXT Stage 4–6 remain open: normative equals/is_consistent including incomplete builders and unknown annotation provenance; generic first enum construction; inherited nonlocal member application; exact Traditional/Modern C++ PSM declarations and remaining operations. Stage 3 source adapter/parser/module cross-category provenance remains partial. Full Linux test gate is not full normative or Windows/vendor/independent acceptance. No main/stable/CDR/Actions/paid resources/external submission.

## R0.34 declaration-scoped equality and consistency (2026-12-09)
- Parent WIP 693dd7cbcc4abaa44dc8a719df9cbbe43a4118c2; stable unchanged 664f4510a8510328a01d97d00143ac30fa4c05ea. Reused exact 130/130 local parent source/build paths and existing GCC/Clang CMake/Ninja caches. Original owner Library XTypes1.3 PDF SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae; inspected clauses 7.5.2.4.6/.7, 7.5.2.6.3, 7.5.2.7.4/.7, 7.5.2.8.4 and 7.5.2.9.9; printed pp188,201 visually checked. No 1.4 Beta rules.
- DescriptorComparison no longer treats arena-wide metadata ownership as declaration-local provenance. Inspect relevant type, member, alias-base, collection-element/map-key, discriminator, enum settings, default/range and usage sidecars in compared graph closure; retain conservative Unavailable when relevant unprojected facts exist. Implicit primitive link vs explicit plain primitive with unrelated metadata can compare equal; explicit custom attachment is a definite mismatch. Reuse existing cycle and work-budget engine, no duplicate schema or CDR. General full annotation provenance, contextual schema equality, anonymous collection names, enum/bitmask and other unprojected properties remain open.
- Shared BindingFacade compares known empty enum/non-inheriting empty union builder to any valid frozen type as false (arena publication requires nonempty enum and union). No invalid DynamicType published. Native builder-to-builder extension returns false for different kind/current member count/name, Unsupported for unresolved distinct empty drafts, preserves same-reference identity. Consistency overloads no longer let unsupported construction options mask definite invalid descriptor properties. Unsupported/out-of-resource results preserve output. Both candidate mappings use these same paths. No claim final normative PSM or complete is_consistent.
- Final actual full GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan CTest 84/84 each, 15 incremental build tasks each (GCC focused 4, full 2 before tool timeout, resumed 9; Clang full 15); 130/130 exact active source/build closure, 126 valid OBJ and 74 valid link records each, final Ninja no work; no sanitizer diagnostics. Added regression cases to descriptor_comparison_test and binding_mapping_test, no new executable. Manifest docs/reviews/R0_34_SCOPED_EQUALITY_SOURCE_GIT_BLOBS.txt (Git blob 4a1d018dd676ea2086d400cb9235d6ae8307a6a3); report docs/reviews/R0_34_SCOPED_EQUALITY.md.
- NEXT Stage 4–6 remain open: full annotation-aware normative equality/consistency, first generic enum insertion, inherited nonlocal member annotation application, exact Traditional/Modern PSM. Stage 3 source parser/module chronology also partial. No stable/main/CDR/Actions/paid resources/external review/Windows/vendor approval.

## R0.34 inherited member annotation application (2026-12-09)
- Parent WIP a987bd0ca410d3a598c191cdd54ebf653a4880d2; stable unchanged 664f4510a8510328a01d97d00143ac30fa4c05ea. Original supplied XTypes1.3 SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae, printed pp196,200–201 text checked; p201/physical page217 rendered and visually inspected (§7.5.2.9.6/.7). No 1.4 rule used.
- Shared candidate apply_annotation_to_member and native custom-only entry now resolve inherited aggregate MemberId to actual declaring node via existing base-first graph lookup. A private temporary TypeBuilderCore shares the single graph and invokes the existing contextual/builtin/custom lowering on that declaring node, not an independent semantic model. Validate the original derived or alias root in an outer transaction and rollback on non-Ok or exception, including derived member ID collisions. Local/alias-local path preserved; original frozen bases/snapshots unchanged. Editing the declaring node within the draft also affects its shared references in that draft; this is a native model design, not an assertion that OMG specifies this storage strategy. Inherited path incurs one additional State backup and whole-root validation; performance not measured, invalid transitional derived roots still rejected. No public PSM change or unrelated scope change.
- Tested 3-level structure and union inheritance, alias root, custom and generic application, contextual default, unit, id and mixed order, intermediate owner, invalid/nil target, derived ID collision, reimport and snapshots. Ordinary allocation failure recovery per compiler: struct custom 142/builtin 189, union custom 192/builtin 240 (763 total); existing alias and order sweeps retained. First test-only compile failed due to deleted rvalue accessor use; fixed by owning temporaries, final exact source tests pass.
- Final actual GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan full CMake/Ninja 84/84 each, no diagnostics; 2 focused + 44 remaining incremental tasks per compiler on final candidate, 130/130 exact active source/build closure, 126 valid OBJ and 74 valid link records each, final Ninja no work. Manifest docs/reviews/R0_34_INHERITED_MEMBER_ANNOTATION_SOURCE_GIT_BLOBS.txt (Git blob faa8cce7fabf59b5159304b4fb1ce932b304fb51); report docs/reviews/R0_34_INHERITED_MEMBER_ANNOTATION.md.
- NEXT generic first enum insertion (Table55 and non-nil self type requirement, do not fabricate a frozen incomplete enum), remaining normative equality/consistency including provenance, exact Traditional/Modern PSM. Stage 3 parser/module provenance and Stage 4–6 closure remain open. No main/stable/CDR/Actions/paid resources/external review/native Windows/vendor approval.

## R0.34 restricted first enum descriptor insertion (2026-12-09)
- Parent WIP 6e2814234fe6b88ecf8f821b1738e288e5f710ac; stable unchanged 664f4510a8510328a01d97d00143ac30fa4c05ea. Reused exact 130/130 parent source/build paths and existing GCC/Clang CMake/Ninja caches. Supplied OMG XTypes1.3 formal/2020-02-04 SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae, printed pp33 (Table 4, Figure 12), 193–194 (§7.5.2.7.6/.10), 197 (Table 55), 201 (§7.5.2.9.4/.7), and Annex C pp295–297 (MemberDescriptor/DynamicTypeBuilder IDL) checked; pp33/197 rendered and visually inspected. No beta rules used.
- Complete enum requires at least one literal; MemberDescriptor.type is a non-nil DynamicType for the enumeration. Annex C distinguishes the builder from the immutable type. The existing native add_enum_literal remains the bootstrap from no complete reference. A limited candidate generic add_member path for an empty builder now accepts an already valid enum reference only if it exactly matches the prospective first-literal result (implicit value 0, existing implicit progression policy). Exact retained declaration comparison is inside the existing insert_resolved_member transaction; mismatch or exception restores original draft. No fabricated or publicly exposed empty enum, nil type shortcut, name-only identity, second stored arena, imported reference schema or standard-complete bootstrap claim. This prospective-reference check is an explicit conservative implementation decision; Table 55 does not specify this algorithm. A general standard-only first insertion from scratch remains unresolved and requires normative/PSM clarification before final acceptance. Subsequent insertion and explicit resolved-value API are unchanged.
- Tested both candidate conventions; wrong name, bound, extensibility, literal name/value/count/default selection/metadata, nil type and illegal ID rejected without changing the empty draft or prior output; pre-staged verbatim metadata retained after failed comparison and matching metadata succeeds; first and next literal creation and immutable snapshot verified. Allocation failure/retry swept 29 first-insertion sites per compiler; previous enumerated insertion sweep 90. First test-only compile failed due to deleted temporary native() accessor; fixed by keeping an owning reference. Added metadata-preservation case after initial successful focused tests and reran.
- Final actual full GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan CMake/Ninja CTest 84/84 each, no sanitizer diagnostics. Final focused 2 + full 44 incremental tasks per compiler (GCC full 10 completed, interrupted deliberately for resource rebalancing, resumed 34; Clang full 44). 130/130 exact active source/build closure, 126 valid OBJ and 74 executable/link records each, final no-op Ninja. Manifest docs/reviews/R0_34_FIRST_ENUM_DESCRIPTOR_SOURCE_GIT_BLOBS.txt (Git blob 9544935905c45f9dba6763b6c1ccbb6025aea109); report docs/reviews/R0_34_FIRST_ENUM_DESCRIPTOR.md.
- NEXT complete remaining annotation-aware normative equality/consistency, unresolved no-reference first enum path, exact Traditional/Modern C++ PSM. Check Annex C fields and signatures against Tables 50–56 and pinned language mappings before claiming public API conformance. Source parser/module provenance also partial; Stage 4–6 and release gates remain open. No main/stable/CDR/Actions/paid resources/external review/native Windows/vendor approval.

## R0.34 known custom annotation equality (2026-12-09)
- Parent WIP 32b572b86708871167cc7e39c75868b380950bfd; stable unchanged 664f4510a8510328a01d97d00143ac30fa4c05ea. Verified original supplied XTypes1.3 PDF SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae; §7.5.2.3.2/.3 (printed p185, physical p201 visually checked), §7.5.2.6.3, §7.5.2.8.4 and Table 54, §7.5.2.9.9. No 1.4 rules used.
- Complete canonical custom annotation schemas plus retained lexical maps can now establish equality across independent arenas for otherwise supported type/member projections. Prior site-sidecar presence marked even already-compared custom facts as Unavailable; only explicitly compared type/member custom sites are excluded from that fallback. Other sites, builtins, source-only text/range/default/usage facts, unresolved MemberIds and missing lexical maps remain conservative. Legacy adapter pointer equality does not establish a standard DynamicType reference; distinct snapshots with noncanonical attachment schemas remain Unavailable. Same-snapshot identity unchanged. No new schema, data model, ABI or PSM implementation.
- Added comparator regression cases for independent declarations, reimport, type/member equality, lexical hex vs decimal, omitted vs explicit default, absent lexical provenance, absent schema MemberId and same legacy adapter across distinct metadata snapshots. Existing shared binding tests run unchanged. No separate new binding-level regression in this batch; no is_consistent behavior change. Remaining builtin/contextual and mixed-order equality, unprojected properties, general annotation consistency and exact language PSM still open.
- Actual final GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan full repository CMake/Ninja 84/84 each, no sanitizer diagnostics. GCC focused 2 + remaining 13 incremental tasks; Clang 15 tasks. 130/130 exact active source/build paths, 126 valid OBJ and 74 executable/link records each, no-op Ninja. Manifest docs/reviews/R0_34_KNOWN_CUSTOM_EQUALITY_SOURCE_GIT_BLOBS.txt (Git blob c6305f88e67f6f6bf644bc512567007df4b95995); report docs/reviews/R0_34_KNOWN_CUSTOM_EQUALITY.md.
- NEXT improve remaining builtin/contextual annotation equality and consistency without fabricating provenance; audit Annex C and pinned Traditional/Modern PSM signatures; retain unresolved standard-only empty enum bootstrap. Stage 3 parser/module provenance, Stage 4–6 and release gates remain open. No main/stable/CDR/Actions/paid resources/external review/native Windows/vendor approval.

## R0.34 fixed builtin and mixed annotation equality (2026-12-09)
- Parent WIP 9345576b7ec982b5730a9f91c9b8f958e37c2784; stable unchanged 664f4510a8510328a01d97d00143ac30fa4c05ea. Exact local parent 130/130 verified; original supplied XTypes1.3 PDF SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae; §§7.5.2.3.2/.3, 7.5.2.6.1/.3, 7.5.2.8.1/.4 and Table54, 7.5.2.9.9 checked; printed p196 (physical 212) rendered/inspected. No 1.4 rules used.
- DescriptorComparison now recognizes known lexical maps for seven canonical catalog signature forms (19 named builtins: Empty, Boolean, String, UInt16/32, Topic, RepresentationBits). Independent schema equality verified by tests against actual make_builtin_declaration projections. Name identifies the same catalog schema as reflection; no new arena per comparison. Projected type/member sites no longer force Unavailable for already-compared fixed builtins. Preserve fallback for unknown/oversized lexical maps, builtin count mismatch, contextual any/range, enum-backed signatures, text/default/range/usage sidecars and unprojected sites; implicit primitive link still conservatively checks attached builtins. General equality and consistency remain open; no new is_consistent behavior.
- Mixed known ordinal sequence now compared in O(N) additional time/O(1) scratch, debiting the shared budget; compare relative indexed order, not absolute ordinal gaps. Unknown mixed historical prefix remains Unavailable; category alone is not a mismatch when reserved names could coincide in native-only inputs. Native chronology retention policy, not a claim that OMG dictates source chronology. Existing category comparison and unknown-count behavior otherwise retained. No new ABI, arena model or PSM. Tests cover actual nested/id/key semantics, same/reversed mixed type/member order, independent arenas, clone, gapped/unknown ordinals, oversized/missing lexical map, complex/contextual signatures and fixed catalog schema comparison. Both candidate call conventions exercised.
- GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan final actual full CMake/Ninja CTest 84/84 each, no sanitizer diagnostics. Focused 2/2 each; first full run 83/84 each due to old builtin_occurrence_test expecting Unavailable for the newly supported fixed member projection. Corrected expected value and added positive full equality and negative contextual clone case; repeated full 84/84 each. 4 focused + 11 remaining + 2 corrected incremental tasks per compiler; exact 130/130 active source/build paths, 126 valid OBJ and 74 valid links each, no-op Ninja. Manifest docs/reviews/R0_34_MIXED_BUILTIN_EQUALITY_SOURCE_GIT_BLOBS.txt (6f2536f758aad5f40fe872a5073e8340b5770fb0); report docs/reviews/R0_34_MIXED_BUILTIN_EQUALITY.md.
- NEXT contextual/general annotation consistency and residual equality (including enum-backed signatures, count and unavailable provenance), exact Traditional/Modern PSM, no-reference first enum bootstrap and parser/module provenance. Stage 4–6 not complete; no independent review, native Windows/vendor execution, clean build or performance measurement. No stable/main/CDR/Actions/paid resource/external submission.

## R0.34 stage 6 closure checkpoint — collection equality and annotation value access (2026-12-09)
- Owner explicitly requests continued implementation through Stage 6 Modern C++ API. This is a verified incremental implementation checkpoint, NOT stage 6 completion. Parent WIP 42da1c23c6cf2874d3ed6f47faa481807c9401a1; stable unchanged 664f4510a8510328a01d97d00143ac30fa4c05ea. Exact local parent 130/130 verified.
- XTypes1.3 original supplied formal/2020-02-04 SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae, §§7.5.2.2.1/.3/.4 (printed pp179–180, p180 physical196 rendered and inspected), 7.5.2.3 and Annex C pp294–298 checked. Ordinary array/sequence/map with equal bounds and equal element/key types now no longer forced Unavailable solely due to anonymous native collection name; nondefault collection flags and unprojected sidecars remain conservative. Recursive default collections covered via existing worklist. No claim a standard collection name is now generated or all collection descriptors are consistent.
- Shared candidate value access implements get_value/get_all_value/set_value/copy_from with output transaction, lexical validation/limits and existing shared native descriptor. Traditional pointer/status operations and Modern AnnotationDescriptorValue value/exception adapter; latter delegates equals/check_subset to existing comparator/consistency. Missing explicit map key -> NoData is a candidate policy (not specified by Annex C), omitted defaults never fabricated in lexical map. No change to contextual consistency semantics, existing reflection return types, or public DDS/ISO PSM ABI. New test covers omitted key, detached copy, invalid/null/bound input, both adapters, ordinary collections, recursion, unknown flags and allocation rollback.
- Actual final GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan full repository CMake/Ninja CTest 84/84 each; no sanitizer diagnostics. Initial focused compile failed due to a new test local variable name conflict, fixed without modifying production code. Corrected focused 2/2 each; 4 focused successful tasks (one object from first attempt + 3 corrected) + 11 remaining incremental tasks per compiler. Map copy/descriptor copy allocation failure recovery 2/2 sites each. Exact active closure 130/130, 126 valid OBJ, 74 executable/link records each, final Ninja no work. Manifest docs/reviews/R0_34_STAGE6_API_CLOSURE_SOURCE_GIT_BLOBS.txt (302e164106f889c0d5c085d96d4e54b2731223af).
- Stage 4–6 closure ledger: docs/reviews/R0_34_STAGE6_API_CLOSURE.md. Annex C implementation gaps remain; actual normative DDS-PSM-Cxx 1.0 sources ptc/12-10-03 and api-docs ptc/12-10-04 still inaccessible (official links rechecked; source download failed). Continue native behavioral work without inventing PSM signatures; request these official archives from owner if available for exact signature verification. Stage7/8 TypeObject/frontend dependent APIs must be separately classified, not declared working. No 1.4 beta, main/stable/CDR/Actions/paid resources/external submission. Native Windows, clean build, performance, vendor execution and final independent review not performed.

## R0.34 Stage 6 factory lifecycle and bound-only bitmask candidate (2026-12-09)
- Parent WIP 2ca5db1971042efa756bc0a85805e70e4cbd8992; stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. Previous source/build caches were unavailable in this runtime. Restored owner ZIP fdbf27b6ed371382ced305a49a3ff76b8b6c0a91 plus exact remote deltas for six production headers and four test files. Final complete build-input manifest 131/131 locally and remotely verified, docs/reviews/R0_34_FACTORY_LIFECYCLE_SOURCE_GIT_BLOBS.txt (76dea06bf4bac9e6ad89fbf39b37e7dfe5c828cf). This is not a complete Git checkout/document mirror.
- Original XTypes1.3 formal/2020-02-04 SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae, §7.5.2.2.2/.9–.12 and §7.2.2.4.1.2, Annex C Table 48 / pp292–293; printed p182 (physical 198) visually inspected. Stateless candidate factory get_instance/delete_instance, shared-reference delete_type, bound-only create_bitmask_type implemented for both candidate mappings. Nil and actual factory-returned primitive objects remain unchanged, not every primitive-kind object (copied/builder-created primitive can be released). No registry, no cross-handle invalidation, no already-deleted detection. RAII reference release is a provisional candidate mapping choice, not a claim of exact standard object deletion semantics/PSM. Auto-name Bitmask{bound} and Appendable are explicit native default choices; no normative spelling or global registration claimed. Existing TypeArena and builder reused. Bounds 1..64, first Boolean member, later flags, original snapshots, nil/out-parameter preservation, lifetime and allocation rollback covered.
- Final GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan focused repository CMake/Ninja CTest 11/11 each (nine executables and two module checks); two changed header standalone checks, 11 valid objects/compiler, 52 exact dependency paths/compiler; no work for selected targets; factory allocation recovery 7 sites/compiler. Full registered inventory now 85; remaining 74 tests NOT rerun for this candidate. Fresh full build interrupted after 28 GCC / 21 Clang tasks for primitive-origin correction; retain valid objects, finish full gate before stage completion. Rebuilt final focused target (2 tasks) and related final targets (12 tasks) per compiler. No sanitizer diagnostics in selected scope. New source backup contains exact 131 build inputs, not prior binaries or docs. See docs/reviews/R0_34_FACTORY_LIFECYCLE.md.
- NEXT resume full 85 regression with retained build directories if present; complete enum-backed/contextual annotation equality and descriptor consistency; exact public Traditional/Modern mapping and factory lifecycle contract require normative PSM archives (ptc/12-10-03, ptc/12-10-04 still not supplied/accessible). TypeObject/document/URI factory operations depend on later modules; explicitly classify scope, no fabricated implementations. Stage 3–6 remain open, no full implementation or release acceptance claim. No main/stable/CDR/Actions/paid resources/Windows/vendor/independent external review.

## R0.34 factory full gate and canonical enum-backed builtin equality (2026-12-09)
- Parent WIP e27096c40fb1a08211eba3e162872e74ae22c532; stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. Unlike previous session, exact parent source and partial caches persisted. Verified parent 131/131, reused caches, completed actual full parent GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan 85/85 each (GCC 154 remaining tasks; Clang 24 completed then deliberate resource rebalancing interruption and 137 remaining tasks). Parent 127 valid OBJ and 75 link records/compiler, exact 131 paths, Ninja no work. This closes previous pending Linux factory regression, not the final standard/PSM lifecycle gate.
- Continued code: canonical enum-backed builtin descriptor equality for autoid, extensibility, try_construct, verbatim. Original supplied XTypes1.3 SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae, §7.5.2.3.2 p185, §7.3.1.2.1.12 p82; supplied IDL4.2 formal/22-06-02 SHA256 d19db0668db2ed8d34da27d048e47b74304c035a7e822b494f04a860a0f4b59b, §§8.3.1.2, 8.3.1.6, 8.3.5.1 printed pp90,91,95 (text checked). Reuse canonical make_builtin_declaration and ResolvedTypeComparison used by application validation: both schemas must exactly match canonical annotation root, parameters/defaults and all reachable native fields/sidecars. No name-only proof or new generic enum equality. Temporary bounded catalog schema only; no global cache, persistent duplicate model or CDR change. Materialization has 512-step conservative shared charge, 8 nodes/8 edges/128 validation steps/32 metadata items/512 name bytes, AnnotationLimits 4/512/128, and exact comparisons consume remaining shared budget. Performance and small-budget tradeoff not measured. Noncanonical cases continue normal conservative comparator; no general standard equals/is_consistent completion.
- Catalog fixed signatures now 23/28 (5 contextual any/range remain unknown). Independent canonical descriptor equality, actual applied autoid/extensibility/try_construct type/member equality, differing lexical value and unknown mixed order, forged default/enum sidecar rejection from fast path, budget failure covered. Verbatim annotation descriptor supported, full type equality with source-only text remains Unavailable. General enum/bitmask provenance, builtin counts, contextual schemas, and other unprojected metadata remain open. No public PSM/ABI or consistency behavior change.
- Final actual GCC and Clang full 85/85 each, focused 2/2 each, 4 focused + 13 remaining incremental tasks per compiler. No sanitizer diagnostics. 131/131 exact active source/build closure, 127 valid objects, 75 links, zero invalid records and final no-op Ninja each. Retained caches GCC ~76MB, Clang ~1.9GB. Manifest docs/reviews/R0_34_ENUM_BUILTIN_EQUALITY_SOURCE_GIT_BLOBS.txt (46872addd63b62124a27bc9a28e4f312c423db7f), report docs/reviews/R0_34_ENUM_BUILTIN_EQUALITY.md.
- NEXT close contextual/general consistency and remaining equality, VerbatimTextDescriptor supported placement subset and public APIs; §7.2.2.4.8.2 allows additional placement strings, do not declare them invalid simply because not recognized. General no-reference first enum bootstrap, collection name consistency, factory lifecycle exact PSM and parser/module provenance unresolved. PSM normative archives ptc/12-10-03/04 still unavailable, no final public declaration claim. Stage 3–6 not complete. No stable/main/CDR/Actions/paid resources/external review/native Windows/vendor execution.

## R0.34 contextual descriptor decision and verbatim subset operations (2026-12-09)
- Parent WIP 4a5dd015a4cf0d37f3944610c0dbcd0b1a93a02f; stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. Existing exact 131/131 parent build inputs and both CMake/Ninja caches retained. Supplied XTypes1.3 formal/2020-02-04 SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae; §7.5.2.3.2/.3 p185, §7.2.2.4.8.2 p52 (physical p68 rendered and inspected), Annex C pp294–295 checked.
- Fixed complete annotation comparison for flagged contextual occurrence-domain projections: equal lexical map and name with differing concrete domains now remains Unavailable instead of incorrectly treating concrete domain mismatch as generic ANY inequality. Definite name/map mismatch remains NotEqual. Native subset comparison continues comparing concrete type properties. No generic ANY type fabricated and no new claim of full contextual equality or consistency. Traditional AnnotationDescriptorOperations now exposes equals/check_subset status/out wrappers to the same functions already used by Modern. Concrete lexical consistency is not site applicability; generic any provenance remains unresolved.
- Added shared VerbatimDescriptorValue supported-subset validation with all six case-insensitive standard placement strings, existing local UTF-8/no-NUL policy, explicit byte/work cap and unsupported extension placement (including empty unknown string). Preserve spelling and literal text; exact field equality remains unchanged, not a claim of normative case-insensitive descriptor equality. Annex C declares is_consistent but no separate detailed VerbatimTextDescriptor operation contract was found in supplied clauses. Candidate status/out copy/equals/check_subset for Traditional and exception-based check_verbatim_subset for Modern. No final public PSM signature, extension registry, generated-code execution, new arena or CDR changes. Copy uses existing transaction and allocation failure recovery.
- Final actual GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan full CMake/Ninja CTest 85/85 each, no sanitizer diagnostics. Initial focused build interrupted by tool time limit after one successful OBJ each; resumed link/test and mapping build/test, focused 2/2 per compiler. Final 4 focused + 13 additional incremental tasks/compiler, 127 valid object dependency records and 75 executable/link outputs, 128 exact source paths in object dependencies plus three CMake configuration/check inputs; all 131/131 local manifest paths exact, final no-op Ninja. Verbatim copy allocation rollback 2 sites/compiler. Manifest docs/reviews/R0_34_CONTEXTUAL_VERBATIM_SOURCE_GIT_BLOBS.txt (9c08db3910d870a0fd1cabcacf74ce67be514c83), report docs/reviews/R0_34_CONTEXTUAL_VERBATIM.md.
- NEXT residual consistency and equality (contextual ANY, enum/bitmask and source provenance, collection descriptors, incomplete first enum bootstrap), exact Traditional/Modern public mapping. Preserve candidate distinction: 23 fixed catalog signatures supported, 5 contextual generic signatures not closed. Pinned DDS-PSM-Cxx normative archives ptc/12-10-03 and 12-10-04 still unavailable; no new PSM conformance claimed. Stage 3–6 remain open. No stable/main/CDR/Actions/paid resources/external review/Windows/vendor execution.

## R0.34 descriptor mapping parity and collection-name uncertainty (2026-12-09)
- Parent WIP bd6db7074261088ae161b34ba74a748a4b32260b; stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. Owner-uploaded source ZIP recovered all 131 exact parent source/build blobs; remote tree ff8c1b8f8405fbb83692f94175976205d2af608f matched manifest 131/131. New independent build directories, previous caches unavailable in resumed chat.
- Added Traditional TypeDescriptorOperations and MemberDescriptorOperations pointer/status/out mapping to existing shared copy, equals and supported-subset checks. Modern annotation_descriptor(index) value access on MemberReference, TypeReference, BuilderReference and AnnotationDescriptorValue apply overloads reuse native storage/validation; original native candidate calls retained. Nil/error/unknown decisions preserve existing boundary contracts. No installed public PSM/ABI claim.
- XTypes 1.3 owner PDF SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae: §7.2.2.4.3 Table 7 p38 visually inspected; §7.5.2.4.3/.6/.7/.10 pp188–189, §7.5.2.7.1/.4/.7 pp192–193 and Annex C pp295–298 text inspected. Collection names are implicit, not arbitrary caller names. Without canonical name projection, both empty and syntactically valid nonempty names return Unsupported rather than false confidence; locally invalid identifier and invalid shape still return Invalid. No canonical naming algorithm invented; native anonymous collection creation and equality unchanged. This is a conservative subset correction, not completion of collection name semantics.
- Actual GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan CMake/Ninja: each 20/20 targeted build tasks, 11/11 CTest PASS (10 affected executables and dynamic_type dependency contract); final verbose rerun also 11/11, no sanitizer diagnostics. All five changed Git blobs match local compiled bytes; candidate manifest 131/131 verified after tests, blob 4230418a3ba9902bdb60e640f718e0999a79d5ac. Last full 85/85 remains bd6db70; no new full-suite or independent header-check run.
- NEXT: close canonical collection name projection policy (without fabricating normative spelling), contextual ANY and general enum/bitmask/source provenance equality and consistency, then exact Traditional/Modern PSM mapping and public allowlist. First enum bootstrap without a reference remains open. Stage 6 is not complete; normative DDS-PSM-Cxx machine-consumable headers, Windows, vendor runtime and independent review gates remain open. No stable/main/dds-cdr/Actions/paid resources changes.
- Evidence: docs/reviews/R0_34_DESCRIPTOR_MAPPING_PARITY.md.

## R0.34 general enumerated equality supported projection (2026-12-09)
- Parent WIP 9b81e8dc4732f5216dfcc2488ec0f79697963f81; stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. All 131 parent source/build blobs checked against manifest 4230418a3ba9902bdb60e640f718e0999a79d5ac before edits; reused both verified local compiler build directories. Only DescriptorComparison.hpp and two test files changed.
- General independent Enum/Bitmask type/member equality now supports verified implicit values/positions and retained explicit @value, @position, @bit_bound, @default_literal, @ignore_literal_names; compare exact observable descriptor properties, retained lexical maps, annotation counts/order and owning type in the shared budgeted comparator. A Bitmask bound is a Table 50 property; an Enum bound is not. Nondefault Enum bound, value progression and explicit default markers need matching retained evidence. Known @value occurrences at verified EnumLiteral sites share the catalog builtin identity and must match the resolved Int32 literal; no generic ANY DynamicType or standalone contextual descriptor equality is fabricated. Matching noncanonical annotation schemas with a verified enum domain can now compare equal. Canonical catalog fast path remains unchanged.
- XTypes 1.3 supplied PDF SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae: text inspected Table 12 p58, §7.3.1.2.1.5/.6/.8/.10/.11 pp79–81, Table 21 pp88–89, §7.5.2.3.2 p185, Table 50 p187, Table 51 p189, §7.5.2.6.3 p191, Table 54 p195 and §7.5.2.8.4 p198. Ignore-literal-names affects assignability, not equality of actual names. Preserve unsupported status for unexplained native nondefault values/positions, missing/contradictory retained maps, unresolved generic ANY, unsupported annotations or source-only sidecars. Retained FINAL/APPENDABLE/extensibility projection checks added but positive Final annotation application is not validated here; native Final without evidence remains unavailable. No complete public equals/PSM claim.
- Actual GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan: each 14/14 targeted build tasks (interrupted/resumed without losing successful objects), 8/8 CTest PASS (7 affected executable consumers plus dynamic_type dependency contract), all 7 relevant Ninja object dependencies valid and final selected target no-op. No sanitizer diagnostics. Candidate manifest 131/131, blob 8b6dd7a40afcc4a60f603448f45accf0638b7182; all three changed remote blobs match local compiled bytes. Last full 85/85 remains bd6db70; no new full-suite or standalone header gate.
- Preserve existing four-item Stage 6 closure ledger: (1) general Enum/Bitmask equality improved, residual provenance/Final application/other annotation and contextual comparison cases OPEN; (2) TypeDescriptor/MemberDescriptor is_consistent incomplete; (3) Traditional public standard interfaces incomplete; (4) Modern public standard interfaces and full integration incomplete. Continue remaining enumerated evidence and consistency together in next coherent batch; then exact Traditional/Modern public PSM and integration. No DynamicData promotion, stable/main/CDR changes, Actions, paid resources, Windows packaging or independent review. DDS-PSM-Cxx normative archives remain an unresolved external reference. Evidence docs/reviews/R0_34_ENUMERATED_EQUALITY.md.

## R0.34 enumerated extensibility and contextual descriptor consistency (2026-12-09)
- Parent WIP 0a4a05765dbc837a3bb7e68cb8237b4b03cb26de; stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. Verified exact 131/131 source/build input blobs against parent manifest 8b6dd7a40afcc4a60f603448f45accf0638b7182; reused isolated GCC and Clang builds. Five implementation headers and two test files changed.
- Added common Enum/Bitmask extensibility edit to native draft and existing builtin application transaction; FINAL/APPENDABLE accepted, MUTABLE and repeated/conflicting retained extensibility occurrences rejected before mutation. Frozen source/member sites preserved. Explicit @final, @appendable and @extensibility(FINAL) supported in verified candidate mapping; distinct lexical annotation maps remain distinguishable in equality. No parallel model or CDR change.
- Shared contextual descriptor consistency used by both bindings and construction: Enum/Bitmask MUTABLE is Invalid rather than Unsupported; derived structure extensibility must match resolved base. Invalid and unsupported statuses remain distinct. This concerns construction options, not a claim of complete normative Table 50 is_consistent. Collection naming, member consistency, no-reference first enum bootstrap, general contextual ANY and wider equality provenance remain incomplete.
- Normative references: XTypes 1.3 formal/2020-02-04 (SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae) Table 12 p58 and 7.3.1.2.1.8 p80, IDL 4.2 formal/22-06-02 (SHA256 d19db0668db2ed8d34da27d048e47b74304c035a7e822b494f04a860a0f4b59b) 8.3.1.6-9 pp91-92, text inspected. Table 12 permits FINAL/APPENDABLE only for enumerated types and matching base/derived extensibility; XTypes 7.3.1.2.1.8 describes aggregate annotations, while IDL 4.2 allows constructed elements. The supported enumerated application combines these rules; duplicate/conflicting rejection is an explicit conservative implementation policy, not a claim that all frontend scope/default handling is implemented. Scoped lexical and omitted @extensibility projections were not added in this batch.
- Actual GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan: complete selected dynamic_type module, 59/59 build tasks each (GCC first 4 focused then 55 remaining; Clang 59), all 13 independent dynamic_type header checks, 24/24 CTest each (23 executables + dependency contract), final Ninja no work, no sanitizer diagnostics. All seven changed blobs match compiled source and candidate manifest 131/131 after testing, Git blob ed65da484310731b7c9a65cffd85f88834da6f26. This is full dynamic_type module evidence, not a rerun of all 85 repository tests; prior full baseline bd6db70. Allocation failure paths already covered by module regression; no dedicated failure sweep for new enumerated extensibility operation.
- Preserve Stage 6 four-item ledger: (1) general Enum/Bitmask equality extended to explicit FINAL/APPENDABLE retained occurrences, wider provenance, scoped/omitted values and contextual ANY remain open; (2) TypeDescriptor/MemberDescriptor consistency partially implemented, remaining property/context checks and collection names pending; (3) Traditional public standard API incomplete; (4) Modern public standard API and final integrated gate incomplete. NEXT: close remaining equality/consistency cases before exact Traditional/Modern public API mapping and stage-level regression. No DynamicData promotion, stable/main/CDR changes, Actions, paid resources, Windows packaging, vendor or independent-review claim. DDS-PSM-Cxx normative archive gap remains. Evidence docs/reviews/R0_34_ENUM_EXTENSIBILITY.md.

## R0.34 binding consistency parity and scoped enumerated equality (2026-12-09)
- Parent WIP f99a71fdbb21e460392d46f0a1df36c26c6e1439; stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. Verified all 131 parent build inputs against manifest ed65da484310731b7c9a65cffd85f88834da6f26; reused both compiler configurations. Four implementation headers and two test files changed.
- Scoped evaluated extensibility::FINAL and ::extensibility::FINAL occurrences now participate in verified Enum/Bitmask equality; existing parser already accepts these scopes. Retained lexical spelling still participates in descriptor equality. No omitted @extensibility value invented (catalog requires argument). Shared check_member_descriptor_properties now drives both binding assessments and actual add_member: definite invalid options win over unsupported projections; optional explicit nonempty default rejected, unsupported enumerated construction defaults remain unsupported, reserved union discriminator name rejected, derived structure cannot introduce a key. Existing graph validation and transactions remain authoritative.
- Supplied XTypes 1.3 formal/2020-02-04, SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae, §§7.2.2.4.4.6 (derived keys), 7.5.2.6/.7/.8, Table 50/53/55, Annex C pp294–299 reviewed in extracted text. The default restriction is the existing native model contract; the discriminator reserved-name and unsupported enumerated default policies match current graph/constructor contracts. Local assessment is not proof of all owner-dependent consistency or successful publication.
- Actual GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan: both focused 2/2 CTest, followed by complete selected dynamic_type module 24/24 each, final Ninja no work. 22 remaining incremental tasks per compiler after focused targets, including affected independent header checks. First GCC compile caught a duplicate local test variable; fixed before final successful run. No sanitizer diagnostics. Exact six changed remote blobs match local compiled bytes; candidate manifest 131 entries, Git blob 61453c62a8933057cc718f59ab5c72c8883e4702. No new all-repository 85-test, Windows, vendor or independent review claim.
- Owner requested completion through item 4. Stage 6 remains OPEN, not a completed public API. DDS-PSM-Cxx 1.0 formal/2013-11-01 §2.2 defines normative C++ headers and symbols. Official ptc/12-10-03 and ptc/12-10-04 archives still inaccessible in current runtime (official web open/download, alternate doc URLs, local DNS and available library search attempted). Do not use vendor API as normative or release candidate detail headers as standard. Annex C factory operations create_type_w_type_object / create_type_w_uri / create_type_w_document depend on TypeObject and frontends; record as unimplemented rather than pretend complete. Public allowlist, exact mappings and consumer integration remain open. Detailed four-item acceptance and operation ledger: docs/reviews/R0_34_BINDING_CONSISTENCY.md. Preserve no main/stable/CDR/Actions/paid changes and do not promote DynamicData.

## R0.34 supplied DDS-PSM-Cxx 1.0 archives and kind bridge (2026-12-09)
- Owner supplied both previously inaccessible normative archives. ptc-12-10-03.tar.gz SHA256 274393470373c19257bf1f281616a6027dceeffa3ea07dc0ab429f28090ac44c (196 regular files); ptc-12-10-04.tar.gz SHA256 d197670bf3818fa4aac515ffdda16d0db78b33f711bb056dfed72b3a4bae8d01 (3354 regular files). Extracted regular files safely into separate local reference directories, not committed or transferred externally. Source headers and generated HTML inspected. Prior archive-access blocker closed; compatibility discrepancy open.
- Actual 2012 PSM namespace is dds::core::xtypes and include root dds/core/xtypes. TDynamicType/Reference, TPrimitiveType/PrimitiveType<T>(), TMemberType, TStructType, TCollectionType/TMapType/TSequenceType/TStringType, UnionType/UnionCase, TAnnotation and TTypeProvider are NOT Annex C 1.3 DynamicTypeBuilder/Factory/Descriptor classes. No such Builder/Descriptor declarations found in source archive. Keep native dds::xtypes::detail and one TypeArena unchanged; distinguish 2012 PSM and 1.3 Annex C mapping. Do not treat archive defects or older type codes as wire standard.
- Added internal Psm2012TypeKind.hpp, explicit conservative translation of native Kind to 2012 TypeKindCode and back, classification of known codes, projection of actual TypeRef without alias collapse, and collection bound conversion (native zero vs PSM UINT32_MAX). Finite native UINT32_MAX is not representable in that legacy bound interface; old zero rejected as unsupported policy. No speculative old UINT_8_TYPE vs Byte/UInt8, CHAR_32 vs Char16, BITSET_TYPE vs Bitmask/Bitset, generic string width without context, new annotation kind, or forward-declaration conversion. Category bits never interpreted as XTypes 1.3 wire octets. Not a new model or public safe_enum/API claim.
- Parent WIP 324be14f75ca245b1f504b44283a5e0a5ad85aac, stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea; all 131 parent source/build inputs matched exact manifest 61453c62a8933057cc718f59ab5c72c8883e4702 before edits. Added one internal header and one test, updated module manifest. Actual GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan selected dynamic_type regression 25/25 each; new independent header compiled each, both Ninja dry-runs no work, no sanitizer diagnostics. Test enumerates all 256 native octets and all 65536 old codes, checks roundtrip/unknown categories and actual TypeRef primitive, alias, sequence and bounds. Candidate manifest 133 entries, Git blob 16d46bbae5431df08b986f5ce6b94f9a5b3735b1; three changed/added build blobs matched local compiled bytes. No whole-repository regression since previous full baseline bd6db70, public consumer integration not yet run.
- Preserve the four-item Stage 6 ledger. NEXT: audit exact Traditional Annex C operations and finish residual equality/consistency while implementing the separately identified 2012 PSM reference/value and type-construction surface in a coherent batch over the existing model; decide version-discrepancy handling explicitly before final public names/allowlist and installed consumers. Later TypeObject/frontends and DynamicData dependencies remain open. Source audit and discrepancy ledger: docs/reviews/R0_34_PSM2012_REFERENCE.md. No stable/main/CDR changes, Actions, paid resources, Windows or independent-review claim. Stage 6 not complete.

## R0.34 ISO C++ PSM reference and type-construction candidate (2026-12-09)
- Parent WIP df1886657768cfbbfc017511844f7c6141526819; stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. All 133 parent source/build inputs verified against manifest 16d46bbae5431df08b986f5ce6b94f9a5b3735b1. Reused existing GCC/Clang dynamic_type builds. Added Psm2012Reference.hpp and psm2012_reference_test.cpp; updated module ownership manifest.
- Reopened owner PSM normative sources ptc-12-10-03.tar.gz SHA256 274393470373c19257bf1f281616a6027dceeffa3ea07dc0ab429f28090ac44c and verified ptc-12-10-04.tar.gz SHA256 d197670bf3818fa4aac515ffdda16d0db78b33f711bb056dfed72b3a4bae8d01. Source files TDynamicType.hpp, DynamicType.hpp, PrimitiveTypes.hpp, detail/PrimitiveTypes.hpp, TCollectionTypes.hpp, CollectionTypes.hpp, TypeKind.hpp, TMemberType.hpp, TStructType.hpp and dds/core/Reference.hpp inspected. Independent internal candidate, NOT normative public header or complete PSM API.
- TypeReference owns existing immutable TypeRef, separates nil/reference identity and tri-state native structural equality, exposes category predicates, internal native names and model handle. Primitive template construction supports bool, fixed-width 16/32/64-bit signed/unsigned, IEEE binary32/64 float/double and 8-bit char; old uint8/Byte, wide chars and long double not inferred. Narrow String, Sequence and Map bounded/unbounded construction and reflection reuse native factories and previously verified bound translation; reject incompatible old codes, scalar bounds on arrays and finite native UINT32_MAX collision. Returning child handles by value preserves snapshot lifetime. Sequence element_type is internal; source key_type discrepancy remains. No exact PSM naming or operator== semantics claim.
- Plain unannotated structure/member input and reflection over MemberView, base-first effective member list, lookup by ID/name, parent access, immutable functional add_member and initial construction. Reuse TypeGraphDraft import/freeze, no second stored model. Candidate unannotated IDs use contiguous effective ordinals, derived extensibility follows base; nonordinal/HASH prefixes not editable through this restricted overload. Existing resolved metadata remains authoritative. Annotated MemberType constructors/edit/removal and broader inherited-ID policy not implemented. Native error classes and explicit ArenaLimits are provisional internal signatures. 
- Actual GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan full selected dynamic_type CTest 26/26 each, final new header independent compile and new executable rebuild, final Ninja dry-run no work. Cross-candidate integration (PSM/native Annex C Modern and Traditional equal_to), identity vs equality, child/member lifetime, nested maps/sequences, structure edits/inheritance/invalid names and duplicate IDs/names, resource limits, nonordinal rejection and annotation retention tested. Clang final compile initially interrupted by tool time limit and resumed; final pass. Candidate source manifest 135/135, Git blob 67ad0a653ea6ecea436d34ca5e841c1de01d1b50, all three changed/added build blobs exact. No full-repository regression, public consumer install/export, Windows/vendor execution or independent-review claim.
- Stage 6 four-item ledger retained. (1) residual Enum/Bitmask/ANY provenance open; (2) full consistency and collection names open; (3) Traditional public Annex C mapping incomplete; (4) Modern PSM reference/construction internal foundation advanced, exact public header/signature/ownership/Annotation/Union/remaining type support and integration gates open. NEXT: implement coherent remaining PSM member/annotation and union/type construction/reflection plus public mapping audit; resolve residual Annex C consistency/equality, and perform full stage gate when ready. No DynamicData promotion, stable/main/CDR changes, Actions, paid resources or external transmission. Evidence docs/reviews/R0_34_PSM2012_REFERENCE_CONSTRUCTION.md.

## R0.34 ISO C++ PSM union and annotation candidate (2026-12-09)
- Parent WIP 980a227a8e6da38708a8dabd373bfb0dfb44a832; stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. All 135 parent input blobs locally verified against manifest 67ad0a653ea6ecea436d34ca5e841c1de01d1b50. New Psm2012UnionAnnotation.hpp, psm2012_union_annotation_test.cpp and module registration.
- Owner normative PSM source archive SHA256 274393470373c19257bf1f281616a6027dceeffa3ea07dc0ab429f28090ac44c and API archive d197670bf3818fa4aac515ffdda16d0db78b33f711bb056dfed72b3a4bae8d01 verified. Read UnionType.hpp, UnionCase.hpp, TAnnotation.hpp, Annotations.hpp in src/hpp/dds/core/xtypes. Historical UnionCase<T> has one discriminator and MemberType; not a lossless mapping for default/multiple labels in 1.3. Implemented internal single-label typed UnionReference, construction, discriminator and member lookup, owning case views preserving IDs and annotation metadata, functional add_member via native graph copy. Direct fixed-width integer and boolean primitive discriminators; char, enum, alias and unsupported historical kinds are not silently mapped. Full uint64 label retained in native domain, not a claim of wire Annex B representability. Default/multi-label branches remain accessible by native member lookup but typed cases() rejects their projection. Restricted add_member to sequential ordinal IDs, separate-discriminator policy, no base. No removal, forward declaration or final public PSM signature.
- Internal typed annotation inputs for Id, Key, Nested, MustUnderstand, Final, Mutable, BitBound route through existing builtin lexical application and immutable graph copy. Root and local struct/union member edits supported where native applicability allows; inherited member edits unsupported in this layer. No mapping of Shared, historical Extensible, Verbatim or Bitset guessed, no public AnnotationKind or annotation removal/list API claim. This is supported-subset construction, not full standard annotations or generic ANY.
- Actual GCC Release and Clang Debug ASan/UBSan/LSan selected dynamic_type module 27/27 each; new independent header compiled, final incremental three build tasks per compiler and Ninja no work. Initial GCC compile exposed use of temporary TypeRef::spec() (deleted rvalue accessor); fixed by owning lvalue handles before final build. Test covers signed/bool/uint64 max union labels, wrong discriminator, duplicate cases/names, default/multiple label projection rejection, member lifetime, annotation ID/metadata retention, invalid targets/IDs/bound, snapshot isolation and Annex C candidate reflection/status access. Candidate manifest 137/137, blob 41993f0bcee0823f07ea1d7a8c825a2b9802b52b. All three changed/added build blobs match compiled bytes. No sanitizer diagnostics; no full repository regression or public consumer acceptance.
- Four-item Stage 6 ledger remains OPEN: general equality/ANY/provenance and descriptor consistency residuals, exact Traditional public mapping, exact Modern public headers/remaining semantics and installed consumers. NEXT: address remaining Annex C semantics and public API closure, including explicit PSM discrepancy decisions rather than accumulating unbounded internal wrappers. No DynamicData promotion, stable/main/CDR changes, Actions, paid resources, Windows/vendor or independent review. Evidence docs/reviews/R0_34_PSM2012_UNION_ANNOTATION.md.

## R0.34 ISO C++ PSM opt-in public preview and installed consumer (2026-12-09)
- Parent WIP 7e229eea1568a84c21f22a3f64c9c4d5eb8c4a1d; stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. Verified all 137 parent source/build inputs against manifest 41993f0bcee0823f07ea1d7a8c825a2b9802b52b. Owner archives SHA256 ptc-12-10-03 274393470373c19257bf1f281616a6027dceeffa3ea07dc0ab429f28090ac44c and ptc-12-10-04 d197670bf3818fa4aac515ffdda16d0db78b33f711bb056dfed72b3a4bae8d01 verified. Reopened exact source TypeKind.hpp, TDynamicType.hpp, DynamicType.hpp, PrimitiveTypes.hpp, detail/PrimitiveTypes.hpp, TCollectionTypes.hpp, CollectionTypes.hpp, dds/core/Reference.hpp and SafeEnumeration.hpp.
- Added four actual public include paths under dds/core/xtypes: TypeKind.hpp, DynamicType.hpp, PrimitiveTypes.hpp, CollectionTypes.hpp. Opt-in XTYPES_ENABLE_PSM2012_PREVIEW (default OFF) exports dds::xtypes_psm2012_preview via find_package(dds_xtypes_psm2012_preview CONFIG REQUIRED). Explicit public header allowlist plus enumerated transitive implementation-header closure (detail remains unsupported public API). Standalone consumer in public_api_tests uses installed target and only public headers. Existing model and wire code unchanged.
- Concrete preview classes, not a claim of exact generic DDS safe_enum / Reference<DELEGATE> or final TDynamicType/Collection templates. TypeKind values match 2012 codes; underlying comparisons. DynamicType owns native TypeReference; copy, move, nil, category predicates and referential identity operator== based on base Reference wording (TDynamicType redeclaration semantics still unclear; not Annex C structural equals). Virtual destruction and copy-then-move assignment for preview safety. PrimitiveType<T>() static per-type reference with 10 supported types; C++ spelling names chosen explicitly to correct inconsistent archive comments, not normative names. Sequence/Map/TStringType<char> bounded/unbounded construction and immediate child refs on same imported snapshot; collection names throw unsupported, sequence element_type is preview extension rather than pretending archive key_type is a key. Internal local limits, exception mapping, concrete class types, identity, const/ref and name policies provisional. Public child access checks kind and moves/assignments; immediate child wrappers stored with owning base reference, not duplicate semantic schema. Nested generic child wrappers do not offer typed downcast or complete recursive reflection. No claim of shared DDS core ABI. Struct/Member/Union/Annotation and Traditional exact public APIs remain open; no full PSM claim.
- Actual GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan selected dynamic_type plus public consumer 28/28 CTest each, four new public header independent compile checks each, separate install/configure/build/run consumer 1/1 each using CMAKE_PREFIX_PATH and no source include paths in consumer CMake. Clang first full test invocation interrupted by tool timeout; rerun complete. Final Ninja dry run both no work. No sanitizer diagnostics. Tested source/build input manifest 144 entries, Git blob fde5c33797c3635cdb347ae6eddd0e7bbf206258; eight changed/added build blobs match local compiled bytes. No all-repository regression, native Windows, vendor or independent review claim.
- Stage 6 four-item ledger OPEN: residual equality and descriptor consistency, Traditional public API, Modern public remaining classes, shared DDS reference/value mapping, annotations and complete installed cross-binding integration. NEXT: extend the opt-in public surface to existing struct/member/union/annotation implementation and audit true signature/semantics gaps; address Annex C residuals and exact Traditional mapping. Do not accumulate unnecessary candidate layers or declare Stage 6 complete. No main/stable/CDR changes, Actions, paid resources, DynamicData promotion or external source transfer. Evidence docs/reviews/R0_34_PSM2012_PUBLIC_PREVIEW.md.

## R0.34 ISO C++ PSM public aggregate preview (2026-12-09)
- Parent WIP 50af7c8cf6ff1f6ba266fbcc874c3cb90b05d44a; stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. Local previous build caches unavailable in this runtime. Owner bd6db70 source ZIP synthetic Git inventory exactly matched 131-entry blob 9c08db3910d870a0fd1cabcacf74ce67be514c83. Restored all changed header/build/public-consumer inputs to current exact parent (14 header and build/public-consumer deltas plus new files as appropriate); did not restore all changed tests under tests/. Verified candidate 71 non-tests/ input paths against manifest 28fce889a97b2c94f355def887ceb380937ead17 and exact unchanged tests/builtin_application_test.cpp 65c706024c0ffe067d590d7da41232f88ef210c6. Remote full inventory 150 paths, manifest 2181c4f37dc5eeb87b0f14461bc41fdbc8b2a7ac; this is NOT a locally built 150-path closure.
- Owner normative archives SHA256 ptc-12-10-03 274393470373c19257bf1f281616a6027dceeffa3ea07dc0ab429f28090ac44c and ptc-12-10-04 d197670bf3818fa4aac515ffdda16d0db78b33f711bb056dfed72b3a4bae8d01 verified. Inspected actual TMemberType.hpp, TStructType.hpp, UnionCase.hpp, UnionType.hpp, TAnnotation.hpp and Annotations.hpp declarations. Added actual preview public headers Annotations.hpp, MemberType.hpp, StructType.hpp, UnionCase.hpp, UnionType.hpp under dds/core/xtypes. Opt-in package allowlist now nine public headers. Existing public DynamicType stores immutable aggregate projection alongside owning TypeRef; base copy/move/assignment copies/moves projection too, guards wrong-kind and wrong discriminator template access. Collection child projection now retains names for imported named types. No parallel semantic model.
- Public preview structure creation (empty/name, nil/parent, vector/range and supported annotation overloads), base-first members, parent, ID/name lookup, functional add_member/add_annotation; public UnionCase<T>/UnionType<T> primitive bool/fixed integer single-label construction, lookup and functional add_member/add_annotation. Explicit member ID chosen before construction, ordinal for unannotated members per TStructType comment, collisions rejected without renumbering. Detached MemberType constructors and functional annotation add/remove, explicit ID/Key/MustUnderstand helpers; reflected member retains owning view. Annotation values Id, Key, Nested, MustUnderstand, Final, Mutable, BitBound (value only until valid type context) route to native builtin application. No lossy custom/unknown annotation mapping or reinsertion of reflected member. Root/member metadata via existing TypeBuilderCore and graph. Existing imported-member deletion unsupported (native remove_last_member only undoes appended local members); aggregate removal and annotation removal deliberately not provided yet. Explicit preview choices and unresolved shared DDS safe_enum/Reference/delegate, old Extensible, Shared/Verbatim/Bitset, array/TypeProvider and broader union semantics are documented.
- GCC14.2 Release -O3/-DNDEBUG strict warnings initially diagnosed maybe-uninitialized in existing BuiltinApplication conditional optional settings when inlined by new public consumer. Changed only branch/collection try_construct vs external dispatch to explicit populated/absent paths without suppressing warnings. Final public consumer builds passed. Actual focused tests GCC and Clang17 Debug ASan/UBSan/LSan: source public consumers 2/2 each, nine independent public header checks each, separate find_package installed consumers 2/2 each, direct builtin_application_test 1/1 each. All installed 54 .hpp files each byte-equal to candidate source; consumer compile commands use only install include directory. No sanitizer diagnostics. Final selected Ninja dry-runs no work. Additional GCC builtin_occurrence_test compilation timed out; not passed, type_builder_builtin_test not run. No full DynamicType or whole-repository regression in this runtime (last recorded full dynamic_type baseline 50af7c8, all-repository bd6db70), native Windows/vendor/independent review not run. Eleven changed/added build blobs match exact tested local files. 
- Four-item Stage 6 ledger remains OPEN. (1) residual Enum/Bitmask equality and contextual ANY/provenance; (2) descriptor consistency and collection naming/enum bootstrap; (3) Traditional exact public Annex C API; (4) Modern public preview now includes aggregate/member/annotation surface and installed consumer tests, but exact public mapping, remaining operations/types, cross-binding integration and full stage regression still open. NEXT: prioritize actual residual standard semantics and Traditional public mapping instead of repeated Modern wrapper-only checkpoints; complete removal and remaining Modern operation families with documented discrepancies before final stage gate. No DynamicData promotion, stable/main/CDR changes, Actions, paid resources or external review submission. Evidence docs/reviews/R0_34_PSM2012_PUBLIC_AGGREGATE.md.

## R0.34 Stage 6 Enum/Bitmask context parity (2026-12-09)
- Parent WIP `3004abfb42ac91e1d9dc883a9b9c42625eb6896c`, exact owner ZIP restored (remote tree `0f28477e13ab1fdcce6296124cc7bb110ea6b6b2` matches synthetic local tree; 150/150 source and 71/71 prior tested-scope hashes). No prior local build cache; rebuilt isolated GCC/Clang directories, reused successful objects.
- Verified contextual `@value` AnnotationDescriptor equality for canonical Int32 EnumLiteral projection, shared Enum/Bitmask implicit insertion plan and actual insertion/context assessment checks. Generic ANY/unproven source provenance remain Unsupported. No nil enum bootstrap or arbitrary collection names invented. One TypeArena/TypeRef retained.
- GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan: each impact CTest 14/14 (11 dynamic_type executables, dependency check and 2 public preview consumers), independent 16 dynamic_type + 9 public headers compiled, installed consumer 2/2 each, 54 installed headers byte-identical per compiler, selected Ninja no-op. Exact 150-path source manifest `docs/reviews/R0_34_ENUM_CONTEXT_PARITY_SOURCE_GIT_BLOBS.txt` (blob `d6d72c950d5edd287c0cf0241fe99f9a293b5396`), actual evidence `docs/reviews/R0_34_ENUM_CONTEXT_PARITY.md`. No full repo regression or independent/Windows/vendor claim.
- All four Stage 6 goals OPEN. NEXT: close remaining general ANY/provenance and descriptor consistency (implicit collection naming and initial enum discrepancy), then exact Traditional Annex C public mapping; Modern remaining classes/operations and cross-binding full stage regression before DynamicType major review. No DynamicData promotion, main/stable/CDR changes, Actions, paid resources or Windows package.

## R0.34 Stage 6 contextual builtin signature equality (2026-12-09)
- Parent WIP `3992961604d206338f20141b0bbcdd67fc1df8d0`, exact local synthetic tree `96a8bbfd3a127cb77f84172136b2fa4dfe363a1b`. Reused both existing toolchain caches; 4 changed input blobs of 150 verified against remote candidate. Manifest `docs/reviews/R0_34_CONTEXTUAL_SIGNATURE_SOURCE_GIT_BLOBS.txt` (blob `0a3da7271ba21b84547d79196c1a2b149d6c28b4`).
- Fixed contextual builtin copy_from/equals contract; canonical reflection retains original IDL signature identity separately from untrusted contextual flag. IDL 4.2 §§8.3.1.5, 8.3.3.1–4, XTypes 1.3 §7.5.2.3.1/.2. Verified same builtin name/exact lexical map compares equal even across concrete domains, as internal original-declaration interpretation; native schema comparison and domain-specific application unchanged. Type replacement invalidates provenance. Generic ANY public type reflection and complete type/member equality still OPEN; no invented ANY kind. Exact generic-vs-native type property contract requires final PSM audit.
- GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan each focused 3/3 then impact 14/14, 6+30 incremental build tasks, independent 16 dynamic_type + 9 public header targets, installed consumer 2/2, installed headers 54/54 identical, selected Ninja no-op. No full module/repository regression or Windows/vendor/independent claim. Evidence `docs/reviews/R0_34_CONTEXTUAL_SIGNATURE.md`.
- All four Stage 6 goals OPEN. NEXT: descriptor consistency residuals (implicit collection name and first-enum bootstrap), exact Traditional Annex C public interface; remaining whole-type provenance and Modern PSM integration before final stage gate. No main/stable/CDR changes, Actions, paid resources, Windows package or DynamicData promotion.

## R0.34 Stage 6 Alias/Annotation insertion context parity (2026-12-10 KST)
- Parent WIP `79d6cd6f5e4977c9529ddb44e71596ade22d325d`, exact local synthetic tree `335f67206317bdf01b881bf27924591434986e38`. Existing GCC/Clang build caches retained; four changed source/test blobs matched remote candidates. All 150 source input hashes recomputed; manifest `docs/reviews/R0_34_ALIAS_ANNOTATION_CONTEXT_SOURCE_GIT_BLOBS.txt` (blob `8b9b7cc5caa5dad0f773dc83a81c0c3afee826d5`).
- XTypes 1.3 Table 53, Table 55, §7.5.2.7.5/.6 and §7.5.2.9.4: read-only insertion assessment resolves alias bases and supports annotation parameters using the same native ID/index planner as actual transactional builder insertion. Duplicate names/IDs, explicit/implicit ID and exhaustion, missing-ID provenance, clamped index and budget covered; snapshots and defaults preserved. Missing native IDs remain unsupported in assessment, builder still rejects. This is internal consistency support, not a new public API.
- GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan full selected dynamic_type module + public preview consumers CTest 29/29 each (26 module executables, one module dependency check, two public consumers), all header checks built; installed consumers 2/2 each and 54/54 installed headers match source in each environment. GCC incremental 73 tasks after focused 2; Clang 22 completed then resumed remaining 53 using -j3; both final Ninja no-op. No whole-repository, Windows/vendor/independent claim. Evidence `docs/reviews/R0_34_ALIAS_ANNOTATION_CONTEXT.md`.
- All four Stage 6 goals OPEN. NEXT: prioritize actual Traditional Annex C public mapping and ownership/core dependency contract, including collection implicit-name policy and first-enum factory discrepancy; do not repeat micro-checkpoints for already-covered context logic. Annex C UnionCaseLabelSeq uses IDL long (32-bit) versus Table 53 Int64; no silent narrowing. Remaining owner equality and Modern integration still open. No main/stable/CDR changes, Actions, paid resources, Windows package or DynamicData promotion.

## R0.34 Stage 6 Traditional Annex C public preview (2026-12-10 KST)
- Parent WIP `75a19fb1cad1b79fef9fa310abf19673c0c09f7e`, remote tree `b368212c12a17c8daa4f74edc58a15e6ae48bd8e`. Runtime cache lost; restored exact owner 3004abf ZIP and 7 changed implementation headers. Latest 3 changed tests and full docs not locally restored; no full local-tree identity or full latest regression claim. 76-path non-tests/build input inventory matches local bytes and live parent+candidate blobs; `docs/reviews/R0_34_TRADITIONAL_PUBLIC_PREVIEW_TESTED_SCOPE_GIT_BLOBS.txt` blob `0ae11c08d19f30166f7c1780f848793c692664f9`.
- Actual opt-in public header `include/dds/xtypes/traditional/DynamicType.hpp` implements Annex C descriptor families, DynamicType/Member/Builder/Factory, native status and snapshot semantics, 32-bit UnionCaseLabelSeq projection with explicit range rejection, public installed CMake target. Separate preview namespace/owning refs/STL/state fields, fixed limits, provisional sentinel and status-preserving extensions are not final DDS Core ABI/_ptr/_var or IDL-generated mapping. Generic ANY type property, context-free MemberDescriptor::is_consistent, implicit collection name, initial enum, TypeObject/URI/document creation and exact ownership/error contracts remain open. No native model duplication or native implementation edits.
- Actual GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan selected public preview and dependency CTest 5/5 each, independent new header check each, standalone installed consumer 1/1 each, installed header 46/46 byte-identical each, final selected Ninja no-op. Initial test-fixture dependency witness failure corrected. Both public headers coexist; no real cross-binding transfer claim. Detailed evidence `docs/reviews/R0_34_TRADITIONAL_PUBLIC_PREVIEW.md`.
- All four Stage 6 goals OPEN. NEXT: finish descriptor and Traditional boundary incl shared DDS core/IDL mapping, then remaining Modern public API and true cross-binding integration, full stage regression and major independent review. No main/stable/CDR changes, Actions, paid resources, Windows package, external submission or DynamicData promotion.

## R0.34 Stage 6 shared-reference binding interoperability (2026-12-10 KST)
- Parent WIP `ecb48469db049f276aa4b85d4f66712606d5f6a2`, remote tree `11dc611dfcd8e8a4b66bf7d61751ad968191af54`. Previous partial local source mirror and both CMake/Ninja caches retained. Prior 76 tested input hashes rechecked, 6 changed/new files only, candidate 78-path scope manifest `docs/reviews/R0_34_BINDING_INTEROP_TESTED_SCOPE_GIT_BLOBS.txt` blob `e500c3ffc1073c702aa38e66ca7526a1e5850e86`. Three changed legacy tests not restored; not a full local tree or module regression.
- Actual opt-in `dds/xtypes/extensions/BindingInterop.hpp`: explicitly nonstandard XTypes extension to_traditional, to_modern, to_modern_struct. Copies owning TypeRef (same arena/node/metadata), no schema rebuild or duplicate semantic model. Generic Modern view retains original metadata without pretending to offer typed reflection; typed structure reuses checked existing projection. Nil maps to nil, unsupported historical kind (e.g. bitmask) or unsupported typed annotation projection rejects. Both bindings can publish distinct immutable edited snapshots; prior handles survive and metadata survives generic round-trip. No factory primitive tag synthesized by bridge. Separate install component binding_interop_preview requires both preview options and dependencies; installed combined consumer actual transfer test.
- GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan each selected public/dependency CTest 6/6, independent new header + 9 Modern public header checks and existing Traditional header target, installed combined consumer 2/2, installed headers 56/56 byte identical, Ninja selected and installed no-op. Same prior caches used. Evidence `docs/reviews/R0_34_BINDING_INTEROP.md`. Full module baseline remains 75a19fb 29/29; no Windows/vendor/independent claim.
- All four Stage 6 goals OPEN. NEXT: resolve Traditional/descriptor standard boundary and remaining Modern typed operations/factory; generic ANY and whole owner equality, collection naming/first enum and exact DDS Core/IDL ABI still open. Context-free MemberDescriptor::is_consistent is owner-dependent per Table 53 and cannot be claimed via guessing owner; no new implementation of that operation in this batch. Expand tested shared-reference transfer to remaining supported typed families as their projection contracts mature; full stage regression before major review. No main/stable/CDR changes, Actions, paid resources, Windows package or DynamicData promotion.

## R0.34 Stage 6 typed collection/union shared-reference interoperability (2026-12-10 KST)
- Parent WIP `7e07a146f3a491f28f250486cc2a8fdb35cf6f42`, remote tree `dd279f801904b381a93b599ae00d1c191eb0d020`. Reused both caches and previous 78-path partial mirror. Restored all 3 previously missing changed legacy tests to exact parent blobs; 157-path complete source/build/test inventory now verified against local bytes and remote parent+4 candidate changes. Manifest `docs/reviews/R0_34_TYPED_INTEROP_SOURCE_GIT_BLOBS.txt` blob `dab8b726c739f1e17d1c9583ba53f24ba2a9e6d5`; 78-path public scope manifest `01fb832242c0c88d31eae7475db48fb3c1a26afa`. Historical documents not all restored locally; no full local tree identity claim.
- Actual extension `to_modern_sequence`, `to_modern_map`, `to_modern_string` (char only), `to_modern_union<T>` shares original TypeRef, uses existing typed projection checks, no schema rebuild or native engine change. Wrong/nil kind, ambiguous finite UINT32_MAX collection bound, unsupported direct child and string16, multi-label or wrong discriminator union reject. uint64 max single-label roundtrip preserves native value despite Annex C descriptor projection limit. Original 2012 archive TCollectionTypes.hpp declares scalar bounds/Map/Sequence/String, not an ArrayType class; no fabricated normative array class. Generic reflection remains distinct from typed view; extension not an OMG API.
- GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan each focused 1/1, public/dependency 6/6, installed combined consumer 2/2 and installed headers 56/56 byte identical, then full selected dynamic_type module + both public previews + interop CTest 32/32 each (26 module executables + one dependency check + five public executables); full 68 build tasks each, all module/public independent headers, final Ninja no-op. No sanitizer diagnostics. Evidence `docs/reviews/R0_34_TYPED_INTEROP.md`. No whole-repository, native Windows, vendor or independent review claim.
- All four Stage 6 goals OPEN. NEXT: prioritize unresolved standard descriptor and owner equality, exact Traditional common DDS Core/IDL ABI, then Modern functional removal (requires safe graph/site/default/annotation remapping) and TypeProvider (requires parser/URI/document support), remaining integration and stage gate. Generic ANY, implicit collection names and first enum construction remain open. No main/stable/CDR changes, Actions, paid resources, Windows package or DynamicData promotion.

## R0.34 Stage 6 contextual owner/member equality (2026-12-10 KST)
- Parent WIP `fbb871b246d1ee7487af28be7b5a707b183d663d`, remote tree `7f5d8da35adbafb68f084c25e1b285e48904a732`. Prior local source mirror and both build caches retained; previous 157 source/build/test hashes verified, only two changed files, candidate 157-path manifest `docs/reviews/R0_34_CONTEXTUAL_OWNER_EQUALITY_SOURCE_GIT_BLOBS.txt` blob `7f2d2eead7f6b23a0e4eec8ed951b838b5d99f74`. Historical docs are not all restored locally.
- XTypes 1.3 §§7.5.2.3.2, 7.5.2.6.3, 7.5.2.8.4 and IDL 4.2 §§8.3.3.1–4: `DescriptorComparison.hpp` complete equality now verifies retained contextual default/min/max/range occurrences against direct explicit default/range sidecars on alias root, struct member and union branch. Uses existing literal parser, constant/range validation, shared comparison budget, ordered update replay and exact lexical-map comparison; no source reconstruction or generic ANY type reflection. Unexplained sidecars, invalid/missing lexical evidence and other unresolved metadata remain unavailable. Native subset comparison and existing enum/bitmask handling unchanged. Tests cover independent/copy equality, changed earlier lexical value despite identical final range, stale direct range/default, union and budget.
- GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan each final focused 2/2, full selected dynamic_type + public previews/interop CTest 32/32, 39 incremental tasks each, installed combined consumer 2/2 each, 56 installed headers each byte identical, module/installed Ninja no work. Initial strict compiler shadow diagnostics and an outdated test expectation corrected before final run. Evidence `docs/reviews/R0_34_CONTEXTUAL_OWNER_EQUALITY.md`. No whole-repository, native Windows, vendor or independent review claim.
- All four Stage 6 goals OPEN. NEXT: remaining owner equality/provenance including general Enum/Bitmask and generic ANY; descriptor consistency and exact Traditional ABI, then Modern member/annotation removal and TypeProvider. Prioritize coherent standard semantics rather than duplicating native model or speculative API. No main/stable/CDR changes, Actions, paid resources, Windows package or DynamicData promotion.

## R0.34 Stage 6 verified verbatim owner/member equality (2026-12-10 KST)
- Parent WIP `20be5d7331cd25ffc3da5d0e12875638afeaf192`, remote tree `b42e33969e76e18bb437b1ea21e502ff13fe42b6`. Reused previous local source mirror and both toolchain caches. All 157 previous source/build/test hashes verified before edits; 3 changed input blobs, remote candidates match local. Manifest `docs/reviews/R0_34_VERBATIM_EQUALITY_SOURCE_GIT_BLOBS.txt` blob `5966bf931b017c7fcf2bcc9719c51232fa2a71ec`. Historical documents not all restored locally.
- XTypes 1.3 §7.3.1.2.1.13, Table 21, §§7.5.2.6.3/7.5.2.8.4: verified ordered lexical @verbatim arguments against direct text sidecar (language, placement, text), using the canonical builtin declaration, literal parser and IDL42 omission policy. Supports enum/bitmask root and literal/flag as well as already compared ordinary type/member sites. No source reconstruction; native-only, stale/missing text, unresolved unit or unsupported lexical projections remain unavailable. Subset comparison and native model unchanged. Tests cover independent/copy equality, lexical/order inequality, stale sidecar and budget rejection.
- Actual GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan each focused CTest 3/3 and full selected dynamic_type + public previews/interop CTest 32/32, 6 focused + 37 remaining incremental tasks per compiler; installed combined consumer 2/2 each, 56 installed headers each byte identical, module/installed Ninja no work. Evidence `docs/reviews/R0_34_VERBATIM_EQUALITY.md`. Whole-repository, Windows, vendor and independent review not performed.
- All four Stage 6 goals OPEN. NEXT: prioritize descriptor/Traditional public contract and remaining actionable whole-owner equality; generic ANY, unverifiable source provenance, implicit collection names and initial enum discrepancy remain open. Remaining Modern transactional member/annotation removal and TypeProvider require separate coherent implementation; no repeated equality-only micro-checkpoints for evidence already covered. No main/stable/CDR changes, Actions, paid resources, Windows package, external submission or DynamicData promotion.

## 2026-12-10 — R0.34 Stage 6 collection names recovery checkpoint
- Parent 9b3c1842800da40bfcb9cbbb2f64ef6974723c28. Restored final eight-file recovery candidate, verified all 157 source/build/test Git blobs. Manifest: [R0_34_COLLECTION_NAMES_SOURCE_GIT_BLOBS.txt](docs/reviews/R0_34_COLLECTION_NAMES_SOURCE_GIT_BLOBS.txt), blob 9352bea5095ce74f7c9e6e0fcfe7c3ad3374429e.
- Annex C implicit collection descriptor naming and consistency (sequence/array/map), bounded deterministic implementation naming policy, reflected descriptor/factory roundtrip; no TypeArena, TypeRef, Modern 2012 name contract or wire changes. Over-limit names remain Unsupported, not full conformance.
- GCC 14.2 Release and Clang 17 ASan/UBSan/LSan: selected dynamic_type + public previews/interop CTest 32/32 each; installed consumer 2/2 each; 56 headers byte-identical each; Ninja no-op. Clean rebuild because prior cache unavailable. Exact evidence: [R0_34_COLLECTION_NAMES.md](docs/reviews/R0_34_COLLECTION_NAMES.md).
- Next: initial enum bootstrap normative discrepancy, generic ANY and remaining owner equality/provenance, Traditional contract; Modern transactional removal and TypeProvider. All four Stage 6 goals open; no DynamicData promotion, no whole-repo/Windows/vendor/independent review claim. Existing rules and deferred review gate unchanged.

## 2026-12-10 — R0.34 Stage 6 functional aggregate member removal
- Parent d3d99904bf5706dac448f247f4cb46057c45b698; branch xtypes-redesign-wip-annotation-type. Modern 2012 StructType::remove_member(MemberType) and UnionType<T>::remove_member(UnionCase<T>) implemented through shared immutable TypeGraphDraft closure filtering; preserve surviving IDs, ordered annotation occurrences, defaults, ranges, builtin text, base declaration and recursive references. Removed-only dependencies pruned. No second model or wire change.
- Exact tested closure: 55 files, docs/reviews/R0_34_AGGREGATE_MEMBER_REMOVAL_TESTED_GIT_BLOBS.txt (d5bd24ab7b641cc2b99e011f48a7b19f2d93259c). Candidate source/build/test inventory derived from prior 157-file manifest and seven changes: docs/reviews/R0_34_AGGREGATE_MEMBER_REMOVAL_SOURCE_GIT_BLOBS.txt (b6e700f6dd658ab805dad723412b85baad7da779). Not all 157 locally rebuilt or restored this turn.
- GCC14.2 and Clang17 ASan/UBSan/LSan each 5/5 direct executables, including 30 deletion allocation-failure positions per compiler. GCC graph tests O2, other three O0. See docs/reviews/R0_34_AGGREGATE_MEMBER_REMOVAL.md. No full CTest or installed-consumer rerun this checkpoint. Existing complete regression evidence not superseded.
- Stage 6 remains open. Next: root/member annotation removal with recomputation of derived metadata, enum initial self-type bootstrap discrepancy, generic ANY/remaining owner equality and Traditional mapping, TypeProvider (frontend dependency), stage-wide integration. Inherited removal, ambiguous detached argument, and empty union rejected conservatively. No DynamicData promotion, Actions, main/stable/CDR modifications, Windows/vendor or independent approval.

## 2026-12-10 — R0.34 Stage 6 functional aggregate and member annotation edits
- Parent 2374fcde4bbde8b7acb14e95148f9f409e03e972. Modern 2012 preview StructType/UnionType::remove_annotation for explicit Final/Mutable/Nested; reset root semantic fields (Appendable or inherited base extensibility, nested=false) and erase only selected retained occurrence in shared TypeGraphDraft, preserve immutable original, recursive graph and other metadata. Plain constructor defaults provenance carried through functional edits; imported/parent views with unknown source defaults reject removal. MemberType add/remove_annotation on preview-created local members returns detached member input, not owner mutation; inherited/imported members reject. Explicit IDs retained unless removed; implicit IDs resolved at insertion, not promised stable for detached edits.
- Source inventory derived 157 paths, docs/reviews/R0_34_ANNOTATION_REMOVAL_SOURCE_GIT_BLOBS.txt (ff35dcacb77ee07619469d3b44d01907f9cd8eac); actual compiler dependency union 55 exact blobs docs/reviews/R0_34_ANNOTATION_REMOVAL_TESTED_GIT_BLOBS.txt (c553b9bd69b0dec44425e1fd3371dd27e2a53a68). Eight source/test changes. Unchanged tested dependencies match previous verified parent manifest.
- GCC14.2 and Clang17 ASan/UBSan/LSan each 5/5 direct executables, 60 root annotation removal allocation-failure positions and existing 30 member removal positions per compiler. See docs/reviews/R0_34_ANNOTATION_REMOVAL.md. No new full CMake/CTest, installed, native Windows/vendor, or independent verification.
- Stage 6 still OPEN: enum first-member bootstrap normative discrepancy, generic ANY and remaining owner equality/provenance, Traditional contract, TypeProvider frontend dependencies, unresolved general imported/scope annotation edits and full integration gate. No DynamicData promotion; no main/stable/CDR changes, Actions or external submission.

## 2026-12-10 — R0.34 Stage 6 verified direct text and usage equality
- Parent ca8d3453a49ebafd200c4f068170242eeb5e7976; WIP branch xtypes-redesign-wip-annotation-type. Direct @unit (alias, scalar/string/enum struct member and union branch) plus ordered @verbatim, @topic and @data_representation lexical declarations are checked against actual text and usage sidecars before owner/member equality is accepted. Canonical schemas, existing literal parsing, bounded shared alias/argument work and exact explicit maps; no new model, wire engine, or scope inference. Unknown, duplicate, missing, stale or native-only provenance and inherited representation restrictions remain Unavailable.
- Exact compiler dependency closure 43 inputs, docs/reviews/R0_34_TEXT_USAGE_EQUALITY_TESTED_GIT_BLOBS.txt (8ef0939ab0be2888710b239a435c51b62af2a2e4). Derived candidate source inventory 157 paths, docs/reviews/R0_34_TEXT_USAGE_EQUALITY_SOURCE_GIT_BLOBS.txt (e8735fdb552d8cc5cda9beea910ab39a3fd1413c). Two changed blobs exactly match the locally built candidate.
- GCC 14.2 and Clang 17 ASan/UBSan/LSan each direct 3/3: descriptor_comparison_test, binding_facade_test, binding_mapping_test, strict C++17 warnings. Existing allocation injection sweeps passed. No new full CMake/CTest, installed, native Windows/vendor or independent verification; previous full regression is historical. Details docs/reviews/R0_34_TEXT_USAGE_EQUALITY.md.
- Stage 6 OPEN. Next: resolve Traditional public enum bootstrap access without permitting nil member type or frozen empty enum (standard discrepancy remains); generic ANY, remaining whole-owner provenance and exact Traditional mapping, broader annotation edits, TypeProvider/frontend boundary, full integration. No DynamicData promotion or main/stable/CDR changes, no Actions.

## 2026-12-10 — R0.34 Stage 6 Traditional enum bootstrap access
- Parent 21fdb727242f9b30cfe7d75c5ea99f0b59930a72; branch xtypes-redesign-wip-annotation-type. Traditional preview DynamicTypeBuilder::add_enum_literal(name, Int32 value, index) explicitly nonstandard extension, delegates to existing atomic native insertion. Reject non-enum targets; no nil self-type relaxation, empty frozen enum, second model or wire change. Standard descriptor add_member can proceed with the complete resulting self-type, and can bootstrap another empty builder from an exactly matching prospective complete type. Explicit native value insertion does not fabricate @value source provenance; independent normative equality can still be Unavailable.
- XTypes 1.3 Table 4 p.33, 7.5.2.7.10 p.194, Table 55 p.197: complete nonempty enum and non-nil member type constraints preserved. Extension addresses the practical public bootstrap path, not a normative resolution of the specification discrepancy.
- Actual GCC14.2 and Clang17 ASan/UBSan/LSan each 2/2 direct Traditional consumer/projection executables; 32 allocation-failure positions per compiler with long-name copy inside noexcept boundary, output preservation and retry. Exact 48-path tested closure docs/reviews/R0_34_TRADITIONAL_ENUM_BOOTSTRAP_TESTED_GIT_BLOBS.txt (857b0b069646b7eca50efc698f3b4db798d15cf8). Derived 157-path candidate source inventory docs/reviews/R0_34_TRADITIONAL_ENUM_BOOTSTRAP_SOURCE_GIT_BLOBS.txt (0d42057875f180bd60eb74f050c705493a5504cf). Three candidate blobs match the actual local tested bytes. See docs/reviews/R0_34_TRADITIONAL_ENUM_BOOTSTRAP.md.
- Stage 6 OPEN: generic ANY, remaining source provenance/owner equality, exact Traditional mapping, general annotation edits, TypeProvider/frontend dependency and full integration. No new full CMake/CTest or installed consumer rerun; partial mirror still needs exact missing inputs restored. No native Windows/vendor/independent approval, DynamicData promotion, main/stable/CDR modifications, or Actions.

## 2026-12-10 — R0.34 Stage 6 external-type loading contract and Traditional completion batch
- Parent a95d5bfa85fe501531c9e22a366cbbfcbef413a6; branch xtypes-redesign-wip-annotation-type. One trusted optional frontend contract (ExternalTypeSource/ExternalTypeLoading), bounded UTF-8 input/path/result checks, full-name and duplicate validation before publication, retained immutable source snapshots. Modern 2012 TypeProvider first/all/named; Traditional Annex C create_type_w_uri/create_type_w_document copy selected complete type through shared builder. No frontend installed by default; actual file:// XML parsing and TypeObject import are distinct incomplete integration dependencies.
- Traditional member annotation apply per XTypes 1.3 7.5.2.9.6 (omitted in Annex C IDL), explicit enum/flag index annotation and numeric value queries as preview extensions; owner-aware MemberDescriptor consistency assesses local/sibling conditions without mutation, ownerless unknown remains Unsupported. No duplicated native model, CDR, DDS Core ABI or fabricated source provenance.
- Generic ANY disposition: OMG DDSXTY12-35 excludes IDL Any as an XTypes data kind; IDL 4.2 contextual builtin ANY signatures do not authorize a new TK_ANY or wire kind. Retain verified occurrence-domain schemas and signature-aware equality; generic annotation-type reflection remains unresolved. Owner equality ambiguity DDSXTY15-3 (refiled from DDSXTY14-58) remains open; unknown provenance is not equality. See docs/reviews/R0_34_EXTERNAL_TYPE_SOURCE.md.
- Restored and verified all 157 parent files; final 160-source/build/test exact manifest docs/reviews/R0_34_EXTERNAL_TYPE_SOURCE_SOURCE_GIT_BLOBS.txt (33bd7f81051119dc32abb9916c7eb153fbc30204), nine source/build/test changes (three new). GCC14.2 Release and Clang17 ASan/UBSan/LSan each final selected CMake/CTest 33/33, installed consumers 5/5, 58 installed headers byte-identical each, 16 provider allocation-failure positions per toolchain; no-op Ninja verified. Whole repository regression expanded, not counted complete in this checkpoint.
- Stage 6 remains OPEN: exact final Traditional DDS Core/IDL ABI and Modern mapping, actual XML/URI frontend + TypeObject factory, generic ANY reflection/remaining imported source provenance and operations outside supported preview. The practical enum seed and collection-name discrepancies have bounded implementations, not normative amendments. No independent review requested or assumed, DynamicData promotion, main/stable/CDR changes, paid resources, Actions, Windows delivery or vendor approval.


## 2026-12-10 — R0.34 Stage 6 complete automated repository regression for external-type-source checkpoint
- Source commit 92ab18b8b3223aa07a4b16783c03313f563d3c86 (tree 4a5ebe4cc2e21b0f8b6595aa844a9b8e53975535). Exact 160-path source/build/test manifest 33bd7f81051119dc32abb9916c7eb153fbc30204 verified both in local bytes (before/after full tests) and remote tree, no truncation. No source changes since source checkpoint.
- Expanded both prior isolated CMake/Ninja caches with XTYPES_TEST_MODULES=all, XTYPES_BUILD_TESTS=ON, both public previews ON. Actual additional build 143 tasks per compiler, strict independent header TUs, complete module dependency/inventory tests and both public previews/interop. GCC14.2 Release 94/94 CTest PASS (1.10 s test wall time); Clang17 Debug ASan/UBSan/LSan 94/94 PASS (22.46 s test wall time), final Ninja no work each, no sanitizer diagnostics. Earlier final selected 33/33 and installed standalone consumers 5/5 each, 58 headers byte-identical, provider rollback 16 positions each. All build processes terminated successfully.
- Repro: cmake -S <source> -B <existing-build> -DXTYPES_TEST_MODULES=all; cmake --build <existing-build> -j2; ctest --test-dir <existing-build> --output-on-failure; ninja -C <existing-build> -n. Compiler/configuration and sanitizer environment as in docs/reviews/R0_34_EXTERNAL_TYPE_SOURCE.md. Actual whole logs SHA256 GCC 7dad6c46458f47308271b1921d68b455db303e34f5176003039660fa71540904, Clang 3e961c70c0b576e8b1f0d7a1804063ca7551ec70f5eeb11f36052717518b6963. This supersedes the selected-only regression limitation for this source commit, not future source changes.
- Automated regression for this candidate is complete; Stage 6 functional completion and independent-review readiness are NOT asserted. Remaining real frontend minimum XML/file:// and TypeObject factory integrations, common DDS Core/IDL and exact Modern mapping ABI, imported/scope annotation edit/provenance and unresolved generic annotation reflection/owner equality require implementation or approved discrepancy disposition. No independent review request, DynamicData promotion, main/stable/CDR modifications, Windows package, Actions or paid resources. Native MSVC/vendor/release/independent gates unchanged.


## 2026-12-10 — R0.34 Stage 6 optional local XML type frontend
- Parent 61928158f0dc6e66896d983265920a4a589a84eb. Implemented actual XML document/file:/// loading through existing ExternalTypeSource/ExternalTypeLoading, Modern TypeProvider and Traditional URI/document factory. New optional build target dds::xtypes_xml_frontend, XTYPES_ENABLE_XML_FRONTEND=ON (default OFF), uses available LibXml2 2.9.14 and existing TypeArenaBuilder, ScopeRegistry, aggregate/enum/bitmask resolvers. Core/preview headers remain independent of parser; explicit backend registration. No second model or byte engine.
- XTypes 1.3 §§7.3.2, 7.5.2.2.13/.14 and Annex A supported subset: namespaced or no-namespace types, modules/autoid, primitives, bounded/unbounded narrow/wide strings, sequence/array/map nesting precedence, typedef, struct/inheritance, enum/bitmask, union (decimal integer/Boolean/enum labels; default and multiple labels), forward struct/union and recursive graph, local document-level includes (include/include2), implicit source directory plus explicit file:/// directories. Reuses source-order scope checks and atomic final arena freeze; rejects unsupported syntax, duplicate/wrong/unfinished declarations and invalid data. Bounded input, depth, element/type/include counts; DTD/entity inclusion not enabled, remote URI rejected. Trusted filesystem input, not a security sandbox.
- Exact 163-path source/build/test manifest docs/reviews/R0_34_XML_FRONTEND_SOURCE_GIT_BLOBS.txt (1b88340e980932da15afef7d2582ee831905c052); prior 160 verified locally, one CMake change and three new files. Both GCC14.2 Release and Clang17 ASan/UBSan/LSan whole repository CTest 95/95, final no-op Ninja; test logs and supported profile in docs/reviews/R0_34_XML_FRONTEND.md. Prior installed preview 5/5 each is historical; frontend package install/export not implemented/rerun.
- Stage 6 remains OPEN: actual minimum XML format now partially implemented, NOT full XML conformance (general constants/expressions, annotations, source provenance, collection flag scope, char union labels, enum forward, module includes, alias string bound, full XSD validation, encoding/URI profiles outstanding). TypeObject factory, exact Traditional DDS Core/IDL and Modern delegate ABI, remaining equality/provenance/imported edits still open. Continue coherent feature batches, no independent review request or DynamicData promotion. No main/stable/CDR changes, Actions, Windows package, paid resources or vendor approval.

## 2026-12-10 — XML integer expression recovery verified (private evaluator only)
- Parent e677506f4323dd7676cb89609fdd77db453f485b. Recovered exact header 11ff06b45d8a172d219c7b255fdf41165302f48a; added standalone frontend/xml/integer_expression_test.cpp, blob 3703136463cda1d40abcb7f4e5e15c4faf8d1aa1. GCC and Clang ASan/UBSan/LSan each 1/1 direct executable passed, 52 positive/rejection checks; exact 15 dependency paths verified against candidate inventory. See docs/reviews/R0_34_INTEGER_EXPRESSION.md. No CMake wiring or XML integration yet.
- Candidate inventory 165 paths eec0611626ee53dc4de289affec289ad46b033bd; tested dependency manifest 64eb7b305299a153735988a511e0f04e994545ca. Historical whole regression 95/95 each at 8e47683, not rerun. Restored only required dependencies from earlier archive; lost interrupted workspace not claimed verified. Next: use scope registry for typed integer constants and XML bounds/labels; test actual URI/document integration and CMake targets. Stage 6 OPEN; independent review not requested.

## 2026-12-10 — XML scoped integer constants source-session foundation
- Parent 5f92eefaa04c8e57bf1ee2970da8f369d6ca72bf; XTypes 1.3 §7.3.2.1.3: constants are compile-time evaluated, not Type System nodes. New private ScopedIntegerConstants uses existing ScopeRegistry and bounded IntegerExpression, source-order declarations, qualified lookup, declared integer type validation (8/16/32/64, Byte), rollback of unpublished value on registry failure. Negative bitwise and full IDL promotions/noninteger expressions remain outside supported subset. Whole failed parse must discard session including any introduced-name guards.
- GCC and Clang ASan/UBSan/LSan each direct scoped_integer_constants_test PASS, previous evaluator unchanged and its 1/1 each retained. Tests include nested modules, qualified and inherited lexical lookup, struct scope, range/overflow, duplicate, unresolved and self-references, shared budget and retry. 18 actual combined dependency hashes match candidate inventory; derived 167-path inventory 823958ada10656133a6e66f904e3a96930d90eab, tested manifest afc99b6dd3106504d92be62b37a5ebcf61afd897. No XML loader wiring or CMake target registration yet. Historical whole CTest 95/95 at 8e47683 not rerun. See docs/reviews/R0_34_SCOPED_INTEGER_CONSTANTS.md.
- Next connect actual XML const elements and bound/label values, test XML file/document and register CMake tests. Stage 6 OPEN; no independent review request or Actions/main/CDR modifications.
