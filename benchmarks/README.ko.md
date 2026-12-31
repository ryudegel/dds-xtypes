## 2026-12-31 · DCR-920 · 빌드 ZIP으로 시험하고 타입별 호출 수 지정

[한 번 빌드한 프로그램의 실행 방법](../design/r2_3/B32_VENDOR_RUNTIME_919.ko.md). `--bundle`로 저장된 빌드를 선택하고 `--repeat`, `--size`, `--type-calls`로 측정 조건을 지정한다. `--dry-run`은 실제 연산별 호출 계획을 표시한다. 네이티브 코드는 e2164a62와 동일하다. Actions 실행·확인은 별도다. B32 진행 중, B33 HOLD, 제품 출시 NO-GO.

## 2026-12-31 · DCR-918~919 · B32 실행 인자 및 빌드 전용 저장

[벤더 시험 명령과 결과 해석](../design/r2_3/B32_VENDOR_RUNTIME_919.ko.md). GitHub Actions의 vendor-builds로 Linux와 Windows 프로그램을 준비하고 검증한 캐시와 아티팩트를 저장한다. 성능 측정은 별도로 실행한다. 같은 빌드에서 타입, 경로, 크기·연산별 호출 수와 반복 쌍을 선택한다. 기본 Release 80쌍 및 404건 판정 유지. B32 진행 중, B33 HOLD, 제품 출시 NO-GO. 아래는 이전 기록이다.

## 2026-12-31 · DCR-916~917 · B32 벤더 빌드 재사용

[외부 SDK와 독립 실행 파일의 저장·복원 조건](../design/r2_3/B32_VENDOR_CACHE_917.ko.md). Linux와 Windows의 다음 벤더 비교부터 새 키를 채운다. Linux [#90](https://github.com/ryudegel/dds-xtypes/actions/runs/52879431836)과 Windows [#91](https://github.com/ryudegel/dds-xtypes/actions/runs/52882676321)은 기존 SHA로 별도 확인한다. 80쌍과 필수 검증 유지. B32 진행 중, B33 HOLD, 제품 출시 NO-GO. 아래는 이전 기록이다.

## 2026-12-31 · DCR-913~914 · UMAA 정적·동적 벤더 시험

[표본별 호출 수와 OS별 측정 정밀도](../design/r2_3/B32_VENDOR_REPETITIONS_914.ko.md). 전체 비교는 GitHub Actions의 both-vendors에서 80쌍씩 실행한다. 정적 원시 CSV 마지막 열은 호출 수다. 이전 16쌍 프로필과 구분한다. 아래는 이전 기록이다.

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

## 2026-12-30 · DCR-850 · DCR-844 기준 동일 러너 검증

서로 다른 러너의 절대 시간 차이와 반복 측정에서 지속되는 성능 저하를 구분해야 한다. 29011007과 변경본을 같은 CPU, IDL, Core, 컴파일 조건으로 5회 교대 측정한다. design/r2_3/VENDOR_850.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## 2026-12-30 · DCR-844 · 동일 러너 전후 성능 비교

서로 다른 실행의 절대 시간만으로 개선 여부를 판단하기 어렵다. 20d61ed4와 변경본을 같은 러너와 CPU에서 동일 IDL, Core, 측정 코드로 5회 교대 비교한다. design/r2_3/VENDOR_844.ko.md 참조. Core 508825bf, B06·B18 결정 유지, B28 IN_PROGRESS, B32 HOLD, 제품 NO-GO.

## DCR-838 · 동일 러너 이전·현재 비교

015a066f와 변경본을 같은 CPU, IDL, Core, 컴파일 조건으로 각 5회 교대 실행한다. 정적 Fast DDS와 Cyclone 실행 파일은 재사용한다. 두 측정군의 동적 비교 프로그램은 해당 XTypes 버전으로 각각 빌드한다. 본문 검증, P50·P99, 별도 스레드 할당 호출 관측, 양쪽 미지원 범위 일치 검사를 적용한다. 시간 단축률은 (1−현재/이전)×100이다. comparison-times.csv에 시간과 단축률, comparison-tails.csv에 버퍼 정책별 지연과 할당 횟수를 기록한다. paired/는 이전 결과다. 비교용 성능 표본은 정상 입력만 사용하며 오류 입력은 별도 회귀시험에서만 검증한다.

## DCR-832 · UMAA 벤더 미지원 경로 분리

Cyclone 중첩 APPENDABLE 정적 XCDR1 및 대응 DynamicData 경로를 지원 안 됨으로 명시한다. 외부 벤더 동적 API가 명시적으로 UNSUPPORTED를 반환하면 해당 UMAA 표본의 의존 단계만 제외한다. 시간·비율에 0을 넣지 않는다. 일반 오류나 5회 반복 간 지원 여부 불일치는 실패로 처리한다.

## DCR-830·831 · umaa-vendors

동일 IDL·CPU에서 Block, TrackData, UMAA의 공통 입력과 패딩을 제외한 본문을 비교한다. Cyclone 중첩 APPENDABLE 네 건은 XCDR1에서 N/A로 표시한다. 고정 Cyclone e54e991f의 dds_cdrstream.c에서 중첩 DLC 연산은 최소 XCDR2를 요구한다. 이를 직전 실패의 확정 원인으로 단정하지 않는다. FINAL은 두 표현 모두 유지하고 XCDR2는 전 표본을 비교한다. 정적 84행씩 5회, 중단 시 표본과 소스 행을 기록한다. 전송 계층은 제외한다. Cyclone 런타임 기술자와 DynamicData를 분리한다.

기존 API를 유지하고 정적 TypeSupport에 serialize_reusing을 추가한다. 직렬화 출력은 신규와 재사용을 나누고 입력·수신 객체는 재사용한다. umaa-vendors에서만 4회 예열 후 단일 호출 201회씩 5개 프로세스의 P50·P99 중앙값을 구한다. 타이머 비용을 포함한다. 별도 glibc 실행에서 측정 스레드의 malloc·calloc·realloc 호출 수만 8회 평균으로 기록한다. 정렬 할당과 내부 풀은 전수 추적하지 않는다. 할당 조사 실행은 시간 통계에서 제외한다. 메인 표와 별도 CSV의 행 집합이 다르면 실패한다.

static.md는 새 버퍼, access.md는 출력 객체 재사용 기준이다. tails.md와 tails.csv에서 같은 단계와 정책을 선택한다. probes.csv와 allocations.csv는 각각 시간과 할당 원자료다. 동적 프레임 헤더와 정적 bare 본문은 구분한다. 동적 타입 구성은 공통 파서와 구현별 빌더의 합계다. 할당 재사용은 호출자 기준이며 내부 할당이 없음을 의미하지 않는다.

## DCR-825 · 벤더 측정 경로 감사

표준 매핑의 값 입력과 구현별 코덱 측정을 구분하고 동적 객체 생성 시간을 독립 측정한다.

정적 입력은 Traditional 공개 멤버, Modern 및 Fast DDS-Gen 접근자, Cyclone idlc C 구조체로 작성한다. 동적 입력은 Traditional과 Fast DDS의 set_int32_value, set_int64_value, set_float64_value, set_byte_values 및 Modern value를 쓴다. 중첩 구조는 loan_value와 return_loaned_value로 접근한다. 생성 비용은 팩토리 준비와 객체 소멸을 제외한다.

IDL 파일 열기부터 공통 XTypes 파서와 각 빌더를 포함한다. 벤더 자체 IDL 파서 속도로 해석할 수 없다. 직렬화 호출은 구현별 코덱이다. 정적은 LE 본문, 동적은 헤더 포함이다. Cyclone의 동적 타입 생성과 등록을 분리하고 대응하는 DynamicData 값 입력은 공란으로 둔다. 기존 Block 1 MiB 런타임 기술자 본문은 별도 표시한다. 전송 계층과 전체 DDS write/take는 제외한다.

## DCR-826 · UMAA 네 토픽 공통 IDL

UMAA 6.0의 DateTimeReportType, HeartbeatPulseReportType, CommsChannelSystemTimeReportType, CommsChannelPowerReportType을 추가한다.

Actions 작업 사본에서 해시가 고정된 594개 IDL 자료의 토픽 문자열을 확인하고 네 루트와 의존 구조체를 추출한다. typedef의 기본형과 배열 차원을 풀고 기본 APPENDABLE을 명시한다. 모듈, 어노테이션, 멤버 ID, 순서, 16바이트 ID 및 parentID, 시각과 전력 값을 보존한다. 벤더별 IDL 수정은 없다.

정적 4개 구현의 본문과 동적 3개 구현의 본문을 대조한다. XCDR1 정렬 패딩과 구현별 캡슐화 헤더는 본문 비교에서 제외한다. 서로 다른 두 입력의 getter와 수신 결과도 확인한다. 원본 파일 트리 파싱, 별칭 이름 보존, optional 및 union 성능은 이 네 표본 범위에 포함하지 않는다.

## DCR-827 · 동일 러너 정적·동적 벤더 성능 기준선

umaa-vendors 전용 범위에서 같은 IDL 해시와 CPU를 확인하고 정적 시험 후 동적 시험을 순차 실행한다.

XTypes R2.3 verification의 umaa-vendors 범위를 사용한다. Release와 C++17로 빌드하고 같은 Ubuntu 24.04 작업의 고정 CPU에서 5회 측정한다. static.md와 access.md는 프로세스별 평균의 중앙값을 제공한다. 정적 11표본, 동적 20표본, XCDR1과 XCDR2를 구분한다. 기존 SDK, 생성기, 정적 바이너리, ccache 키를 유지하되 공통 입력 파일이 변경되면 바이너리를 재생성한다. 이전 커밋과의 paired 비교는 generated-bindings 범위에 남긴다.

DCR-823의 공식 XSD 검증은 사용자 결정으로 보류한다. DCR-824는 미착수이다. 검증용 브랜치를 생성하지 않는다. DCR-827 결과는 사용자가 확인하며 성능 우위는 미정이다.

## DCR-795 동적 C++ 매핑 비교

동일한 Telemetry.idl을 읽어 14개 루트에서 Traditional과 Modern 타입을 독립적으로 만든다. TrackData는 이력 0·10·100개로 구분해 총 16개 입력을 비교한다. 기존 xtypes_dynamic은 Traditional을 의미하며 Modern은 xtypes_modern으로 기록한다.

|측정 구간|Traditional|Modern|
|---|---|---|
|파일 열기부터 타입 생성까지|create_type_w_document_from 및 build|TypeProvider::load_type_from_document|
|준비된 표본에 값 입력|set_int32_value 등과 set_byte_values|DynamicData::value(id, 값)|
|중첩 구조체와 배열|loan_value 및 return_loaned_value|loan_value 및 return_loaned_value|
|직렬화·역직렬화|TraditionalDynamicCodec|ModernDynamicCodec|

두 매핑이 공유하는 네이티브 코덱은 같은 XCDR1·2 LE 프로필과 4바이트 헤더를 사용한다. 매핑별 데이터 객체는 독립적이다. 순서를 표본·회차별로 교대한다. 송수신 객체 준비와 이력 길이 설정은 구간 밖이다. 입력 값과 복원 값, 두 매핑의 직렬화 바이트를 측정 후 검사한다. 1 MiB XCDR2 본문은 각 매핑에서 헤더를 뺀 결과와 대조한다.

Modern의 vector<uint8_t>는 IDL octet과 uint8이 같은 C++ 저장 타입을 사용하므로 이미 찾은 블록의 선언 종류로 분기한다. Boolean 등 다른 종류는 허용하지 않는다. Traditional의 명시적 Byte·UInt8 구분도 유지한다.

bindings-then-vendors는 바인딩 회귀 시험과 로컬 응용 경로 성공 후 벤더 측정을 실행한다. 벤더 결과는 5회 평균값의 중앙값이다. access.md 및 access-comparison.csv의 M/T가 1 미만이면 Modern이 더 빠르다. Cyclone 동적 기술자 CDR과 DynamicData를 구분한다. 정적 매핑별 비교는 static.md에 유지한다.

## DCR-794 정적 매핑 비교

같은 Telemetry.idl에서 XTypes Traditional(공개 멤버), XTypes Modern(접근자), Fast DDS-Gen, Cyclone idlc를 별도 프로세스로 생성·측정한다. 7종 입력 × 두 XCDR 버전 × 네 구현 × 5회로 280행이다. 실행 순서를 회차마다 회전하고 매 회차 LE 본문이 일치해야 한다. static.md 한 표의 각 칸은 필드 입력 / 직렬화 / 역직렬화 순으로 프로세스 평균의 중앙값(ns)을 표시한다. 동적 API 비교는 access.md에서 별도로 해석한다.

## 2026-12-29 · DCR-791 · DynamicData 필드 조회 중복 제거와 Cyclone 동적 타입 비교

스칼라 설정 시 타입 변환과 저장에서 같은 구조체 멤버 위치를 두 번 찾았다. 기존 Cyclone 측정에는 실제 런타임 타입 생성 비용이 없었다. 한 setter 호출 안에서만 검증한 뷰와 구조체 슬롯을 재사용하고 쓰기 권한·깊이·리비전·값 검사는 유지한다. 공통 파서 결과에서 Cyclone C API로 타입을 구성하고 등록·기술자 생성은 별도 계측한다. generated-bindings는 생성기 검증, 바인딩 기능시험, 정적 비교, 동적 비교 순서다. DCR-790과 이번 실행의 결과 확인은 사용자 담당이다. 

### 동적 타입 측정 경계

- 동일한 파일을 읽고 XTypes 파서로 분석한 후 각 벤더의 타입 빌더를 호출한다. 예열 1회 이후 11회 평균을 5개 프로세스에서 구해 중앙값을 표시한다. 이 수치는 독립적인 IDL 파서 성능이 아니다.
- Cyclone은 참여자 생성을 제외한다. dds_dynamic_type_create와 dds_dynamic_type_add_member에 IDL 멤버의 이름, ID, 키, 원소와 경계를 전달한다. 배열 및 시퀀스의 기술자 이름은 부모와 필드명으로 만든다. 타입 등록과 토픽 기술자 생성은 마지막 타입에 한해 프로세스당 한 번 별도 측정한다. 타입 식별자 동일성을 전제로 하지 않는다.
- Block 1 MiB의 XCDR2는 기존 생성 기술자와 새 런타임 기술자를 나란히 측정한다. 동일 내용의 바이트 배열을 사용하며 헤더 없는 CDR 본문과 수신 결과를 모두 대조한다. 표준 DynamicData setter와 프레임 API가 없는 Cyclone 칸은 비워 둔다.
- 정적 비교는 static.md, 동적 비교는 access.md 및 access-comparison.csv에 남긴다. 같은 작업에서 차례로 측정하되 캡슐화와 API가 다른 결과는 합산하지 않는다.

## 2026-12-29 · DCR-790 · 고정 바이트 배열의 직접 수신

DCR-789 실행 52463830893 성공. XCDR2 Block 1 MiB 수신 94.14 µs에서 임시 객체 할당·초기화와 배열 이동 대입에 따른 복사가 발생한다. FINAL 단일 필수 1차원 uint8_t 배열에 한해 생성 스키마로 판별한다. 버전·엔디언·길이·상한 확인 후 한 번만 복사한다. 다른 타입은 기존 후보 수신을 유지한다. 양쪽 매핑에서 잘린 입력, 긴 입력, 빈 입력 실패 후 대상 전체를 확인한다. 

## 2026-12-29 · DCR-789 · 세 생성기 공통 IDL의 PositionData 타입명

DCR-788 실행 52462348714에서 Fast DDS-Gen이 선행 :: 한정자와 Position·position 이름 충돌을 거부해 측정 전에 중단됐다. 세 생성기에 동일한 Telemetry.idl을 전달한다. Bench 모듈 내부에서 PositionData를 직접 참조하고 Cyclone 생성 타입 사용처와 동적 스키마 이름 검사도 갱신했다. position 필드명, 키, 멤버 순서, 이력 상한 100과 전송 레이아웃은 유지한다. 타입명이 바뀌므로 기존 Complete TypeObject의 식별자와 같다고 가정하지 않는다. static-vendors만 재실행한다.

## DCR-788 · 생성 코드 기반 정적 성능 비교

Actions의 static-vendors 범위는 vendors/Telemetry.idl 한 파일을 수정 없이 Python Modern C++ 생성기, Fast DDS-Gen 4.3.0, Cyclone idlc에 전달한다. 이름 충돌을 피하기 위해 실행 파일을 구분한다. XTypes TypeSupport, Fast DDS-Gen이 생성한 CdrAux와 Fast CDR, Cyclone C 생성 descriptor와 dds_stream을 사용한다. 정적 코덱 비용을 비교하며 DDS 엔티티, 네트워크, 캡슐화, IDL 생성 시간은 포함하지 않는다. 이전의 수동 필드 나열 방식과 결과를 합산하지 않는다.

Block 64·1024·65536·1048576바이트와 TrackData 이력 0·10·100건을 XCDR1·2 LE로 측정한다. 입력은 준비된 배열 복사 또는 생성 필드 접근이며 입력·수신 객체를 재사용한다. 송신은 새 출력 버퍼를 사용하는 각 구현의 경로다. XTypes는 수신 성공 후 후보를 이동하므로 그 비용도 포함한다. Cyclone의 이력 입력은 호출자가 준비한 고정 저장소를 쓴다. 8회 준비 후 구간별 평균을 구하고 실행 순서를 순환해 5회 중앙값을 ns 단위로 한 표에 기록한다. 회차별 왕복 및 정렬 패딩을 제외한 세 본문 비교가 모두 성공해야 static.md를 발행한다. GitHub 공유 러너의 수치는 참고용이다.

## 2026-12-29 · DCR-782 · 캡슐화 식별자 검사 수정

[DCR-781 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52452315841)에서 생성 타입 및 PSM 시험 통과 후 Block 1 MiB XCDR2 헤더 검사 실패, 벤더 생략. set_byte_values 33.7722 µs는 미완료 실행 참고치다. Table 39와 Table 60의 PLAIN XCDR2 LE 식별자를 분리했다. 응용 성공 후 벤더 순차 실행 대기. B28 IN_PROGRESS, B18 유지, B32 HOLD, 제품 NO-GO.

DCR-781에서 후행 패딩 제외를 위해 Table 39를 선택하면서 RTPS 식별자 검사를 유지한 것이 원인이다. [고정 Core 소스](https://github.com/ryudegel/dds-cdr/blob/508825bf92277186a66655f4fc8790d3aca422ed/src/Encapsulation.cpp)에 따라 XTypes는 0x0011과 0인 옵션 두 바이트를, Fast DDS는 0x0007을 검사한다. XCDR1은 양쪽 0x0001이다. 길이 대조 및 각 구현의 역직렬화와 필드 검증을 유지한다. 각 경로의 4바이트 헤더 포함 성능 비교이며 서로 다른 문맥의 헤더를 교환하지 않는다. 제품과 Core 변경 없음.

## DCR-781 · 같은 페이로드 범위와 표준 입력 API

- [DCR-780 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52435776820)에서 1 MiB set_byte_values 평균은 9.213 ms였다. 벤더 실행은 Telemetry XCDR1 직렬화 행까지 기록했다. 기존 오류는 검증 단계가 구분되지 않았다. 마지막 Boolean 뒤 RTPS 패딩 3바이트가 있는 CoreTable60과 Fast DDS의 패딩 전 길이를 비교하던 조건을 수정한다. 양쪽 모두 4바이트 헤더와 본문까지만 측정하며 크기·표현 검사와 수신 값 검증을 유지한다. 실패 시 단계와 길이 차이를 구분한다.
- OMG DDS-XTypes 1.3 Annex C의 long은 set_int32_value, octet 배열은 set_byte_values를 호출한다. 고정 Byte 블록은 모든 8비트 값이 유효하다. 기존 저장소에 복사하기 전에 타입·크기·전체 작업 예산을 확인하고 성공한 경우에만 기존 바인딩이 revision을 갱신한다. Boolean, UInt8, 시퀀스 등 다른 경로는 유지한다. psm_dynamic_codec_test에 경계값·잘못된 길이·타입 불일치·실패 후 보존·재입력을 추가했다.
- Actions 요약과 access-comparison.csv는 한 표에서 XTypes, Fast DDS, Cyclone DDS를 나란히 표시한다. 시간비는 XTypes 시간 ÷ 해당 벤더 시간이다. 필드 입력은 표현 버전과 독립이다. 1 MiB XCDR2는 Fast DDS와 동일한 DynamicData 호출을 비교한다. Cyclone은 같은 표에 별도의 본문 참고 행으로 표시한다. XTypes의 기존 바인딩과 Cyclone idlc 기술자 및 CDR 스트림에서 헤더 없는 동일 본문을 처리하고 모든 바이트를 검사한다. Cyclone 직접 입력을 DynamicData로 간주하지 않는다.

## DCR-780 · IDL 응용 시험 기준

기존 NativeData 직접 입력, Fast CDR 및 Cyclone 내부 스트림 시험은 병목을 찾는 용도로 유지한다. 응용에서 쓰는 필드 접근과 바인딩 비용이 빠지므로 새 결과와 합산하지 않는다. [공통 원본](vendors/Telemetry.idl)을 기준으로 생성 타입과 DynamicData를 구분한다. DDS 전송 계층의 DataWriter.write 및 DataReader.take 지연은 포함하지 않는다.

|단계|측정 범위|단위|
|---|---|---|
|1. idl_to_type|실제 파일 열기, 전체 내용 읽기, IDL 파싱, 이름으로 선택한 타입의 빌드 완료까지. 타입별 1회 준비 후 11회 평균. OS 파일 캐시 유지|ms/타입|
|2. set_fields|미리 준비한 두 입력을 번갈아 재사용 샘플에 대입. 정수·문자열·실수·Boolean setter, 바이트 배열 일괄 입력, 중첩 loan과 반환 포함|ns/샘플|
|3. serialize|입력이 완료된 샘플에서 4바이트 캡슐화 헤더 포함 페이로드 생성. XCDR1과 XCDR2 개별 측정|ns/샘플|
|4. deserialize|같은 구현이 생성한 페이로드를 독립 수신 객체에 복원. 모든 값과 이력 길이의 getter 검증은 측정 후 수행|ns/샘플|

- XTypes는 Traditional C++ preview의 문서 로딩 확장과 build, DynamicDataFactory, 표준 매핑의 set/get 및 loan_value, return_loaned_value를 사용한다. 직렬화와 역직렬화는 기존 DataCodecAccess를 통해 DynamicTypeSupport를 호출한다. 바인딩 내부 연결 함수와 생성 옵션은 표준 공개 DDS API로 간주하지 않는다.
- Fast DDS는 동일한 XTypes IDL 파서로 해석한 선언을 DynamicTypeBuilder에 전달한다. 따라서 1단계는 공통 파서를 포함한 준비 비용이다. Fast DDS 자체 파일 로더의 독립 성능을 뜻하지 않는다. 이후 DynamicDataFactory와 동일한 필드 API 및 DynamicPubSubType을 사용한다. 송수신 객체 생성과 바인딩, Fast DDS 버퍼 준비는 시간에서 제외한다. 양쪽 모두 재사용 상태에서 측정한다.
- Telemetry, Record 1·8·9·32·128, GNSS, IMU, 배터리, 고정 배열 64 B·1 KiB·64 KiB·1 MiB, TrackData 이력 0·10·100개를 사용한다. TrackData 타입 생성은 한 행으로 공유하며 이력 길이는 준비 단계에서 설정한다. XTypes는 준비 중 resize 확장을 사용하고 Fast DDS는 첫 입력에서 이력을 채운다.
- 생성 타입은 제품 코드 생성기와 Cyclone idlc의 실제 Record·센서 필드 대입 및 읽기만 별도로 표시한다. 이 시험에서 Cyclone의 동등한 DynamicData 호출은 제공하지 않는다. 직접 Core 호출로 TrackData 정적 경로를 대체하거나 Fast CDR 수치를 Fast DDS 정적 결과에 넣지 않는다.
- 단계 2~4는 4개 예열 배치 이후 101개 배치의 평균이다. 응용 실행 1회 검증 후 벤더 실행은 5회 평균값의 중앙값을 표시한다. access_report.py가 중복·누락·표본 수와 유한 양수 여부를 검사한다. Actions 요약 및 access.md, access-*.csv, revisions.txt에서 확인한다.

[DCR-779 검증 결과 및 TrackData 측정표](TrackData_DCR779.ko.md)

## DCR-779 · 공통 IDL과 TrackData

세 구현의 타입 선언 원본은 [Telemetry.idl](vendors/Telemetry.idl) 하나다. 기존 Telemetry, Record1/8/9/32/128, GnssFix, Imu6, Battery12, Block 네 종류에 Position 및 TrackData를 추가했다. CMake는 같은 파일의 텍스트와 SHA-256을 실행 파일에 포함한다. 실행 시 해시를 stderr에 기록한다. 타입 준비는 측정에서 제외한다.

- XTypes는 IdlTypeParser가 파싱한 Bench 모듈의 TypeRef를 사용한다. Fast DDS는 해당 선언의 이름, ID, 키, must_understand, 자료형, 차원과 상한을 따라 DynamicTypeBuilder로 생성한다. 두 경로에서 같은 파싱 결과를 사용하므로 독립적인 IDL 파서 간 비교는 범위 밖이다.
- Cyclone idlc는 같은 원본에서 C 타입과 기술자를 생성한다. Telemetry 및 Record·센서의 런타임 비교는 생성된 타입을 등록한 뒤 TypeInformation에서 로컬 기술자를 얻는다. TrackData는 생성된 C 기술자를 사용한다. 정적 Telemetry와 Block은 기존 정적 및 Fast CDR 비교를 유지한다. 벤더 실행의 정적 Telemetry는 생성된 C 타입을 공유한다. Block은 IDL의 octet 배열 크기와 원소 종류를 확인한다.
- TrackData는 키, 64비트 시각, 상한 64 문자열, 중첩 Position, 실수 배열 두 개, Boolean과 최대 100개의 Position 이력을 갖는다. 합성 데이터 8행, 이력 0/10/100개, XCDR1·2 각각 101배치의 평균을 5회 측정해 중앙값을 비교한다. 8자 이름을 사용하므로 본문 크기는 XCDR1에서 84+24N, XCDR2에서 84+20N 바이트다. 전자는 8바이트 정렬, 후자는 복합 시퀀스 DHEADER를 포함한다.
- Fast DDS와는 4바이트 헤더 포함, Cyclone과는 bare 본문으로 비교한다. Cyclone의 직접 필드 대입과 왕복은 참고치다. 각 벤더의 출력은 XTypes로도 읽어 전체 필드와 이력 길이를 대조한다. 네트워크 전송이나 양방향 상호운용 인증은 범위 밖이다. 기존 집계에 합산하지 않고 matrix.md에 별도 표시한다.

## DCR-777 · 고정소수점 응용 표본

기존 Record 및 Block 측정 뒤에 실제 장치 형식을 모사한 합성 표본 세 종류를 추가했다. 실측 로그가 아니다. 단위가 다른 센서값을 순서대로 signed Int32 필드에 넣는다. GnssFix는 위경도(10⁻⁷도), 고도(mm), 속도(mm/s), Imu6은 가속도 3축(mg)과 각속도 3축(0.001도/s), Battery12는 셀 12개의 전압(mV)이다. 32행을 측정 전에 만들며 각 API가 같은 행을 읽는다. 벤더는 같은 필드 순서와 ID의 Record 기술자를 쓴다. 음수의 예상 바이트는 unsigned 변환 후 확인한다. 별도 표에서 XCDR 버전당 Fast DDS 12건과 Cyclone 6건을 집계하고 Cyclone 직접 대입과 왕복 6건은 참고용으로만 표시한다. 이전 56건 집계는 보존한다.

# 응용 프로그램의 XTypes 호출 시간

GitHub Actions에서 변경 범위에 따라 시험을 선택한다. 두 경로 모두 활성 브랜치 HEAD와 B27 판정을 확인한다.

- 응용 시험(application, 수동 실행 기본값)은 verify-app-r23-<전체 SHA> 브랜치 생성으로도 시작할 수 있다. Ubuntu Release에서 generated_static_consumer와 psm_dynamic_codec_test로 생성된 정적 코드와 두 C++ 동적 바인딩을 확인한 후 성능을 측정한다.
- 전체 시험(full)은 verify-r23-<전체 SHA> 브랜치 생성으로도 시작할 수 있다. Linux와 Windows의 archive ON/OFF 네 구성과 Shapes가 모두 통과해야 성능을 측정한다. 공통 코드, 직렬화 형식, 공개 API, 플랫폼 또는 패키징 영향이 넓거나 불확실하면 이 경로를 사용한다.
- 국소 변경은 영향받는 시험을 우선 실행한다. 응용 시험만으로 해당 변경을 검증할 수 없고 별도 검증이 어려우면 전체 시험을 선택한다. 문서만 바뀌면 CI를 생략할 수 있다.

실행 요약과 application-latency-linux 아티팩트의 CSV에 결과가 남는다. revisions.txt에 프로젝트와 Core 커밋, CPU, 컴파일러 정보를 기록한다.

FINAL Telemetry의 int32 id, int64 ticks, boolean active를 순서대로 사용한다. XCDR1과 XCDR2 little endian bare payload를 정적 구조체와 DynamicTypeSupport로 처리한다. 측정 전후에 두 경로의 바이트 일치와 복원된 세 값을 확인한다.

| phase | 1회 작업 |
|---|---|
| set_3_fields | 구조체 대입 또는 미리 만든 selector로 NativeData::write 3회. 세 필드 합계 |
| serialize | 준비한 샘플을 벡터에 직렬화 |
| deserialize | 준비한 바이트를 기존 수신 샘플에 정확히 역직렬화 |
| round_trip | 필드 입력부터 역직렬화까지 한 루프에서 측정 |

예열과 본 측정 모두 256개 샘플에 각각 독립적인 OperationBudget을 준비한다. 한 샘플의 round_trip에서는 입력부터 역직렬화까지 같은 예산을 사용한다. 실패하면 버전, API, 측정 단계, 묶음 번호, 샘플 번호와 남은 steps, items, depth, bytes를 로그에 기록하고 종료한다.

타입 생성, 샘플 준비와 작업 예산 초기화 시간은 제외한다. 내부 복사, 예산 차감, API 내부 할당은 포함한다. 256회씩 4묶음을 예열한 후 101묶음을 steady_clock으로 측정한다. mean_ns는 샘플당 평균 나노초, batch_p50_ns 등은 각 묶음의 샘플당 평균 분포다. 개별 요청의 최악 지연은 알 수 없다. samples_per_s는 초당 처리 건수다.

공유 러너의 작은 고정형 샘플 기준이다. 네트워크 전송과 DDS 미들웨어 큐는 제외한다. 가변 길이·대용량 데이터 및 실제 배포 장비의 B32 성능 판정은 별도로 진행한다.

## 벤더 비교와 성능 목표

워크플로에서 vendors를 선택하거나 verify-vendors-r23-<전체 SHA> 브랜치를 생성한다. Ubuntu Release의 동일 프로세스에서 7개 경로를 측정한다. Fast-CDR 2.3.0, Fast DDS 3.2.2, Cyclone DDS 11.0.1의 SHA는 워크플로에 고정했다. 기본 빌드와 제품 배포에는 벤더 의존성이 없다.

|우리 경로|비교 대상|범위|
|---|---|---|
|static|Fast-CDR 직접 필드 처리, Cyclone idlc 생성 타입|FINAL bare, 각 벤더와 개별 비교|
|dynamic_framed|Fast DDS DynamicData와 DynamicPubSubType|멤버 ID 접근과 4바이트 헤더 포함. XCDR2 헤더의 표현 ID 규칙은 서로 다르므로 본문만 대조|
|dynamic|Cyclone 런타임 타입에서 생성한 descriptor와 CDR stream|bare 코덱 비교. Cyclone의 필드 입력은 고정 C 레이아웃에 직접 대입하므로 필드 입력과 왕복은 참고치|

목표는 각 표현과 단계에서 우리 샘플당 시간이 비교 가능한 모든 벤더보다 짧은 것이다. 같은 CI 실행에서 5회 측정한 평균 시간의 중앙값으로 각 상대와 비교한다. 우리 시간 / 상대 시간 < 1일 때만 faster로 표시한다. 동률은 미달이다. 플랫폼 변동이 있으므로 한 번의 결과로 우위를 확정하지 않는다. 목표 미달은 수치로 남기고 기능 실패와 구분한다. 5개 CSV, 비교표, CPU와 컴파일러 및 리비전은 vendor-comparison-linux에서 확인한다.

타입 생성과 참여자 등록은 측정에서 제외한다. 세 필드 값과 XCDR1 정렬 간격을 제외한 기준 본문을 검사한다. 송신은 새 출력 버퍼를 사용하고 수신은 기존 표본을 재사용한다. Fast-CDR과 Cyclone에는 고정 크기를 미리 알려 주고 우리 Static은 API 내부 크기 계산까지 포함한다. Cyclone은 자체 생성한 고정형 입력만 읽으며 외부 데이터의 별도 정규화 비용은 포함하지 않는다. 네트워크를 통한 DDS 송수신 시험이나 전체 타입에 대한 상호운용 인증은 포함하지 않는다.

### #92 빌드 재사용 (DCR-921)

XTypes R2.3 verification에서 `replay-92`와 `quick`을 선택하면 Linux와 Windows에서 각각 #92의 ZIP을 받고 정적·동적 8쌍을 병렬 작업으로 실행한다. 두 OS의 결과는 `replay-92-<OS>-<attempt>`로 분리한다. 다른 프로필, 반복 횟수와 시험 인자도 동일하게 적용된다. 수동 실행의 기본 프로필은 release이므로 퀵시험은 quick을 명시한다.

실측 대상은 #92의 e2164a62와 59d09176이다. 현재 체크아웃은 실행기와 보고서에 사용한다. 제품 변경 후 새 빌드가 필요하면 기존 vendor-builds 또는 both-vendors를 사용한다. #92는 캐시 쓰기가 거부됐으나 두 아티팩트는 업로드됐다. 만료 예정일은 2027-03-31이다. 다운로드 실패, ZIP 해시 또는 내부 파일 검증 실패 시 재빌드 없이 종료한다. Quick은 진단용이며 릴리즈 판정용 80쌍을 대체하지 않는다.

### #92 런타임 의존성 및 OS별 재실행 (DCR-922)

`replay_os`는 both, linux, windows 중 선택한다. #93 Linux는 정적 8쌍을 완료한 후 첫 동적 실행에서 Fast DDS의 libfoonathan_memory.so.0.7.3 로드에 실패했다. libtinyxml2.so.10도 외부 의존성이므로 두 패키지를 함께 준비한다.

Linux에서는 #92 환경에 맞춘 Ubuntu 24.04 amd64 원본 deb 두 개를 GitHub Actions 아티팩트 `vendor-92-noble-amd64-v1`에 90일간 보관한다. 이후 실행에서 아티팩트를 먼저 조회하며 Ubuntu 패키지 색인의 SHA256과 일치할 때만 사용한다. 없거나 만료되면 고정 버전을 APT로 받고 검증 후 새로 보관한다. 압축을 작업 디렉터리에 풀고 시험 자식 프로세스에만 라이브러리 경로를 추가한다. #92 ZIP의 만료일과 바이너리는 그대로 유지한다.

측정 전 Linux는 ldd 결과와 종료 코드를 함께 확인하고 Windows는 Visual Studio dumpbin으로 의존 DLL을 재귀 검사한다. 누락 시 첫 정적 측정 전에 중단한다. 이 검사는 실행 시점에 선택적으로 로드하는 플러그인의 기능 시험을 대체하지 않는다.
