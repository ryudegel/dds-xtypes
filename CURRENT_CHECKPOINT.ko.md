## 2027-01-02 · DDS XTypes v2.4.0-rc.1 · B55

[후보 변경 근거와 B56·B57 실행 방법](design/r2_4/B55.ko.md) · [B54 수정](design/r2_4/B54.ko.md) · [B53 성능 기준](design/r2_4/B53.ko.md)

후보 브랜치는 `release/xtypes-v2.4.0-rc.1`이다. 개발본 05f66974와 main 783cd290을 통합하고 DDS CDR cc73df35를 고정했다. B54 Clang 후속 두 건 통과와 후보 전체 검증을 구분한다. B56 full과 B57 both-vendors는 동일한 40자리 후보 SHA로 별도 수동 실행한다. 두 시험은 결과 대기 중이다. B06 Bitset 샘플 전송과 B33 최종 승인을 보류한다. 독립 검토는 면제했다. B58 베이스라인과 main 병합은 미확정이다.

### 이전 기록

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

## 2026-12-24 · B27 중간 체크포인트 DCR-695

소스 b2e07dd615c681e1c700dc471152207de7f8a505. DCR-686~694 커밋 완료. [DCR-685 미결 124건 원장](design/r2_3/B27_DCR685_OPEN124.tsv) 63건 기록, 다음 GEN부터 61건 기록 및 전체 함수·제품 원장 갱신. B27 PARTIAL, AR-008 PARTIAL, 009b HOLD, 제품 NO-GO. 빌드·시험·CI NOT RUN.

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

## 2026-12-23 · DCR-610~620 · B05 및 B07~B10

코드 HEAD 79c575f9fc1080b01e4508afa750503799d75d7a. [후속 검토](design/r2_3/B05_B10_DCR597_FOLLOWUP.ko.md), [상태 원장](DEVELOPMENT_BATCH_STATUS.tsv). 정적 external 보유와 고정 배열 변환, Map ID, 양 PSM 원소 설명자와 Float128 수치 변환, optional 변경분 저장, 중첩 키, 복합 값 생성, 전체 교체 비용 및 문자열 Map 키 실패 처리 반영. B05와 B07~B10 PARTIAL. 사용자 결정에 따라 B06 HOLD 및 XTypes 1.3 Bitset sample Unsupported 유지. B27 구현 판정 전 빌드·시험·CI 금지. AR-008 PARTIAL / 009b HOLD / NO-GO / 32건 PENDING.

## 2026-12-22 · DCR-607~609 · B06 HOLD

사용자 결정으로 XTypes 1.3 유지, XCDR1/2 Bitset 샘플 전송 미지원(Unsupported), B06 보류. B05 및 B07~10은 PARTIAL로 계속 진행한다. [원장](DEVELOPMENT_BATCH_STATUS.tsv) 및 [보고서](design/r2_3/B05_B10_DCR597_FOLLOWUP.ko.md). 코드 HEAD 5e4dc71ce41b1c8f84c453c8986a0399514e1472. Union enum default 복합 분기와 수신 scratch 총한도 반영. B27 전 실행 금지 유지.

## 2026-12-22 · DCR-597~606 · B05~B10 추가 구현

코드 HEAD 8493502cf44b63a7a0c7c5e3b86cc207b8e3e03b. [커밋별 변경과 종료 조건](design/r2_3/B05_B10_DCR597_FOLLOWUP.ko.md), [상태 원장](DEVELOPMENT_BATCH_STATUS.tsv). B05 변경분 journal 및 enum 인덱스, B07 소유 external 키, B08/B09 중첩 복구와 재귀 경로, B10 대여 비교·승격·Union·Map 예약 반영. B06 sample wire는 DDSXTY15-5 관련 표현 근거 미확정으로 Unsupported. B05~10 PARTIAL, B11~27 OPEN, B28~33 HOLD. B27 전 실행 금지, AR-008 PARTIAL / 009b HOLD / NO-GO / 독립 32건 PENDING.

## 2026-12-22 · DCR-594~596 · B05~B10 잔여 구현

원격 코드 HEAD 2745be4b25c9b44778c3a90f43c8ebe058bbbb6c. [구현·잔여 보고서](design/r2_3/B05_B10_IMPLEMENTATION_20261222.ko.md), [상태 원장](DEVELOPMENT_BATCH_STATUS.tsv). B08/B09의 compound collection/union branch, enum collection 및 enum/text map USE_DEFAULT, reader-only compound 선언 default 전파를 보완했다. 기존 strong/delimitedㆍwriter exact decodeㆍ단일 checked stage commit 유지. B05~10 모두 PARTIAL, B11~27 OPEN, B28~33 HOLD. B27 전 실행 금지. AR-008 PARTIAL / 009b HOLD / NO-GO / 독립 32건 PENDING. 신규 fixture는 미실행.

## 2026-12-20 · DCR-588~593 · 공식 B05~B10 재개

원격 코드 HEAD 15b01b38d88f6f83d606beafaa1951799aafec66. [배치별 실제 변경 및 잔여](design/r2_3/B05_B10_IMPLEMENTATION_20261220.ko.md), [상태 원장](DEVELOPMENT_BATCH_STATUS.tsv). B05~B10 모두 PARTIAL에서 계속 관리한다. 구현 소스 커밋 6개, 신규/보완 fixture 미실행. 일반 journal, Bitset sample wire, 외부 수명 및 일반 복합 진화, PSM 격차 남음. B27 구현 완료 전 빌드·시험·CI 금지. AR-008 PARTIAL / 009b HOLD / NO-GO, 독립 32건 PENDING.

## 2026-12-17 · 공식 B01~B33 배치 기준

[배치 계획](DEVELOPMENT_BATCH_PLAN.ko.md) 및 [상태 원장](DEVELOPMENT_BATCH_STATUS.tsv)을 개발 재개 시 우선 참조한다. DCR-586은 공식 B05, DCR-587은 공식 B06/B07로 재분류한다. 과거 이력 보존. B05~B10 잔여 구현 계속. B27 구현 완료 전 실행 금지 유지.

## 2026-12-17 · DCR-587 · B07–B08 · AR-P0-02 / P2-12

Native graph의 owning primitive/text/enum/bitmask external 멤버·branch·element를 허용한다. external map key 및 compound, 원격 schema와 이종 external 변환은 제외한다. Annex B CommonBitfield 검증을 schema·import·Minimal에서 공유한다. OMG DDS-XTypes 1.3 §7.4 규칙 29–30은 APPENDABLE에 해당한다. Bitset sample의 폭·정렬 근거 미확정으로 XCDR1/2는 계속 Unsupported. Boolean을 UInt8로 바꾸지 않는다. 008 PARTIAL / 009b HOLD / NO-GO. 빌드·시험·CI 미실행.

## 2026-12-17 · DCR-586 · B05–B06 · DAT

후손 회수 때 빈 꼬리는 즉시 제거하고 내부 구멍은 기존 append 압축으로 재사용한다. 용량은 유지한다. stage의 발급 하한은 StorageState에 보존하고 begin/commit에서 후퇴를 거부한다. abort·clear 후 ID 재사용 방지 사례를 추가했다. 기존 단조 ID와 복제 후보 방식 유지. generation-slot free chain 및 변경분 journal 전환은 미완이다. 008 PARTIAL / 009b HOLD / NO-GO. 빌드·시험·CI 미실행.

## 2026-12-17 · DCR-585 · B04 · AR-P1-02

GraphSizer와 GraphMaximum이 AggregateFrame, size_field, size_parameter, check_extent를 공유한다. optional, mutable, union의 원점·헤더·길이와 sentinel 및 DHEADER 종료 검사를 통합했다. 실측은 실행 한도와 실제 presence, 최대 증명은 선언 bound와 도달 가능한 branch를 사용한다. Unknown/Unbounded/Exact 구분과 prefix/exact/framed 발행 경계는 유지한다. Entry::collection_form은 측정·최대와 RX 사전 검사에서 공유한다. Core가 검증한 count를 callback 전에 제공하지 않아 비기본형 collection의 사전 검사 및 Core 재독은 유지한다(DCR-578). optional absent/present 실측 대조 사례 추가. dds-cdr 기준 변경 없음. 다음 B05 DAT 회수. 008 PARTIAL / 009b HOLD / NO-GO. 구현 완료 전 빌드·시험·CI 미실행.

## 2026-12-17 · DCR-584 · B01–B03 · AR-P1-02

SampleExecutionPlan의 배타적 저장과 공통 bind를 TX/RX에 적용했다. primitive root와 FINAL은 visit_leaves에서 동일한 측정·송신·수신 본문을 사용한다. FINAL 컴파일 결과는 선언 순서와 주소를 보존하는 최적화 자료다. graph는 복합 타입을 순회하며 prefix/maximum과 별도 callback 예산을 유지한다. 기존 세 컴파일 입력 API를 유지하므로 단일 graph compiler로 전환한 것은 아니다. native_final_aggregate_codec_test.cpp에 재바인딩 실패 및 graph→FINAL→primitive 교체 사례 추가. 다음 B04 크기 정책 통합. 008 PARTIAL / 009b HOLD / NO-GO. 구현 완료 전 빌드·시험·CI 미실행.

## 2026-12-17 · DCR-583 · AR-P1-02 PARTIAL

PrimitiveBlockCodec::write_collection/read_collection으로 primitive root, flat FINAL member, graph collection의 DAT block 접근과 Core callback 연결을 공유한다. Graph는 element leaf와 컨테이너 limit/sequence를 별도로 전달한다. 입력 count와 extent 검증, stage 준비 및 오류 변환은 기존 위치를 유지한다. 중복 전달 callback 두 개 제거. 다음은 plan 저장과 바인딩 통합 및 그래프 전환 가능 범위 검토. 008 PARTIAL / 009b HOLD / 제품 NO-GO. 구현 완료 전 빌드·시험·CI 미실행.

## 2026-12-17 · DCR-582 · AR-P0-01 / P1-02 PARTIAL

기준 c0980db8. DynamicEncoder::measure_bound로 실측 및 송신 preflight를 연결하고 encode_atomic에 Core 버퍼·길이 검사·교환을 모았다. DynamicDecoder::decode_sample은 Core 예약, strict 입력 설정, exact 소진/prefix 진행, seal/commit 및 consumed 발행을 공유한다. 본문은 primitive 전용 후보 생성, FINAL 경로 순회, graph reader/writer를 유지한다. native_final_aggregate_codec_test.cpp에 FINAL/graph 양 버전·양 endian 교환 및 예산 부족, primitive/graph 잘림 후 값 보존 사례 작성. 실행 미확인.

경로별 잔여 계약: primitive/FINAL은 callback 0 및 guard 8, graph는 잔여 steps/items 각각 1/4 중 작은 값 및 guard 128. TX는 primitive의 count와 FINAL의 0을 쓰기 전 차감하고 graph는 크기 한도 확인 뒤 성공 시 차감한다. prefix/maximum은 graph 전용. 다음은 세 plan의 배타적 저장 및 바인딩과 primitive block 경로 정리. 실행 계획 단일화와 P0-02 일반 진화는 미완. 008 PARTIAL / 009b HOLD / 제품 NO-GO. 구현 완료 전 빌드·시험·CI 보류.

## 2026-12-17 · DCR-581 · AR-P0-01 / P0-02 / P1-02 PARTIAL

DynamicTypeSupport::bind_graph_receive에서 일반 graph 수신과 ReceivePlan의 writer decoder 생성·map admission·예상 encoding 결정을 공유한다. 기존 TX plan은 같은 layout에만 허용하며 명시 RX 없이는 수신할 수 없다. 이종 수신의 writer exact 검증 및 변환 순서는 유지했다. native_final_aggregate_codec_test.cpp에 RX 비활성 및 잘못된 map 재바인딩 후 기존 진화 계획 보존 사례를 작성했다. 다음은 primitive/flat FINAL과 graph의 실행 범위, prefix·maximum 및 예산 차이를 정리하고 동등한 경로부터 전환한다. 008 PARTIAL / 009b HOLD / 제품 NO-GO. 구현 완료 전 빌드·시험·CI 미실행.

## 2026-12-17 · DCR-580 · AR-P0-01 / P1-02 PARTIAL

DCR-578 2단계. DynamicCodec.hpp의 bare profile 유효성, 표현 일치, 한도 포함 완전 일치를 분리했다. DynamicTypeSupport.cpp prepare는 세 종류의 plan에 동일한 TX/RX 바인딩 순서를 사용한다. 같은 layout에서 동일 본문 profile(graph는 map 포함)이면 재컴파일 비용을 차감하지 않고 TX plan을 재사용한다. RX 실행 허용 및 frame 검사는 독립 유지한다. bare exact/prefix는 같은 profile 검사를 사용한다. native_final_aggregate_codec_test.cpp에 잘못된 RX의 기존 support 보존, 한도 불일치, BIG 수신/LITTLE 송신 사례를 작성했다. 세 실행 경로 자체는 남아 있다. 다음은 graph 수신·진화 바인딩 공통화 및 경로별 지원 차이 점검. 008 PARTIAL / 009b HOLD / 제품 NO-GO. 구현 완료 전 빌드·시험·CI 미실행.

## 2026-12-17 · DCR-579 · AR-P0-01 / P1-02 PARTIAL

[DCR-578 1단계](design/r2_3/AR_008_CDR_INTEGRATION.ko.md). DynamicCodec.cpp의 mutable_member_form으로 구조체 쓰기와 실측·최대 크기 헤더 선택을 공유한다. mutable_header_size는 Core calculator에 위임한다. union discriminator compact, branch sized 유지. collection_form과 size_collection_prefix로 배열·sequence·map 실측과 최대 증명에서 count와 DHEADER 본문 시작 위치를 공유한다. primitive bulk 및 실제 CollectionCodec IO, 별도 RX probe는 유지했다. 다음은 2단계 TX/RX profile 및 바인딩 중복 정리. 세 실행 경로 통합과 일반 진화는 OPEN. 구현 완료까지 configure/build/compile/link/install/test/CI/benchmark NOT RUN. 008 PARTIAL / 009b HOLD / 제품 NO-GO.

## 2026-12-17 · DCR-578 · AR-008 PARTIAL

[42계약 대조 및 다음 순서](design/r2_3/AR_008_CDR_INTEGRATION.ko.md). 1단계 mutable header 및 collection 규칙 공유부터 진행. 009b HOLD / NO-GO. 구현 완료 전 빌드·시험·CI 보류.

## 2026-12-17 — RFA-008 후속 / DCR-577

### DCR-577 · AR-P0-04 · PARTIAL

기준 `2f61b1e8d56dff587d9b6881a7d8ae2c5541df3a`. IDL의 인자 없는 확장성 marker가 빈 괄호를 남겨 유효한 enum 선언을 거부하던 경로를 수정했다. bare와 빈 인자 적용을 기존 BuiltinOccurrence와 enum resolver에 같은 값으로 전달하고 비어 있지 않은 인자 및 기존 enum 확장성 제한은 유지한다. @final()·@appendable()과 오류 시 이전 결과 보존 fixture를 작성했다. 변경 경로 `src/IdlTypeParser.cpp`, `tests/type_parser_boundary_test.cpp`. 다음은 src/IdlTypeParser.cpp의 enum/bitmask 정규 주석에서 확정된 적용 site와 실제 메타데이터 경계를 점검하는 것이다. 일반 IDL/XML annotation 적합성, AR-P0-03 광고 수명/endpoint 및 독립·실행 검증은 OPEN. 소스와 시험 코드만 변경. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. 독립 검토 PENDING, RFA-008 PARTIAL, 제품 NO-GO, 009b HOLD.

## 2026-12-17 — RFA-008 후속 / DCR-576

### DCR-576 · AR-P0-03 · PARTIAL

기준 `5f8c86f5b14d1ac8524160f8b4093ef36e2299fe`. 별개 native 노드의 Complete 해시가 같을 때 정규 본문 전체와 기존 Minimal 대응을 비교하고, Minimal 본문도 기존 검사를 통과해야 같은 wire ID를 재사용한다. 동일한 이름이나 해시만으로 합치지 않는다. 별개 노드와 공유 노드가 동일 광고 및 도메인별 단일 의존 레코드를 만드는 fixture를 추가했다. 변경 경로 `adapters/dds_cdr/OrdinaryTypeInformation.cpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. LOOK/REGISTRY 광고 pin은 닫힌 증거 단위의 erase·유지 장부와 endpoint 소유권을 요구하지만 현재 TypeLookupStore는 삽입/조회 전용이므로 이번 배치에서 연결하지 않았다. 다음은 잠금/수명 계약의 독립 승인 범위 확인 또는 Gemini P0-04의 이미 승인된 enum/builtin annotation 경로. SCC 광고 크기·RTPS·독립 및 실행 검증은 OPEN. 소스와 시험 코드만 변경. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. 독립 검토 PENDING, RFA-008 PARTIAL, 제품 NO-GO, 009b HOLD.

## 2026-12-17 — RFA-008 후속 / DCR-575

### DCR-575 · AR-P0-03 · PARTIAL

기준 `90c8592114fcf0b75b36daa6405435ea24817391`. 같은 로컬 카탈로그의 Complete ordinary 폐쇄 순회에서 검증한 정규 의존 bytes를 해당 해시와 크기로 광고용 지역 조회 후보에 보존한다. 개별 Complete 재인코딩·재디코딩을 제거하고 두 도메인 paired 검사, 외부 증거 재검증, 예산 및 저장·출력 원자성을 유지한다. 양쪽 의존 본문 전부의 저장 실패 보존과 같은 본문을 다른 광고 endian으로 다시 준비하는 fixture를 추가했다. 변경 경로 `adapters/dds_cdr/CompleteXcdr2Wire.hpp`, `adapters/dds_cdr/TypeObjectWire.cpp`, `adapters/dds_cdr/OrdinaryTypeInformation.cpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. 다음은 TypeDiscovery의 로컬 광고 수명·endpoint 경계다. 먼저 TypeLookupStore와 기존 LookupAdvertisementLease 승인 계약의 실제 구현/소비자 차이를 대조한다. SCC 광고 크기, 실제 RTPS 송출 및 독립·실행 검증은 OPEN. 소스와 시험 코드만 변경. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. 독립 검토 PENDING, RFA-008 PARTIAL, 제품 NO-GO, 009b HOLD.

## 2026-12-17 — RFA-008 후속 / DCR-574

### DCR-574 · AR-P0-03 · PARTIAL

기준 `b55887f445a12cb8ff759a9c97052cb3da39a36f`. 로컬 ordinary 광고에서 기존 Minimal 폐쇄 검사로 해시·크기가 확인된 의존 본문을 조회 저장 후보에 이동한다. 개별 Minimal 재인코딩·재디코딩을 없애고 두 도메인 투영, 기존 Complete 검증, 누적 예산과 저장/출력 원자성을 유지한다. 공유 Minimal ID의 하위 의존 본문까지 실제 조회 hash/extent와 저장 실패 상태를 대조하는 fixture를 확장했다. 변경 경로 `adapters/dds_cdr/OrdinaryWireEvidence.hpp`, `adapters/dds_cdr/MinimalXcdr2Wire.hpp`, `adapters/dds_cdr/TypeObjectWire.cpp`, `adapters/dds_cdr/OrdinaryTypeInformation.cpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. 다음은 CompleteXcdr2Wire::verify_ordinary 및 OrdinaryTypeInformation.cpp의 Complete 의존 본문도 동일한 검증 단계에서 재사용하는 범위다. 로컬 광고 lease/endpoint, SCC 광고 크기·RTPS 송출 및 실행·독립 검증은 OPEN. 소스와 시험 코드만 변경. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. 독립 검토 PENDING, RFA-008 PARTIAL, 제품 NO-GO, 009b HOLD.

## 2026-12-17 — RFA-008 후속 / DCR-573

### DCR-573 · AR-P0-03 · PARTIAL

기준 `e54c26031e9257b95b625dbce59d147c763a1603`. 동일 native projection 세션에서 바이트와 양쪽 카탈로그를 검증해 받은 ordinary root 증거를 TypeInformation의 paired 검사에 직접 전달한다. 재디코딩 두 회만 제거하고 투영·ID·크기 및 외부 카탈로그 재검증은 유지한다. Complete 이름만 다른 카탈로그를 원본 해시로 바꿔 넣어도 거부하고 기존 결과를 보존하는 fixture를 작성했다. 변경 경로 `adapters/dds_cdr/OrdinaryTypeInformation.hpp`, `adapters/dds_cdr/OrdinaryTypeInformation.cpp`, `adapters/dds_cdr/complete_xcdr2_test.cpp`. 다음은 OrdinaryTypeInformation.cpp의 광고용 개별 의존 seal 발급 비용과 TypeDiscovery의 로컬 광고 lease/endpoint 경계다. 본 배치에서 개별 의존 검증 비용은 유지했다. SCC 광고 크기·실제 RTPS 송출·독립/실행 검증 OPEN. 소스와 시험 코드만 변경. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. 독립 검토 PENDING, RFA-008 PARTIAL, 제품 NO-GO, 009b HOLD.

## 2026-12-17 — RFA-008 후속 / DCR-572

### DCR-572 · AR-P0-03 · PARTIAL

기준 `ea00a8d92c9b3c2f3bbda5b969089ad14b9ff99e`. 기존 native ordinary 투영과 Complete/Minimal 폐쇄 증거로 TypeInformation body를 만든다. 광고에 포함된 두 root와 모든 의존 본문을 정규 코덱으로 검증해 내부 TypeLookupStore의 원자적 batch에 등록한 뒤에만 body를 교체한다. 동일 Minimal 의존 ID 재사용, 바이트 hash/extent, 저장 용량 실패 시 양 도메인과 출력 보존 fixture를 추가했다. 변경 경로 `adapters/dds_cdr/OrdinaryTypeInformation.hpp`, `adapters/dds_cdr/OrdinaryTypeInformation.cpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. 다음은 OrdinaryTypeInformation.cpp의 ordinary 광고에서 반복 의존 인코딩/검증을 줄일 수 있는 기존 canonical 증거 수명 검토, 그리고 TypeDiscovery composition의 로컬 광고 lease 및 endpoint 연결이다. SCC advertised extent, 실제 RTPS 송출, independent review와 실행 검증은 OPEN. 소스와 시험 코드만 변경. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. 독립 검토 PENDING, RFA-008 PARTIAL, 제품 NO-GO, 009b HOLD.

## 2026-12-17 — RFA-008 후속 / DCR-571

### DCR-571 · AR-P0-02 · PARTIAL

기준 `625a649bc08478f27a095b3d6dd8ccfd5476f4c1`. 좁은 중첩 문자열의 길이 위반에서 USE_DEFAULT를 실제 reader 자식 인스턴스에 연결했다. 기존 DAT Value clear를 상대 멤버 기준으로 재사용해 필수 슬롯의 선언/타입 기본값과 optional 부재를 유지하며, flat 경로도 같은 진입점을 사용한다. String8/16의 필수 기본값과 optional 제거 fixture를 추가했다. 변경 경로 `include/dds/xtypes/detail/NativeData.hpp`, `src/NativeDataAccess.cpp`, `src/NativeConversion.cpp`, `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`. 다음은 AR-P0-03 adapters/dds_cdr/OrdinaryTypeInformation.cpp의 native TypeInformation·Complete/Minimal 증거를 실제 로컬 광고 준비 경계에 연결하는 범위다. AR-P0-02 일반 복합 TryConstruct·컨테이너·다단계·독립 실행 검증은 OPEN. 소스와 시험 코드만 변경. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. 독립 검토 PENDING, RFA-008 PARTIAL, 제품 NO-GO, 009b HOLD.

## 2026-12-17 — RFA-008 후속 / DCR-570

### DCR-570 · AR-P0-02 · PARTIAL

기준 `d4707b5aacda32cf6bbaff184a8602e5e6abb8bb`. writer 샘플을 전체 exact decode한 뒤 reader의 더 좁은 중첩 문자열 bound를 기존 top-level 길이 정책과 같은 함수에서 다룬다. DISCARD는 기존 reader 값을 유지하며 실패하고 TRIM은 UTF-8 continuation 및 UTF-16 surrogate 경계를 보존한다. 두 폭의 길이 초과·잘림·실패 보존 fixture를 추가했다. 변경 경로 `src/NativeConversion.cpp`, `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`. 다음은 USE_DEFAULT의 실제 중첩 슬롯 기본값·optional 부재를 기존 NativeData clear 경로로 복구하는 경우다. 일반 복합 TryConstruct·컨테이너·다단계·독립 실행 검증은 OPEN. 소스와 시험 코드만 변경. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. 독립 검토 PENDING, RFA-008 PARTIAL, 제품 NO-GO, 009b HOLD.

## 2026-12-17 — RFA-008 후속 / DCR-569

### DCR-569 · AR-P0-02 · PARTIAL

기준 `13be03f4d7789f57036291a2e859659d5621f247`. 중첩 String8/String16은 같은 kind이며 기존 all_lengths_fit 비교가 writer 선언 길이를 reader가 전부 수용한다고 확인할 때만 복사한다. 실제 UTF·길이·할당 예산 검사는 기존 staged DAT 쓰기를 사용한다. UTF-16 surrogate pair 및 reader의 더 좁은 선언 거부를 포함한 fixture를 작성했다. 변경 경로 `include/dds/xtypes/detail/WireAssignability.hpp`, `src/NativeConversion.cpp`, `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`. 다음 작업은 src/NativeConversion.cpp의 중첩 문자열에서 reader 선언이 더 좁을 때 기존 top-level TryConstruct를 공유할 수 있는지, COMP_NATIVE와 DAT 자식 슬롯 기본값/부재 계약부터 확인하는 것이다. 다단계·컨테이너·일반 변환·독립 실행 검증은 OPEN. 소스와 시험 코드만 변경. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. 독립 검토 PENDING, RFA-008 PARTIAL, 제품 NO-GO, 009b HOLD.

## 2026-12-17 — RFA-008 후속 / DCR-568

### DCR-568 · AR-P0-02 · PARTIAL

기준 `3161d6d19b618f6ebae4d309088ec39bde0fe2c0`. writer 표현과 기존 양의 방향성 호환성이 있는 경우에만 중첩 reader 전용 optional 고정 기본형을 부재 처리한다. 실제 reader 자식 인스턴스의 기존 슬롯 제거와 공통 필드 갱신을 동일 stage에 묶었다. MUTABLE reader 확장·표현 미지정 거부·잘린 입력 보존 fixture를 작성했다. 변경 경로 `src/NativeConversion.cpp`, `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`. 다음은 같은 구조체 자식에서 writer 선언 문자열 길이가 reader 범위 안임을 증명할 수 있는 경우의 직접 복사다. 길이 위반을 복구하는 일반 TryConstruct·복합 컨테이너·다단계 및 독립 실행 검증은 OPEN. 소스와 시험 코드만 변경. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. 독립 검토 PENDING, RFA-008 PARTIAL, 제품 NO-GO, 009b HOLD.

## 2026-12-17 — RFA-008 후속 / DCR-567

### DCR-567 · AR-P0-02 · PARTIAL

기준 `8a62d7298a81ee8ddbc010df963452c6b5f973b4`. 기존 방향성 검사와 동일 optional 선언을 통과한 한 단계 자식의 고정 기본형 필드에서 실제 source slot의 presence를 읽는다. 부재는 같은 reader stage 슬롯을 지우고 값은 기존 고정 값 검증과 쓰기를 통과한다. 선언 순서가 다른 MUTABLE 자식의 부재·재생성·잘린 입력 보존 fixture를 추가했다. 변경 경로 `src/NativeConversion.cpp`, `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`. 다음은 src/NativeConversion.cpp의 structure_steps에서 중첩 reader에만 있는 optional 고정 기본형을 양의 호환성 근거에 한해 부재로 발행할 수 있는지 검토한다. 중첩 추가 단계·복합 컨테이너·일반 TryConstruct·독립 실행 검증은 OPEN. 소스와 시험 코드만 변경. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. 독립 검토 PENDING, RFA-008 PARTIAL, 제품 NO-GO, 009b HOLD.

## 2026-12-17 — RFA-008 후속 / DCR-566

### DCR-566 · AR-P0-02 · PARTIAL

기준 `fc573dbc66dcf298bec3e0d5eb053ae63f971629`. 검증된 writer 표현이 있는 수신에서 기존 방향성 호환성 판정이 허용한 중첩 writer 전용 필드를 reader 동작 목록에서 생략한다. writer 전체 exact decode와 기존 단일 reader 발행을 유지한다. 비-MU 허용, MU 및 표현 미지정 거부, 잘린 입력 보존 fixture를 추가했다. 변경 경로 `include/dds/xtypes/detail/NativeConversionPlan.hpp`, `src/NativeConversion.cpp`, `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`. 다음은 대응하는 한 단계 중첩 구조체 내부 optional 기본형 멤버의 실제 부재/값 전이다. 다단계·복합 컨테이너·일반 TryConstruct와 독립 검증은 OPEN. 소스와 시험 코드만 변경. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. 독립 검토 PENDING, RFA-008 PARTIAL, 제품 NO-GO, 009b HOLD.

## 2026-12-17 — RFA-008 후속 / DCR-565

### DCR-565 · AR-P0-02 · PARTIAL

기준 `046d64aeb290bc09822cba87cea3ac870e2b539e`. 양의 writer→reader 진화 검사 후 writer 선언에 없는 reader-only optional 구조체는 같은 reader stage에서 부재로 발행한다. 자식을 새로 할당하지 않고 기존 clear_structure_child를 재사용한다. MUTABLE 공통 값 갱신·누락 자식 제거·잘린 입력의 보존 fixture를 작성했다. 변경 경로 `src/NativeConversion.cpp`, `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`. 다음 작업은 src/NativeConversion.cpp의 structure_steps에서 중첩 writer 쪽에만 있는 non-key·non-MU 멤버를 기존 양의 wire 판정과 exact scratch decode 아래 안전하게 생략하는 선행 범위다. 다단계·일반 TryConstruct·복합 컨테이너와 독립 검증은 OPEN. 소스와 시험 코드만 변경. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. 독립 검토 PENDING, RFA-008 PARTIAL, 제품 NO-GO, 009b HOLD.

## 2026-12-17 — RFA-008 후속 / DCR-564

### DCR-564 · AR-P0-02 · PARTIAL

기준 `ac5afd67b9f80cb68e2f1023542d7e4c427fe974`. 동일한 optional 선언이 양쪽에 있고 기존 호환성 검사를 통과한 한 단계 인라인 구조체에 대해, writer 부재는 reader의 기존 자식을 제거하고 present는 필요할 때 같은 stage/account에 자식을 생성한다. malformed 보존과 present→absent→present 전이를 기존 codec fixture에 추가했다. 변경 경로 `src/NativeConversion.cpp`, `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`. 다음은 writer 선언에 자체가 없는 reader-only optional 구조체를 기존 양의 진화 판정 아래 부재로 처리하는 경우다. 다단계·일반 TryConstruct·복합 컨테이너·독립 검증은 OPEN. 소스와 시험 코드만 변경. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. 독립 검토 PENDING, RFA-008 PARTIAL, 제품 NO-GO, 009b HOLD.

## 2026-12-17 — RFA-008 후속 / DCR-563

### DCR-563 · AR-P0-02 · PARTIAL

기준 `638b08288acf99b3f2b72bb3cd465b88c51884d2`. ReceivePlan::bind에서 검증된 writer wire profile의 XCDR1/XCDR2를 기존 WireAssignability에 전달한다. XCDR2 수신에서 필수 APPENDABLE 자식의 기존 구분 근거를 사용하고 표현을 모르는 native 호출의 판단은 유지한다. APPENDABLE 수신 및 미지정 표현 거부 fixture를 추가했다. 변경 경로 `include/dds/xtypes/detail/NativeConversionPlan.hpp`, `src/NativeConversion.cpp`, `adapters/dds_cdr/DynamicTypeSupport.cpp`, `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`. 다음 작업은 src/NativeConversion.cpp의 optional 중첩 구조체다. NativeDataAccess.cpp의 child 조회·생성·제거와 COMP_NATIVE 소유권/부재 정책을 먼저 대조한다. 다단계·복합 컨테이너·일반 변환과 독립 실행 검증은 남아 있다. 소스와 시험 코드만 변경. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. 독립 검토 PENDING, RFA-008 PARTIAL, 제품 NO-GO, 009b HOLD.

## 2026-12-17 — RFA-008 후속 / DCR-562

### DCR-562 · AR-P0-02 · PARTIAL

기준 `fdc126c41f2126c4c790845fef2e6690cb219c13`. 기존 양의 writer→reader 타입 근거를 통과한 필수 중첩 구조체 한 단계의 비키·비외부 기본형 필드를 MemberId로 대응한다. 자식 노드와 인스턴스를 확인하고 기존 reader stage에만 기록한 뒤 한 번 발행한다. MUTABLE 선언 재배치와 잘린 입력 후 값 보존 fixture를 작성했다. 변경 경로 `include/dds/xtypes/detail/NativeConversionPlan.hpp`, `src/NativeConversion.cpp`, `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`. 다음으로 실제 RX profile을 호환성 판단에 연결해 XCDR2 APPENDABLE 자식의 구분 경계를 증명한다. optional 자식·다단계/컬렉션 및 일반 TryConstruct는 미완료. 소스와 시험 코드만 변경. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. 독립 검토 PENDING, RFA-008 PARTIAL, 제품 NO-GO, 009b HOLD.

## 2026-12-17 — RFA-008 후속 / DCR-559

### DCR-559 · AR-P0-04 · PARTIAL

기준 `af7fa9bb04cf06c28c43065afa52a8e2505b9834`. DCR-559 시험 코드의 정적 검토에서 ParserSourceText가 std::string 소유 타입임을 확인해 문자열 리터럴을 받는 fixture 매개변수를 const char*로 맞췄다. 변경 경로 `tests/type_parser_boundary_test.cpp`. 마지막 소스 배치는 DCR-561이다. 세 독립 배치가 저장되었으며 이 커밋은 DCR-559 fixture 수정이다. 5시간 100%, 주간 84%의 시작 수치만 확인했다. 사용량 직접 조회 불가로 다음 배치를 시작하기 전 루트 실측을 기다린다. 다음은 src/NativeConversion.cpp의 중첩 writer→reader 변환 경계 또는 OrdinaryTypeInformation.cpp의 실제 광고 연계. 미커밋·미푸시 없음. 소스와 시험 코드만 변경. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. 독립 검토 PENDING, RFA-008 PARTIAL, 제품 NO-GO, 009b HOLD.

## 2026-12-17 — RFA-008 후속 / DCR-561

### DCR-561 · AR-P0-05 · PARTIAL

기준 `40051db018ce08e77099e15f77e18717dd6a6616`. DAT 소멸 전 실행 예산에 실제 부모 조회 비용을 포함했다. 물리 슬롯과 논리 ID가 어긋나면 이진 탐색의 상한을 차감하며, 원소 수 예산은 기존 의미를 유지한다. 중단된 stage 뒤 ID 간격이 생긴 선택적 복합 데이터에서 예산 실패 후에도 후보 자식을 유지하는 fixture를 추가했다. 변경 경로 `src/NativeData.cpp`, `tests/native_optional_compound_test.cpp`. P0-05 전체 복제·allocator 피크 및 회귀 검증은 미완료. 다음은 src/NativeConversion.cpp의 중첩 writer→reader 변환 경계 또는 OrdinaryTypeInformation.cpp의 실제 광고 연계. 계정 시작 5시간 100%, 주간 84%이며 직접 갱신을 조회할 수 없어 이 세 배치에서 정지한다. 소스와 시험 코드만 변경. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. 독립 검토 PENDING, RFA-008 PARTIAL, 제품 NO-GO, 009b HOLD.

## 2026-12-17 — RFA-008 후속 / DCR-560

### DCR-560 · AR-P0-03 · PARTIAL

기준 `187d55a2dbb5558fa95c93b360e6bfefeef517dd`. 서로 다른 Complete 식별자가 같은 Minimal 해시를 만들면 양쪽 정규 본문을 예산 안에서 대조하고, 동일 바이트만 Minimal 의존성 하나로 합쳤다. Complete→Minimal 전체 매핑과 기존 폐쇄 검증을 유지한다. Complete 두 개와 Minimal 한 개의 네이티브 TypeInformation fixture를 추가했다. 변경 경로 `adapters/dds_cdr/OrdinaryTypeInformation.cpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. 동일 Complete 본문 재사용과 혼합 SCC·광고 연결은 미완료. 다음 P0-02 또는 P0-05의 독립 소스 단위를 대조한다. 소스와 시험 코드만 변경. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. 독립 검토 PENDING, RFA-008 PARTIAL, 제품 NO-GO, 009b HOLD.

## 2026-12-17 — RFA-008 후속 / DCR-559

### DCR-559 · AR-P0-04 · PARTIAL

기준 `96e5c798c58c9b7d334d655b31ae168b0294cdd0`. IDL @default의 열거 리터럴을 적용 스코프에서 해소하고 동결된 대상과 원본 ENUM 선언 ID를 대조했다. 서로 다른 열거형의 같은 이름과 수치 거부, 명시 스코프 성공 및 기존 출력 보존 fixture를 추가했다. 변경 경로 `src/IdlTypeParser.cpp`, `tests/type_parser_boundary_test.cpp`. P0-04 나머지 선언 위치와 표현 적용은 별도 검토. 다음 P0-02 수신 변환에서 optional writer에서 required reader 방향의 호환성 및 정책을 확인한다. 소스와 시험 코드만 변경. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. 독립 검토 PENDING, RFA-008 PARTIAL, 제품 NO-GO, 009b HOLD.

## 2026-12-17 — 008-05~12 구현 및 중간 검토 / DCR-553~558

기준 61d05a63d033090a809398772eb61c5370e88802. §5.28에 단계별 구현 범위와 미완료 항목을 기록했다. 일반 의존 그래프의 TypeInformation 생성, 폐쇄 SCC 본문 생성, optional 수신 변환, 공통 RX 조건, 두 PSM 읽기 전용 대여, 열거형 인덱스 및 실수 진단 출력 변경. 008-12 종료 조건 미충족. 008 PARTIAL / 제품 NO-GO / 009b HOLD. P0 5·P1 13·P2 12·P3 2 최종 PENDING 유지. 사용자 지시로 구현 완료까지 configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. main·DynamicType·pinned Core·승인 계약 유지. [skip ci]

## 2026-12-17 — 008 구현 5차 / DCR-552

기준 26d36d27bacd4160b7b2e2ddc79293813ce2d85e. AR-P0-03 NativeTypeObjectProjection.hpp에 기본형·문자열 구조체의 Complete/Minimal DTO 쌍 생성 경로 추가. §5.27 참조. 의존 그래프와 SCC, identity 및 광고 경로는 미완료. 사용자 지시로 구현 완료 후 시험 시작. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. 008 PARTIAL / 제품 NO-GO / 009b HOLD. 독립 검토 전 P0 5·P1 13·P2 12·P3 2 PENDING 유지. main·DynamicType·pinned Core·승인 계약 유지. [skip ci]

## 2026-12-17 — 008 구현 4차 / DCR-550~551

기준 ae7935a547ccb635d434e8886f062ba655d41a8e. AR-P0-01 동적 샘플의 표현 제한 적용 및 AR-P0-02 명시적 writer layout 수신·구조체 필드 변환 부분 구현. §5.26 참조. 사용자 지시에 따라 구현 완료 시점부터 시험 시작. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. 008 PARTIAL / 제품 NO-GO / 009b HOLD. 독립 검토 전 P0 5·P1 13·P2 12·P3 2 PENDING 유지. 다음 AR-P0-03 TypeObject 투영 및 남은 실행 계약 추적. main·DynamicType·pinned Core·승인 계약 유지. [skip ci]

## 2026-12-17 — 008 구현 3차 / DCR-547~549

기준 900d444c5c5574fecf3455d67ac95e5a8b5e1fd2. AR-P0-04 IDL topic/representation/verbatim과 기본값·정수식, AR-P0-05 NativeData 논리 ID 분리 및 회수 공간 재사용, AR-P1-08 구조체 상속 KeyHash 투영 변경. §5.25 및 REVIEW_DISPOSITION_R23.tsv 참조. 독립 검토 전 자체 판정은 008 PARTIAL / 제품 NO-GO / 009b HOLD. P0 5·P1 13·P2 12·P3 2 최종 PENDING. 다음 P0-01 profile·IR 경계, P0-02 수신 변환과 P0-03 TypeObject 투영/검증을 계약과 대조하고 나머지 항목 추적. 실행 보류 상태에서 소스와 fixture만 변경했다. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED. main·DynamicType·pinned Core·승인 계약 유지. [skip ci]

## 2026-12-17 — 008 구현 2차 / DCR-546

기준 88501a3d82170e4a898da472f2a30b12761cf3d4. AR-P0-04 일부 반영. IDL typedef·구조체 멤버·union branch에 @unit 문자열과 @default/@min/@max/@range 숫자 리터럴을 연결했다. 기존 arena·metadata·공유 검증 예산을 사용한다. type_parser_boundary_test.cpp에 상속 범위 교집합·실패 원자성·단위 원문 보존 사례 추가. 상수식·비숫자 default·@topic/@verbatim/@data_representation·추가 site 및 실행 검증 OPEN. 008 코드 반영 계속, 009b HOLD, 제품 NO-GO. main·DynamicType·pinned Core·승인 계약 보호. configure/build/compile/link/install/test/CI/benchmark 실행 보류 유지 [skip ci]. NOT RUN / NOT MEASURED.

## 2026-12-17 — 008 구현 1차 / DCR-545

사용자 008 설계 보완 코드 반영 지시로 008의 제품 수정 보류를 해제한다. 기준 7c6f070799e2b5fad087e8f5a9fc23ac26d3a1c1. P0-04 IDL 명시 정수형 6종 및 P2-02 Modern Union 신규 선언의 sequential ID를 수정하고 기존 두 fixture를 확장했다. 이전 preview에서 @id(7) 다음 암시 ID 1은 새 선언에서 8이 된다. 이전 ID가 필요하면 명시 지정한다. 기존 import·런타임 삽입 정책 불변. 008 PARTIAL, 내장 annotation과 나머지 이슈 및 독립 검토 OPEN. 009b HOLD, main·DynamicType·pinned Core·계약 보호. configure/build/compile/link/install/test/CI/benchmark 실행 보류 유지 [skip ci]. NOT RUN / NOT MEASURED.

## 2026-12-17 — AR-008F / DCR-544 표준·계약·벤더 자체 검토

기준 955465701218fa6fe6b24c6a0576b101e66e81a1. 승인 계약 42/42 blob·선언 경계 대조, 이슈 32/32 연결. XTypes 1.3 적용 절과 1.4 Beta1 주요 차이, IDL 4.2 정수 문법, RTI 7.3.0 양 C++ API 및 Fast DDS v3.2.1/OpenDDS DDS-3.30/Cyclone DDS 0.10.5 소스 비교. design/r2_3/AR_008F_REVIEW.ko.md 및 AR_008F_CONTRACT_EVIDENCE.tsv 참조. 메서드별 적합성·ABI·비용 미확정. 설계 CONDITIONAL, 제품 NO-GO. 다음 EXIT 독립 재검토 및 사용자 승인 OPEN. R1–R5 유지, 최종 0/168·0/32·0/25. RFA-008 PARTIAL, 009b HOLD, WP13/14·G1–G7 OPEN. 제품·계약·main·DynamicType·pinned dds-cdr 변경 및 configure/build/compile/link/install/test/CI/benchmark 금지 유지. NOT RUN / NOT MEASURED.

## 2026-12-16 — AR-008E-02~05 / DCR-543 물리 배치 전수 자체 검토 (CONDITIONAL)

기준 b77838a3b219d6f07a485da0602709052d470f4a. 제품 168개(143 HPP/25 CPP) blob 및 직접 include 363개 대조, >800줄 16개 검토, R5 CPP 20개 우선 검증 5/헤더 유지 권고 7/재판정 8. 신규 4개는 이슈 기반 역할 대응, 오프라인 원문 경로 대조 OPEN. 경로 유지, 분리·추가 승인 없음. design/r2_3/AR_008E_PHYSICAL_DESIGN.ko.md 및 AR_008E_PLACEMENT.tsv, AR_008E_SPLIT.tsv 참조. R1–R5 유지, 최종 0/168·0/32·0/25. 다음 AR-008F에서 42 계약과 XTypes 1.3 근거, 1.4 차이·벤더 비교 기록. E 링크·ABI·설치·비용 실증 및 EXIT 독립 검토·사용자 승인 OPEN. RFA-008 PARTIAL/009b HOLD, WP13·14/G1–G7 OPEN. main·DynamicType·pinned dds-cdr·canonical 보호. 제품 변경 및 configure/build/compile/link/install/test/CI/benchmark 금지 유지. NOT RUN / NOT MEASURED.

## 2026-12-16 — AR-008E-01 / DCR-542 물리 배치 1차 (CONDITIONAL)

기준 779f41460e8bd5a242fd134e42d2e32c73e22910. 008O 원장 168 경로·SHA 대조(파일 리뷰/closure 일치), >800줄 16개 중 >1500줄 CPP 3개 우선 검토. NativeDataMutation 연계 및 PsmDynamicCodec 조건부 설치·fixture 확인. §5.20 참조. 기존 경로 유지안, 분리 승인 없음. 다음 E-02 나머지 13개 중 Complete/Minimal wire 및 TypeDiscovery 우선, 이후 전체 배치·신규 4/CPP 20 후보 대조, F 표준·벤더·계약, EXIT 독립 검토와 사용자 승인. R1–R5 유지, 최종 0/168·0/32·0/25. RFA-008 PARTIAL/009b HOLD, WP13·14/G1–G7 OPEN. 제품·계약 변경 및 configure/build/compile/link/install/test/CI/benchmark 금지 유지. NOT RUN / NOT MEASURED.

## 2026-12-16 — DCR-540/541 / AR-008C·D 자체 상세 설계안 (CONDITIONAL)

Parent a1c3011119e0a706517400c1d121f45f105fb48f. C: 25 current areas/11 WP/168 file-role/42 contract mappings, 35 existing-file logical roles (not targets), candidate 38 roles including two missing and CDR, 107 candidate edges cycle0, actual 5 conditional cuts/18 additions. D: ten shared semantic authority designs and migration/regression requirements. Conditional own design only; exact CMake/ABI/standard/vendor proof and E/F/EXIT OPEN. 168 product and 42 canonical blobs unchanged. All R1–R5 preserved; original paths retained, no forced target count/split. AR-008A 168/168 partial, B P0 5/5 designs, C/D design proposals recorded, final 0/168·0/32·0/25. RFA-008 PARTIAL/009b HOLD/WP13·14 G1–G7 OPEN. No product/fixture/contract edits or configure/build/test/benchmark; NOT RUN/NOT MEASURED. See AR_008CD_MODULE_ENGINE_DESIGN.ko.md and four AR_008C_*.tsv. Next E physical placement and HPP/CPP/FSR, F standards/contracts, EXIT independent review/user approval. [skip ci]

## 2026-12-16 — DCR-539 / AR-008B 핵심 결함 자체 해결 설계 (5/5, CONDITIONAL)

Parent ef830cade8d7e3c1035e8f46896516333c1a1042. AR-008B own resolution design 5/5 P0: B01 canonical profile/IR/LOOK/MATCH/REGISTRY; B02 exact/evolved RX + reader conversion and construction policy; B03 native outbound projection/SCC/verified identity and scoped advertisement; B04 primitive aliases/eight builtin shared semantics + expression/preflight; B05 reusable generation-slot registry, control-owned nonrollback high-water, staged journal and equality. 32 issue routing, 34 critical file trace links. Conditional/approval not ready; remaining normative/ABI/allocator/vendor proof and C/D/E/F/EXIT. 168 partial retained, final 0/168·0/32·0/25; no product/contract/fixture edits or execution. 168 baseline product blob and 42 canonical baseline SHA match. All R1–R5 preserved. RFA-008 PARTIAL, RFA-009b HOLD, WP13/14 G1–G7 OPEN, [skip ci]. Next AR-008C module boundaries; D duplicate authorities; E file placement; F normative/contract alignment; EXIT independent review. Existing §5.17 detailed design governs, no user final design or implementation approval implied. PDF text checked, screenshot unavailable. NOT RUN/NOT MEASURED.


### 2026-12-16 DCR-538 — AR-008A-07 상세 부분감사 168/168
- 45 remaining source/foundation/builder/descriptor/PSM files inspected: shared literal and exact binary128 conversion; scoped constant and incomplete declaration validation; one TypeGraphDraft/TypeArena and staged publication with existing rollback; distinguish descriptor subset and normative equality; strict legacy kind/bound mapping; independent Traditional/Modern surfaces sharing NativeData/TypeRef, explicit interop only. All 168 now have actual function/line witnesses, closure/callers, ownership/status/budget observations and targeted unexecuted regressions. This is partial audit coverage, NOT final independent approval, conformance, runtime proof or implementation permission.
- SELF_REVIEW_PARTIAL 168/168; PRELIMINARY 0. Final dispositions remain 0/168 files, 0/32 issues, 0/25 other. RFA-008 PARTIAL, 009b HOLD, WP13/14 G1–G7 OPEN.
- All original product paths and 42 canonical contracts retained; R1–R5 unchanged. NOT RUN/NOT MEASURED; no implementation, build, CI, fixtures, canonical edits or migration approved. Next: independent per-file and issue final disposition, exact normative/ABI/resource evidence and gate review, no product execution before explicit approval.


### 2026-12-16 DCR-537 — AR-008A-06 상세 부분감사
- 17 model/compatibility/identity/lookup/registry files: graph/SCC reuse with canonical ordering and budget distinction; one TypeArena; declaration equality not wire equivalence; evidence-preserving common assignability candidate; verified-only lookup/registry; current assembly/lease gap; strict independent aggregate evidence and executable match separate. Existing inbound and DTO projection are not native outbound.
- SELF_REVIEW_PARTIAL 123/168, PRELIMINARY 45; final 0/168, 0/32, 0/25. RFA-008 PARTIAL, 009b HOLD, WP13/14 G1–G7 OPEN.
- Product/canonical paths unchanged, NOT RUN/NOT MEASURED. Next remaining builder/source/foundation and PSM files. No final decision or execution permission.

## 2026-12-16 — AR-008A-05 wire/evolution and TypeObject evidence (DCR-536, PARTIAL)

Parent 21bb4c16c0832e6d38c15a407c3a1811084468ed; 25 new partial, 106/168 partial, 62 preliminary; final 0/168·0/32·0/25. AR-A05-01 three dynamic paths confirmed; native compile bitset/external/nonDiscard gate; exact APPENDABLE trailing rejection intentionally exact, evolve with separate admitted writer/reader ConversionPlan and retain malformed detection. AR-A05-02 canonical key projection limited inherited bool/int32 and nested/collection/enum etc.; general projection and bound proof. AR-A05-03 common verify_closure Complete ordinary only; legacy Minimal/SCC/mixed validation exists, scc_extents Unsupported, differing SCC coercion indeterminate. Extend existing evidence and reuse canonical codecs; no premature deletion or outbound claim. AR-A05-04 Native TypeRef->TypeObject/TypeInformation outbound remains missing, existing DTO encode and Complete->Minimal projection not equivalent. AR-A05-05 explicit extension PsmDynamicCodec includes both PSMs, shared native execution; independent bridge entry candidate, retain compatibility path. AR-A05-06 scalar/text bridges use existing ownership and typed carrier, keep bool/octet/uint8 and Unicode provenance. XTypes1.3 official text §7.3.4.9.2/7.4.3.5.3/7.6.8 checked; PDF screenshot inaccessible. No vendor execution/byte proof. All wire product files now have detailed partial rows, not final. 168 paths/42 canonical/R1–R5 preserved; 008 PARTIAL/009b HOLD/WP13/14 G1–G7 OPEN. NOT RUN/NOT MEASURED. Next model/DTO/lookup/discovery, builder/PSM/foundation remainder. §5.14 [skip ci].

## 2026-12-16 — AR-008A-04 NativeData lifecycle/storage (DCR-535, PARTIAL)

Parent 7ff6ca71785900093da06f9fad746ff7bd7c2323; 27 new partial, 81/168 partial, 87 preliminary; final 0/168·0/32·0/25. AR-A04-01 registry retention confirmed, dynamic payload freed, live cap counts live only, bytes and scan historical; replace_root_record carries tombstones, eligible exact decode already fresh. AR-A04-02 ID=size+1 and abort/journal/fresh shape reissue risk; slot generation + monotonic logical high-water outside candidate, fail closed; preserve storage/revision/stage authority and audit numeric ordering. AR-A04-03 full Edit clone and compound switch fallback vs local operations; affected-container journal candidate. AR-A04-04 equals snapshot gate and sample-account BFS; structural node/member/branch mapping and separate scratch. AR-A04-05 flat conversion equal-count leaves/strings not evolution; preserve TryConstruct and unknown defaults. AR-A04-06 alias admission before debit candidate; NativeSchema/ValueLayout no DAT use, full context parser only composition. Actual sources and native_staged_write_test/native_optional_compound_test/native_loan_lease_test/native_typed_block_extended_test/value_layout_test read only. 168 paths/42 canonical/R1–R5 preserved; 008 PARTIAL/009b HOLD/WP13/14 G1–G7 OPEN. NOT RUN/NOT MEASURED. Next AR-008A-05 wire/evolution and TypeObject, then remaining dependency groups. §5.13 [skip ci].

## 2026-12-16 — AR-008A-03b IDL builtin annotation/metadata (DCR-534, PARTIAL)

Parent a478b1d16c1ce73abfeb2439825d6a430d170942; 32 new partial files, 54 partial/114 preliminary, final 0/168·0/32·0/25. Eight catalog+Builder lowerings present, IDL lacks hookup and defaults/ranges/usage/text sidecars, XML finish no metadata. Reuse sidecars/scoped usage. AR-A03-03 default Unknown vs explicit/alias/optional, range diagnostic/Annex B provenance; AR-A03-04 live AnnotationOrder indexed caller, removal deferred. IDL4.2 §8.3.3/XTypes1.3 §7.3.1.2.1.15–16/Annex B text read, screenshot failed; vendor source/full site/runtime OPEN. R1–R5 preserved, 168 paths/42 canonical unchanged, 008 PARTIAL/009b HOLD/WP13/14 G1–G7 OPEN, no product/fixture/CI/build/test/benchmark, NOT RUN/NOT MEASURED. User directs continue toward 168 partial; next AR-008A-04 NativeData lifecycle/ABA then remaining dependency groups, approval gates unchanged. §5.12 [skip ci].

## 2026-12-16 — AR-008A-03a IDL parser primitive aliases / lexical and entry admission (DCR-533, PARTIAL)

Parent dbe6fd9b35722e0f7121a8b27689201ea963338d; seven existing product file rows partial audit. AR-P0-04 actual six named integer aliases absent in parse_type L1453–1471, ScopeRegistry L25 reserves; IDL4.2 §7.4.13.4.5 rules210–215 (correct prior .4 citation), XTypes1.3 Extensible DDS Profile §7.3.1.1.1. In-place mapping to existing Kind/cache primitive L1368–1376; no new types/engine. AR-A03-01 positive_bound L1400–1406 single literal/name only; reuse shared IntegerExpression with delimiter-aware grammar, normative width/negative bitwise audit pending. AR-A03-02 direct IDL backend profile+extent vs facade UTF/options check; common admission/preconditions candidate; no extra budget debit. Existing lexer/source ownership/ScopeRegistry/TypeParser/FRONT_SPI preserved; selected fixture and CMake source read only. Vendor public docs only, official PDF text verified/screenshot failed. 22 partial/146 preliminary, final 0/168·0/32·0/25. R1–R5 agreement retained, original 168 paths, 42 canonical contracts unchanged; no source/fixture changes; 008 PARTIAL, 009b HOLD, WP13/14 G1–G7 OPEN; main/DynamicType/pinned Core/009a protected. NOT RUN/NOT MEASURED. Next AR-008A-03b builtin annotation eight items actual semantic/site/metadata contract + constants/bounds/scope; further P0 NativeData after parser. §5.11, DCR-533 [skip ci].

## 2026-12-16 — AR-008A-02b static support and conversion (DCR-532, PARTIAL)

Parent dd842be8b3b58b27c383cf8e6e4628f412a728ea; four exact product files audited partially. User reiterated Gemini agreement must be reflected: R5 in-place/semantic single-engine/ABA/42 canonical constraints adopted, no product approval; +4/+20/24 candidates only. StaticArrayField codec vs bridge Kind::None confirmed; explicit array/kind descriptor candidate, exact vs evolved APPENDABLE separate, keep fixed direct bulk vs sequence stage; preserve legacy Boolean profiles, installed headers and DAT-free static leaf. AR-A02-01 extended to from_cdr_buffer and bulk pre-debit, reuse existing BulkAccess::byte_ranges_overlap through neutral ByteView candidate; AR-A02-02 SUP_COMMON invalid alias written vs unchanged span admission ambiguity, canonical unchanged. Actual fixture/generator/CMake/helper source read, no build/test/benchmark. 15 partial/153 preliminary, final 0/168·0/32·0/25. Product168/42 contracts unchanged; 008 PARTIAL, 009b HOLD, WP13/14 G1–G7 OPEN; main/DynamicType/pinned Core/009a protected. External caller/ABI/peak/ABA/complete evolution and standards/vendor proof OPEN. Next AR-008A-03 P0 IDL parser standard conformance detailed audit (IDL4.2/XTypes1.3); no implementation without final approval. §5.10, DCR-532 [skip ci].

## 2026-12-16 — AR-008A-02a static leaf recovery (DCR-531, PARTIAL)

DCR-530 parent 4bfba58602756985e1da40d40cecf034e1572d8c; previous DCR-531 absent on active branch, recovered from actual 5 sources against baseline. AR-A02-01 input/budget overlap preflight missing StaticScalarCodec L101–105, StaticTextCodec L67–74; FinalStruct L349–352 already guards; existing ByteView helper candidate, preserve independent text candidate and no refund. FP diagnostics separate from key admissibility; strict Boolean vs Byte/UInt8; installed FixedScalarKeyWriter retained. Gemini R1–R5 preserved; R5 agreed directions binding for candidate designs, not product implementation approval. 11 partial/157 preliminary, final 0/168·0/32·0/25. Product 168 and canonical42 unchanged; 008 PARTIAL, 009b HOLD, WP13/14 G1–G7 OPEN; main/DynamicType/pinned Core/009a protected. No configure/build/compile/link/install/test/CI/benchmark; NOT RUN/NOT MEASURED. Next AR-008A-02b; actual external callers/ABI/vendor/full semantics OPEN. §5.9, DCR-531.

## 2026-12-16 — Gemini R4 4대 쟁점 해소 회신 / R5 방향 수용 및 자체 상세 감사 권고 (DCR-530)

실제 사용자 첨부 `DDS XTypes R2.3 AR-008 R4 4대 핵심 쟁점 해소 설계서.txt` (15774 bytes/190 lines, SHA256 bb14b5e47f0ae715ba13ce9991600eb3b332530b07a0220b917c5a7ffc547393). 기준 제품 `0f0ae35a5fec8cbcb7d9550f28433a94e6d5a995`, canonical `1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4`. 92 MOVE/6 installed MERGE 철회 수용, 23 MERGE/3 REMOVE 보류, 원본 168 경로 유지. +4 new/+20 CPP split 후보(개별 승인 필요), 172~192 조건부(146HPP/26~46CPP), 169 강제 목표 금지, 추가 TU 미반영. 24 명시 concrete node(Core11+Optional13) 선언 DAG cycle0, 원문의 22 표기 오류. 실제 include/link/export/option/TU 미검증. B01 high-water root reset 개선 방향 수용하되 Edit abort/retry 동일(gen,slot) 재발행 반례: H 갱신만으로 per-slot 재사용 안전 아님. H+1 신규 identity checked reserve 또는 scoped stage/epoch proof; 40/24 후보, 수명/상한/rollback/loan 증명 OPEN. B02 F019 T04, T10b registration composition, neutral T17a/dual T17b 수용 방향, actual ownership/link OPEN. B03 in-place, B04 WIRE_SCHEMA 개정 철회 수용/DYN semantic equivalence 전 개정 금지, 기존 graph bare prefix 구현 확인(DynamicDecode.cpp L295–326), DYN direct vs SUP_COMMON serialize_into atomic output 구분. 기존 42/168/32 대조 및 008/009b 승인 범위 유지. 이전 판정 보존, 168/32 원장 R5 추가, 6 partial/162 preliminary, final 0/168·0/32·0/25. 전체 Gemini 반복 권장하지 않음, 남은 안전/계약/actual caller audit를 자체 진행 및 사용자 상세 승인 제안. 전달 TXT `XTypes_R23_AR008_R5_Resolution_Review.ko.txt` 50776 bytes/615 lines SHA256 a74dbd0196b6afdb2133401c4ac9776c7ff1ebd31a8905fab3918796b306049c, 168 보존 경로/192 후보 경로/24 노드/원문 bytes 부록. Git에는 원장·요약·hash, raw 원문 미미러링. 제품/계약/fixture 수정 0, 008 PARTIAL/009b HOLD/WP13·14 G1~G7 OPEN; main/DynamicType/pinned Core/009a 불변. 실행 NOT RUN, 실측 NOT MEASURED; configure/build/compile/link/install/test/CI/benchmark 금지, [skip ci], 사용자 승인 전 구현 금지.

## 2026-12-16 — Gemini R3 최종 보완서 수신 / R4 실제 경로 검산 및 상세 승인 조건 (DCR-529, APPROVAL NOT READY)

사용자 첨부 `DDS XTypes R2.3 AR-008 R3 최종 보완 설계서 (42계약·168파일·17타깃 확정본).txt`, 43675 bytes/377 lines, SHA256 f0621d86da63687821bee0caac9db41645a84b6fa94fe21c6abd45475a9cdd99. 제품 기준 `0f0ae35a5fec8cbcb7d9550f28433a94e6d5a995`, canonical `1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4`. 실제 계약명42/42, 원본 경로168/168, Git blob168/168, 이슈순서32/32 일치. Gemini 실제 primary KEEP16/REFACTOR8/MOVE92/SPLIT20/MERGE29/REMOVE_COND3; 요약 행 오류. 목표 path 직접 dedup 162 (116 HPP/46 CPP), 신규 merge owner2 포함, 조건부 삭제 유지 시165, 호환 경로 비용 미반영. 원본 path 잔류25, 미포함143(119 HPP/24 CPP). 원장 168개 실제 제안 action/owner/목표 경로 기록, 32개 제안순서 기록; 이전 판정/상태 보존. 6 partial/162 preliminary, final 0/168·0/32·0/25. R4-B01 root generation ABA 반례, B02 DTO/Wire 역의존·등록 및 17 label/22 node·PSM 옵션, B03 protected/installed/generated include 경로 및 FSR, B04 42 계약 의미 동등성/별도 개정, B05 기존 Stage 범위·게이트. Boolean native/strict wire Reject 및 no automatic TK_UINT8, intrusive free chain/비환불 방향 수용. 상세 §5.7. 통합 전달용 `XTypes_R23_AR008_R4_Design_Decision_Review.ko.txt` (111153 bytes/832 lines, SHA256 0a0605752a40b9319e4d3bfd3261bffb80dba824b533f386e18295abbc71e9a5), 42계약/168원본/162목표/32순서 및 수신 원문 bytes 부록; Git에는 구조화 원장·요약/hash, 원문 raw bytes 미미러링. 기존 합의 반복 불필요, 실질 B01–04 및 변경 행만 확인. 전체 자체 감사 및 사용자 승인 전 구현 없음. 제품/canonical/fixture 변경 0, 008 PARTIAL/009b HOLD/WP13·14 G1~G7 OPEN, main/DynamicType/pinned Core/009a 보존, configure/build/compile/link/install/test/CI/benchmark 금지, [skip ci].

## 2026-12-16 — Gemini R3 보완서 수신 및 독립 재검증 (DCR-528, APPROVAL NOT READY)

실제 사용자 첨부 `DDS XTypes R2.3 AR-008 R2 보완 설계 제안서.txt` (32,387 bytes/422 lines, SHA256 d4d08b6227a8810f4af1a20d6eb47fdde5acc9788a08e85c456d2c702dcf7b92). 기준 제품 `0f0ae35a5fec8cbcb7d9550f28433a94e6d5a995`, canonical `1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4`. Gemini G01~G10 방향 보완 수신; 자체 R3 G08 방향 수용, G01~07/G09 부분 수용, G10 완료 주장 반려. 실제 canonical tree 42개, Gemini 42행/43개 이름 중 정확 일치 35, 누락 7, 비canonical 8. 32건 순서 4+18+10 unique, 실제 168개 신규 target 행 0, aggregate 20 split/29 merge/3 conditional remove/116 residual, 4 new basename; 160 = 조건부 산술, 제목159와 모순, exact manifest 아님. 17 명명 target 후보의 T04 native TU, T09 static/registry/binding, T11 lexical descriptor, T15/16 protected type-only vs optional data 경계 OPEN. NativeData root reset ABA, free_slots.push_back allocation, dense IDs/parent order 및 rollback/budget invariant OPEN. Boolean native 유지, TK_UINT8 자동 변환 미승인. 32개 순서 및 168개 aggregate group 참고사항만 기존 원장에 추가, prior final decision/status 보존(6 partial,162 preliminary, 0 final). 상세 §5.6. 사용자 전달 UTF-8 TXT `XTypes_R23_AR008_R3_Independent_Review.ko.txt`, 89,857 bytes/739 lines, SHA256 37729c209fe01efaf229729b5b7262fd59b1c7007a9a2d67aa7204af3a6ddc48; 실제 canonical 이름 42행 교정표, 이전 원문 168경로 및 R3 그룹 대조표, 32 순서, G01~10 검증 및 보완안, 이번 수신 원문 bytes 그대로 부록. Git tree에는 원장/요약/hash만, 원문 raw bytes 미미러링. 무한 반복 대신 실제 증거에 집중, 세부 함수/호출자/표준·vendor 전수 감사 OPEN. 제품/계약 변경 0, 008 PARTIAL/009b HOLD/WP13·14 G1~G7 OPEN, main/DynamicType/42 canonical/pinned Core/009a 보존, configure/build/compile/link/install/test/CI/benchmark 금지, [skip ci]. 사용자 승인 전 구현 금지.

## 2026-12-16 — AR-008A Gemini R2 회신 수신 / 승인 보완 요청 (DCR-527, DESIGN CORRECTION REQUIRED)

Gemini 실제 사용자 첨부 회신 `DDS XTypes R2.3 AR-008 최종 교차 재검토 및 변경 제안서.txt`, 56,660 bytes/605 lines, SHA256 05fba865e920dac825d7434ba80821800ad2470fb5a8a22e6cf48fc60155ee6b. 32 unique AR-P IDs, 168 unique F-IDs 및 이전 전달본 168 경로 일치. 원문 보고의 168 열람은 reviewer claim; 이번 회신에 168개 blob 증거 없음. 기준 제품 `0f0ae35a5fec8cbcb7d9550f28433a94e6d5a995`, canonical `1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4`. Gemini 6개 핵심 반론 수용(저장소/live 구분, Edit-only clone, alias 4 유지, ByteView/ScalarValue 분리, 고정 trivial만 stack 후보, 파일수 강제 철회). 자체 R2: 목표 방향 CONDITIONAL GO, 상세 설계 APPROVAL NOT READY, 제품/008 NO-GO. 10 승인 차단 조건 R2-G01~10, 상세 §5.5. 실제 action 첫 token 집계 KEEP42/REFACTOR11/SPLIT29/MOVE54/MERGE29/REMOVE3, 원문 집계 불일치, after 수 아님. 12 책임 그룹과 16 명명 target 후보 구분, 기존 22+3/11/42 mapping/DAG OPEN. 32 이슈·168 파일의 Gemini 회신 판정과 자체 조건을 기존 원장에 추가, 6 SELF_REVIEW_PARTIAL/162 SELF_REVIEW_PRELIMINARY_PLAN 보존, 전체 final 0/168·0/32·0/25. Gemini 원문은 사용자 전달용 로컬 통합 TXT 부록에 원래 bytes 그대로 보존(파일명 `XTypes_R23_AR008_R2_Cross_Review_Approval_Blockers.ko.txt`, 244954 bytes/2373 lines, SHA256 d266447c80a1bc40c3e8e912c9c85050d14738adce671c4f941dba3e61e7771e); GitHub에는 구조화된 32/168 판정·조건·원문 SHA 및 요약을 저장하고 원문 bytes 자체는 미미러링. Gemini에 기존 보유 소스로 G01~G10/정확한 목표 목록/42 계약 및 DAG/32개 실행 순서 보완 요청. 사용자 최종 승인 전 제품 변경 금지. 008 PARTIAL/009b HOLD/WP13/14 G1~G7 OPEN, main/DynamicType/42 canonical/pinned Core/009a 불변, configure/build/compile/link/install/test/CI/benchmark 금지, [skip ci].

## 2026-12-16 — AR-008A 168개 전 파일 잠정 변경 제안 통합 (DCR-526, PROPOSED / APPROVAL REQUIRED)

사용자 지시: 32건뿐 아니라 Gemini 원본 168개 파일별 리뷰 결과를 전달용 통합 TXT에 포함. 기준 제품 `0f0ae35a5fec8cbcb7d9550f28433a94e6d5a995`, 외부 snapshot `5842238ec38afd1847696bd2e157ae6487b4b026`, canonical `1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4`. 168개 기준 원문을 fetch하여 반환 blob SHA와 파일 원장 기준 SHA 대조 전부 일치, 0 mismatch. 선언/함수 witness 및 기존 pinned lexical closure를 이용한 파일별 설계 수준 잠정 검토, 전체 함수 본문/caller/표준·vendor 전수 의미 감사 아님. 기존 6 SELF_REVIEW_PARTIAL 보존, 162 SELF_REVIEW_PRELIMINARY_PLAN (independent_decision PENDING); 전체 최종 완료 0/168, 0/32, 0/25 유지. 파일 제안 27 수용/127 부분 수용/6 반려/8 보류, 승인 아님. 전달용 로컬 UTF-8 TXT `XTypes_R23_AR008_32_Issues_168_Files_Integrated_Review.ko.txt`, 160147 bytes, 1705 lines, SHA256 f85b42b4f556dfa544dc584f1a799adb9779d481c8b77ac12bb960c4565764c5; 사용자 전달용 파일이며 Git tree에 포함하지 않음. 원장에 파일별 잠정 제안 요약/actual witness/leaf 및 include 증거 기록, 원래 Gemini disposition/target 보존. Gemini 기존 보유 원본 기준으로 32 AR-P ID 및 F-001~168 회신 요청. 제품 변경 없음, 168/143HPP/25CPP baseline 불변; 최종 구조/after count/DAG OPEN, 파일 수 강제 금지. 008 PARTIAL, 009b HOLD, WP13/14 G1~G7 OPEN, main/DynamicType/42 canonical/pinned Core/009a 불변, configure/build/compile/link/install/test/CI/benchmark 금지, [skip ci]. 사용자 승인 전 구현 금지.

## 2026-12-16 — AR-008A 교차 리뷰 32건 변경 제안서 준비 (DCR-525, PROPOSED / APPROVAL REQUIRED)

사용자 지시: Gemini는 private GitHub 접근 불가, 이미 전달한 제품 원본을 기준으로 전체 지적 32건 변경 제안을 텍스트로 전달. 코드 수정 금지, 변경 방안 검토 및 승인 이후 구현. 기준 제품 `0f0ae35a5fec8cbcb7d9550f28433a94e6d5a995`, 외부 review snapshot `5842238ec38afd1847696bd2e157ae6487b4b026`, canonical `1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4`. 전달용 로컬 UTF-8 TXT `XTypes_R23_AR008_Gemini_32_Change_Proposal.ko.txt` (32 unique IDs, 5/13/12/2 severity, 43,504 bytes, 276 lines, 사용자 전달용 파일이며 Git tree에 포함되지 않음). §5.3에 계획 요지 저장. 이슈별 결함/해결 방안 분리, 실제 주요 파일/함수/계약 근거, 회귀 및 Gemini 질문 포함. 주요 대상 원문 추가 조회, 168개 전수 audit/외부 consumer/표준·벤더 원문 전수 확인은 아님. 32건 최종 disposition PENDING, 6/168 SELF_REVIEW_PARTIAL 및 3/32 부분 이슈 상태 유지. Gemini 원문 회신 및 사용자 승인 대기. 008 PARTIAL / 009b HOLD / WP13/14 G1~G7 OPEN. 제품/main/DynamicType/canonical/pinned Core/009a 변경 없음, 모든 실행 검증 금지. [skip ci].

## 2026-12-16 — AR-008A ChatGPT ↔ Gemini 상호 교차 리뷰 (DCR-524, CURRENT)

사용자 지시: Gemini 독립 리뷰에 대한 ChatGPT 자체 검토 결과를 지금처럼 GitHub에 배치별 저장하고, 그 결과를 Gemini에 재전달하여 반론·보완 리뷰를 수신한 후 고도화한다. DESIGN_CHANGE_REVIEW.ko.md §5.2의 교차 리뷰 프로토콜 적용. 원본 Gemini 제안/ChatGPT 부분 판정/Gemini 재리뷰/ChatGPT 재검증/사용자 승인 및 실제 구현 검증을 구분하며, 합의 자체를 표준 적합성 또는 종료 증거로 간주하지 않는다. 기존 ID, 원문, SHA, 판정 변경 이력 보존; 이견/근거 부족은 OPEN. 각 배치 또는 응집된 모듈 묶음마다 고정 SHA와 실제 소스/근거를 전달하고 사용자 제공 응답을 검증 후 원장에 반영한다. Gemini 직접 연결·응답 자동 수신 능력은 확인되지 않음; 사용자 중계 방식, 실제 수신 전 PENDING 유지. 재리뷰 대기 중 다른 읽기 전용 AR-008A 배치 가능, 충돌 판정 확정/제품 변경 금지. 무한 반복 대신 새로운 반증·실질적 쟁점이 있을 때 재검토, 미해결은 명시 및 사용자 판단. 첫 요청 AR-008A-01/DCR-523, 검토 스냅샷 `d2c3dbd9312a053928a1a7f16201533bf3ad25a8`; 6개 부분 파일 판정/3개 부분 이슈, 완결 0/168·0/32·0/25 불변. 다음 실제 자체 감사 AR-008A-02(Static TypeSupport). 008 PARTIAL, 009b HOLD, canonical 42/pinned Core/main/DynamicType/009a 보존, 제품 코드 수정 및 configure/build/compile/link/install/test/CI/benchmark 금지, [skip ci], expected HEAD 비강제 커밋. 전체 구조 확정 및 사용자 승인 전 제품 변경 없음.

## 2026-12-16 — AR-008A-01 정적 primitive collection/alias 자체 재검토 (DCR-523, PARTIAL)

부모 `630ac813604e76be47ab5a212fa33d4a4d661c66`, 제품 기준 `0f0ae35a5fec8cbcb7d9550f28433a94e6d5a995`. HEAD Git recursive tree 1,318 entries (directory 포함), AR_008_FILE_REVIEW.tsv 168 unique path (143 HPP/25 CPP)의 blob 전부 일치, mismatch 0. 제품 파일 수/내용 변경 없음. 원장 6개 원문 전체 열람 및 선언/호출/설치 근거 기록: BooleanArrayXcdr2, BooleanSequenceXcdr2, Int32ArrayXcdr2, Int32SequenceXcdr2, PrimitiveArrayXcdr2, PrimitiveSequenceXcdr2 (모두 adapters/dds_cdr). 네 alias의 무조건 삭제 REJECT/KEEP 후보, 두 codec PARTIAL_ACCEPT/KEEP+semantic REFACTOR 후보; 전체 caller·후속 목표 DAG 미확정으로 6개 SELF_REVIEW_PARTIAL, 162 UNREVIEWED, 완결 0/168. AR-P1-11, AR-P2-06, AR-P2-08 세 이슈 부분 증거 추가, 전체 최종 판정 0/32 (29 미검토). 모듈/영역 최종 0/25. 승인/독립 재리뷰/실행 검증 아님.

근거: 제품 install manifest와 static leaf staging에 4 alias가 실제 포함(CMake adapter 7–9,84–95/root 366–371); 별칭 자체 추가 실행/메모리 상태 없음. 두 codec은 int32_t/uint8_t만 허용하고 uint8_t를 Boolean으로 검증; Byte/UInt8 일반화는 승인 profile·reviewed publication 보존하며 별도 semantic trait/Kind로 검토. Array runtime extent/vector+copy 및 sequence count/vector+swap 차이; 단순 파일 병합·stack 4096·legacy 삭제의 무조건 적용 반려/보류. 기존 generator는 generic Xcdr2Only alias 경로를 emit; 외부 소비자 UNKNOWN. 표준 XTypes 1.3 §7.4.1.1.1 Table 31 및 §7.4.2/7.4.3, STAT/SUP_STATIC; RTI 7.5.0 공개 API, Fast DDS v3.3.0, OpenDDS v3.34.0, Cyclone DDS 0.10.5 비교 근거를 파일 원장에 기록. 성능/ABI/link-map/실제 Core 검증 NOT MEASURED/OPEN. 1.4 beta는 normative 승격 금지.

다음 AR-008A-02: StaticTypeSupport.hpp, StaticFinalStructCodec.hpp, StaticScalarCodec.hpp, StructureTypeSupportConversion.hpp, CollectionTypeSupportConversion.hpp, CanonicalBoolean.hpp 및 실제 static/generated/installed consumer의 원문과 canonical STAT/SUP_STATIC/SUP_CONVERT를 확인하여 AR-P1-11/AR-P2-08/AR-P2-10 세부 판정; 이어 우선 P0 IDL parser 및 NativeData. 168/32/25 최종 판정 및 목표 구조 확정 전 코드 변경 없음. 008 PARTIAL / 009b HOLD / WP13/14 G1~G7 OPEN; configure/build/compile/link/install/test/CI/benchmark 금지, [skip ci], main/DynamicType/canonical/pinned Core/009a 불변.

## 2026-12-16 — AR-008 독립 리뷰 수신 완료 / 자체 전수 재검토 착수 (DCR-522)

사용자 승인: Gemini의 최종 리뷰에 대한 자체 전수 검토를 새 대화에서 이어간다. **독립 리뷰 수신 완료(리뷰어 보고 168/168 열람, P0 5/P1 13/P2 12/P3 2, 설계 CONDITIONAL GO / 제품 NO-GO); 자체 전수 판정 미완료.** 기준 HEAD `5ab3ed35b1bbde9ea4e53b6f11e2773273ea55c3`, 제품 최종 변경 `0f0ae35a5fec8cbcb7d9550f28433a94e6d5a995`, review snapshot `5842238ec38afd1847696bd2e157ae6487b4b026`. 원문 design/r2_3/AR_008_GEMINI_FINAL_168.ko.md (57,550 bytes, Git blob b9b0327754db469aa373401d65f8de4190045b84); design/r2_3/AR_008_FILE_REVIEW.tsv (168/168 경로·blob·외부 제안 일치, 자체 판정 0/168 UNREVIEWED); REVIEW_DISPOSITION_R23.tsv의 AR-P* 32개 PENDING. 이 기록이 이전 REQUEST READY/PENDING 상태를 대체한다. 자체 일부 예비 관찰은 결론이나 완료 증거가 아니다.

다음 세션 최우선 AR-008A: 모든 168개 파일의 실제 원문·함수/템플릿·호출자·include·빌드/설치/링크/ABI·수명·budget·실패 원자성·성능 가설·OMG 조항/벤더 version/tag/path 근거로 외부 제안을 독립 재검토하고, 각 행 ACCEPT/PARTIAL_ACCEPT/REJECT/DEFER와 정확한 목표 경로/결정(KEEP/MERGE/SPLIT/MOVE/REMOVE/REFACTOR/DEFER), 대안·검증 계획을 기록. 32건 이슈와 22 선택 모듈+3 scope, 11 관리 그룹, 42 canonical 계약의 의미/대응 관계를 각각 전수 판정. 실제 caller 검색은 제품 외 tests/examples/generated/install consumers도 포함(읽기만); 외부 근거 부재는 UNKNOWN, 실측 NOT MEASURED. 168개 파일/32개 이슈/25 모듈·영역의 독립 검토 및 목표 구조·정확한 before/after 파일 목록과 DAG 확정 전 제품 변경하지 않는다. 118~128 파일은 외부 가설, 목표 강제 금지. 실제 구조 변경·계약 변경은 사용자 승인 후 진행.

008 PARTIAL / 009b HOLD / WP13/14 G1~G7 OPEN 유지. configure/build/compile/link/install/test/CI/benchmark 금지, [skip ci], expected HEAD 비강제 커밋. main/DynamicType/42 canonical/pinned dds-cdr/009a 보존. 상세 DESIGN_CHANGE_REVIEW.ko.md §5 참조. 이번 배치는 리뷰 문서와 원장만 저장.

## 2026-12-16 — AR-008 중간 독립 아키텍처 리뷰 (REQUEST READY / PENDING)

사용자 요청: 008 종료 전에 전체 기능 적정성(OMG/RTI/Fast DDS/OpenDDS/Cyclone DDS 비교), 11 승인 관리 그룹↔22 CMake 모듈 및 실제 target/모듈 간 관계, 168 제품 파일 전수의 적정 수/구성·통합 가능성 및 차별화 기능을 독립 검토한다. 대상 제품 SHA `0f0ae35a5fec8cbcb7d9550f28433a94e6d5a995`. 필수 기준/모듈별 현황/리뷰 결과 형식은 기존 design/r2_3/DESIGN_CHANGE_REVIEW.ko.md §4, DCR-521. 새 보고서/제품 파일 없음. 현재 리뷰 요청 준비 완료, 독립 리뷰 자체는 미실시. 신규 확장/구조 범위 확대 중단; 근거 있는 기존 계약 결함 수정·통합만 수행. AR-008 결과 보정 후 009b 직전 종료 리뷰; 008 PARTIAL/009b HOLD, WP13/14 G1~G7 OPEN, 기존 실행 금지 및 [skip ci] 유지. 11 관리 그룹/22 내부 CMake 모듈을 혼동하지 않고 승인 범위 변경은 별도 승인.

## 2026-12-16 — RFA-008o21~o22 MULTIROOT 보완 (PARTIAL)

부모 `1fdda8907897c01a295f19f3ec896f636101c356`, DCR-520 PENDING. ordinary Complete 복수 distinct root의 exact reachable union을 기존 wire DFS로 검증하고, 선택 root의 record/edge closure 및 기존 native import를 분리. 단일 root 경로 보존, 새 제품 파일/모듈/include 없음. 중복 root 및 실패 output 보존 fixture 추가. Minimal/SCC/mixed/다른 profile, strict allocator peak, 전체 PSM·메서드·외부 caller 감사 OPEN. 008 PARTIAL, 009b HOLD, WP13/14 G1~G7 OPEN. configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci], 독립 리뷰 PENDING. 상세 design/r2_3/RFA_008O21_O22_MULTIROOT.ko.md.

## 2026-12-16 — RFA-008o28~o32 (SELECTED CLOSURE REVIEW, PARTIAL/HOLD)

부모 `881fa6ccfc9aab5988b36a2926f5a31da6c972a8`, DCR-518~519 PENDING. TypeGraphDraft::put_override의 ordered map 탐색 위치 재사용(lower_bound/iterator/emplace_hint), immutable payload/limit/rollback/snapshot 유지; range replacement fixture 추가. NativeData clone/copy, draft transaction/publication, verified ordinary Complete import/context/discovery 및 CMake 경계, 선정 내부 caller 감사. o27 tree 원장 168/168 SHA/bytes, closure 168/168 SHA, 363 edge/전이 count 일치, lexical cycle 0, static/wire leaf 각 21 이탈 0, canonical42 변경 0; 이번 HPP body 변경 원장 갱신. 신규 제품 파일/모듈/include 없음. 전체 proof scope·strict allocator peak·full PSM·전체 메서드/외부 caller/FSR/ABI 감사 및 실제 검증 OPEN. 008 PARTIAL, 009b HOLD; WP13/14 G1~G7 OPEN, 독립 리뷰 PENDING. fixture 작성만, configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci]. 다음 o21~24 잔여 및 full PSM/공통 엔진 구현과 o28~31 잔여 재감사. 상세 design/r2_3/RFA_008O28_O32_CLOSURE_REVIEW.ko.md.

## 2026-12-16 — RFA-008o27 (COMMON DATA REFERENCE, PARTIAL)

부모 `f044195168b08a9296d2bce77b79114260702b49`, DCR-517 PENDING. typed collection read의 동일 synchronous view를 selector admission과 native lookup에서 재사용하여 owner/lease inspect 중복 제거. nil clone은 native Precondition으로 통일하고 기존 output 보존. 동일 NativeData/LoanLease/selector/budget 유지, 신규 제품 파일·모듈·include 없음. fixture 작성만, configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci]. loan→complex copy의 중간 독립 사본, 실제 비용, 전체 공통 소유권/메서드 감사 및 o28~32 OPEN. 008 PARTIAL, 009b HOLD, WP13/14 G1~G7 OPEN, 독립 리뷰 PENDING. 상세 design/r2_3/RFA_008O27_COMMON_DATA_REFERENCE.ko.md.

## 2026-12-16 — RFA-008o25~o26 (PSM DATA PROJECTION ACCOUNTING, PARTIAL)

부모 `881ed39747c1c765edb1d98b8a3506bf88ca3b07`, DCR-515~516 PENDING. Traditional DAT의 create/get_complex/clone/loan wrapper 논리 객체 extent를 기존 단일 OperationBudget에서 차감하며 loan 발행 전 wrapper admission 유지. Modern DynamicData::type()은 기존 budget-aware DynamicType projection 재사용. 두 PSM 기존 엔진·소유권·반환/예외 정책 유지, 신규 제품 파일/모듈/직접 include 없음. fixture 작성만, configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci]. wrapper control block/실제 peak, full PSM 메서드·ABI, o21~24 잔여 및 o27~32 OPEN. 008 PARTIAL, 009b HOLD, WP13/14 G1~G7 OPEN, 독립 리뷰 PENDING. 상세 design/r2_3/RFA_008O25_O26_PSM_DATA_ACCOUNTING.ko.md.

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

## 2026-12-16 — RFA-008o13~o14 (SOURCE_CLOSURE / CANONICAL_PRESERVATION_AUDIT, PARTIAL)

부모 `ae3bdec4e7a1ee61afcef061325d544cb2b9134c`, DCR-493~494 PENDING. 제품 163개(141 HPP/22 CPP), SHA/byte 원장 163/163, 변경 제품 16개 원문 재조회, manifest owner 109, lexical project include 348개, cycle/module reachability/static leaf(21)/wire leaf(20)/Traditional↔Modern 직접 교차 위반 0, canonical 42 blob 동일. 기존 소형/대형 disposition 참조; 전체 함수 의미/중복/외부 호출자/ABI/실측 및 canonical 메서드별 적합성 증명 아님. 008o7~o12 source changes는 이전 커밋. FRONT_SPI owning diagnostics/peak/work/depth 및 full injected PSM accounting OPEN. configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci]; 독립 리뷰 PENDING, WP13/14 G1~G7 OPEN, 008 PARTIAL, 009b HOLD. 상세 design/r2_3/RFA_008O7_O14_EXECUTION.ko.md, design/r2_3/RFA_008O13_SOURCE_CLOSURE.tsv, design/r2_3/RFA_008O14_CONTRACT_AUDIT.tsv.

## 2026-12-16 — RFA-008o7~o12 (SOURCE_REFACTORED_PARTIAL)

부모 `5e02373d6f4a9dfda0507516ff7eff791a965c1f`, 사용자 승인 008o7~o14, DCR-487~492. 변경 제품 16개, 회귀 fixture 2개. DAT immutable borrow, Draft metadata/lookup, aggregate bound revision, Minimal state iterator, bounded ParseFailure 및 explicit parser PSM preview URI/document. backend virtual ABI 변경 검증 필요; owning diagnostics/peak/semantic 및 full PSM accounting OPEN. 008o13~o14 원장/계약 정적 감사 계속. configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci], WP13/14 G1~G7 OPEN, 독립 리뷰 PENDING, 008 PARTIAL, 009b HOLD. 상세 design/r2_3/RFA_008O7_O14_EXECUTION.ko.md.

## 2026-12-16 — RFA-008o6 (TYPE_OBJECT_WIRE_PUBLIC_PLACEMENT / LARGE_FILE_DISPOSITIONS, PARTIAL)

부모 `8db1d36db6ebb2e73df5a82fb28a6ccf0f3f9c32`, DCR-485~486 PENDING. Minimal/Complete Wire 공개 비템플릿 정의 21+23개를 기존 wire_core 단일 source TypeObjectWire.cpp로 이동. 44개 선언/정의 본문 및 private 구간 동일 정적 대조; 기본 인자는 HPP에 유지. DTO/CDR wire leaf 내부 closure만 사용. 기존 격리 fixture를 TypeIdentifier Minimal/Complete encode/decode 왕복 executable로 변경(작성만). 163 제품(141 HPP/22 CPP) SHA/byte 전수 일치, 345 lexical project edges, 109 manifest owner, lexical cycle/module reachability/static/wire leaf violation 0, TypeObjectWire 내부 transitive closure 18개 전부 허용 leaf. 기존 대형 16개 실제 원문/책임 개별 disposition 기록; 함수 의미/외부 호출자/링크/ABI/실측 비용은 OPEN. NativeData core/access, draft edit/template, wire/native discovery/import/Minimal 의미 및 FRONT_SPI owning diagnostics/peak/depth/semantic accounting와 full injected PSM composition 잔여. canonical 42, single TypeArena/NativeData/registry, pinned dds-cdr, main/DynamicType, 009a 보존. configure/build/compile/link/install/test/CI/benchmark 미실행; 독립 리뷰 PENDING, WP13/14 G1~G7 OPEN; 008 완료 선언 금지, 009b HOLD. 상세 design/r2_3/RFA_008O6_TYPE_OBJECT_WIRE.ko.md, design/r2_3/RFA_008O6_LARGE_FILE_DISPOSITION.tsv.

## 2026-12-16 — RFA-008o5 (SMALL_HEADER_DISPOSITIONS / COMMON PARSER DIAGNOSTICS, PARTIAL)

부모 `f99b82e02a82966a857fe28ba4cfe7f50e49fb94`, DCR-483~484 PENDING. 64개 기존 <100줄 HPP 실제 원문 재조회 및 FSR 개별 source disposition(호환/공개/경량/계약/template/compiled entry) + 현재 직접 product includers/leaf 경계 원장 작성. XML 비설치 private IntegerExpression alias 8줄 삭제, ScopedIntegerConstants/XmlTypeSource 및 2 XML fixture를 기존 detail evaluator로 직접 연결. Binary128Literal private UInt/charge/digit/power10을 AnnotationLiterals.cpp 익명 namespace로 이동(84→19줄, 이름 정규화 본문 동일), NativeConversion private trim CPP 익명 namespace(17→14줄). TypeParser 최종 실패에서 기존 COMMON OperationBudget::record_failure로 Validation 또는 root publication failure 기록(추가 allocation/budget debit 없음, status/조건/출력 swap 순서 정규화 동일); 성공/최초 오류 보존 fixture 추가 미실행. FRONT_SPI의 owning source diagnostics/URI·line·column ParseFailure, exact peak/depth/semantic accounting 및 완전한 injected PSM composition은 OPEN; legacy global slot과 표준 PSM static API 무단 변경 없음. 162 제품(141 HPP/21 CPP) SHA/byte 162/162, 343 lexical project edges, 109 manifest owner, cycles/module reachability/static/wire leaf/PSM direct cross 0. 소형 현재 63 HPP; 대형 16 파일. 008 전체 PARTIAL, 009b HOLD. 다음 NativeData core 및 Access / TypeGraphDraft / DynamicCodec plan+encode / large TypeObject/Discovery, full function semantics/performance/PSM/FRONT_SPI 잔여. configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 및 독립 리뷰 OPEN. canonical/main/DynamicType/pinned Core/009a 기능 불변. 상세 RFA_008O5_SMALL_HEADERS_FRONT_SPI.ko.md.

## 2026-12-16 — RFA-008o4 (DAT / DRAFT / DECODER SOURCE PLACEMENT, PARTIAL)

부모 `7107a3387690371fef8bfe6b73fc9c17cdc2384c`, DCR-480~482 PENDING. 사용자 008 전체 연속 진행 지시. NativeData core의 member handle/권한 조회 13 및 equality template 3+비템플릿 2를 기존 NativeDataAccess.cpp로, union/sequence 구조 변경 12를 새 NativeDataMutation.cpp로 동일 DAT object owner 이관. 5개 원문 segment byte-identical, CPP-local template 교차 0(lexical); NativeData.cpp 4537→3740, Access 1146→1573, Mutation 378. TypeGraphDraft 11개 import/build/publish/metadata copy 정의 기존 본문 보존 CPP 이관, PublicationWork/Failure private nested 정의 CPP, independent_sidecar 익명 namespace; 1845→1256 HPP+631 CPP. 기존 type_builder module compiled object owner에 등록, split binding_model runtime→type_builder 직접 link, single product/preview 기존 object 수집 유지. DynamicCodec의 GraphReader/DynamicDecoder 21 정의 segment 원문 그대로 DynamicDecode.cpp 이관(1471→1090 +387), 기존 wire_core 단일 owner. 신규 CPP 3 정당화 FSR-001/005/006; 클래스/상태/엔진/설치 archive 추가 없음(분리형 build-only type_builder runtime만 추가). 원장 163(142 HPP/21 CPP) SHA/bytes 163/163; module 109 owner(93 HPP/16 CPP), 344 lexical include, cycles/reachability/static+wire leaf 이탈 0. 실제 build/link/ABI/성능 OPEN; canonical/main/DynamicType/pinned Core/009a 기능 불변, 009b HOLD. 전체 008 PARTIAL; 008o5 소형/대형 파일별 근거·공개 PSM/FRONT_SPI 진단 및 성능 경로 계속. configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 상세 RFA_008O4_DAT_DRAFT_DECODER.ko.md.

## 2026-12-16 — RFA-008o3 (WIRE_LEAF_SOURCE_ISOLATION_FIXED, OVERALL_PARTIAL)

부모 `81fa02986ff4fbe1cb354333084655a5135c6246`, DCR-479 PENDING. DCR-478 P0의 OrdinaryTypeInformation.hpp→MinimalXcdr2.hpp→TypeObjectImport.hpp 실제 include 위반을 소스에서 제거. OrdinaryTypeInformation 3 / OrdinarySccPairEvidence 2 / ClosedSccPairEvidence 6 기존 비템플릿 검증 함수(총 11개)의 선언/signature 및 전체 본문 동일 대조, 새 adapters/dds_cdr/OrdinaryTypeInformation.cpp에 이관하여 기존 xtypes_wire_core 소유 1회 등록. Header는 MinimalXcdr2Wire.hpp, TypeLookupDto 및 기존 허용 wire/Core 계약만 직접 include; ArenaLimits는 전방 선언, native caller는 기존 명시 MinimalXcdr2/CompleteXcdr2 또는 TypeArena include 필요. TypeInformationAdvertisement/TypeInformationWire/MinimalSccIdentityEvidence 본문 byte-identical. 855→514 HPP +450 CPP, 기존 20개 wire 및 21개 static allowlist 변경 없음. 격리된 generated OBJECT fixture xtypes_type_information_isolated 추가(C++17 is_complete<ArenaLimits> false 및 decode API 확인, 미실행). 최신 RFA_008O_SOURCE_AUDIT.tsv 160 제품(142 HPP/18 CPP) blob/bytes 160/160, 341 project include edges, 107 detail/module CPP owner, lexical cycle/module reachability/static leaf/wire leaf/PSM direct cross 모두 0. P0 소스상 closure 수정, 실제 compile/link/install/ABI/외부 transitive caller/독립 리뷰 OPEN. 기존 009a proof, strict native import, budget, atomic output, class layout, pinned Core/main/DynamicType 불변. 009b HOLD. 64 소형 HPP/16 대형 파일 및 NativeData core/TypeGraphDraft 등 잔여 의미·구조·비용 감사 OPEN; full FRONT_SPI diagnostics/peak accounting/PSM composition OPEN. configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 사용량 직접 조회 불가 1배치 저장. 상세 RFA_008O3_WIRE_LEAF_ISOLATION.ko.md.

## 2026-12-16 — RFA-008o (FULL_PRODUCT_LEXICAL_AUDIT_RECORDED, SOURCE_REFACTORED_PARTIAL)

부모 `e7e989af87bb73aeaa41eed3e97256034147c7ba`, DCR-477~478 PENDING. 사용자 008 전체 지시로 008l/m/n 실제 개선 및 008o 전체 제품 원문/lexical 감사. 159 제품(142 HPP/17 CPP) 원문/줄/UTF-8 bytes/Git blob SHA 159/159, design 제외 비제품 시험/소비자/도구 134개에서 10개 symbol lexical caller 검색(총 293 경로). RFA_008O_SOURCE_AUDIT.tsv. placement_name/retained_text/retained_verbatim_count를 BindingModel.cpp 익명 namespace로, DynamicType::get_verbatim_text_count out-of-line; debit_descriptor_context를 DescriptorModel.cpp 익명 namespace로 이동. DescriptorContext 불필요 include 제거, IDL HPP는 TypeParser.hpp만 include(008k 32→17줄), CPP 직접 grammar/std include. 확인된 직접 test 2개. 93 detail/14 module CPP 단일 owner; project direct include 336 edges, manifest reachability 위반 0, lexical cycle 0. static leaf 21개 closure 이탈 0, PSM 13개 직접 교차 0. **P0 기존 wire leaf closure defect**: 20개 allowlist 중 OrdinaryTypeInformation.hpp가 비허용 MinimalXcdr2.hpp를 include(실제 CompleteObjectImport native 검증 및 ArenaLimits 사용); 009a 의미 보존 필요, 무근거 allowlist 확대/단순 include 치환 금지. 64 소형 HPP/17 대형 파일 식별; selected 공유 경계 유지 근거 확보. 전체 함수 의미/외부 caller/ABI/실측 및 native/wire projection 물리 분리, NativeData core/TypeGraphDraft/대형 wire/소형 개별 감사/full FRONT_SPI diagnostics/peak accounting/PSM composition OPEN. 008 전체 PARTIAL, 009b HOLD. configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN, canonical/main/DynamicType/pinned Core/009a 기능 불변. 상세 RFA_008O_FINAL_SOURCE_AUDIT.ko.md.

## 2026-12-16 — RFA-008l/m/n (SOURCE_REFACTORED_PARTIAL)

부모 `6d64c9e877450477560c8c009e1ea602399c1936`, DCR-474~476 PENDING. 사용자 008 전체 진행 지시. FSR-001~010 적용: Binding boundary의 exception classifier 단일화(성공 inline, failure만 active catch rethrow), Modern result 직접 재사용, IDL private Failure/check/require CPP 익명 namespace로 이동, 기존 IDL 문법 및 status 본문 정규화 동일. 소형 COMMON/arena/type_builder 헤더는 static leaf·계약·실제 호출 및 설치 호환 미증명으로 강제 삭제 금지. NativeData.cpp의 bound read/LoanLease/StagedWrite 및 private text_units template 포함 116 정의 항목을 src/NativeDataAccess.cpp로 이동(동일 DAT object owner, 기존 HPP/단일 state/authority 불변; 5676→4537 +1146 줄, 추가 template cross-TU lexical witness 0). BindingFacade 45 구현 항목(restore_builtin, DynamicType 11, Builder 22, Factory 10 + private template 1)을 기존 BindingModel.cpp로 이동, DescriptorComparison 32 기존 정의를 DescriptorModel.cpp로 재배치, 본문 45/45 및 comparison section과 DAT segment 동일 확인. BindingFacade 638→434줄, BindingModel 1216→910, DescriptorModel 459→1082. 기존 99/008j 이관 반복 없음(32 정의는 CPP 간 책임 재배치). Parser CPP 직접 include 보강, HPP 전이 include는 caller/외부 호환 미증명으로 유지. 기존 binding_mapping_test에 exception 분류/Modern error fixture 추가만. 159 제품(142 HPP/17 CPP), 신규 CPP 1개 정당성 FSR-001/005, 새 모듈/엔진/archive 없음. NativeData core/TypeGraphDraft/공개 PSM 및 전체 include/소형 헤더 caller 감사 OPEN; 008o source inventory/audit 계속, 009b HOLD. configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN; canonical/main/DynamicType/pinned Core/009a 불변. 상세 RFA_008LMN_SOURCE_PLACEMENT.ko.md.

## 2026-12-16 — RFA-008k (RULES_APPLIED / INVENTORY_RECORDED, PARTIAL)

부모 `340090b3391e687a5a166bacee6785d78fd1e4d8`, DCR-473 PENDING. 사용자 승인 FSR-001~010을 AGENTS.md 최상단에 명시, 2026-12-15 파일 수 강제 목표 폐기 지침 유지. RFA-006h5의 152개 현행 경로와 최신 manifest의 6개 추가 CPP를 합친 158 제품(142 HPP/16 CPP), tree SHA/bytes 및 93 detail HPP/13 src CPP의 단일 manifest owner를 대조. 8개 이번 원문 재확인 + 13개 직전 동일 HEAD 원문 리뷰 근거를 구별 기록; 나머지 줄 수/전체 caller/실제 함수 책임 OPEN. [RFA_008K_FILE_STRUCTURE.ko.md](design/r2_3/RFA_008K_FILE_STRUCTURE.ko.md), [RFA_008K_FILE_INVENTORY.tsv](design/r2_3/RFA_008K_FILE_INVENTORY.tsv). 제품·시험·CMake 변경 없음; 원장과 지침 적용 배치. 008l 소형/유틸 및 TU-local caller 감사 후 안전한 실제 통합부터, 008m 대형 파일, 008n BindingFacade/Mapping/Traditional/Modern/Parser/Provider/Descriptor 및 include, 008o 전체 최종 감사. 기존 99개 이동과 008j 이관 반복 금지. 009b HOLD, 009a 유지. configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 사용량 직접 조회 불가 1배치 저장.

## 2026-12-16 — RFA-008j (PARTIAL, descriptor/parser/provider responsibility)

부모 `1b6f98440b0869300646f315852716189e27c0a4`, DCR-470~472 PENDING. 기존 99개 이관 원장/009a 유지. DescriptorProperties/Context/Construction의 12 비템플릿 구현을 기존 binding_model 소유 src/DescriptorModel.cpp로, TypeParser의 5 공통 entry/admission/publication 구현을 기존 type_parser 소유 src/TypeParser.cpp로 분리. 중첩 sequence/map 이름 생성의 단일 bound 임시 vector를 call-local pointer/count로 대체하고 자동 이름 검증 시 descriptor 전체 copy 대신 effective name view를 사용(기존 이름 cap/steps/검증 순서 보존, 이름 재계산은 유지). Mapping require의 성공 경로 inline 유지, 실패 exception 생성은 BindingModel.cpp로 이동. Legacy provider의 전체 문서 검증/이름 검색 구현을 TypeParser.cpp로 공통화, 기존 inline global slot/명시 provider 분리 및 예외/문서 순서 유지; Modern TypeProvider 첫 root와 Traditional 공통 named load가 소비된 vector의 TypeRef를 move. ExternalTypeSource의 직접 set include를 CPP로 이동, 나머지 transitive include/외부 caller 감사 OPEN. 3 기존 시험에 nested map name/자동 이름/legacy duplicate/nil/owning move fixture 작성만. 22 modules/93 detail HPP/13 module CPP/104 tests, 정적 manifest ownership/DAG 누락·중복 0; 제품 158(142 HPP/16 CPP), 기존 설치 archive 수 유지 설계. 실제 configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci], independent review/ABI/performance OPEN. BindingFacade 잔여·BindingMapping 및 Traditional/Modern 무거운 공개 method 배치·전체 WP08/09 caller/include 및 FRONT_SPI diagnostics/peak budget/PSM composition OPEN. 009b HOLD, canonical/main/DynamicType/pinned Core 불변. 사용량 직접 조회 불가 1배치 저장. 상세 RFA_008J_DESCRIPTOR_PARSER.ko.md.

## 2026-12-16 — RFA-008i (PARTIAL, physical placement continuation)

부모 `6ee1f33ec5ca8d322252b27ed0884aaf1d756f05`, DCR-466~469 PENDING. 사용자 008 잔여 구조 최적화 요청으로 009a 유지 후 008i 재개. IDL private Session 및 parse, annotation literal/binary128, DescriptorComparison/BuiltinApplication/BindingFacade 공통 비템플릿 구현, BindingDataReference 복합/조회/loan 경로를 기존 함수 본문 보존 방식으로 각각 4 CPP 이관. 7 HPP 268178→91081 bytes, 99 이동 기록(Session class 1 포함). 작은 scalar/constexpr/templates 및 기존 public PSM facade 유지. CMake module source 단일 소유 11 CPP, 22 modules/93 detail HPP/104 tests 유지. 분리형 build-only runtime과 단일 설치 preview/product archive를 기존 object owner 재사용으로 연결; 실제 compile/link/install/ABI/성능 OPEN. 제품 156(142 HPP/14 CPP), 파일 수 강제 목표 없음. canonical/main/DynamicType/pinned Core/009a 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci]. 남은 008i: 전체 WP08/09 caller/file inventory 및 header include 최소화, DescriptorProperties/Construction/Mapping 및 public Traditional/Modern 비템플릿 배치, 중복 책임/legacy provider 검토, 실제 링크/설치/독립 리뷰 gate; 009b HOLD. 상세 RFA_008I_PHYSICAL_PLACEMENT.ko.md. 사용량 직접 조회 불가.

## 2026-12-16 — RFA-009a (PARTIAL, independent DTO/Lookup ownership)

부모 `3562b836399162161743201e9a02541e04983b82`, DCR-465 PENDING. WP05/10 TOBJ_DTO/TYPEID/LOOK 계약 및 현행 9 detail HPP 소유권 대조. TypeObjectDto/TypeLookupDto를 type_object_dto INTERFACE(기존 foundation만 의존), TypeLookupStore를 type_lookup INTERFACE로 분리; LOOK closure는 3 modules/21 HPP, DAT/TypeRef/arena/parser/CDR 비의존. 이전 20 module 전이 header closure 동일, 기존 type_object/type_discovery header compile 선택 유지, WP10 lookup 시험 추가. ordinary/SCC/mixed deadline 전후 검사 및 지역 response candidate 발행 공통화, 내부 중첩 vector 후보 제거; 기존 도메인/한도/누적 budget/lock/출력 보존 및 seal authority 유지. TypeLookupDto 직접 표준 include 보강. 새 독립 type_lookup_boundary_test 작성(미등록/잘못된 domain/한도/예산/foreign deadline/만료/역행/continuation/출력 보존). JS manifest/tree 정적 대조 22 modules/93 detail HPP/104 tests/7 DAT CPP 단일 소유 및 DAG/선택 header direct include 정상. 제품 152 유지. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]; WP13/WP14/G1~G7 OPEN; canonical/main/DynamicType/pinned Core 불변. 계정 사용량 직접 조회 불가, 1배치 종료. 다음 RFA-009b TYPEID/TW ordinary/SCC canonical identity 및 projection/import retained collection provenance 교차 책임 감사; 이후 LOOK/REGISTRY/MATCH 및 RFA-010/011/012 OPEN. 상세 RFA_009A_LOOKUP_BOUNDARY.ko.md.

## 2026-12-16 — RFA-008e–h (008a–h 소스 disposition 기록, 검증 PARTIAL/OPEN)

부모 `884474fc762e4cd2356ae71978f016040cc52df7`, DCR-461~464 PENDING. 사용자 008 전체 요청: Traditional ReturnCode 상수/역변환을 기존 BindingMapping numeric authority로 통합, descriptor/interop wrap_model 공유; DAT COMMON status translator를 mapping layer로 이동(legacy data_binding_status adapter 유지). Modern Struct/Union root annotation 추가를 공통 add_root로 통합(기존 immutable projection의 unique list를 순회, vector 복사/hash set 생성을 제거), DynamicData type projection 재사용. binding_model INTERFACE 7 HPP/13 tests 이관, no DAT/parser/CDR, 기존 dynamic_type/psm2012 compatibility closure 및 test label 유지. JS manifest/tree 검사: 20 modules/93 detail HPP/103 tests/7 DAT CPP 단일 소유, 기존 19 header closures 동일, 선택 11 HPP 직접 include/13 test transitive include 정상. 182 Traditional/73 Modern 후보 원장 전체에 lexical/macro witness 기록(174 name,60 macro,13 no token,8 class absent in selected public headers); 13 public HPP 직접 cross-include 0. 이것은 AST/overload/표준/ABI 검증이 아님. 008a~h 소스 조치/유지 및 잔여 기록 종료, full FRONT_SPI/PSM composition, 정확한 memory/budget/diagnostic, per-method/ABI 및 007 잔여 OPEN. 제품 152(142 HPP/10 CPP), configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]; WP13/WP14/G1~G7 OPEN; canonical/main/DynamicType/pinned Core 불변. 계정 사용량 직접 조회 불가. 다음 009 범위 확인(WP05/10 후보), 010/011/012 및 승인 gate까지 OPEN 추적. 009 미착수. 상세 RFA_008H_FINAL_AUDIT.ko.md 및 RFA_008_FINAL_DISPOSITION.tsv.

## 2026-12-16 — RFA-008b–d (PARTIAL, provider/source/semantic admission)

부모 `ffeab071109e3c3b22194e030b03cbdeb8e94016`, DCR-459~460 PENDING. 기존 ExternalTypeLoading의 공통 load/검증 경로에서 provider 획득을 분리하고 명시 owning legacy provider 경로(load_uri_from/load_document_from) 추가; 전역 slot은 기존 공개 preview 호환에만 유지, explicit 경로 fallback 없음. FRONT_SPI injected TypeParser는 독립 유지. IDL/XML/root/include overflow-safe extent/allowance 및 resolver 결과 후보 검증 공유, 초과 결과·실패 시 output 보존 및 provider 소비 환불 없음. 기존 grammar의 UTF-8/empty/cycle/duplicate include 및 traversal 차감 정책 유지; root에서 크기 거부를 UTF-8 검사 전 수행하도록 admission 순서 일부 변경. ScopeArena caller snapshot step typed debit, IDL/XML shared freeze 경로에서만 ValidationStepsExceeded를 BudgetExceeded로 구분, 독립 local length_error 유지. 신규 provider/oversize fixture 작성만. full FRONT_SPI diagnostics, full PSM composition, session peak/depth/정확 semantic budget OPEN. 제품 152(142 HPP/10 CPP), 19 modules, 103 test entries 유지. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]; WP13/WP14/G1~G7 OPEN; canonical/main/DynamicType/pinned Core 불변. 사용자 008 전체 진행, 사용량 직접 조회 불가. 다음 008e~h binding mapping/placement/audit. 상세 RFA_008BCD_PROVIDER_ADMISSION.ko.md.

## 2026-12-16 — RFA-008a (PARTIAL, WP08/09 parser and lexical ownership)

부모 `6a3d38476646e941c8e573906add04300d262f3e`, DCR-458 PENDING. 007h9 소스 disposition 이후 008 착수; 활성 execution plan 116~145/WP08·09, X08~10/X12 및 FRONT_SPI/IDL/XML 대조. 기존 dynamic_type의 8 HPP를 annotation_literals(4) 및 type_parser(4) INTERFACE owner로 분리; parser closure는 57 detail HPP, DAT runtime/PSM/CDR 비의존. 기존 dynamic_type 및 이전 17 module 전이 header closure 그대로, legacy test selection/label 및 WP08 선택 유지. annotation_string_descriptor_test owner 이관, parser-only 실제 IDL/주입 backend 및 예산 fixture 추가(103 test entries). TypeParser의 IDL/XML root vector overflow/논리 budget 차감 공통화, root 검증 시 first snapshot arena/metadata를 한 번 pin. 기존 legacy global ExternalTypeLoading은 compatibility로 유지, 명시 injected parser는 fallback 없음; 공개 PSM/설치 경로/CPP owner 변경 없음. JS manifest 텍스트 대조 19 modules/93 HPP/103 tests, 기존 closure 동일, DAG 정상. 제품 152(142 HPP/10 CPP) 유지. 실제 configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN; canonical/main/DynamicType/pinned Core 불변. 계정 사용량 직접 조회 불가 1배치 저장. 다음 008b legacy provider/injected resolver·session/diagnostics/semantic budget 및 IDL/XML 공통 책임, 이후 WP09 public binding mapping/placement 및 종합 audit; 009 미착수. 상세 RFA_008A_PARSER_BOUNDARY.ko.md.

## 2026-12-16 — RFA-007h9 (A01–A13 소스 disposition 기록, 전체 검증 PARTIAL/OPEN)

부모 `960e7c7d29a261bd35b3f424dd4b8d715af0809f`, DCR-455~457 PENDING. 사용자 007 전체 요청: h6 typed step 분류, h7 sidecar 누적 예산, h8 sample boundary/import/topic rollback, h9 최종 소스 재감사. builtin optional/custom shared_ptr lexical 계상 타입 불일치 수정, caller/local 동시 부족 시 더 엄격한 cap/동률 caller, 동일 counter alias 중복 차감 방지; 회귀 시험 작성만. A12 lower model header-only 유지 결정: builder-only INTERFACE 및 isolated no-CDR view 유지, DAT 7 CPP 기존 object owner, split/single-product archive 경계 보존. A13 Git tree/manifest 텍스트 대조 17 modules, 93 detail headers, 102 tests, 7 DAT CPP, 누락/중복 0 및 DAG 순서 정상. 제품 152(142 HPP/10 CPP) 유지. [최종 감사](design/r2_3/RFA_007H9_FINAL_AUDIT.ko.md), [A01–A13 원장](design/r2_3/RFA_007_FINAL_DISPOSITION.tsv). 전체 caller/AST/API/ABI, 성능, 완전 예산 계측, 복합 mutation journal 및 A05 wire projection 잔여 OPEN. 007 소스 배치별 조치/유지 결정 기록 종료, 적합성 완료 선언 아님. 008 미착수; 다음 활성 계획의 008 범위 확인, 기존 OPEN 항목 010/011/012 및 승인 gate에 추적. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]; WP13/WP14/G1–G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 계정 사용량 직접 조회 불가. 원격 HEAD는 실제 branch 조회로 확인한다.

## 2026-12-16 — RFA-007h8 (PARTIAL, A03/A09 physical sample boundary and transactions)

부모 `344672c8b23f911273fc772035c6cf704621fb19`, DCR-453~454 PENDING. 현재 commit의 비-design C++ HPP/H/CPP/CC/CXX 전체 283개(93 detail+190 기타), blob SHA 대조 및 SampleIndex/StructureSampleIndexView/VariableCollectionIndexLayout 어휘 검색: TypeView 정의와 4 test caller만 확인. 2 class+SampleIndex 본문 5602 UTF-8 bytes 그대로 기존 DAT ValueLayout.hpp로 이동; schema StructureSlotLayout/ArrayIndexLayout/variable_collection_element_limit는 TypeView 유지, no-CDR/view isolated closure 역의존 없음. type_view sample test 2 block을 신규 DAT sample_index_view_test로 그대로 옮기고 schema bound fixture 유지, 3 다른 test 직접 include 갱신; 102 manifest test entries. detail include 경로 변경(외부 caller/ABI 미검증), 공개 PSM 변경 없음. import_type의 전체 State copy 제거: 신규 slot/cache append만 허용, 실패 시 slot cutoff 이후 imports/legacy_schemas 제거 및 counters 복원(실패 경로 O(cache), 성공 경로 전체 copy 없음); topic lowering은 기존 single-slot transaction 재사용 + put_override strong guarantee. 남은 복합 copy에 imports.size step debit 추가, local admission 정책 변경. annotation legacy import allocation/cap retry 및 COMMON publish fixture 작성만. 제품 152(142 HPP/10 CPP), 17 modules 유지, configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]; WP13/WP14/G1~G7 OPEN; canonical/main/DynamicType/pinned Core 불변. 사용자 007 전체 진행, 사용량 직접 조회 불가. 다음 A12/A13 최종 배치 및 accounting/복합 mutation 잔여 disposition, 008 미착수. 상세 RFA_007H8_SAMPLE_TRANSACTION.ko.md.

## 2026-12-16 — RFA-007h7 (PARTIAL, A06/A08 sidecar publication accounting)

부모 `1cd5ad3e10f815f739d8d09e9fc4dc348daf658a`, DCR-452 PENDING. 기존 annotation declaration initialize/indexed apply, MemberDefaultBuilder explicit/unknown, NumericRangeBuilder add/freeze의 local validation cap을 유지하며 COMMON 발행에서만 shared step을 연결하는 with_validation_step_limit 도입; 성공/실패 실제 legacy step delta 정산, local exhaustion 분리. AnnotationDeclaration alias walk 기존 resolve_alias_node 재사용. copy_metadata의 imported/local record 방문(제외 포함) 및 선택된 custom/schema/default/range/usage/builtin/collection payload insertion/snapshot 논리 items/bytes charge 추가. 기존 exception/size_t publication 및 standalone builder 의미 유지; 모든 내부 lookup, implicit defaults, allocator overhead, comparison/semantic temporary storage, depth 등 완전 계측 아님. ABI별 성공 item/byte exact threshold 및 1 부족 fixture 작성만. 6 HPP/1 test 수정, 제품 152(142 HPP/10 CPP), 17 module 유지. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN; canonical/main/DynamicType/pinned Core 불변. 사용자 007 전체 진행, 사용량 직접 조회 불가. 다음 A03/A09/A12/A13 및 잔여 metering disposition, 008 미착수. 상세 RFA_007H7_SIDECAR_BUDGET.ko.md.

## 2026-12-16 — RFA-007h6 (PARTIAL, A07/A08 typed validation step failure)

부모 `cd984563b6ed263efbe22226085bef7b28ffd042`, DCR-451 PENDING. 기존 length_error 호환 ValidationStepsExceeded 및 debit_validation_steps로 shared draft/arena alias/semantic/metadata order/range/equality step 부족을 구분. publish_draft는 caller/local 초기 cap 비교로 BudgetExceeded/LimitExceeded 구분(동률 caller), 독립 sidecar constructor/add/freeze의 typed 실패는 local LimitExceeded 유지. annotation schema/lexical comparison 실패 시에도 실제 소비된 step을 caller counter에 전달. 기존 legacy exception category 유지; exact type 변경은 review 대상. shared step 전체 부족 sweep 및 local cap fixture 작성만. sidecar 내부 budget 및 A03/A09/A12/A13 잔여, 008 미착수. 제품 152(142 HPP/10 CPP), 17 module 유지, configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]; WP13/WP14/G1~G7 OPEN; canonical/main/DynamicType/pinned Core 불변. 사용자 007 전체 진행 요청, 사용량 직접 조회 불가. 상세 RFA_007H6_STEP_FAILURE.ko.md.

## 2026-12-16 — RFA-007h5 (PARTIAL, A07/A08 COMMON publication boundary)

부모 `b051f577d1eb465fbeaed4d2c068f2df937d0eaa`, DCR-450 PENDING. 승인 BLD_CORE/COMMON 원문 대조. publish_draft Status/noexcept adapter를 기존 build_many_impl 및 cumulative freeze/metadata consistency에 연결; caller-owned output은 candidate 완성 및 legacy steps 정산 성공 후 swap. PublicationWork는 legacy step delta를 명시 COMMON charge 전/종료 시 정산, root/output record, reachable node/edge/descriptor 2회 copy 및 graph freeze/Kahn의 선정 논리 비용을 사전 차감(실제 heap/RSS/완전 CPU 계수 아님). explicit charge 실패 BudgetExceeded, draft local cap LimitExceeded, legacy length_error는 원인 구분 불가로 LimitExceeded; typed legacy step failure, sidecar 내부 item/byte/step, 실제 depth 정책 및 완전한 accounting OPEN. 최초 terminal diagnostic Publication 기록, root 순서/중복/shared snapshot 및 실패 output 보존. 기존 exception/size_t overload 정책 유지. allocation/step/item/byte/invalid root/late failure fixture 작성만. 152 제품(142 HPP/10 CPP), 17 modules 유지. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN; canonical/main/DynamicType/pinned Core 불변. 사용량 직접 조회 불가 1배치 저장. 다음 A07/A08 sidecar 및 typed budget 실패 개선, A03/A09/A12/A13 잔여, 008 미착수. 상세 RFA_007H5_PUBLICATION_BUDGET.ko.md.

## 2026-12-16 — RFA-007h4 (PARTIAL, A09 single-slot annotation transaction)

부모 `807ba10aa2b3d50d4885ec85a508e3d95f53be2f`, DCR-449 PENDING. TypeGraphDraft의 annotation member default 및 missing member ID 편집에서 전체 State 복사 대신 기존 stage로 단일 Slot을 준비·교체하고 기존 build(root) 검증 실패 시 displaced Slot 및 items/bytes/edges 원상복구. 기존 stage의 descriptor/edge/storage 검증과 immutable snapshot, owner/witness 유지. 해당 2 경로의 사전 step debit은 slot 1+annotation_deps+parameter 수로 변경(전체 복사 제거에 따른 의도적 admission 변경); build 자체는 기존 독립 validation_steps 정책 유지. allocation sweep 및 unresolved dependency 사후 실패 fixture 작성만. 복합 import/annotation insertion/callback/usage transaction은 그대로; COMMON publish_draft full budget/status 및 나머지 A03/A07~09/A12/A13 OPEN. 152 제품(142 HPP/10 CPP), 17 module 유지. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN; canonical/main/DynamicType/pinned Core 불변. 사용량 직접 조회 불가 1배치 저장. 상세 RFA_007H4_SLOT_TRANSACTION.ko.md.

## 2026-12-16 — RFA-007h3 (PARTIAL, A05 retained collection identity)

부모 `4532c7d54a1558784f47e307091c1ca67afe1415`, DCR-448 PENDING. 승인 MDL/VIEW/BLD_CORE 및 DCR-018/NAMED_COLLECTION_MODEL 원문 대조. 기존 CollectionDeclarationIdentity의 단일 arena-bound map을 유지하며 named RequireTypeObject/anonymous RequireTypeObject/record 없음(InferFromSemantics)을 구별. 기존 named-only 생성자와 name/visit 호환, 명시 RetainedFormsTag 및 record/visit_records 추가. validate_collection_identities, collection_identity, set_collection_identity Status/OperationBudget 경로(논리 lookup/visit/name/string 차감, 실제 heap/RSS 아님), draft override/tombstone 및 기존 publication/remap 재사용, replace_type metadata retarget 차단, exact equality에 form 추가. 기존 valid_complete_name 이름 검증 정책 유지(엄격 IDL FQN/표준 전체 검증 아님). importer 기존 named-only policy/verified wire evidence/native projection 변경 없음; anonymous decoded import 및 plain eligibility/TypeIdentifier projection 연동 OPEN. 4 제품 HPP 및 3 시험 수정(실패/예산/할당 fixture 작성만), 152 제품(142 HPP/10 CPP), 17 module 유지. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]. 다음 A07~09 발행 COMMON budget/status 및 transaction copy, A03/A12/A13 잔여; 008 미착수. WP13/WP14/G1~G7 OPEN, canonical/main/DynamicType/pinned Core 불변. 사용량 직접 확인 불가, 이번 1배치 저장. 상세 RFA_007H3_COLLECTION_IDENTITY.ko.md.

## 2026-12-16 — RFA-007h2 (PARTIAL, A12 builder-only module boundary)

부모 `ca3641d96c60f2c3c4bf266f215929106468f7b2`, DCR-447 PENDING. detail 93 HPP 직접 include 및 legacy layout lexical 참조 확인(전체 AST/외부 호출자 아님). TypeGraphDraft/TypeBuilderCore/AnnotationMemberInsertion 3 HPP는 경로·본문 그대로 type_builder INTERFACE module 소유로 분리; model_ref/annotations/type_view만 직접 의존, DAT/runtime/parser/PSM/CDR 비의존. 7 builder 시험 소유 이관, 기존 dynamic_type 선택/CTest label 및 WP03/08/09 coverage 유지. dynamic_type/psm2012_bridge 기존 소비자 direct dependency 추가. JS 원문 manifest 검사: 17 module, 93 HPP, 101 test 단일 소유, DAG 순서 및 기존 16 module 전이 header closure 동일; type_builder closure 7 module. 실제 CMake configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]. 제품 152(142 HPP/10 CPP) 유지, 신규 archive 없음. 007 전체 완료 아님: A03 legacy sample 물리 책임/외부 caller, A05 requirement/status/view, A07~09 full OperationBudget/status/graph+sidecar debit 및 State copy, A12 lower CPP 실제 owner/link, A13 전수 증거/독립 리뷰 OPEN. 다음 잔여 007 보완, 008 미착수. canonical/main/DynamicType/pinned Core 불변. RFA_007H2_BUILDER_BOUNDARY.ko.md 참조; WP13/WP14/G1~G7 OPEN. 사용자 다중 배치 진행, 계정 잔여량 직접 조회 불가.

## 2026-12-16 — RFA-007h1 (PARTIAL, A01/A02/A03/A06/A08 보완)

부모 `d6b5b3c36b27e9e353752750f26fa54fb26666dd`, DCR-446 PENDING. 사용자 007 전체 진행 지시에 따라 추가 소배치. freeze 내 두 Kahn 검사에서 private CycleScratch incoming/ready 용량 재사용, 검사 정책 및 SCC 유지. TypeArena key projection도 기존 cumulative alias adapter 사용. GEN의 가변 collection extent 계산을 TypeView의 schema-only variable_collection_element_limit로 분리하여 sample index 객체 생성 제거; legacy StructureSlotLayout/StructureSampleIndexView/ArrayIndexLayout/VariableCollectionIndexLayout 유지. 15 선정 실제 caller 및 18개 adapter source lexical scan(일부 중복)에서 FixedScalarKeyLayout/GEN/type_view_test 의존 확인, NativeData/ValueLayout/BindingDataReference/codec 직접 참조 없음; 전수 외부/AST 감사 아님. DeclarationMetadata 및 MetadataContracts에 opt-in cumulative consistency path 추가, draft cumulative build에서 기존 sidecar remap 이후 동일 steps에 order/default/range 검사 연결; legacy by-value 정책 유지. 6 제품 HPP, 1 host GEN HPP, 3 시험 변경, 제품 152 유지. 승인 collection requirement/status view, COMMON publish_draft items/bytes/graph debit, 실제 sample 책임 이동·lower CPP owner 및 full caller/ABI/성능/독립 리뷰 OPEN. RFA_007H1_REFINEMENT.ko.md. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]; WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용자 다중 배치 요청에 따른 보완, 계정 잔여량 직접 확인 불가.

## 2026-12-16 — RFA-007b2~007g (PARTIAL, 사용자 전체 007 요청)

부모 `b659d750025a55306d1eb219db2a3e98e6f9bfd9`, DCR-440~445 PENDING. 007b2 A02 cumulative alias adapter 및 VIEW 4 caller 기존 walk 재사용, A04 equality visited key 비소유화(work TypeRef owner 유지); A03 sample/schema 분리 및 GEN 경계는 기존 호환성/전체 caller 미확인으로 물리 이동 보류. 007c A05 collection declaration name draft override/clear/import remap, 기존 immutable sidecar 및 shape/name validator 재사용; A06 composition/sidecar 독립 의미 유지. 007d 기존 build_many engine에 opt-in cumulative size_t freeze 경로 추가(legacy 정책 유지), State copy에 override debit 추가; 전체 COMMON Status/OperationBudget items/bytes/metadata consistency/graph debit 및 transactional copy 최적화 OPEN. 007e ScopeRegistry complete validation 공통화, scope source binding/factory 독립 책임 유지. 007f CMake manifest 및 interface/no-CDR split owner 원문 검토; 실제 링크/설치 계약 확인 전 lower model CPP 강제 이동 보류. 007g 선정 범위 종합 원장 RFA_007BG_REVIEW.ko.md. 6 제품 HPP/3 시험 변경, 제품 152(142 HPP/10 CPP), CMake/새 제품 owner 변경 없음. 시험 작성만, configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]; 외부/AST/full ABI/표준 전수/독립 리뷰 및 WP13/WP14/G1~G7 OPEN. RFA-007 전체 완료 판정 아님: 다음 007h 잔여 A03/A05~A09/A12/A13 해소 후 008 진입. canonical/main/DynamicType/pinned Core 불변. 사용량 직접 조회 불가; 사용자 다중 배치 지시로 선정 범위 동시 반영.

## 2026-12-16 — RFA-007b1 (PARTIAL, FND_GRAPH/MDL A01)

부모 `ee6e3987be9684e8630092e1616297a5bfc15d7d`, DCR-439 PENDING. TypeGraph::has_inline_cycle 및 TypeArenaBuilder::validate_recursive_shapes의 중복 Kahn 순회를 TypeGraph private has_filtered_cycle 템플릿으로 통합, TypeArenaBuilder friend만 접근. inline edge/all node와 all edge/non-Struct·non-Union induced node 정책 분리, 중복 edge/고립·제외 노드, 오류 순서/문구, 기존 graph cap 및 SCC Kosaraju/alias/semantic budget 정책 유지. 새 제품 파일/클래스 없음. graph_test에 parallel inline 및 indirect return, arena_test에 empty induced graph 및 map duplicate dependency fixture 작성(미실행). RFA_007B1_GRAPH.ko.md 및 DCR-439. 제품 152(142 HPP/10 CPP) 유지; scratch/실제 시간·메모리 개선 미입증. 007b A02~A04 alias/VIEW/equality 및 caller audit 다음(007b2), 007c 이후 미착수. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN, independent review PENDING. canonical/main/DynamicType/pinned Core 불변. 사용량 직접 조회 불가로 소배치 1개 종료.

## 2026-12-16 — RFA-007a (PARTIAL, WP02/03 audit)

부모 `85d73e68708acae66ee97ec3949d2802cc1e5f2c`, DCR-438 PENDING. RFA-007a (PARTIAL): 사용자 지시로 007 시작. 승인 FND_GRAPH/MDL/VIEW/BLD_CORE/BLD_SCOPE 5개 원문 대조; WP02/03 historical candidate 41 HPP(27/14, 486553 bytes) 전체 SHA/size/lexical source 검사, 15 downstream/test 파일 247 lexical symbol lines, 1427 type/alias/signature 후보 원장(AST 함수 개수 아님). 13개 책임/최적화 후보: Kahn traversal 의미 보존, 기존 alias/SCC 재사용, VIEW sample vs schema index/GEN, existing collection identity sidecar 및 draft edit contract, existing build_many + caller budget/status 및 arena.freeze() budget restart, transaction copy, scope and module owner. RFA_007A_INVENTORY/SYMBOLS/CALLER_WITNESSES/FINDINGS 및 report. 007a audit 배치 완료(제품 source 변경 없음); 제품 152(142 HPP/10 CPP). 다음 007b / DCR-439 후보. 전체 caller/AST/외부 ABI/main 비교 및 actual configure/build/compile/link/test/install/CI/benchmark 미수행 [skip ci]; WP13/WP14/G1~G7 OPEN, DCR-438 PENDING. canonical/main/DynamicType/pinned Core 불변.

## 2026-12-16 — RFA-006h5 (PARTIAL, 006h source batch 종료, 007 미착수)

부모 `6b8f394872384ac93261b793636e343f9bf082b8`, DCR-437 PENDING. RFA-006h5 (PARTIAL, 006h 계획 소스 배치 종료, 007 미착수): 최종 재감사 중 GraphWriter 15/GraphReader 17/DynamicEncoder 6/DynamicDecoder 4 총 42 non-template 정의를 기존 DynamicCodec.cpp 이관(본문 byte-identical 재검증, bind_sample default arg는 header에만 유지). DynamicCodec.hpp 87206→48211, CPP 41766→84740 bytes. 006h2~5 총 65개 함수 정의 이관(12+10+1+42), h1 NativeConversion CPP 1 삭제. 8개 대상 HPP 합계 172630→109481 bytes(-63149, 약 36.58%); 제품 152(142 HPP/10 CPP), 006g 153 대비 -1, 001 163 대비 -11. 173행 최종 file ledger(152 current + 21 deleted, source evidence 등급), manifest exact detail HPP 93/src CPP 7/wire HPP 31, static allowlist wire 12+detail 9 전체 원문 direct include lexical closure 및 staged/installed wire list 일치 확인. 5 installed alias 및 4 typed conversion/1 builtin declaration, DAT authority/independent no-CDR Registry 유지. giant umbrella/신규 owner 없음. 전체 external caller/AST/actual build/link/install/ABI/inline/performance OPEN; file count 수치 최적성 확정 아님. 006h1~5 예정 구조 정리 범위 종료, 잔여 기능/추가 source candidates 별도 WP 추적, 007은 사용자 다음 지시 전 미착수. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN, DCR-433~437 독립 리뷰 PENDING. canonical/main/DynamicType/pinned Core 불변.

## 2026-12-16 — RFA-006h4 (PARTIAL, RFA-007 HOLD)

부모 `4ecc4698f26f04ba8f6006655f9eeef5dac35819`, DCR-436 PENDING. RFA-006h4 (PARTIAL, 007 HOLD): register_builtin_string 비템플릿 본문 byte-identical 기존 DynamicTypeSupport.cpp 이관, 기존 설치 선언 header 및 scope 유지(1604→539 bytes). TypeRegistry는 no-CDR split type_discovery interface 소비 경계라 wire CPP로 강제 이동하거나 DAT owner에 역의존 추가하지 않고 header 유지. pin_execution/find/find_record snapshot candidate는 mutex 내에서 확보, caller 이전 output release/발행은 lock 밖으로 이동; register_verified의 rollback에서도 인자 execution owner 유지 위해 등록당 shared_ptr copy 1회 추가. 조회 실패 output/예산/identity 기존 의미 보존. complete_xcdr2_test에 이전 shared_ptr custom deleter가 registry 재조회하는 witness 및 별도 실패 보존 추가, 기존 execution fixture budget 여유 확대(미실행). Registry HPP 8473→9148 bytes; 두 header 합계 10077→9687, CPP 44733→46226. 제품 152(142 HPP/10 CPP) 유지. 전체 registry evidence/endpoint lease/typed/static registration/ABI 미완, 외부 include caller 미검증. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. DCR-436 PENDING. 다음 006h5 재감사. canonical/main/DynamicType/pinned Core 불변.

## 2026-12-16 — RFA-006h3 (PARTIAL, RFA-007 HOLD)

부모 `9f85ef2cdf11808c720d3abbdb2a88cd4411b22a`, DCR-435 PENDING. RFA-006h3 (PARTIAL, 007 HOLD): scalar/collection/structure conversion의 10개 non-template admission/path 함수 본문 그대로 기존 DynamicTypeSupport.cpp 이관. 4개 conversion HPP의 legacy DynamicExecutionTypeSupport 명칭/직접 include를 canonical DynamicTypeSupport로 교체(동일 alias type); StaticTypeSupport의 독립 template/friend 계약 유지. HPP 합계 54942→48109(-6833), CPP 35815→44733 bytes. 4개 설치 header는 field pack/typed template별 사용 및 외부 include 호환성을 보존하기 위해 유지; giant umbrella/별도 converter engine 없음. 제품 152(142 HPP/10 CPP). 실제 compile/link/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. DCR-435 PENDING. 다음 006h4 registry/builtin, h5 최종 파일 재감사. canonical/main/DynamicType/pinned Core 불변.

## 2026-12-16 — RFA-006h2 (PARTIAL, RFA-007 HOLD)

부모 `d1db980cbdd6a3cb7dbd1adde1fde6959bd587c1`, DCR-434 PENDING. RFA-006h2 (PARTIAL, RFA-007 HOLD): DAT/Serialization/KEY/GEN 배치 재검토. GraphSizer 7개 비템플릿 함수, CanonicalKeyProjection lower 2 overload/append_structure, BoundKeyHash calculate 및 CPP 내부에서만 사용하는 private visit template 총 12개 정의를 기존 DynamicCodec.cpp로 byte-identical 이관. DynamicCodec.hpp 94760→87206 UTF-8 bytes, CanonicalKeyProjection.hpp 12851→3474, 합계 header 107611→90680(-16931, -15.73%); CPP 23076→41766. 기존 layout/plan/KeyHash authority, budget, key ordering, Core calculator/codec 본문/작은 accessor 유지. 신규 제품 파일/타깃 없음; 설치 product에서 canonical key 및 graph actual sizing/encoding direct symbol fixture 추가(미실행). Static leaf allowlist/GEN emitted generic primitive headers 유지, 4 XCDR2 alias + DynamicExecutionTypeSupport compatibility header는 설치 소비자 경로 때문에 유지. NativeData 24 template 선언/정의 후보 및 private storage/loan/stage closure, FixedScalarKeyLayout/Writer 별도 static 책임 확인; 이번 배치 물리 통합 없음. IR DAT 의존 및 full schema semantics, GraphWriter/Reader/Encoder/Decoder의 HPP 이관/inline 비용, complete include closure 및 실제 외부 caller OPEN. 제품 152(142 HPP/10 CPP) 유지. RFA-006h3 typed conversion 파일 통합/배치 다음, h4 registry/builtin, h5 재감사 gate; 필요 시 추가 DYN/DAT placement 배치. 007 HOLD. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용량 직접 조회 불가 1배치 종료.

## 2026-12-16 — RFA-006h1 (PARTIAL, RFA-007 HOLD)

부모 `0e4c8416794c5d6d39b2c84d3ef6c61803646cdf`, DCR-433 PENDING. RFA-006h1 (PARTIAL): 사용자 지시로 007 진입 HOLD. 001~006 물리 파일 재감사 개시. 001 기준 inventory 163, 003 이후 143(20 전용 파일 제거), 004~006 CPP 10개 신규로 153; 현재 153 tree 및 역사 제거 20개를 173행 ledger로 갱신(원문 검토 여부/결정 구분). 004 DAT 18-file 역사 감사, 005g/h, 006g, 003l 교차 원장 재대조; 현재 선택 source 및 14개 빌드/검증 설정 원문 검사. NativeConversionPlan.cpp 3개 정의를 기존 NativeConversion.cpp로 byte-identical 이관하고 CPP 1개 삭제, XTypesModules.cmake 단일 owner 수정; 두 공개 header 및 plan/execute 책임·동작 불변. DAT archive object extraction granularity 변경은 실제 link/size 검증 OPEN. 제품 153→152(142 HPP/10 CPP), 최초 163 대비 순감 11. 5개 설치 호환 alias header는 외부 호환성/실제 caller 확인 전 유지. 006h2 DYN/SUP HPP/CPP+005 alias/GEN 실제 caller 및 include closure, 006h3 conversion 파일 배치, 006h4 registry/builtin/packaging, 006h5 001~006 재감사 gate 후보; 전체 153 원문/AST/외부 caller 감사 완료 아님. 007은 최적화 종료 판정 전 시작 금지. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]; WP13/WP14/G1~G7 OPEN, canonical/main/DynamicType/pinned Core 불변. 사용량 직접 조회 불가; 이번 1배치 저장.

## 2026-12-16 — RFA-006g (PARTIAL, 검증 OPEN)

부모 `ec1cd4dc4601adf85f3676f2d486c050fe0f2302`, DCR-432 PENDING. RFA-006g (PARTIAL): WP11 SUP_COMMON/SUP_DYNAMIC/SUP_STATIC/SUP_CONVERT/REGISTRY/DDS_COMPOSE 및 현재 주요 실행 source/006c placement/005h backlog/verification group 대조. TypeSupport::serialize_into_checked 공통 helper로 공통 및 NativeData 직접 span publication 통합; 기존 size/encode/copy debit 및 bare/common profile 선택 보존, written/budget/sample 객체와 span 중첩 시 무변경 InvalidArgument. 일반 실패 written=0, 중첩은 written 자체를 변경하지 않는 예외. TypeSupport base 생성/복사/이동 protected 계약 반영. 기존 80KB 양 endian fixture에 direct/common overlap/short span/denied/byte equality 시험 작성(미실행). 제품 153(142 HPP/11 CPP) 유지. 006a~g 요청된 구조 정리 및 주요 source 감사 범위 종료, 전체 WP11 계약 완료/독립 승인 아님. RX set/reader bind/SizeProof/key prebind/PrintOptions/Static typed metadata/REGISTRY evidence lease/DDS_COMPOSE 및 AST/전체 caller/ABI/성능 OPEN. 005h IR/SIZE/KEY/GEN backlog 유지. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용량 직접 조회 불가 1배치 종료. 다음 RFA-007 후보: WP02/03 TypeModel/TypeBuilder 책임 및 호출자 감사(기존 restart 우선순위에 따른 제안; 범위 확정 후 실제 소스 이관), 이후 WP08/09 및 WP05/10; RFA-010/011/012 순서 유지.

## 2026-12-16 — RFA-006f (PARTIAL, 검증 OPEN)

부모 `317e55c63b9a53f77c7d33da27d025a8bce3a060`, DCR-431 PENDING. RFA-006f (PARTIAL): Traditional/Modern DynamicData 및 BindingDataReference, PsmDynamicCodec, SUP_DYNAMIC/SUP_COMMON 실제 대조. DynamicTypeSupport::owning_root 단일 private admission으로 기존 4개 BindingDataReference root access 및 신규 framed 2개 경로 통합; nil/loan/무효 root 거부, 기존 bind view_type availability와 DAT read/decode 권한 검사 보존, hot path 추가 shared_ptr copy/할당 없음. 내부 PsmDynamicCodec에서 canonical DynamicTypeSupport 사용 및 명시 serialize_framed/deserialize_framed_exact 추가, 기존 bare API 의미와 독립 TX/RX profile 유지. 두 PSM public headers/ABI 및 TypeModel/DynamicType 불변. PSM fixture에 bare/framed 분리, independent frame TX/RX, common/direct byte 대조, malformed rollback, shared vs clone, nil/loan rejection 및 이전 output 보존 추가(미실행). 제품 153 유지, 별도 codec/PSM layer 없음. 전체 SUP_DYNAMIC/SUP_COMMON, 다중 RX 및 표준 PSM 승격/실제 DDS entity 연동/AST/외부 caller/ABI OPEN. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용량 직접 조회 불가, 1배치 종료. 다음 RFA-006g WP11 종합 감사.

## 2026-12-16 — RFA-006e (PARTIAL, 검증 OPEN)

부모 `452871126146c73ede635a04b58b0db9a07d24d5`, DCR-430 PENDING. RFA-006e (PARTIAL): 승인 REGISTRY 및 현재 ordinary registration/Complete evidence/DynamicTypeSupport/TypeSupport 계약 대조. 중복 등록은 동일 native snapshot+Complete root+paired Minimal 유무/bytes+binding identity(주소/공유 owner)로 판정, metadata-only와 execution 충돌 유지. DynamicTypeSupport::register_execution은 동일 immutable State를 pin하는 const 실행 복사본을 생성하여 caller mutable handle 재대입과 등록 실행 분리; 등록 시도마다 1 step/1 item/sizeof(DynamicTypeSupport) 추가 debit/allocation(반복/충돌 비용 추후 검토). 기존 단일 names/tokens map에 metadata-only RegistrationRecord/find_record 추가, 실패 출력 보존. unregister는 node extract 후 mutex 해제 뒤 최종 owner 파괴, 기존 execution pin과 metadata snapshot 수명 유지. Complete 시험에 idempotence/충돌/mutable reassignment/paired metadata/pin lifetime fixture 추가(미실행). 제품 153 유지, 별도 registry/store 없음. injected TypeLookupStore/evidence closure pin/EndpointSupportLease/participant integration/batch/retained cap/정적 등록 및 외부 caller 감사 OPEN. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용자 006d/006e 요청 범위 종료, 사용량 직접 조회 불가. 다음 RFA-006f PSM 연동.

## 2026-12-16 — RFA-006d (PARTIAL, 검증 OPEN)

부모 `25b782de03e31f5c926d328e50bed513919d3f5f`, DCR-429 PENDING. RFA-006d (PARTIAL): ValueLayout::resolve_alias를 기존 ValueLayout.cpp에 추가하고 Scalar/Collection 및 resolve_structure_member의 3개 alias 순회 경로 통합. 기존 edge debit 유지, empty/out-of-range/corrupt edge 방어 및 실패 index 보존. 구조체 select_child/map_field의 MemberId/선언 owner 조회를 공통 resolve_member로 통합; 실제 TypeRef/layout provenance, ext/key/optional/external/non_serialized, staged publication, static leaf DAT 비의존 유지. Text/NativeConversion 및 지원 profile 확대 없음. alias 및 empty support fixture 추가(미실행). 제품 153 유지. 전체 SUP_CONVERT typed/evolution/try_construct 및 AST/외부 caller 감사 OPEN. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용자 006d/006e 명시 요청; 사용량 직접 조회 불가. 다음 RFA-006e registry.

## 2026-12-16 — RFA-006c (PARTIAL, 검증 OPEN)

부모 `871b9d84ccdc33868751460b0d038005900a0c5f`, DCR-428 PENDING. RFA-006c (PARTIAL): 통합 DynamicTypeSupport의 private State 정의와 56개 비템플릿 함수 정의를 DynamicTypeSupport.cpp로 이관. 기존 본문 byte 단위 보존, HPP 39225→13295 bytes, CPP 34767 bytes. operator bool/기본 생성자/2 text template 및 shared_ptr 선언은 HPP 유지. 이전 include alias/실제 호출자의 전이 include 호환은 보존, 전체 include closure 최소화 OPEN. 기존 xtypes_wire_core 단일 source owner, static/wire leaf allowlist 불변; 분리형 dynamic target wire→DAT runtime 순서 및 Complete 등록 시험의 명시 DYN 의존 추가. 설치 제품 support create/vtable/codec/size/owner fixture 작성(미실행). 제품 153(142 HPP+11 CPP), 신규 엔진 없음. 전체 SUP_DYNAMIC/SUP_COMMON/IR/SIZE/KEY/GEN, AST/external caller, compile/link/install/ABI/성능 검증 OPEN. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용자 006b/006c 요청 범위 종료. 다음 RFA-006d SUP_CONVERT.

## 2026-12-16 — RFA-006b (PARTIAL, 검증 OPEN)

부모 `ad797d0fcfd07b01c7d9d663936e4b2f9954aae7`, DCR-427 PENDING. RFA-006b (PARTIAL): 기존 DynamicTypeSupport 및 DynamicExecutionTypeSupport 구현을 단일 DynamicTypeSupport final : TypeSupport와 immutable State로 이관. 이전 이름/include는 alias만 유지. named create/bind는 기존 name debit/registry snapshot/PSM root 공유, bare PSM은 기존 codec API와 새 shared State debit(1 step/1 item/sizeof(State)) 및 이름 없는 binding authority 거부. static leaf forward alias, registry/DAT friend, scalar/collection/structure 변환의 private state 경로를 layout accessor로 변경. named 복사 handle 동일 identity 및 bare 권한 거부 PSM fixture(미실행). 제품 152 유지; 새 엔진 없음. 모든 외부 caller/AST 및 실제 compile/link/ABI/성능 미검증. SUP_COMMON/IR/SIZE/KEY/GEN 미완. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]; WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용자 006b/006c 명시 지시; 사용량 직접 조회 불가. 다음 RFA-006c 비템플릿 CPP 이관.

## 2026-12-16 — RFA-006a (PARTIAL, 검증 OPEN)

부모 `c935f1f8b8817aba459c65ae6d5aeefd691311a6`, DCR-426 PENDING. RFA-006a (PARTIAL): WP11 SUP_DYNAMIC의 composition/facade/registry/PSM/변환 실제 원문 및 승인 SUP_DYNAMIC/SUP_COMMON과 고정 main 지원 경로를 대조. DynamicExecutionTypeSupport::State의 중복 DynamicSupportOptions 제거, 기존 immutable DynamicTypeSupport만 TX/RX 설정 소유. facade의 size/maximum/serialize/deserialize는 동일 설정을 참조하고 StructureTypeSupportConversion 10개 graph admission 호출은 같은 실행 설정으로 연결. 이름/binding identity, 기존 PSM bare API, native layout/codec/registry evidence, 기존 budget 및 표본 소유 경계 유지. 독립 TX/RX framing, caller options 변경, RX disable 및 실패 표본 보존 fixture 추가(미실행). 제품 152 유지, 새 엔진 없음. 전체 SUP_DYNAMIC 단일 클래스 이관, SUP_COMMON/IR/SIZE/KEY/GEN 및 외부 caller 감사 OPEN. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용량 직접 조회 불가 1배치 종료. 다음: RFA-006b 실제 SUP_DYNAMIC ownership/CPP 경계 및 registry/PSM caller 계속 감사.

## 2026-12-16 — RFA-005h (PARTIAL, 검증 OPEN)

부모 `8f88f65b08473231b1cb629b7c0d2701323e1ade`, DCR-425 PENDING. RFA-005h (교차 책임 소스 감사 + 부분 이행): X03~X05/X07/X11/X13을 승인 IR/WIRE_SCHEMA/DYN/SIZE/GEN 및 현재 NativeSchema/SerializationIR/WirePlan/GraphMaximum/KEY/GEN/SUP source와 대조. 검증된 NativeSchema의 FINAL struct(필수, nonexternal, Discard) schema-only plan compile을 추가하고 native/schema member reserve/alias child/required list 처리 공통화. schema-only plan의 LayoutAddress는 0, execution admission 및 직접 graph size/write/read 입구 거부. 선언 array extent 조회 일치, 비-bound kind는 Unknown. XCDR1/2 inherited gap 및 8-byte semantic/native proof, binding 거부/예산 실패/array fixture(미실행). 제품 152 유지, 신규 엔진 없음. 전체 IR DAT 비의존/aggregate/실제 native binding/KEY/SIZE/GEN 및 SUP_DYNAMIC 책임 이관은 OPEN. 005a~h 요청 배치 소스 감사 범위는 종료, 계약 완료/독립 승인 아님. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용량 직접 조회 불가 1배치 종료. 다음: RFA-005 잔여 source boundary 및 WP11 SUP_DYNAMIC (RFA-006 후보), 이후 WP02/03/08/09/05/10 교차 책임 감사.

## 2026-12-15 — RFA-005g2 (PARTIAL, 검증 OPEN)

부모 `c2e91fe5af2b4238c4e6f79b9fcb27cf4e17e29a`, DCR-424 PENDING. RFA-005g2 (PARTIAL, source 재감사 보정): 005b의 trailing optional 필드 명시 default initializer로 aggregate initializer의 strict warning 위험 감소, PrimitiveWirePlan의 schema-only validity를 명시해 기존 native moved-from empty 의미 복원, schema-only graph shape validation만으로 recursive Unbounded를 발행하지 않도록 native evidence gate 유지. moved-from 및 arbitrary recursive schema Unknown fixture 보강(미실행). 005g의 실제 wire archive owner 및 HPP/CPP 배치 불변, 제품 152. 005c~g source 부분 반영 종료, 전체 schema-only aggregate/native binding/KEY/GEN 계약 미완, 다음 005h 교차 감사 및 잔여 source 이행. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용자 005g까지 명시 지시, 사용량 직접 조회 불가.

## 2026-12-15 — RFA-005g (PARTIAL, 검증 OPEN)

부모 `2775f04f4e3363724f4246e637e5260f67d7a494`, DCR-423 PENDING. RFA-005g (PARTIAL): WirePlan native/schema의 중복 state allocation/budget/publish 통합, 기존 native/schema fill 및 GraphMaximum 5 비템플릿 정의를 DynamicCodec.cpp로 이관. 기존 xtypes_wire_core 단일 archive source owner, private model include만 추가; static/wire leaf staging/설치 allowlist 유지. 설치 소비자 DYN/SIZE link fixture 추가(미실행). DynamicCodec.hpp 115179→93657 UTF-8 bytes, CPP 21069 bytes. 4개 Boolean/Int32 XCDR2 alias header는 실제 product 및 staged/installed allowlist에 포함되고 이전 GEN 생성물에 의존할 수 있어 유지(신규 GEN은 공용 template 사용). 제품 152(142 HPP+10 CPP), 파일 수 강제 목표 없음. 전체 schema/native binding, schema-only aggregate/KEY/GEN, DYN remaining HPP 및 독립 검증 OPEN. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용자 005g까지 명시 지시, 사용량 직접 조회 불가. 다음 005h 교차 감사 및 남은 source 계약 이행.

## 2026-12-15 — RFA-005f (PARTIAL, 검증 OPEN)

부모 `00cb3f51e43c136d7dc9b995d1aae8bdd4a7a97e`, DCR-422 PENDING. RFA-005f (PARTIAL): TypeMetadata의 checked_array_extent/bounded_collection_limit를 TypeArena/TypeView 및 DYN schema/native collection trait에서 공유. Host PrimitiveCodecGenerator는 schema-only IR 입력을 지원하고 TypeRef 입력과 동일 emit, 알려진 flag/bound admission, 기존 XCDR2-only primitive template 직접 출력. 생성물에서 DAT/TypeRef/IR include 없음; 기존 설치 alias header는 이전 생성물 호환 유지. TypeRef/schema 동일 생성 text 및 cap fixture(미실행). 전체 GEN ModelDocument/Static IR/SIZE 통합, DAT 비의존 IR header는 OPEN. 제품 151 유지(호스트 도구 제외). configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용자 005g까지 명시 지시, 사용량 직접 조회 불가. 다음 005g.

## 2026-12-15 — RFA-005e (PARTIAL, 검증 OPEN)

부모 `6ad2431c88524dba4fce0f800c99341511ff29db`, DCR-421 PENDING. RFA-005e (PARTIAL): 기존 graph TX/RX immutable native IR을 DynamicExecutionTypeSupport의 canonical key projection lowering에서 재사용(별도 opcode/alias vector allocation/순회 제거 가능); narrow path는 기존 lowering. KeyHash 16-byte threshold predicate를 공통화하여 BoundKeyHash::uses_md5와 finish_key_hash 단일 판정. existing nested/root key selection, Core canonical size/write, binding identity, output preservation 유지. 16/17/unbounded static_assert 및 shared IR key fixture(미실행). schema-only KeyProjection/threshold witness/GEN 공통 lowering은 OPEN. 제품 151 유지. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용자 005g까지 명시 지시, 사용량 직접 조회 불가. 다음 005f GEN/static.

## 2026-12-15 — RFA-005d (PARTIAL, 검증 OPEN)

부모 `cc2e38ad62fe42e91a3d5f36876726e8fea7b823`, DCR-420 PENDING. RFA-005d (PARTIAL): WirePlan collection trait(primitive/array extent/sequence-map cap/alias edge)를 native/schema 공통 helper로 통합, schema-only collection의 알려진 flags/bounds 검증 후 compile. GraphMaximum은 plan.declared_bound를 조회하여 ValueLayout 직접 접근 제거, 동일 Core size proof로 schema/native 최대 계산. known zero/Unknown 구분, 실행 cap을 선언 최대에 사용하지 않음. 신규 시험 fixture bound=5 cap=2의 XCDR2 Int32 sequence exact 24, unbounded Unknown, unknown admission과 이전 plan 보존(미실행). Aggregate schema compile, 전체 SIZE proof 및 static 연계는 OPEN. 제품 151 유지. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용자 005g까지 명시 지시, 사용량 직접 조회 불가. 다음 005e KEY.

## 2026-12-15 — RFA-005c (PARTIAL, 검증 OPEN)

부모 `cb525d574fcd1de1bd1da347890631a41e71f872`, DCR-419 PENDING. RFA-005c (PARTIAL): PrimitiveWirePlan의 기존 native leaf trait/폭/size admission을 finish_traits로 공유하고 schema-only alias/leaf WirePlan compile을 허용. schema-only leaf는 layout 권한 없음, 기존 encoder/decoder 동일 layout gate 유지. 기존 native graph compile/binding과 collection/aggregate schema compile은 아직 OPEN. 신규 엔진/제품 파일 없음. 기존 fixture에서 schema-only compile 성공/실행 bind 거부 및 실패 prior plan 보존으로 갱신(미실행). 제품 151 유지. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용자 005g까지 명시 지시, 사용량 직접 조회 불가. 다음 005d 공통 최대 크기.

## 2026-12-15 — RFA-005b source member provenance (PARTIAL, 검증 OPEN)

부모 `bcadb7b13418a581a41ca4dbab92b84f75e0fa4a`, DCR-418 PENDING. RFA-005b source provenance 첫 이행: WireAggregateMember에 optional source_declaration_index(base-first, non_serialized 제외 전 순번; native 주소 아님), WireSchemaNode에 optional discriminator_try_construct/union_id_policy 추가. NativeSchema는 검증된 layout 선언 및 UnionSpec에서 보존, OrdinaryRemoteSchema는 실제 discriminator flags action만 기존 flags helper로 해석하며 원격 정규 순서/ID 정책은 Unknown 유지. known declaration index 증가 및 union action/policy 적용 위치 검사. 현재 Arena/Complete validator는 union MU=true를 거부(기존 MU=false 누락은 현행 유효 입력 결함 아님). value_layout_test 상속/local-only gap, signed union label/action/policy, complete_xcdr2_test 원격 Unknown/action fixture 작성(미실행). 제품 151 유지(3 제품 수정, 2 시험 수정), semantic schema 복제/신규 엔진 없음. WirePlan native binding은 아직 기존 layout 경로 유지; provenance만으로 layout 권한을 발행하지 않음. 다음 005c: 동일 source 증거 기반 schema compile/native binding 분리, 기존 profile/cap 및 unsupported 거부 보존. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용량 직접 조회 불가 1배치 종료.

## 2026-12-15 — RFA-005a IR lowering 첫 이행 (PARTIAL, 검증 OPEN)

부모 `78fada15bed188160412ff8bb8622d392eb582ef`, DCR-417 PENDING. 승인 IR/SIZE/DYN/GEN/WIRE_SCHEMA 및 현행 SerializationIR/NativeSchema/WireSchema/DynamicCodec/CanonicalKeyProjection/StaticTypeSupport/DynamicTypeSupport/PrimitiveCodecGenerator 원문 비교. 기존 SerializationIR 안에서 native와 full-sample WireSchema의 opcode/alias 해소를 동일 private lowering으로 공유, immutable source variant 한 개 보유; native 추가 projection 없음. schema-only 기존 WirePlan admission Unsupported 및 prior plan 보존. value_layout_test/native_dynamic_codec_extended_test에 unknown/recursive edge/snapshot/alias/실패 fixture 추가(미실행). State byte debit 변화 가능. 제품 151 유지, IR header는 아직 DAT 소유, 전체 SampleProjection/IRNode/KEY/SIZE/DYN compile/bind/GEN 및 정적 DAT 비의존 IR 경계 미완. 상세 design/r2_3/RFA_005A_IR_LOWERING.ko.md. 다음 RFA-005b source member provenance 및 schema/native bind 계약 이관. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], independent review 및 WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용량 직접 조회 불가 1배치 종료.

## 2026-12-15 — RFA-004-7 / RFA-004 소스 구조 정리 종료 (검증 OPEN)

부모 `2f0c073470b6159842746c401640cce56e2d6b36`, DCR-416 PENDING. DAT 18개(10 HPP+8 CPP) 원격 원문/소유권 및 직접 include 33개 재감사, 허용 경계 밖 0(lexical, AST/실행 미검증). 원장 RFA_004_7_FINAL_DAT_AUDIT.tsv 및 보고서 RFA_004_7_FINAL_DAT.ko.md. NativeConversionPlan 동일 immutable layout nodes pointer에서만 WireSchema projection 2→1, relation/plan/Stage 및 별도 layout 검증 유지. native_data_test same/distinct budget, failed plan 보존 및 copy fixture 추가(미실행). 독립 역할 18개 유지, 제품 151개(142 HPP+9 CPP), 내부 101개. SerializationIR WireSchema lowering RFA-005/WP07, archive 실제 link/install/ABI/update WP12/S05-B, 전체 historical 473 lexical 후보 AST/표준/외부 caller 증명 OPEN. RFA-004 7/7 요청 소스 범위 종료일 뿐 WP04/06/07/12 완료나 release 승인 아님. 다음 RFA-005 교차 책임 감사 및 IR/SIZE/DYN/GEN 계약 확인. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], independent review/DCR PENDING, WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-004-6 소스 패키징 범위 완료 (004-6b, 검증 OPEN)

부모 `ee76729a1440e00487831a3c9293d6273a233916`, DCR-415 PENDING. single canonical installed dds::xtypes archive 및 동일 preview artifact/closure, opt-in cross-PSM header gating, runtime import guard, installed_product_consumer fixture(설치 경로만 사용, static allowlist/KeyHash 및 multi-TU/PSM/Complete/XML) 추가. 현재 DAT 8 + Core 10 + optional XML 1 CPP source archive, 제품 151개 유지. DLL/SO ABI/update 검증과 WP12/S05-B OPEN; static 소비자는 재링크 필요. 상세 RFA_004_6_PACKAGING.ko.md. 다음 004-7 DAT 18개 source 책임/의존/중복 최종 감사. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변, 사용량 직접 조회 불가.

## 2026-12-15 — RFA-004-6a 단일 제품 소스 아카이브 설치 경로 (소스 반영, 검증 OPEN)

부모 `bb2b260690af859ed96eb69aff7f7b4adbd3e7a1`, DCR-414 PENDING. 단일 모드 xtypes_wire_core 실제 archive에 EXPORT_NAME xtypes, 설치 dds_xtypesConfig.cmake / dds::xtypes 추가. DAT 8 CPP + pinned dds_cdr object 10개를 같은 archive, XML opt-in은 같은 archive. preview/complete/XML config가 single에서 동일 dds::xtypes, 독립 preview에서는 기존 DAT runtime import. component-only install에 같은 artifact/export, single full header payload 및 manifest 전이 closure; standalone XML runtime 및 헤더 closure 보강. static/wire staged leaf는 LINK_ONLY와 명시 Core include/C++17로 전체 root 노출 방지. DAT 직접 includes foundation/model_ref manifest 명시. source-consumer static archive이며 shared DLL/SO ABI/S05-B 미확정. 다음 004-6b 설치 소비자 fixture, 실제 source graph/packaging 감사. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-004-5 소스 범위 완료 (004-5b, 검증 OPEN)

부모 `129908d7d0a614713c389960772297f8157dcd29`, DCR-413 PENDING. 004-5a NativeSchema/NativeConversionPlan/NativeConversion 10개 비템플릿 원격 원문 body/signature 대조 완료, 기존 DAT object에 3 CPP 등록. WireAssignability 양성의 APPENDABLE unequal count 및 MUTABLE reorder가 writer.members[i] 접근을 보장하지 않는 결함 수정. 현재 flat execution에 없는 count 차이/missing serialized ID Unsupported, 동일 ID 집합은 기존 ValueLayout budget-aware MemberId 역색인 + 원본 선언/slot.child/양쪽 alias/leaf kind 검증 재사용; nonserialized source/optional/external 거부, target local 값 보존. 새 map/plan class/engine 없음. native_data_test reorder, nonserialized, unequal/equal-count missing, plan/snapshot 유지 fixture 보강(미실행). 기존 stage/try_construct 및 WireAssignability 불변. WP06 전체 graph conversion/policy/context/encoding/strong 및 표준 검증 미완. 상세 RFA_004_5_CONVERSION.ko.md. 제품 151(예정), 내부 101, DAT 18. 다음 004-6 단일 제품 link/install/update, 이후 004-7 전체 DAT 최적화 감사. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], DCR-411~413 및 independent review PENDING, WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-004-5a native conversion 물리 분리 (소스 반영, 검증 OPEN)

부모 `423a5a3d2a61bf5493753bdc249ee7116746e84d`, DCR-412 PENDING. NativeSchema 5, NativeConversionPlan 3, NativeConversion 2 비템플릿 함수 총 10개 기존 body 보존 CPP 이관. State/immutable plan accessor 및 기존 클래스 책임 유지; 새 plan/cache/authority/codec 없음. NativeSchema → WireSchema, COMP 기존 WireAssignability 재사용, NativeConversion → 기존 bound/stage/commit_checked 유지. 기존 xtypes_dat_objects manifest에 3 CPP 추가. 원장 RFA_004_5_MOVES.tsv. 다음 004-5b: WireAssignability의 APPENDABLE unequal count/MUTABLE reorder 양의 verdict가 native plan의 positional writer.members[i] 접근을 보장하지 않는 실제 결함 수정, 지원되지 않는 shape 안전 거부 및 기존 plan/target 보존 시험. canonical/main/DynamicType/pinned Core 불변. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-004-4 allocator/resource 소스 범위 완료 (검증 OPEN)

부모 `21cfbcf251683550d0b4871c153b398c1fde134a`, DCR-411 PENDING. live owner SampleStorageByteBudget과 누적 WorkResource 분리 유지. 0-byte reserve/release atomic RMW 제거, upstream 및 nonzero cap/refund 의미 유지. 기존 SampleStorageMemoryResource 3 virtual method CPP 이관, template constructor/allocator/hot ledger HPP 유지. 실제 PMR StructureSlotLayout 시험 사용 확인, prepare_sample_storage는 조사 범위 test caller만 확인되어 전체/외부 caller 증명 전 유지. loan_clone_allocation_test exact cap/rebind/zero/actual allocation failure/overflow fixture 추가(미실행). 기존 xtypes_dat_objects에 src/SampleStorageAllocator.cpp 등록. 상세 RFA_004_4_ALLOCATOR.ko.md. 제품 +1 CPP, 신규 class/owner 없음. 다음 004-5 NativeSchema/NativeConversionPlan/NativeConversion 책임 및 CPP 배치. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 계정 사용량 직접 조회 불가.

## 2026-12-15 — RFA-004-3 소스 범위 완료 (004-3b, 검증 OPEN)

부모 `9d5bd607212fe44f867c977db5888f277abd6476`, DCR-410 PENDING. 004-3a DCR-409의 ValueLayout/TypedBlock/FixedScalarStorage 3 CPP 이관(36 함수+기존 nested WorkResource 1 정의)의 원격 소스 37/37 본문 문자열 및 qualified name 대조 완료. HPP에는 필요한 template/hot accessor와 데이터 배치 유지. Bitmask scalar/bulk 동일 도메인 검사를 기존 FixedScalarStorage private constexpr helper로 공유, 0/>64 및 64-bit shift 방지, 미명명 bit·budget/rollback 보존. 기존 native_block_bytes_test 64-bit bulk fixture 보강(미실행). Enum/Char16/Boolean bulk별 검증/charge/복사 책임 유지. 3 HPP 합계 61646→24325 bytes. 실제 제품 147개(142 HPP+5 CPP), 내부 CMake 16 모듈 93 HPP+4 CPP=97, DAT 10 HPP+4 CPP=14. 나머지 공개/adapter/XML 분리 집계 및 101 manifest tests 상세 `design/r2_3/RFA_004_3_PLACEMENT.ko.md`. 승인 11 WP와 물리 16 모듈 구분. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], independent review 및 WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 다음 004-4 allocator/resource 및 실제 caller 검토. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-004-3a ValueLayout/TypedBlock/FixedScalarStorage 물리 분리 (소스 반영, 검증 OPEN)

부모 `414087bdf7a3d434f62cd6e8ac0e891605fec882`, DCR-409 PENDING. 기존 세 클래스의 독립 책임 및 객체 배치 유지, src/ValueLayout.cpp, src/TypedBlock.cpp, src/FixedScalarStorage.cpp 추가. 비템플릿 32개 및 내부 전용 template 4개, 기존 nested WorkResource 정의 1개 이관(원문 본문 일치, default args 선언에만 유지, constructor initializer 보존). ValueLayout identity 발급은 한 CPP에 위치, 작은 snapshot accessor는 HPP 유지; TypedBlock element_kind/size/width 및 외부 friend/template closure(visit_values/stored/replace/initialize_indexed) 유지; FixedScalarStorage width 유지. HPP bytes 61646→23948, 61.15% 감소(실행/빌드 성능 실측 없음). 기존 xtypes_dat_objects의 module manifest에 3 CPP 추가, 제품/standalone/preview target 동일. RFA_004_3_MOVES.tsv 37행. 별도 클래스, 저장소, Core 구현 없음. canonical/main/DynamicType/pinned Core 불변. 다음 004-3b: 원격 본문 및 의존/중복 후보 재감사, 실제 모듈별 파일 집계, 후속 판단. configure/build/compile/link/test/install/CI/benchmark 미실행, DCR PENDING, WP13/WP14/G1~G7 OPEN. 사용량 직접 조회 불가. [skip ci].

## 2026-12-15 — RFA-004-2 소스 범위 완료 (004-2c 재감사/인계, 검증 OPEN)

부모 `4da24859c2f8aa5b76cad827bc441ffb165b5c2e`, DCR-408 PENDING. 004-2a `cd8bb7754e3db02d9083f85c06a5b6932fbcfcb0`, 004-2b `4da24859c2f8aa5b76cad827bc441ffb165b5c2e`. NativeData.hpp → src/NativeData.cpp 총 340개 정의(비템플릿 326 + 내부 전용 template 14) 원격 원문 재대조: qualified signature/body 337 및 namespace MapKey 전체 3 일치; lexical/string 감사, semantic/AST 증명 아님. HPP 380103→103980 bytes(72.64% 감소), 6186→1462 newline, CPP 330184 bytes/5676 newline. public/BindingDataReference 및 그 transitive template, private state layout 유지. 단일 NativeData/owner/ID/Stage/loan, 고정 dds-cdr 직접 재사용 및 static header allowlist 불변. 실제 DAT object owner, 독립 runtime 또는 single product wire_core, installed preview import와 component closure 소스 배치 반영. `native_data_link_test` 및 `binding_internal_tests/installed_dat_consumer/CMakeLists.txt`의 두 PSM 독립/동시 소비자 fixture 추가(미실행). 상세 `design/r2_3/RFA_004_2_NATIVE_DATA_PLACEMENT.ko.md`. configure/build/compile/link/test/install/CI/benchmark 미실행, DCR-406~408 및 independent review PENDING, WP13/WP14/G1~G7 OPEN. 제품 +1 CPP, CDR/main/DynamicType/canonical 불변. 다음 004-3 ValueLayout/TypedBlock/FixedScalarStorage의 HPP/CPP 배치 및 중복 후보 최적화, 기존 xtypes_dat_objects 재사용. 사용량 직접 조회 불가. [skip ci].

## 2026-12-15 — RFA-004-2b private DAT 구현 및 다중 TU fixture (소스 반영, 검증 OPEN)

부모 `cd8bb7754e3db02d9083f85c06a5b6932fbcfcb0`, DCR-407 PENDING. 004-2a 313개에 이어 NativeData의 기존 nested private 생성자/guard 등 비템플릿 13개 및 CPP 내부에서만 instantiate되는 private template 14개 이관. 두 실제 friend caller(BindingDataReference.hpp, DynamicCodec.hpp)와 잔존 HPP template 내부 호출 조사; public write_root_text, read/replace_typed_block, read/replace_text_values와 그 의존 template(assign_text/write_text_value/rebuild_text), StringSampleStorage/TextValues는 HPP 유지. 원문 body 보존, default args 선언에만 유지. 새 class/추가 heap/별도 CDR 없음. 이관 총 340개(비템플릿 326, private template 14); HPP 103980 bytes, CPP 330184 bytes(이 배치 tree). 모듈 manifest의 CPP 소유권/중복/실제 src inventory 및 직접 include audit를 CheckModuleDependencies.cmake에 연결. binding_internal_tests의 두 TU에서 같은 runtime storage_id, cross-TU write, bound revision 및 stage commit을 확인할 native_data_link_test를 작성(UNITY_BUILD OFF, 미실행). RFA_004_2_NATIVE_DATA_PRIVATE_MOVES.tsv 27행. CMake configure/build/compile/test/link/install/CI/benchmark 미실행, 독립 리뷰 PENDING. 다음 004-2c: 원격 소스 배치 및 잔존 선언/템플릿·설치/링크 경로 정적 재감사, 최종 기록. canonical/main/DynamicType/pinned Core 불변. [skip ci], WP13/WP14/G1~G7 OPEN. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-004-2a NativeData 비템플릿 이관 및 실제 DAT 소유 target (소스 반영, 검증 OPEN)

부모 `5cb14428bf74d70886170d8128044588a4ed305c`, DCR-406 PENDING. NativeData/ConstBoundAccess/LoanLease/StagedWrite 및 공통 MapKey namespace의 비템플릿 함수 정의 313개를 src/NativeData.cpp로 이관(원문 본문 문자열 일치, constructor initializer 유지, static/explicit는 선언만, default args 27개는 선언만, private return type qualification). 단일 NativeData class/StorageState/PayloadState 및 private friendship/형태/allocator/권한 계약 불변. Header 380103→117956 UTF-8 bytes, CPP 311865 bytes(생성 당시 tree), RFA_004_2_NATIVE_DATA_MOVES.tsv 원문 위치 313행. nested private 저장 생성자/guard 및 템플릿은 추가 004-2b 감사 대상. CMake module source owner xtypes_dat_objects 하나; CDR 미설정 독립 DAT는 xtypes_dat_runtime STATIC, single product에서는 기존 xtypes_wire_core에 같은 object 포함(별도 DAT archive 없음). 두 preview 설치 config가 같은 actual runtime export를 import; component-only archive/export 설치 및 complete binding preview link closure, single+XML의 내부 link cycle 방지. CMake configure/compile/link/install/ODR 및 Windows/Linux 실제 검증 미실행, 독립 리뷰 PENDING. 제품 소스 +1 CPP, 별도 클래스·CDR 구현 없음. canonical/main/DynamicType/pinned Core 불변. 다음 004-2b: 남은 nested non-template/템플릿 호출자 및 선언·정의 배치 감사, 다중 TU link fixture 및 최종 기록. [skip ci], WP13/WP14/G1~G7 OPEN. 계정 사용량 직접 조회 불가.

## 2026-12-15 — RFA-004-1 DAT 전체 파일 책임 및 물리 배치 입력 감사 (원장 완료, 검증 OPEN)

부모 `85167238d213a0196eaf7c9df4f6d50f06be4de7`, DCR-405 PENDING. 현재 CMake dynamic_data 소유 헤더 10/10(승인 DAT 6 및 WP06/07 인접 4) 원문 전체 조회, tree blob SHA 및 UTF-8 473,683 bytes 일치. [004-1 책임·배치 감사](design/r2_3/RFA_004_1_DAT_RESPONSIBILITY.ko.md), RFA_004_1_DAT_FILE_AUDIT.tsv, RFA_004_1_DAT_METHOD_AUDIT.tsv에 473 lexical callable 후보(그중 NativeData 371), 원문 위치/책임/배치 후보 기록. 후보는 선언·정의 혼재, AST/전수 의미/외부 caller 증거 아님. NativeData 단일 authority, ValueLayout/TypedBlock/FixedScalarStorage의 별도 책임, BulkAccess 작은 HPP, allocator template 및 live account 유지. WorkResource 누적 작업 장부와 live owner 장부 통합 금지. NativeSchema/ConversionPlan/Conversion은 WP06, SerializationIR은 WP07 WireSchema 기반 정합성 후속. 실제 두 PSM→BindingDataReference, DynamicCodec→bound/stage/Core 직접 호출, CMake header-only/no-CDR tests 및 opt-in product 링크 제약 확인. prepare_sample_storage는 조사 범위 내 test caller만 확인; 전수 caller 확인 전 삭제 금지. typed bulk와 scalar domain 공통 predicate 검토 후보. 이번 단계 제품 소스/파일 수 143개 불변; configure/build/compile/test/CI/benchmark 미실행 [skip ci], 독립 리뷰 및 WP13/WP14/G1~G7 OPEN. 다음 004-2: NativeData 비템플릿 CPP 이관 및 CDR 미설정 DAT verification을 포함한 단일 실제 구현 소유 target 설계/배치별 반영. 004-3~7 후속. 계정 사용량 직접 조회 불가. canonical/main/DynamicType/pinned Core 불변.

## 2026-12-15 — RFA-003l 교차 책임 및 구조 감사 체크포인트 (소스 개선 반영, 전수 검증 OPEN)

시작 `5f41f90733b9e8cdb65c75fee98f79be4d9f9592`, l1 `f801854ec515fa93d2b29248409ffa6a6d7b4d51` DCR-403, l2 감사 원장 `4a80d676236a5f23090042317f37f3279373a528` DCR-404 PENDING. 사용자 요청에 따라 RFA 간 중복 기능 검토를 추가. [교차 책임 감사](design/r2_3/RFA_CROSS_RESPONSIBILITY_AUDIT.ko.md) 및 [현행 제품 파일 원장](design/r2_3/RFA_CURRENT_SOURCE_AUDIT.tsv)에 143개 tree 경로/현재 blob/bytes와 기존 WP 후보를 기록, 핵심 8개 파일은 원문 SHA/byte 일치 및 lexical include/class 목록 확보. 추가 선정 인접 소스와 IR/SUP/FRONT/LOOK/REGISTRY 계약 실제 열람. 역사 inventory 대비 제거 20개, 신규/삭제 제품 없음. l1에서 COMMON binary_lookup_steps와 PSM scalar/owning selector admission 공통화, collection selector view 재조회 삭제, 003k fixture의 deleted OperationBudget 대입 수정; 제품 4/시험 2 수정. X01~X14 책임/중복·계약 편차 원장: RFA-001/002/003/004 산출물 분리, IR WireSchema 의존 전환 WP07, DynamicTypeSupport/ExecutionTypeSupport 단일 실행 책임 WP11, legacy global frontend와 injected parser 이관 WP08/09, type model/builder/PSM/lookup/registry/owner 경계 보존. RFA-004는 DAT HPP/CPP 배치 및 single product ownership; 005 이후 WP별 상세 실제 함수 감사 및 중복 이관, 010~012 별도 게이트. 143개 일괄 및 26개 원문 조회는 도구 호출 한도에 실패; 전체 함수/AST/외부 caller/링크/ABI/표준·독립 리뷰는 OPEN. 003l 요청 범위의 확인된 중복 수정 및 구조 후보 원장 작성 완료이나 전체 함수 전수 완료를 주장하지 않는다. 다음 RFA-004에서 X01~X14와 현행 원장을 재사용하고 미검토 함수는 해당 WP에서 증명; 독립 책임 파일 유지, 파일 수 목표 없음. canonical/main/DynamicType/pinned dds-cdr 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci]; WP13/WP14/G1~G7 OPEN. 계정 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003l1: RFA-001~003 교차 책임 감사 및 공통 중복 제거 (PARTIAL, 검증 OPEN)

부모 `5f41f90733b9e8cdb65c75fee98f79be4d9f9592`. DCR-403 PENDING. RFA-001은 구조 기준/원장, RFA-002는 string/map 전용 저장 제거, RFA-003a~k는 공통 DAT/codec 이관·최적화임을 최신 재개 원장과 실제 소스에서 확인. 003j/003k의 ValueLayout::lookup_steps와 NativeData::lookup_work 동일 계산을 기존 COMMON OperationBudget.hpp의 binary_lookup_steps로 통합(추가 class/file 없음, 기존 debit 동일). BindingDataReference scalar/owning selector ID/range/budget 검사 공통화, collection_selector→selector의 동일 view 재검사 제거; owning 경로만 sizeof(SelectorStep) 차감 및 실제 allocation, scalar self/collection self/unsupported 정책 유지. 003k 인계 fixture의 삭제된 OperationBudget 대입(컴파일 결함)을 새 copy_work 지역 객체로 수정. 기존 test에 lookup 상한 static_assert, owning selector byte budget/invalid self/fault fixture 보강(미실행). 4 제품/2 시험 수정. RFA-004 HPP/CPP 배치, RFA-005 이후 IR/SUP_DYNAMIC/parser/PSM/lookup 책임 교차 감사 별도 기록 예정. canonical/main/DynamicType/pinned Core 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003k 소스 범위 종료 및 원격 인계 (검증 OPEN)

기준 `1a9cc5b212479d21b6bbefa2a2ca9df37bdd46a3`, 마지막 제품 커밋 `fe386691445a44dfac2bef8f71fea931a1d93510`. 003k1 `2dbbb66` DCR-398, k2 `512c0f0` DCR-399, k3 `283fbfa` DCR-400, k4 `504907a` DCR-401, k5 `fe38669` DCR-402. 원격 compare ahead=5/behind=0 확인. 제품 NativeData.hpp 1개 수정, 시험 7개 수정, 신규/삭제 파일 없음. fixed/typed/compound root exact copy 및 registry reserve, WriteIntent/Union validation 재사용, loan/reservation lookup, stage bitmap/cleanup 및 journal 경계 감사. 인계 시 loan_clone_allocation_test의 대형 old text fixture에서 owner cap과 이전 누적 OperationBudget 실패를 혼동하지 않도록 별도 edit_work 및 이후 work reset을 적용했다(미실행). 동일 제품 집계 143개. 모든 DCR PENDING, configure/build/compile/test/CI/benchmark 미실행 [skip ci]. 실제 성능·peak memory·소형/대형 budget·fault sweep·외부 caller/AST·표준/벤더/독립 리뷰 OPEN. 전체 Edit와 비root compound replacement/clear, compound→compound Union은 기존 same-owner 후보 유지, journal capacity retained 정책 및 ID/tombstone 계약 유지. canonical/main/DynamicType/pinned dds-cdr 불변. 사용자 사용량 직접 조회 불가. 다음 RFA-003l: 003 전체 관련 제품/시험/의존성/승인 책임과 최적화 후보 감사; 독립 책임 파일은 유지하고 파일 수 목표 없음. WP13/WP14/G1~G7 OPEN.

## 2026-12-15 — RFA-003k5: stage 검증 scratch 및 journal/clone 경계 감사 (003k 제한 범위 소스 종료, 검증 OPEN)

부모 `504907a5a016a199abe886db695d3fac7bed54c2`. DCR-402 PENDING. validate_candidate의 incoming-edge와 Map ordinal seen은 boolean 상태만 필요하므로 기존 owner allocator를 사용하는 packed byte bitmap(ceil(N/8))으로 변경, 중복/누락/범위/parent-before-child/depth/shape 및 전체 steps/items 차감 유지. 65개 compound/map의 9-byte 검증, 8-byte budget 실패/poison/abort fixture 추가(미실행). 기존 Edit verify와 Decode seal을 verify_stage로 응집, 실제 stage_poisoned만 유지하고 미사용 private Phase::Poisoned 제거. retire_record/reset_copy_target의 동적 저장 해제 공통화. 003k1~5 감사: fixed/root block/root record exact copy, registry reserve, intent/Union selection, loan/reservation monotonic vector, stage bitmap 및 정리 helper 개선. AppendJournal 4 caller(Map child insert, scalar→compound Union, optional compound ensure, sequence resize) 확인: 신규 tail/element link와 live count rollback, 성공 publication 이후 commit, reserve capacity는 owner 장부에 유지; 별도 일반 journal/COW 구현은 미도입. compound→compound Union 및 nonroot complex copy/clear는 sibling/loan ID, post-retire live-limit 및 실패 원자성 때문에 전체 same-owner 후보 유지. source root copy는 old registry tombstone 위치 보존; 장기 tombstone 증가/compaction은 ID 계약 및 독립 review 필요. copy_record_tree의 BFS queue는 cross-layout ID remap 및 subtree의 독립 provenance 유지, root clone과 무근거 통합 금지. stage seal의 별도 구조 검증과 Core CdrBuffer transaction은 서로 다른 책임, 제거 금지. SampleStorageAllocator/ByteBudget의 동일 owner accounting, 실제 실패 시 reserve refund, PMR/범용 helper는 독립 책임과 별도 사용처 감사 필요(003l/004); 제품 파일 병합·삭제 안 함. bitmap scratch bytes 이론상 약 1/8(allocator 실제 peak/CPU 미측정). 003k 제한 범위 소스 종료, 모든 DCR PENDING, 전체 AST/표준/독립 리뷰/benchmark/회귀 OPEN. 143 관찰치. canonical/main/DynamicType/pinned dds-cdr 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 다음 RFA-003l 전체 003 관련 파일의 책임/중복/통합 필요성 최종 검토. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003k4: 전체 compound root copy에서 old 값 복제 제거 (PARTIAL, 검증 OPEN)

부모 `283fbfa68b30467233a926a69bfd4b201ce66d28`. DCR-401 PENDING. 빈 root selector 및 실제 record-backed root의 exact declaration snapshot replacement만 private replace_root_record로 처리. 기존 owner의 미발행 PayloadState에 root 및 기존 registry 위치의 tombstone(node/depth/parent/ID 보존)을 구축한 뒤 기존 copy_record_tree로 새 source 후손을 append. 기존 old field/text/block/Map/children의 동적 값 복제 및 후보 내 reset/reclaim 중복 제거, old payload 소멸 작업은 사전 budget 차감, source live count/registry extent/owner cap/old ID 재사용 금지/revision 원자 발행 유지. count=old registry+source live children 사전 reserve. source와 target 동일 authority인 자기 copy도 swap 전 기존 source 참조 유지. nonroot/loan/optional 및 다른 선언 snapshot은 기존 경계 유지. 70KB old text/작은 replacement/same-owner 120KB cap에서 edit clone 실패 대조, fault/owner/revision 보존, 새 child ID가 old ID보다 큰지 확인하는 fixture 추가(미실행). 제품 1/시험 1 수정. 신규 클래스/파일 없음. canonical/main/DynamicType/pinned Core 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 다음 003k5 stage/journal/allocator 검토 및 최종 감사. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003k3: Loan/예약 수명 탐색 최적화 (PARTIAL, 검증 OPEN)

부모 `512c0f07feca1e3b53a575f8775c1f2ce8211243`. DCR-400 PENDING. 실제 LoanRecord vector는 next_serial 증가에 따른 append 및 suffix pop만, MemberReservation은 증가 serial append와 stable erase만 수행하는 모든 mutation site를 확인. 기존 owner vector를 직접 이진 검색하고 active leaf는 back fast path 유지. phase/release/reservation_live의 선형 loan scan 제거, describe_handle 예약 serial 이진 탐색 후 full storage/view/serial/epoch/public ID 일치 유지. mint prune 작업량을 binary lookup+compaction+duplicate scan 상한으로 차감, overflow 보호. 별도 mutable index, raw pointer pin, authority 변경 없음. release는 pointer→index 후 pop, stale view/epoch 예약만 회수, ancestor destruction 및 root revoke/ReadOnly/strict descendant/external synchronization 유지. native_loan_lease_test에 parent/leaf 예약, 조작 serial, allocation-free return, parent 예약 보존 및 stale/new leaf/ancestor revoke fixture 추가(미실행). 제품 1/시험 1 수정, 신규 class/file 없음. canonical/main/DynamicType/pinned Core 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 다음 003k4 복합 copy/journal/validation 및 전체 경계 감사. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003k2: WriteIntent 및 Union transaction 검증 결과 재사용 (PARTIAL, 검증 OPEN)

부모 `2dbbb66ea778f31aceacfba86ec373526f406065`. DCR-399 PENDING. root/Stage apply는 외부 WriteIntent storage/epoch/kind/parent 및 현재 후보 shape를 기존 classify_write로 재검사한 뒤 같은 호출의 slot/entry/parent를 사용해 existing/optional/member/index/Map existing 값을 직접 기록. MapInsert는 insertion position/validated key 책임이 별도이므로 기존 write_map_value 검증 및 원자적 pair publication 유지. select_union_candidate를 기존 discriminator prepare/branch 선택과 private select_prepared_union_candidate(미발행 후보 mutation)로 분리. explicit branch 검증 결과 fixed discriminator와 slot을 stage/root local publish에 재사용, compound→compound fallback clone에도 검증된 selection 전달. 기존 branch default/Unknown, reclaim/append, poison, stage seal, revision 및 오류 경계 유지. nested WriteIntent 조작 parent/stale/9-step single path, explicit union 8-byte 논리 예산 fixture 작성(미실행). 제품 1/시험 2 수정, 신규 class/file 없음. canonical/main/DynamicType/pinned Core 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 다음 003k3 loan/reservation 수명 및 회계. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003k1: exact clone/copy의 불필요한 기존 값 복제 제거 (PARTIAL, 검증 OPEN)

부모 `1a9cc5b212479d21b6bbefa2a2ca9df37bdd46a3`. DCR-398 PENDING. 동일 immutable layout fixed scalar copy는 source native FixedScalarValue의 단일 논리 debit 후 직접 noexcept assign, 외부 ValueInput export/prepare 중복 제거. exact root TypedBlock write_complex는 기존 whole PayloadState clone→block 재생성 대신 동일 target owner/declared/resolved/fixed/limit의 지역 TypedBlock을 기존 clone_from으로 완성 후 noexcept move emplace 및 revision 증가. 독립 source/target snapshot 검증, owner cap, 실패 시 기존 값/접근자 유지. compound/loan subtree는 기존 clone 후보 유지(ID/tombstone/외부 loan provenance). init_structure(source) registry 길이를 미리 reserve하여 반복 relocation/capacity 증가 제거, 기존 append_record의 per-record debit/limit/depth/ID/tombstone 보존. fixed copy 단일 budget 및 20k→2 root primitive copy small budget/NoMemory/장부/revision fixture 추가(미실행). 실제 speed/peak memory 및 기존 tight-budget regression OPEN. 제품 1/시험 2 수정, 신규 class/file 없음. canonical/main/DynamicType/pinned dds-cdr 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 다음 003k2 compound copy/transaction 및 journal 안전 경계. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003j5: lookup 공통화 및 compact layout index (003j 제한 범위 소스 종료, 검증 OPEN)

부모 `eea4f739ee6615b8d82f33bb35bccefe8ae19afc`. DCR-397 PENDING. 003j1 node별 vector MemberId 역색인을 flat entries+offset으로 응집, nonaggregate/empty offset 공유, index 할당 수 및 metadata overhead 감소 기대(실측 없음). compile 기존 ordered NodeId map에서 compact model_index 생성, remap_layout_node의 cross-layout 선형 검색을 동일 Arena/metadata 확인 후 이진 검색으로 변경. 동일 layout fast path, 기존 alias 및 원본 NodeId, missing/error, budget 및 출력 의미 보존. NativeData와 BindingDataReference의 선언 이름/현재 present 순번 탐색을 find_named_slot/find_present_slot 공유; optional declaration lookup과 present ordinal/active Union의 서로 다른 의미 유지. inherited name/optional/missing/budget 및 cross-layout identity fixture 보강(미실행). 제품 3/시험 2 수정, 신규 class/file 없음. 003j1~5 소스 범위 감사: immutable MemberId/index/NodeId와 native instance O(1) 직접 ID, initial prefix child/Map, handle, PSM single value 경로 개선. name은 원본 선언 기반 선형 검색 유지(추가 이름 복제/인덱스 비용 대비 hot-path 증거 없음); present ordinal은 optional/union 실제 presence와 선언 순서가 달라 단순 slot 직접 접근 불가. reservation/loan은 bounded owner vector, epoch/serial/view 검증 및 revoke/compaction 경계 유지; 별도 mutable index는 동기화/owner/rollback 비용으로 003k 실제 수명 감사와 benchmark 전 도입 보류. public ValueSelector/WriteIntent/resolve_member 및 loan/complex/bulk 경로의 owning selector와 재검증은 계약, staging/revision/authority 및 외부 입력 경계에 필요; scalar direct 이외 blanket 우회 금지. alias chain, bitmask/union discriminator 반복 검증, fixed root same-layout copy 등 추가 최적화는 003k/003l에서 검증 계약과 실제 호출 기준 재검토. 003j 안전 범위 소스 종료; 기존 tight budget/fault injection 전체 회귀, AST/외부 caller, 표준 및 독립 리뷰, 실제 benchmark OPEN. 143 제품 파일은 직전 관찰치, 수치 목표 아님. canonical/main/DynamicType/pinned dds-cdr 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 다음 RFA-003k clone/transaction/loan, 이후 003l 전체 003 관련 파일 독립 유지/통합 필요성과 정합성 감사. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003j4: 공용 language binding 단일 값 selector allocation 제거 (PARTIAL, 검증 OPEN)

부모 `6846b539ecf5dacff2790b9f71c11c194bbc4c47`. DCR-396 PENDING. BindingDataReference::read/write의 Structure/Array/Sequence single MemberId는 기존 inspect, ID/self/range admission, depth, writable/active view, revision 및 NativeData::find_slot/read_field/write_field/read_collection_element/write_collection_element 직접 재사용. 임시 vector ValueSelector 할당 및 경로 해석 제거; root scalar/unsupported self는 기존 root/loan API 경로 유지. 기존 write_typed_values의 권한 취득을 writable_state로 공통화(추가 inspect 없음). 실제 owning selector 필요한 bulk/loan/complex API는 유지. ReadOnly/revoked/optional/missing ID 및 fixed root/loan allocation failure fixture 추가(미실행). 제품 1/시험 1 수정, 별도 class/file 없음. 기존 native_binding_data_reference_test.cpp의 local check를 기존 allocation_failure_fixture로 대체. canonical/main/DynamicType/pinned Core 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 다음 003j5 cross-layout lookup 및 남은 name/index/reservation 경계 감사. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003j3: member handle 재검색 및 임시 selector 제거 (PARTIAL, 검증 OPEN)

부모 `5973ec6a78da6d200b9274b0041f46c53c799e26`. DCR-395 PENDING. member_index/name에서 이미 찾은 slot을 mint_member→describe_id에 전달하고 기존 active branch/declared provenance/presence 및 예약 검증 유지. describe_handle은 선택적으로 검증된 slot을 private write_handle에 전달, 단일 member/index write에 owning ValueSelector와 두 번째 MemberId 검색을 제거. public resolve_member는 owning selector 반환 및 reserved 거부 유지. 기존 Append 구현을 append_scalar로 추출하여 WriteIntent/handle 공유, 기존 text rebuild/TypedBlock append 의미와 revision 성공 시 증가 유지. existing/optional write depth 확인, reserved append의 기존 depth 정책 유지. root fixed sequence handle 및 nested loan fixed member handle의 일반 allocation 실패 주입, 이름/순번, stale handle fixture 작성(미실행). 제품 1/시험 2 수정, 별도 class/file 없음. public BindingDataReference scalar selector/lookup과 cross-layout remap 및 예약 장부 감사 다음 003j4. canonical/main/DynamicType/pinned Core 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003j2: selector/initial child 및 instance 중복 탐색 제거 (PARTIAL, 검증 OPEN)

부모 `1349182972400f38e097b219babd51aaafff7aaf`. DCR-394 PENDING. follow_child의 collection/map alive/parent 검사 후 record_at 재조회 제거, 이미 해소한 member slot은 private member_child 공유. initial prefix의 optional/required member와 compound Map은 이미 찾았거나 생성한 child ID로 진행하고 follow_child의 MemberId/key 재검색 삭제; append 이후 이전 pointer 재사용 금지, 생성/검증 및 다음 path 단계 유지. prepare_map_child existing child의 이중 record_at, resolve_existing member record 재조회 및 nested collection_size의 block_at→record_at 중복 제거. declaration alias는 일반 selector에서 보존, initial prefix는 declared 출력 미사용 확인. 기존 optional/Map duplicate initial 및 failure 정책 유지. native_nested_structure_test에 2 initial 값이 같은 optional child 사용, 5 live instances, 일반 allocation 실패 주입하의 fixed read, duplicate initial 실패 후 값 보존 fixture 추가(미실행). 제품 1/시험 1 수정, 새 파일/class 없음. canonical/main/DynamicType/pinned dds-cdr 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 다음 003j3 layout remap/handle/lookup 및 전체 j 경계 감사. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003j1: root/child MemberId 역색인 공통화 (PARTIAL, 검증 OPEN)

부모 `bd445df3f6fd4a6f6f2b35533e82678d87949c9a`. DCR-393 PENDING. ValueLayout의 기존 root 전용 정렬 역색인을 private node별 공통 역색인으로 변경하고 NativeData::find_slot 및 resolve_structure_member에 재사용. 선언 slots/MemberId/alias/상속 순서 및 LayoutAddress 의미 유지. 표본별 인덱스 생성 없음. compile 시 index 할당·정렬·검사 작업 차감, 조회 시 비교 상한 일괄 차감 및 실패 출력 보존. nested 64개 sparse 역순 ID/alias, 9 steps 성공·missing, 8 steps 실패 fixture 추가(미실행). 소형 node의 추가 index 메모리/compile 비용과 실제 전후 성능 및 기존 tight-budget fixture 영향 OPEN. 제품 2/시험 1 수정, 신규 파일/class 없음. canonical/main/DynamicType/pinned dds-cdr 불변. configure/build/compile/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 다음 003j2 selector/instance 중복 탐색 감사 및 제거. 사용량 직접 조회 불가.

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

## 2026-12-15 — RFA-003f1: bare scalar/string exact decode 기존 값 복제 제거 (PARTIAL/IN_PROGRESS)

부모 `c7f31ca94e021b813dadb1f36d9dc745990f8e51`. DCR-378 최적화 우선. 기존 DynamicDecoder bare leaf의 Core read→old payload clone→write_root_value→seal/commit에서 old Scalar/String 복제 제거. Core가 읽은 정확한 새 ValueInput을 private begin_decode_leaf→기존 begin_stage→prepare_payload_candidate로 전달하여 동일 owner의 신규 leaf를 init_text/FixedScalarStorage 공통 경로로 직접 초기화; old default/value 조회 생략. 이전 값/authority/layout identity/revision/메모리 동시 한도/검증 및 seal/commit 유지. scalar wire 검증을 stage 생성 전에 마치므로 malformed와 target 상태가 동시에 잘못된 경우 오류 우선순위가 달라질 수 있음(독립 리뷰 대상); 유효 wire의 layout mismatch InvalidArgument와 domain InvalidArgument→Malformed 매핑 유지. 일반 Edit/Graph/Aggregate는 기존 clone 유지. Core ValueCodec::read_string/read_wstring은 std::string/std::u16string&만 지원하므로 수신 scratch와 owner 복사는 유지. Core strict Unicode와 NativeData no-NUL/Unicode 검사 유지(특히 Core wide interior NUL 정책 차이 확인). 중간 버퍼/중복 검사 완전 제거, zero-copy 주장 금지. native_text_codec_test에 String8/16 각각 70,000 units old→1→0→large, XCDR1/2 양 endian, 실제 owner headroom/작은 budget, 기존 edit clone 실패 대조, Unknown alias, trailing, 할당 실패/charge/revision 보존 시험 추가. 제품/test 3 수정, 파일 수 143 참고치. DCR-383 PENDING, canonical/main/DynamicType/고정 dds-cdr 불변. 다음 003f2: root text encode의 owning export와 borrowed/scoped native view, Core std::string API/Unicode policy 차이 및 static/dynamic 재사용 검토, scalar allocation/invalid domain regression 및 f1 시험 감사. 고정 Core에 없는 API를 임의 추가하거나 wire 규칙을 재구현하지 않는다. 개선 실익이 없으면 유지 근거를 기록하고 003g로 넘어간다. 컴파일/시험/CI/benchmark/독립 리뷰 미실행 [skip ci], 전체 normative/AST 감사 OPEN, WP13/WP14/G1~G7 OPEN. 사용자 사용량 직접 조회 불가 1배치 종료.

## 2026-12-15 — RFA-003e2: scalar/structure prototype 제거 (003e 계획 소스 반영 완료, 검증 OPEN)

부모 `5b3a5851c6e6455a2fe48b4df5e6e700f1634d5b`. 사용자 지시 "003e모두 진행해": 003e1 KeyHash/TypeObject 이관에 이어 나머지 scalar/structure 저장 prototype 및 caller 시험 이관. ScalarSample.hpp와 StructureScalarSample.hpp 삭제 및 CMake module ownership 갱신. 기존 scalar_sample_test와 loan_clone_allocation_test를 실제 NativeData/FixedScalarStorage/ValueLayout/LoanLease/공통 allocator에 이관. Boolean/Int32/Int64, 선언/alias 기본값, base-first inherited field/optional presence, empty struct의 실제 owner cap, duplicate/invalid input, budget, clone/동일 layout copy/foreign snapshot/active stage/revision 보존 및 할당 실패 sweep을 작성. 이전 scalar 직접 loan, 소멸 이후 payload pin 및 root 접근 허용은 승인 DAT와 다르므로 복원하지 않고 strict-descendant compound LoanLease 및 root revocation/독립 clone으로 검증. 단일 member index 조회는 할당 실패 주입으로 일반 new 비호출 확인 예정; owning selector는 실패 시 기존 출력 보존 시험. StructureSlotLayout/StructureSampleIndexView의 독립 TypeView 및 PMR/allocator fixture 유지. SampleStorageAllocator와 보조 PMR/prepare_sample_storage의 범용성/향후 실제 사용 책임은 RFA-004/003k에서 추가 판단(현 단계 재설계하지 않음). 003e1의 inherited key는 Boolean/Int32 root 범위만, broader KEY admission/표준 판정 OPEN. 기존 303경로 lexical 감사 이후 비교된 모든 생존 변경 소스/시험/build 경로를 직접 검색, 제거 식별자 잔여 없음; AST/외부 caller/전체 1540 함수 의미 매핑 OPEN. 실제 소스/test/CMake 3 수정/제품 2 삭제. 제품 145→143은 참고 지표, 성능 실측 없음. DCR-382 PENDING. 003e1+e2 계획의 제품/시험 소스 이관 완료로 다음은 RFA-003f Scalar/String exact decode의 old value 복제 및 중간 문자열/검증 비용 감사와 안전한 최적화. 003g~l은 이전 제안 순서. canonical/main/DynamicType/고정 dds-cdr 불변, [skip ci], configure/build/compile/test/CI/benchmark/독립 리뷰 미실행; WP13/WP14/G1~G7 OPEN. 사용량 직접 조회 불가.

## 2026-12-15 — RFA-003e1: dynamic KeyHash 공통화 및 TypeObject fixture 이관 (PARTIAL/IN_PROGRESS)

부모 `3487f4a05f345a7d1ee47c55c7d171f04fda13e3`. 사용자 DCR-378 최적화 우선. 기존 FixedScalarKeyHash의 실제 기능(상속된 Boolean/Int32 key, canonical MemberId 순서, schema maximum 8/20, inline/MD5)과 CanonicalKeyProjection/BoundKeyHash의 기능 차이 발견. ValueLayout의 base-first slots 및 원본 declaration site를 재사용하여 기존 canonical root의 상속 blanket reject를 제한적으로 완화(상속된 root의 Boolean/Int32 key만, nested inherited 및 다른 inherited key kind/기존 unsupported flags는 계속 거부). DCR-016의 S07 inherited/nested/general key 표준 판정 OPEN 유지. legacy fixed dynamic hash adapter 및 별도 build-only INTERFACE target 삭제. 실제 NativeData/CanonicalKeyProjection/BoundKeyHash로 기존 fixture 이관: 독립 8-byte/20-byte digest 기대값, nonkey 변경, key 변경, 독립 clone, foreign layout/snapshot 및 slot, cap 실패/출력 보존, active stage 접근 거부. 기존 prototype의 scalar loan 동작은 승인 DAT compound-only loan과 다르므로 재도입하지 않는다. TypeObject import의 alias/required Unknown default, explicit init, clear 실패/optional presence/clone/snapshot 시험을 기존 NativeData로 이관. ScalarSample/StructureScalarSample은 남은 scalar_sample_test 및 loan_clone_allocation_test caller/특수 회계 기능을 검토할 때까지 유지. FixedScalarKeyLayout과 FixedScalarKeyWriter/static allowlist도 독립 static/design/test 책임으로 유지. 전체 external/try_construct 등 기존 preview와 canonical admission 차이는 OPEN; 일반 상속/표준 적합성 확정 아님. 제품 tree 1 삭제 및 4 수정(145개 관찰치), CDR/main/DynamicType/승인 canonical 불변. DCR-381 PENDING. 빌드/컴파일/시험/CI/성능/독립 리뷰 미실행 [skip ci]. 다음 RFA-003e2: ScalarSample/StructureScalarSample 실제 caller 및 공통 allocator/PMR, StructureSlotLayout, scalar/aggregate default/optional/clone/failure sweep fixture 이관을 완료 가능한 범위에서 진행. 이후 003f scalar/text, 003g struct/union, 003h compound collections, 003i 중복 검증/복사, 003j 탐색, 003k clone/transaction/loan, 003l 전체 정합성은 제안 순서이며 증거와 기능 보존에 따라 조정한다. 사용량 직접 조회 불가 1배치 종료. WP13/WP14/G1~G7 OPEN.

## 2026-12-15 — RFA-003d: primitive root exact decode 기존 원소 복제 제거 (PARTIAL/IN_PROGRESS)

부모 `15e5b374bb3e5585c7173703caa444f0155fe895`. DCR-378 최적화 우선. 실제 DynamicDecoder bare primitive Array/Sequence의 완전 교체 경로에만 동일 owner fresh candidate를 적용. count/extent/exact wire length 검사 후 NativeData private begin_decode_collection→기존 begin_stage→prepare_payload_candidate(기존 clone_payload 명칭 정정; 다른 호출은 동일 clone 경로)→TypedBlock private prepare_decode_extent로 최종 길이 vector 직접 구성. old block의 immutable 선언/해소 type·fixed·bound만 재사용, old 원소 복사와 resize를 위한 기존 값/default 조회 제거. C++17 vector value-init은 유지(무초기화/zero-copy 주장 없음). 기존 same-owner allocator, active loan/stage/identity/serial/revision 검사, Core read/fill/domain validation, seal/commit/RAII abort 유지. 새 데이터가 전체 원소를 채우므로 Unknown default는 조회하지 않음; 일반 resize와 edit/graph/aggregate/text/scalar decode 경로는 그대로 유지. DCR-380 PENDING, canonical 계약/고정 dds-cdr/main/DynamicType 변경 없음. 기존 primitive fixture에 old 20,000 Int32(80,000B)→1 원소 shrink, 실제 owner headroom 및 작은 operation budget, 기존 edit clone 실패 대조, allocation failure sweep, 0 count 및 grow, Unknown alias default Array/Sequence 명시 wire와 일반 resize 실패 비교 추가. 실제 제품/시험 tree 4개 수정, 파일 수 변화 없음(146 관찰치). 컴파일/시험/CI/benchmark/독립 리뷰 미실행, [skip ci]. 전체 normative/AST 감사 OPEN. 다음 RFA-003e: ScalarSample/StructureScalarSample 및 FixedScalarKeyHash 실제 사용 관계와 공통 FixedScalarStorage/NativeData/CanonicalKeyProjection 비교, 구형 scalar loan/clone/TypeObject fixture 의미를 승인 DAT/KEY 계약으로 이관 가능한 범위에서 정리. 이어서 graph/aggregate exact decode의 전체 복제 및 중복 native domain scan/self memmove 비용은 별도 감사(이번 미변경). 사용자 사용량 직접 조회 불가 1배치 종료. WP13/WP14/G1~G7 OPEN.

## 2026-12-15 — RFA-003c: legacy collection storage/stage 의존 제거 (PARTIAL/IN_PROGRESS)

부모 `7d86b0dbe14f0ecc084c21eaba2bfa9522ab0490`. DCR-378 사용자 최적화 방향 유지(파일 수 목표 없음). 기존 TypedCollectionReadStorage/TypedCollectionDecodeStage의 제품 caller가 사라지고 TypedCollectionValues alias만 TypedBlock/NativeData에 사용됨을 직접 확인. alias를 TypedBlock private Values에 응집, NativeData friend가 동일 타입을 참조하도록 수정, allocator 직접 include 및 vector 명시 include. 구형 헤더 삭제와 CMake 소유 갱신. SampleStorageAllocator/MemoryResource/prepare_sample_storage는 실제 사용처(StructureScalarSample 등)가 있으므로 유지. 기존 scalar fixture의 allocator/후보 실패/공유 소유 수명 시험을 실제 allocate_shared/vector/공통 allocator로 이관. 승인 DAT의 실제 StagedWrite allocation 실패 sweep, 부분 fill 실패 poison/commit 차단/abort 시 owner bytes·값·revision 보존 및 성공 발행 시험 추가. root range lease API는 재도입하지 않음. 기존 303경로 lexical 감사 이후 수정된 관련 소스/시험 경로 비교·검색 및 후보 tree delta 확인, AST/외부 caller 미검증. 제품 147→146은 관찰치일 뿐 진척률 또는 성능 증거 아님. DCR-379 PENDING. 전체 함수 의미 감사/표준 적합성 OPEN. 제품 실행 의미는 동일한 allocator vector 타입이므로 이번 변경은 구조/컴파일 의존성 정리이며 런타임 개선 수치 없음. 다음 RFA-003d: bare primitive root exact decode의 실제 전체 old payload 복제(PrimitiveWirePlan/DynamicDecoder→begin_decode→begin_stage→clone_payload→TypedBlock::clone_from)와 후보 재할당/기본값 처리 비용을 감사하여 전체 대체의 경우 기존 데이터 복사 제거 가능성 검토. 안전한 범위에서 구현, 이후 ScalarSample/StructureScalarSample/KeyHash 잔여 caller 정리. 그래프/복합/edit stage, Unknown default 및 budget 의미는 임의 변경 금지. 기존 canonical/고정 dds-cdr/main/DynamicType 유지. 빌드/컴파일/시험/CI 미실행 [skip ci]; 독립 리뷰 및 벤치마크 미실행. 사용량 직접 조회 불가로 1배치 종료. WP13/WP14/G1~G7 OPEN.

## 2026-12-15 — 사용자 지시 정정: 파일 수 목표 폐기, 구조·실행 최적화 우선 (CURRENT, 최우선)

사용자 원문: "목표가 꼭 50개는 아니야 최적화가 필요하다는 얘기야". 기존 제품 50개 이하/46개 후보는 강제 목표·완료 조건·진척률 산식이 아니다. 아래 및 과거 문서의 수치 목표, 목표 대비 감축률/잔여 감축 수는 역사 기록으로만 취급한다. 현재 제품 147개(최초 163개 대비 16개 제거)는 관찰 지표일 뿐 성능 개선 증거나 진척률이 아니다.

- 표준 의미/기능, 정확성, 실패 원자성, 소유권, 자원 한도, wire 호환성 및 승인된 모듈 경계를 보존한다. 승인 canonical 42 계약, 단일 공통 TypeArena/NativeData/registry, Traditional/Modern 독립 binding 및 static DAT 비의존, 고정 dds-cdr 직접 재사용은 그대로 유지한다.
- 실제 중복 책임/상태/변환/검사/호출 경로를 근거로 최적화한다. 파일과 클래스는 응집도, 결합도, 변경 영향, 컴파일 의존성, 테스트 가능성, 공개 API/ABI, 실제 hot path의 시간·메모리 비용을 보고 통합 또는 분리한다. 파일 수 때문에 giant header, 추가 wrapper, 기능 삭제, 성급한 추상화, 불필요한 CPP 분리 등을 하지 않는다. 필요한 경우 파일 증가도 허용한다.
- 각 변경은 기존 main/DynamicType/현행 공통 구현 및 표준/계약을 대조하여 필요성, 중복 여부, 호출자, 비용 가설, 보존 기능 및 회귀시험 계획을 기록한다. 성능은 이후 동일 환경·동일 데이터·동일 설정의 전후 benchmark로 검증한다(생성/접근/대량 collection/직렬화·역직렬화, CPU 시간·할당/복사·peak 메모리·대형 payload). 측정되지 않은 개선은 기대 효과 또는 가설로 명시한다. 파일 수로 성능을 추정하지 않는다.
- 완료 판정은 책임과 의존성의 적절성, 실제 불필요한 중복 제거, 기능/표준 보존, 독립 리뷰 및 기존 승인 검증 gate로 결정한다. 숫자 목표로 batch를 강행하지 않는다. 진행 보고는 완료 책임/구조 변경/미검증/실측 증거 중심으로 한다.
- RFA-003b 실제 제품 커밋 `0ffee45bc2f4c2d0bf87ec22c87a34dd9de06c7d`, 다음 RFA-003c는 TypedCollectionValues/legacy storage/stage의 실제 사용 관계부터 분석하고 이점이 입증 가능한 범위만 변경한다. ScalarSample/StructureScalarSample 등도 실제 책임을 확인 후 유지/통합/분리 판단. 기존 삭제분은 자동 복원하지 않되 기능 보존 및 구조 적정성을 리뷰한다. 이번 DCR-378은 사용자 지시의 정정 문서만 변경한다. 빌드/시험/CI 금지 및 [skip ci], 배치별 nonforce commit, 사용량 규칙, WP13/WP14/G1~G7 OPEN 유지.

## 2026-12-15 — RFA-003b: primitive collection 전용 저장/Binding 제거 (PARTIAL/IN_PROGRESS)

부모 `77382b256734239bc74856c8fbaf1c624fd70b08`. Boolean/Int32 Array/Sequence sample 4개, XCDR2 dynamic Binding 4개, TypedArrayLayout/TypedSequenceLayout/TypedSequenceReadStorage 3개 총 11개 제품 헤더 삭제. 기존 fixture를 NativeData/TypedBlock/PrimitiveWirePlan/DynamicEncoder/DynamicDecoder로 이관; 양 endian 독립 bare wire, 초기값/기본값, bound, malformed/trailing/short/noncanonical bool, layout identity, same-owner 실제 charged bytes와 후보 동시 한도, active stage, 성공/실패 revision, 다차원 flat 순서 시험 작성. 실제 공통 strict-descendant array loan 중 decode 거부 및 loan/revision 보존은 native_final_aggregate_codec_test에 추가. 구형 root primitive range loan은 승인 DAT의 strict descendant loan과 다른 내부 prototype으로서 재현하지 않으며 raw pointer 장기 pin API를 새로 만들지 않는다. 직전 RFA-003a fixture의 max_live_instances=0 오류를 1로 수정. 기존 RFA-002b 303 경로 lexical caller 감사와 이후 변경된 제품/시험/build 경로를 다시 비교/검색, 삭제 식별자 직접 잔여 확인; 매크로/외부 caller/AST 검증 OPEN. 제품 158→147 (detail 103→96), 최초 163 대비 16개 삭제. DCR-377 PENDING. static 독립 PrimitiveArray/SequenceXcdr2와 4 typed alias는 이번 삭제 범위에서 제외, TypedCollectionReadStorage 실제 alias 및 scalar fixture 잔존. 전체 함수/알고리즘 의미 매핑 및 normative 판정 OPEN. 다음 RFA-003c: TypedCollectionValues 실제 allocator alias를 공통 엔진에 이관하고 legacy TypedCollectionReadStorage/DecodeStage 및 scalar_sample_test의 storage/loan/owner fixture를 NativeData/TypedBlock의 승인 계약으로 이관·제거; 이후 ScalarSample/StructureScalarSample의 KeyHash/loan/type-object caller 정리. 승인 canonical/NativeData 엔진/고정 dds-cdr/main/DynamicType 변경 없음. configure/build/compile/test/CI 미실행, [skip ci], 사용량 직접 조회 불가로 1배치 종료. WP13/WP14/G1~G7 OPEN.

## 2026-12-15 — RFA-003a: 전용 Int32 Union 표본 제거 (PARTIAL/IN_PROGRESS)

부모 `17fd5e140e236e9571d917b7382477eaf9143d8d`. WP04 Union 범위에 한해 main DynamicData/legacy sample/NativeData/FixedScalarStorage 및 승인 DAT를 직접 역추적하여 기존 fixture를 공통 NativeData로 이관했다. Int32DiscriminatedUnionSample.hpp 삭제, ScalarSample의 forward/friend 제거, CMake header 소유 갱신. 기존 시험에서 의미를 이관하고 생성 초기값/동일 branch/비활성 branch/불일치 discriminator/Unknown default/실패 후 값·revision 보존/명시 Unknown 값/no-active item count를 추가 검증하도록 작성(미실행). 후보 tree 비교 5개 실제 source/test/build 경로 delta, 제품 159→158(내부 detail 104→103), 최초 163 대비 5개 삭제. RFA-002b 전수 lexical caller 감사와 이후 부모까지 제품·시험·빌드 경로 변화 없음(문서만 변경)을 확인; 매크로/외부 caller/AST 미검증. DCR-376 독립 리뷰 PENDING. 전체 1540 lexical 후보의 함수별 의미/표준 판정은 OPEN; 범위 한정 선행 감사 후 실제 이관을 수행했으며 나머지 전수 매핑은 계속한다. NativeData 엔진/승인 canonical/고정 dds-cdr/main/DynamicType 불변. configure/build/compile/test/CI 미실행, [skip ci]. 다음 RFA-003b: primitive collection 전용 sample/binding/layout 실제 기능·caller 감사 및 공통 NativeData/TypedBlock/DynamicCodec 이관. 사용량 직접 조회 불가로 1배치 종료. WP13/WP14/G1~G7 OPEN.

## 2026-12-15 — RFA-003-pre: 기존 구현 역추적 원장 확보 (최신, PARTIAL)

부모 `8ebdd939943c7f140e3bee07e9d761b7d133f09f`. main 고정 23/23 및 DynamicType 핵심 4/4 파일 본문 전체 fetch, 각 Git tree byte count 일치, blob SHA 및 source line 기록. [역추적 감사](design/r2_3/RFA_REFERENCE_AUDIT.ko.md), 3개 TSV(27 FILE + 1540 lexical 후보). lexical 후보는 중복/호출문/누락 가능, 전수 의미 매핑·표준 판정 아님. DAT union의 main/legacy/NativeData 소스 및 승인 DAT 계약 직접 대조, 동일 branch 보존 및 실패 원자성 fixture 이관 계획 기록. DCR-375 PENDING. 제품 소스 변경/삭제 없음(159개 유지), 테스트/CI 미실행, canonical/Core/main/DynamicType 변경 없음. 다음: TSV의 수동 함수/알고리즘·승인 계약·실제 현행 구현·표준 근거·보존/대체/삭제 판정 보완(OPEN), 특히 WP04 union/collection 선행, 이후 RFA-003a 실제 이관·삭제. 사용자 사용량 직접 조회 불가, 소규모 1배치 종료. WP13/WP14/G1~G7 OPEN. [skip ci].

## 2026-12-15 — RFA 구조 정리 재개 (최신; 과거 NO-GO/다음 작업보다 우선)

[새 창 인계 문서](design/r2_3/RFA_RESTART.ko.md) 필독. 최신 HEAD 확인 후 현재 RFA 작업을 진행한다. 마지막 실제 코드 `55045cdfa4ec5eabdba3591ef67b951544791ff7` (RFA-002b, 제품 159개, 초기 163개에서 4개 삭제). main `465a1db1800869249ad7a7a0b8fae80d394e8c0a` 23파일과 DynamicType `8cb26cde218ff5fbc67a12ca5886a5c6e9c62d91` 핵심 4파일을 비교했다. 현재 전수 함수/알고리즘 추적은 OPEN. 기존 코드는 필요한 구현 참조용이며 파일/클래스 보존 의무 없음. dds-cdr `f9363e7a68124da5746da2ca1a2cc6383116c353` 실제 공통 Core 재사용 및 변경 금지. 제품 50개 이하 목표(46개 후보, 기능/격리/ABI 우선), 승인 R2.3 `1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4` 42 계약/11 WP 유지. 다음: main 23파일 및 DynamicType 핵심 책임을 실제 클래스·함수·알고리즘 기준으로 추적한 뒤 RFA-003a union/collection 전용 구현 이관 및 제거. 구조 정리 후 독립 리뷰 준비; 잔여 기능 개발은 보류. D1 OWNER_APPROVED/TECHNICAL_CONDITIONAL_GO, G1~G7/WP13/WP14 OPEN. 전체 구현 후 빌드/시험/CI, 현재 [skip ci]. 배치마다 커밋 및 HEAD 확인. 사용량 직접 확인 불가 시 명시적 다중 배치 지시 없는 경우 1배치. 이번 인계는 문서만 변경.

## RFA-002b — 전용 문자열 및 Int32 Map 제품 파일 제거 · PARTIAL/IN_PROGRESS

부모 `61bf65d28653adc17da73579189c7d480eafa50c`. 활성 브랜치 303개 제품·시험·빌드·tool 경로 직접 읽고 17 legacy 후보 및 shared helper 식별자 검색(검색 인덱스 미사용; design 역사 자료 제외; 정적 텍스트 검색, AST/동적 include 미검증). 문자열 전용 두 alias와 BasicStringSample class/limit 삭제, 실제 공용 StringSampleStorage 연산은 NativeData private에 그대로 이관. 직접 사용처 없는 Int32MapSample 삭제, NativeData 공통 Int32/Int32 map 삽입·조회·변경·삭제·재삽입·bound fixture 추가; DataMemberHandle map reservation 및 PSM mapping은 기존 미완료 상태 유지(구형 EntryHandle 보존 대상 아님). CMake header ownership에서 4개 삭제. 제품 파일 163→159(내부 detail 108→104), 50 이하 목표 유지. DCR-374 독립 검토 대기. 다음 RFA-003a: Int32DiscriminatedUnionSample의 scalar_sample_test 이관 및 제거, 이후 4개 primitive collection binding과 전용 sample/layout 이관. 컴파일/시험/CI 미실행, WP13/WP14/G1~G7 OPEN. Codex 잔여량 직접 조회 불가, 1배치 저장.

## RFA-002a — 공통 문자열 시험 이관 및 root scalar clear 단순화 · PARTIAL/IN_PROGRESS

부모 `b0c2766230ec0bd4ab4b879c03c99b5e44b9da15`. 제품 50개 이하(잠정 내부 34 + 공개/경계 헤더 16) 목표, 기능/표준/격리 보존 우선. dds-cdr `f9363e7a68124da5746da2ca1a2cc6383116c353` 실제 ValueCodec/CollectionCodec/CdrBuffer와 소비자 경계 문서 대조: XTypes는 native 값·타입·owner/loan/default만 관리, wire framing/alignment/endian/primitive/collection 규칙은 Core 호출. Static은 native storage 비의존. 기존 String8/16Sample 시험을 NativeData로 이관(UTF, bound, clear, Unknown, owner cap), root scalar/text clear의 전체 payload clone을 제거하고 기존 동일 owner 문자열 후보를 사용. 복합 clear 기존 경로 유지. 기존 전용 헤더 삭제는 GitHub code search incomplete 및 활성 브랜치 전체 caller 미증명으로 보류. 제품 163개 유지. DCR-373 독립 검토 대기. 다음 RFA-002b: 17개 후보의 활성 브랜치 직접 include/클래스 사용 전수 검사 및 삭제 가능 그룹 확정. 구조 정리 완료 후 독립 리뷰(코드/기능/경계/성능), 그 전 리뷰 완료 주장 금지. [skip ci], configure/build/compile/test 미실행; WP13/WP14/G1~G7 OPEN. Codex 잔여량 직접 조회 불가, 소규모 배치 저장.

## RFA-001 — 승인 설계 기준 구조 정리 우선 전환 · PARTIAL/IN_PROGRESS

부모 `ef0bd0355153b769ebdcf4f867c6296c3876516f`. 사용자 재사용 의미 정정: 필요한 구현/알고리즘을 참조하며 기존 파일/클래스를 유지할 의무 없음. 승인 canonical `1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4` 유지; 42 계약 및 실제 163 파일 전수 후보 매핑, 17 legacy 통합/삭제 후보 표시, 원래 117→163 비교. [구조 정리](design/r2_3/RFA_REFACTOR_ALIGNMENT.ko.md), [원장](design/r2_3/RFA_SOURCE_INVENTORY.tsv). native_data_test.cpp 064b/c 잘못된 함수명 2개 실제 공개 union_active_member로 수정. 전체 클래스/함수·caller 감사 및 실제 파일 통합은 다음 RFA-002부터. 064d~064l/164q 기능 추가 보류. [skip ci], configure/build/compile/test 미실행. WP13/WP14/G1~G7 OPEN. DCR-372 독립 검토 대기. 사용량 직접 조회 불가, 1배치 저장 후 중단.

## 2026-12-14 — IMPL-064c (CURRENT)

## IMPL-064c — journal new compound union branch before publication · PARTIAL/IN_PROGRESS

부모 `1265a95904b7d746112e1d0630f58b6d82b9b949`. scalar/no-active→compound 전환을 append journal 및 동일 owner의 신규 subtree 생성/초기화로 연결. 실패 tail 복구 및 성공 후 link 발행. compound→compound는 기존 live-instance 한도 의미 보존을 위해 전체 후보 유지. 80KB sibling/실패 및 작은 예산 fixture 작성·미실행. DCR-371 독립 검토 대기. 다음: 064d complex copy. WP04 우선 개발. WP13/WP14/G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 잔여량 직접 조회 불가, 사용자 12개 계획 범위 지정.

## 2026-12-14 — IMPL-064b (CURRENT)

## IMPL-064b — prepare discriminator-only scalar branch defaults locally · PARTIAL/IN_PROGRESS

부모 `3b1090bd1fb10b7cd96d0462a86cb470e15e9b6c`. 명시 branch 발행 경계 공용화, 선언 default 준비와 발행을 분리. scalar/text 및 no-active discriminator 전환에 전체 복제 제거. 기존 optional/default 계약 유지. 80KB sibling/작은 예산/no-active fixture 작성·미실행. DCR-370 독립 검토 대기. 다음: 064c compound 전환. WP04 우선 개발. WP13/WP14/G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 잔여량 직접 조회 불가, 사용자 12개 계획 범위 지정.

## 2026-12-14 — IMPL-064a (CURRENT)

## IMPL-064a — publish explicit scalar/text union branches without cloning the root · PARTIAL/IN_PROGRESS

부모 `be3cbaaf69fc3829763f4c5af5b30f2612ef1f05`. 사용자 WP04 우선 개발 지시에 따라 NativeData root/active writable loan의 명시 scalar/text Union branch write를 전체 payload 복제에서 동일 owner 단일 field 후보로 변경했다. 기존 UnionCases와 write_field_value 재사용, discriminator/입력/이전 compound child provenance/회수 작업량을 선검증하고 no-throw move로 발행 및 revision 1회 증가. 실패 시 기존 branch/값/revision 보존; 기존 Stage의 candidate 경로는 그대로 유지한다. 80KB sibling·동일 branch·문자열 실패·복합 branch 회수 및 예산 실패 fixture 작성·미실행. DCR-369 독립 검토 대기. 다음 WP04 IMPL-064b: discriminator-only scalar branch 전환의 default 후보/회수 경계, 이후 compound 전환 journal 및 잔여 DAT 계약. IMPL-164q는 WP04 우선 작업 후 재개. SCC advertised extent 및 Bitset wire 독립 근거 대기. WP13/WP14/G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가; 소규모 1개 배치 후 중단.

## 2026-12-14 — IMPL-164p (CURRENT)

## IMPL-164p — execute reviewed inline primitive array members on the shared Core origin · PARTIAL/IN_PROGRESS

부모 `ac1bdf813bb002b2ed3789c8f2cceda93f34a9ee`. 명시 StaticArrayField 및 std::array 기반 required 1차원 primitive 배열을 StaticFinalStructCodec에 연결했다. 기존 ReviewedStaticScalar와 상위 calculator/buffer/typed candidate 재사용, 별도 count/DHEADER 없이 같은 정렬 원점 유지, 원소 수 선차감 및 semantic depth guard 적용. 고정 extent로 별도 heap 저장소가 없으며 기존 상위 sizeof(T) 후보 예산을 유지한다. Optional 배열·복합 원소 배열·sequence·key projection·정적/동적 배열 변환·진단은 후속 범위로 남긴다. XCDR1/2 독립 기대 bytes, strict Boolean, 잘못된 마지막 필드, 예산 실패 출력 보존, 잘못된 descriptor fixture 작성·미실행. 변경 `adapters/dds_cdr/StaticFinalStructCodec.hpp`, `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`. DCR-368 독립 검토 대기. 다음: 정적 compound element 배열 descriptor 및 XCDR2 DHEADER extent/공통 origin/예산 검토, 이후 bounded sequence 및 변환. SCC advertised extent와 Bitset wire 독립 근거 대기. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가; 소규모 1개 배치 후 중단.

## 2026-12-14 — IMPL-164o (CURRENT)

## IMPL-164o — verify nested keyed structure declaration provenance and canonical parity · PARTIAL/IN_PROGRESS

부모 `8f06c6a3d72d242a31f88badf5a183660e6ff0c2`. ValueLayout 원본 node/arena/metadata 일치 확인을 추가하고 recursive conversion alias 해소 시 매 edge의 provenance와 terminal kind를 확인한다. 실패 시 입력 선언/좌표 보존. 명시 nested key와 keyless child fallback의 static↔dynamic 양방향 변환, alias, 서로 다른 TX representation, canonical KeyHash 독립 기대값 및 non-key 변화 fixture 작성·미실행. 이번 요청 10개 소스 배치 IMPL-164f~164o 원격 저장 및 각 HEAD 확인. 변경 `include/dds/xtypes/detail/ValueLayout.hpp`, `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-367 독립 검토 대기. 다음: 정적 compound array/sequence field descriptor 및 공통 CDR origin·실제 저장소 예산 검토, nested key collection 범위 및 WP13 전체 감사. SCC advertised extent와 Bitset wire 독립 근거 대기. 이번 요청 10개 범위에서 신규 작업 중단. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-164n (CURRENT)

## IMPL-164n — execute static nested canonical key in one Core buffer · PARTIAL/IN_PROGRESS

부모 `840bb884206f241f0a53910dd1f6df8edaf77edb`. 정적 nested key hash writer를 최대 크기와 같은 key_entries projection 및 동일 Core XCDR2 BE buffer에 연결했다. 각 scope의 명시 key 또는 선택된 child의 전체 field fallback을 재귀 실행하며 semantic depth·dispatch budget·extent·scratch cap을 확인하고 성공 시에만 hash 발행한다. 독립 기대 bytes, explicit/fallback, non-key 변화, cap/depth 실패 fixture 작성·미실행. 변경 `adapters/dds_cdr/StaticFinalStructCodec.hpp`, `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`. DCR-366 독립 검토 대기. 다음: 정적/동적 keyed nested TypeSupport 및 변환 일치 fixture와 최종 저장. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-164m (CURRENT)

## IMPL-164m — lower explicit static nested canonical key maximum · PARTIAL/IN_PROGRESS

부모 `18441c8be11fa9176f1ad9549adb8ac3d91ebbcc`. StaticKeyStructField로 명시 required FINAL key child를 표현한다. 기존 dynamic canonical projection과 동일하게 선택된 child에 명시 key가 있으면 해당 key만, 없으면 모든 child field를 MemberId 순서로 포함한다. 고정 정수/Boolean leaf와 동일 Core calculator를 재사용하고 optional/미지원 leaf는 거부한다. nested canonical 최대 산정 및 root keyless·depth 실패 fixture 작성·미실행. nested hash writer는 다음 배치 전까지 거부 유지. 변경 `adapters/dds_cdr/StaticFinalStructCodec.hpp`, `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`. DCR-365 독립 검토 대기. 다음: 동일 projection의 재귀 canonical writer 연결. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-164l (CURRENT)

## IMPL-164l — write nested static structures through one native edit candidate · PARTIAL/IN_PROGRESS

부모 `7590a48fea60bd49714273864794e5480db3e8dc`. 재귀 static→dynamic 값 전달에서 기존 prepare_structure_child/clear_structure_child와 scalar write_slot을 사용한다. 하나의 Edit stage에서 required child 및 optional 생성·갱신·제거를 처리하고 root 검증 후 한 번만 commit한다. 정적/동적 동일 XCDR2 바이트, optional 제거/생성 및 실패 보존 fixture 작성·미실행. 변경 `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-364 독립 검토 대기. 다음: 정적 nested key marker와 canonical projection 범위 확장. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-164k (CURRENT)

## IMPL-164k — read nested native structures into one typed static candidate · PARTIAL/IN_PROGRESS

부모 `7d986e81a55a2396a91a2e0fcdc785d78db872f2`. 재귀 FieldMapping을 동일 ConstBoundAccess revision에서 실제 child instance/node와 대조하고 하나의 상위 typed 후보에 required/optional child 값을 읽는다. 부재 optional은 reset하고 존재 시 후보 내부 emplace, 읽기 오류 및 wire cap 실패는 기존 표본을 보존한다. dynamic→static fixture 작성·미실행. 변경 `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-363 독립 검토 대기. 다음: 동일 Edit stage의 재귀 static→dynamic 쓰기. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-164j (CURRENT)

## IMPL-164j — map explicit nested static descriptors to immutable native structure slots · PARTIAL/IN_PROGRESS

부모 `f6b246d945e8f785c03fcd3576b6896fdd5d0612`. StaticStructField의 하위 field pack을 원본 native layout의 실제 child 선언/alias node와 재귀적으로 검증한다. FieldMapping의 각 하위 vector 요청량 및 활성 깊이 제한, key/optional/Kind/MemberId/extent 검사. 기존 selected child/path는 하위 key까지 감지해 보수적으로 거부한다. 읽기/쓰기 실제 nested 값 실행은 다음 배치까지 Unsupported 유지. 존재 여부와 무관한 잘못된 하위 schema 거부 fixture 작성·미실행. 변경 `adapters/dds_cdr/StaticFinalStructCodec.hpp`, `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-362 독립 검토 대기. 다음: 동일 bound revision의 nested typed candidate 읽기. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-164i (CURRENT)

## IMPL-164i — render reviewed nested static structure diagnostics atomically · PARTIAL/IN_PROGRESS

부모 `1e1791f225e63e32a5c5c52b8b041966b61d1071`. 기존 scalar 진단 formatter로 하위 required/optional FINAL 구조체의 MemberId label 및 null 표현을 재귀 구성한다. 동일 문자 cap·누적 예산·깊이 guard, 전부 성공한 문자열만 swap. 지원하지 않는 leaf의 기존 Unsupported 유지. nested 출력, null, cap/depth 실패 fixture 작성·미실행. 변경 `adapters/dds_cdr/StaticFinalStructCodec.hpp`, `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`. DCR-361 독립 검토 대기. 다음: Static/Dynamic compound schema mapping의 재귀 field descriptor 연결. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-164h (CURRENT)

## IMPL-164h — support optional static nested FINAL fields with recursive extent · PARTIAL/IN_PROGRESS

부모 `86ba4e31741ca4156f2adcc09530084c01f6201b`. XCDR2 PLAIN optional 구조체의 presence와 동일 CDR body를 연결했다. 하위 optional 존재 여부를 상위 framing 검증에 재귀 반영하며 XCDR1 optional은 기존 보류 범위 유지. 최소/최대 크기, absent/present, 역직렬화 후보 내 emplace/reset 및 malformed rollback fixture 작성·미실행. 변경 `adapters/dds_cdr/StaticFinalStructCodec.hpp`, `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`. DCR-360 독립 검토 대기. 다음: 정적 중첩 진단 출력의 공통 formatter 연계. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-164g (CURRENT)

## IMPL-164g — admit reviewed required static nested FINAL structure fields · PARTIAL/IN_PROGRESS

부모 `7bee73f29d3b43ad8c444eca1e049621fa64790f`. StaticStructField에 명시된 하위 field pack을 StaticFinalStructCodec에 연결했다. required FINAL 하위 구조체만 우선 허용하고 하위 optional은 별도 배치 전 거부한다. 기존 buffer/size calculator와 semantic depth guard를 그대로 전달하며 독립 child framing/정렬 원점을 만들지 않는다. XCDR1/2 공유 정렬 기대 바이트·max/encode/decode·depth 및 malformed 보존 fixture 작성·미실행. 변경 `adapters/dds_cdr/StaticFinalStructCodec.hpp`, `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`. DCR-359 독립 검토 대기. 다음: 하위 optional 재귀 framing 및 min/max 지원. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-164f (CURRENT)

## IMPL-164f — share static aggregate body execution and semantic depth guards · PARTIAL/IN_PROGRESS

부모 `7d74f6a1e24e66d22a41a83480f63cd6b7cb86e5`. 정적 aggregate의 size/layout/write/read body 실행을 기존 Core calculator/buffer에 직접 적용하는 내부 helper로 통합했다. 각 body에 동일 누적 예산과 semantic depth guard 적용, framing은 최상위에서만 처리한다. 기존 scalar field wire 규칙 유지, depth=0 실패 출력 보존 fixture 작성·미실행. 변경 `adapters/dds_cdr/StaticFinalStructCodec.hpp`, `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`. DCR-358 독립 검토 대기. 다음: 명시 required nested FINAL descriptor 및 동일 정렬 원점의 재귀 실행. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-164e (CURRENT)

## IMPL-164e — expose static key execution and cross-check native key parity · PARTIAL/IN_PROGRESS

부모 `6272cce64ebc7d964177340f39d0e0edd7b25665`. StaticTypeSupport의 검토된 구조체에 key_maximum_size 및 owner-checked calculate_key_hash를 연결한다. DynamicExecutionTypeSupport의 동일 정수/Boolean key와 독립 canonical 기대 바이트로 비교하는 fixture, 다른 TX profile·non-key 변경·foreign sample·cap·keyless 실패 출력 보존 fixture 작성·미실행. 이번 요청 10개 소스 배치 IMPL-163ah/ai/aj/ak/al 및 IMPL-164a/b/c/d/e 각각 원격 저장 및 HEAD 확인. 변경 `adapters/dds_cdr/StaticTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-357 독립 검토 대기. 다음: 정적 중첩 FINAL compound descriptor와 canonical nested key projection의 구체 trait 및 동일 CDR origin/예산 증거, 전체 복합 필드 변환과 WP13 잔여 감사. SCC advertised extent·Bitset wire 독립 근거 대기. 이번 요청 10개 범위에서 신규 작업 중단. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-164d (CURRENT)

## IMPL-164d — calculate reviewed static canonical fixed integral KeyHash · PARTIAL/IN_PROGRESS

부모 `ae3b060d822bbe6ed83ad8469dfc7ebaba9789d9`. 검토된 정적 고정 정수/Boolean key projection 순서대로 기존 Core XCDR2 BE scalar writer에 값을 기록하고 기존 finish_key_hash를 호출한다. schema 최대와 scratch cap 분리, non-key 제외, 정확한 canonical extent 확인 및 실패 출력 보존. 16/17 경계·순서·non-key·cap·budget fixture 작성·미실행. 변경 `adapters/dds_cdr/StaticFinalStructCodec.hpp`, `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`. DCR-356 독립 검토 대기. 다음: StaticTypeSupport owner 검증 및 정적/동적 동일 키 비교 연계. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-164c (CURRENT)

## IMPL-164c — lower reviewed static fixed integral key maximum independently · PARTIAL/IN_PROGRESS

부모 `3ad8f3f5710d71e848384d6b9f19c1301b7482de`. StaticFinalStructCodec에서 명시 StaticKeyField 중 검토된 고정 정수/Boolean의 canonical MemberId 순서와 선언 최대를 독립 constexpr projection 및 Core CdrSizeCalculator로 산정한다. keyless/지원하지 않는 key type/예산 오류는 출력 유지. 16/17 경계 및 non-key 필드 제외 fixture 작성·미실행. 변경 `adapters/dds_cdr/StaticFinalStructCodec.hpp`, `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`. DCR-355 독립 검토 대기. 다음: 같은 정적 key projection을 기존 Core writer와 finish_key_hash 실행에 연결. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-164b (CURRENT)

## IMPL-164b — expose reusable native canonical key binding through execution TypeSupport · PARTIAL/IN_PROGRESS

부모 `08989b756eeecb2f5403feea559ca745c0325114`. DynamicExecutionTypeSupport에 명시적 scratch cap 기반 bind_key_hash와 표본 owner/동일 layout을 확인하는 calculate_key_hash를 연결한다. 기존 CanonicalKeyProjection/BoundKeyHash 및 finish 알고리즘 재사용, 송신 representation과 별개, per-sample lowering 없음. nested key canonical bytes, foreign binding, unbound, cap 및 non-key fixture 작성·미실행. 변경 `adapters/dds_cdr/CanonicalKeyProjection.hpp`, `adapters/dds_cdr/DynamicExecutionTypeSupport.hpp`, `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`. DCR-354 독립 검토 대기. 다음: 검토된 정적 flat key의 canonical 최대 크기 독립 산정. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-164a (CURRENT)

## IMPL-164a — bind canonical nested key execution to actual child provenance · PARTIAL/IN_PROGRESS

부모 `a02fe6ef821332b2706b2d634c7287a3030d89c9`. 기존 CanonicalKeyProjection Entry에 해소된 child node를 보존하고 BoundKeyHash 방문에서 실제 bound root/child instance 및 node를 확인한다. depth 및 ancestor stack guard를 추가하고 non-key 변경·foreign layout·예산 실패에서 hash 출력 보존 fixture 작성·미실행. canonical 순서와 digest 알고리즘은 유지. 변경 `adapters/dds_cdr/CanonicalKeyProjection.hpp`, `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`. DCR-353 독립 검토 대기. 다음: 기존 immutable key projection을 DynamicExecutionTypeSupport에서 명시적으로 bind. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-163al (CURRENT)

## IMPL-163al — share optional structure clear and enforce read mapping extent · PARTIAL/IN_PROGRESS

부모 `2a1cf961e7126ecc27384ab39698d3e44ad43219`. direct/path clear가 기존 walk_edit_path와 동일 clear_and_commit을 사용한다. 중간 path는 생성하지 않고 terminal optional만 제거한다. read_and_publish도 mapping 개수 검증을 적용한다. zero budget clear 및 다른 leaf 보존 fixture 작성·미실행. 변경 `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-352 독립 검토 대기. 다음: CanonicalKeyProjection의 기존 nested key 실행 provenance 및 TypeSupport 연계. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-163ak (CURRENT)

## IMPL-163ak — share atomic structure value write execution · PARTIAL/IN_PROGRESS

부모 `e8e952e7f9b25a85de90c5d01cb52bafd5fccc0a`. root/direct/path 변환의 실제 field write 및 candidate commit을 하나의 write_and_commit helper로 공유한다. direct/path의 child traversal도 공통 walk_edit_path로 통합하며 생성은 terminal만 허용한다. 공통 실행의 mapping 수 확인과 실패 시 미발행을 유지한다. foreign sample/zero budget 및 sibling 유지 fixture 작성·미실행. 변경 `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-351 독립 검토 대기. 다음: direct/path clear의 공통 실행 및 실패 안전성. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-163aj (CURRENT)

## IMPL-163aj — share candidate structure child provenance checks · PARTIAL/IN_PROGRESS

부모 `1d2ffb34b0210685e2f9a2c0f130c335df193e61`. DAT Edit의 구조체 prepare/clear 공통 검증을 내부 inspect_structure_child로 통합한다. parent·layout 주소·resolved node 및 실제 child 소유권 검사, 필수 자식 부재는 Error/poison. 존재 child는 clone 후보에서 확인된 ID를 바로 재사용하고 부재에서만 기존 prepare_child를 호출한다. foreign/부재 탐색 예산 및 출력 보존 fixture 작성·미실행. 변경 `include/dds/xtypes/detail/NativeData.hpp`, `tests/native_data_test.cpp`. DCR-350 독립 검토 대기. 다음: TypeSupport direct 및 다단계 쓰기의 공통 stage 실행. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-163ai (CURRENT)

## IMPL-163ai — share bound structure traversal and optional terminal read · PARTIAL/IN_PROGRESS

부모 `94967e6fd73d96dadb29294ab66c92c691f433d6`. direct/path/optional 읽기에서 실제 구조체 instance를 따라가는 helper를 공유하고 다단계 terminal optional presence API를 추가했다. 중간 부재는 NotFound, 마지막 부재만 성공 false, 실패 시 presence/표본 유지. fixture 작성·미실행. 변경 `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-349 독립 검토 대기. 다음: DAT candidate 구조체 출처 검사 공용화. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-163ah (CURRENT)

## IMPL-163ah — validate direct read schema before optional absence · PARTIAL/IN_PROGRESS

부모 `2bee5eb0978b027a6cdfee8cea7a2ae8fa953653`. direct child 읽기도 다단계 및 explicit presence 경로와 같이 정확한 대상 필드 mapping을 먼저 검증한다. 부재가 잘못된 schema를 숨기지 않도록 한다. 부재와 wrong MemberId fixture 작성·미실행. 변경 `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-348 독립 검토 대기. 다음: 공통 실제 child 경로 조회와 optional 다단계 읽기. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-163ag (CURRENT)

## IMPL-163ag — clear only the optional leaf of a checked structure path · PARTIAL/IN_PROGRESS

부모 `4ab791408b2c2923dee0de2fd52616a07083aa1c`. 다중 경로에서 명시적 static schema와 마지막 optional 선언을 먼저 검증한 뒤 기존 중간 child만 따라가고 마지막 clear_structure_child를 호출한다. 중간 부재 시 NotFound, 필수 terminal 거부, 동일 stage 원자 발행. 반복 clear/다른 leaf 보존 fixture 작성·미실행. 이번 요청의 10개 소스 배치 IMPL-163x/y/z/aa/ab/ac/ad/ae/af/ag 각각 원격 저장 및 HEAD 확인. 변경 `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-347 독립 검토 대기. 다음: 다중 경로와 direct 변환의 실패/allocator 경계 정적 감사, nested keys 및 일반 compound field descriptor의 설계 근거, WP13 잔여 기능 확인. SCC advertised extent·Bitset wire 독립 근거 대기. 사용량은 직접 조회 불가로 이번 요청 범위에서 중단. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-163af (CURRENT)

## IMPL-163af — write an exact leaf through existing structure ancestors · PARTIAL/IN_PROGRESS

부모 `69123e42186ae8c15ffad7d7de6d2d006f9ed9bc`. 다중 MemberId 경로의 선언과 leaf field/profile을 사전 검증하고 같은 DAT Edit stage에서 실제 child 출처를 단계별 확인한다. prepare_structure_child에 생성 여부를 명시해 중간 optional이 부재하면 NotFound, 마지막 optional만 생성 가능. 기존 필수/optional 경로 및 실패·다른 leaf 보존 fixture 작성·미실행. 변경 `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `include/dds/xtypes/detail/NativeData.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-346 독립 검토 대기. 다음: 다중 경로에서 마지막 optional child만 제거하고 중간 생성 금지. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-163ae (CURRENT)

## IMPL-163ae — read checked multi-level structure member paths · PARTIAL/IN_PROGRESS

부모 `2e0d6ef97811175164fa0904deebc53f4b3b5781`. 명시적인 MemberId 경로 전체의 원본 선언/alias/node와 leaf field pack을 먼저 확인하고 하나의 DAT bound revision에서 단계별 실제 구조체 instance를 해소한다. 경로 깊이·임시 mapping 요청량 한도를 검사한다. 읽기 child의 parent provenance도 보강했다. 중간/끝 optional 부재, ID 충돌, scalar·empty·depth 실패 fixture 작성·미실행. 변경 `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `include/dds/xtypes/detail/NativeData.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-345 독립 검토 대기. 다음: 같은 path proof를 Edit stage의 기존 중간 child/선택 마지막 optional 쓰기에 연결. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-163ad (CURRENT)

## IMPL-163ad — report exact optional child presence without replacing absent static value · PARTIAL/IN_PROGRESS

부모 `f613b94bae6046b03d06f6936c3ad9d59ab302a1`. optional child 전용 읽기에서 부재와 정상 값을 명시 bool로 분리한다. 부재에서도 정확한 static field/profile mapping을 검증하며 기존 표본을 수정하지 않는다. present 읽기 성공 후에만 presence=true를 발행하고 실패 시 두 출력 보존. required/unknown/foreign owner 및 present/absent fixture 작성·미실행. 변경 `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-344 독립 검토 대기. 다음: 여러 단계 direct structure 경로의 명시적 선언 및 instance 해소 검토. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-163ac (CURRENT)

## IMPL-163ac — clear exact selected optional native structure child · PARTIAL/IN_PROGRESS

부모 `c24f713bc0ffd5df160a8e0906db29fb54b9a553`. 명시적 static schema로 선택된 optional child의 전체 exact field mapping/profile을 검증한 후 DAT Edit stage의 clear_structure_child를 호출한다. 필수 child는 거부하며 부재 clear는 생성 없이 처리한다. 반복 clear 및 sibling/기존 static 값 보존 fixture 작성·미실행. 변경 `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-343 독립 검토 대기. 다음: optional child 읽기의 명시적인 presence 결과와 출력 보존 계약. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-163ab (CURRENT)

## IMPL-163ab — validate selected optional child clear without creating data · PARTIAL/IN_PROGRESS

부모 `5210bb5cd86dfa19b6252087e3a30068a70e6d9d`. Edit stage의 clear_structure_child에서 실제 layout 주소·resolved Structure node·optional 선언 및 존재하는 child의 parent/node를 확인한다. 부재에서는 생성하지 않으며 기존 clear_optional의 reclaim 경로를 재사용한다. required/foreign/wrong node, abort 및 idempotent clear fixture 작성·미실행. 변경 `include/dds/xtypes/detail/NativeData.hpp`, `tests/native_data_test.cpp`. DCR-342 독립 검토 대기. 다음: StructureTypeSupportConversion의 정확한 child clear 연결. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-163aa (CURRENT)

## IMPL-163aa — materialize selected optional structure child in edit stage · PARTIAL/IN_PROGRESS

부모 `1e1d6a8abfc8a8b1f32badbacff445a4120efee9`. exact static 필드 집합·source profile 검증 뒤 optional 자식의 부재 생성 및 존재 갱신을 같은 Edit stage에 허용한다. 기존 prepare_structure_child 및 원자 commit 재사용. 부재→존재→값 갱신, required sibling 보존 fixture 작성·미실행. 변경 `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-341 독립 검토 대기. 다음: 생성 없는 optional compound clear의 실제 candidate 출처 확인. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-163z (CURRENT)

## IMPL-163z — write an exact required native structure child · PARTIAL/IN_PROGRESS

부모 `6866ce5852106a7ad9e24f7fd57cc65c86073dd3`. 검토된 static scalar field pack을 기존 direct required child로 전달한다. 양쪽 sample owner, child declaration과 profile, source wire size 검증 후 target Edit 후보의 실제 child를 확인하고 기존 field writer/commit을 재사용한다. required alias child 왕복 및 optional 거부 fixture 작성·미실행. 변경 `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-340 독립 검토 대기. 다음: 같은 경로에서 optional child 생성과 기존 optional 값 갱신을 허용할 조건 대조. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-163y (CURRENT)

## IMPL-163y — share checked nested structure declaration selection · PARTIAL/IN_PROGRESS

부모 `733ef39addbbe8c4e3d886e9adef35b48b5842b4`. 선택 child의 실제 선언·alias node 및 key/external/non_serialized 제한을 공통 SelectedChild resolver로 분리했다. 기존 읽기는 같은 실제 bound instance를 확인하고 scalar member에는 Unsupported, 잘못된 MemberId에는 NotFound를 유지한다. fixture 작성·미실행. 변경 `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-339 독립 검토 대기. 다음: 같은 resolver로 exact required child 쓰기 연결. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-163x (CURRENT)

## IMPL-163x — validate staged structure child origin and edit authority · PARTIAL/IN_PROGRESS

부모 `e6d0240e2bc53d641d7a6187a3235926420ea810`. StagedWrite에 Edit 전용 prepare_structure_child를 추가했다. 같은 candidate의 layout 주소·resolved Structure node를 먼저 검사하고 기존 prepare_child를 재사용한다. 실제 child parent_id/node를 재조회하여 불일치 시 stage poison, 출력 보존. alias/foreign/wrong node/optional 생성 뒤 abort fixture 작성·미실행. 변경 `include/dds/xtypes/detail/NativeData.hpp`, `tests/native_data_test.cpp`. DCR-338 독립 검토 대기. 다음: StructureTypeSupportConversion에서 direct child의 공통 선언/alias/profile mapping을 read/write 경로가 공유하도록 정리하고 선택된 구조체 쓰기를 연결한다. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행. Codex 계정 잔여량 직접 조회 불가.

## 2026-12-14 — IMPL-163w (CURRENT)

## IMPL-163w — read a selected native structure child into a reviewed static candidate · PARTIAL/IN_PROGRESS

부모 `5a216bb25f27610accd6ae0c3a90332f91d5645b`. MemberId의 실제 child instance/원본 선언·alias layout 좌표를 함께 검증하고 기존 exact field mapping과 static 후보 발행을 재사용한다. 선택한 단일 direct child의 읽기만 지원하며 parent/child ID 충돌·부재 optional·목적지 보존 fixture 작성·미실행. 전체 중첩 변환, nested keys와 쓰기는 미완료. 변경 `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-337 독립 검토 대기. 다음 StructureTypeSupportConversion.hpp에 선택한 nested structure 쓰기를 추가한다면 NativeData.hpp StagedWrite::prepare_child의 후보 origin/authority 검증 및 optional 생성·clear를 별도 대조. 부모 마지막 시작 실측 5시간 22%, 주간 5%에서 안전 여유를 위해 이번 구간 한 배치만 저장하고 종료. 직접 조회 불가, 미커밋·미푸시 없음. SCC 광고 extent와 Bitset wire 독립 근거 및 WP13 검증 대기. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-163v

## IMPL-163v — carry actual bound DAT child instance and layout identity · PARTIAL/IN_PROGRESS

부모 `7e131653e809b479186380279a050fcb7e00c3eb`. 기존 child 조회가 같은 bound revision의 실제 instance와 resolved layout node를 함께 반환할 수 있게 한다. 기존 ID 전용 codec 호출은 같은 구현을 사용하고 구조체 진단에서 실제 child node를 확인한다. alias/optional absence/foreign address와 child member 읽기 fixture 작성·미실행. nested static↔dynamic 변환은 미완료. 변경 `include/dds/xtypes/detail/NativeData.hpp`, `adapters/dds_cdr/DynamicTypeSupport.hpp`, `tests/native_data_test.cpp`. DCR-336 독립 검토 대기. 다음 StructureTypeSupportConversion.hpp에서 ValueLayout::resolve_structure_member과 ConstBoundAccess::resolve_child_location을 연결해 nested read path를 설계·구현. 쓰기는 NativeData.hpp StagedWrite::prepare_child와 source kind/실제 candidate node 일치를 검증한 뒤 별도 배치. 이번 구간 두 소스 배치 IMPL-163u 7e13165 및 IMPL-163v 개별 저장. 부모 시작 실측 5시간 27%, 주간 6%, 직접 조회 불가로 즉시 새 실측 대기. 미커밋·미푸시 없음. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-163u

## IMPL-163u — resolve member IDs within an explicit structure layout node · PARTIAL/IN_PROGRESS

부모 `7842a819c2ce5778bc1fd8842cbe887e28755fd4`. 같은 immutable layout에서 지정한 structure node 또는 alias의 MemberId를 유효 slot으로 해소한다. 기존 root exact conversion mapping도 동일 checked 진입점을 재사용한다. child/root의 같은 ID 분리, 실제 원본과 예산 실패 보존 fixture 작성·미실행. 중첩 값 변환은 미완료. 변경 `include/dds/xtypes/detail/ValueLayout.hpp`, `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `tests/value_layout_test.cpp`. DCR-335 독립 검토 대기. 다음 IMPL-163v 실제 bound DAT child instance의 layout type 검증과 함께 내보내기. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-100j

## IMPL-100j — reuse checked scalar tokens for dynamic fixed integer collections · PARTIAL/IN_PROGRESS

부모 `733faf8e58b512d9d67f89494a5ec85b96d8a39c`. 동적 array/sequence의 기존 verified fixed integer holder를 공통 root/nested 진단 도메인에 포함한다. 부호와 넓은 값, byte cap 및 실패 출력 보존 fixture 작성·미실행. 정적 array/sequence의 다른 타입 및 Float/Bitset/일반 complex 자료는 미완료. 변경 `adapters/dds_cdr/DynamicTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-334 독립 검토 대기. 다음 WP11 nested 구조체 변환의 current DAT child resolve/prepare와 static reviewed field pack 계약, 또는 include/dds/xtypes/detail/SerializationIR.hpp의 미결 정적 실행 경계 감사. 이번 구간 소스 세 배치(IMPL-163t e71fc94, IMPL-100i 733faf8, 이 커밋 IMPL-100j) 개별 저장. 부모 시작 실측 5시간 32%, 주간 6%. 직접 조회 불가로 즉시 저장 정리 및 새 실측 전 신규 착수 보류. SCC extent/Bitset wire 독립 근거 대기. 미커밋·미푸시 없음. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-100i

## IMPL-100i — share checked signed and unsigned root and field diagnostics · PARTIAL/IN_PROGRESS

부모 `e71fc946a36dbf76de30a5546627449adf2c4b81`. 동적 root·구조체 fixed-width 정수의 실제 Kind와 canonical signed/unsigned holder에서 공통 locale-independent formatter를 호출한다. Int8 최소·UInt64 최대 및 cap 실패 보존 fixture 작성·미실행. Float/Bitset 및 일반 compound는 미완료. 변경 `adapters/dds_cdr/DynamicTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-333 독립 검토 대기. 다음 WP07 같은 holder를 갖는 고정 정수 array/sequence 진단의 기존 collection block 계약에 연결(IMPL-100j). WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-163t

## IMPL-163t — match reviewed static key fields for exact structure value conversion · PARTIAL/IN_PROGRESS

부모 `c61bad7a887fb6a2e7b996ffd8e479c400223be2`. 검토된 정적 key marker와 native MemberId/Kind/key를 대조해 일치하는 독립 표본의 값만 기존 후보로 전달한다. optional key와 미표시 key mismatch를 거부한다. 양방향 값과 실패 보존 fixture 작성·미실행. KeyHash, 등록된 인스턴스 및 nested key는 별도 미완. 변경 `adapters/dds_cdr/StaticFinalStructCodec.hpp`, `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-332 독립 검토 대기. 다음 WP07 root/nested 구조체의 fixed signed/unsigned 진단 도메인을 공통 token에 정렬. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-163s

## IMPL-163s — publish exact native scalar roots through the shared static setter · PARTIAL/IN_PROGRESS

부모 `1522bcec615e43c72115767469b301a6a0b66d95`. 정확한 Kind/alias와 source/target owner를 검증해 기존 DAT read→공통 canonical holder 검증→static setter로 값을 발행한다. UInt8 왕복, Byte·foreign owner·예산 실패 및 이전 값 보존 fixture 작성·미실행. coercion, derived enum, public ABI 미완료. 변경 `adapters/dds_cdr/ScalarTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-331 독립 검토 대기. 다음 WP11 정확한 변환 표에서 nested/key/annotations 잔여와 WP07 진단/IR 및 WP13 실질 gate 재대조. 이번 구간 소스 다섯 배치(IMPL-163o 78925cc, IMPL-163p be621ec, IMPL-163q 5aea2ce, IMPL-163r 1522bce, 이 커밋 IMPL-163s) 개별 저장. 부모 시작 실측 5시간 39%, 주간 8%. 현재 직접 조회 불가로 새 실측 전 신규 착수 보류. SCC advertised extent·Bitset wire 독립 근거 대기. 미커밋·미푸시 없음. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-163r

## IMPL-163r — share scalar Kind mapping and transfer reviewed static roots · PARTIAL/IN_PROGRESS

부모 `5aea2ce6be17ef9cb07a0d56defc8f1771dcc1ee`. 검토 scalar의 C++→Kind/canonical DAT holder 매핑을 구조체·root에서 공유한다. root alias를 해소하고 정확한 Kind와 양쪽 binding을 확인한 뒤 기존 DAT set으로 발행한다. UInt8 255, 동일 폭 Byte 거부, foreign owner fixture 작성·미실행. coercion 및 미확정 종류 미완료. 변경 `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `adapters/dds_cdr/DynamicExecutionTypeSupport.hpp`, `adapters/dds_cdr/ScalarTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-330 독립 검토 대기. 다음 IMPL-163s 같은 exact kind 근거의 dynamic→static root transfer 및 실패 보존. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-163q

## IMPL-163q — convert exact flattened FINAL inherited members by declaration provenance · PARTIAL/IN_PROGRESS

부모 `be621ece1c4614cd95c81a3489caaac0d5df5685`. 기존 resolved layout의 전체 base-first field 집합과 검토된 직접 C++ field pack을 대조한다. 실제 base/local 원본에서 flags 및 kind를 검사하며 기존 후보 발행 재사용. 누락된 base 거부·양방향 값/바이트 fixture 작성·미실행. 다른 상속 profile, key 및 일반 evolution은 미완료. 변경 `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-329 독립 검토 대기. 다음 IMPL-163r 검토된 exact primitive root의 static→native 값을 공통 소유 경로에 연결. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-163p

## IMPL-163p — resolve exact declaration provenance for structure layout addresses · PARTIAL/IN_PROGRESS

부모 `78925cc1a462151b20df8970bdd70bfc501a8f79`. 슬롯 ordinal을 선언 index로 간주하지 않고 검증된 LayoutAddress에서 기존 member_sites의 실제 TypeRef owner·local index를 얻는다. 동시 layout foreign 주소와 base/local owner 분리 fixture 작성·미실행. 변환된 inherited 필드 발행은 후속 배치. 변경 `include/dds/xtypes/detail/ValueLayout.hpp`, `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `tests/value_layout_test.cpp`. DCR-328 독립 검토 대기. 다음 IMPL-163q 검토된 flattened FINAL field pack에서 base/local source origin을 따라 동일 필드 집합만 변환. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-163o

## IMPL-163o — resolve native structure aliases in the existing owner · PARTIAL/IN_PROGRESS

부모 `465693b9702e0a7276325061cfa62a5a17a3fb86`. layout에 pin된 같은 TypeArena 안에서만 구조체 alias chain을 예산 차감하며 해소한다. 기존 root layout 주소 및 exact member/profile 판정을 유지한다. 양방향 alias·scalar alias 거부·예산 실패 fixture 작성·미실행. 상속과 일반 evolution은 미완료. 변경 `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-327 독립 검토 대기. 다음 IMPL-163p ValueLayout 실제 member declaration provenance를 validated LayoutAddress에 연결. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-163n

## IMPL-163n — admit exact reviewed APPENDABLE structure conversion profiles · PARTIAL/IN_PROGRESS

부모 `b898d9546006a014fe28b596a2fcd1cf20579699`. 기존 reviewed exact APPENDABLE의 PLAIN_CDR/DELIMITED_CDR와 검증된 native graph 실행만 직접 field mapping에 연결한다. 같은 필드 집합·exact Kind·optional 계약을 유지하며 FINAL↔APPENDABLE 섞임을 거부한다. 두 표현에서 양방향 값/실제 Core 바이트 fixture 작성·미실행. 일반 schema evolution, inherited/compound/key는 미완료. 변경 `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-326 독립 검토 대기. 다음 WP11 exact structure alias/root provenance 또는 WP07 Bitset 이외의 확정 diagnostics·WP13 감사 갱신. 이번 구간 소스 다섯 배치(IMPL-163j f448827, IMPL-163k 667db03, IMPL-163l 555d5e0, IMPL-163m b898d95, 이 커밋 IMPL-163n) 개별 저장. 부모 시작 실측 5시간 46%, 주간 9%, 직접 조회 불가로 새 실측 전 신규 착수 보류. SCC advertised extent·Bitset wire 독립 근거 대기. 미커밋·미푸시 없음. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-163m

## IMPL-163m — transfer exact reviewed integer and IEEE structure fields · PARTIAL/IN_PROGRESS

부모 `555d5e0ad98c9fd1d34d066ea86cedab50aa25ec`. 기존 reviewed field pack의 고정 폭 signed/unsigned와 Float32/64의 exact Kind를 확대한다. DAT canonical holder에서 읽을 때 좁은 정수 범위를 확인하고 Boolean/IEEE typed 대안을 유지한다. UInt64 최대·Int8·optional signed zero fixture 작성·미실행. 일반 수치 coercion·Enum/Bitset 등은 미완료. 변경 `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-325 독립 검토 대기. 다음 IMPL-163n same-schema APPENDABLE의 실제 static/dynamic profile 증거를 매핑에 연결. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-163l

## IMPL-163l — preserve matching optional presence in structure conversion · PARTIAL/IN_PROGRESS

부모 `667db03a52e42a7bdfa706a3d4875453d14dca39`. 동일 optional 선언만 매핑하고 DAT stage write/clear 및 static 후보 reset으로 checked present/absent 전이를 전달한다. 값과 부재를 구분하고 양방향 단계에서 실패 시 기존 대상 유지 fixture 작성·미실행. optional의 다른 wire profile 제한 및 generic default는 유지. 변경 `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-324 독립 검토 대기. 다음 IMPL-163m 검토된 나머지 정수/IEEE fixed scalar의 exact kind 전달. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-163k

## IMPL-163k — publish exact native structure values through the existing static candidate path · PARTIAL/IN_PROGRESS

부모 `f4488275922f4fecdc2b1c9bb8e05ea0d6add563`. 동일 MemberId/Kind mapping과 한 DAT bound revision에서 읽고 목적지 static 값으로 seed한 독립 후보만 수정한다. 기존 FINAL cap/noexcept 발행을 재사용한다. field pack 밖 local 값·예산 실패 보존 및 양방향 fixture 작성·미실행. optional 및 일반 evolution은 미완료. 변경 `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-323 독립 검토 대기. 다음 IMPL-163l matching optional presence를 양방향 stage/candidate에서 원자 처리. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-163j

## IMPL-163j — map reviewed static structure fields into the checked DAT edit stage · PARTIAL/IN_PROGRESS

부모 `03849e1d37cebed7b03a743ac27eac1e1b0aa759`. 요구 Boolean/Int32 필드 pack을 native direct FINAL 필드의 MemberId·exact kind로 검증한다. 선언 순서와 무관한 실제 layout address에서 기존 DAT edit stage로 값을 넣고 검증 뒤 발행한다. foreign owner·타입 불일치·필드 재순서 fixture 작성·미실행. optional/inheritance/key 및 범용 변환은 미완료. 변경 `adapters/dds_cdr/StaticTypeSupport.hpp`, `adapters/dds_cdr/DynamicExecutionTypeSupport.hpp`, `adapters/dds_cdr/StructureTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-322 독립 검토 대기. 다음 IMPL-163k 같은 mapping의 dynamic→static typed 후보와 최종 발행. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-163i

## IMPL-163i — transfer exact root sequences through owned replacement · PARTIAL/IN_PROGRESS

부모 `d52618dc82dfc4ea45c8a6a67042e77eb5502f20`. 검토 root sequence에서 static→dynamic은 같은 계정의 기존 DAT edit stage를 사용하고 dynamic→static은 동일 bound revision에서 count/bytes를 읽어 static wire cap 검증 후 후보만 발행한다. 양방향 Boolean·bound/cap·빈 resize fixture 작성·미실행. 일반 compound/ABI/allocator peak는 미완료. 변경 `adapters/dds_cdr/CollectionTypeSupportConversion.hpp`, `adapters/dds_cdr/StaticTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-321 독립 검토 대기. 다음 WP11 exact compound structure 변환의 field mapping/atomic 후보 조건, 또는 WP07 지원 타입 진단 잔여를 원장과 대조. 이번 구간 다섯 배치(IMPL-100f e6d0cdd, IMPL-100g f31d2ac, IMPL-100h e643bf1, IMPL-163h d52618d, 이 커밋 IMPL-163i) 별도 저장. 부모 시작 실측 5시간 55%, 주간 10%, 직접 조회 불가로 최신 수치 전 신규 착수 보류. SCC advertised extent·Bitset wire 독립 근거 대기. 미커밋·미푸시 없음. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-163h

## IMPL-163h — transfer reviewed root arrays using existing native block publication · PARTIAL/IN_PROGRESS

부모 `e643bf1dbd45c39577847504348e120db247da53`. 정적↔동적 지원 배열의 native holder bytes만 전달한다. 양쪽 support owner를 pin하고 실제 rank/extent/Kind 검증 뒤 기존 DAT atomic block API를 사용한다. 반대 endian profile·rank 불일치·budget 실패와 기존 값 fixture 작성·미실행. 다차원 및 일반 변환은 미완료. 변경 `adapters/dds_cdr/StaticTypeSupport.hpp`, `adapters/dds_cdr/DynamicExecutionTypeSupport.hpp`, `adapters/dds_cdr/CollectionTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-320 독립 검토 대기. 다음 WP11 exact Int32/Boolean sequence 전체 교체에서 선언 bound·runtime cap과 원자 resize/replace를 공유. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-100h

## IMPL-100h — append nested typed collection diagnostics to the same record candidate · PARTIAL/IN_PROGRESS

부모 `f31d2ac42560f9a2930dcb4b50593ba4826f8a3c`. 구조체의 checked Int32/Boolean array·sequence에서 같은 layout의 실제 child instance와 원소를 읽고 공통 목록 토큰을 단일 후보에 붙인다. depth/cap, optional null, 빈 sequence와 다중 child fixture 작성·미실행. map/union/general compound collection은 미완료. 변경 `adapters/dds_cdr/ScalarPrint.hpp`, `adapters/dds_cdr/DynamicTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-319 독립 검토 대기. 다음 WP11 exact Int32/Boolean root array 정적↔동적 전달을 기존 native block/owner 검증으로 연결. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-100g

## IMPL-100g — append bounded nested structure diagnostics through bound DAT · PARTIAL/IN_PROGRESS

부모 `e6d0cdd566055588289812f66615f4e0815d66b8`. 같은 layout/bound DAT revision에서 checked child instance ID를 얻어 단일 후보에 중첩 구조체를 출력한다. 호출자 depth와 32수준 stack 제한, optional absence, 실패 출력 보존 fixture 작성·미실행. map/union 및 구조체 collection은 미완료. 변경 `adapters/dds_cdr/DynamicTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-318 독립 검토 대기. 다음 IMPL-100h nested fixed scalar collection의 checked child/span과 공통 목록 formatter 사용. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-100f

## IMPL-100f — share UTF diagnostic tokens for dynamic structure fields · PARTIAL/IN_PROGRESS

부모 `a82edd9765136450bd0e9bbf4ac0ee6605fe5b61`. 동적 구조체의 String8/16 필드와 optional 부재를 기존 bound read 및 root text와 같은 UTF/escape로 진단한다. 공통 append는 상위 후보의 남은 cap을 적용하며 완성 후에만 발행한다. wide/narrow·optional·cap 실패 fixture 작성·미실행. 중첩 복합은 미완료. 변경 `adapters/dds_cdr/ScalarPrint.hpp`, `adapters/dds_cdr/DynamicTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-317 독립 검토 대기. 다음 IMPL-100g bounded nested structure의 실제 child instance 및 동일 revision 읽기. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-100e

## IMPL-100e — share static and dynamic fixed structure diagnostics · PARTIAL/IN_PROGRESS

부모 `9e88378b93a81aef52b8e46d4fe70a582a8cc16a`. 동적 root structure의 checked Boolean/Int32 및 optional slot을 선언 순서로 읽고 static과 MemberId 진단 label을 공유한다. 같은 DAT pin 유지 및 후보 완성 시만 발행. 실제 Core optional frame과 형식/cap 교차 fixture 작성·미실행. 일반 nested/string/map/union 진단과 공개 ABI는 미완료. 변경 `adapters/dds_cdr/ScalarPrint.hpp`, `adapters/dds_cdr/DynamicTypeSupport.hpp`, `adapters/dds_cdr/StaticFinalStructCodec.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-316 독립 검토 대기. 다음 WP07/WP11 root String/nested aggregate 진단 및 SUP_CONVERT의 non-text compound 정책을 기존 원장과 대조. 이번 구간 소스 다섯 배치(IMPL-163d 5a95f1f, IMPL-163e 20fe5da, IMPL-163f da6504e, IMPL-163g 9e88378, 이 커밋 IMPL-100e) 개별 저장. 부모 시작 실측 5시간 62%, 주간 11%. 직접 확인 불가로 다음 실측 전 신규 착수 보류. SCC advertised extent·Bitset wire 독립 근거 및 WP13 gate 대기. 미커밋·미푸시 없음. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-163g

## IMPL-163g — transfer pinned static text without an intermediate copy · PARTIAL/IN_PROGRESS

부모 `da6504e49447a5a2802a7db783f43bd10925b89f`. SUP_CONVERT만 정적 owner를 pin한 동기 view로 기존 checked native copy를 호출한다. 별도 중간 source allocation 없이 bound/UTF와 대상 allocator 후보 검사 유지. 70,005-byte String8 양 endian의 정적↔동적 Core byte, typed transfer 및 논리 bytes fixture 작성·미실행. allocator peak와 vendor 검증은 미완료. 변경 `adapters/dds_cdr/StaticTypeSupport.hpp`, `adapters/dds_cdr/TextTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-315 독립 검토 대기. 다음 WP07 fixed scalar structure의 동적 진단을 같은 정적 ID label 후보에 연결. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-163f

## IMPL-163f — reuse dynamic text candidate for checked static publication · PARTIAL/IN_PROGRESS

부모 `20fe5dade85a574ebd39037696a341cf39afadd0`. Dynamic text read가 만든 std::allocator owning 후보를 static target의 기존 UTF/code-unit/wire cap으로 재검증한 뒤 noexcept swap한다. 같은 checked 경로를 copy에도 사용한다. 실패 시 source candidate·target 보존, 성공 후 후보 소비 fixture 작성·미실행. allocator peak는 미검증. 변경 `adapters/dds_cdr/StaticTypeSupport.hpp`, `adapters/dds_cdr/TextTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-314 독립 검토 대기. 다음 WP11 >64KiB String8 양방향 exact transfer/실제 Core parity fixture와 제한 실증. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-163e

## IMPL-163e — connect reviewed static and dynamic text conversion · PARTIAL/IN_PROGRESS

부모 `5a95f1f17fd66293a8f994603c8ebe58c36ce020`. source와 target이 각각 자기 sample을 pin하고 동일 문자 종류 값만 기존 checked get/set으로 전달한다. CDR 변환 없이 owning 후보와 동기 view를 사용하고 대상 cap·권한 실패를 원자 처리한다. 양방향 String16·foreign binding·대상 cap 보존 fixture 작성·미실행. 공개 ABI 및 범용 복합 변환은 미완료. 변경 `adapters/dds_cdr/TextTypeSupportConversion.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-313 독립 검토 대기. 다음 WP11 변환의 static target 후보 복제 비용 또는 64KB 초과 string transfer 경계 보강. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-163d

## IMPL-163d — bind typed dynamic root text to the existing DAT owner · PARTIAL/IN_PROGRESS

부모 `22354c1f7b1421c291b6637e008fbcc78673590f`. typed String8/16의 root view를 중간 owning 문자열 없이 같은 NativeData allocator 후보에 복사한다. 기존 ValueInput과 kind/bound/UTF/revision 경로를 공유하고 owning read만 성공 시 발행한다. foreign binding·UTF·bound·budget 실패 fixture 작성·미실행. 복합 슬롯과 일반 공개 매핑은 미완료. 변경 `include/dds/xtypes/detail/NativeData.hpp`, `adapters/dds_cdr/DynamicExecutionTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-312 독립 검토 대기. 다음 WP11 SUP_CONVERT의 정적↔동적 text exact transfer를 기존 owner 진입점으로 구현. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-158b

## IMPL-158b — expose selected dynamic TX size proof on execution TypeSupport · PARTIAL/IN_PROGRESS

부모 `d4fee4e534e4f8c866264e6d7da251157cedf946`. 실제 dynamic TX profile의 bare/framed 최대 증거를 실행 TypeSupport 구체 질의에 연결한다. 기존 graph proof의 Exact/Unknown/Unbounded와 cap 분리 유지. RTPS padding·실제 size·좁은 runtime cap·budget/legacy 실패 보존 fixture 작성·미실행. 공통 추상 ABI와 실제 vendor 검증은 미완료. 변경 `adapters/dds_cdr/DynamicExecutionTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-311 독립 검토 대기. 다음 WP11 static↔dynamic exact text typed transfer의 owner/budget 계약 또는 WP07 검토 aggregate 진단에서 기존 DAT slot 및 공통 formatter를 재사용. 이번 구간 소스 다섯 배치(IMPL-123ap ddbb4d0, IMPL-100c f272453, IMPL-100d 4844af7, IMPL-157t d4fee4e, 이 커밋 IMPL-158b) 개별 저장. 부모 시작 실측 5시간 70%, 주간 12%. 직접 조회 불가로 다음 실측 전 신규 착수 보류. SCC advertised extent와 Bitset wire는 독립 근거 대기. 미커밋·미푸시 없음. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-157t

## IMPL-157t — expose exact static type maximum for proven fixed layouts · PARTIAL/IN_PROGRESS

부모 `4844af7ac60aca98f8131e9c762246db88e466e1`. 검토 고정 scalar/array와 bare FINAL·exact APPENDABLE의 기존 size proof를 공통 정적 질의에 연결한다. 문자열·sequence 실행 cap은 선언 최대 근거로 사용하지 않는다. budget·output 원자성과 DHEADER 포함 fixture 작성·미실행. 공개 ABI·범용 collection bound는 미완료. 변경 `adapters/dds_cdr/StaticTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-310 독립 검토 대기. 다음 WP11 DynamicExecutionTypeSupport의 graph/framed 최대 증거를 같은 실행 객체에 노출. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-100d

## IMPL-100d — share bounded Int32 and Boolean collection diagnostics · PARTIAL/IN_PROGRESS

부모 `f27245362ab47ec6d0cce87caabc9a1227179bf2`. 검토 Int32/Boolean sequence·array에서 static/dynamic이 목록 후보 formatter를 공유한다. 동적 access는 한 DAT binding과 기존 원소 읽기만 사용한다. shape/alias 확인, 문장 cap 실패 및 CDR 교차 fixture 작성·미실행. nested/compound 출력은 미완료. 변경 `adapters/dds_cdr/ScalarPrint.hpp`, `adapters/dds_cdr/StaticTypeSupport.hpp`, `adapters/dds_cdr/DynamicTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-309 독립 검토 대기. 다음 WP11 static/dynamic text typed 교환을 공통 owner 계약으로 대조. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-100c

## IMPL-100c — share bounded UTF diagnostics across static and dynamic TypeSupport · PARTIAL/IN_PROGRESS

부모 `ddbb4d04dcf47ca86aafc78ade663ad438130b28`. 기존 정적 String8/16 UTF/NUL·escape·cap 진단을 공통 formatter로 이동하고 검증된 동적 DAT root text에 연결한다. 구체 static/dynamic 공통 진입점과 wide exact cap 원자성 fixture 작성·미실행. 일반 compound 및 공개 PSM 진단 서식은 미완료. 변경 `adapters/dds_cdr/ScalarPrint.hpp`, `adapters/dds_cdr/StaticTextCodec.hpp`, `adapters/dds_cdr/DynamicTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-308 독립 검토 대기. 다음 WP07 동적 fixed scalar collection 진단에서 기존 typed view 및 공통 token을 재사용. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123ap

## IMPL-123ap — retain direct lexical spelling for IDL numeric builtins · PARTIAL/IN_PROGRESS

부모 `fa817b1b8fef48054cafac60f8704b093ff57c46`. @bit_bound/@value/@position/@id의 기존 checked integer evaluator에서 단일 positional/named 숫자 및 붙은 부호의 원문만 보존한다. scoped 상수·복합식은 typed-only. enum/bitmask의 명시 범위와 arithmetic occurrence fixture 작성·미실행. 범용 lexical expression 및 descriptor 적용은 미완료. 변경 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `tests/type_graph_draft_test.cpp`. DCR-307 독립 검토 대기. 다음 WP07/WP11 정적·동적 TypeSupport의 이미 확정된 text 진단 및 owner 변환 연결. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123ao

## IMPL-123ao — share checked IDL hashid text and source spelling · PARTIAL/IN_PROGRESS

부모 `4f28e5b1e58f21866968d84bd43b5c5820e47f82`. @hashid의 단일 string positional/named 인자에서 기존 UTF·escape decoder와 seed hash를 공유한다. empty explicit와 bare를 원문 provenance에서 구분하며 NUL 실패 원자성 fixture 작성·미실행. generic string expression은 미완료. 변경 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `tests/type_graph_draft_test.cpp`. DCR-306 독립 검토 대기. 다음 IMPL-123ap의 enum/bitmask direct numeric builtin 원문과 lexical 재평가 경계 또는 독립 WP04/WP07. 이번 구간 소스 다섯 배치(IMPL-123ak d3f75dd, IMPL-123al e0b1cbe, IMPL-123am 1e23bb4, IMPL-123an 4f28e5b, 이 커밋 IMPL-123ao) 개별 저장. 부모 시작 실측 5시간 79%, 주간 14%. 직접 확인 불가로 실제 새 수치 전 신규 착수 보류. SCC advertised extent 및 Bitset wire 독립 근거 대기, 미커밋·미푸시 없음. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123an

## IMPL-123an — lower scoped IDL member ID integer expressions · PARTIAL/IN_PROGRESS

부모 `1e23bb4141940877215c842b5e4cccac1fe6d383`. @id의 named/scoped UInt32 식을 기존 evaluator로 처리하고 기존 단일 literal 오류 구분과 안전한 원문도 보존한다. 기존 strict reserved ID, collision 및 predecessor 계약 fixture 작성·미실행. 일반 expression 원문과 공개 descriptor는 미완료. 변경 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `tests/type_graph_draft_test.cpp`. DCR-305 독립 검토 대기. 다음 IMPL-123ao @hashid 단일 quoted string decoder 및 lexical occurrence 공유. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123am

## IMPL-123am — use catalog value spelling for IDL enum builtins · PARTIAL/IN_PROGRESS

부모 `e0b1cbe91d4920e9506659b751e3e5a4612e7294`. 기존 catalog 단일 value= 접두를 세 enum builtin과 Boolean에서 재사용한다. 합법 리터럴과 source lexical occurrence를 기존 lowering에서 확인하고 잘못된 값을 거부한다. 합성 메타데이터·전이 import는 미완료. fixture 작성·미실행. 변경 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `tests/type_graph_draft_test.cpp`. DCR-304 독립 검토 대기. 다음 IMPL-123an @id bounded UInt32 IDL expression과 기존 strict ID validator 유지. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123al

## IMPL-123al — consume mutual native opt-in in enum assignability · PARTIAL/IN_PROGRESS

부모 `d3f75ddfe997b2ce33b1169af12bc01fbb9109f1`. 원본 arena의 enum semantic sidecar를 검증 native projection에 전달하고 두 native 선언 모두 opt-in일 때만 이름 비교를 생략한다. 기존 FINAL domain·KeyHolder·remote Unknown 경계 유지. 방향, opt-out, 다른 값 및 generic graph 증거 거부 fixture 작성·미실행. 변경 `include/dds/xtypes/detail/NativeSchema.hpp`, `include/dds/xtypes/detail/WireSchema.hpp`, `include/dds/xtypes/detail/WireAssignability.hpp`, `tests/type_graph_draft_test.cpp`. DCR-303 독립 검토 대기. 다음 IMPL-123am enum key/union domain fixture 보강 또는 독립 reserved-member/WP07 follow-up. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123ak

## IMPL-123ak — bound binary128 lexical replay without weakening required errors · PARTIAL/IN_PROGRESS

부모 `4fc59e50e4fbf59b059c0426792bc72b9f69b705`. source Float128 실제 변환 steps를 optional descriptor replay에 별도 예약한다. descriptor 제한의 typed-only fallback을 실제 parser 및 attachment 발행 오류 처리와 분리한다. 1.5 raw provenance와 주석 사이 unary sign의 typed-only fixture 작성·미실행. 변경 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `tests/type_graph_draft_test.cpp`. DCR-302 독립 검토 대기. 다음 IMPL-123al native enum name 정책의 방향/양쪽 opt-in fixture 및 기존 COMP source 대조. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-170d 새 창 인계 · PARTIAL/IN_PROGRESS

마지막 소스 IMPL-123aj `e729e414360c793ab6b4938dd03d1faee31ab51e`, tree `f8b903f379515e24f28c3d69a25ac9560cb9c56c`. 이번 구간 개별 소스 배치 IMPL-123ag/123ah/157s/123ai/123aj. 부모 시작 실측 5시간 85%, 주간 15%. 자체 조회 불가로 다섯 배치 후 신규 소스 편집을 멈췄다. 미커밋·미푸시 소스 없음. configure/build/compile/test/CI 미실행.

정적 확인: `IdlTypeParser.hpp::custom_metadata`는 optional lexical 재평가에 generic `work`를 넘긴다. `Binary128Literal::parse`의 113비트 significand 계산은 작은 schema의 `work`를 초과할 수 있고 descriptor `std::length_error`가 그대로 전파된다. IMPL-123ag의 `@Quad(1.5)` fixture는 이 경로가 남아 있으며 미실행이다. 다음 첫 배치 IMPL-123ak에서 Float128의 bounded descriptor replay와 typed-only fallback을 분리하고, 양쪽의 진짜 파서/attachment 예산 오류는 보존한다. 그 뒤 enum 이름 정책의 native pair fixture 또는 독립 WP04/WP07 작업을 검토한다. SCC advertised extent와 Bitset wire 및 DCR-297~301 독립 검토 대기. WP13/WP14/G1–G7 OPEN.

## 2026-12-14 — IMPL-123aj

## IMPL-123aj — lower enum literal-name policy into existing declaration metadata · PARTIAL/IN_PROGRESS

부모 `8ad520cdf33d786c5087d9036f9e30fa87704b6a`. @ignore_literal_names의 bare/explicit Bool을 기존 enum semantic sidecar 및 source occurrence에 함께 연결한다. 단일 enum site, 중복/잘못된 site 거부 및 이전 출력 보존 fixture 작성·미실행. Remote WireSchema policy와 type evolution은 미완료. 변경 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `tests/type_graph_draft_test.cpp`. DCR-301 독립 검토 대기. 다음 IMPL-123ak의 @ignore_literal_names native pair 소비 증거를 기존 COMP 테스트와 대조하거나 독립 WP04/WP07 잔여. 이번 구간 소스 5개 개별 저장 확인(IMPL-123ag bffe38e, IMPL-123ah 2ca82a3, IMPL-157s 0d33bf3, IMPL-123ai 8ad520c, 이 커밋 123aj). 부모 시작 실측 5시간 85%, 주간 15%; 직접 확인 불가로 새 관측 전 신규 착수 보류. SCC advertised extent와 Bitset wire는 독립 근거 대기. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123ai

## IMPL-123ai — read named value for checked Boolean builtins · PARTIAL/IN_PROGRESS

부모 `0d33bf363653bc94f976db3287fef3292c6e46f6`. Boolean builtin의 기존 TRUE/FALSE parser에 단일 catalog 이름 value=를 연결한다. bare/default 및 기존 site 계약 보존. module 상속, named Type/member, 잘못된 이름과 실패 보존 fixture 작성·미실행. 일반 Boolean expression과 module occurrence 공개는 미완료. 변경 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `tests/type_graph_draft_test.cpp`. DCR-300 독립 검토 대기. 다음 IMPL-123aj @ignore_literal_names의 기존 EnumNameComparison metadata 매핑. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-157s

## IMPL-157s — bind same-schema APPENDABLE XCDR1 PLAIN_CDR · PARTIAL/IN_PROGRESS

부모 `2ca82a3e9baccdccdcacaa3a56f5f4906f6f3053`. XCDR1 APPENDABLE의 동일 스키마 non-optional 검토 field pack을 고정 Core PLAIN_CDR 정렬에 연결한다. XCDR1/2 frame 선택 검사 공유. 양 endian 8바이트 정렬·tail·version/optional 거부 fixture 작성·미실행. evolution·optional XCDR1은 미완료. 변경 `adapters/dds_cdr/StaticFinalStructCodec.hpp`, `adapters/dds_cdr/StaticTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-299 독립 검토 대기. 다음 IMPL-123ai builtin Boolean named argument subset 또는 확정된 bounds. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123ah

## IMPL-123ah — retain contiguous signed IDL annotation literal spelling · PARTIAL/IN_PROGRESS

부모 `bffe38ec3b95edd4ecf361b517bfa0aefc514921`. 붙어 있는 sign+numeric 두 토큰의 원본 slice만 기존 descriptor 재평가에 연결한다. 공백·주석·일반 식은 typed 값으로 유지한다. signed zero와 separated spelling fixture 작성·미실행. 일반 expression provenance는 미완료. 변경 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `tests/type_graph_draft_test.cpp`. DCR-298 독립 검토 대기. 다음 기존 StaticTypeSupport/XCDR1 reviewed APPENDABLE exact 계약과 Core 비교(IMPL-157s). WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123ag

## IMPL-123ag — reuse canonical binary128 converter for IDL annotations · PARTIAL/IN_PROGRESS

부모 `0b3a9b170366da191d136c692f8f588fe2ea65d4`. IDL long double 선언 기본값과 적용 인자를 기존 bounded Binary128Literal과 canonical MSB-first bits에 연결한다. unary sign, signed zero, descriptor 재평가, overflow 시 기존 출력 보존 fixture 작성·미실행. 일반 산술식·상수 및 allocator peak는 미완료. 변경 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `include/dds/xtypes/detail/AnnotationLiteral.hpp`, `tests/type_graph_draft_test.cpp`. DCR-297 독립 검토 대기. 다음 IMPL-123ah IDL numeric signed-token provenance 또는 독립 static frame 잔여. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-157r

## IMPL-157r — bind exact XCDR2 APPENDABLE frames to reviewed static fields · PARTIAL/IN_PROGRESS

부모 `cba0a205be5e0c3e9262abe1afb6abac8ea458fc`. 명시적 동일 schema APPENDABLE XCDR2 profile을 기존 reviewed field pack에 연결한다. pinned Core DHEADER를 같은 원점에서 sizing/write/read하고 runtime cap과 정확한 frame extent를 확인한 뒤에만 발행한다. 양 endian golden·짧은 DHEADER·tail·XCDR1 거부 fixture 작성·미실행. schema evolution, XCDR1 APPENDABLE, 일반 compound와 공개 ABI는 미완료. 변경 `adapters/dds_cdr/StaticFinalStructCodec.hpp`, `adapters/dds_cdr/StaticTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-296 독립 검토 대기. 다음 IMPL-123ag Float128 literal과 기존 Binary128Literal 범위 또는 WP04/WP07 잔여. 이번 구간은 다섯 배치를 개별 저장했다. 부모 시작 실측 5시간 92%, 주간 16%. 직접 확인 불가로 최신 실측 전에 신규 착수 보류. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-157q

## IMPL-157q — compute exact bare FINAL maximum independently of runtime cap · PARTIAL/IN_PROGRESS

부모 `ca095d47ff959badf9ae8237326e30583344549b`. 고정 Core CdrSizeCalculator의 단조 정렬 원점을 사용해 reviewed FINAL body의 모든 optional-present 선언 최대를 계산한다. 실제 표본 size와 minimum 검사도 동일 field 레이아웃을 사용한다. 좁은 runtime cap, 4가지 presence, encode extent, XCDR1 optional 거부 fixture 작성·미실행. 외부 framing과 범용 compound 최대는 미완료. 변경 `adapters/dds_cdr/StaticFinalStructCodec.hpp`, `adapters/dds_cdr/StaticTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-295 독립 검토 대기. 다음 IMPL-157r 제한된 APPENDABLE profile 경계 검토 또는 독립 123ag Float128 literal 후보. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-157p

## IMPL-157p — add checked whole-value access for reviewed static FINAL samples · PARTIAL/IN_PROGRESS

부모 `2a3b727228c79d965bb43935226a48c4f4d9ea04`. 검토 field pack의 typed get/set 및 copy_data가 동일 sample owner·실제 wire cap·논리 복사 예산·noexcept 발행 경로를 공유한다. optional presence, 좁은 cap, 다른 owner 및 실패 보존의 양 endian fixture 작성·미실행. 일반 struct나 공개 ABI는 미완료. 변경 `adapters/dds_cdr/StaticTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-294 독립 검토 대기. 다음 IMPL-157q FINAL 선언 wire 상한의 정렬과 optional presence 증명. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123af

## IMPL-123af — lower Char8 and Char16 annotation literals · PARTIAL/IN_PROGRESS

부모 `248a8ed0d125d96c312e863f351237ea4cf39b56`. Char8/16 선언 기본값과 적용 인자에서 quote 종류를 확인하고 기존 descriptor 문자 decoder·model validation을 공유한다. escape·wide provenance 및 잘못된 prefix·surrogate 실패 보존 fixture 작성·미실행. 상수 표현식·일반 union case 문자 도메인 확대는 미완료. 변경 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `include/dds/xtypes/detail/AnnotationLiteral.hpp`, `tests/type_graph_draft_test.cpp`. DCR-293 독립 검토 대기. 다음 IMPL-157p 검토된 FINAL aggregate typed get/set. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123ae

## IMPL-123ae — lower Float32 and Float64 annotation literals · PARTIAL/IN_PROGRESS

부모 `d3a1fcedd104c9b49f7c2cde971380b6b14d60a6`. Float32/64 선언 기본값과 적용 인자를 기존 checked decimal converter에 연결한다. IDL unary sign 및 signed zero, exponent, 범위·잘못된 문법 시 이전 출력 유지 fixture 작성·미실행. Float128, 일반 산술·상수 및 signed provenance는 미완료. 변경 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `include/dds/xtypes/detail/AnnotationLiteral.hpp`, `tests/type_graph_draft_test.cpp`. DCR-292 독립 검토 대기. 다음 IMPL-123af Char8/Char16 annotation literal 및 descriptor 재사용. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-157o

## IMPL-157o — add bounded static UTF text diagnostics · PARTIAL/IN_PROGRESS

부모 `2ee1f51c9a4431378651d722727260bf911ef93a`. String8/16 진단을 기존 bounded candidate append 경로에 연결한다. native typed 접근과 UTF/NUL 검증을 공유한다. narrow UTF-8 보존, control·quote·backslash escape, wide 비ASCII code-unit escape 및 cap 실패 보존 fixture 작성·미실행. 표준 PSM 문자열 서식 및 dynamic compound 진단은 미완료. 변경 `adapters/dds_cdr/StaticTypeSupport.hpp`, `adapters/dds_cdr/StaticTextCodec.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-291 독립 검토 대기. 다음 IMPL-123ae의 Float32/64 literal grammar와 checked converter 또는 IMPL-157p reviewed FINAL typed access. 이번 창의 5번째 독립 소스 배치이다. 부모 시작 실측은 5시간 100%, 주간 17%이며 하위 환경에서 현재 잔여량 직접 조회는 불가하다. 최신 실측 전 신규 착수를 보류한다. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123ad

## IMPL-123ad — lower IDL enum and bitmask extensibility · PARTIAL/IN_PROGRESS

부모 `a695e48d05ed9a811ec791efacc1a132507b130f`. native enum/bitmask resolver에 명시 FINAL/APPENDABLE와 bit_bound를 함께 전달한다. 기존 Appendable 기본과 지원하지 않는 다른 site를 유지한다. MUTABLE 거부의 output 원자성 fixture 작성·미실행. wire flags, TypeObject, Bitset wire는 이번 범위 밖이다. 변경 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `tests/type_graph_draft_test.cpp`. DCR-290 독립 검토 대기. 다음 IMPL-123ae Float32/64 parameter literal grammar와 checked converter 또는 IMPL-157o static text 진단. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123ac

## IMPL-123ac — lower module default_nested through existing scope defaults · PARTIAL/IN_PROGRESS

부모 `a285913baf16f5774228e51063e59e6af12456e1`. OMG DDS-XTypes 1.3 §7.3.1.2.1.7의 @default_nested를 ModuleDefaultSettings에 연결한다. bare/explicit·lexical 상속·재개방 검사는 기존 owner에서 처리하며 다른 site는 거부한다. module occurrence 공개와 representation metadata는 미완료. 실패 보존 fixture 작성·미실행. 변경 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `tests/type_graph_draft_test.cpp`. DCR-289 독립 검토 대기. 다음 IMPL-123ad enum/bitmask extensibility lowering과 기존 validator 대조. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-157n

## IMPL-157n — add bounded static String8 and String16 value access · PARTIAL/IN_PROGRESS

부모 `875c66f1cbd7af30d64894ea55937305dd4605f6`. String8/16 typed get/set와 copy_data가 동일 owner pin, 기존 wire sizing 및 native UTF 검사, 논리 사본 예산, noexcept swap을 공유한다. UTF-8/16·bound·실패 보존 fixture 작성·미실행. allocator peak 및 공개 PSM는 미완료. 변경 `adapters/dds_cdr/StaticTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-288 독립 검토 대기. 다음 IMPL-123ac scope metadata 또는 IMPL-157o bounded text diagnostics. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123ab

## IMPL-123ab — retain supported explicit builtin descriptor tokens · PARTIAL/IN_PROGRESS

부모 `4df8c09559e419195928d47cd85736d06055b001`. 기존 lowering에서 검증한 explicit Extensibility·AutoId·TryConstruct enum token과 Boolean token을 동일 builtin occurrence의 descriptor 값으로 보존한다. 소스 include 수명·복제 예산을 분리한다. lowercase legacy alias, 문자열·정수식 등의 provenance는 미완료. site 및 occurrence 순서 fixture 작성·미실행. 변경 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `tests/type_graph_draft_test.cpp`. DCR-287 독립 검토 대기. 다음 IMPL-123ac의 module scope builtin metadata 계약 대조. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-157m

## IMPL-157m — add bounded static collection and FINAL diagnostics · PARTIAL/IN_PROGRESS

부모 `39612af8ec6657a7f0908d1bc7841986c62c573c`. 기존 locale-independent scalar formatter를 append 후보 경로로 공유. Int32/Boolean collection 및 명시 FINAL integral/Boolean/optional field pack의 bounded 진단 출력 연결. member ID label/선언 순서, absent null, Boolean canonical 검사, cap/작업량 실패 원자성. float/text/범용 compound 진단 및 표준 PSM 문자열 형식은 미완. fixture 미실행. DCR-286 독립 검토 대기. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

이번 요청 10개 배치 IMPL-123w~123aa, IMPL-157i~157m. 각 배치 별도 비강제 [skip ci] push 및 원격 SHA 확인. DCR-277~286 독립 검토 대기. 87/87은 번호 진행이며 제품 기능 완료가 아님.

후속 후보 10개(새 HEAD 및 계약 확인 후 확정): IMPL-123ab explicit builtin descriptor provenance, 123ac module scope builtin metadata, 123ad enum/bitmask extensibility lowering, 123ae Float32/64 annotation parameter, 123af Char/WChar annotation parameter, IMPL-157n static text typed 접근, 157o static text 진단, 157p reviewed FINAL typed get/set, 157q FINAL 최대 wire 크기/optional cap 계약, 157r 제한된 APPENDABLE static compound codec 연결 검토. SCC advertised extent 및 Bitset wire는 독립 표준 근거 전 OPEN.

## 2026-12-14 — IMPL-157l (CURRENT)

## IMPL-157l — validate reviewed static FINAL field descriptors · PARTIAL/IN_PROGRESS

부모 `7ffe3c249d73d5154a6e1f1bad049b242288053a`. StaticFinalStructCodec field pack의 strict member ID, 중복 ID/pointer, null 및 직접 owner pointer를 constexpr 검증. union/상속 pointer 제한, member_ids 선언 순서 노출. 기존 reviewed gate에서 사용, 자동 IDL 필드 완전성/생성기/ABI 보증 아님. compile-time 및 golden order fixture 작성·미실행. DCR-285 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-157k (CURRENT)

## IMPL-157k — harden static FINAL optional frame boundaries · PARTIAL/IN_PROGRESS

부모 `ffc85102834741b6f5fa9adfc160d22ec118f321`. FINAL XCDR2 optional decode의 minimum frame 검사 및 input/target/budget 세 범위 overlap guard 추가. absent/present 양 endian golden body, invalid presence, truncation, cap, budget 실패 보존, XCDR1 optional 명시 거부 fixture 작성. 실제 시험·XCDR1 optional 지원·full compound 검증 미완. DCR-284 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-157j (CURRENT)

## IMPL-157j — add over 64KiB cross TypeSupport fixture · PARTIAL/IN_PROGRESS

부모 `e704d281c998fdb2c144cce05b173d8f86e66736`. 기존 20000 Int32(80004-byte) 양 endian 동적 codec fixture에 공통 StaticTypeSupport/DynamicExecutionTypeSupport 양방향 from/to CDR, size, typed 값/실패 보존 교차 fixture 추가. static sequence copy도 동일 bounded replace 경로 공유. fixture는 미실행이며 vendor/perf/allocator peak 근거 아님. DCR-283 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-157i (CURRENT)

## IMPL-157i — bind explicit XCDR1 primitive static collections · PARTIAL/IN_PROGRESS

부모 `528fb1acc145e89dcfebd7cd93122dff7547b129`. 고정 dds-cdr f9363e7의 CdrSizeCalculator::sequence/array 및 ValueCodec primitive 경로 확인. Int32/Boolean bare collection의 explicit XCDR1/2 profile과 공통 codec 연결. 기존 Xcdr2 codec alias는 XCDR2 제한, support profile 구 이름은 기본 XCDR2 호환 alias. Boolean validation work 추가. 양 endian golden/truncation/invalid version fixture 미실행. 일반 nonprimitive framing 미포함. DCR-282 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123aa (CURRENT)

## IMPL-123aa — attach custom annotations to annotation parameters · PARTIAL/IN_PROGRESS

부모 `bae82a4540ae3dcc5a99d33a35313aa4d049f2dc`. annotation parameter 선언에 기존 AnnotationParameter site/local index와 custom attachment 연결. parameter annotation이 있는 재정의는 양쪽 어느 쪽에 있어도 Unsupported; 동등성 계약 미결. same builder node accessor와 default clone 논리 비용 추가. builtin parameter lowering/self-reference 미완. fixture 미실행. DCR-281 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123z (CURRENT)

## IMPL-123z — attach custom annotations to collection and alias edges · PARTIAL/IN_PROGRESS

부모 `af2c711ce1f959ab0f01cd289e06eb5faca9e3c8`. 기존 AnnotationSite의 AliasBase, CollectionElement, MapKey에 typedef/sequence/map custom application 연결. 배열 typedef의 annotation은 anonymous array element에 연결하는 제한적 source mapping(DCR 검토 필요). 공유 primitive 오염 없음, builtin edge lowering 미지원은 명시 거부. fixture 미실행. DCR-280 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123y (CURRENT)

## IMPL-123y — validate annotation redefinitions against canonical schema · PARTIAL/IN_PROGRESS

부모 `824221fdc3700e788c2b1e819a35140344659c39`. ScopeRegistry definition ordinal과 기존 ScopedAnnotationDeclarationBuilder 비교 계약을 공유해 동일 scope 재정의의 parameter 이름/순서/타입/명시 default를 검사. 두 번째 annotation schema/root 미생성, 가변 default 비교 작업량 차감. parser의 parameter annotation 동등성은 다음 배치에서 별도 처리. fixture 미실행. DCR-279 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123x (CURRENT)

## IMPL-123x — retain builtin annotation occurrence chronology · PARTIAL/IN_PROGRESS

부모 `68ef392d5f733425567e5ece0c1555c5f6aa1d68`. 기존 aggregate/member/discriminator/enum literal/bit flag builtin lowering의 source occurrence를 BuiltinSiteBuilder로 연결. bare는 빈 lexical, explicit는 unknown 유지. catalog 정적 name storage, 같은 token ordinal, custom/builtin 충돌 확인. module scope occurrence, explicit builtin literal 및 미지원 builtin semantics는 보류. fixture 미실행. DCR-278 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123w (CURRENT)

## IMPL-123w — retain verified explicit annotation literals · PARTIAL/IN_PROGRESS

부모 `c21bcd562b5039c0deb95574600de2e1db229467`. 단일 숫자·Boolean·enum·quoted literal의 실제 token spelling을 기존 descriptor map에 연결. 동일 typed/index 값 재평가 성공한 경우만 보존; 복합식·scope 참조·descriptor 한도 초과는 typed-only. budget 선차감, 전체 원문/위치 정보 미완. fixture 미실행. DCR-277 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-157h (CURRENT)

## IMPL-157h — bind reviewed FINAL struct codec to common TypeSupport · PARTIAL/IN_PROGRESS

부모 `32d8b156ef3b991ab00dbb35e73c1820f07913ac`. 기존 StaticFinalStructCodec의 명시 reviewed scalar/optional field pack을 같은 StaticTypeSupport에 연결. default 및 decode 후보 heap 사용, 논리 생성/복사 budget 선예약. 동일 CDR 정렬 원점, 소유 및 실패 보존 fixture 작성·미실행. 필드 완전성/중복, 생성기, 공개 ABI, allocator 실제 peak, optional/전체 profile 독립 검증 미완. 정적 검토: nonthrow aggregate 조건 및 기존 CDR 재사용. SCC/Bitset wire 변경 없음. DCR-276 독립 검토 대기. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

이번 요청 10개 배치 IMPL-123q~123v, IMPL-157e~157h. 원격 SHA는 브랜치 HEAD 확인. 실제 fixture·컴파일·CI 미실행. DCR-267~276 독립 검토 대기. 87/87은 번호 기록이며 제품 전체 구현 완료가 아님.

후속 후보 10개(새 HEAD 및 계약 확인 후 번호 확정): IMPL-123w explicit lexical provenance, 123x builtin occurrence 순서/적용 보존, 123y annotation 재정의 검증, 123z collection/alias base annotation, 123aa parameter annotation site, IMPL-157i 정적 collection XCDR1 연결 가능성, 157j 64KiB 초과 정적/동적 공통 TypeSupport fixture, 157k static FINAL optional/cap fixture, 157l static compound descriptor/필드 중복 검증, 157m static diagnostic format. SCC 광고 크기와 Bitset wire는 독립 표준 근거 전 OPEN.

## 2026-12-14 — IMPL-157g (CURRENT)

## IMPL-157g — add fixed typed array access · PARTIAL/IN_PROGRESS

부모 `138c8d9fea3d2cebd0d25d0fd86795bad65f69c3`. Int32/Boolean 고정 배열 get_array/set_array를 기존 owner에 연결. extent는 타입이 결정, Boolean 0/1 검사 및 work 차감 뒤 noexcept 대입. copy_data도 같은 array 검증으로 합류. 정적 검토: foreign owner, 예산 실패, 결과 보존. fixture 미실행. DCR-275 독립 검토 대기. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-157f (CURRENT)

## IMPL-157f — add bounded typed sequence access · PARTIAL/IN_PROGRESS

부모 `16f07d557fb0f1a9f2a6d9f5a7f9008a13df248c`. 검토된 Int32/Boolean sequence에 get_sequence/set_sequence 전체 typed 값 접근 연결. 같은 binding pin, cap size 검증, Boolean domain 및 논리 복제량 차감 후 후보 swap. 직접 borrow/allocator 교체 없음. 정적 검토: bound/owner/실패 출력 보존. fixture 미실행. DCR-274 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-157e (CURRENT)

## IMPL-157e — bind canonical Boolean static collections · PARTIAL/IN_PROGRESS

부모 `5862ba7fa935828e980b9ad3cc980b53f69ab739`. canonical Boolean uint8_t sequence/array를 명시 Boolean profile로만 기존 PrimitiveSequenceXcdr2/PrimitiveArrayXcdr2에 연결. vector<bool> 및 일반 Octet 매핑은 제외. 기존 strict 0/1 검증, owner 및 exact decode 실패 보존 재사용. 정적 검토: profile/element 분리, 소유 및 copy invariant. fixture 미실행. DCR-273 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123v (CURRENT)

## IMPL-123v — attach IDL annotations to union discriminator · PARTIAL/IN_PROGRESS

부모 `d7e80b6414a6a31789d2c781f061bdbb9e6a627b`. switch discriminator의 custom annotation을 독립 Discriminator site에 결속하고 @key/@try_construct는 기존 DiscriminatorAnnotations resolver에 전달. branch 전용 설정 거부. 정적 검토: owner, lexical scope, local site 및 실패 보존. builtin 원본 occurrence 및 다른 site는 미완. fixture 미실행. DCR-272 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123u (CURRENT)

## IMPL-123u — resolve enum annotation parameters through lexical identity · PARTIAL/IN_PROGRESS

부모 `c048e2f01886d408807816a6ab4f80e2a05e0d7f`. 기존 union enum literal resolver를 annotation default/application에 공유. 실제 enum NodeId 일치 필수, scoped name·alias 허용, 타 enum 같은 정수 값 거부. freeze 후 검증 literal 탐색 budget 예약. 정적 검토: enum identity와 실패 원자성. 숫자/enum 상수식 일반화는 보류. fixture 미실행. DCR-271 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123t (CURRENT)

## IMPL-123t — reuse string literal validation for IDL annotation parameters · PARTIAL/IN_PROGRESS

부모 `08f24af297eb50dcfb975b869ac96a1fa98ffa0e`. String8/String16 선언 default 및 단일 quoted application을 기존 AnnotationLiteral escape/Unicode decoder와 AnnotationConstant bound에 연결. 가변 값 복제·retained 논리 비용 선차감; 원문 문자열 합치기·상수 참조 및 실제 heap peak는 보류. 정적 검토: prefix/width 및 이전 출력 보존, budget overflow. fixture 미실행. DCR-270 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123s (CURRENT)

## IMPL-123s — resolve Boolean scoped annotation constants · PARTIAL/IN_PROGRESS

부모 `9f3c9b83cda19b4094a72967f8aae0f479a4e463`. Boolean const 선언 및 scope-qualified 참조를 같은 ScopeArena 상수 symbol에서 해소. 정수 저장소와 도메인을 분리하여 혼용 거부; default/application 공통. Boolean 연산식은 보류. 정적 검토: 선언 시점 해소와 실패 원자성, 누적 budget. fixture 미실행. DCR-269 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123r (CURRENT)

## IMPL-123r — retain bare annotation provenance and custom occurrence order · PARTIAL/IN_PROGRESS

부모 `4e02047bdb7fec8fcf9cddcdaf85755a90772416`. 기존 AnnotationOrder와 AnnotationStringDescriptor 재사용. custom 적용의 단조 source token ordinal 및 bare의 명시 인자 없음(비null 빈 lexical map) 보존. explicit expression 원문과 evaluated descriptor의 의미가 달라 null 유지, builtin occurrence/절대 원문/정확한 site-local 연속 번호는 미결. 정적 검토: include token 누적, 동일 site 오름차순, bare 공통 omission 선검증. fixture 미실행. DCR-268 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123q (CURRENT)

## IMPL-123q — restrict IDL custom spelling and omission to common subset · PARTIAL/IN_PROGRESS

부모 `9bc20403447c5ff3332b9775c05a7139ffdd318f`. 기존 AnnotationOmissionPolicy의 IDL42/XTypes13 차이 및 ScopeRegistry Exact/Insensitive 계약 대조. parser는 exact terminal spelling과 명시 default가 있는 생략만 허용; missing required named는 Unsupported. case relaxation/implicit default 전체 edition 선택은 DCR 미결. 직전 fixture의 EnumSpec/BitmaskSpec bound 필드 오기 정정. 정적 검토: 실패 전 전체 문서 유지, 반복 탐색 debit. fixture 미실행. DCR-267 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-157d (CURRENT)

## IMPL-157d — 정적 Int32 고정 배열 TypeSupport 연결 · PARTIAL/IN_PROGRESS

부모 `a2d443a48d5234e7a60b2a735173f07eb82138d9`. 기존 PrimitiveArrayXcdr2의 고정 Int32 extent를 StaticTypeSupport<std::array<int32_t,N>>에 연결. bare XCDR2 한정, size/encode/decode/copy/owner 경계 재사용. exact frame/overlap 검사, Core split 예약, heap 후보와 최종 복사 예산, 성공 후 trivial publish. 큰 stack 후보 미생성. 양 endian/한도/실패 보존 fixture 추가(미실행). 정적 검토: legacy decode_to 유지, zero extent 제외, CDR/제품 CMake/TypeArena 변경 없음; 실제 allocator peak/빌드/독립 검토 미확인. DCR-266 독립 검토 대기. WP13/WP14 및 G1–G7 OPEN. configure/build/compile/test/CI 미실행.

이번 요청의 10개 배치(IMPL-123i~123p, IMPL-157c~157d) 인계. 최신 SHA는 원격 브랜치 HEAD 확인. 87/87 계획 번호는 전체 기능 완료가 아님.

후속 후보 10개(새 HEAD/계약 재확인 후 확정): IMPL-123q omission/name-case 정책 및 DCR, 123r lexical provenance/occurrence 순서, 123s Boolean scoped constant, 123t string/wstring parameter, 123u enum parameter, 123v union discriminator 적용 위치, IMPL-157e canonical Boolean collection binding, 157f bounded typed sequence get/set, 157g fixed typed array get/set, 157h FINAL struct static TypeSupport 연결 가능성/계약 검토. SCC 광고 크기와 Bitset wire는 별도 독립 표준 근거 확보 전 OPEN.

## 2026-12-14 — IMPL-157c (CURRENT)

## IMPL-157c — static Int32 sequence TypeSupport 연결 · PARTIAL/IN_PROGRESS

부모 `4542fd2953e22388e4d3d0594f68c4230cd8fca0`. 기존 PrimitiveSequenceXcdr2의 size/encode/decode_to를 상위 budget-aware atomic wrapper로 재사용하여 std::vector<Int32> bare XCDR2와 StaticTypeSupport 소유/size/CDR/copy를 연결. explicit extent와 Core split(0,input.size,8), alias 사전 거부, 후보 검증 후 swap; legacy decode 경로 유지. 정적 검토: 입력 exact 확인 후 할당, cap 및 work 부족에 기존 출력 유지, 정수 overflow 검사. empty/normal/truncated/no-work/copy fixture 작성·미실행. XCDR1, Boolean typed storage, typed get/set, 실제 allocator peak 및 ABI는 미완. DCR-265 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123p (CURRENT)

## IMPL-123p — typedef alias custom annotation · PARTIAL/IN_PROGRESS

부모 `fbe8951fb1f6fcc8f7639673116dd1005b6b9679`. typedef declaration의 custom application을 각 실제 alias node에 연결. 공유 underlying type/anonymous array에는 적용하지 않으며 AliasBase 및 collection element의 별도 문법은 미완료. CustomApplication 내부 선언을 사용 전에 배치. 정적 검토: 각 declarator의 site·복제 budget·실패 시 문서 보존. fixture 작성·미실행. 다음 WP07/WP11 정적 collection. DCR-264 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123o (CURRENT)

## IMPL-123o — bitmask type 및 flag annotation · PARTIAL/IN_PROGRESS

부모 `64a44102d3d8b9df276977bafd4608b6bf34f067`. bitmask type 및 선언 순서 flag index에 custom metadata 연결. @position과 @bit_bound resolver 유지, 한 flag 내 복수 annotation 처리 및 중복 position 거부. 정적 검토: position은 site index가 아님, 같은 arena 및 실패 원자성 유지. 혼합 fixture 작성·미실행. Bitset wire 변경 없음. DCR-263 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123n (CURRENT)

## IMPL-123n — enum type 및 literal annotation · PARTIAL/IN_PROGRESS

부모 `d1e79f62f0a98d499f5ea2eeef4a1a5542c30e42`. enum의 선언 순서 literal index에 custom metadata를 연결하고 @value/@default_literal/@bit_bound의 기존 resolver를 유지. 정적 검토: 동일 owner 예약, site와 wire 정렬 분리, 중복 실패 출력 보존. 혼합 builtin/custom fixture 작성·미실행. builtin 원본 provenance는 미완. DCR-262 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123m (CURRENT)

## IMPL-123m — union type 및 branch custom annotation 연결 · PARTIAL/IN_PROGRESS

부모 `feac256502ad73a056155395fa7086d6ad89b5c3`. 기존 union case 해석, discriminator 검증, 별도 ID 정책을 유지하며 type와 branch local index에 같은 적용을 결속. forward 적용 및 discriminator site는 보류. 정적 검토: label 여러 개가 한 branch site, 순서 변경 없음, 전체 문서 실패 보존. fixture 작성·미실행. DCR-261 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123l (CURRENT)

## IMPL-123l — 구조체 local member의 custom annotation 연결 · PARTIAL/IN_PROGRESS

부모 `d5b5d90359de42e3eeee336ca3eb3c96bd95242d`. 구조체 type/멤버에 실제 AnnotationSite를 보관하며 상속 member ID나 wire 정렬로 site를 추정하지 않는다. 다중 declarator별 독립 scalar 인자 복제 및 논리 budget 차감. 정적 검토: source local index, scope, metadata 발행 실패 원자성. 다중 멤버 및 base/derived fixture 작성·미실행. builtin 원본 occurrence 및 전체 provenance는 미완료. DCR-260 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123k (CURRENT)

## IMPL-123k — 다중 named custom annotation 인자 해석 · PARTIAL/IN_PROGRESS

부모 `2cf18f35ee5cd60e56c76a3fbe6a1e5c9f480aa1`. 기존 lexical evaluator의 종료자를 괄호 밖 쉼표까지 확장하고 실제 parameter index를 정확한 이름으로 해석한다. 명시 인자 순서와 선언 순서 분리, 중복/미지 이름 거부, 명시 default 생략은 기존 Idl42 적용기로 검증. 이름과 '='의 lookahead는 budget 소비. 정적 검토: parameter 수 기반 논리 예산 overflow 확인, 동일 arena 및 실패 원자성 유지. 순서·default·중복 fixture 작성·미실행. case/생략 정책 차이 및 provenance 보류. DCR-259 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123j (CURRENT)

## IMPL-123j — 단일 positional custom annotation의 기존 상수 평가 연결 · PARTIAL/IN_PROGRESS

부모 `bde0175d10e7aae1737aafd6948eece49b544680`. ScopeArenaBuilder의 소유 검증 annotation_spec 읽기 및 alias 해소를 재사용하여 Boolean·정수 단일 인자 평가. freeze된 동일 schema로 add_custom_positional 호출. scope 상수·Boolean·범위 실패 출력 보존 fixture 작성·미실행. 다중 named, lexical provenance, 다른 site 보류; 정적 검토로 참조는 arena 변경 전 소비, 실패는 문서 발행 전 처리. DCR-258 독립 검토 대기. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-123i (CURRENT)

## IMPL-123i — 동일 arena의 구조체 type site에 bare custom annotation 적용 · PARTIAL/IN_PROGRESS

부모 `7ae4e60960152fc07162ae4f81f5c7b7fe1d10f4`. 기존 lexical resolve_annotation과 freeze된 annotation_node를 이용해 AnnotationAttachmentBuilder/DeclarationMetadata에 연결. 두 표준 공통 bare subset(0개 또는 명시 default 1개)만 지원하며 다른 site·named/positional·생략 정책 및 lexical provenance는 보류. 전체 문서 발행 전 적용 검증, 동일 arena/schema 및 실패 출력 보존 fixture 작성·미실행. 논리 예산 선차감(실제 heap peak 미검증). DCR-257 독립 검토 대기. 다음 WP08 explicit argument 또는 WP11 static collection. WP13/WP14 OPEN. configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-170c 새 창 인계 · PARTIAL/IN_PROGRESS (CURRENT)

활성 브랜치 `xtypes-redesign-r2-1-impl-wire`. 마지막 소스 IMPL-123h `ebee6ce8222d8b2fa20fade7a882b03ad616a50b`, tree `49a40f967945803ca17bf4e0b2e0d7de2566dfcf`. 이번 창에 소스 배치 42건을 개별 [skip ci]로 비강제 push했으며 미커밋·미푸시 변경은 없다. 부모가 마지막으로 확인한 5시간 잔여 19%, 주간 18%에서 15% 기준 전 보존 여유를 두고 신규 작업을 중지했다. 이 작업 환경에서 사용량을 직접 조회할 수 없다.

새 창에서는 먼저 활성 브랜치 HEAD를 확인하고 WP08 `include/dds/xtypes/detail/IdlTypeParser.hpp`의 custom annotation 적용과 기존 lexical lookup, checked node 계약을 대조한다. Boolean·정수 parameter 선언과 명시 default는 IMPL-123h에 있으며 관련 fixture는 미실행이다. SCC advertised extent와 Bitset wire는 독립 표준 근거가 필요하다. [WP13 후속 감사](design/r2_3/IMPLEMENTATION_AUDIT_WP13.ko.md)의 항목을 재사용한다. WP13/WP14와 G1–G7은 열려 있다. configure/build/compile/test/vendor/perf/fuzz/CI·렌더 미실행.

## 2026-12-14 — IMPL-123h bind IDL annotation declarations in the existing source arena · PARTIAL/IN_PROGRESS

부모 `8903987b9ccba6f4ffb1dbc2dcf009e87edf4021`. IDL @annotation 선언의 Boolean·정수 parameter와 명시 default를 기존 ScopeArena annotation symbol 및 checked node에 결속. module FQN·중복 parameter에서 이전 출력 보존 fixture 작성·미실행. annotation 적용·재정의·다른 매개변수 kind는 보류 변경 경로 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `tests/type_graph_draft_test.cpp`. DCR-256 독립 검토 대기. 다음 WP08 custom application의 기존 lexical dependency 및 임시 declaration 적합성 검토 또는 보존 인계. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-123g distinguish named builtin values from IDL constant references · PARTIAL/IN_PROGRESS

부모 `cbe2f48cb7edfc6ffaee3d0ecd730036d7d0cdc5`. 기존 builtin catalog의 단일 value 파라미터에 맞춰 @value/@bit_bound/@position의 value= 문법을 같은 bounded parser에서 읽는다. '=' 없는 value는 기존 lexical 상수로 유지. 두 형식과 계산 fixture 작성·미실행. 다중 named/custom annotation 및 원본 provenance는 미완료 변경 경로 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `tests/type_graph_draft_test.cpp`. DCR-255 독립 검토 대기. 다음 WP08 일반 annotation 선언 계약 또는 WP13 잔여. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-170b 후속 WP13 소스 인계 · PARTIAL/IN_PROGRESS

마지막 소스 IMPL-123f `c8594037ff97e625b6aae0d1ad142a7c7781e1b5`, tree `ad7f0a2d5d5fe5cc7b17bfbb1a2a34078c7e88e0`. 이번 세션은 IMPL-108v부터 각 소스 배치 40건을 `[skip ci]` 비강제 push하고 원격 SHA·Actions 0건을 확인했다. 별도 로컬·미커밋·미푸시 변경 없음. 이 인계 커밋의 SHA는 활성 브랜치 HEAD에서 확인한다.

87/87은 번호 기록이다. WP13 완성 gate 및 공식 검증은 열려 있다. 계정 직접 조회 불가. 시작 부모 실측 5시간 100%, 주간 30%, 잔여 15% 전 정리 정책 유지. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

다음은 `OrdinaryTypeInformation.hpp`에서 unresolved SCC 광고 extent의 별도 표준 근거 확인, 또는 독립 static collection 및 IDL annotation 계약이다. 혼합 raw snapshot·원자 store·원격 wire projection·QoS, IDL/loan/TypeSupport 소스는 반복하지 않는다. 분기별 미완료와 DCR은 [WP13 후속 감사](design/r2_3/IMPLEMENTATION_AUDIT_WP13.ko.md)에서 추적한다.

## 2026-12-14 — IMPL-123f apply bounded IDL expressions to bit bound and bit position · PARTIAL/IN_PROGRESS

부모 `e1a1eeead396f1eb5f15d112f28779470ca00ed1`. 기존 unsigned 정수 expression과 lexical scope를 @bit_bound, @position에 재사용하고 resolver의 최종 범위 검사는 유지한다. shift/괄호/음수 거부 및 출력 보존 fixture 작성·미실행. named annotation과 원본 provenance는 미완료 변경 경로 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `tests/type_graph_draft_test.cpp`. DCR-254 독립 검토 대기. 다음 WP13 audit의 SCC·IDL/DAT 결과 및 남은 표준 범위 정리. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-163c copy same-layout dynamic compound values through the native owner · PARTIAL/IN_PROGRESS

부모 `4155ed974b5cfcb4b3e7632a392fb0400eb9abeb`. 같은 binding의 exact-layout copy가 대상 root와 allocator를 유지한 채 scalar checked read/write 또는 기존 native compound candidate를 사용한다. 별도 ConversionPlan 없이 80,004-byte 시퀀스 실제 CDR 경로와 같은 값임을 확인하는 미실행 fixture 추가. 일반 상이 타입과 계측은 보류 변경 경로 `include/dds/xtypes/detail/NativeData.hpp`, `adapters/dds_cdr/DynamicExecutionTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-253 독립 검토 대기. 다음 WP13 잔여, 동적 allocator·실제 platform fixture 또는 계정 중단 정리. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-163b copy supported TypeSupport values without replacing sample ownership · PARTIAL/IN_PROGRESS

부모 `601e154c6d9632bf5b4794d36a457083ac67e2f7`. 공통 copy_data의 같은 binding 소유 확인과 별개 표본 계약을 static scalar/text 후보 및 기존 dynamic NativeConversion stage에 연결한다. 동적 Boolean과 static UTF 표본의 복사 fixture 작성·미실행. 동적 범용 composite, 교차 representation 및 allocator 계측은 미완료 변경 경로 `include/dds/xtypes/detail/TypeSupport.hpp`, `adapters/dds_cdr/StaticTypeSupport.hpp`, `adapters/dds_cdr/DynamicExecutionTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-252 독립 검토 대기. 다음 WP11 exact-shape collection copy 또는 WP13 인계. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-100b share bounded scalar diagnostic formatting through TypeSupport · PARTIAL/IN_PROGRESS

부모 `02d91373dbeff4ab3cdb8cfa476ec5fa92d5e3f2`. 공통 TypeSupport의 소유 확인을 기존 static/dynamic scalar 진단 formatter에 연결한다. 양쪽 Boolean/정수 token 및 잘못된 binding·문자 한도의 출력 보존 fixture 작성·미실행. 문자열/부동/복합 출력과 공유 최대치 증명은 보류 변경 경로 `include/dds/xtypes/detail/TypeSupport.hpp`, `adapters/dds_cdr/StaticTypeSupport.hpp`, `adapters/dds_cdr/DynamicExecutionTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-251 독립 검토 대기. 다음 WP13과 static collection/compound print 잔여. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-138c copy from active complex loans without transferring loan rights · PARTIAL/IN_PROGRESS

부모 `1e584f12753e395e1d54f55d08145dc9c44d79f3`. 양쪽 PSM 공통 복합 값 입력에서 활성 source loan은 기존 독립 clone을 거쳐 같은 호출 예산과 대상 owner 규칙으로 발행한다. 읽기 전용은 소비 후 그대로 유지되고 만료된 source 실패는 대상 값 보존 fixture에 포함(미실행). 추가 사본의 계측 및 allocator peak 검증은 미완료 변경 경로 `include/dds/xtypes/detail/BindingDataReference.hpp`, `include/dds/xtypes/traditional/DynamicData.hpp`, `tests/native_binding_data_reference_test.cpp`. DCR-250 독립 검토 대기. 다음 WP04 storage peak/optional 및 WP13 독립 검토. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-123e reuse bounded IDL constant expressions for enum values · PARTIAL/IN_PROGRESS

부모 `e1dbc53f4dd8e385e106edbbf684928b5e01fa57`. 기존 IDL 정수 evaluator 및 lexical 상수를 @value에 공유하고 닫는 delimiter와 내부 괄호를 구분한다. signed Int32 limit을 같은 검사로 처리하며 scoped 상수·괄호·shift fixture 작성·미실행. named annotation과 다른 표현 형식은 미완료 변경 경로 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `tests/type_graph_draft_test.cpp`. DCR-249 독립 검토 대기. 다음 WP13과 독립 리뷰에서 annotation provenance·expression 적용 범위 대조, 또는 남은 static collection. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-157b reuse reviewed static text codecs through common TypeSupport · PARTIAL/IN_PROGRESS

부모 `53966018fdadb69e415b0fa22727a3f2bbb190b2`. 기존 StaticTypeSupport 소유·CDR 경계에 std::allocator String8/String16용 StaticTextCodec 및 명시 unit cap을 연결한다. 기존 scalar typed get/set의 지원 범위를 보존한다. UTF 실패 시 기존 sample 보존 fixture 작성·미실행. 고급 static collection·allocator·출시 ABI는 미완료 변경 경로 `adapters/dds_cdr/StaticTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-248 독립 검토 대기. 다음 WP07/WP11 static collection binding 및 WP13 통합 잔여. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-110z retain proven recursive alias edges inside remote SCC shapes · PARTIAL/IN_PROGRESS

부모 `8a23bcb7996ccb265c5b14c39139b1835749de66`. 엄격한 원본 SCC 검증이 완료된 alias를 기존 slot과 일반 alias projection에 연결한다. 증명 가능한 이름 순서의 alias→구조체→직접 익명 시퀀스 재귀 fixture 작성·미실행. 이름 추정이 필요한 typedef-origin collection과 alias-only 순환은 기존 검증 경계 유지 변경 경로 `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. DCR-247 독립 검토 대기. 다음 WP13 독립 검토, 원격 SCC inheritance 및 정확한 advertised extent는 별도 근거 필요. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-110y project verified recursive unions with primitive discriminators · PARTIAL/IN_PROGRESS

부모 `be2c209affac86fe3c5f3a0b66798e8b83b7180f`. 기존 wire union의 primitive discriminator 및 label 검증을 재사용해 실제 branch→시퀀스→union SCC edge를 보존한다. 원본 Complete/Minimal group pair로 검증→투영 fixture 작성·미실행. enum/alias discriminator와 상속 SCC는 여전히 보류 변경 경로 `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. DCR-246 독립 검토 대기. 다음 WP13 및 SCC/ordinary 동등·형상·광고 근거의 독립 검토, 또는 기존 WP04 잔여. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-113y match verified SCC endpoints through shared QoS policy · PARTIAL/IN_PROGRESS

부모 `c7d53a9b868979e7a85a177fa1305d14302f6e73`. 검증된 SCC member reader/writer identity를 공용 endpoint 표현과 reader 정책 이후에만 사용한다. 동일 identity, 다른 member, 원격 증거 대기와 representation 불일치 fixture 작성·미실행. 다른 SCC identity coercion 및 Core endpoint 수명 재검증은 미완료 변경 경로 `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. DCR-245 독립 검토 대기. 다음 WP13 독립 리뷰·체크포인트 또는 혼합 SCC 원격 구조의 union support. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-110x project ordinary aliases across multiple verified SCC groups · PARTIAL/IN_PROGRESS

부모 `ea5ee2d897d348203c6667426197abdda224a8e1`. ordinary root도 SCC root와 동일한 group 예약/해결 경로를 사용하여 복수 SCC 및 ordinary 폐쇄를 한 graph에 투영한다. parent alias와 두 SCC의 실제 raw pair fixture 작성·미실행. SCC 형상 제한과 annotation/KeyHolder의 불확정 범위는 유지 변경 경로 `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. DCR-244 독립 검토 대기. 다음 WP13 독립 검토 및 residual, 또는 explicit SCC member QoS 접점의 작은 후속. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-110w project verified ordinary dependencies reached by SCC members · PARTIAL/IN_PROGRESS

부모 `025647cd20e279568a47b77bc53b88a80503fe22`. SCC member가 도달하는 검증 ordinary 객체를 기존 hash cache로 연결하고 전체 Complete catalogue 도달성 확인을 추가한다. signed Int32 alias가 SCC 구조체에 붙는 실제 raw paired fixture 작성·미실행. group 상속/유니온과 미검증 annotation 의미는 보류 변경 경로 `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. DCR-243 독립 검토 대기. 다음 WP13 인계 또는 ordinary root에서 복수 SCC group/ordinary 의존을 같은 graph로 투영. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-113x apply SCC member identity to QoS only with verified received evidence · PARTIAL/IN_PROGRESS

부모 `8cbdf761417c14edf78c387886c9c4d7e1afb3d4`. Complete member를 자신의 받음 증거와 구속하고 두 MINIMAL group/length/index가 같은 경우 기존 strong helper를 통해 QoS Equivalent를 발행한다. 원본 없는 proof, index 차이 및 미지원 표현의 fixture 작성·미실행. 다른 SCC identity의 호환성과 endpoint commit은 미확정 변경 경로 `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. DCR-242 독립 검토 대기. 다음 혼합 graph의 추가 ordinary 의존 projection 또는 WP13 독립 리뷰 인계. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-110v resolve mixed SCC member wire shapes under the common lookup deadline · PARTIAL/IN_PROGRESS

부모 `9ba65e6d153c6cb711a44ab86fb4cfee4dfcf383`. mixed SCC root/외부 SCC의 실제 단일 조회 및 기존 최종 deadline을 형상 발행에 연결한다. SCC와 ordinary root의 wire shape 발행 경계를 공유한다. 조회 member index·foreign deadline 실패의 출력 보존 fixture 작성·미실행. SCC+ordinary 전체 혼합 형상과 endpoint identity는 접점 미완료 변경 경로 `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. DCR-241 독립 검토 대기. 다음 WP13 잔여 또는 IMPL-113x SCC member 형상/검증된 MINIMAL identity의 명시 경계. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-110u project verified inter-component SCC edges in a single remote wire graph · PARTIAL/IN_PROGRESS

부모 `f30cbede860c0faea446322af75ca7799fbeecdc`. 검증된 SCC root 및 외부 SCC의 형상 slot을 그룹별로 선예약하고 기존 빌더로 채워 같은 graph 안의 cross-group edge를 보존한다. 기존 단일 SCC와 같은 projection 사용. 실제 parent→외부 group fixture 작성·미실행. ordinary 의존이 섞인 group, 상속/기타 형상은 미완료 변경 경로 `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. DCR-240 독립 검토 대기. 다음 IMPL-110v mixed SCC WireSchema 단일 조회 deadline 또는 원격 member identity의 좁은 후속. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-110t reuse mixed lookup deadline for ordinary SCC wire schema · PARTIAL/IN_PROGRESS

부모 `048f9b61eb617d0adea881a57e6c0ba6638971b2`. 원격 ordinary with SCC WireSchema의 검증·투영·최종 발행을 동일 lookup deadline helper로 묶는다. store 왕복과 만료 후 기존 shape 보존 fixture 작성·미실행. 단일 외부 SCC 형상, 전체 discovery 광고·QoS는 별도 변경 경로 `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. DCR-239 독립 검토 대기. 다음 IMPL-110u 원격 SCC group 수 증가 또는 SCC member identity의 근거를 보존하는 작은 후속. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-110s project an ordinary remote root over one proven SCC wire group · PARTIAL/IN_PROGRESS

부모 `26fe82abccb7090c1237f8bcdd56274e3be0c74f`. 동일 raw snapshot의 mixed ordinary pair를 확인한 뒤 한 SCC 구조체/시퀀스 슬롯과 ordinary root WireSchema를 결합한다. 기존 strict verifier·slot builder를 재사용, SCC member로 이어지는 ordinary alias fixture 작성·미실행. 복수 group, 추가 ordinary 의존, key identity 등은 미완료 변경 경로 `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. DCR-238 독립 검토 대기. 다음 IMPL-110t 위 초기 형상을 한 lookup deadline에 연결하거나 WP13 인계. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-110r resolve closed SCC wire schema from the same bounded lookup · PARTIAL/IN_PROGRESS

부모 `0208265c156f62e0cb88df773921b8a93ad32231`. 검증 lookup의 closed 두 그룹을 실제 요청 member index와 결합하고 최종 deadline 전까지만 WireSchema를 발행한다. 저장소에서 sequence member 선택·외부 deadline 실패의 출력 보존 fixture 작성·미실행. mixed SCC, 상속, 전체 identity/QoS는 후속 변경 경로 `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. DCR-237 독립 검토 대기. 다음 IMPL-110s ordinary root/SCC가 섞인 원격 shape에서 초기 지원 범위의 슬롯/외부 도달 정책, 또는 WP13 체크포인트. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-110q project verified closed SCC wire schema for structures and sequences · PARTIAL/IN_PROGRESS

부모 `e7504c575364ac2d7875495a8efe7ddde2d910e2`. 같은 closed paired 원본과 strict SCC proof를 검증한 뒤 기존 원격 구조체/시퀀스 투영을 사용한다. 확인된 group member slot을 먼저 예약해 재귀 edge를 보존한다. 실제 구조체→시퀀스→원 루트 및 index 0 실패 출력 보존 fixture 작성·미실행. 상속/혼합 SCC/원격 identity matching은 미완료 변경 경로 `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. DCR-236 독립 검토 대기. 다음 IMPL-110r 동일 조회 snapshot에서 verified closed SCC WireSchema를 deadline에 묶고 지원 범위를 재확인. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-108ac verify advertised ordinary root extents without guessing SCC extents · PARTIAL/IN_PROGRESS

부모 `85b31d41fdc2b6db477f2080decea9de898e39a0`. 혼합 SCC 폐쇄의 ordinary Complete/Minimal root에 한해 실제 받은 개별 body 크기를 광고와 비교한다. 고정 조회 deadline에서 확인한 뒤 발행하며 잘못된 extent의 기존 출력 보존 fixture 작성·미실행. 의존 SCC의 광고 extent 및 전체 TypeInformation 연결은 여전히 미확정 변경 경로 `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. DCR-235 독립 검토 대기. 다음 WP05/WP06 SCC remote projection의 지원 형상·identity 계약 정리 또는 독립 타입 파서 마감. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-123d validate IDL bit bound through enumerated type resolvers · PARTIAL/IN_PROGRESS

부모 `4a0abe862805da1065e7901783e7751edb688aae`. @bit_bound를 enum/bitmask에만 적용하고 기존 resolver별 bound 허용 범위를 재사용한다. 기본 생략 32와 최대 bitmask 위치 63을 구분하고 유효·범위 및 대상 실패에서 기존 결과를 보존하는 fixture 작성·미실행. 원본 annotation provenance 전체 및 enum extensibility 설정은 미완료 변경 경로 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `tests/type_graph_draft_test.cpp`. DCR-234 독립 검토 대기. 다음 WP08 annotation declaration/typedef compatibility 또는 WP05·WP06 남은 원격 증거. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-123c parse explicit bitmask position in IDL declarations · PARTIAL/IN_PROGRESS

부모 `7c7dd8e3b39ce42cf968fb0d5fb8a56e35efa445`. DDS-XTypes positional bitflag annotation을 기존 resolve_bitmask 진행·중복·bound 계약에 연결한다. implicit successor 및 선언 기본 bound 초과에서 기존 출력 보존 fixture 작성·미실행. @bit_bound·일반 annotation semantics는 다음 단계 변경 경로 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `tests/type_graph_draft_test.cpp`. DCR-233 독립 검토 대기. 다음 WP08 `IdlTypeParser.hpp` enum/bitmask에만 적용하는 @bit_bound. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-123b parse source enum value and default literal annotations · PARTIAL/IN_PROGRESS

부모 `be3ca7bc636af2fcccc8cd925bda6a35dbf4659a`. OMG DDS-XTypes 1.3 enum literal @value의 signed Int32 positional 입력 및 @default_literal을 기존 EnumeratedResolver와 scope에 연결한다. 음수 predecessor 진행, 명시 default 및 중복·범위 실패의 원래 결과 보존 fixture 작성·미실행. 일반 annotation/named expression 및 remote enum source witness는 미완료 변경 경로 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `tests/type_graph_draft_test.cpp`. DCR-232 독립 검토 대기. 다음 WP08 bitmask position/bit_bound 또는 WP05·WP06의 독립 후속. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-118b parse independent declarators in one IDL typedef · PARTIAL/IN_PROGRESS

부모 `11d60adaa0e75cb4596ae5f252931a6d775330c6`. OMG IDL 4.2 declarators 문법의 comma-separated typedef에서 각 alias가 원래 base와 자체 배열 차원을 사용하도록 기존 ScopeArena/anonymous array 발행을 재사용한다. duplicate·root limit 실패 시 기존 문서 결과를 보존하는 fixture 작성·미실행. struct의 다중 선언자는 별도 변경 경로 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `tests/type_graph_draft_test.cpp`. DCR-231 독립 검토 대기. 다음 IMPL-120b struct member declarator 목록과 ID·복사되는 주석의 계약 또는 WP06 원격 증거 잔여. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-145b clone active complex loans into independently owned samples · PARTIAL/IN_PROGRESS

부모 `5b9c96d2c98e7085a3d77344540c984e13ca6072`. 두 PSM 공통 clone에 기존 active LoanLease 복제 경로를 연결한다. 읽기 전용 대여 자체는 그대로 두고 독립 후보만 발행하며 반환 alias의 실패 출력 보존 fixture 작성·미실행. suspended/revoked 표시는 기존 정책 유지 변경 경로 `include/dds/xtypes/detail/BindingDataReference.hpp`, `tests/native_binding_data_reference_test.cpp`. DCR-230 독립 검토 대기. 다음 WP04/TypeSupport 소유 한도의 좁은 잔여 또는 미결 SCC wire schema. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-143b share complex copy writes with Modern DynamicData values · PARTIAL/IN_PROGRESS

부모 `9525ea11e55959bd4dbf9b2f8973a30c34b5c4ca`. Modern의 이름/ID `value<DynamicData>` 경로를 Traditional과 같은 exact-snapshot NativeData target 후보 발행에 연결한다. 소유 복사 독립성·반환된 loan 입력 시 실패 보존 fixture 작성·미실행. cross-schema conversion과 최종 API는 보류 변경 경로 `include/dds/core/xtypes/DynamicData.hpp`, `public_api_tests/psm2012_data_consumer.cpp`. DCR-229 독립 검토 대기. 다음 WP04 optional 복합 발행 또는 WP05/WP06 원격 SCC schema의 보수적 계약. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-138b publish Traditional complex writes through existing native copy · PARTIAL/IN_PROGRESS

부모 `c0f5db788a8468ea72dd947314e0edb86ed013fd`. 기존 exact snapshot native 복합 복사를 Traditional preview `set_complex_value`와 공통 BindingDataReference에 연결한다. source root만 허용하고 대상 활성 loan은 기존 권한으로 판단한다. 기존 값 보존·복사 독립성·nil fixture 작성·미실행. 최종 ABI와 변환 정책은 별도 변경 경로 `include/dds/xtypes/detail/BindingDataReference.hpp`, `include/dds/xtypes/traditional/DynamicData.hpp`, `traditional_api_tests/data_consumer.cpp`. DCR-228 독립 검토 대기. 다음 IMPL-143b 동일 native 경로를 Modern `value<DynamicData>` 쓰기에 제한적으로 연결. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-126b limit IDL include directives to the first token on a line · PARTIAL/IN_PROGRESS

부모 `d3fdbee83e96f7d7a4251a71b0542eb17ab09f29`. 기존 lexer token에서 공백·주석을 제외한 행 첫 토큰을 추적하여 같은 행 선언 뒤 #include를 provider 호출 전 거부. 앞쪽 주석과 CRLF의 정상 처리 및 실패 시 원래 출력 보존 fixture 작성·미실행. macro, line splice, conditional은 계속 부분 변경 경로 `include/dds/xtypes/detail/IdlLexer.hpp`, `include/dds/xtypes/detail/IdlTypeParser.hpp`, `tests/type_graph_draft_test.cpp`. DCR-227 독립 검토 대기. 다음 WP08 independent annotation/parser 또는 IMPL-108/110의 공개되지 않은 증거 잔여. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-110p project verified type level verbatim without altering wire shape · PARTIAL/IN_PROGRESS

부모 `5167a0e0587d119b913f8e54d19861c5b9b98281`. annotation semantic import를 통과한 원본 paired 증거에 한해 구조체의 type-level verbatim을 레이아웃과 분리한다. 평범한 wire-only TypeInformation에서 여전히 거부되는 경로와 명시 semantic 경로의 미실행 fixture를 작성했다. member builtin, enum 원본 의미 및 SCC schema는 보류 변경 경로 `adapters/dds_cdr/OrdinaryTypeInformation.hpp`, `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `adapters/dds_cdr/complete_xcdr2_test.cpp`. DCR-226 독립 검토 대기. 다음 WP08 독립 IDL include/전처리의 닫힌 계약 또는 미지원 enum 원본 witness 인계. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-108ab bind ordinary mixed lookup proofs to the publication deadline · PARTIAL/IN_PROGRESS

부모 `17cec7ab5c216d4527efc6d51aa0077eaccb7738`. ordinary root with SCC와 SCC root의 한 snapshot·최종 deadline 발행 경로를 공유한다. 검증 도중 만료 시 기존 완성 proof를 보존하는 clock fixture 작성·미실행. 광고 extent, 외부 RPC와 SCC 원격 schema는 별도 변경 경로 `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. DCR-225 독립 검토 대기. 다음 IMPL-108ac 또는 WP08 확정 독립 항목. annotation-only enum은 원본 witness를 확인하고 없는 semantics를 만들어내지 않는다.. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-108aa admit ordinary roots anchored in verified SCC lookup closures · PARTIAL/IN_PROGRESS

부모 `4878204e1b20fca3f6f7187bb269a3b18607deea`. SCC와 ordinary root가 공용 bounded raw catalogue parser를 쓰고 ordinary root의 양쪽 실제 body·SCC 도달 폐쇄를 기존 paired verifier에 연결한다. 검증 완성 후 같은 atomic batch에 넣는다. SCC-referencing alias를 저장·조회·재검증하는 fixture 작성·미실행 변경 경로 `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. DCR-224 독립 검토 대기. 다음 IMPL-108ab ordinary-with-SCC의 명시 deadline 조회 및 후속 광고 extent는 별도 검토. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-108z publish whole verified mixed lookup closures atomically · PARTIAL/IN_PROGRESS

부모 `f30421175fd6ba99081ead05bc186583a2e8a60f`. 같은 raw closure에서 검증된 ordinary·SCC 소유 본문 전부를 한 atomic store batch로 등록. 기존 SCC 두 항목 삽입도 같은 후보/한도 경로를 재사용한다. 사전 child 삽입 없는 왕복과 전체 용량 실패 시 부분 등록 없음의 미실행 fixture를 추가했다. peer 수집·advertised extent 미확정 변경 경로 `include/dds/xtypes/detail/TypeLookupStore.hpp`, `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. DCR-223 독립 검토 대기. 다음 IMPL-108aa ordinary root with SCC의 raw closure 진입점 및 독립 annotation 경계.. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-113w bind strict native remote QoS to verified paired identity · PARTIAL/IN_PROGRESS

부모 `a1502da0530470b94af963cc665404ceffb0bb52`. 동일한 paired Complete/Minimal 원본 snapshot에서 기존 native importer를 통과한 입력에만 MINIMAL identity를 보존한다. strict 양방향 비교에서 검증 identity를 활용하고 일반 native 경로의 보수적 판정을 유지한다. 동일 identity 및 불허 representation 출력 보존 fixture 작성·미실행 변경 경로 `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `include/dds/xtypes/detail/TypeRegistry.hpp`, `adapters/dds_cdr/complete_xcdr2_test.cpp`. DCR-222 독립 검토 대기. 다음 IMPL-108z 또는 annotation-only 타입 중 wire에서 확정 가능한 범위, 원본 enum witness가 없는 경우 별도 미완료. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-108y admit verified mixed SCC roots into the lookup store together · PARTIAL/IN_PROGRESS

부모 `d811f535ee6854d85ae3e5cb6c37e06829efe292`. 소유 혼합 snapshot의 모든 본문과 쌍을 검증한 뒤 동일 Complete/Minimal root 버퍼만 기존 atomic insert에 전달한다. 외부 SCC를 가진 parent의 정상 저장→동일 snapshot 재조회와 변조 실패 무변경 fixture 작성·미실행. 외부 catalogue 수집과 advertised extent는 아직 별도 변경 경로 `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `include/dds/xtypes/detail/TypeLookupDto.hpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. DCR-221 독립 검토 대기. 다음 IMPL-108z mixed ordinary/SCC record 모집 및 ordinary 쪽 저장 권한 또는 annotation enum 외의 확정 잔여. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-113v check enum discriminator domains for related union key holders · PARTIAL/IN_PROGRESS

부모 `f15f60298db24599d1ebf2959d6bdff34dc814e8`. 기존 enum KeyHolder 관계가 확정되는 경우 writer literal의 signed 값마다 기존 label/default 및 branch bounds를 재사용해 관련 union key를 확인한다. 음수 literal의 default 영역과 reader←writer bound 방향 fixture 작성·미실행. 원격 Unknown enum 및 data union 확장 domain은 보류 변경 경로 `include/dds/xtypes/detail/WireAssignability.hpp`, `adapters/dds_cdr/complete_xcdr2_test.cpp`. DCR-220 독립 검토 대기. 다음 IMPL-108y annotation-only enum의 원본 선언 증거를 요구하는 기존 importer 경계 또는 독립 parser/WP04 잔여. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-113u match native and remote endpoint roles with admitted representation · PARTIAL/IN_PROGRESS

부모 `610152bdc4c998d8ed2ffd33f4910dd15120027a`. native reader와 remote writer 및 역방향을 각각 실제 광고 Complete root와 연결하고 공용 representation/name 정책 및 선택 encoding을 같은 reader 정책에 전달한다. identity 미확정 strict, 원격 대기, 광고 mismatch 출력 보존 fixture 작성·미실행. endpoint commit 및 atomic updates는 보류 변경 경로 `include/dds/xtypes/detail/EndpointMatch.hpp`, `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `adapters/dds_cdr/complete_xcdr2_test.cpp`. DCR-219 독립 검토 대기. 다음 IMPL-113v 기존 Minimal identity 증거를 사용할 수 있는 native/remote QoS의 범위, 또는 명시 KeyHolder 정책의 남은 영역. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-110o project advertised remote schema from the verified lookup snapshot · PARTIAL/IN_PROGRESS

부모 `484dd9ab6164fb823c33952dee9b7cc3f369f5c9`. 광고에서 두 도메인을 확인한 같은 조회의 Complete root와 catalogue 소유 DTO를 wire-only projection에 넘겨 재조회·중복 decode를 제거한다. 별도 verified TypeInformation 진입점과 annotation 경로가 투영·deadline을 공유한다. 한 번 조회 경계의 clock fixture 작성·미실행. SCC schema와 미지원 annotation은 보류 변경 경로 `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `adapters/dds_cdr/complete_xcdr2_test.cpp`. DCR-218 독립 검토 대기. 다음 IMPL-113u native/remote pair QoS의 검증 encoding과 방향성 경계. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-108x resolve mixed SCC evidence from one deadline-bound lookup · PARTIAL/IN_PROGRESS

부모 `438c7a9de8af63169cdb09b2b3567f1f727055ab`. TypeLookupStore의 한 snapshot을 실제 mixed proof로 연결하고 검증 완료 후 동일 deadline을 다시 확인한 경우에만 발행한다. 정상 known pair, 미보유 dependency 및 외부 store deadline의 출력 보존 fixture 작성·미실행. 혼합 원본 저장 권한과 전송 세션은 별도 변경 경로 `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. DCR-217 독립 검토 대기. 다음 IMPL-110o 검증된 ordinary snapshot과 WireSchema로 투영하는 기존 경계를 점검하고 dependency 소유 증거를 재사용. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-108w verify raw mixed SCC snapshot through existing closure proof · PARTIAL/IN_PROGRESS

부모 `49c09ebf1286dc1bc0bbb8a223fbc8c3ba900f04`. 동일 raw snapshot에서 domain별 ordinary/SCC DTO와 원본을 함께 구성하고 중복·누락 및 동일 누적 해석량을 확인한 뒤 기존 full closure/hash/strict projection/원본 대조로 위임한다. 외부 group 정상 및 누락 실패의 기존 증거 보존 fixture 작성·미실행. advertised extent 해석은 보류 변경 경로 `adapters/dds_cdr/CompleteXcdr2Wire.hpp`, `adapters/dds_cdr/MinimalXcdr2Wire.hpp`, `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. DCR-216 독립 검토 대기. 다음 IMPL-108x TypeLookupStore의 get_mixed_before와 이 검증기를 같은 deadline 경계로 연결. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-108v reuse raw SCC frame readers for mixed lookup candidates · PARTIAL/IN_PROGRESS

부모 `9b192137f01eca5370200c3949a4f76a90cb4d37`. Complete/Minimal 양쪽에서 group index 0과 기존 bounded frame parser를 재사용해 raw DTO 후보를 해석하며 기존 검증 진입점도 같은 parser를 사용한다. 길이·잘린 body의 미실행 fixture를 추가했다. 단순 프레임 해석에서 증거는 발행하지 않는다 변경 경로 `adapters/dds_cdr/CompleteXcdr2Wire.hpp`, `adapters/dds_cdr/MinimalXcdr2Wire.hpp`, `adapters/dds_cdr/minimal_xcdr2_test.cpp`. DCR-215 독립 검토 대기. 다음 IMPL-108w TypeDiscoveryXcdr2.hpp에서 혼합 조회 snapshot의 ordinary/SCC 후보 카탈로그 구성 및 기존 전체 검증과 연결. WP13/WP14 OPEN. configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-113t enum key domain and effective union key · PARTIAL/IN_PROGRESS

부모 `5204889cc356ae1f557320de40476f4b60a0cfdb`. IMPL-113t: 기존 Minimal key_bounds의 모든 writer enum literal 요구를 native WireSchema KeyHolder에 적용(동일 holder bound/확정 ext, 일반 관계 및 이름 확인, reader superset 허용, writer literal 누락 거부). Native union projection의 discriminator_key를 local 선언에서 상속 해소된 Arena 값으로 수정. APPENDABLE enum key 방향 fixture 작성·미실행. DCR-214 독립 리뷰 대기. 이번 10개 배치(108r/s/t/u,110m/n,113q/r/s/t) 소스 반영 종료. 다음: 원격 혼합 SCC 전체 raw decode/lookup 연계, remote WireSchema 및 native/remote pair QoS, annotation-only enum/builtin 및 독립 정적 리뷰. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-113s collection evidence boundaries · PARTIAL/IN_PROGRESS (CURRENT)

부모 `0a27a883347bfeb612e023a1b75774c7a6199329`. IMPL-113s: 공용 collection 비교에서 명시 external element/map key storage를 기존 aggregate 제한과 일치시켜 양의 판정을 보류하되 증명된 child/bound 불일치는 유지한다. map key/element의 불확정 결과 결합 및 TypeArena key-shape의 map 제외를 KeyHolder에 맞춤. 외부 storage/leaf 불일치 fixture 작성·미실행. 표준상 external 자체를 비호환으로 단정하지 않는다. DCR-213 독립 리뷰 대기. 다음 113t. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-113r union key coverage · PARTIAL/IN_PROGRESS (CURRENT)

부모 `9b14411b81228180823637af858e08bc8cc8b0d1`. IMPL-113r: 기존 Minimal union_key_coverage의 primitive discriminator 영역 분할을 공용 WireAssignability KeyHolder로 연결. 명시 label 합집합 및 남은 default 영역마다 실제 writer branch의 reader 존재/related key bound 검사, 같은 label lookup을 data 비교에 재사용. enum domain/비-delimited nested union은 보수적으로 미확정. 양방향 string bound 및 reader default 누락 fixture 작성·미실행. DCR-212 독립 리뷰 대기. 다음 113s. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-113q scoped active relation paths · PARTIAL/IN_PROGRESS (CURRENT)

부모 `66834301ec61bfaec8be4cb2ea225a001b2868a2`. IMPL-113q: WireAssignability의 active path를 Normal/Data/Holder 별로 구분하고 RAII scope가 종료 시 slot을 해제한다. 기존 depth/steps 경계 유지, KeyHolder collection/union 재귀도 실제 active-pair 검사. 재방문은 양의 증거가 아님. shape-only 순환 collection Indeterminate fixture 작성·미실행. DCR-211 독립 리뷰 대기. 다음 113r. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-110n validate wire projection flags · PARTIAL/IN_PROGRESS (CURRENT)

부모 `b15d2967d31c1c0b336691122566da3c425a8be0`. IMPL-110n: 공용 WireSchema publication 시 TryConstruct enum, collection flag 적용 위치, aggregate ext, discriminator key, structure/union member flag 및 default 구조를 검증. Unknown flag는 기존 계약처럼 허용하되 잘못된 알려진 값은 거부. shape graph의 잘못된 enum/위치/출력 보존 fixture 작성·미실행. DCR-210 독립 리뷰 대기. 다음 113q. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-110m native bitset metadata · PARTIAL/IN_PROGRESS (CURRENT)

부모 `fe3c854fc361b0cfdabd43767294e09ecb726106`. IMPL-110m: 이전 NativeSchema가 Bitset의 field/extent를 누락하고 빈 DTO로 통과시키던 경계 보완. 기존 TypeArena base chain/absolute position을 재사용해 선언 extent 및 field를 투영; 원격 extent Unknown 유지. Boolean/uint16 position 밖은 Unsupported, sample wire assignability는 아직 Indeterminate. enum default 탐색 work 계상. 상속 bitset fixture 작성·미실행. DCR-209 독립 리뷰 대기. 다음 110n. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-108u mixed lookup snapshot · PARTIAL/IN_PROGRESS (CURRENT)

부모 `1b28d25fbd7adb4fa784cc6c0da45ded133d39b0`. IMPL-108u: mixed ordinary/SCC 원본을 동일 lock과 deadline의 내부 snapshot으로 조회. ordinary와 SCC 기존 경로가 같은 read_records를 재사용하며 DTO 종류는 별도 유지, ObjectRecord 메타데이터 예약 바이트도 선차감. 누락/혼합 정상/실패 출력 보존 fixture 작성·미실행. DCR-208 독립 리뷰 대기. 다음 110m. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-108t atomic SCC group insertion · PARTIAL/IN_PROGRESS (CURRENT)

부모 `e09506d8c89f9246d3cf2e56b615d8c997896610`. IMPL-108t: sealed Complete/Minimal SCC 두 항목을 동일 lock, shared capacity/bytes로 사전 검사하고 두 번째 할당 실패 시 첫 신규 node rollback. 기존 항목과 동일 body는 멱등. 쌍의 의미 권한은 부여하지 않고 조회 시 기존 pair 검증 유지. capacity 부족 무변경/역순 거부/한 항목 선등록/멱등 fixture 작성·미실행. DCR-207 독립 리뷰 대기. 다음 108u. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-108s owned closed SCC seal · PARTIAL/IN_PROGRESS (CURRENT)

부모 `5e2f2d57ee9a139a4bc62eebaeda7296250ef301`. IMPL-108s: closed pair seal을 검증 후 외부 원본 재복사 대신 소유 bytes 선복사→동일 bytes 검증→성공 발행으로 변경. 최초 borrow 안정성은 caller 계약. closed raw proof도 all_received 일관 표시. 변조/byte cap 실패 출력 보존 fixture 작성·미실행. DCR-206 독립 리뷰 대기. 다음 108t. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-108r verify resolved bytes for mixed SCC root pair · PARTIAL/IN_PROGRESS (CURRENT)

부모 `8f5cb8dfd519a1564894e4265191f072e7701660`. SCC root mixed pair의 기존 strict/hash 검증 후 Complete root 제외/Minimal root 포함 실제 resolved 전체 본문을 exact key와 공동 도메인 byte 한도로 비교. 양쪽 원본 완료 표시 및 누락 실패시 이전 증거 유지 fixture 작성·미실행. 다음 108s. DCR-205 독립 리뷰 대기. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-108q closed SCC lookup · PARTIAL/IN_PROGRESS (CURRENT)

부모 `6b44482b7120f41670036f4e1b6735b81f9ac266`. IMPL-108q: closed SCC pair 양쪽 실제 resolved bytes 검증 후에만 sealed group body 생성. 기존 TypeLookupStore에 ordinary와 분리된 domain/hash/length/index0 저장 키 및 전체 group 단위 조회(동일 lock, deadline, 공유 record/byte 상한, 실패 출력 보존) 추가. TypeInformation known zero-dependency 양쪽 group 조회를 raw pair 재검증에 연결. RTPS TypeObjectReply의 개별 body와 내부 sequence를 구분. 외부 SCC/ordinary 혼합 discovery transport, SCC advertised extent, Remote WireSchema 및 endpoint 연계 OPEN. 누락/정상/잘못된 index·length/unknown count fixture 작성·미실행. DCR-204 독립 리뷰 대기. 사용자 지정 10개 배치 소스 반영 종료(전체 요구사항 완료 아님). WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 — IMPL-113p scoped coercion policy · PARTIAL/IN_PROGRESS (CURRENT)

부모 `54c720ea3cccc8c1894ee1d2286600636e2e103e`. IMPL-113p: prevent_type_widening을 graph member 검사에 전달하고 reader-only nonoptional member를 거부한다. DDS-XTypes 1.3 §7.6.3.4.1의 방향 표현은 RTI reader-wider 사례와 대조하여 reader←writer 방향으로 제한 구현, 독립 리뷰에서 규범 해석 확인 필요. Union partition 차이는 widening 미확정 유지. 검증된 ordinary MINIMAL hash의 strict 비동등, endpoint invalid policy 사전 거부 추가. 방향/optional fixture 작성·미실행. 범용 widening/강한 재귀/key/remote endpoint 연계 OPEN. DCR-203 독립 리뷰 대기. 다음 108q. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 — IMPL-113o native recursive obligations · PARTIAL/IN_PROGRESS (CURRENT)

부모 `85058ecbf5120f106421dc7e20260b6212afe969`. IMPL-113o: native TypeArena 기반 WireSchema에 shape-only와 구분된 graph evidence를 보존. 기존 비교가 Indeterminate일 때만 제한된 pair obligation worklist를 완전 조사한다. 키/외부/union/map/비-delimited nested aggregate 제외, 동일 member 관계 및 sequence/array bound·flags, 모든 leaf 비교 후에만 양의 결과. 서로 다른 native recursive struct 정상/leaf mismatch fixture 추가·미실행. 일반 recursive evolution/remote SCC/key view 및 representation equivalence OPEN. DCR-202 독립 리뷰 대기. 다음 113p,108q. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 — IMPL-113n recursive related key views · PARTIAL/IN_PROGRESS (CURRENT)

부모 `a7d73c11970ebf2f9e98058d63bfb5b73e725c33`. IMPL-113n: flat key shortcut을 원본 WireSchema의 별도 data(KeyErased)/KeyHolder 순회로 확장. 동일 관련 member 집합의 MUTABLE ID 재배치, 중첩 구조체, primitive/string 및 지원 Collection/Bitmask/Enum의 key bound/값 도메인 검사. 복합 구조체의 원래 data 관계도 별도 확인. 기존 flat fixture와 MUTABLE reorder fixture 작성·미실행. 다른 크기 holder/일반 union branch key coverage/재귀 key 및 remote complex key admission은 OPEN. DCR-201 독립 리뷰 대기. 다음 113o/p,108q. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 — IMPL-113m union partitions · PARTIAL/IN_PROGRESS (CURRENT)

부모 `a78fbbd8c5d37cb16175db75dbdfd5fbaa7407de`. IMPL-113m: 기존 MinimalAssignability union_type과 대조하여 FINAL/APPENDABLE/MUTABLE label partition 비교를 공통 경로로 정리. FINAL은 양쪽 명시 label 집합 및 default 존재, extensible은 공통 label, ID/name·대응 branch 검사. native enum discriminator는 ext/bitbound 판정 및 동일 domain에서만 양의 결과 허용. FINAL label 누락 reject/분할 fixture 수정·추가, 미실행. 서로 다른 enum domain/복합 key/재귀 및 conversion OPEN. DCR-200 독립 리뷰 대기. 다음 113n/o/p,108q. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 — IMPL-110l native enumerated projection · PARTIAL/IN_PROGRESS (CURRENT)

부모 `22797aca698840472bc1e9f07264bdcafaee50e9`. IMPL-110l: NativeSchema의 Enum/Bitmask 실제 arena metadata를 정규 값/위치 배열 및 별도 ext/default 증거로 투영. Native enum 양쪽 ext/동일 bit_bound/이름 충돌 없는 제한 비교를 기존 Minimal 규칙과 대조 적용, nested 동일 Bitmask 허용. 원격 ext/default는 추정하지 않음. 기존 witnessed fixture로 native projection/비교 시험 추가·미실행. 일반 enum 이름 무시·원격 선언 증거·bitmask key cross-kind·enum bound 일반화 OPEN. DCR-199 독립 리뷰 대기. 다음 113m/n/o/p,108q. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 — IMPL-110k annotation-only alias closure · PARTIAL/IN_PROGRESS (CURRENT)

부모 `4248424f2051a7e3bb2c59ea3bda649c9e8b5ac6`. IMPL-110k: 110i의 정적 결함 수정(재decode annotation은 declaration_order/explicit_default가 없어서 strict importer가 무조건 거부). wire 값 검사에만 임시 canonical 순서/유효 default 표현을 사용하고 native 결과를 폐기해 원본 provenance를 발행하지 않는다. annotation-only plain alias parameter 폐쇄를 추적하고 data 경로의 누락은 projection에서 거부. Remote schema의 custom alias/collection/union 사이트 및 alias 도달 카탈로그를 확장. enum/bitset source witness, builtin의 wire 적용, SCC 비대칭은 OPEN. alias annotation fixture 및 기존 110i fixture 재검토·미실행. DCR-198 독립 리뷰 대기. 다음 110l,113m/n/o/p,108q. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 — IMPL-108p raw mixed dependency bodies · PARTIAL/IN_PROGRESS (CURRENT)

부모 `19adc47707ac0ebf5ac27ba596fb524b0ab1b883`. IMPL-108p: OrdinarySccPairEvidence의 원본 의존 bytes opt-in을 추가했다. 양쪽 root 및 exact closure 검증 이후 동일 codec의 resolved canonical bytes를 도메인별 원본 ordinary/SCC 목록과 정확 비교하고 원본 전체 일치만 표시한다. 루트 실제 extent 기록, SCC sequence extent를 광고 individual extent로 승격하지 않는다. 변조/출력보존 fixture 작성·미실행. SCC root raw pair/광고 SCC extent 표준 해석 및 actual allocation peak OPEN. DCR-197 독립 리뷰 대기. 다음 110k,110l,113m/n/o/p,108q. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 — IMPL-108o ordinary mixed paired evidence · PARTIAL/IN_PROGRESS (CURRENT)

부모 `eebf40aed8d084cf2d66053abba94a4f6df30e7e`. IMPL-108o: Minimal ordinary mixed root의 canonical/hash/exact closure를 기존 Validator 및 SCC 의존 검증 helper에 연결. 기존 MinimalXcdr2 catalog projection을 공통화하고 strict Complete import + 양쪽 root projection을 결합한 scoped OrdinarySccPairEvidence 추가. alias→SCC pair 및 잘못된 mapping/실패 출력 보존 fixture 작성·미실행. 외부 원본 bytes/광고 extent/annotation 비대칭은 OPEN. DCR-196 독립 리뷰 대기. 다음 108p,110k,110l,113m/n/o/p,108q. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 — IMPL-108n verify Complete ordinary root with mixed SCC closure · PARTIAL/IN_PROGRESS (CURRENT)

부모 `fca65486f816b71b76a4a67c60c8fbc80ed7c510`. 기존 Complete mixed visitor를 ordinary root에 연결하고 root 제외/exact closure, root canonical/hash, shared bytes/steps를 적용했다. 기존 단독 API는 SCC 거부 유지. alias→SCC 정상/누락/root 재등록/한도/legacy 거부 fixture 작성·미실행. 다음 108o,108p,110k,110l,113m/n/o/p,108q. DCR-195 독립 리뷰 대기. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-108m annotation lookup and remote schema integration · PARTIAL/IN_PROGRESS (CURRENT)

부모 `2a83c62f4761aa8ca925e1fc689d980d91523450`. IMPL-108m: 110i에서 검증한 Complete-only annotation dependency를 OrdinaryTypeInformation에 보존하고 명시 후보+arena limits로 TypeLookupStore의 실제 양쪽 본문 조회/광고/폐쇄를 연결. 검증된 구조체/멤버 custom annotation만 wire-only projection의 별도 도달 집합으로 계산하며 builtin/기타 사이트 및 SCC lookup은 보수적으로 제외. 누락·중복·기존 결과 보존/strict identity fixture 추가·미실행. 교차 정적 검토에서 113j flat key shortcut의 depth 검사 위치를 scalar와 분리. DCR-194 독립 리뷰 대기. 사용자 지정 10개 순서의 소스 배치/재감사 반영 종료(요구사항 전체 완료 아님). WP13/WP14 OPEN; compile/test/CI 미실행. 다음: ordinary SCC root/annotation 전체 그래프 및 general key/enum/recursion/QoS 잔여 정합성 검토.

## 2026-12-14 — IMPL-113l graph coercion options · PARTIAL/IN_PROGRESS (CURRENT)

부모 `889719183588cfecb0f0472fdf473711bf7bdab3`. IMPL-113l: TypeConsistency의 ALLOW 정책에서 member name 무시, string/sequence bound를 지원 graph의 실제 대응 member/element에 전달. unknown bound는 양의 근거 아님. key loss 검사는 정책과 별개. 원격 paired MINIMAL identity에 한해 strict equivalence를 직접 인정하는 advisory API 추가. 일반 prevent_type_widening, strict 비동일 identity, endpoint force_validation/name fallback 통합은 OPEN. 이름 변경+내부 string bound fixture 추가·미실행. DCR-193 독립 리뷰 대기. 다음 108m. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 — IMPL-113k strong nested union and SCC member identity · PARTIAL/IN_PROGRESS (CURRENT)

부모 `e05973e78eab452c1d9f2805d4fd53867dfff1e2`. IMPL-113k: nested non-key delimited union의 strong assignability 및 실제 depth 전파. 기존 active pair는 근거 없는 양의 추론을 하지 않는다. ClosedSccPairEvidence가 검증한 양쪽 MINIMAL group/length/member index에 한해서 재귀 member strong equivalence 증거 연결. 서로 다른 identity는 Indeterminate, group index0/foreign member는 거부. XCDR1/2 nested union 및 SCC 실제 member fixture 추가·미실행. 일반 이종 재귀 graph fixpoint와 key/FINAL non-delimited 비교는 OPEN. DCR-192 독립 리뷰 대기. 다음 113l/108m. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 — IMPL-113j flat key relation · PARTIAL/IN_PROGRESS (CURRENT)

부모 `5fbed1eb643e65d182d14315f05c6fd8d87b9414`. IMPL-113j: Table 19 KeyErased/KeyHolder의 동일 멤버 배열 flat 구조체 부분집합을 기존 WireAssignability에서 검사. 명시 key 또는 전체 implicit holder 선택과 string bound loss 검사, MU 유지, 별도 graph/identity 생성 금지. outer key의 양방향 string bound fixture 추가·미실행. 복합/재귀 holder, union 및 collection key 전체 규칙은 OPEN. DCR-191 독립 리뷰 대기. 다음 113k/l,108m. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 — IMPL-113i extensible union assignment · PARTIAL/IN_PROGRESS (CURRENT)

부모 `4c59d39a71aa805920d7c9ffa004212945ff1146`. IMPL-113i: Table 19 APPENDABLE/MUTABLE union의 primitive discriminator, 공통 label, 양방향 ID/name 관계, 명시 case와 default 대응을 기존 WireAssignability에 연결했다. child strong 판정 미지원/외부 저장소는 Indeterminate, 기존 FINAL 경로 유지. 양방향 추가 case, default type 불일치, 공통 label 없음 fixture 추가·미실행. 복합 discriminator/key/재귀 및 전체 QoS는 OPEN. DCR-190 독립 리뷰 대기. 다음 113j/k/l,108m. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 — IMPL-110j enumerated wire identity and root bitmask assignment · PARTIAL/IN_PROGRESS (CURRENT)

부모 `d5f54b01ca37730317b54c8ed7b1941f273e592f`. IMPL-110j: OMG DDS-XTypes 1.3 §7.2.4.4.4 Table 15 및 §7.2.4.4.7 Table 18 text(official PDF) 기반으로 검증된 root Bitmask의 동일 bound 및 양방향 unsigned holder bucket assignability를 구현. 원격 schema는 paired MINIMAL wire identity를 별도 보존하며 enum의 source extensibility/implicit default/ignore_literal_names는 추정하지 않는다. 기존 NativeSchema 제한, nested/key/변환 및 일반 enum semantic equivalence는 OPEN. enum Indeterminate/bitmask positive/UInt64 양방향/UInt32 reject 및 paired identity fixture 작성·미실행. 공식 PDF screenshot 시도 실패, text 확인 범위. DCR-189 독립 리뷰 대기. 다음 113i/j/k/l,108m. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 — IMPL-110i ordinary annotation-only pair evidence · PARTIAL/IN_PROGRESS (CURRENT)

부모 `82108d8db0271ddd7d5867c1a6c7debfec6dc634`. IMPL-110i: ordinary TypeInformation의 명시 opt-in annotation 경로를 기존 pair 검증에 연결했다. 실제 도달 Complete 객체를 canonical 재decode 후 기존 strict importer에서 선언/적용 NameHash/값/기본값을 검증하고, direct primitive/string parameter annotation만 Complete-only 생략을 허용한다. mapped count와 양쪽 closure 별도 유지, 기존 일반 경로의 거부 계약 및 실패 출력 보존. 기존 applied fixture의 Complete count 1/Minimal count 0, 잘못된 NameHash, 구 API 거부 fixture 작성·미실행. 일반 annotation 의존 graph, metadata sidecar remote 공개, lookup admission 및 SCC annotation 비대칭은 OPEN. DCR-188 독립 리뷰 대기. 다음 110j,113i/j/k/l,108m. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 — IMPL-108i re-audit after 108j/108k · PARTIAL/IN_PROGRESS (CURRENT)

부모 `0221bf0477e020b192eece6f8f10667b991efd81`. 사용자 지정 IMPL-108i 재감사. 108j 공유 visitor와 108k strict pair 연결을 정적 대조했다. SCC-only와 empty-ordinary mixed 경로가 같은 외부 그룹을 한 번만 charge하며 root catalog 삽입을 거부하는 구조를 유지한다. 동일 외부 group의 두 member 참조, exact/one-less byte budget, group index 0/length 불일치, root 재등록, SCC-only/mixed parity fixture 추가. mixed fixture FQN 중복을 분리했다. 제품 코드·설계 변경 없음. 실제 시험·독립 리뷰 미실행. DCR-185/186/187 OPEN 유지. 다음 110i annotation evidence, 110j, 113i/j/k/l, 108m. WP13/WP14 OPEN.

## 2026-12-14 — IMPL-108k multi-component paired projection · PARTIAL/IN_PROGRESS (CURRENT)

부모 `78381780264bb0d5b58c857216db9d38998747ca`. IMPL-108k: 기존 strict Complete importer를 전체 mixed catalog에 적용하여 실제 SCC/FQN 순서를 검사하고, Minimal exact 다중 SCC/ordinary 폐쇄의 canonical hash 및 전체 Complete→Minimal mapping/각 resolved projection bytes를 대조한다. scoped ClosedSccPairEvidence 신규 진입에서 누적 allowance 선예약 및 성공 후만 출력 발행. 2-SCC pair/누락 mapping/기존 proof 보존 fixture 작성·미실행. 외부 및 Minimal 원본 수신 bytes, annotation 비대칭, ordinary root receive, 광고 extent/transport/실제 할당 peak는 OPEN. DCR-187 독립 리뷰 대기. WP13/WP14 OPEN; compile/test/CI 미실행. 다음 사용자 지정 108i 재감사, 이후 110i/110j/113i/113j/113k/113l/108m.

## 2026-12-14 — IMPL-108j mixed Complete dependency closure · PARTIAL/IN_PROGRESS (CURRENT)

부모 `6b903528ea221227e20b39023b1c5d6479a1cd35`. IMPL-108j: 기존 Complete SCC/ordinary 방문을 상호 연결하여 SCC→ordinary→외부 SCC 및 외부 SCC→ordinary 혼합 폐쇄를 지원한다. 타입별 active/done 장부와 공용 잔여 bytes/steps, root extent 단일 차감, 누락/과잉 검사를 유지한다. 명시적 ordinary SCC-reference 인코딩 후보 추가; 기존 단독 API의 보수적 경계 보존. 정상 혼합·정확 한도·누락 fixture 작성·미실행. Complete root 수신과 재구성 dependency hash 범위이며 raw dependency bytes, strict FQN/SCC semantic, Minimal pair, ordinary root 수신, annotation/extent/transport는 OPEN. DCR-186 독립 리뷰 대기. WP13/WP14 OPEN; compile/test/CI 미실행. 사용자 지정 후속 순서 108k → 108i 재감사 → 110i → 110j → 113i → 113j → 113k → 113l → 108m.

## 2026-12-14 — IMPL-108i Complete SCC-only dependency DAG · PARTIAL/IN_PROGRESS (CURRENT)

부모 `ff2b9e11b4aae8cb7044a92d247150f20f80d33f`. Complete SCC-only 외부 DAG의 정규 root 수신, 각 도달 외부 group의 zero-local-hash, member index/length, exact catalog, active/done 방문 및 공용 bytes/steps 한도를 기존 codec에 연결했다. 외부 DTO의 원본 수신 bytes, 실제 SCC/FQN 의미 검증, Complete/Minimal pair 및 ordinary 혼합 그래프는 증명하지 않는다. 기존 closed/ordinary 경로 유지. 두 SCC 정상/누락/과잉/hash 변경/byte limit 및 기존 경로 거부 fixture 작성·미실행. DCR-185 독립 리뷰 대기. 다음: mixed ordinary/SCC DAG, strict native/import 및 Minimal pair 증거. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행. 계정 사용량 직접 조회 불가.

## 2026-12-14 — IMPL-108f single SCC external ordinary closure and paired projection · PARTIAL/IN_PROGRESS (CURRENT)

부모 `b14075643c8c10ac9b4a4b76ae57f48336995ab9`. 단일 Complete SCC가 참조하는 외부 ordinary DAG의 정확한 도달 폐쇄 및 hash, zero-local-hash 정규 그룹 검증을 기존 codec으로 확장한다. Minimal exact ordinary closure 및 strict importer, 각 ordinary pair projection과 SCC pair projection을 결합하고 누락/과잉 의존성 및 다른 SCC 그룹 참조를 거부한다. 외부 SCC 간 DAG 및 SCC를 참조하는 ordinary root, annotation 도메인 차이, 1.3 extent/transport 미완료. 소스 fixture 추가, compile/test/CI 미실행. 다음 108/110/113 잔여: multi-SCC dependency graph; annotation/semantic enum evidence; extended union/full QoS/KeyHolder/KeyErased/recursive equivalence.

## 2026-12-14 — IMPL-113h conservative wire QoS and endpoint representation integration · PARTIAL/IN_PROGRESS (CURRENT)

부모 `f13c2dab7a354c81d6376a3c6f5e7411e655c4fd`. WireAssignability와 TypeConsistency 정책, native endpoint 선택 RepresentationId 및 remote schema advisory를 연결한다. 기본 AllowCoercion과 root/leaf sequence strict bound를 지원하고 일반 name-erasure, prevent_type_widening, strict MINIMAL equivalence, 복합 bound 및 KeyHolder/KeyErased는 Indeterminate로 보류한다. remote advisory는 endpoint commit authority가 아니다. 소스 fixture 추가, compile/test/CI 미실행. 다음 IMPL-108f external SCC closure 및 미완료 110/113 증거 범위.

## 2026-12-14 — IMPL-108h ordinary advertisement to verified lookup closure · PARTIAL/IN_PROGRESS (CURRENT)

부모 `baf5e6326e80d63df38d32cacff696ec588744bf`. 부분/미공개 TypeInformation과 후보 Complete→Minimal 매핑으로 두 도메인의 저장 객체를 조회하고 정규 본문/hash, 실제 closure, projection 및 광고 일치 검사 후 ordinary evidence와 remote schema로 연결한다. Minimal wire-only decode는 등록 증거가 아니다. 누락된 후보와 저장 객체, budget/deadline 실패에서 발행 금지. 외부 discovery transport 및 SCC/annotation closure는 OPEN. 소스 fixture 추가, compile/test/CI 미실행. 다음 IMPL-113h QoS/KeyHolder 및 IMPL-108f 외부 SCC closure.

## 2026-12-14 — IMPL-108g TypeInformation endian and extension decoding · PARTIAL/IN_PROGRESS (CURRENT)

부모 `c40c4ec5fc3acde908ede819e60f7b65fb1b1d74`. TypeInformationWire XCDR2 LE/BE를 명시 선택하게 하고 고정 Core의 scalar endian/EMHEADER/DHEADER/read limit를 재사용한다. 기존 canonical TypeObject/EquivalenceHash codec은 LE 기본 유지. unknown MUTABLE member는 non-MU일 때만 checked boundary skip, duplicate known 및 unknown MU 거부. APPENDABLE entry/domain trailing extension만 허용하며 sequence와 known fields는 검증한다. BE, wrong endian, unknown non-MU/MU fixture 작성·미실행. DCR-181 독립 리뷰 대기. transport encapsulation/absent domain/evolution 전체 검증 및 SCC extent OPEN. 다음 108h ordinary lookup admission/113h 정책/108f SCC closure. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-110h remote bitset logical wire metadata · PARTIAL/IN_PROGRESS (CURRENT)

부모 `8bf78a4c8009647f32955db562493c3695f139a5`. 검증된 ordinary Complete Bitset의 Annex B field position/width/holder/name을 기존 BitfieldSpec 및 WireSchema에 보존한다. total extent, trailing reserved bits, source inheritance, sample CDR layout은 추정하지 않는다. NativeSchema 기존 지원 계약 및 bitset comparison Indeterminate 유지. paired lookup 및 unknown extent fixture 작성·미실행. annotation definition/application은 data schema와 별도 metadata evidence/closure 의미 검증이 필요하므로 미완. DCR-180 독립 리뷰 대기. 다음 108g TypeInformation endian/extension, 108h advertisement lookup integration, 113h policy, 108f SCC external closure. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-113g representation-aware finite nested strong assignment · PARTIAL/IN_PROGRESS (CURRENT)

부모 `3c2ab4ec41dce076e7c47e62b12ba6d71b4db37c`. DDS-XTypes 1.3 §7.2.4.2/3에 따라 WireAssignability에 선택적 RepresentationId를 연결한다. keyless nested MUTABLE은 XCDR1/2, APPENDABLE은 명시 XCDR2일 때 기존 구조체 비교로 강한 호환성을 확인한다. FINAL nested, 미선택 APPENDABLE, nested key aggregate, union strong, recursive active pair는 Indeterminate 유지. depth를 실제 재귀에 전달하며 aggregate/collection active-pair 중복과 budget 제한을 공유한다. native/remote 비교에 encoding 전달, nested fixture 작성·미실행. DCR-179 독립 리뷰 대기. 다음 113h QoS/KeyHolder/KeyErased, 108f/g/h, 110h 및 잔여. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-110g remote enum discriminator and extensible union projection · PARTIAL/IN_PROGRESS (CURRENT)

부모 `bddcdba4c48f8671c795760aabef30bbcdc1f656`. ordinary Complete union의 FINAL/APPENDABLE/MUTABLE wire flags를 보존하고 기존 enum literal projection을 discriminator membership 검증에 연결한다. signed label, default branch reachability, 실제 enum value만 수용하며 implicit default/enum extensibility를 추정하지 않는다. APPENDABLE/MUTABLE/enum 비교는 기존 Indeterminate 유지. paired enum dependency lookup, valid label/invalid domain fixture 작성·미실행. DCR-178 독립 리뷰 대기. 다음 113g strong nested comparison/108f dependency closure/110h bitset annotation 및 나머지. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-108e closed Complete SCC canonical hash and paired identity · PARTIAL/IN_PROGRESS (CURRENT)

부모 `9116143ff49fe990346cbabe2fb2587660d04652`. DDS-XTypes 1.3 §7.3.4.9.2의 closed SCC TypeObjectSeq에 기존 Complete/Minimal XCDR2 writer를 재사용한다. group index 0, 내부 resolved member id/length, 외부 hash 거부, zero-local-hash canonical encoding, 실제 resolved bytes exact decode/reencode, Complete EquivalenceHash 검증을 추가했다. ClosedSccPairEvidence가 기존 MinimalXcdr2::verify_closed_component_projection의 strict graph/FQN order/Minimal hash/projection을 연결하며 광고 extent는 미검증으로 보존한다. 기존 owner/sequence SCC witness의 실제 digest, 변조, zero-hash receive 거부 fixture 작성·미실행. DCR-177 독립 리뷰 대기. 외부 SCC/ordinary dependency closure, SCC TypeInformation 송신 extent/transport, 110g/h, 113g/h, 108f/g/h OPEN. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-113f MUTABLE structure ID-based leaf assignability · PARTIAL/IN_PROGRESS (CURRENT)

부모 `2e5186ac43df02f8c7d4c0d0acf127f4ffe2fad4`. DDS-XTypes 1.3 Table 19의 MUTABLE 비교를 113e 공통 helper에서 index 검사를 제외해 연결했다. ID/name 관계, 최소 공통 멤버, 양쪽 key/nonoptional MU 존재, primitive/string 및 writer string key bound 유지. 재배치/추가/삭제, disjoint, ID-name collision, 필수 MU와 budget failure fixture 및 native/remote APPENDABLE/MUTABLE 비교 fixture 작성·미실행. 복합·optional 차이·external·범용 QoS 및 재귀는 Indeterminate/OPEN. DCR-176 독립 리뷰 대기. 다음 110g enum discriminator, 108e Complete SCC pair 및 113g/h. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-113e APPENDABLE structure leaf assignability · PARTIAL/IN_PROGRESS (CURRENT)

부모 `32a4e6209753f82a414bf099cc46d820a59318da`. DDS-XTypes 1.3 §7.2.4.3/Table 19의 APPENDABLE 공통 index/ID/optional, ID/name 일관성, 공통 멤버 존재, 양방향 key/nonoptional MU 존재를 확인한다. 공유 helper에서 검증된 primitive/string 멤버만 양의 강한 호환성으로 판정, writer string key bound를 별도 검증한다. 복합 KeyErased/KeyHolder, external/optional MU 등은 Indeterminate. native source fixture 양방향 tail extension, reorder/name/required MU 거부 작성·미실행. DCR-175 독립 리뷰 대기. 다음 113f MUTABLE ID matching; 이후 110g/108e 및 남은 범위. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-110f ordinary extensible remote structure projection · PARTIAL/IN_PROGRESS (CURRENT)

부모 `74e99cbc2b18d6da932cb2b42431c640f9c75942`. ordinary remote structure의 Annex B FINAL/APPENDABLE/MUTABLE flags와 비키 MU를 기존 WireSchema에 보존한다. 110e의 base-first, 동일 extensibility 및 ID/name 검증을 공유한다. 양의 assignability는 아직 별도 정책을 요구한다. paired APPENDABLE/MUTABLE non-key MU fixture 작성·미실행. DCR-174 독립 리뷰 대기. 다음 IMPL-113e/f Table 19 structure comparison, 110g enum discriminator 및 나머지 108/110/113 OPEN. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-110e verified base-first remote FINAL structure · PARTIAL/IN_PROGRESS (CURRENT)

부모 `675c3343a784d37be199aada1a09a3866f7a8eaf`. DDS-XTypes 1.3 Table 19의 base member expansion과 기존 TypeArena 상속 검증 계약을 따라 ordinary remote FINAL 구조체의 base hash/alias를 해소한다. 동일 extensibility, base-first 멤버 복사, 상속 ID/name 충돌 및 derived key 거부를 반영했다. 기존 graph/TypeInformation/lookup 재사용, 별도 native import 없음. paired base/derived lookup 및 collision fixture 작성·미실행. DCR-173 독립 리뷰 대기. 다음 110f APPENDABLE/MUTABLE projection. 복합 key, annotation, SCC, 범용 compatibility 미완. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-108d-fix post-batch evidence boundary consistency · PARTIAL/IN_PROGRESS (CURRENT)

부모 `84f02709c7411cbd2ec1803f4ee2c23669ac1c08`. 요청 7개 및 선행 110b 후 정적 소스 교차 검토에서 발견한 3개 경계를 수정했다. 원격 enum/bitmask 허용을 별도 private validation flag로 구분해 기존 NativeSchema Unsupported 계약을 유지한다. FINAL 구조체 native/remote MU를 보존하고 차이는 Indeterminate로 둔다. TypeInformation 광고 대조에서 moved-from/불완전 proof 목록은 Precondition으로 거부한다. MU 차이 fixture 작성·미실행. DCR-172 독립 검토 대기. 후속: IMPL-108/110/113 재감사 및 SCC Complete pair/extent, remote inheritance/APPENDABLE/MUTABLE/enum/bitset/annotation, general assignability, endian/unknown member, transport와 나머지 WP13 요구. 계정 사용량 직접 조회 불가. WP13/WP14 OPEN; configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-108d unknown and partial TypeInformation advertisements · PARTIAL/IN_PROGRESS (CURRENT)

부모 `ffac0c1f658a693db3534fc4381afa43f2abdd2c`. DDS-XTypes 1.3 §7.6.3.2.1의 -1 미공개 total 및 known total 이하의 부분 dependency 목록을 TypeInformationWire에서 송수신한다. 송신은 verified ordinary proof의 prefix 및 실제 count 또는 -1만 사용. 광고 DTO는 known_total/advertises_all로 불확실성 보존. check_ordinary_advertisement가 별도 proof의 root/hash/extent/known count/모든 제공 dependency와 비교하고 중복 및 budget 오류를 거부한다. Ok는 일관성일 뿐 신규 closure proof/등록 권한이 아니다. partial/unknown/full/invalid count/extent fixtures 작성·미실행. DCR-171 독립 검토 대기. 요청된 110c/110d/113c/113d/108b/108c/108d 및 선행 110b 각각 소스 후보 반영. 후속: IMPL-108/110/113 재감사, SCC Complete pair와 1.3 extent, remote inheritance/APPENDABLE/MUTABLE/enum/bitset/annotation, general assignability, endian/unknown mutable member, actual transport 및 WP13 잔여. Codex quota 직접 조회 불가. WP13/WP14 OPEN; configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 — IMPL-108c SCC group advertisement and scoped identity proof · PARTIAL/IN_PROGRESS (CURRENT)

부모 `1629a695e11b4d4c57d396d83f9ea62b00f8f82a`. OMG DDS-XTypes 1.3 §7.3.4.9.3 및 §7.6.3.2.1에 따라 TypeInformationWire 수신에서 SCCIdentifier index=0만 수용한다. 기존 일반 member codec의 1-based 검사를 보존하고 group 전용 read_component_identifier 경계를 추가했다. ordinary/group duplicate key 분리. MinimalSccIdentityEvidence는 기존 strict SCC hash/closure 검증을 재사용해 제공 순서의 group identity만 확인하며 advertised size는 별도 미검증 값이다. OMG DDSXTY14-87은 1.3 SCC serialized size 명시 부족 및 1.4 정정을 확인하므로 1.4 규칙을 자동 채택하지 않는다. group wire/기존 128-byte resolved component/individual 및 wrong length 거부 fixture 작성·미실행. Complete SCC paired identity, FQN canonical order, SCC extent/송신 및 group registry는 OPEN. DCR-170 독립 검토 대기. 다음 IMPL-108d unknown/partial dependency count 및 proof reconciliation. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-108b TypeInformation XCDR2 LE ordinary wire codec · PARTIAL/IN_PROGRESS (CURRENT)

부모 `d11eef64886b8d7944414ad99a982962fa9e5884`. OMG DDS-XTypes 1.3 §7.6.3.2.1/Annex B (formal/2020-02-04 및 https://www.omg.org/spec/DDS-XTypes/20190301/dds-xtypes_typeobject.idl) 확인. 기존 MinimalXcdr2Wire와 고정 Core DHEADER/EMHEADER 경계에서 TypeInformation MUTABLE 0x1001/0x1002, APPENDABLE domain/entry와 sequence DHEADER를 구현했다. verified ordinary full count의 encode, 독립 비검증 Advertisement decode, ID/domain/extent/duplicate/length 제한을 적용. leaf 92-byte 예상 framing/왕복/오류 fixture 작성·미실행. SCC, unknown/partial count, 다른 endian/unknown member evolution 및 독립 golden/vendor 검증은 OPEN. DCR-169 독립 검토 대기. 다음 IMPL-108c SCCIdentifier index=0 광고 형태와 검증된 component identity, 1.3 size 해석 보류. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-113d FINAL union exact case correspondence · PARTIAL/IN_PROGRESS (CURRENT)

부모 `71094babc638a695952eaf0718c6531c62a1bae0`. WireAssignability의 FINAL union을 동일 member ID와 전체 normalized label set으로 대응시켜 동일 case의 선언 순서 차이를 허용한다. 모든 선형 검색에 누적 budget을 차감하고 서로 다른 default partition·case mapping은 Indeterminate. 기존 remote/native 비교에서 두 branch 순서 교체와 label 변경 fixture 추가·미실행. 범용 nested strong assignability, enum discriminator, extensible union, key/QoS policy와 데이터 변환은 미완. DCR-168 독립 검토 대기. 다음 IMPL-108b Annex B TypeInformation XCDR2 codec. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-113c directional native/remote FINAL structure comparison · PARTIAL/IN_PROGRESS (CURRENT)

부모 `2223fef7633cec5b3b028dbd9ba964fa8b3c3d43`. OrdinaryRemoteSchema에 compare_native_reader/writer를 추가해 기존 NativeSchema/ValueLayout과 WireAssignability를 reader←writer 방향 그대로 연결했다. FINAL structure의 서로 다른 key 선정은 양의 증거에서 제외한다. 기존 paired remote structure fixture에서 두 방향·다른 primitive·실패 출력 보존 작성·미실행. QoS/endpoint commit과 일반 상속/재귀/APPENDABLE/MUTABLE/키 투영은 미완. DCR-167 독립 검토 대기. 다음 IMPL-113d union label correspondence. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-110d remote enum and bitmask wire evidence · PARTIAL/IN_PROGRESS (CURRENT)

부모 `2ba94cfdf560d81a370845c4e14dc8a406f64c06`. WireSchema의 기존 graph에 bit_bound 및 정규 enum literal/bitmask position·name·flags를 추가하고, 검증된 Complete DTO의 직접 projection을 연결했다. 선언 순서/implicit default/extensibility를 추정하지 않으며 기존 comparator는 enum/bitmask를 Indeterminate로 유지한다. annotation/Bitset/enum discriminator/Native enum schema 및 동등성 판정은 미완. paired enum/bitmask lookup과 Indeterminate fixture 작성·미실행. DCR-166 독립 검토 대기. 다음 IMPL-113c Native/Remote FINAL structure assignment. WP13/WP14 OPEN, configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-110c remote FINAL union projection · PARTIAL/IN_PROGRESS (CURRENT)

부모 `dc40e60c12c72d400f747518629b677c48947a6c`. 검증된 ordinary Complete FINAL union을 기존 WireSchema에 직접 투영한다. primitive discriminator (alias 해소 포함), discriminator key, case ID/name/flags, Annex B signed long label의 기존 DiscriminatorDomain 정규화 및 전체 명시 case count로 default 도달성을 보존한다. enum discriminator, annotation, APPENDABLE/MUTABLE 및 범용 default/Minimal projection 정책은 미완. 실제 기존 signed union paired lookup fixture 추가·미실행. DCR-165 독립 검토 대기. 다음 IMPL-110d enum/bitmask wire-only evidence. WP13/WP14 OPEN, configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-110b non-inherited FINAL remote structure · PARTIAL/IN_PROGRESS (CURRENT)

부모 `6c94975d9f09011537db466ca133e776665e1987`. 선행 IMPL-110b를 보완한다. 기존 ordinary remote evidence의 검증된 FINAL 비상속 구조체만 기존 WireSchema private aggregate 검증 경계에 직접 연결한다. 선언 순서/ID/name/optional/external/TryConstruct 및 단순 key를 유지하고, 비키 MU/복합 key/상속/annotation/다른 extensibility는 Unsupported. native import를 만들지 않는다. 실제 paired root/store/structure fixture 작성·미실행. DCR-164 독립 검토 대기. 다음 IMPL-110c primitive discriminator FINAL union. WP13/WP14 OPEN, configure/build/compile/test/CI 미실행.

## 2026-12-14 — IMPL-110a ordinary remote WireSchema from paired lookup evidence · PARTIAL/IN_PROGRESS (CURRENT)

부모 `7d626f8532313e8fe812f2125786710fc48e16fb`. TypeDiscoveryXcdr2.hpp의 내부 OrdinaryRemoteSchema::resolve에서 검증된 OrdinaryTypeInformation의 Complete root 및 전체 의존 ID/extent를 기존 TypeLookupStore의 한 조회 시점에서 확보한다. 실제 저장 본문으로 DTO를 decode하고 기존 ordinary canonical/hash closure 검증을 재사용한 뒤 alias/primitive/text/array/sequence/map의 wire 필드를 기존 WireSchema::validate_graph로 직접 투영한다. hash 노드 재사용, bound·dimension·element/key flags 보존, 기존 map key 범위, 누적 작업량·시한 재확인·실패 출력 보존. Native TypeArena import/등록 권한으로 대체하지 않는다. paired non-leaf sequence/alias, 누락 의존성, budget/시한 실패 및 기존 WireAssignability 연결 fixture 작성·미실행. DCR-163 독립 리뷰 대기. SCC, aggregate, annotation, unknown count, Minimal-only evidence, 원격 transport/endpoint 권한 및 실제 peak/검증 미완. 다음 IMPL-110b: Complete FINAL structure projection의 상속·member flags·이름·key 근거를 검토하고 IMPL-113과 연결. IMPL-108의 표준 TypeInformation wire/SCC도 OPEN. 계정 사용량 직접 조회 불가; 작은 배치 체크포인트. configure/build/compile/test/vendor/perf/fuzz/CI 미실행. 현재 원격 HEAD는 활성 브랜치에서 조회한다. WP13/WP14 OPEN. 다음 재개 IMPL-110b.

## 2026-12-14 — IMPL-108a ordinary non-leaf TypeInformation paired closure · PARTIAL/IN_PROGRESS (CURRENT)

부모 `57a0c237082c16398a98667c448859cb5f1da9a7`. 기존 OrdinaryTypeInformation::describe leaf 경로를 보존하고 describe_closure를 추가했다. Complete/Minimal canonical root 및 ordinary reachable dependencies를 기존 wire 검증기로 재검증하고, 공급된 CompleteToMinimalIds의 모든 도달 mapping을 RequireAgreement projection과 Minimal 정규 본문 exact 비교로 확인한다. 각 domain의 root 크기·known distinct dependency total·dependency serialized body extent를 성공 이후 발행하며 하위 허용량은 OperationBudget에 선차감한다. 지원 non-leaf paired sequence/alias, 매핑 누락 및 예산 실패 fixture 작성·미실행. DCR-162 독립 검토 대기. SCC, unknown/missing total, annotation closure 차이, 표준 TypeInformation wire, IMPL-110 remote schema 및 실제 allocation peak는 미완. 다음: 검증된 ordinary Complete closure의 원격 WireSchema projection을 기존 WireSchema에 연결하되 native import로 원본 증거를 대체하지 않는다. 계정/Codex 잔여량 직접 조회 불가; 작은 배치 저장 후 중단. configure/build/compile/test/vendor/perf/fuzz/CI 미실행. 현재 원격 HEAD는 활성 브랜치에서 조회한다. WP13/WP14 OPEN. 다음 재개 IMPL-110a.

## 2026-12-13 — IMPL-170 WP13 정적 감사와 재개 인계 · PARTIAL/IN_PROGRESS (CURRENT)

마지막 소스 변경은 IMPL-169 `10392eb2d532e3c48c244025cb76aa119cbca27e` (tree `3c2d8866a3046ea5228eef78d31a05b1973b69de`). 이 인계 커밋의 정확한 SHA는 활성 브랜치 `xtypes-redesign-r2-1-impl-wire`의 원격 HEAD에서 확인한다. 번호 084–170 **87/87 도달**, 이번 세션 소스 배치 124–169 **46건** 및 이 감사 인계. 통합 기능률은 미산정이며 WP13의 소스 완성 gate와 WP14는 열려 있다.

부모 실측 5시간 21%, 주간 31%에서 15% 기준 전 보존으로 전환했다. 하위 작업에서 계정 수치 직접 조회 불가. 원격에 저장한 소스 외 별도의 로컬 작업 트리/미커밋 또는 미푸시 소스 없음. 이번 세션 configure/build/compile/CTest/vendor/perf/fuzz/렌더 및 CI 실행 없음. 고정 Core `f9363e7a68124da5746da2ca1a2cc6383116c353`과 다른 브랜치에 쓰지 않았다.

새 창은 [WP13 감사 및 재개 순서](design/r2_3/IMPLEMENTATION_AUDIT_WP13.ko.md)와 [구현 진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md)를 읽은 뒤 IMPL-108·110의 검증된 ordinary 비단말 TypeInformation/remote schema 연계를 우선 이어간다. Bitset sample wire(IMPL-091)는 표준 근거가 확보될 때까지 보류하고 독립 항목을 진행한다. 전체 구현 및 WP13이 닫히기 전 검증 단계는 시작하지 않는다.

## 2026-12-13 — IMPL-169 11 관리 그룹 독립 구성 · PARTIAL/IN_PROGRESS

부모 `a323c9a855c7eae2434dda3548222ff67f60eb79`. WP01–WP11 이름으로 기존 CMake 시험/헤더 모듈을 선택하고 이전 모듈 직접 선택을 보존. 새 TypeSupport/Discovery 헤더 소유와 직접 의존성 명시. 정적 TypeSupport의 existing C09 generated allowlist에 DAT 없는 독립 translation unit을 연결. 변경 경로 `CMakeLists.txt`, `cmake/XTypesModules.cmake`, `cmake/XTypesVerificationGroups.cmake`, `adapters/dds_cdr/CMakeLists.txt`. DCR-161 독립 검토 대기. 번호 86/87. 소스 구성만. CMake/configure/컴파일/독립 소비자 어느 것도 미실행. WP12 전체 shared ABI·platform 증명은 미완료. 전체 기능률 미산정. 다음 IMPL-170 WP01–WP12 전체 소스 정적 감사 및 다음 미완료 우선순위.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-168 단일 제품 링크 검증 후보 · PARTIAL/IN_PROGRESS

부모 `91e60ee9b8554d7e2ce1dac6e8e9f17f2d7afc5e`. 새 opt-in `XTYPES_BUILD_SINGLE_PRODUCT_ARCHIVE`가 기존 `xtypes_wire_core`의 고정 Core OBJECT를 한 번 사용하고 선택 XML 소스를 같은 `dds_xtypes` archive에 포함. 기존 preview/XML 설치는 legacy 구성에 유지. 소스와 target 분기를 정적 확인. 변경 경로 `CMakeLists.txt`, `adapters/dds_cdr/CMakeLists.txt`. DCR-160 독립 검토 대기. 번호 85/87. CMake 실행 없음. 단일 아카이브 source consumer 후보이며 공유 DLL/SO export와 기존 설치 소비자, 링크 맵, Windows/Linux 별 검증 및 제품 설치는 열려 있음. 전체 기능률 미산정. 다음 IMPL-169 11 관리 그룹의 소스 독립 검증 구성 및 기존 타깃 연결.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-167 DynamicData·공통 TypeSupport 실제 root 연결 · PARTIAL/IN_PROGRESS

부모 `b7b7f738e697385bcc24768c7c4f75184ed21d67`. 별도 preview adapter에서 Traditional/Modern이 기존 `DynamicTypeSupport::bind`의 동일 immutable layout와 root를 사용해 공통 핸들을 구성. 실패 출력 유지, loan을 root로 올리지 않고 root 수명 pin. facade 해제 및 Modern live alias 관찰 fixture 작성(미실행). 변경 경로 `adapters/dds_cdr/DynamicExecutionTypeSupport.hpp`, `include/dds/xtypes/detail/BindingDataReference.hpp`, `adapters/dds_cdr/PsmDynamicCodec.hpp`, `adapters/dds_cdr/psm_dynamic_codec_test.cpp`. DCR-159 독립 검토 대기. 번호 84/87. 공개 ABI 없이 build 전용 지원 좁은 경로. 모든 DAT 변형/작업·동시 소유 계측·vendor 검증은 미완료. 전체 기능률 미산정. 다음 IMPL-168 한 제품 링크 제공자와 선택형 기존 CMake 경로.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-166 공통 TypeSupport caller span·64KiB 이상 · PARTIAL/IN_PROGRESS

부모 `eb5a2ce44cec0369cd1cb016f13f9bf9ab5a6346`. 공통 `serialize_into`가 사전 크기·기존 codec·최종 복사를 하나의 예산으로 처리. 부족 span·결과/예산 alias와 실패 발행을 차단. 기존 80,004바이트 fixture를 TypeSupport에서 실제 입력·출력까지 통과하도록 작성(미실행). 변경 경로 `include/dds/xtypes/detail/TypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-158 독립 검토 대기. 번호 83/87. 논리 작업량이며 peak allocator 계측·동시 후보·UMAA 규모와 모든 profile 검증은 미완료. 전체 기능률 미산정. 다음 IMPL-167 DynamicData/공통 TypeSupport live storage and profile 연결.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-165 preview·내부 실행 ABI 경계 · PARTIAL/IN_PROGRESS

부모 `c151912715348e4fa6c458408655ca7473d36a4d`. 등록 증거 mint는 내부 discovery adapter로 이동하고 wire evidence는 Core/model 비의존 DTO만 include. Wire build/install manifest에 필요한 DTO·OperationBudget을 명시하며 TypeRegistry/TypeLookupStore/TypeSupport는 공개 preview에서 노출하지 않음. 기존 fixture를 실제 내부 등록 경로로 갱신(미실행). 변경 경로 `include/dds/xtypes/detail/TypeRegistry.hpp`, `include/dds/xtypes/detail/TypeLookupDto.hpp`, `include/dds/xtypes/detail/TypeLookupStore.hpp`, `adapters/dds_cdr/OrdinaryWireEvidence.hpp`, `adapters/dds_cdr/CompleteXcdr2.hpp`, `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `adapters/dds_cdr/CMakeLists.txt`, `adapters/dds_cdr/complete_xcdr2_test.cpp`, `cmake/XTypesModules.cmake`. DCR-157 독립 검토 대기. 번호 82/87. S05-A/B/C의 최종 per-method signature, export, MSVC/runtime·Linux ABI 및 source-less 사용자 검증은 열려 있음. RTI 확장이나 vendor ABI 보증 없음. 전체 기능률 미산정. 다음 IMPL-166 작업량/소유 바이트와 ≥64KiB 공통 제한의 연결.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-164 TypeSupport 표본·binding 수명 · PARTIAL/IN_PROGRESS

부모 `3011b6d54481113c7a2b31d964ffac65f2828cf6`. raw borrow 주소를 weak sample 참조로 교체해 기존 binding identity와 일치할 때만 operation 동안 표본 pin 획득. 삭제·교체 후 dangling 사용 거절 및 기존 deleter→binding 파괴 순서 유지. 삭제후 serialize 출력 보존 fixture 작성(미실행). 변경 경로 `include/dds/xtypes/detail/TypeSupport.hpp`, `adapters/dds_cdr/StaticTypeSupport.hpp`, `adapters/dds_cdr/DynamicExecutionTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-156 독립 검토 대기. 번호 81/87. 동기 대여 계약은 유지. allocator API·Core module pin의 제품 wiring, public persistent handles 및 지원 타입의 동시 수정은 미완료. 전체 기능률 미산정. 다음 IMPL-165 preview/extension/public ABI 설치 경계 감사.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-163 지원 표본 get/set · PARTIAL/IN_PROGRESS

부모 `9e62d02bde7dd4d32082fddf4674d2b1822621f9`. 정적 reviewed scalar의 budget을 적용한 typed get/set 및 동적 기존 NativeData selector get/set 연결. binding과 exact kind 제한·실패 전 원본 유지. 정적 예산 부족과 동적 잘못된 Kind 실패 fixture 작성(미실행). 변경 경로 `adapters/dds_cdr/StaticTypeSupport.hpp`, `adapters/dds_cdr/DynamicExecutionTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-155 독립 검토 대기. 번호 80/87. 공개 ABI, 비스칼라 static trait, 복합/loan 하위 경계는 후속. 전체 기능률 미산정. 다음 IMPL-164 owned/borrowed sample의 allocator·binding pin 및 이동 수명.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-162 TypeSupport CDR 버퍼 to/from · PARTIAL/IN_PROGRESS

부모 `13c22103e7aa69ea33cf93a308205d75db43b916`. 기존 static/dynamic 실행 가상 경계의 owner 확인, 완성 후보 decode 및 성공 후 교체를 공통 to/from으로 연결. 간단한 CDR 범위 검증과 짧은 입력의 기존 소유 표본 보존 fixture 작성(미실행). 변경 경로 `include/dds/xtypes/detail/TypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-154 독립 검토 대기. 번호 79/87. CDR 버퍼 변환만 해당. persistent attachment/zero-copy lease, 공개 표준 API 및 고급 profiles는 미완료. 전체 기능률 미산정. 다음 IMPL-163 정적 typed·동적 selector get/set의 공통 실행 경계.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-161 내장 String 실행 등록 · PARTIAL/IN_PROGRESS

부모 `72f29e73424963b86f183fb54e72192165cf5e44`. 호출자가 주는 실제 physical name과 검증된 ordinary root에서 alias를 예산 내 확인하고 String8에만 기존 DynamicTypeSupport 실행 등록을 연결. 잘못된 종류 보호, 실행 pin 및 토큰 해제 fixture 작성(미실행). 변경 경로 `adapters/dds_cdr/BuiltinExecutionTypeSupport.hpp`, `adapters/dds_cdr/complete_xcdr2_test.cpp`. DCR-153 독립 검토 대기. 번호 78/87. string 단건 내부 경계. KeyedString/Bytes/KeyedBytes, 전체 4종 atomic enable·Core 등록, 정확한 public 이름/ABI와 key 정책 미완료. 전체 기능률 미산정. 다음 IMPL-162 TypeSupport to/from CDR buffer 및 범위·원자성.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-160 TypeSupport 검증 등록과 실행 pin · PARTIAL/IN_PROGRESS

부모 `3f0ae1cb8a79a8ab8cd98f62c79a0af1020c03cf`. ordinary Complete 의미 import와 동일 native snapshot에 prebind한 final DynamicExecutionTypeSupport만 registry의 private 실행 경로에 등록. metadata-only 충돌과 token 세대/수명 분리, 등록 해제 후 독립 execution pin fixture 작성(미실행). 변경 경로 `include/dds/xtypes/detail/TypeRegistry.hpp`, `adapters/dds_cdr/DynamicExecutionTypeSupport.hpp`, `adapters/dds_cdr/complete_xcdr2_test.cpp`. DCR-152 독립 검토 대기. 번호 77/87. paired MINIMAL/COMPLETE closure pin, static trait correspondence, batch 등록·실제 Core/endpoint 수명과 규격 공개 정책은 미완료. 전체 기능률 미산정. 다음 IMPL-161 built-in 타입의 실제 등록/해제 경로와 동일 proof.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-159 TypeSupport 방향 변환 · PARTIAL/IN_PROGRESS

부모 `1bf41277014a7247466b08da61dcd62dbf1cff28`. 동적 타입 지원 사이의 표본 source/target binding을 각각 확인하고 두 기존 ValueLayout으로 `NativeConversionPlan`을 만들어 기존 staged atomic executor 사용. 다른 owner 거부와 성공한 Boolean 복사 fixture 작성(미실행). 변경 경로 `adapters/dds_cdr/DynamicExecutionTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-151 독립 검토 대기. 번호 76/87. 기존 지원 leaf/일부 구조체/TryConstruct 범위. static↔dynamic 변환, 범용 collections/union 및 unsafe self conversion은 미구현. 전체 기능률 미산정. 다음 IMPL-160 registry의 실행 및 ordinary native binding provenance.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-158 Dynamic TypeSupport 실행 연결 · PARTIAL/IN_PROGRESS

부모 `f55a9074c09d744c302505cc1fb190d73a2cabed`. 기존 DynamicTypeSupport의 단일 ValueLayout/codec과 독립 TX/RX profile을 공통 TypeSupport 소유 표본에 연결. framed/bare 명시 경계를 유지. 기존 Boolean native codec fixture에서 가상 실행 경로와 동일 body 확인 코드를 추가(미실행). 변경 경로 `adapters/dds_cdr/DynamicExecutionTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-150 독립 검토 대기. 번호 75/87. 현재 DynamicCodec admission 범위만 해당. registry 실행 pin, conversion, key·print, 표준 TypeSupport 공개 ABI는 후속. 전체 기능률 미산정. 다음 IMPL-159 기존 `NativeConversionPlan`의 TypeSupport 표본 간 원자 변환.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-157 Static TypeSupport 지원 스칼라 · PARTIAL/IN_PROGRESS

부모 `7a453029a826c07b93c118a29e1d616d61daa749`. 검토된 fixed-width/Boolean 정적 codec에 공통 owning sample, profile 검증, 실제 size/encode/decode를 연결. 동일 이름의 별도 binding이 표본을 읽거나 해제할 수 없음을 기존 codec fixture에 추가(미실행). 변경 경로 `include/dds/xtypes/detail/TypeSupport.hpp`, `adapters/dds_cdr/StaticTypeSupport.hpp`, `adapters/dds_cdr/native_dynamic_codec_test.cpp`. DCR-149 독립 검토 대기. 번호 74/87. scalar bare profile만 지원. static string/collection/aggregate, KeyHash/print 통합 및 등록은 후속. 전체 기능률 미산정. 다음 IMPL-158 기존 DynamicTypeSupport의 공통 facade와 ValueLayout/DynamicCodec 재사용.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-156 TypeSupport 소유/borrow 공통 계약 · PARTIAL/IN_PROGRESS

부모 `221281ee85844f7fd627d7b847d20db0cc07c57d`. 내부 TypeSupport가 타입별 binding identity와 deleter가 달린 OwnedSample의 생성·소유권 검증·동기 borrow·해제 계약을 제공. 기존 상세 설계의 표본→binding pin 정리 순서 구현. IMPL-155의 native import 뒤 deadline 재확인 보완. 실행 fixture는 concrete static/dynamic 연동 번호에서 사용. 변경 경로 `include/dds/xtypes/detail/TypeSupport.hpp`, `include/dds/xtypes/detail/TypeLookupStore.hpp`, `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`. DCR-148 독립 검토 대기. 번호 73/87. 공통 codec/profile/key/print operation inventory, static/dynamic 진입점과 allocator accounting은 다음 배치. 공개 DDS PSM ABI 제외. 전체 기능률 미산정. 다음 IMPL-157 `StaticScalarCodec`의 실제 typed TypeSupport 연결.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-155 Discovery ordinary 연결 · PARTIAL/IN_PROGRESS

부모 `3a7fb4043ba58cef74444b75b6eb85082d741987`. 시한이 남은 검증 TypeLookupStore 응답에서 Complete root를 조회해 기존 Core canonical decode/native import로 TypeRef를 제공. 하위 검증 예산 예약 및 출력 원자성, 실제 기존 alias body에서 snapshot 복구와 예산 실패 보존 fixture 작성(미실행). 변경 경로 `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `adapters/dds_cdr/complete_xcdr2_test.cpp`. DCR-147 독립 검토 대기. 번호 72/87. Core participant/transport, paired/SCC, registry 배치/pin, 원격 요청 correlation, 최종 endpoint commit 및 notify는 WP10 잔여. 지원 ordinary proof만 연결. 전체 기능률 미산정. 다음 IMPL-156 TypeSupport 공통 계약과 기존 ValueLayout/Serialization IR/키 경로.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-154 endpoint 타입·표현 advisory · PARTIAL/IN_PROGRESS

부모 `10191bd9d22618c2c113b1f3948c10ba437b4a3c`. reader 표현과 writer offer를 확인한 뒤 검증된 타입 판정을 연결. 명시 TypeObject 부재의 정확 이름과 force_validation, 광고 후 미도착, 잘못된 증거, 미지원 profile을 구분. 공개 DDS 통합 전 내부 fixture 작성(미실행). 변경 경로 `include/dds/xtypes/detail/EndpointMatch.hpp`, `adapters/dds_cdr/complete_xcdr2_test.cpp`. DCR-146 독립 검토 대기. 번호 71/87. Core endpoint revision/deadline commit, TypeInformation의 존재 단위, 실제 transport 및 제품 상태 통지 모두 미구현. 전체 기능률 미산정. 다음 IMPL-155 TypeLookupStore→검증 증거→등록 이름→endpoint 입력의 좁은 통합.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-153 DataRepresentation QoS 교집합 · PARTIAL/IN_PROGRESS

부모 `ef61314235e9144b074609919d4c04527af4cc54`. Writer offer, reader 허용 목록, 양쪽 타입 제약 및 실제 codec 허용 mask를 분리해 선택. 표준 ID와 encapsulation을 분리하고 지원되지 않은 표현을 incompatibility와 구분. fixture 작성 및 IMPL-152의 `create_string_type` 반환형(TypeRef) 사용을 정적 수정(모두 미실행). 변경 경로 `include/dds/xtypes/detail/Representation.hpp`, `adapters/dds_cdr/complete_xcdr2_test.cpp`. DCR-145 독립 검토 대기. 번호 70/87. 정책의 default/vendor 옵션·논리 ID→encapsulation admission 및 제품 endpoint QoS 공개 코드는 미구현. 전체 기능률 미산정. 다음 IMPL-154 TypeConsistency 및 representation 결과를 endpoint advisory에 연결.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-152 TypeConsistency 정책 연결 · PARTIAL/IN_PROGRESS

부모 `d70e5d5586df281cf2d2f990dde18f93c9d34bb7`. 동일 native snapshot·primitive·같은 폭 문자열의 TypeConsistency 결과를 별도 출력으로 정의. 문자열 bound는 기존 `NativeSchema`와 독립 read←write `WireAssignability` 경로를 재사용, coercion 비허용과 증거 부재를 구별. 양방향 bound fixture 작성(미실행). 변경 경로 `include/dds/xtypes/detail/TypeConsistency.hpp`, `adapters/dds_cdr/complete_xcdr2_test.cpp`. DCR-144 독립 검토 대기. 번호 69/87. 재귀 sequence/member 이름·widening, 복합 도메인 equivalence 및 TypeSupport 변환은 미완료. force_validation은 endpoint 정책에서 적용. 전체 기능률 미산정. 다음 IMPL-153 `Representation.hpp`의 offered/accepted QoS와 구현 허용 범위.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-151 TypeLookup 신뢰 시계와 만료 · PARTIAL/IN_PROGRESS

부모 `cabefea21c998c8ca84909fbc103c88dc3fcfa17`. 저장소가 소유한 monotonic tick·incarnation과 overflow 방어를 가진 불투명 deadline 도입. 동기 `get_types_before`가 전후 실제 tick으로 확인하고 정확한 deadline 도달 시 후보를 폐기. 만료 및 역행 시계 출력 보존 fixture 작성(미실행). 변경 경로 `include/dds/xtypes/detail/TypeLookupStore.hpp`, `adapters/dds_cdr/complete_xcdr2_test.cpp`. DCR-143 독립 검토 대기. 번호 68/87. 동기 조회 후보만 적용. RPC correlation·pending assembly·peer별 세션·동시 최종 store publish·시간 초과 표준 매핑은 후속. 전체 기능률 미산정. 다음 IMPL-152 TypeConsistency와 기존 Assignability/ConversionPlan 연결.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-150 ordinary TypeLookup 저장·응답 · PARTIAL/IN_PROGRESS

부모 `1a1280b7f4acf6f9f4866cbff8ee534a2bd3efdb`. 고정 Core canonical evidence에서만 생성되는 root body proof를 받아 Complete/Minimal 키를 분리해 저장하는 `TypeLookupStore` 도입. 최대 레코드·논리 본문 바이트·요청 항목 및 기존 OperationBudget을 사용. 같은 proof 재등록, 다른 도메인 누락과 원자 응답 fixture 작성(미실행). 변경 경로 `include/dds/xtypes/detail/TypeLookupStore.hpp`, `adapters/dds_cdr/OrdinaryWireEvidence.hpp`, `adapters/dds_cdr/complete_xcdr2_test.cpp`. DCR-142 독립 검토 대기. 번호 67/87. ordinary get_types 내부 경계만 해당. paired mapping, 소유·후보 peak bytes, dependency continuation, 요청 어셈블리/타임아웃 및 transport 미완료. 전체 기능률 미산정. 다음 IMPL-151 TypeLookupStore 신뢰 시계·만료 경계.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-149 TypeLookup 운반 DTO · PARTIAL/IN_PROGRESS

부모 `601e14f779b926768dabdb637dc6a65dbb43ea3d`. 일반 Object/Dependency 조회 DTO와 32바이트 opaque continuation 경계를 정의. 빈 continuation은 absent, 초과 입력은 기존 출력 보존. ordinary domain과 root 벡터의 개수/작업량 검사를 구현해 양쪽 질의가 쓰게 준비. 이진 토큰/한도 fixture 작성(미실행). 변경 경로 `include/dds/xtypes/detail/TypeLookupDto.hpp`, `adapters/dds_cdr/complete_xcdr2_test.cpp`. DCR-141 독립 검토 대기. 번호 66/87. 운반 payload는 검증 전 데이터. RPC transport/RPC correlation·SCC·endpoint pin·계정별 TTL은 아직 연결되지 않음. 전체 기능률 미산정. 다음 IMPL-150 `TypeLookupStore`의 ordinary 검증 기록 발행 및 get_types 응답.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-148 ordinary 조회 의존 목록 · PARTIAL/IN_PROGRESS

부모 `87a6ff40086e7ee0eea3a52a8c163cb2c4d26a0d`. 기존 Complete/Minimal의 검증된 도달 hash/extents에서 결정적 페이지 생성. 실제 body 크기의 uint32 범위와 작업량, 잘못된 offset, 실패 출력 보존을 공통으로 처리. Complete 실제 sequence 의존 fixture 경계 추가(미실행). 변경 경로 `adapters/dds_cdr/OrdinaryWireEvidence.hpp`, `adapters/dds_cdr/complete_xcdr2_test.cpp`. DCR-140 독립 검토 대기. 번호 65/87. offset은 immutable 증거 내부용. 멀티 root·SCC·paired mapping·ACK/peer에 결속한 wire continuation 및 설계된 TTL은 미구현. 전체 기능률 미산정. 다음 IMPL-149 TypeLookup DTO 내부 운반 형식과 continuation 길이·root 한도.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-147 TypeDiscovery ordinary TypeObject 소유 바이트 · PARTIAL/IN_PROGRESS

부모 `680423f8f5b2afb64d96f7c1bc968097f35db983`. Complete/Minimal ordinary evidence가 이미 비교·해시가 확인된 canonical encoder 출력 벡터를 이동 보존해 수신 버퍼와 독립인 조회 원본을 제공. 기존 decode 및 고정 Core 바이트 경로 재사용, 새 encode/복사 경로 없음. Complete 동일 body fixture 작성(미실행). 변경 경로 `adapters/dds_cdr/OrdinaryWireEvidence.hpp`, `adapters/dds_cdr/CompleteXcdr2Wire.hpp`, `adapters/dds_cdr/MinimalXcdr2Wire.hpp`, `adapters/dds_cdr/complete_xcdr2_test.cpp`. DCR-139 독립 검토 대기. 번호 64/87. ordinary 한 건과 도달 extents까지. 범용 TypeIdentifier 저장소, 타 도메인 매핑 검증, 모든 증거 소유 비용, DTO 응답 경계는 다음 단계. 전체 기능률 미산정. 다음 IMPL-148 `OrdinaryTypeInformation.hpp`와 `OrdinaryWireEvidence.hpp`에서 의존성 크기·순서 및 profile 근거.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-146 참가자 ordinary Complete 이름 등록 · PARTIAL/IN_PROGRESS

부모 `8cc2cad52c027941e238e31b9e7ba81a395ac6c4`. 기존 CDR Complete canonical/root hash 및 기존 native 의미 import의 성공에만 묶인 owning 등록 증거를 발급. 내부 `TypeRegistry` 이름/token 동시 발행·role/세대 검사·동일 snapshot 재등록·이름 한도·lookup 소유 및 실패 출력 보존을 소스에 연결. 기존 CDR fixture에 번호 재사용 차단·권한·한도 사례 작성(미실행). 변경 경로 `include/dds/xtypes/detail/TypeRegistry.hpp`, `adapters/dds_cdr/CompleteXcdr2.hpp`, `adapters/dds_cdr/complete_xcdr2_test.cpp`. DCR-138 독립 검토 대기. 번호 63/87. ordinary metadata 1건 범위. 범용 root proof, 기록/배치, 원격 store pin, 전체 소유 bytes, profile 협상 및 실행 TypeSupport 등록은 미구현. 계측은 등록 이름 실제 바이트와 항목만. 전체 기능률 미산정. 다음 IMPL-147 `CompleteXcdr2Wire`/`OrdinaryWireEvidence` TypeObject 캐시 근거.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-145 Traditional·Modern 매핑과 수명 감사 · PARTIAL/IN_PROGRESS

부모 `ac5fb504e9e39d21ff7af3929454983d97adb868`. 공유 root/lease 경로, 잘못된 부모 반환 시 대여 유지, 복제와 immutable schema identity, ReturnCode/예외 경계를 정적 대조. Traditional clone/loan wrapper 할당 실패를 기존 preview `StatusError(OUT_OF_RESOURCES)`로 통일. 양쪽 진입점에 소유자 교차 반환 fixture 작성(미실행). 변경 경로 `include/dds/xtypes/traditional/DynamicData.hpp`, `traditional_api_tests/data_consumer.cpp`, `public_api_tests/psm2012_data_consumer.cpp`. DCR-137 독립 검토 대기. 번호 62/87. S05 최종 nil/`_ptr`/delegate ABI, loan alias의 반환 후 표기, 자원 소진 결함주입 및 플랫폼별 설치 소비자 검증 미완료. WP09 기술 검토 보류. 전체 기능률 미산정. 다음 IMPL-146 TypeDiscovery registry의 기존 등록·snapshot 소유권과 key 계약.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-144 Modern 공급자와 상호운용 · PARTIAL/IN_PROGRESS

부모 `995e2168403e0718d84aaaad4cb1e05fd0c24992`. Modern TypeProvider와 기존 opt-in Traditional↔Modern 상호운용이 `DynamicType::reflect_model`을 공유해 같은 arena/node/metadata의 owning snapshot을 투영. 공급자→Classic→Modern identity 및 nil 소유 범위 fixture 작성(미실행). 변경 경로 `include/dds/core/xtypes/DynamicType.hpp`, `include/dds/core/xtypes/TypeProvider.hpp`, `include/dds/xtypes/extensions/BindingInterop.hpp`, `binding_internal_tests/type_provider_consumer.cpp`. DCR-136 독립 검토 대기. 번호 61/87. typed PSM 변환 여부 및 실패 정책은 유지. 최종 public delegate/ABI와 외부 URI profile은 별도 대기. 전체 기능률 미산정. 다음 IMPL-145 양쪽 PSM의 API/status/lifetime 및 소스 audit.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-143 Modern DynamicData 복합 조회 · PARTIAL/IN_PROGRESS

부모 `b43847d59c0a69706d64de9f293aad03cf449587`. Modern의 기존 이름·ID `value<T>` 경로가 `T=DynamicData`에서 공통 native 복합 읽기 및 동일 작업 한도를 사용하여 독립 표본을 생성. 두 selector의 사본 독립성 fixture 작성(미실행). 변경 경로 `include/dds/core/xtypes/DynamicData.hpp`, `public_api_tests/psm2012_data_consumer.cpp`. DCR-135 독립 검토 대기. 번호 60/87. 지원 native compound의 읽기 preview만 해당. 복합 쓰기, broader TypeConsistency 변환, clear 및 최종 ABI는 보류. 전체 기능률 미산정. 다음 IMPL-144 Modern TypeProvider/interop의 `TypeProvider.hpp`·`BindingInterop.hpp`.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-142 Modern 멤버·주석 투영 · PARTIAL/IN_PROGRESS

부모 `38c2ee46fe5693e7f4c31cdded69665d583628a6`. native에 보존된 정식 `@extensibility(FINAL|MUTABLE)`을 기존 Modern extensibility annotation으로 읽는 경로 연결. 명시값과 native 출처를 유지하며 TypeRef→Traditional→Modern 공개 interop fixture 작성(미실행). 변경 경로 `include/dds/core/xtypes/Annotations.hpp`, `binding_internal_tests/type_provider_consumer.cpp`. DCR-134 독립 검토 대기. 번호 59/87. APPENDABLE/역사적 EXTENSIBLE 매핑, 사용자 주석, 미지원 멤버 주석과 대체 입력 편집은 계속 보류. 전체 기능률 미산정. 다음 IMPL-143 Modern 데이터 `include/dds/core/xtypes/DynamicData.hpp`와 공통 `BindingDataReference`.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-141 Modern 컬렉션 bounds · PARTIAL/IN_PROGRESS

부모 `56cb329ca362fed8fc7650a4db75ba19e7526b62`. 기존 문자열/시퀀스/맵 native bound projection을 타입 생성과 `CollectionType::bounds()`가 공유하게 연결. 공개 조회 시 새 collection reference와 중복 bound 계산 제거. base 교체 후 non-collection 실패 및 기존 bounded/unbounded fixture 경로 확인(미실행). 변경 경로 `include/dds/xtypes/detail/Psm2012Reference.hpp`, `include/dds/core/xtypes/CollectionTypes.hpp`, `public_api_tests/psm2012_consumer.cpp`. DCR-133 독립 검토 대기. 번호 58/87. Modern 배열 차원 API·명명 컬렉션 및 모호한 문자/long double primitive는 보류. 전체 기능률 미산정. 다음 IMPL-142 Modern `include/dds/core/xtypes/{Annotations,MemberType}.hpp`.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-140 Modern Struct/Union 런타임 편집 · PARTIAL/IN_PROGRESS

부모 `01bf57a461976d7a6263f474163da7ef3993aad7`. Modern `StructType::add_member`가 쓰는 기존 builder의 sibling 중복/최대 ID 후속값 검증을 지원되는 `UnionType<T>::add_member`의 실제 런타임 진입점에도 적용. 선언 목록의 기존 ordinal 동작과 union label 검증 유지. 기존 최대 7에서 implicit 8을 발행하고 원본 미변경인 fixture 작성(미실행). 변경 경로 `include/dds/core/xtypes/UnionType.hpp`, `public_api_tests/psm2012_aggregate_consumer.cpp`. DCR-132 독립 검토 대기. 번호 57/87. 기존 single-label·정수 discriminator·지원 autoid/ID policy 범위. Union 선언 목록의 별도 IDL 계약, 다중/default label 등 아직 독립 검토 필요. 전체 기능률 미산정. 다음 IMPL-141 Modern 컬렉션 `include/dds/core/xtypes/CollectionTypes.hpp`와 `Psm2012Reference.hpp`.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-139 Modern DynamicType snapshot 반영 · SOURCE_EDITED_NOT_BUILT

부모 `a3c086c523c0452fa33be50f355ffaec88eab89c`. `TPrimitiveType`이 기존 `DynamicType::reflect`로 native snapshot의 이름 및 주석을 반영하여 typed 생성과 일반 reflection 간 중복 테이블 제거. 이동 후 nil 및 이전된 reference identity/name fixture 작성(미실행). 변경 경로 `include/dds/core/xtypes/PrimitiveTypes.hpp`, `public_api_tests/psm2012_consumer.cpp`. DCR-131 독립 검토 대기. 번호 56/87. 기존 preview의 명시 primitive 이름/identity 범위. 최종 ABI, implicit 컬렉션 이름과 미승인 primitive는 유지보류. 전체 기능률 미산정. 다음 IMPL-140 Modern aggregate `include/dds/core/xtypes/{StructType,UnionType}.hpp`와 PSM projection.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-138 Traditional 복합 데이터 조회 · PARTIAL/IN_PROGRESS

부모 `9852f9f382bf235afdda634961bc462e16f7e6a4`. Annex C `get_complex_value`에 대응하는 기존 shared_ptr preview가 단일 budget으로 `NativeData`와 `LoanLease`의 복합 사본 경로 및 독립 root 발행을 공유. 오류 시 기존 출력 유지 및 loan/소유 사본 분리 fixture 작성(미실행). 변경 경로 `include/dds/xtypes/detail/BindingDataReference.hpp`, `include/dds/xtypes/traditional/DynamicData.hpp`, `traditional_api_tests/data_consumer.cpp`. DCR-130 독립 검토 대기. 번호 55/87. `set_complex_value`, 동일 schema 외 변환, 최종 Traditional `_ptr`/`_var` ABI 및 clear/collection 정책 미완료. `get_complex_value`는 preview 진입점에서만 적용. 전체 기능률 미산정. 다음 IMPL-139 Modern `include/dds/core/xtypes/DynamicType.hpp`의 native snapshot 및 타입 프로젝션.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-137 Traditional 표본과 선언 설명자 · PARTIAL/IN_PROGRESS

부모 `bf14ef0e9b1c856ffb153122b7a035cd3f9c2fd8`. Traditional `DynamicData::get_descriptor`와 `DynamicTypeMember::get_descriptor`가 같은 선언 metadata/status 프로젝트 경로를 사용. 부재 optional의 이름·설명자와 실제 item count가 분리되고 잘못된 id에서 출력이 유지되는 public fixture 작성(미실행). 변경 경로 `include/dds/xtypes/traditional/DynamicType.hpp`, `include/dds/xtypes/traditional/DynamicData.hpp`, `traditional_api_tests/data_consumer.cpp`. DCR-129 독립 검토 대기. 번호 54/87. 기존 Struct 선언 설명자 preview 범위. collection 설명자, clear/promotion 및 최종 문자열 소유권은 보류. 전체 기능률 미산정. 다음 IMPL-138 Traditional loan/collection/complex는 `BindingDataReference::loan`, `return_loan`과 `DynamicData::loan_value`부터.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-136 Traditional 데이터 생성 경계 · PARTIAL/IN_PROGRESS

부모 `5156a1b13fa7b4d6928052f490e5b43a6a37075f`. 기존 Traditional `DynamicData::create`가 단일 native layout/root 생성 및 작업 한도 판정을 먼저 완료한 뒤 owning preview wrapper를 발행하도록 연결. 한도·nil 실패의 출력/값 보존 fixture 작성(미실행). 변경 경로 `include/dds/xtypes/traditional/DynamicData.hpp`, `traditional_api_tests/data_consumer.cpp`. DCR-128 독립 검토 대기. 번호 53/87. 공개 DynamicDataFactory singleton/ABI, 표준 자원 반환 정책과 allocator 소유 범위는 S05 독립 검토 대기. 전체 기능률 미산정. 다음 IMPL-137 Traditional 데이터 상태 조회·반영 `include/dds/xtypes/traditional/DynamicData.hpp`.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-135 Traditional descriptor 문맥 판정 · SOURCE_EDITED_NOT_BUILT

부모 `748498ff45a17b2b4cc0e61ae4e551340dad1903`. Traditional descriptor의 소유 구조체 상속/key 문맥 판정과 `add_member` 생성 검증이 `permits_member_key`를 공유. 기존 verdict/status 및 실패 시 builder 상태 유지 계약을 정적으로 대조. 공개 Traditional fixture에 key 거부 및 일반 멤버 추가 대조를 작성(미실행). 변경 경로 `include/dds/xtypes/detail/DescriptorConstruction.hpp`, `include/dds/xtypes/traditional/DynamicType.hpp`, `traditional_api_tests/consumer.cpp`. DCR-127 독립 검토 대기. 번호 52/87. 기존 preview의 지원 descriptor만 해당. Annex C ABI, 전체 descriptor 및 정책은 별도 미검증. 전체 기능률 미산정. 다음 IMPL-136 Traditional 데이터 팩토리 `include/dds/xtypes/traditional/DynamicData.hpp`.. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-134 WP09 Traditional type snapshot ownership · SOURCE_EDITED_NOT_BUILT

부모 `a1d1ca119381ef4d277e53d03d7fea67603c2fae`. WP09 API_TRAD의 immutable TypeRef 수명을 위해 Access::get이 wrapper 내부 shared_ptr의 참조 대신 같은 소유 handle을 전달한다. 코드 대조에서 IMPL-133 fixture의 직접 이동은 기존 TypeQueries 계약으로 불가함을 확인해 도달 불가 guard와 fixture를 교정했다. 실제 불완전 draft 실패 및 snapshot 유지 fixture로 대체했다. 변경 경로 `include/dds/xtypes/traditional/DynamicType.hpp`, `traditional_api_tests/consumer.cpp`. DCR-126 독립 검토 대기. 번호 51/87. 기존 Traditional type/interop의 소유권 경계만 반영했다. IMPL-133의 직접 이동 설명은 철회됐으며 전체 Traditional ABI는 미완. 전체 기능률 미산정. 다음 IMPL-135 Traditional TypeDescriptor/MemberDescriptor의 기존 native projection 및 contextual consistency. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-133 WP09 Traditional builder handle precondition · SOURCE_EDITED_NOT_BUILT

부모 `1b59b8d010b251f031afb184367771cff3eb8dcf`. WP09 API_TRAD builder preview. 이동 후 handle 없는 객체의 mutation과 build가 기존 common builder를 역참조하기 전에 Precondition을 반환하도록 했다. 원래 descriptor nil 판정과 valid snapshot 발행을 유지한다. 공개 Traditional consumer fixture로 이동 후 output 보존과 이동 대상의 build를 기록했다. 변경 경로 `include/dds/xtypes/traditional/DynamicType.hpp`, `traditional_api_tests/consumer.cpp`. DCR-125 독립 검토 대기. 번호 50/87. 기존 wrapper의 handle 수명 보강이며 모든 builder 표준 ABI와 query 상태는 미완. 전체 기능률 미산정. 다음 IMPL-134 Traditional DynamicType 및 공용 TypeQueries의 owning member/view precondition. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-132 WP09 Traditional factory native adoption · SOURCE_EDITED_NOT_BUILT

부모 `e3f08ac7e969c570f4e1bf58e79a9797af3b01d9`. WP09 API_TRAD/API_COMMON. 기존 Traditional factory의 Complete import와 URI/document 진입점이 이미 보유한 TypeRef를 공용 FactoryCore에 전달한다. 임시 binding wrapper를 제거하고 기존 snapshot copy·수명·성공 시 발행을 재사용한다. nil/primitive/delete_instance 정책에 변화 없이 직접 TypeRef 성공·실패 보존 fixture를 추가했다. 변경 경로 `include/dds/xtypes/detail/BindingFacade.hpp`, `include/dds/xtypes/traditional/DynamicType.hpp`, `tests/factory_lifecycle_test.cpp`. DCR-124 독립 검토 대기. 번호 49/87. 기존 stateless preview 범위이며 공개 FactoryContext epoch/ABI 및 원격 evidence 등록은 미완. 전체 기능률 미산정. 다음 IMPL-133 Traditional DynamicTypeBuilder의 기존 draft publication과 오류 경계. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-131 WP09 common binding status · SOURCE_EDITED_NOT_BUILT

부모 `a23134f5a2f3cb27e06ff9535b29e6bb76f2bba7`. WP09 API_COMMON 및 Traditional/Modern per-method 원장. 공용 operation 상태 분류를 기존 return-code/exception 변환에 연결했다. Modern preview의 이름 조회 후 값 부재가 다시 멤버 lookup으로 처리되던 경로를 수정했다. 기존 수치 selector와 Traditional 반환·nil 목표는 유지하고 분류 fixture를 추가했다. 변경 경로 `include/dds/xtypes/detail/BindingMapping.hpp`, `include/dds/core/xtypes/DynamicData.hpp`, `tests/binding_mapping_test.cpp`. DCR-123 독립 검토 대기. 번호 48/87. 확인한 lookup/value에 한정하며 일반 public status 및 S05 ABI 보류. 전체 기능률 미산정. 다음 IMPL-132 Traditional DynamicTypeBuilderFactory의 기존 context와 get/delete/create 진입점. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-130 WP08 bounded arena publication · SOURCE_EDITED_NOT_BUILT

부모 `fdc409ba3200c2163190a617015f5270fe119b87`. WP08 FRONT_SPI/BLD_SCOPE. IDL과 명시 resolver XML에서 누적 semantic work를 기존 TypeArenaBuilder::freeze_with_budget에 전달한다. TypeParser는 모든 root가 같은 arena·metadata인 문서만 발행한다. 정적으로 기존 legacy freeze와 보존 경로를 대조했으며 XML fixture의 string 표기를 교정하고 예산 실패 fixture를 추가했다. 변경 경로 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `include/dds/xtypes/detail/ScopeArena.hpp`, `include/dds/xtypes/detail/ScopeSession.hpp`, `include/dds/xtypes/detail/TypeParser.hpp`, `frontend/xml/XmlTypeSource.cpp`, `frontend/xml/xml_type_source_test.cpp`. DCR-122 독립 검토 대기. 번호 47/87. 지원 parser 후보의 단일 publication 경로를 반영했다. 완전한 schema/XML/IDL 문법과 실제 DOM peak는 미완. 전체 기능률 미산정. 다음 IMPL-131 Traditional/Modern 공통 API status의 BindingMapping 및 per-method 경계 점검. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-129 WP08 XML builtin annotation lowering · PARTIAL/IN_PROGRESS

부모 `6a6977d50168e09e1251636a876f22fc7d4982b2`. WP08 FRONT_XML 및 OMG DDS-XTypes 1.3 Annex A memberDecl/annotationDecl. module 내부 구조체의 일부 builtin <annotate>를 기존 StructMemberDeclaration과 resolve_struct로 연결했다. lexical 값과 bare/명시 인자, 중복 및 collection flag scope를 확인한다. 실제 module 기본 ID와 중복 fixture를 추가했다. 변경 경로 `frontend/xml/XmlTypeSource.cpp`, `frontend/xml/xml_type_source_test.cpp`. DCR-121 독립 검토 대기. 번호 46/87. 구조체 멤버 builtin 일부에 한정한다. 일반 custom annotation 선언/적용·module include는 미완. 전체 기능률 미산정. 다음 IMPL-130 IDL/XML parser 후보의 실제 단일 arena provenance와 전체 문서 발행 전 예산. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-128 WP08 resolver-backed XML parser · PARTIAL/IN_PROGRESS

부모 `c5151526a39ae056d7f4aba03993a36f6fdf1311`. WP08 FRONT_XML/R23-02/R23-16 및 기존 XTypes XML subset. 선택 XML backend가 기존 Session/libxml2를 재사용하며 명시 resolver·canonical URI cycle·include/session depth/bytes 및 요소 예산을 연결한다. 기존 파일 URI frontend의 진입점을 보존한다. provider/실패 원자성 fixture를 추가했다. 변경 경로 `include/dds/xtypes/frontend/XmlTypeSource.hpp`, `frontend/xml/XmlTypeSource.cpp`, `frontend/xml/xml_type_source_test.cpp`. DCR-120 독립 검토 대기. 번호 45/87. SourceBoundedDom만 허용하며 DOM 실제 peak와 XML 전체 문법은 미완. 전체 기능률 미산정. 다음 IMPL-129 XmlTypeSource의 기존 declaration dispatch에서 module/typed annotation·타입 lowering 확장. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-127 WP08 forward aggregate definitions · SOURCE_EDITED_NOT_BUILT

부모 `e90b6caa08f0246123c618e1e26bfc79d6c74900`. WP08 FRONT_IDL/BLD_SCOPE. ScopeRegistry/ScopeSession의 같은 scope 선언 조회를 통해 기존 forward NodeId만 재개한다. parser는 정의된 root만 게시하고 미완성/inline cycle은 기존 SourceCompleteness와 arena에서 처리한다. reopened module의 sequence 재귀와 실패 보존 fixture를 추가했다. 변경 경로 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `include/dds/xtypes/detail/ScopeArena.hpp`, `include/dds/xtypes/detail/ScopeRegistry.hpp`, `include/dds/xtypes/detail/ScopeSession.hpp`, `tests/type_graph_draft_test.cpp`. DCR-119 독립 검토 대기. 번호 44/87. 지원 struct/union forward에 한정한다. 일반 forward grammar와 parser 전체 독립 검토는 미완. 전체 기능률 미산정. 다음 IMPL-128 XmlTypeSource의 명시 원본·include resolver 및 parser resource cap. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-126 WP08 restricted IDL includes · PARTIAL/IN_PROGRESS

부모 `3b10664283b24325259d7abce22f4f99e47665d8`. WP08 FRONT_SPI/FRONT_IDL. 명시 RestrictedIncludes에서만 같은 lexical parser scope에 quoted/angle include를 읽는다. 주입 provider, canonical URI cycle, local path/depth/count와 누적 source/token 예산을 재사용·검사한다. 성공·cycle 실패의 결과 보존 fixture를 추가했다. 변경 경로 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `tests/type_graph_draft_test.cpp`. DCR-118 독립 검토 대기. 번호 43/87. declaration 경계의 #include만 지원한다. macro/conditional/line splice 및 include 중간 fragment는 미완. 전체 기능률 미산정. 다음 IMPL-127 기존 ScopeArenaBuilder forward·재개 및 recursive declaration 연결. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-125 WP08 IDL scoped integer constants · SOURCE_EDITED_NOT_BUILT

부모 `0e457f05b8885b9364dd4b22baa414a15333b38c`. WP08 FRONT_IDL/BLD_SCOPE. 기존 XML 정수 식 evaluator와 domain 검사기를 공용화해 IDL의 lexical const와 양의 bound·정수 case의 named value에 연결했다. 기존 XML include 호환과 ScopeRegistry의 소개 이름 규칙을 유지한다. scoped shift/덧셈·overflow fixture를 추가하고 evaluator의 width와 예산 차감을 정적 대조했다. 변경 경로 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `include/dds/xtypes/detail/ScopeArena.hpp`, `include/dds/xtypes/detail/IntegerExpression.hpp`, `frontend/xml/IntegerExpression.hpp`, `frontend/xml/ScopedIntegerConstants.hpp`, `cmake/XTypesModules.cmake`, `tests/type_graph_draft_test.cpp`. DCR-117 독립 검토 대기. 번호 42/87. 정수 상수 선언과 선택된 사용처를 반영했다. 일반 typed 상수·인라인 bound 표현식·전처리 및 전체 문법은 미완. 전체 기능률 미산정. 다음 IMPL-126 TypeParser의 명시 resolver와 IDL include traversal·depth·session limits. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-124 WP08 IDL module scope · SOURCE_EDITED_NOT_BUILT

부모 `8bad7111ae0ea9ad673722bb6f489d8fbca43c73`. WP08 FRONT_IDL/BLD_SCOPE. 기존 ScopeArenaBuilder/ScopeRegistry로 중첩·재개방 module과 lexical/absolute FQN, 속한 scope의 descriptor 이름을 연결했다. source fixture에 상위 lookup, 절대 참조, 재개방 같은 arena를 추가했다. 정적으로 이름 생성과 lookup의 source spelling을 대조했다. 변경 경로 `include/dds/xtypes/detail/IdlTypeParser.hpp`, `include/dds/xtypes/detail/ScopeArena.hpp`, `tests/type_graph_draft_test.cpp`. DCR-116 독립 검토 대기. 번호 41/87. 지원 module/이름 해석 경로를 반영했다. module의 일반 annotation과 parser 전체 메모리 계측은 미완. 전체 기능률 미산정. 다음 IMPL-125 IdlTypeParser의 scope별 정수 상수 선언과 bound/label의 기존 IntegerExpression 연동. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — R2.3 한도 전 정지 · IMPL-123 체크포인트

부모가 확인한 잔여량은 5시간 17%, 주간 43%였다. 잔여 10% 전에 멈추라는 최신 지시에 따라 IMPL-123을 저장하고 신규 배치에 착수하지 않았다. 이 작업 환경에서는 계정 사용량을 직접 조회할 수 없다.

마지막 소스 커밋은 `069f90df4606e4053bf11f7c54044fde35603725`, tree는 `efa40b1b00a2b57559befc138e1989cf972aa008`다. 시작 `aa94e8adc445c9a2aed654435b31dd35d79d4574`에서 소스까지 42개 fast-forward 커밋(실행계획 1개, 구현/원장 41개)과 경로 40개를 GitHub compare로 확인했다. 번호 084–123으로 40/87 도달, 113a·113b는 같은 번호의 두 커밋. 각 source 커밋은 `[skip ci]`로 반영했고 해당 push Actions 조회는 0건이었다. 원격 브랜치 `xtypes-redesign-r2-1-impl-wire`만 갱신했다. 미커밋·미푸시 변경은 없다. 기존 로컬 및 다른 브랜치/고정 Core는 보존했다.

부분 배치 091(Bitset sample wire), 097(정적 일반 collection), 098(정적 union/map), 100(일반 공용 포맷·실행), 108(일반 TypeInformation), 110(remote evidence와 전체 schema), 113a/113b(일반 aggregate assignability), 123(전체 annotation 문법). 나머지 32개 번호는 개별 기록의 제한된 소스 범위만 반영했다. 전체 기능률과 WP13은 미확정. 신규 DCR-075–115는 독립 검토 대기. configure/build/compile/test/vendor/perf/fuzz/CI는 실행하지 않았다.

재개 첫 작업은 **IMPL-124**. `include/dds/xtypes/detail/IdlTypeParser.hpp`의 선언 루프를 기존 `ScopeArenaBuilder::enter_module` 및 scope lookup/FQN과 연결한다. [실행계획](design/r2_3/IMPLEMENTATION_EXECUTION_PLAN_R23.ko.md) 및 [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md)를 사용한다. 125–170 및 부분 배치의 잔여 작업을 유지한다. 새 창에서 현재 원격 HEAD를 확인한다.

## 2026-12-13 — IMPL-123 WP08 scoped IDL builtin annotations · PARTIAL/IN_PROGRESS

부모 `14e97a79983a28001e2c9c2dc59708c13efbb55a`. WP08 FRONT_IDL/BLD_SCOPE. `include/dds/xtypes/detail/IdlTypeParser.hpp`에 aggregate extensibility/autoid/nested와 일부 member built-in을 실제 owner 지점에서 연결한다. 기존 AnnotationSetting의 bare/명시 구분, resolver의 ID·키·TryConstruct 검사를 재사용했다. `tests/type_graph_draft_test.cpp`에 [9,2,implicit] source ID, optional/TRIM 및 중복 annotation 실패 fixture 추가·미실행. DCR-115 독립 검토 대기. 번호 40/87. 기능은 제한된 struct/union built-in이며 사용자 annotation, module/enum/bit site와 전체 기능률은 PARTIAL. 다음 IMPL-124 `ScopeArenaBuilder::enter_module`, FQN·lexical resolution과 reopened module. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-122 WP08 enumerated and bit declarations · SOURCE_EDITED_NOT_BUILT

부모 `c4ef1d7b73d8901425f720769dbd49db02f1402b`. WP08 FRONT_IDL. `include/dds/xtypes/detail/IdlTypeParser.hpp`에 enum/bitmask/bitset 선언, 기존 enumerated resolver와 bitfield holder·예약 비트 layout, enum discriminator case 소유권 검사 연결. `tests/type_graph_draft_test.cpp`에 implicit 순서, holder/offset 및 enum union selection fixture 추가·미실행. DCR-114 독립 검토 대기. 번호 39/87. 기능은 plain native 선언이며 annotated 값·bounds, 전체 IDL grammar·Bitset sample wire·전체 기능률은 미산정. 다음 IMPL-123 `AggregateAnnotations` 및 member ID/key annotation의 명시 source owner/적용 시점. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-121 WP08 scoped IDL unions · SOURCE_EDITED_NOT_BUILT

부모 `eaa43da4123d548248940c2b85e3bb3b70fb50eb`. WP08 FRONT_IDL union. `include/dds/xtypes/detail/IdlTypeParser.hpp`에 switch/case/default, signed/unsigned·Boolean·한정 문자 label을 연결했다. 기존 `define_scoped_union`, effective UnionCases, ScopeArena의 IDL default 도달성 검사와 ID 할당을 재사용한다. `tests/type_graph_draft_test.cpp`에 switch 선택/불가 default 결과 보존 fixture 추가·미실행. DCR-113 독립 검토 대기. 번호 38/87. 기능은 단순 native union 선언이며 enum label·상수식·annotation/스코프·전체 기능률은 미산정. 다음 IMPL-122 `define_enumeration`, `BitmaskSpec`, `BitsetSpec`의 existing holder/parser 계약. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-120 WP08 scoped IDL structures · SOURCE_EDITED_NOT_BUILT

부모 `3c2435ad4e21fb43accad4507b0c177d999572e4`. WP08 FRONT_IDL/WP03 BLD_SCOPE. `include/dds/xtypes/detail/IdlTypeParser.hpp`에 named struct, 기존 base와 typed member/array declarator 및 기본 extensibility를 연결했다. `define_scoped_struct`의 source owner·IDL predecessor ID를 재사용하고 recursive syntax에 고정 stack guard를 적용했다. `cmake/XTypesModules.cmake`, `tests/type_graph_draft_test.cpp`에 소스 의존성과 실제 base+derived ID/shape fixture 추가·미실행. DCR-112 독립 검토 대기. 번호 37/87. 기능은 지원 구조 선언과 기존 base이며 annotation/forward/module·전체 기능률은 미산정. 다음 IMPL-121 `define_scoped_union`과 기존 UnionCases의 switch/case/default. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-119 WP08 IDL collections · SOURCE_EDITED_NOT_BUILT

부모 `098e401aa1d34a038de7f262d0ab56b14c6181ed`. WP08 FRONT_IDL collection 타입. `include/dds/xtypes/detail/IdlTypeParser.hpp`의 실제 parser에 string/wstring, sequence/map, typedef 배열 차원을 기존 ScopeArena/TypeSpec으로 연결했다. 생략 bound 0과 양의 명시 리터럴, uint32와 재귀 지출을 구분한다. `tests/type_graph_draft_test.cpp`에 nested collection/array graph와 명시 0 실패 보존 fixture 추가·미실행. DCR-111 독립 검토 대기. 번호 36/87. 기능은 지원 collection grammar와 리터럴 bound이며 constants/include/annotation·전체 기능률은 미산정. 다음 IMPL-120 기존 `define_scoped_struct`의 declaration IDs/owner/기본 ext를 `IdlTypeParser` FINAL/APPENDABLE 구조 선언에 연결. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-118 WP08 IDL primitive and typedef backend · SOURCE_EDITED_NOT_BUILT

부모 `de3e86cf7ffc558001cb2f4f5f38c6f64d4072d6`. WP08 FRONT_IDL/R23-02/R23-08. `include/dds/xtypes/detail/IdlTypeParser.hpp`에 preprocessed IDL primitive/alias parser를 연결했다. 기존 IdlLexer, ScopeArenaBuilder, TypeRef로 해당 문서 root를 한 arena에 발행한다. bounded-source opt-in만 허용한다. `cmake/XTypesModules.cmake`의 기존 dynamic_type→scope_binding 의존 방향과 `tests/type_graph_draft_test.cpp`의 실제 parser 진입, root provenance·실패 시 보존 fixture를 추가했다. fixture 미실행. DCR-110 독립 검토 대기. 번호 35/87. 기능은 지원 primitive/단일 alias 선언의 실행이며 collection/모듈/forward, accounted peak와 전체 기능률은 미산정. 다음 IMPL-119 `IdlTypeParser::Session::parse_type`의 string/sequence/map 및 typedef 배열 shape. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-117 WP08 bounded IDL lexer · SOURCE_EDITED_NOT_BUILT

부모 `3117dedaafe7519c74bc7ef3c4eb484fcfa64966`. WP08 FRONT_IDL/R23-02/R23-16. `include/dds/xtypes/detail/IdlLexer.hpp`에서 allocation-free token view, 주석·CRLF·범위·문자/문자열 literal·숫자 표기와 명시 token allowance를 연결했다. `cmake/XTypesModules.cmake` staging, `tests/type_graph_draft_test.cpp` 위치/잘못된 주석/limit 출력 보존 fixture 추가·미실행. DCR-109 독립 검토 대기. 번호 34/87. 기능은 제한된 lexical stream이며 전체 숫자·literal 의미, preprocessor와 선언 파싱은 미완. 전체 기능률 미산정. 다음 IMPL-118 IdlParserBackend의 primitive/alias 선언과 기존 TypeGraphDraft 단일 발행. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-116 WP08 owned parser dispatch · SOURCE_EDITED_NOT_BUILT

부모 `caf6cbac24800c38a4d7e9c929470c50d9ec08b3`. WP08 FRONT_SPI/R23-02/R23-16. `include/dds/xtypes/detail/TypeParser.hpp`에 소유 provider/backend, 명시 syntax와 source cap, 한 arena 결과의 성공 후 발행을 연결했다. 기존 ExternalTypeLoading/XML을 그대로 둔다. `cmake/XTypesModules.cmake`에서 정적으로 확인한 IMPL-089/110–115의 새 헤더 staging 누락과 parser 헤더를 각 기존 owner에 추가했다. `tests/type_graph_draft_test.cpp`에 주입 provider/성공·실패·미지원 fixture 추가·미실행. DCR-108 독립 검토 대기. 번호 33/87. 기능은 기술된 frontend dispatch와 source 제한이며 실제 lexer/grammar/XML 자원·diagnostics 및 전체 기능률은 미산정. 다음 IMPL-117 `IdlLexer` 인용/주석/토큰과 line-column budget. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-115 WP06 atomic native conversion execution · SOURCE_EDITED_NOT_BUILT

부모 `b6ed1f95a67c297911f56d111bf44fd41c78f074`. WP06 COMP_NATIVE/WP04 DAT 및 OMG DDS-XTypes 1.3 TryConstruct. `include/dds/xtypes/detail/NativeConversion.hpp`는 immutable layout에 bind하고 기존 같은 allocator Edit stage에서 copy, 길이 위반의 UTF-safe TRIM/target USE_DEFAULT, DISCARD를 처리한다. 다른 runtime 실패는 복구하지 않으며 전체 후보 검증 이후 한 번 발행한다. `tests/native_data_test.cpp`에 늦은 오류 rollback, UTF 경계 및 target default fixture 추가·미실행. DCR-107 독립 검토 대기. 번호 32/87. 기능은 native leaf/필수 FINAL scalar/text 진화이며 remote wire, optional, collection/union 및 전체 기능률은 미산정. 다음 IMPL-116 `TypeParser` FRONT_SPI 및 `frontend/XmlTypeSource.hpp`와 기존 scope/graph builder entry 비교. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-114 WP06 native conversion plan · SOURCE_EDITED_NOT_BUILT

부모 `eea240ffdffba5e753a81c51020021f254852884`. WP06 COMP_NATIVE, OMG DDS-XTypes 1.3 Table 19 TryConstruct. `include/dds/xtypes/detail/NativeConversionPlan.hpp`에 동일 native source/target ValueLayout provenance와 기존 WireAssignment를 붙인 immutable plan을 추가했다. copy/check policy와 실제 target member의 TryConstruct를 구분하며 leaf와 필수 FINAL leaf 멤버만 허용한다. `tests/value_layout_test.cpp`에 target TRIM, bound 및 양쪽 LayoutAddress fixture 추가·미실행. DCR-106 독립 검토 대기. 번호 31/87. 기능은 native 작은 변환 계획까지이며 실행·원격 wire context·collection/optional/union·전체 기능률은 미산정. 다음 IMPL-115 `NativeData::begin_write`/StagedWrite 후보에서 필드 실행과 실패 원자성. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-113b WP06 FINAL union assignment · PARTIAL/IN_PROGRESS

부모 `9b06ea22d144fe072ebdc3a7866a7b59ae167a3f`. WP06 COMP_NATIVE, OMG DDS-XTypes 1.3 Table 19. `include/dds/xtypes/detail/WireSchema.hpp`, `include/dds/xtypes/detail/NativeSchema.hpp`에 native union의 discriminator key 상태와 기존 case table 도달성이 있는 branch를 투영했다. `include/dds/xtypes/detail/WireAssignability.hpp`은 FINAL root의 동일 case 배치에서 discriminator/도달 branch를 검사하며 다른 label 배치의 증거는 유보한다. `tests/value_layout_test.cpp`에 정상·discriminator 거부·label Indeterminate fixture 추가·미실행. DCR-105 독립 검토 대기. 번호는 30/87 유지, 113b 추가 배치. 기능은 FINAL root 구조체/union의 제한된 범위까지이며 general remap·mutable·appendable·전체 기능률은 PARTIAL. 다음 IMPL-114 `TryConstruct`와 `ConversionPlan`의 native immutable target/source 및 목적별 실패 정책. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-113a WP06 FINAL structure assignment · PARTIAL/IN_PROGRESS

부모 `4fe27a4727aa30e67c23d42ed42328d211af2c77`. WP06 COMP_NATIVE, OMG DDS-XTypes 1.3 Table 19. `include/dds/xtypes/detail/WireSchema.hpp`, `include/dds/xtypes/detail/NativeSchema.hpp`은 기존 ValueLayout base-first 구조체 멤버를 source provenance 그대로 투영한다. `include/dds/xtypes/detail/WireAssignability.hpp`은 root FINAL의 선언 순서, ID/이름/optional 및 known writer key bound를 비교한다. `tests/value_layout_test.cpp`에 방향과 reorder fixture 추가·미실행. DCR-104 독립 검토 대기. 번호 30/87 도달, 113 내부 1차로 FINAL root 일부만 구현. union 113b, appendable/mutable 및 nested strong/evidence는 PARTIAL. 전체 기능률 미산정. 다음 IMPL-113b 기존 UnionCases의 명시 label 대응과 NativeSchema의 discriminator/branch projection. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-112 WP06 collection assignment · SOURCE_EDITED_NOT_BUILT

부모 `e2ff43986322cc6c8efa2a689659e0ddee24f3d9`. WP06 COMP_NATIVE, OMG DDS-XTypes 1.3 §7.2.4.2–4 Table 17. `include/dds/xtypes/detail/WireAssignability.hpp`에 배열 차원 일치, array/sequence/map 원소와 map key의 strong 규칙을 연결했다. 현재 양의 증거는 delimited leaf가 포함된 한정 graph이며 순환은 Indeterminate, sequence/map 실제 길이 제약은 별도 결과다. `tests/value_layout_test.cpp`에 차원 순서, sequence 타입/값 방향 및 map 불일치 fixture 추가·미실행. DCR-103 독립 검토 대기. 번호 29/87. 기능은 지원 acyclic collection의 타입 판정으로 aggregate strong/다른 선언/전체 기능률은 미산정. 다음 IMPL-113 구조체·유니온: SchemaNative의 provenance와 기존 Minimal assignability semantics를 기준으로 닫힌 범위. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-111 WP06 directional primitive and string assignment · SOURCE_EDITED_NOT_BUILT

부모 `1cb8fa8ee8cb7e5ef8332643bafa0a9579feb973`. WP06 COMP_NATIVE, OMG DDS-XTypes 1.3 Tables 15–16. `include/dds/xtypes/detail/WireLeafAssignment.hpp`, `include/dds/xtypes/detail/WireAssignability.hpp`에 target←source primitive/문자열 종류 공용 규칙과 값 길이의 방향별 판정을 추가했다. 같은 문자 폭의 assignability와 전체 source 값의 bound 수용 여부를 구분하고 Unknown을 보존한다. `include/dds/xtypes/detail/MinimalTypeObject.hpp` 기존 Minimal leaf 경로·`adapters/dds_cdr/CMakeLists.txt` wire leaf를 연결했다. `tests/value_layout_test.cpp`에 방향·Unknown·폭 불일치 fixture 추가·미실행. DCR-102 독립 검토 대기. 번호 28/87. 기능은 primitive/string 양쪽 타입 규칙에 한정하며 일반 bitmask/aggregate 경로 및 전체 기능률은 미산정. 다음 IMPL-112 `WireAssignability` array/sequence/map의 strong element/key 및 dimensions 규칙. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-110 WP06 WireSchema and NativeSchema · PARTIAL/IN_PROGRESS

부모 `f98b8044e0de65e694d4a77b1c7680b5d71bd45a`. WP06 WIRE_SCHEMA/SCHEMA_NATIVE 및 WP02 provenance. `include/dds/xtypes/detail/WireSchema.hpp`에 immutable wire-only primitive/text/alias/collection graph의 구조 검증과 bound unknown 상태를 추가한다. `include/dds/xtypes/detail/NativeSchema.hpp`, `include/dds/xtypes/detail/ValueLayout.hpp`는 기존 ValueLayout/arena의 선언 bound·flags·edge를 읽어 단일 후보를 발행한다. `tests/value_layout_test.cpp`에 선언 0과 Unknown 차이, alias cycle 및 출력 보존 fixture 추가·미실행. DCR-101 독립 검토 대기. 번호 27/87. 기능은 지원 native wire projection까지이며 aggregate·verified remote evidence·일반 IR 재연결은 PARTIAL. 전체 기능률 미산정. 다음 IMPL-111 WireSchema의 target/source primitive·string assignability (알려진 kind/대소·unknown bound). 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-109 WP05 cumulative Complete native import · SOURCE_EDITED_NOT_BUILT

부모 `5fd5c05c7d814e1771becc7932ef3db779bfea8d`. WP05 TOBJ_IMPORT/WP02 TypeArena. `include/dds/xtypes/detail/TypeArena.hpp`의 기존 freeze 구현에 잔여 작업량 진입점을 연결하고 `include/dds/xtypes/detail/TypeObjectImport.hpp`의 Complete import가 같은 단계 예산으로 arena 의미 검사까지 진행하도록 변경했다. 독립 graph node/edge cap·single arena·실패 시 미발행을 유지한다. `adapters/dds_cdr/complete_xcdr2_test.cpp`에 실제 semantic debit과 작은 allowance 거부 fixture 추가·미실행. DCR-100 독립 검토 대기. 번호 26/87. 기능은 Complete DTO lowering→same-arena validation의 누적 단계 예산이며 표준 범위를 넘는 named metadata/일반 Minimal import/전체 기능률은 미산정. 다음 IMPL-110 `WIRE_SCHEMA.hpp`와 `SCHEMA_NATIVE.hpp`의 native immutable view/evidence 경계. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-108 WP05 ordinary leaf TypeInformation proof · PARTIAL/IN_PROGRESS

부모 `abaf8669030f854e7d5b833199e09b870a518443`. WP05 TYPEID, OMG DDS-XTypes 1.3 §7.6.3.2.1. `adapters/dds_cdr/OrdinaryTypeInformation.hpp`에서 검증된 ordinary leaf Complete–Minimal mapping과 각 canonical body extent로 TypeInformation 후보를 구성한다. 두 domain의 실제 크기 uint32 검사와 알려진 dependency total 0을 보존한다. `adapters/dds_cdr/CMakeLists.txt`에 기존 mapper와 새 wire leaf 헤더를 추가하고 `adapters/dds_cdr/complete_xcdr2_test.cpp`에 정상 pair와 잘못된 pair fixture 추가·미실행. DCR-099 독립 검토 대기. 번호 25/87. 기능은 closure-free paired description이며 nonempty/unknown total, SCC, mutable wire와 discovery 연결은 PARTIAL. 전체 기능률 미산정. 다음 IMPL-109 CompleteObjectImport의 실제 same-arena staged publication과 budget/unsupported metadata audit. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-107 WP05 ordered SCC hash and budget · SOURCE_EDITED_NOT_BUILT

부모 `17772ce904aebeb6de156f16356effbbe5c59aba`. WP05 TYPEID/S09, OMG DDS-XTypes 1.3 §7.3.4.9.2. `adapters/dds_cdr/MinimalXcdr2Wire.hpp`에서 기존 ordered Minimal SCC graph/canonical writer/hash를 재사용해 decoded frame, closure, zero-hash canonical body, digest 및 resolved byte compare까지 잔여 작업량을 공유한다. `adapters/dds_cdr/minimal_xcdr2_test.cpp`에 실패 시 미발행과 기존 128-byte golden 유지 fixture 추가·미실행. DCR-098 독립 검토 대기. 번호 24/87. 기능은 주어진 순서의 Minimal SCC 화이트리스트이며 독립 이름 순서, Complete와 TypeInformation 관계 및 전체 기능률은 미산정. 다음 IMPL-108 ordinary wire extent + verified Complete/Minimal mapping 기반 TypeInformation 후보. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-106 WP05 compact SCC graph traversal · SOURCE_EDITED_NOT_BUILT

부모 `e17995e6dc4f3b2da0da262da49d7fc7ac326852`. WP02 FND_GRAPH/WP05 TYPEID, OMG DDS-XTypes 1.3 SCC의 내부 graph 단계. `include/dds/xtypes/detail/TypeGraph.hpp` 기존 반복 Kosaraju에서 역방향 간선을 연속 offset/NodeId 저장으로 변경했다. 단일 TypeArena graph와 입력 순서·local SCC labels를 유지한다. `tests/graph_test.cpp`에 중복 간선·self-loop·고립 node partition fixture 추가·미실행. DCR-097 독립 검토 대기. 번호 23/87. 기능은 기존 SCC partition의 저장 경계이며 표준 SCC member 순서/hash 및 전체 기능률은 미산정. 다음 IMPL-107 기존 Minimal ordered SCC 및 Complete import의 identifier/hash와 canonical order evidence 범위. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-105 WP05 canonical ordinary EquivalenceHash · SOURCE_EDITED_NOT_BUILT

부모 `d251540b67ff6a99852d3251fa7d06050664c0c4`. WP05 TYPEID/TW, OMG DDS-XTypes 1.3 §7.3.4.5. `adapters/dds_cdr/MinimalXcdr2Wire.hpp`, `adapters/dds_cdr/CompleteXcdr2Wire.hpp`에서 기존 canonical ordinary 본문 writer, 누적 budget 및 기존 MD5 14-byte truncation을 사용해 typed hash를 계산한다. Complete 수신 hash 확인 경로와 같은 블록 debit을 재사용한다. `adapters/dds_cdr/minimal_xcdr2_test.cpp`, `adapters/dds_cdr/complete_xcdr2_test.cpp`에 기존 고정 hash와 동일 결과 및 작업량 부족 fixture 추가·미실행. DCR-096 독립 검토 대기. 번호 22/87. 기능은 canonical ordinary root hash이며 SCC/member 관계와 수신 closure 증거는 별도, 전체 기능률 미산정. 다음 IMPL-106 TypeGraph/SCC 기존 graph owner·도달 정렬·용량의 미해결 경로. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-104 WP05 canonical strict XCDR2 serialization · SOURCE_EDITED_NOT_BUILT

부모 `7d18d013c68e130e5ff3bb6e4e3cac5e3dc119e7`. WP05 TW canonical, OMG DDS-XTypes 1.3 Annex B XCDR2 LE. `adapters/dds_cdr/MinimalXcdr2Wire.hpp`의 공유 Core 초기화에 strict Unicode 정책을 고정해 Minimal·Complete 및 기존 ordered SCC 바이트 경로에 동일하게 적용했다. `adapters/dds_cdr/CompleteXcdr2Wire.hpp`의 반복 설정을 제거하고 기존 순서, framing, no-encapsulation을 유지했다. `adapters/dds_cdr/minimal_xcdr2_test.cpp`에 supplementary scalar 재인코딩과 unpaired UTF-16 거부 fixture 추가·미실행. DCR-095 독립 검토 대기. 번호 21/87. 기능은 canonical writer/reader의 Unicode 정책 공통화이며 추가 profile·SCC 수신 증거·전체 기능률은 미산정. 다음 IMPL-105 기존 equivalence_hash_bytes의 ordinary canonical 입력을 typed 진입점으로 묶어 실제 wire/hash를 대조. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-103 WP05 Complete annotation edge evidence · SOURCE_EDITED_NOT_BUILT

부모 `b25768d8b8dc5ee805edd861ad2a656dd78124b6`. WP05 Complete ordinary evidence, R23-10/C02/C05 및 OMG DDS-XTypes 1.3 Annex B. `adapters/dds_cdr/CompleteXcdr2Wire.hpp`와 `adapters/dds_cdr/MinimalXcdr2Wire.hpp`에서 root 및 의존성 custom annotation edge의 대상이 CompleteAnnotationType인지 기존 카탈로그/누적 예산으로 확인한다. 기존 순수 canonical-only 경로와 native import 경계를 유지한다. `adapters/dds_cdr/complete_xcdr2_test.cpp`에 hash가 맞는 alias 대상 거부 및 실제 annotation evidence fixture 추가·미실행. DCR-094 독립 검토 대기. 번호 20/87. 기능은 custom annotation relation kind를 강화한 ordinary evidence이며 상세 parameter 검증 및 SCC/전체 기능률은 미산정. 다음 IMPL-104 두 canonical writer의 strict text 및 주석/컬렉션 정렬 parity를 대조하고 정규 출력 경계 보강. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-102 WP05 cumulative Minimal ordinary evidence · SOURCE_EDITED_NOT_BUILT

부모 `b101e402b7710b3de7a83b018488155d2a6cb8cd`. WP05 Minimal ordinary canonical evidence, R23-10/C05 및 OMG DDS-XTypes 1.3. `adapters/dds_cdr/MinimalXcdr2Wire.hpp`에서 root 읽기 뒤 closure validator의 잔여 작업량을 Core canonical root/의존성 쓰기, 비교, hash에 연결했다. 기존 Minimal projection/order/variant와 Core writer를 재사용했다. `adapters/dds_cdr/minimal_xcdr2_test.cpp`에 누적 부족으로 증거 발행 실패와 충분한 예산 성공 fixture 추가·미실행. DCR-093 독립 검토 대기. 번호 19/87. 기능은 ordinary Minimal 수신 증거의 누적 작업량이며 projection matrix, SCC 및 전체 기능률은 미산정. 다음 IMPL-103 Complete ordinary verifier의 canonical compare/closure 정확성 확인과 소스 보강. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-101 WP05 standalone TypeIdentifier edition · SOURCE_EDITED_NOT_BUILT

부모 `ff53efa827d0c5b4b1cd1cb699c7d8a3ca09bd6d`. WP05 TYPEID/S06, OMG DDS-XTypes 1.3 PDF Annex B와 20190301 machine IDL. `adapters/dds_cdr/TypeIdentifierWireExtent.hpp`, `adapters/dds_cdr/MinimalXcdr2Wire.hpp`, `adapters/dds_cdr/CompleteXcdr2Wire.hpp`에 공유 standalone TypeIdentifier shape/domain 검사를 연결하고 Minimal 인코딩 진입점을 추가했다. 기존 PDF 기본 호출은 유지하고 명시 판본은 Int8/UInt8을 제한한다. Core·wire DTO·객체 그래프에 손대지 않았다. `adapters/dds_cdr/complete_xcdr2_test.cpp`에 04/0c 바이트, 판본과 standalone nil/domain 거부 fixture 추가·미실행. DCR-092 독립 검토 대기. 번호 18/87. 기능은 현재 variant의 standalone wire syntax 및 일부 판본 차이이며 전체 edition matrix/SCC group/TypeInformation은 미완, 전체 기능률 미산정. 다음 IMPL-102 `MinimalTypeObject.hpp` projection 및 `MinimalXcdr2Wire.hpp` ordinary proof의 누적 작업량/표준 순서 대조. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-100 WP07 shared scalar execution and print · PARTIAL/IN_PROGRESS

부모 `85320c4be6c71213d1819cb263a5d0f7e8ac3945`. WP07 STAT/DYN/SIZE/TXT. `adapters/dds_cdr/ScalarPrint.hpp`의 locale-independent Boolean/정수 token으로 양쪽 print_data를 연결했다. `adapters/dds_cdr/DynamicCodec.hpp`과 `adapters/dds_cdr/StaticScalarCodec.hpp`의 typed scalar read/write를 재사용하고 pinned Core 크기 산술로 계산한다. `adapters/dds_cdr/DynamicTypeSupport.hpp`는 동일 layout의 root read를 사용한다. `adapters/dds_cdr/CMakeLists.txt`, `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`에 독립 static leaf와 Int64 min 크기/bytes/print·cap 실패 보존 fixture 추가·미실행. DCR-091 독립 검토 대기. 번호 17/87. 기능은 기본 scalar와 정수/Boolean 출력까지이며 compound 공용 print_data, XML/JSON 개체, 일반 직렬화는 PARTIAL. 전체 기능률 미산정. 다음 IMPL-101 TypeIdentifierWireExtent.hpp 및 OrdinaryLeafIdentifierMapping.hpp의 1.3 edition/context 지원 공백. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-099 WP07 static optional atomic publication · SOURCE_EDITED_NOT_BUILT

부모 `489cddcfcd20f7a81b987c2a9fef22a7ba22a613`. WP07 STAT, OMG DDS-XTypes 1.3 XCDR2 PLAIN optional 일부. `adapters/dds_cdr/StaticFinalStructCodec.hpp`의 기존 typed FINAL 경로에 검토 고정 scalar의 std::optional을 연결했다. presence·body 정렬은 pinned Core를 재사용하고 exact extent 및 후속 필드까지 확인한 뒤 후보를 noexcept 발행한다. `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`에 presence/absence wire, malformed tail 값 보존 및 XCDR1 unsupported fixture 추가·미실행. DCR-090 독립 검토 대기. 번호 16/87. 구현 범위는 XCDR2 PLAIN 고정 scalar optional과 비상속 typed target이다. XCDR1 optional·일반 allocator·union/map 및 전체 기능률은 미산정. 다음 IMPL-100 기존 정적/동적 Core 연계의 공용 sample sizing과 범위가 증명된 print_data. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-098 WP07 static fixed FINAL structure · PARTIAL/IN_PROGRESS

부모 `f88105e8b18ed585c3b218aedba5e5a3ca292997`. WP07 STAT, OMG DDS-XTypes 1.3 bare FINAL 구조체 일부. `adapters/dds_cdr/StaticFinalStructCodec.hpp`에서 명시 C++ field descriptor의 선언 순서, 기존 reviewed scalar trait와 Core alignment를 사용해 direct encode·exact decode를 연결했다. 독립 후보에 읽고 전량 확인 후 noexcept 할당한다. `adapters/dds_cdr/CMakeLists.txt`에 leaf header 추가, `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`에 XCDR1/2 16/12 bytes와 오류 시 보존 fixture 추가·미실행. DCR-089 독립 검토 대기. 번호 15/87. 기능은 필수 고정 leaf의 비상속 FINAL 구조체이며 098의 union/map/general composite는 PARTIAL. 전체 기능률 미산정. 다음 IMPL-099 StaticFinalStructCodec의 제한된 optional fixed field와 atomic candidate. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-097 WP07 direct static text and collection reuse · PARTIAL/IN_PROGRESS

부모 `18466a12ec7a79d10ae4830d9794632b5a7e822c`. WP07 STAT 및 OMG DDS-XTypes 1.3 bare. `adapters/dds_cdr/StaticTextCodec.hpp`에서 기본 할당자 String8/16, strict UTF, 명시 unit cap, pinned Core sizing과 exact decode candidate 후 swap을 연결했다. `adapters/dds_cdr/CMakeLists.txt`에 static leaf 헤더만 추가했으며 기존 Int32/Boolean XCDR2 배열/시퀀스 경로를 재사용 대상으로 유지한다. `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`에 독립 UTF wire 및 오류 시 값 보존 fixture 추가·미실행. DCR-088 독립 검토 대기. 번호 14/87. 기능은 기본 할당자 text 두 종류와 기존 한정 primitive collections이며 일반 collection 및 allocator-aware 공통 엔진은 남아 IMPL-097 전체 범위는 부분 상태다. 전체 기능률 미산정. 다음 IMPL-098 정적 구조체/union/map typed traits, compound 중 독립 고정 구조부터. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-096 WP07 direct static numeric scalar · SOURCE_EDITED_NOT_BUILT

부모 `93e207814886fba1e51dda4fa4dd1098f182fa78`. WP07 STAT, OMG DDS-XTypes 1.3 bare. `adapters/dds_cdr/StaticScalarCodec.hpp`가 기존 bool 전용 경로에 더해 fixed-width 정수 8종과 ABI가 확인되는 IEEE float/double을 직접 Core로 처리한다. 기존 후보 디코딩·출력 alias 검사·budget을 재사용한다. `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`에 XCDR1/2 LE/BE의 Int64와 binary32 golden, malformed 시 값 보존 및 char16_t 미지원 fixture 추가·미실행. DCR-087 독립 검토 대기. 번호 13/87. 기능은 bool/정수/검토 float/double이며 문자·Binary128·enum/bitmask의 정적 의미 trait, container/compound, 전체 기능률은 미산정. 다음 IMPL-097 static string/collection Core direct 후보, resource/allocator publication. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-095 WP07 framed size and representation · SOURCE_EDITED_NOT_BUILT

부모 `4295547682eacdf1e120be47a9252944fab23234`. WP07 SIZE/DYN, OMG DDS-XTypes 1.3 Table 39/60 및 pinned Core. `adapters/dds_cdr/DynamicTypeSupport.hpp`에서 framed 실제 크기와 선언 최대를 Core CdrSizeCalculator framing으로 계산하고 TX writer와 공유한다. Table 60의 RX는 padding=0이어도 전체 4-byte 정렬이 필요하다. `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`에 XCDR2 Boolean의 07/11 ID와 8/5 bytes, 없는 padding의 실패·consumed 보존 fixture 추가·미실행. DCR-086 독립 검토 대기. 번호 12/87. 승인된 두 컨텍스트의 framed 크기·representation 검사이며 Rtps25·독립 StandaloneXcdr 및 전체 기능률은 미산정. 다음 IMPL-096 `StaticScalarCodec.hpp` 지원 기본 C++ trait 확장, direct Core와 기존 bool/int32 경로 유지. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-094 WP07 key proof and runtime cap · SOURCE_EDITED_NOT_BUILT

부모 `af9d60d3fcfd295e9f8d1b360d9be426bd339719`. WP07 SIZE/IR, OMG DDS-XTypes 1.3 §7.6.8. `adapters/dds_cdr/CanonicalKeyProjection.hpp`의 immutable canonical schema 최대와 runtime key scratch cap을 분리했다. 가변 key는 같은 read binding을 두 번 순회하고 Core calculator로 실제 길이만큼 예약한다. 고정 key는 기존 exact 최대를 재사용하고 모든 경로에서 실제 wire parity 후 digest를 발행한다. `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`에 schema 28/runtime cap 16 성공·초과 시 이전 hash 보존 fixture 추가·미실행. DCR-085 독립 검토 대기. 번호 11/87. 기능은 기존 canonical fixed/nested/bounded text 경로의 최대·실행 제한 분리이며 threshold-only/unbounded/collections는 미완, 전체 기능률 미산정. 다음 IMPL-095 `DynamicTypeSupport`의 framing admission과 정확한 representation capability 검증. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-093 WP07 bounded variable canonical keys · SOURCE_EDITED_NOT_BUILT

부모 `e99013385aad791de1aae0a9977592246c569fd4`. WP07 IR/SIZE, OMG DDS-XTypes 1.3 §7.6.8. `adapters/dds_cdr/CanonicalKeyProjection.hpp`에서 표현 가능한 bounded String8/16 선택 leaf를 기존 canonical BE leaf plan과 Core 크기 산술로 처리한다. 최대 schema 길이로 모드를 고르고 실제 wire 길이를 digest에 전달한다. `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`에 실제 16-byte 표본과 최대 28-byte schema의 MD5 fixture 추가·미실행. DCR-084 독립 검토 대기. 번호 10/87. 기능은 유한 text 선택 leaf와 기존 fixed/nested 구조이며 variable collection/unbounded proof 및 실행 cap 분리는 남음. 전체 기능률 미산정. 다음 IMPL-094 BoundKeyHash의 runtime byte cap과 immutable schema maximum 분리. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-092 WP07 nested canonical keys · SOURCE_EDITED_NOT_BUILT

부모 `cc5954e5855ee9e5975b364bc06285d243df45fe`. WP07 IR/SIZE, OMG DDS-XTypes 1.3 §7.6.8. `adapters/dds_cdr/CanonicalKeyProjection.hpp`에서 mandatory nested 구조를 깊이별 MemberId 오름차순으로 lowering하고 nested key가 없으면 모든 멤버를 투영한다. ValueLayout/SerializationIR alias와 ConstBoundAccess::resolve_child, 기존 Core BE 정렬/KeyHash를 재사용했다. `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`에 순서·nested fallback·4-byte alignment와 독립 8-byte 기대값 fixture 추가·미실행. DCR-083 독립 검토 대기. 번호 9/87. 실제 범위는 비상속 nested 구조와 기존 fixed primitive leaf이며 optional/external/union/collection/variable key 미완, 전체 기능률 미산정. 다음 IMPL-093 `CanonicalKeyProjection`의 bounded variable key와 actual size probe. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-091 WP07 bitset wire admission · PARTIAL/IN_PROGRESS

부모 `15b63ede4132bb8a4b9f60c41b1b7617e2780dd9`. WP07 IR/DYN T11, S06. [OMG DDS-XTypes 1.3](https://www.omg.org/spec/DDS-XTypes/1.3/)의 TypeObject bitfield metadata, 기존 ValueLayout의 native bit holder 및 pinned Core를 대조했다. 두 버전의 sample holder packing·alignment를 확정할 근거를 확보하지 못해 `adapters/dds_cdr/DynamicCodec.hpp`의 WirePlan이 Bitset에 명시적 Unsupported로 응답하도록 했고, native IR을 그대로 유지했다. `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`에 root/nested Boolean holder 및 출력 보존 fixture 추가·미실행. DCR-082 독립 검토 대기. 번호 8/87 도달, Bitset sample wire 구현 완료 0이며 IMPL-091은 PARTIAL/IN_PROGRESS. 전체 기능률은 미산정. 다음 독립 IMPL-092 `CanonicalKeyProjection`의 nested FINAL structure 및 MemberId order, normative key selection. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-090 WP07 wire plan uses shared IR · SOURCE_EDITED_NOT_BUILT

부모 `b70ce7ce28c2b71b5e85428056d9b14aee8672fb`. WP07 IR/DYN/SIZE, OMG DDS-XTypes 1.3 기존 bare profile. `adapters/dds_cdr/DynamicCodec.hpp`의 WirePlan::compile이 SerializationIR normalized root/edge 및 opcode를 사용하고 `adapters/dds_cdr/DynamicTypeSupport.hpp`의 graph TX/RX가 같은 IR을 공유한다. 각 표현·수신 계획, Core GraphSizer/Writer/Reader 및 narrow static/wire leaf 계약을 유지한다. `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`에 alias IR/plan identity와 직접 BE 4-byte roundtrip fixture 추가·미실행. DCR-081 독립 검토 대기. 배치 7/87. 기능은 기존 native graph의 공통 IR→WirePlan 경로이며 WireSchema 기반 lowering, 일반 IR 실행 및 static/key/TXT 연계는 미완. 전체 기능률 미산정. 다음 IMPL-091 Bitset: ValueLayout bitfield holders와 근거가 확인된 Core wire alignment/profile. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-089 WP07 native serialization IR lowering · SOURCE_EDITED_NOT_BUILT

부모 `f060995e98fc78daaaf87874b4c07530dba59d93`. WP07 IR/DYN 및 WP02 기존 single-arena provenance, OMG DDS-XTypes 1.3 모델 종류. `include/dds/xtypes/detail/SerializationIR.hpp`에서 immutable native sample lowering 구현. ValueLayout을 보존하고 node 종류/해소 index만 보유하며, 그래프 재귀 edge와 선언 alias를 유지한다. bounded alias path compression과 실패 시 out 보존을 정적으로 검토했다. `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`에 alias-chain provenance와 budget failure fixture 추가·미실행. DCR-080 독립 검토 대기. 배치 6/87. 기능은 기존 NativeData layout에서 native sample IR 생성까지이며 wire-evidence source, canonical key 및 일반 실행기 연동은 미완. 전체 기능률 미산정. 다음 IMPL-090 WirePlan::compile의 중복 alias 해소를 동일 SerializationIR로 교체하고 정적 경계 보존. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-088 WP07 proven recursive growth · SOURCE_EDITED_NOT_BUILT

부모 `8aad74d4219a224ac0fb0ad3ac91f05b2fdaa8a1`. WP07 SIZE/DYN, OMG DDS-XTypes 1.3 및 DCR-013. `adapters/dds_cdr/DynamicCodec.hpp` GraphMaximum에서 XCDR1 bare PLAIN의 단일 필수 필드/nonprimitive sequence 루트 순환을 증명한다. count=0 종결, count=1 반복의 양의 성장, 누적 길이 필드 부재를 Core framing과 대조. 기타 순환에는 활성 경로와 OperationBudget으로 Unknown 또는 기존 오류를 유지한다. `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`에 XCDR1 Unbounded/XCDR2 Unknown 동일 구조·동일 실행 cap fixture 추가·미실행. DCR-079 독립 검토 대기. 배치 5/87. 기능은 지정된 XCDR1 루트 순환 증명이며 일반 SCC/다중 분기·길이 프레임의 최대 및 전체 기능률은 미산정. 다음 IMPL-089 ValueLayout → immutable SerializationIR lowering, 기존 WirePlan 경계 대조. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-087 WP07 finite map maximum · SOURCE_EDITED_NOT_BUILT

부모 `69453021bf3833fb44e650d782978f8bd30a00a3`. WP07 SIZE/DYN, OMG DDS-XTypes 1.3 bare. `adapters/dds_cdr/DynamicCodec.hpp` GraphMaximum map에서 유한 선언 count와 좁은 정수 key domain을 결합하고, bounded text는 동일 최대 길이의 유효 ASCII witness를 충분히 구할 수 있는 경우만 증명한다. 기존 ValueLayout, pinned Core CollectionCodec/GraphSizer의 count·printed/counted DHEADER, 하위 value proof/예산을 재사용했다. `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`에 printed/counted 실제 81/85 bytes, UInt8 domain 256개의 516-byte fixture 추가·미실행. DCR-078 독립 검토 대기. 배치 4/87. 기능은 현재 map key whitelist, 증명 가능한 value 및 세 framing 경로의 유한 map에 한정된다. 문자 key 혼합 길이, 비정확 상태 및 전체 기능률 미산정. 다음 IMPL-088 GraphMaximum::node의 declared Unbounded와 reachable recursive 경로 구분. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-086 WP07 reachable union maximum · SOURCE_EDITED_NOT_BUILT

부모 `ce350d145aef37cb2df15b347d66c6bca6923014`. WP07 SIZE/DYN과 WP02 TypeArena의 기존 case authority, OMG DDS-XTypes 1.3 XCDR1/XCDR2 bare. `UnionCases.hpp` 및 `TypeArena.hpp`로 immutable base-first 도달성 재사용, `adapters/dds_cdr/DynamicCodec.hpp`에서 동일 alignment 상태의 도달 branch 최댓값과 Core mutable discriminator/member 및 sentinel/DHEADER를 정적 대조. 도달 branch의 하위 최대가 미증명이면 Unknown. `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`에 세 extensibility와 두 버전의 포화/비활성, Boolean domain coverage fixture 추가·미실행. DCR-077 독립 검토 대기. 배치 3/87. 기능은 지원 bare union 3×2 조합 중 discriminator와 모든 도달 branch를 증명 가능한 경우이며 map/재귀 및 전체 기능률은 미산정. 다음 IMPL-087 GraphMaximum의 map key cardinality 및 Core printed/counted framing. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-085 WP07 optional member maximum · SOURCE_EDITED_NOT_BUILT

부모 `9733a1900f7b8904b93ae3eabb390e9fefb083b4`. WP07 SIZE/DYN, OMG DDS-XTypes 1.3 XCDR1/XCDR2 bare optional 구조체. `adapters/dds_cdr/DynamicCodec.hpp`의 GraphMaximum에서 XCDR1 PLAIN은 독립 payload 원점과 길이별 parameter header, XCDR2는 presence와 body, MUTABLE은 기존 present member 경로를 사용한다. GraphSizer/GraphWriter와 고정 Core length/header를 정적으로 대조했다. 0-byte XCDR1 PLAIN present는 Unknown. `adapters/dds_cdr/native_final_aggregate_codec_test.cpp` 기존 FINAL/MUTABLE 두 버전 fixture에 actual wire의 12/20 bytes와 부재 비교 추가·미실행. DCR-076 독립 검토 대기. 배치 2/87. 기능은 하위 최대 증명이 되는 구조체 optional의 두 bare profile까지이며 union/map/재귀 및 전체 기능률은 미산정. 다음 IMPL-086 GraphMaximum과 GraphWriter::write_union의 branch 도달성과 헤더 프레이밍. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-084 WP07 bounded compound sequence maximum · SOURCE_EDITED_NOT_BUILT

부모 `9083b66faa7b516fca52f3db9b7a8af78ab086c0`. WP07 SIZE/DYN, OMG DDS-XTypes 1.3 XCDR1 및 XCDR2 bare. `adapters/dds_cdr/DynamicCodec.hpp`의 GraphMaximum에서 유한 복합 sequence 선언 count로 현재 증명 가능한 원소의 최대 끝 오프셋을 반복한다. pinned Core count/정렬/DHEADER와 기존 하위 증명/예산을 재사용한다. XCDR1 count 및 XCDR2 count+DHEADER 경로를 정적으로 대조했다. `adapters/dds_cdr/native_final_aggregate_codec_test.cpp`에 String8 원소 포화 witness, 65/69 bytes, 실행 cap과 선언의 독립 fixture 추가·미실행. DCR-075 독립 검토 대기. 배치 1/87. 기능은 유한 복합 sequence에서 기존 하위 증명이 되는 조합과 두 bare profile에 한정되며 optional/union/map/재귀를 포함한 전체 기능률은 미산정. 다음 IMPL-085 `GraphMaximum::node`의 optional present/absent와 `GraphSizer::optional` 대조. 계정 잔여량 직접 조회 불가. configure/build/compile/test/vendor/perf/fuzz/CI 실행 없음.

## 2026-12-13 — IMPL-083 WP07 bounded text and primitive sequence maximum · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `d8b7f9670f2e354734725febfcbb2f135f6106bb`. GraphMaximum에서 immutable ValueLayout 선언 bound 기반 String8/String16 및 primitive Sequence maximum proof 추가. 고정 Core f9363e7의 CdrSizeCalculator::string/wstring/sequence checked 산술 재사용, 실행 max_bytes/max_elements와 분리. 유한 선언 bound가 wire length에 맞지 않거나 unbounded이면 Unknown, size_t 산술 초과는 LimitExceeded. 한글 주석 추가, XCDR1/2 Int64 sequence 및 String8/16 cap 독립 fixture 작성·미실행. DCR-074: bare 최대값 증명만 확장; 복합 sequence/map/optional/union/recursive 및 general IR/KeyProjection, static/TXT 잔여. 다음 구체 작업: bounded nonprimitive sequence/optional 최대값의 framing과 alignment/attainability 검토 후 구현, 또는 독립 WP08 parser 진행. 컴파일/시험/CI 미실행. 계정/Codex 한도 조회 불가; 로컬 작업트리 없이 GitHub API에서 원격 배치 저장.

## 2026-12-13 — IMPL-082 WP07 source consistency fixes and explicit remaining gates · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `e8ead8bbf4327f03bcf85bd9c9ad2978ccd26c5e`. source-only API 대조에서 Xcdr2Codec 직접 include, 기존 XCDR1 enum/bitmask fixture 기대값, framing option default, consumed alias guard, RTPS 1.3 zero padding 확인, maximum proof facade/fixture 보완. IMPL-065~082의 원격 source batch 완료. WP07 전체 closure 아님: general WireSchema/IR + conversion execution, variable/recursive max proof, Unknown default candidate, Bitset wire, RTPS2.5/standalone framing, external direct, key nested/variable, generated composite static/TXT 및 vendor parity/CI 미완. DCR-073, 별도 독립 리뷰 필요. 다음 작업 WP07 잔여 범위 및 WP08 TypeParser. 컴파일/시험/CI 미실행.

## 2026-12-13 — IMPL-081 WP07 independent reviewed static scalar codec · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `3fc982077421b24d86b5580e3b3cc4161140946c`. StaticScalarCodec: reviewed bool/int32_t only, XCDR1/2, exact size, atomic encode, bare exact/prefix decode, no-throw assignment 및 input/output overlap gate. static staging allowlist에 header/Common 추가. arbitrary T는 Unsupported; generated compound static / allocator publication / framed static / static key parity 미완. DCR-072. 컴파일/시험/CI 미실행.

## 2026-12-13 — IMPL-080 WP07 immutable bound key hash execution · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `2288e3cd7000a884a60592aea693a63711b7e47e`. BoundKeyHash: projection/layout identity 검증, immutable maximum, Core canonical PLAIN_CDR2 BE 및 기존 finish_key_hash, schema max <=16 padding / >16 MD5. keyless Precondition, 16/17 byte fixture 및 MemberId order. DCR-071. variable/compound key proof 미완. 컴파일/시험/CI 미실행.

## 2026-12-13 — IMPL-079 WP07 canonical fixed-key projection · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `5d4dced406fe15d06f502d01ad23c4be71a7caf6`. CanonicalKeyProjection: 동일 ValueLayout provenance, flat primitive key만 canonical MemberId order 및 PLAIN_CDR2 BE proof로 lower. keyless 상태 별도. optional/external/nonserialized, inheritance, nested/variable key는 Unsupported. DCR-070. 일반 KeyProjection/IR 및 witness proof 미완. 컴파일/시험/CI 미실행.

## 2026-12-13 — IMPL-078 WP07 exact writer bare prefix and span preflight · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `66d4c12d3961d67099bd4c4aeae75644e33bda92`. graph bare prefix는 known writer schema에서 실제 소비 위치를 stage commit 성공 후 발행, zero-length progress 거부, exact path trailing rejection 유지. framed extent 및 consumed sentinel fixture. span output은 exact size preflight + atomic copy; Core external write 미지원이므로 zero-copy direct로 주장하지 않음. DCR-069. 컴파일/시험/CI 미실행.

## 2026-12-13 — IMPL-077 WP07 explicit four-octet frame binding · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `f773716f6be3ba034c4db70678491ebae5805f34`. TX/RX SampleFraming 독립 opt-in, Core Table60 / Table39FourOctet 구별, root encoding/version/endian 확인, Core inspect/write/finish 재사용, transport extent 명시 framed prefix 및 exact. RTPS 2.5와 standalone XCDR header는 Unsupported로 유지. body scratch copy 비용 존재. DCR-068. 컴파일/시험/CI 미실행.

## 2026-12-13 — IMPL-076 WP07 fixed schema maximum proof · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `78bf57cf236950478dc13357d9e0f005b1283704`. GraphMaximum: deterministic fixed scalar/array/required struct 크기 증명. XCDR1 origin/XCDR2 delimiter, mutable header Core calculator 재사용. 가변·optional·union은 Unknown, budget/overflow는 별도 오류, 실행 max_bytes는 schema 최대값으로 사용하지 않음. DCR-067. 가변/재귀 proof와 general IR 미완. 컴파일/시험/CI 미실행.

## 2026-12-13 — IMPL-075 WP07 exact graph size via Core calculator · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `8288a2b657a39509210ccad8492df53c7b494071`. GraphSizer: actual sample traversal, Core CdrSizeCalculator, collection/aggregate/optional/union/map framing 및 XCDR1 local origin. graph size scratch 제거, optional payload scratch 제거, TX exact reserve + size parity guard. DCR-066: 추가 값 순회/문자열 복사 비용, maximum proof 별도. 컴파일/시험/CI 미실행.

## 2026-12-13 — IMPL-074 WP07 XCDR1 enumerated scalar admission · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `97cb009093466be219122b301cccf2b1b9aeef14`. OMG DDS-XTypes 1.3 §7.4.1.1.3 Tables 32–33 원문 근거로 XCDR1 enum/bitmask scalar 제한 해제. 고정 Core ValueCodec 및 native validation 재사용. graph collection은 개별 scalar 경로 유지; Bitset은 1.3 wire 규칙 확인 전 Unsupported. DCR-065. 컴파일/시험/CI 미실행.

## 2026-12-13 — IMPL-073 WP07 shared contiguous primitive block execution · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `3adb511f7231789e8f23eade668211ae526c027f`. PrimitiveBlockCodec 공통 callback으로 기존 narrow와 graph primitive Array/Sequence TX/RX 통합, direct typed block read/fill, Float128 canonical 전용 호출, count probe 후 prefix 소비. Enum/Bitmask nonprimitive는 scalar callback 유지(상위 bit/enum domain). byte parity fixture. DCR-064: 실제 throughput/allocator 검증 미실행, enum/bitmask XCDR1 및 size proof 후속. 컴파일/시험/CI 미실행.

## 2026-12-13 — IMPL-072 WP07 map graph TX/RX with explicit collection profiles · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `75f1d69b27f4a0c48af4870032dff2aafa47da8c`. Map key/value scalar 및 compound child graph callbacks, Core printed/count/primitive classification, explicit independent TX/RX profile, target candidate reset 및 unique insert, duplicate rollback fixture. DCR-063: native key domain 정수/String8/16만, unknown compound defaults 및 sorted-index performance review, profile auto-detect 없음. 다음 primitive bulk 및 enum/bitmask. 컴파일/시험/CI 미실행.

## 2026-12-13 — IMPL-071 WP07 union graph TX/RX · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `7f2885c6c08d830800a20676fdce1b382e6801dc`. FINAL/APPENDABLE union discriminator+active branch/no-match, MUTABLE Core sized union and indexed reader, 명시 ReserveZero source policy와 ID0 충돌 거부, NativeData UnionCases 공유, Decode 전용 scalar default bypass 및 stage seal 유지. both-version fixture. DCR-062: 1.3 discriminator ID 불명확성 때문에 ReserveZero 명시 경로만, compound unknown defaults/evolution/byte parity 남음. 다음 Map. 컴파일/시험/CI 미실행.

## 2026-12-13 — IMPL-070 WP07 MUTABLE structure parameter-list graph execution · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `2e8268dde3d5bc51148e75f5eb9fb854e0d8973f`. Core compact/sized member, XCDR1 sentinel, XCDR2 outer DHEADER, optional omission, required IDs precompiled, Core read_mutable duplicate/MU/extent 검사, absent staged clear. key MU mapping 후보. XCDR2 literal golden 및 XCDR1/2 rollback fixture. DCR-061: exact known-schema required list, evolution/default conversion 및 LC5–7 optimization/ID policy 후속. 다음 Union. 컴파일/시험/CI 미실행.

## 2026-12-13 — IMPL-069 WP07 optional PLAIN/DELIMITED encoding · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `84a6ccb36a704ccd1752c4e010b900dd07279f51`. XCDR1 optional PID/length/local origin via Core optional API (present body scratch exact length), XCDR2 presence via Core, absent RX clears prior staged field, both endian profile path, malformed rollback fixture. Zero-length present XCDR1 unsupported because Core length=0 means absent; scratch cost until size proof; mutable optional omission next. DCR-060. 컴파일/시험/CI 미실행.

## 2026-12-13 — IMPL-068 WP07 APPENDABLE exact graph framing · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `b948a6bb6a22b954e190f641a126b1633e7a0aa9`. XCDR1 APPENDABLE plain 및 XCDR2 delimited Core AggregateCodec TX/RX 연결. 동일 schema RX에서 DHEADER 내 미소진 tail 거부, 진화 skip은 ConversionPlan 후속. XCDR1/XCDR2 little-endian literal golden 및 tail rollback fixture. DCR-059. 상속 base별 framing 규칙 독립 검토 잔여. 다음 Optional. 컴파일/시험/CI 미실행.

## 2026-12-13 — IMPL-067 WP07 graph RX FINAL and collections · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `c186f96adde457fcc5d2f9ab95e1274b226f70a2`. GraphReader Core count probe/CollectionCodec read, bounded staging scalar/child access, exact extent+seal/commit, explicit independent RX bind and map profile, DynamicSupportOptions.graph opt-in, bind-time unsupported shape admission, malformed rollback fixture. Unknown defaults on growth and complete graph shape/maximum-size proofs remain. DCR-058. 다음 APPENDABLE/optional/mutable. 컴파일/시험/CI 미실행.

## 2026-12-13 — IMPL-066 WP07 graph TX FINAL and arrays/sequences · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `5df1c3c58a7a9992217f2678ff1a1323e6c8abfd`. GraphWriter의 실제 ConstBoundAccess member/child/collection 순회, Core AggregateCodec/CollectionCodec framing, 기존 scalar codec 공유, FINAL/Array/Sequence TX 및 nonprimitive string collection golden fixture. 명시 graph bind 및 atomic output. size는 임시 동일 writer 실행이며 non-serializing size proof 미완. stack 32 및 누적 budget cap. Map/Union/Optional/APPENDABLE/MUTABLE TX와 RX 후속. DCR-057. 컴파일/시험/CI 미실행.

## 2026-12-13 — IMPL-065 WP07 immutable wire graph planning · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `89b6962987b7230a38cf64ee21ecd6191409ca17`. 기존 ValueLayout/TypeArena provenance 기반 WirePlan node table, alias 해소, aggregate extensibility/MemberId/flags, collection bound/primitive classification, 명시 Map profile 및 기존 PrimitiveWirePlan leaf 재사용. 실행 연결 및 size proof는 후속. XCDR1 enum/bitmask, Bitset 및 external/try_construct 변환 미허용(후속 normative/implementation gate). DCR-056: 승인 IR/plan의 concrete layout-index preview이며 별도 타입 모델 아님. 다음 IMPL-066 graph TX. 컴파일/시험/CI 미실행.

## 2026-12-13 — IMPL-064 WP04 affected-container append journal and local erase · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `28cf3ebbcc0b6e295fc328fca3c812f3c5abf590`. AppendJournal로 compound Sequence grow/Optional compound create/Map compound insert의 tail rollback 및 live count 복원, Sequence shrink preflight 후 no-allocation, Map erase 모든 비용 선차감 + no-throw Field relocation, same-branch discriminator 직접 교체. 실패 시 logical value/기존 ID/revision 유지, capacity 증가는 실제 owner 장부에 남음. DCR-055: 미발행 신규 ID 재사용 가능, 공개 ID 미재사용. 범용 Clear/complex copy/cross-branch union/explicit stage는 전체 후보 복제 유지; Map key reservation/PSM identity/표준 parity/decoder semantic 검증 잔여. allocation-failure fixture 작성·미실행. IMPL-053~064 소스 배치 반영 완료, WP04 최종 완료 아님. configure/compile/test/CI 미실행.

## 2026-12-13 — IMPL-063 WP04 staged verification and decode publication · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `b93ac3c05d0d6de8296468f39281f3195bb3c03a`. StagedWrite verify/commit_checked, budget 기반 candidate required/union/extent/child provenance/Map permutation 검증, verified 이후 mutation 금지, private decoder seal에 동일 검증 연계(3곳). 기존 Edit commit의 no-allocation 호환 경로는 유지; decoder exact wire 검사는 기존 codec 책임. DCR-054: full candidate 복제 유지, Map 정렬/중복 semantic 및 향후 generalized wire decode 검증 보완 필요. fixture 작성 미실행. configure/compile/test/CI 미실행.

## 2026-12-13 — IMPL-062 WP04 loan authority and phase lifecycle · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `4fa2bfba622ac3bd46238005333493f36ab2806d`. LoanLease phase Active/Suspended/Revoked/Returned, full token provenance, 실제 parent chain 검증, read-only 승격 차단, suspended parent 직계 반환 및 ancestor 회수 시 예약 정리. 이동/회수/다른 root fixture, 이전 fixture의 중복 optional_addr 선언 수정. DCR-053: phase는 native API, Map key reservation/PSM public identity 및 destructor cleanup 비용 검토 후속. configure/compile/test/CI 미실행.

## 2026-12-13 — IMPL-061 WP04 native value equality · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `4d98d436727210f9cd5f1b4f9863fa3a42b24567`. NativeData equals exact 선언 snapshot, typed holder vector/문자열/구조체/Union discriminator/Optional presence/Bitset/Map sorted key 순회/복합 컬렉션 비교; registry ID와 삽입 순서 무관, owner scratch 및 cumulative budget, 실패 시 bool out 보존. DCR-052: numeric floating equality(NaN unequal, signed zero equal), unordered Map 제품 정책, required 누락 default 동치의 imported representation 및 cross-type/PSM parity는 후속 검토. fixture 작성·미실행. 다음 LoanLease. configure/compile/test/CI 미실행.

## 2026-12-13 — IMPL-060 WP04 exact-snapshot compound copy and loan clone · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `8c4a671741ebbe35e142f23f32e69649cbb81cfd`. read_complex_copy/write_complex_copy/LoanLease clone, 동일 Arena/metadata/declared snapshot 검증, 독립 layout의 NodeId 재매핑, typed block 및 flat compound subtree BFS 복제, 자식 ID 재발급, 기존 후손 tombstone, 부재 Optional의 default 없는 명시 copy, root/loan authority 및 원자 후보. DCR-051: assignability cross-type, absent map/append complex copy, map reservation/PSM, journal 후속. layout remap 선형 비용 및 전체 후보 peak 미최적화. fixture 작성·미실행. 다음 IMPL-061 equality. configure/compile/test/CI 미실행.

## 2026-12-13 — IMPL-059 WP04 clear value/all/nonkey candidate execution · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `7cbc84dd687669981746e96b36db839c33724172`. ClearMode root/loan/stage, scalar/enum-first/default, typed/text array reset, sequence 전체 empty 및 index default, Map clear/entry erase, bitset zero, Union discriminator/branch, optional absence, 반복 subtree key projection 보존. 같은 owner 전체 후보로 원자화, map erase candidate 공통화. DCR-050: sequence 개별 clear default 및 map 개별 erase native 정책, non_serialized/Union key projection 세부 표준 리뷰, journal 미완. fixture 작성·미실행. 다음 IMPL-060 copy. configure/compile/test/CI 미실행.

## 2026-12-13 — IMPL-058 WP04 optional presence and explicit default materialization · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `4c9a41a295d80dac2c217da8e60ec4d8f9f312e0`. optional_present/ensure_optional root/loan/stage, 부재 조회 비변경, 멱등 생성, underlying alias/type default로 명시 engage, 기존 scalar helper 원자 쓰기 및 compound 후보 생성, 기존 erase/reclaim 재사용. field default helper 공통화. DCR-049: optional 명시 기본값 생성은 native preview, implicit PSM 예약/compound copy/journal 미완. fixture 작성·미실행. 다음 clear. configure/compile/test/CI 미실행.

## 2026-12-13 — IMPL-057 WP04 bitmask flag access and native bitfield initialization · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `707492c541444ab91d85da12532aadf196fc9bd7`. Bitmask holder bound 내 flag read/write/name lookup/named-set count, unnamed bit 보존, root/loan/stage 상대 scalar 경로 재사용. native BitfieldInitialValues 별도 생성 API, 동일 owner scratch 실제 instance/position duplicate 검사 및 원본 보존. DCR-048: native 위치 확장, Bitset MemberId 및 PSM mapping, absent compound prefix 생성/bitfield lookup 최적화 미완. fixture 작성·미실행. 다음 Optional lifecycle. configure/compile/test/CI 미실행.

## 2026-12-13 — IMPL-056 WP04 explicit Union branch transaction · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `57f5d1e30441a30d197786a928336b66af74548f`. root/loan/bound active member 조회, explicit discriminator+scalar branch write의 일치 검증 및 same-owner 후보 발행, stage atomic branch write/poison, 명시 값은 Unknown default 미요구. IMPL-055의 if-init 변수 이름 충돌 소스 수정. DCR-047: PSM discriminator ID와 implicit inactive branch selection, compound branch copy/decoder deferred validation 별도. fixture 작성·미실행. 다음 IMPL-057 Bitmask/Bitset. configure/compile/test/CI 미실행.

## 2026-12-13 — IMPL-055 WP04 map key lexical codec and ordered lookup index · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `f9b35709c33e8e9f221c4dbb06a5c1f1f4f5ff6e`. canonical signed/unsigned decimal, UTF8/UTF16 무손실 parse/format 및 alias validation, key ordinal sorted index (기존 삽입 순서 fields 유지), bounded binary search, insert/erase/clone/reclaim owner 회계. DCR-046: 인덱스 삽입/삭제 O(n), reserve 실패 시 capacity 변화 가능, Map key reservation 및 generated PSM ID 아직 미완. fixture 작성·미실행. 다음 Map reservation 및 Union access. configure/compile/test/CI 미실행.

## 2026-12-13 — IMPL-054 WP04 native DataMemberHandle and bounded reservations · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `d139eb0ebb6100fb1853921a1e41b616d39b4b96`. root/active loan member index/name/describe/resolve/write, storage/view/revision 및 serial 검증, existing handle 무저장, absent Optional/Sequence append bounded owner POD reservation, read/loan selector는 미존재 예약 거부, stale invalidation/usage. DCR-045: native index/declared ID preview, map key tokens 및 PSM generated IDs/bitmask/discriminator 별도, stale capacity retained; fixture 작성·미실행. 다음 IMPL-055 Map key parsing/reservations. configure/compile/test/CI 미실행.

## 2026-12-13 — IMPL-053 WP04 WriteIntent scalar resolution and apply · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `e4f8cad6e3caa27636d233dc6468305cce8258dc`. DAT WriteIntentKind/WriteIntent, 비변경 resolve_for_write, storage/revision/parent/kind 재검증 apply_write, Existing/OptionalCreate/Append/MapInsert/UnionSelect 스칼라 경로, Edit stage apply. typed append 명시 입력으로 Unknown default 의존 제거, 문자열 후보 append. selector 복제 누적 작업량, stale/조작/다른 owner/abort fixture. DCR-044: compound WriteIntent, PSM 예약 및 decode authority 별도, journal 미완. 다음 IMPL-054 handle. configure/compile/test/CI 미실행.

## 2026-12-13 — IMPL-052 WP04 native Bitset logical field storage · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `ae46fe14b228486594e56e1a3bd4d45f96fce96a`. ValueLayout extent 및 기존 TypeArena 상속/절대 위치 정보 재사용, 같은 owner packed logical bit vector, 정확한 holder 및 bit-width range, signed 64-bit 안전 변환, root/nested/collection/Map/Union shape, clone/reclaim, native 위치 read/write 및 loan/bound/stage. DCR-043: 위치는 MemberId가 아니며 canonical BitfieldSlot/PSM/InitialValues bitfield selector와 CDR wire는 미확정. 초기값은 native zero; reserved gap 접근 금지. 기존 layout gate fixture 수정 및 bitset fixture 추가·미실행. 다음: DAT WriteIntent/handles/clear/copy/equality/journal, PSM 및 wire 전체 연결. configure/compile/test/CI 미실행.

## 2026-12-13 — IMPL-051 WP04 native Union discriminator and branch lifecycle · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `c3f29424520412fce92cb32047c477e4abd27bcd`. Union root/nested/collection/map shape, 기존 TypeArena::select_union_branch label table 및 FixedScalarStorage discriminator 도메인·기본값 재사용, active slot/no-branch, 같은 branch 값 유지, 전환 시 기존 subtree tombstone/새 child 생성. DiscriminatorSelector read/write/address, root/loan select_union candidate, bound read_union_scalar/union_discriminator, stage select/write, mixed initial prefix에서 discriminator 선처리/중복 거부 및 leaf default 지연. DCR-042: PSM discriminator 숫자 ID 미확정, decode unknown default 활성 branch 직접 채우기 및 wire/WriteIntent/journal 미완. 한글 주석과 fixture 작성·미실행. 다음 IMPL-052: Bitset native field storage/holder-width 검증 및 MemberId 정책 검토 후 DAT 잔여. configure/compile/test/CI 미실행.

## 2026-12-13 — IMPL-050 WP04 compound Map and optional initial prefixes · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `27999c9b5002241b3d866bc3e1885ebf5122ddbb`. Map compound value를 기존 flat registry child ID로 연결, root/loan explicit insert_map_child 후보, mixed MapKey/Member/Index lookup, Stage prepare_map_entry 및 bound map_entry, child 삭제/후손 회수·ID 비재사용. InitialValues의 명시 prefix에서 absent optional compound 및 compound Map entry 생성, leaf default 지연; 같은 allocator/기존 BFS/limit/rollback 경로 재사용. DCR-041: 키별 PSM 예약/WriteIntent·typed index/parse-format·decoder duplicate·journal·범용 wire 미완. 기존 optional fixture 정책 변경 및 compound Map/optional/stage/limit fixture 작성·미실행. 다음 IMPL-051: Union discriminator/active branch 및 registry, 이후 Bitset과 DAT 잔여. configure/compile/test/CI 미실행.

## 2026-12-13 — IMPL-049 WP04 scalar Map storage · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `d5054b17027a876e648d7a04ee001ef07e1903b6`. portable integer/String8/16 key 및 scalar/text value Map root/nested, InitialValues, MapKey read/write/erase, explicit insert preview(조회 및 일반 write 삽입 금지), revision 주소, clone, loan 상대 read/write/insert/erase, stage write_map_scalar, bound map_scalar_entry. 기존 allocator/field 검증과 pair slot vector 재사용, map shape tag로 구조체 선언 slot 분리. DCR-040: insertion-order vector, 누적 선형 lookup(typed index 후속), erase 전체 후보 clone. 공개 WriteIntent/PSM key token/parse-format/복합 map value/decoder duplicate 검증 및 wire 미완. 한글 주석과 fixture 작성·미실행. 다음 IMPL-050: compound Map registry 및 WriteIntent, 이후 Union/Bitset 및 부분 구현. configure/compile/test/CI 미실행.

## 2026-12-13 — IMPL-048 WP04/09 string element collections · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `e6acd85cb988e36eb50c51fe30c43feecdee3e4e`. String8/16 Array/Sequence root/nested record 전용 homogeneous owner vector, 기존 StringSampleStorage 검증/alias default/allocator 재사용. indexed sparse init, scalar read/write, resize, clone, owning bulk, stage, binding typed vector 연결; raw typed block bytes 분리. DCR-039: 문자열 resize는 해당 vector 전체 후보 교체(다른 registry 복제 없음), 기본값 반복 조회 및 copy validation 최적화 미완; TR 복수형 preview 및 Modern vector 연결, 표준 ABI와 wire 미완. 시험 소스 작성·미실행. Map/Union/Bitset(확정 MemberId 계약 필요), absent optional compound init, clear/copy/equality, journal, 범용 wire 및 타 WP 잔여 미완. 다음 IMPL-049: Map key validation/storage 및 selector/stage부터, 이후 Union/Bitset 및 부분 구현. configure/compile/test/CI 미실행.

## 2026-12-13 — IMPL-047 WP04 compound initial extent and stage child · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `241e08ead6ff5f52ebfe6d4cb31b71ebdeb5d8f7`. 복합 Sequence 초기 mixed path의 prefix를 인덱스 내림차순 정렬하여 각 extent를 최대 index+1로 먼저 확정; 기존 registry/BFS 및 typed indexed 초기값 재사용, 전체 leaf default 지연(Unknown fully explicit 허용). Stage/ConstBoundAccess의 collection_child 공통 provenance 조회, DAT 계약 size_t index. Optional erase와 sequence shrink의 회수 비용 사전 예약 및 flat parent-before-child tombstone 공통화. DCR-038: 기존 owner 후보 내에서만 확장, scratch 같은 allocator, sparse/duplicate/limit/Unknown/abort/poison fixture 작성·미실행. absent optional compound 초기 생성, 문자열 원소, Map/Union/Bitset, journal 및 범용 wire 미완. 다음 IMPL-048: 문자열 원소 Array/Sequence 저장 및 scalar 접근, 이후 Map/Union. configure/compile/test/CI 미실행.

## 2026-12-13 — IMPL-046 WP04 compound Array/Sequence registry · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `89974ddfdd6fb8cf446eda7d03f3107941f8f649`. 구조체/Array/Sequence 원소를 기존 InstanceRecord 평면 registry의 동일 owner ID vector로 연결. root/nested 배열 생성, 빈 sequence, mixed Member/Index 경로, count/address/loan/clone 및 bound child 조회; root/writable loan의 sequence resize는 기존 same-owner 전체 후보 clone 후 발행, stage prepare resize 실패 poison, shrink tombstone 및 ID 비재사용. primitive TypedBlock 유지. DCR-037: 복합 sequence의 초기 sparse extent/문자열 원소/Map/Union/Bitset/일반 codec/affected-container journal 미완. 한글 주석 및 root/nested/loan/clone/resize/실패 fixture 작성·미실행. 다음 IMPL-047: 복합 컬렉션 초기값 extent와 stage child 접근/회수 경계 보완, 이후 Map/Union. configure/compile/test/CI 미실행.

## 2026-12-13 — IMPL-045 WP04 indexed InitialValues · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `e693b424925461a3b2a754c0b98174cb5f19b443`. NativeData root Array/Sequence 및 필수 nested Structure의 typed collection에 마지막 IndexSelector 초기값 연결. 입력 순서 독립, instance/index 중복 거부, 배열 fixed extent, sequence max index+1, 누락 원소만 alias/default(완전 명시 Unknown default 허용). 미발행 owner 후보에서 typed block 한 번 구성; 원본 ValueInput borrow 및 정렬 scratch 동일 allocator, 비교/처리 누적 budget, 실패 시 기존 root/access 보존. DCR-036: 초기 extent/duplicate/default 및 scratch 상세 정책, canonical 변경 없음. 한글 주석, flat/80KB nested/unknown default/invalid/owner cap fixture 작성·미실행. absent optional compound 초기 생성 및 복합 원소 컬렉션/Map/Union/Bitset/WriteIntent/stage journal/wire 미완. 다음 IMPL-046: 복합 원소 Array/Sequence registry 연결과 생성/수명/resize, 이후 Map/Union. configure/compile/test/CI 미실행.

## 2026-12-13 — IMPL-044 WP04/09 exact-kind typed PSM collection projection · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `e48c7d09249b8159d4e3f32c5c252f9dc905ced3`. NativeData typed holder 직접 owning vector 복사 및 기존 TypedBlock::replace 재사용(원소별 지역 ValueInput, 중간 variant 배열 없음). BindingDataReference root/active loan typed read/write, exact Kind(빈 입력 포함), owner candidate, revision, 누적 budget. Traditional Annex C 후보 복수형 명칭 14쌍(std::vector preview), Modern 기존 value<T>의 vector 경로 및 명시 self sentinel. DCR-035: public sequence ABI/long double/문자열 컬렉션/promotion/Byte Modern 구별은 미완; canonical 계약 변경 없음. 한글 주석과 root/loan/80KB/Boolean fixed extent/실패 fixture 작성, 미실행. 다음 IMPL-045: DAT indexed InitialValues와 기존 typed block 연결, 이후 compound collection/Map/Union/Bitset 및 wire. configure/compile/test/CI 미실행.

## 2026-12-13 — IMPL-043 WP04/09 shared collection access · SOURCE_EDITED_NOT_BUILT (CURRENT)

부모 `93f99be2aee8400325df7834208c2619dc72d0df`. NativeData의 owning typed block 읽기 helper를 LoanLease와 공유하고, ReadWrite loan의 same-owner 전체 교체를 기존 TypedBlock::replace에 연결. BindingDataReference의 read_values/write_values 및 measure/read/write native block을 root/loan에 연결한다. 컬렉션 단위 preview self_id와 선언 MemberId를 구분; 기존 원소 index와 혼동하지 않음. DCR-034: 내부 preview 경로이며 canonical 계약 변경 없음. 한글 주석과 root/loan owning 교체, 권한·범위·실패 출력 보존 fixture 작성(미실행). 표준 TR/MO sequence ABI, DataMemberHandle/WriteIntent, 복합 원소/Map/Union/Bitset, stage journal 및 일반 wire 미완. 다음 IMPL-044: exact-kind typed PSM sequence projection 및 표준 API 매핑 검토; 이어서 잔여 DAT/wire. configure/compile/test/CI 미실행.

## 2026-12-13 — IMPL-042 PSM descriptor and ownership hardening (CURRENT)

부모 a5b922aa509911484be0feec17131b6a5c3cdb68. 공통 MemberView 기반 선언 설명자 조회, TR get_descriptor / MO member_type, moved-from nil, leaf plan 외부 root bind 차단 및 collection depth. DCR-033. 기존 preview projection 비용/오류 매핑과 표준 전체 PSM/API/ABI, 나머지 DAT/DYN/SUP/registry 미완. 전체 구현 전 configure/compile/test/CI 금지.

## 2026-12-13 — IMPL-041 FINAL aggregate execution (CURRENT)

부모 c71362c1680a8ac994e7d8f383ef8c3e72536d4b. FINAL mandatory nested structure/primitive collection/text leaf plan, same Core scalar/bulk/size and Stage commit; DynamicTypeSupport route. DCR-032. Optional/non-final/nonprimitive collection/Map/Union/Bitset/IR/framed/KeyHash/SUP_COMMON/full PSM 미완. 전체 구현 전 configure/compile/test/CI 금지.

## 2026-12-13 — IMPL-040 DynamicTypeSupport and PSM wire link (CURRENT)

부모 97644165a3bb3632d04cf0736103445931f28f98. String8/16 bare XCDR1/2 Core strict, internal DynamicTypeSupport explicit independent TX/RX, PSM bridge, fixture. DCR-031. 전체 표준 PSM/API/ABI 및 일반 SUP_COMMON 미완. 다음 FINAL/APPENDABLE/MUTABLE/compound wire 및 DAT/PSM 잔여. 전체 구현 전 configure/compile/test/CI 금지.

## 2026-12-13 — IMPL-039 independent PSM DynamicData preview (CURRENT)

부모 a9cd503fc6331a99a212ee07bddbcc5faef91c0a. Traditional/Modern 독립 DynamicData facade, typed get/set 및 clone/loan, 기존 opt-in preview에 통합. DCR-030, 표준 ABI/전체 API 미완. 다음 DynamicTypeSupport composition 및 wire 연계. 전체 구현 전 configure/compile/test/CI 금지.

## 2026-12-13 — IMPL-038 common PSM data dispatch (CURRENT)

부모 56db492e43f5dd2a600bd11d93ba38b9e11f7a83. BindingDataReference root/lease 및 typed/member dispatch, name/visible index/clone/loan/return. DCR-029. 다음 IMPL-039 independent PSM preview와 DynamicTypeSupport 연결. 전체 구현 전 configure/compile/test/CI 금지.

## 2026-12-13 — IMPL-037 DynamicCodec fixed primitive expansion (CURRENT)

부모 `93bac1b2043d346dc4ee93b4c78fc6340a5da104`. bare XCDR1/2 15 primitive root scalar/Array/Sequence, XCDR2 Enum/Bitmask root scalar, Core exact width and Float128 canonical APIs, independent RX version, verified StagedWrite. DCR-028, canonical 변경 없음. 한글 주석/미실행 fixture. 다음 IMPL-038 String8/16 및 FINAL aggregate, DAT/IR/profile 잔여. XCDR1 enum/bitmask/nonprimitive collection/Map/Union/Bitset/journal/framed/TypeSupport/PSM OPEN. 전체 구현 전 configure/compile/test/CI 금지. [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md).

## 2026-12-13 — IMPL-036 NativeData DynamicCodec first executable link (CURRENT)

부모 `8346125462a70d70b51bbea1dad5ff0bfe4a8ee6`. build-only DynamicCodec.hpp: explicit RX/TX bare XCDR2 Boolean/Int32 root scalar/Array/Sequence, exact layout, scoped block Core encode, same-owner stage decode/verify/commit. DCR-027, canonical 변경 없음. 한글 주석/미실행 fixture. WP04/07 미완: 다른 타입/compound collection/Map/Union/Bitset, journal, general IR/WirePlan/ValidatedProfile/size proof, XCDR1/framed/compatibility/TypeSupport/PSM. 다음 IMPL-037 실행 범위 확장 및 잔여 DAT. 전체 구현 전 configure/compile/test/CI 금지. [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md).

## 2026-12-13 — IMPL-035 LoanLease authority (CURRENT)

부모 `dbd9c8a359b950e04372908b85807c81d8f2099e`. compound loan chain, strict descendant suspension/return, read-only, relative read/write/resize/count/erase/native bulk, root-stage exclusion/revoke. DCR-026, canonical 변경 없음. IMPL-033~034 StagedWrite 및 optional compound 실행 기반 포함. WP04 미완: 복합 원소 collection/Map/Union/Bitset, lookup/WriteIntent/clear/copy/equality, full LoanLease API 및 legacy migration, affected-container stage journal, 실제 decoder seal 연결. 다음 IMPL-036 잔여 shape 및 계약 순차 구현. 전체 구현 전 configure/compile/test/CI 금지. [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md).

## 2026-12-13 — IMPL-034 optional compound lifecycle (CURRENT)

부모 `c3b7b0e87f077d8c13dbb5db84a4cbea4898d198`. Stage optional child 생성/poison, subtree erase/clear, parent ID/tombstone/live_children, published ID nonreuse 및 clone. DCR-025, tombstone compact/unknown default/other shapes 미완. 다음 IMPL-035 LoanLease authority 및 StagedWrite 잔여 기능. 전체 구현 전 configure/compile/test/CI 금지. [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md).

## 2026-12-13 — IMPL-033 StagedWrite authority foundation (CURRENT)

부모 `be67398cc141989dad1b91e634e7fb00b048df13`. 동일 owner full payload 후보, serial/revision gate, Edit commit, private Decode seal, scalar/slot/typed collection, trusted fill poison/abort/revoke. DCR-024: affected-container journal은 미완, 기존 구현 shape에 한정. 다음 IMPL-034 optional compound lifecycle, LoanLease 및 stage 잔여 기능. Map/Union/Bitset/복합 collection/WriteIntent/decoder 연결 OPEN. 전체 구현 전 configure/compile/test/CI 금지. [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md).

## 2026-12-13 — IMPL-032 nested typed collection (CURRENT)

부모 `cf5e41e6a4cb65dbc753edfc4592c60123a4f8d7`. 필수 Structure Array/Sequence child의 동일 registry/TypedBlock 및 mixed selector, resize/count/bulk/clone/bound/scoped read. DCR-023, canonical 변경 없음. 한글 주석/미실행 fixture. 다음 IMPL-033 optional compound 생성/제거, registry ID nonreuse 및 transaction; indexed initial/복합 collection/LoanLease/Stage/Map/Union/Bitset/wire OPEN. 전체 구현 전 configure/compile/test/CI 금지, fixed Core/main 불변. [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md).

## 2026-12-13 — IMPL-031 nested Structure registry (CURRENT)

부모 `6e6ec0703e9c6c2d8c19b6efd322894d1896b35a`. NativeData flat child registry, 필수 중첩 Structure, 다단계 MemberId와 nested 초기값/기본값/clone, bound child/slot 접근. 동일 owner allocator, instance/depth cap. DCR-022, canonical 변경 없음. 한글 주석/미실행 fixture. 다음 IMPL-032 typed collection child 및 IndexSelector/resize/bulk/codec 연결; optional compound 동적 생성/삭제, recursive collection, LoanLease/Stage/Bitset/wire OPEN. 전체 구현 전 configure/compile/test/CI 금지, fixed Core/main 불변. [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md).

## 2026-12-13 — IMPL-030 Structure owning text (CURRENT)

부모 `583052b4dba6d770b96471b5da88de99125d1df7`. Structure String8/16 필드, 동일 owner allocator, optional 생성/제거 및 UTF/길이 검사, 선언 기본값 및 대상 owner clone. DCR-021, canonical 변경 없음. 한글 주석 및 미실행 fixture. 다음 IMPL-031: nested compound registry, structure child/typed collection member 및 instance ID/selector/depth 연계. 전체 구현 전 configure/compile/test/CI 금지, fixed Core/main 불변. [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md).

## 2026-12-13 — IMPL-029 root Structure fixed scalar slots (CURRENT)

부모 `8ec6c026a42a7ef46326ffcd7576538714eb2e01`. NativeData InstanceRecord/AggregateValueSlots root, base-first MemberId/원본 선언 provenance, fixed scalar member default/InitialValues, optional 생성/제거, read/write/주소/clone/ConstBoundAccess slot. 동일 owner allocator. DCR-020, canonical 변경 없음. 한글 주석/미실행 fixture. 다음 IMPL-030 선언 default 추가 fixture, text/compound slot 및 공통 instance registry 확장. indexed collection InitialValues/nested/LoanLease/StagedWrite/Bitset/wire OPEN. 전체 구현 전 configure/compile/test/CI 금지, fixed Core/main 불변. [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md).

## 2026-12-13 — IMPL-028 scoped native block read (CURRENT)

부모 `ca251f8f8052c5dbc81a380e53641fdfebb2d266`. ReadBlockFn/ConstBoundAccess::with_collection_block, TypedBlock scoped typed borrow, control/payload 임시 pin 및 callback gate; same-authority 접근/대상 교체 거부, root revoke 방어, 누적 작업량. DCR-019, canonical 변경 없음. 한글 주석/미실행 fixture. read_bulk nontrivial output 및 staged fill/실제 codec 연결 미완. 다음 IMPL-029 공통 compound instance와 Structure/Optional, indexed InitialValues 연계. 전체 구현 전 configure/compile/test/CI 금지, fixed Core/main 불변. [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md).

## 2026-12-13 — IMPL-027 native typed block bytes (CURRENT)

부모 `7042a10166a62c86c78cdf379af51d2415332507`. ByteView/BulkAccess, NativeData native block read/write 및 ConstBoundAccess read, 일괄 복사 및 restricted-domain 전량 검증. native bytes != CDR. DCR-018, canonical 변경 없음. 한글 주석/80KB·unaligned·invalid/실패 fixture 미실행. 다음 IMPL-028 trusted scoped block callback 권한/재진입/수명 및 read_bulk 제한, indexed initial/compound 진입; staged fill 별도. LoanLease/StagedWrite/Bitset/wire OPEN. 전체 구현 전 configure/compile/test/CI 금지, fixed Core/main 불변. [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md).

## 2026-12-13 — IMPL-026 TypedBlock 고정 타입 및 owning bulk (CURRENT)

부모 `45e894af5170760c62d7ad56915e910d66edfe93`. 15 fixed primitive/Enum/Bitmask exact holder vector, root Array/Sequence 확장, measure_bulk/read_collection_as/replace_collection. 동일 owner 후보 swap, 일괄 logical read debit, 교체 원소별 기존 검증. DCR-017, canonical 변경 없음. 한글 주석/미실행 fixture. 다음 IMPL-027: ByteView/native typed block read/write 및 validate_bulk_request, 범위/형식/실패 원자성; trusted scoped callback 별도. indexed InitialValues/compound/loan/stage/wire/Bitset OPEN. 전체 구현 전 configure/compile/test/CI 금지, fixed Core/main 불변. [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md).

## 2026-12-13 — IMPL-025 NativeData Boolean/Int32 TypedBlock (CURRENT)

부모 `93d797038b117121baf806fe88dcda5839269566`. 기존 TypedCollectionValues 및 allocator 공유, NativeData root Array/Sequence Boolean/Int32 연속 저장 및 create/read/write/resize/clone/주소/개수/ConstBoundAccess. 단일 root instance ID 1, 동일 owner quota; legacy lease 권한 중복 없음. DCR-016, canonical 계약 변경 없음. 한글 주석/80KB 및 실패 fixture 미실행. 다음 IMPL-026 typed collection bulk/replace 및 다른 고정 타입 폭 확장; indexed InitialValues/compound/loan/stage/Bitset/wire OPEN. 전체 구현 전 configure/compile/test/CI 금지, fixed Core/main 불변. [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md).

## 2026-12-13 — IMPL-024 NativeData String8/String16 (CURRENT)

부모 `2cf35a98469e7ebd41dac175a59bf1958a6d22d7`. 기존 BasicStringSample과 NativeData의 공유 StringSampleStorage helper, 같은 owner allocator 문자 저장, fixed/text root create/read/write/clone 및 bound access. DCR-015 등록, canonical 변경 없음. 한글 주석 및 UTF/bound/alias/70KB/peak/failure fixture 미실행. 다음 IMPL-025: TypedCollectionReadStorage/array/sequence 공통 NativeData authority, 동일 owner ledger 및 정확 폭 연속 block. DCR-008 Bitset OPEN. 전체 구현 전 configure/compile/test/CI 금지, fixed Core/main 불변. [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md).

## 2026-12-13 — ChatGPT 신규 채팅창 인수인계 (CURRENT)

사용자 요청으로 현재 대화의 문맥 한도 대비 신규 채팅창에서 구현을 이어갈 수 있도록 정리했다. [신규 ChatGPT 재개 지침](design/r2_3/CHATGPT_IMPLEMENTATION_RESUME.ko.md) 필독. 마지막 실제 소스 배치 IMPL-023 커밋 `c0567d37c1731580f5f2ed6042af1d5f907b2366`; 이번 인수인계는 문서만 변경한다. 다음 IMPL-024 WP04 String8/String16 NativeData 통합: 기존 BasicStringSample/UTF 검사/MemberDefaults와 동일 owner allocator를 재사용, 고정 스칼라 경로 유지. DCR-001~014 모두 독립 리뷰 대기, DCR-008 Bitset 미해결. 이전 설계/진행표 기준 유지. 전체 구현 전 configure/compile/test/CI 금지, 한글 기능별 주석, 변경 사유/DCR 기록, 배치별 원격 커밋. 신규 창에서 최신 원격 HEAD를 읽고 실제 구현을 재개한다. [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md).

## 2026-12-13 — IMPL-023 NativeData 고정 스칼라 확장 (CURRENT)

부모 `4e4c4098aa00720b1037af918cf574ca9308b58b`. FixedScalarStorage.hpp 및 NativeData 공통 고정 값: primitive 15종, Enum/Bitmask, alias 기본값 및 기존 검증 재사용. Float128 canonical bits, IEEE host 조건, Enum/Bitmask 로컬 정책. DCR-013/014 기록; canonical 변경 없음. 한글 주석 및 미실행 fixture. String/WString/compound/typed collection/loan/stage와 cross-kind/range/wire 미완. 다음 기존 BasicStringSample 및 owner allocator 재사용 owning text 통합, 후속 typed block/authority. Bitset DCR-008 OPEN. 전체 구현 전 configure/compile/test/CI 금지, fixed Core/main 불변. [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md).

## 2026-12-13 — IMPL-022 NativeData scalar root/control/payload (CURRENT)

부모 `7e02c96bc965da440d6072bc9ec64a5b28acd72a`. 실제 NativeData.hpp/ScalarValue.hpp, 기존 ScalarSample/MemberDefaults reuse 및 공통 steps 연결. Boolean/Int32 root create/read/write/clone/resolve_existing/bind_read/storage_usage, control/payload 분리 및 stale bound access. 동일 allocator 요청 회계, layout/장부 객체 제외. DCR-010~012 기록, canonical 계약 변경 없음. 한글 주석/미실행 fixture. 다음: 저장 shape 확장, 실제 LoanLease/StagedWrite 및 기존 typed storage 통합; DCR-008 bitset 미해결. 전체 구현 전 configure/compile/test/CI 금지, fixed Core/main 불변. [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md).

## 2026-12-13 — IMPL-021 WP04 공통 ValueLayout (CURRENT)

부모 `1ed799052321bd476ab9f3c66a3e42cbdc59da8b`. 실제 ValueLayout.hpp의 compact immutable graph, 기존 TypeView base-first 순회 재사용, root MemberId 조회, alias/recursive graph 및 공통 OperationBudget 연결. Bitset MemberId 미확정으로 임시 Unsupported; annotation은 값 타입 제외. DCR-007~009 [원장](design/r2_3/DESIGN_CHANGE_REGISTER_R23.tsv) 기록, canonical 계약 변경 없음. 한글 주석 및 미실행 fixture; WP04 범용 NativeData/LoanLease/StagedWrite 미완료. 다음은 Bitset identity 상세 근거 및 NativeData root/control/payload, 기존 allocator/typed storage 통합. 전체 기능 구현 감사 전 configure/compile/test/CI 금지, fixed dds-cdr/main 변경 없음. [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md).

## 2026-12-13 — IMPL-020 COMMON OperationBudget / 설계 변경 추적 (CURRENT)

부모 `9a358cd1299526c913396c319e355a3fbe0e2f80`. WP01 model-independent 공통 Status/OperationBudget/DepthGuard/고정 진단 및 Core 예약을 실제 `include/dds/xtypes/detail/OperationBudget.hpp`로 구현, foundation header/test 목록에 등록. 한글 주석/미실행 fixture. [설계 변경 지침](design/r2_3/DESIGN_CHANGE_REVIEW.ko.md), [DCR 원장](design/r2_3/DESIGN_CHANGE_REGISTER_R23.tsv): DCR-001~003 상세 산식/Status 이행/진단·깊이 방어, DCR-004~006 이전 layout/index 및 legacy loan 차이. 독립 코드·설계 리뷰 필수, canonical 변경 없음. 기존 PSM candidate status와 실제 Core/기타 caller budget 연결은 미완료. 다음 WP04 ValueLayout::compile/resolve_declared 및 immutable graph identity, existing TypeRef/TypeArena 재사용; 이후 NativeData authority 및 typed payload 연결. 전체 구현 전 configure/compile/test/CI 미실행, WP13 OPEN, fixed Core/main 변경 금지. [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md).

## 2026-12-13 — IMPL-019 WP04 SampleIndex 및 DAT 정합성 점검 (CURRENT)

부모 `d9489d9d27be97ed8f53cde200739d81279461e0`. 실제 제품 코드에 정렬 SampleIndex vector 경로와 단일 member_at 무할당 성공 경로를 추가했다. 임의 순서 뷰의 기존 동작 유지, 한글 주석 및 미실행 fixture. [DAT 정합성](design/r2_3/DAT_IMPLEMENTATION_ALIGNMENT.ko.md): 기존 TypeArena 및 narrow typed storage는 재사용 자산이지만 최종 ValueLayout/NativeData/LoanLease/StagedWrite 및 공통 OperationBudget 미완료. 기존 구조체 Loan은 root 파기 후 사용 가능하고 typed collection revoked lease는 payload pin을 유지하므로 최종 DAT authority와 별도 계약임을 표시. 다음 구현부터 COMMON budget 및 공통 ValueLayout 우선, 한 엔진으로 수렴하는 연결 작업에 집중. 기존 전용 경로의 전체 PSM 적합성이나 모듈 완료를 주장하지 않는다. C++17 Windows/Linux, 1 product/11 관리 모듈, fixed Core/main 무변경, WP13 전체 구현 감사 전 configure/compile/test/CI 금지.

## 2026-12-13 — R2.3 WP04 StructureSlotLayout 회계 (ChatGPT 인수인계 CURRENT)

부모 `2072633f80cdbfc9063cea6f783e42edcf7a3197`. Codex 계정 한도 중단 후 사용자 요청에 따라 ChatGPT에서 동일 브랜치 구현 재개. 이번 소스 배치는 선택형 `layout_storage_bytes` 및 기존 장부 PMR adapter로 Layout/제어 블록/slot vector/ID map/상속 chain을 회계한다. clone은 불변 Layout 장부를 공유; 필드 계정은 독립. TypeView→DynamicData 헤더 역의존 없음. 한글 주석과 미실행 fixture는 [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md). 전체 strict cap/범용 DAT 미완료. 컴파일·빌드·시험·수동 CI 없음. 다음은 `StructureScalarSample::sample_indices/member_at` 임시 저장 및 조회 경계와 DAT 공통 ValueLayout/NativeData/authority 연결. Codex 20%/임시 10% 정책은 Codex에만 적용; 현재 계정 잔여 직접 조회 불가. Codex 재시작 없음. G1–G7 OPEN, WP13 미완료, 고정 Core/main 변경 금지.

## 2026-12-13 — R2.3 WP04 구조체 제어 상태·필드 선택 회계 (CURRENT)

부모 `c0d289fd5f7a8c70ada4513d153856353e15b879`. `StructureScalarSample`의 선택 모드는 기존 하나의 유한 allocator 장부에 State·제어 블록·필드·교체 후보를 청구한다. clone은 같은 한도의 독립 계정을 생성한다. 기본 payload-only 호환과 별도 layout 할당의 경계를 유지했다. 한글 주석과 미실행 fixture는 [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md)에 있다. 컴파일·빌드·시험·수동 CI 없음.

다음은 `StructureSlotLayout` 생성자의 owner chain, slot vector, ID lookup의 allocator 적용 가능 범위 점검이다. 이번 세션만 중단 기준 잔여 10%. 시작 실측 5시간 19%, 주간 58%를 부모가 확인했으며 종료 후 수치는 직접 조회할 수 없다. 추가 배치는 시작하지 않는다.

## 2026-12-13 — R2.3 WP04 원시 배열·시퀀스 한도 연결 (CURRENT)

부모 `23bb58d90ac184a81c034c9c506308ef4eb2a9e0`. Int32·Boolean 배열과 시퀀스 생성에서 명시 모드를 고르면 제어 블록·원소·교체 후보를 같은 기존 유한 한도에 청구한다. 기존 호출은 원소 저장 한도만 적용하며 와이어 형식과 기존 인코딩/디코딩 동작을 바꾸지 않았다. 한글 주석, 생성 및 거부 미실행 fixture, [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md)를 기록했다. 컴파일·시험·수동 CI 없음. Codex 재개 없이 배치 1개만 수행했다.

다음은 `StructureScalarSample`의 제어·layout·필드·교체 후보에서 기존 할당 장부와 별도 요청을 구분해 연결하는 WP04 작업이다. 일반 DAT·CDR 전체 cap은 미완료다. 다음 배치를 자동 시작하지 않는다.

## 2026-12-13 — R2.3 WP04 typed 컬렉션 메모리 장부 (CURRENT)

부모 `8a64650be5dd2dd9f748866f2c96c5a655289f89`. 기존 allocator 장부를 사용해 명시 선택 경로에서 제어 블록과 값 벡터를 함께 청구할 수 있게 했다. 기존 호출자의 payload-only 한도는 그대로다. old+candidate, 실패 반환 및 loan pin 해제의 미실행 fixture와 한글 주석을 넣었다. 컴파일·빌드·시험·수동 CI 없음. Codex 잔여 5시간 19%, 주간 58%에서 Codex 재시작 없이 한 배치만 수행했다.

다음은 기존 primitive typed array/sequence 생성에 명시 owner 장부를 연결하는 작업이다. 일반 DAT 및 Core scratch 전체 cap은 미완료다. [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md) 우선 확인. 다음 배치를 자동 시작하지 않는다.

## 2026-12-13 — R2.3 WP04 문자열 경계 fixture (CURRENT)

부모 `e95e4b8a8feb5ef69bb81ead9585bad71b49a0c4`. `BasicStringSample::assign/clear`의 UTF-8 옥텟·UTF-16 코드 유닛 및 실패 시 기존 값 보존을 정적 대조하고, 미실행 fixture를 기존 scalar 시험 소스에 추가했다. 제품 소스 변경, 컴파일·빌드·시험·수동 CI 없음. Codex 5시간 잔여 19%, 주간 58%에서 Codex를 재시작하지 않고 ChatGPT에서 이 배치 하나만 진행했다.

다음은 WP04 기존 `SampleStorageAllocator`의 old+candidate 요청 바이트 회계와 일반 DAT Edit/DecodeStage 실제 할당 위치 연결이다. [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md)와 R2.3 실제 계약을 우선 확인한다. 전체 구현 전 컴파일·시험·CI 금지, 다음 배치를 자동 시작하지 않는다.

## 2026-12-13 — R2.3 WP04 union 값 보존 fixture (CURRENT)

부모 `f1848f80b3727136941ec6cbe65604e3c4b5ee94`. `Int32DiscriminatedUnionSample::select/write_branch`의 기존 검증과 대입 순서를 검토했고, `scalar_sample_test.cpp`에 동일 가지·오류 시 값/discriminator 보존 fixture 하나를 추가했다. 제품 소스 변경, 컴파일·빌드·시험·수동 CI 없음. 배치 시작 시 부모 관측은 5시간 25%, 주간 59%. 배치 종료 후 실제 수치는 부모가 확인한다.

첫 후속은 WP04 `BasicStringSample::assign`와 `clear`의 UTF-8/UTF-16 단위, Unknown default 및 retained/candidate 할당 실패다. 다음 배치를 자동 시작하지 않는다.

## 2026-12-13 — R2.3 WP04 map 소스 점검 및 인계 (CURRENT)

마지막 소스 커밋 `6eacbb88fe708973abdcb00297e79a709f960be7`. Int32 map의 owner/key/serial 검증, 삭제 후 재삽입, 삽입 한도와 공유 allocator 대장을 코드로 확인했다. 이 범위에 필요한 최소 소스 수정 사항은 확인되지 않아 코드에 손대지 않고 [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md)에 근거만 갱신했다. 컴파일·빌드·시험·수동 CI 없음. 일반 map·실제 allocator 계측·복합 loan은 미완료다.

첫 후속은 WP04 `Int32DiscriminatedUnionSample::select`와 `write_branch`다. Unknown 기본값, no-active, 동일 branch 값 유지, 잘못된 branch ID에서의 발행·실패 경계를 확인한다. 이 배치 시작 시 관측된 Codex 5시간 잔여는 31%다. 이후 수치는 직접 확인할 수 없어 이 기록에서 종료한다.

## 2026-12-13 — R2.3 IMPL-011 structure value replacement (CURRENT)

소스 기준 부모 `b66db77f24b366f0c47493bae26e1c303a7761a7`. 이번 `[skip ci]` 커밋은 `StructureScalarSample::replace_values_from`이 대상 선언 기본값을 유지하면서 원본의 현재 값 및 optional 존재를 같은 allocator 후보에 준비하도록 정리했다. 기존 same-snapshot·대상 loan 검사 및 실패 보존을 유지한다. 범용 stage나 복합 loan 정책은 확장하지 않았다. [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md)의 한글 주석 및 fixture를 추가했으며 컴파일·빌드·시험·수동 CI 없음.

첫 후속은 WP04 typed map. `Int32MapSample::insert`, `erase`, `checked_entry`의 실제 노드 allocation/byte account와 key/serial 수명, 실패 보존을 대조한다. 배치 전 계정 잔여는 부모 확인 5시간 38%, 주간 61%. 배치 후 수치를 직접 조회할 수 없어 이 배치에서 종료한다.

## 2026-12-13 — R2.3 IMPL-010 fixed array decode publication (CURRENT)

소스 기준 부모 `00a23635a219c8997a3c58c2302d8e16aeaec2bc`. 이번 `[skip ci]` 커밋은 Int32·Boolean 고정 배열에도 기존 시퀀스의 동일 owner 후보 준비 및 exact decode 완료 후 발행을 적용한다. 배열의 고정 길이·snapshot·loan·값 검사를 유지하며 검증/예산 실패 시 기존 값이 보존된다. [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md)에 한글 주석 및 미실행 fixture 범위를 기록했다. 컴파일·빌드·시험·수동 CI 없음.

첫 후속은 WP04 구조체의 staged write. `StructureScalarSample::replace_values_from`와 optional/field 수정에서 DAT Edit purpose, 실제 allocator와 실패 처리를 대조한다. 배치 전 계정 잔여는 부모 확인 5시간 46%, 주간 62%. 배치 후 수치를 직접 조회할 수 없어 다음 실측 확인까지 구현을 중지한다.

## 2026-12-13 — R2.3 IMPL-009 sequence decode publication (CURRENT)

소스 기준 부모 `d405e87f09d889432cbb983470a1d5a93f4645a3`. 이번 `[skip ci]` 커밋에서 Int32·Boolean sequence의 typed 후보는 동일 owner allocator를 사용하며, exact bare XCDR2 decoder가 완료된 뒤에만 두 binding이 값을 교체한다. snapshot·한도·loan·정규 Boolean 실패에서 기존 값이 유지되는 경계를 구현했다. 상세와 미실행 fixture는 [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md)에 있다. 컴파일·빌드·시험·수동 CI 없음. framed 및 일반 DAT stage는 미구현이다.

첫 후속은 WP04 배열. `Int32ArrayAccess::replace`, `BooleanArrayAccess::replace`와 정확한 고정 extent binding에 동일 후보 수명·검증 완료 경계를 적용할 수 있는지 대조한다. 배치 전 계정 잔여는 부모 확인 5시간 55%, 주간 63%. 배치 후 수치를 직접 조회할 수 없어 다음 실측 확인까지 구현을 중지한다.

## 2026-12-13 — R2.3 IMPL-008 C07 source checkpoint (CURRENT)

소스 기준 부모 `cd5ded5d945854a2b55190dfdd68f0890187ce9f`. 이번 `[skip ci]` 커밋에서 generic 멤버 ID/default/range는 `member_edit_target`으로 해소한 실제 선언의 로컬 위치를 사용한다. 기존 `annotation_owner`는 두 멤버 태그를 같은 방식으로 해소했고 union ID 검사는 이미 draft에 있었다. 명시 주석 site 검사, 상속 충돌 및 실패 시 발행하지 않는 경계를 보존했다. 한글 주석과 미실행 fixture는 [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md)에 기록했다. 컴파일·빌드·시험·수동 CI 없음.

첫 후속은 WP04 DAT authority. `Int32SequenceWriteAccess::replace`, `BooleanSequenceAccess::replace`와 XCDR2 호출자의 owner budget 및 교체 시점을 purpose-bound private DecodeStage 계약과 대조한다. 배치 전 계정 잔여는 부모 확인 5시간 62%, 주간 65%. 배치 후 수치를 직접 조회할 수 없어 다음 실측 확인까지 추가 구현을 중지한다.

## 2026-12-13 — R2.3 IMPL-007 C04 source checkpoint (CURRENT)

소스 기준 부모 `0c0ab15707e536347028e99c811f5443eb35a05c`. 이번 `[skip ci]` 커밋에서 Modern `StructType`의 선언 목록 생성은 `assign_member_ids`로, snapshot 편집 `add_member`는 runtime descriptor의 `TypeBuilderCore::aggregate_insertion`으로 연결했다. native struct/union source resolver와 ordinal을 계약으로 제한한 별도 preview는 기존 경로다. 한글 주석 및 미실행 fixture는 [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md)에 기록했다. 컴파일·빌드·시험·수동 CI 없음.

첫 후속은 WP03 C07. `TypeBuilderCore::set_member_default`와 `set_member_range`가 `TypeGraphDraft::annotation_owner` 및 `member_default_target`으로 실제 owner site를 선택하는 계약을 대조한다. 배치 전 계정 잔여는 부모 확인 5시간 71%, 주간 66%. 배치 후 수치를 직접 조회할 수 없어 다음 실측 확인까지 추가 구현을 중지한다.

## 2026-12-13 — R2.3 IMPL-006 multi-root draft source checkpoint (CURRENT)

소스 기준 부모 `225a39aa71ef3a1d267c4b876f6d139459912f0c`. 이번 `[skip ci]` 커밋에 `TypeGraphDraft::build_many`를 추가했다. 동일 owner의 정의된 root를 입력 순서대로 하나의 arena/metadata로 발행하며 중복 root는 같은 snapshot을 공유한다. 빈 입력·검증·할당 실패 시 out은 보존된다. 단일/filtered 호출은 기존 검증과 remap을 공유한다. BLD_CORE 공용 Status와 누적 OperationBudget 연결은 후속이다. [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md)의 fixture는 작성만 했으며 컴파일·빌드·시험·수동 CI 없음.

첫 후속은 WP03 C04. `TypeBuilderCore::insert_aggregate_member`의 descriptor max 규칙과 `assign_member_ids`를 사용하는 IDL predecessor 진입을 대조해 각각의 권위를 보존한다. 배치 전 계정 잔여는 부모 확인 5시간 76%, 주간 67%. 배치 후 수치를 직접 조회할 수 없어 다음 실측 확인까지 추가 구현을 중지한다.

## 2026-12-13 — R2.3 IMPL-005 C10 source checkpoint (CURRENT)

소스 기준 부모 `bc74018f3b6a039f9702b0795b84c980403ad98f`. 이번 `[skip ci]` 커밋은 UTF-16 annotation default의 기존 code-unit steps를 유지하고, 명시 기본값을 복제하기 전에 기존 arena 장부에서 누적 논리 바이트를 점검한다. `UnionCases.hpp`의 고정폭 정수·컨테이너 등 직접 include를 보완했다. 공개 nil 정책과 실제 allocator peak는 별도 미결이다. 한글 주석과 미실행 fixture를 [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md)에 남겼다. 컴파일·빌드·시험·수동 CI 없음.

첫 후속은 WP02–WP03. `TypeGraphDraft::build`와 `build_filtered`에서 기존 owner-bound ID·도달 범위 수집·metadata 복사를 재사용하여 BLD_CORE `publish_draft`의 순서 보존 다중 root 및 단일 arena 발행을 연결한다. 배치 전 계정 잔여는 부모 확인 5시간 82%, 주간 68%. 이 환경에서는 배치 후 실측을 확인할 수 없어 추가 구현을 일시 중지한다.

## 2026-12-13 — R2.3 IMPL-004 C02 source checkpoint (CURRENT)

소스 기준 부모 `2fbc89560680f91698da9738dc8c1a757c94f841`. 이번 `[skip ci]` 커밋은 Complete 구조체·유니온의 DTO 로컬 멤버 ID/이름, 플래그, 라벨 중복 및 default 검사를 증거 발행과 native import에서 공용화한다. raw canonical codec의 순서와 바이트, Core, native 상속·해소된 discriminator 도메인 검증은 기존 구현을 따른다. 한글 주석·미실행 fixture 범위는 [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md)에 남겼다. 컴파일·빌드·시험·수동 CI 없음.

첫 후속은 WP05/WP01 C10. `CompleteObjectImport`의 annotation default-value UTF-16 code-unit 작업량과 별도의 처리 byte 상한을 연결하고 `UnionCases.hpp`의 고정폭 정수 직접 include를 확인한다. 배치 전 계정 잔여는 부모 확인 5시간 88%, 주간 69%. 이 환경에서는 배치 후 실측을 확인할 수 없어 추가 구현을 일시 중지한다.

## 2026-12-13 — R2.3 IMPL-003 C05 source checkpoint (CURRENT)

소스 기준 부모 `270c42a0bc5d094a9cb19f1a33a6799b0a8e554c`. 이번 `[skip ci]` 커밋에서 Complete 검증의 해시·디코딩·정규 재인코딩·exact 비교·의존성 검사가 같은 잔여 steps를 사용한다. 정규 본문 바이트 한도와 고정 Core는 기존대로 사용한다. alias/sequence 경계 fixture 소스를 추가했다. 한글 주석을 함께 작성했다. C05의 Complete 범위 소스 편집을 마쳤고 공용 모듈·Minimal 후속은 [진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md)에 분리했다. 컴파일·빌드·시험·수동 CI 없음.

첫 후속은 WP05 C02. `CompleteXcdr2Wire::write(CompleteStructType/CompleteUnionType)`와 `CompleteObjectImport`의 aggregate admission을 대조하여 ID/이름/라벨/default 중복 검사 권위를 재사용한다. 다음은 WP01–WP03·C10이다. 배치 전 계정 잔여는 부모 확인 5시간 93%, 주간 69%. 이 환경에서 배치 후 수치는 조회할 수 없어 다음 실제 수치 확인까지 추가 구현을 중지한다.

## 2026-12-13 — R2.3 IMPL-002 C06 source checkpoint (CURRENT)

소스 기준 부모 `584bcb7c2a1f7bc2eab9e29ac34b102e477c3a2a`. 이 문서와 같은 `[skip ci]` 커밋에 Minimal 식별자의 checked 비교와 불확정 증거 전달을 저장했다. SCC 검증 범위는 확장하지 않았고 ordinary wire codec과 고정 Core를 재사용했다. 역할·비교 조건·실패 안전성을 한글 소스 주석으로 기록했다. D1 OWNER_APPROVED / per-feature TECHNICAL_CONDITIONAL_GO, WP05 일부 소스만 수정. 현재 배치 미컴파일·미시험, WP13 미완료.

다음은 WP01 C05. `CompleteXcdr2Wire.hpp`의 canonical evidence decode/encode 비용과 기존 Minimal wire reader 호출 경로에서 work 차감을 조사하고 하나의 operation ledger에 연결한다. 이후 WP02–WP03 및 확인된 C02·C10. [구현 진행표](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md)에서 범위와 후속 검증을 확인한다. 시작 시 부모가 5시간 100%, 주간 71%를 전달했다. 이 환경의 배치 후 계정 잔여 조회는 불가하여 실제 수치 확인 전 다음 구현 배치를 일시 중지한다.

## 2026-12-13 — 한글 기능별 소스 주석 필수 (CURRENT)

사용자 추가 지시: Codex와 현재 ChatGPT 대화에서 실제 기능을 구현하거나 수정할 때 각 기능별 한글 주석도 동시에 작성한다. [한글 소스 주석 작성 규칙](design/r2_3/CODEX_IMPLEMENTATION_RESUME.ko.md)을 매 배치에 적용한다. 클래스/함수 역할, 입력·출력·반환값·실패 조건, 중요한 구현 단계 및 표준·수명·안전성 근거를 설명한다. 공개 API는 Doxygen 스타일 우선, 식별자/표준 명칭 영어 유지, UTF-8 기준, 기존 파일 인코딩 정책 보존. 변경 기능의 주석 작성 및 일치 확인을 배치 완료 조건에 포함한다. 고정 dds-cdr/외부 소스 및 무관 파일은 변경하지 않는다. 기존 20% 중단·인수인계, 구현 승인, 전체 구현 전 컴파일/시험/CI 금지 규칙 유지. 본 변경은 개발 지침만 수정하며 새로운 제품 소스 구현이나 Codex 실행은 하지 않았다.

## 2026-12-13 — Codex-first implementation / ChatGPT continuation (CURRENT)

User directs actual source implementation in Codex first; when remaining applicable Codex usage reaches <=20%, stop new implementation, commit and push the current logical batch plus handoff documents, verify remote HEAD, then continue actual implementation in the current DDS development ChatGPT conversation upon user request. New Codex window is for a context-only stop when account quota permits, or later user-directed return after quota recovers; not a quota reset. [Execution and handoff rules](design/r2_3/CODEX_IMPLEMENTATION_RESUME.ko.md) are mandatory. Check observable usage at start and before/after small batches; if unavailable, do not fabricate values; checkpoint after a small batch and ask for actual usage. Preserve source work with frequent commits; no concurrent writers on the same branch, no force push or unrelated changes. D1 OWNER_APPROVED / TECHNICAL_CONDITIONAL_GO; current implementation starting point IMPL-001 C09 source commit 8a827aae9b949959735b947c955b2c8443ab99d4; next WP01–WP03 and confirmed source fixes, unless later HEAD shows progress. Read newest HEAD and worklist/progress before work. All implementation before configure/compile/test/CI; [skip ci]; main and pinned dds-cdr unchanged. No Codex session has been launched by this ChatGPT handoff; no new product source edits in this handoff. User will launch Codex and notify this conversation when it stops. Prior entries below are historical where conflicting.

## 2026-12-13 — R2.3-04 integrated design review / implementation entry (CURRENT)

User approved progression to full standalone implementation; **D1 OWNER_APPROVED / TECHNICAL_CONDITIONAL_GO**. [Integrated review](design/r2_3/final_review/INTEGRATED_DESIGN_REVIEW_AND_D1.ko.md), [implementation worklist](design/r2_3/final_review/IMPLEMENTATION_WORKLIST_R23.tsv), [implementation progress](design/r2_3/IMPLEMENTATION_PROGRESS.ko.md). Canonical design 1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4; [final_review](design/r2_3/final_review/) current derived overlay. 42/42 body+literal includes (38 unchanged and 4 directly rechecked), 40 internal+1 external CDR, 88 acyclic direct edges, 11 original groups, 6 isolation checks. 11 module docs, selected relationships, 14 sequence and 14 state sources, 362 lexical Status candidates, 117 flow name links; no AST/render/independent semantic proof. Architecture GO, implementation conditional per feature, G1–G7 product evidence OPEN. R23-01/02 concrete typed/allocator proof per operation; R23-03 own PSM/ABI and static/builtin registration mapping open; S05-F external actual product integration deferred. No new Codex/Gemini independent review. Existing 83/49 and 18 work rows retained. No blanket feature completion or full standard conformity claimed. **IMPL-001** C09 generated allowlist cleanup in adapters/dds_cdr/CMakeLists.txt committed 8a827aae9b949959735b947c955b2c8443ab99d4, source edited not built. Next WP01–WP03 and confirmed source fixes, then all WP04–WP12. Use actual existing production implementation, not parallel placeholder model; local unresolved normative/safety issues hold only affected feature until resolved. All implementation before first configure/compile, then module tests, integration, vendor/performance/ABI/manuals. No build/test/CI yet; [skip ci]. Main and fixed Core unchanged. Earlier NO-GO/stop-before-implementation entries are historical; this conditional entry supersedes them, not verification gates. One product, 11 management groups, C++17 Windows/Linux; GEN deferred.

## 2026-12-13 — R2.3-03 standalone API/ABI and type support (CURRENT)

[Standalone PSM/ABI](design/r2_3/STANDALONE_PSM_ABI_DETAIL.ko.md), [24 type categories](design/r2_3/TYPE_OPERATION_SUPPORT_R23.tsv), [Traditional 182](design/r2_3/TRADITIONAL_METHOD_MAPPING_R23.tsv), [Modern 73](design/r2_3/MODERN_METHOD_MAPPING_R23.tsv), [S01–S16 scope](design/r2_3/STANDARD_SCOPE_R23.tsv), [source fixes](design/r2_3/SOURCE_FIX_DISPOSITION_R23.ko.md), [closure](design/r2_3/DEPENDENCY_CLOSURE_R23.json). Parent 32f4f127e4a5a18950cbc3e9c06feec9ab2e71d7; canonical contract basis bf685d8565bd2573a09f83c0c91160a1f79c650c. 7 design headers (API_TRAD/MODERN/COMMON/TW/DYN/REGISTRY/DDS_COMPOSE) and manifest synchronized. 42/42 exact bodies+literal includes, active 41/87 acyclic, 6 isolation checks pass. REGISTRY→TYPEID explicit direct dependency. 182/182 historical Traditional source records preserved in overlay; 73 Modern historical documented entries transcribed; source-only separate. Not 255 implemented functions, no fresh full standard/archive verification. Actual C++ public ABI remains open; independent own toolchain profiles, real support identity and registry seam not yet concrete. S05-A~E OPEN; S05-F actual external product integration deferred. Type support matrix retains full goal, narrow scalar proof only, compound allocation/traits open. C02/C04/C05/C06/C07/C09/C10 targeted review plans; legacy caller audit open. Next R2.3-04: remaining concrete typed/accounting/registration seam, regenerate 11 management module class/DOT, sequence/state, declaration/method/failure/reference/trace indices and integrated design audit. R2.2 derived artifacts historical. G1–G7 OPEN, D1 NO-GO. No product/Core/CMake/configure/build/compile/test/render/CI. Owner approval required before implementation. One independent product, 11 management groups, C++17 Windows/Linux.

## 2026-12-13 — R2.3-02 concrete source mapping / authority design (CURRENT)

[Concrete authority/accounting](design/r2_3/CONCRETE_AUTHORITY_AND_ACCOUNTING.ko.md), [review disposition](design/r2_3/REVIEW_DISPOSITION_R23.tsv). Parent 32dfd15aebee9f8ddef28fc390a114e460b88bf0; manifest synchronized at 9b7607b8056010eb99cd8cbc57369501b84cb1b5. Direct source read: SampleStorageAllocator, typed collection/array/sequence, fixed scalar key writer/binding, Core CdrBuffer and ValueCodec (10 distinct paths). bool/int32 bare scalar concrete design proof only; allocator requested-byte accounting not RSS, Core generic vector allocation not fully accounted; no claim whole P0 closure. 10 headers DAT/DYN/LOOK/MATCH/TYPEID/COMMON/SIZE/REGISTRY/SUP_DYNAMIC/STAT updated, private decode stage purpose/Verified seal and private RX bind, trusted clock+deadline, pair-only TypeInformation, key finish private, registry independent seam. Include changes none; derived artifacts remain historical until regenerated. Next R2.3-03: support matrix and quantitative debit/capacity beyond scalar, exact standalone Traditional/Modern per-method and ABI design, consumer/legacy seam/physical/source fix audit, regenerate 11 module classes/DOT, flow/state/index/trace and validate. S05-A~E OPEN, S05-F actual product Core DEFERRED_EXTERNAL. 18 review tasks; none independently closed. G1–G7 OPEN; D1 NO-GO. Product/CMake/pinned Core unchanged, no configure/build/compile/test/render/CI. User approval before implementation; one product/11 management groups; C++17 Windows/Linux.

## 2026-12-13 — R2.3-01 독립 라이브러리 범위 및 리뷰 보정 (CURRENT)

사용자 확정: DDS-XTypes 독립 라이브러리 완료 목표, 특정 실제 제품 Core 통합은 후속 요청 시. [R2.3 README](design/r2_3/README.ko.md), [18 작업 묶음/21 리뷰 관찰](design/r2_3/REVIEW_DISPOSITION_R23.tsv), [S05 독립 범위](design/r2_3/STANDALONE_SCOPE_AND_ABI.ko.md), [상세 보정](design/r2_3/DESIGN_CORRECTIONS_R23.ko.md), [동결 gate](design/r2_3/DESIGN_FREEZE_CHECKLIST.ko.md). Codex IR01–11 및 Gemini F01–10 수신 완료; 원본 af906f4 기준. 83/49 및 이전 residual 유지. S05-A~E OPEN(표준/자체 ABI/PSM/Core seam/vendor), S05-F 실제 제품 통합 DEFERRED_EXTERNAL. G1–G7 OPEN, D1 NO-GO, 사용자 구현 승인 전 제품/CMake/Core/build/test/CI 금지. 10개 설계 헤더 COMMON/STAT/DYN/SUP_COMMON/SUP_STATIC/SUP_DYNAMIC/COMP_NATIVE/COMP_EVIDENCE/FRONT_SPI/DAT 및 CONTRACTS.md 동기화 첫 배치, 기준 39f7765c7191d14a831f8a4fc2062eb6bc1b74de. R2.2 derived artifacts는 역사; 새 diagram/index/closure 미생성. 2종 scalar concrete typed publication 및 actual allocator peak proof 아직 OPEN. 다음 R2.3-02: typed candidate/allocator 실제 소스 매핑 및 cap/debit 정량 계약, trusted decode stage commit authority, LOOK clock seam, KeyHash/TYPEID evidence, PSM/registry/ABI, legacy seam audit. 이후 11 module class/sequence/state/index/trace 재생성 및 delta audit, D1 승인. 기존 제품 및 pinned CDR 재사용; 1 product/11 관리 단위/C++17 Windows/Linux 유지. 이전 아래 항목은 이력이며 최신 목표/차단 상태는 본 항목 우선.

## 2026-12-13 — R2.2 독립 리뷰 전달 자료 완료 (CURRENT)

사용자 지시: Claude 제외, Gemini + Codex만 독립 리뷰. [전달 안내](design/r2_2/review_delivery/00_README.ko.md), [Gemini 요청](design/r2_2/review_delivery/01_GEMINI_REQUEST_AND_GATE.ko.txt), [Codex 요청](design/r2_2/review_delivery/12_CODEX_REQUEST.ko.txt). 리뷰 원본 af906f4e1af743730748e4c47c31e7b5a62f954d 고정, 계약 c0b4d1ac88dbc5a455a992d9f733b1f4ea2ef3d2, Core f9363e7a68124da5746da2ca1a2cc6383116c353. 01~11 평문 106 원본 구획 + Codex 요청, 원격 읽기 재확인. 실제 제품/설계 계약 변경 없음. 별도 표준/이전 TXT/원본 리뷰는 필요시 제공. 로컬 다운로드 파일 생성 또는 외부 전달은 수행하지 않음. 다음은 두 독립 리뷰 수신, 통합 분석 및 사용자 D1 승인. G1~G7 OPEN, S05 ABI blocked, D1 NO-GO. 구현/compile/test/CI 금지. 이전 아래의 패키지 미생성 기록은 이력.

## 2026-12-13 — R2.2-06 synchronized design / independent delta review candidate (CURRENT)

[Current R2.2 design](design/r2_2/current_design/README.ko.md), [integrated review](design/r2_2/current_design/INTEGRATED_DELTA_REVIEW.ko.md), [Gemini request](design/r2_2/INDEPENDENT_DELTA_REVIEW_REQUEST_R22.ko.md). Canonical basis c0b4d1ac88dbc5a455a992d9f733b1f4ea2ef3d2; 42/42 body agreements, 41/86 acyclic, 11 module docs/DOT, 365 lexical rows, 337 active nonfriend Status rows, 14 sequences/14 state sources, 108 name links, 83 historical and 49 current observations tracked. 23 historical blob changes explicitly separated; 12 ambiguous text candidates, 159 non-Status candidate lines and 70 prior-only paths not fully verified. S01–S16 candidate admission/exclusion; 8 residual risks. All G1–G7 open; S05 ABI blocked. D1 NO-GO. **STOP at independent review submission; next receive reviewer findings and owner approval, not implementation.** User requested OMG standards and RTI/Fast DDS/Cyclone/OpenDDS comparison plus precise missing file/URL requests. No actual independent R2.2 review, render/compile/test/CI or product/Core changes. R2.1 derived artifacts historical; current_design authoritative derived set. Actual external plaintext package download not yet generated; request/source delta index ready. 

## 2026-12-13 — R2.2-05A/B provider/discovery/binding/physical boundary (current)

[Parser/discovery](design/r2_2/PARSER_DISCOVERY_BOUNDARY.ko.md), [binding/physical](design/r2_2/BINDING_PHYSICAL_BOUNDARY.ko.md). 14 affected contract bodies synchronized across 05A/B. Explicit bounded resolver, strict DOM capability/explicit opt-in, status factories, lifecycle/pin/quota, common private full composition, protected/noncopy bases, null-safe immutable borrows. C09 and other production fixes planned. 41/86 unchanged. Next 06 regenerate current class/method/flow/trace indices/diagrams and cross-check contracts, prepare focused independent delta review. Actual ABI S05, resource proof, standards and G1–G7 open, D1 NO-GO. No product/build/test/CI/Core changes.

## 2026-12-13 — R2.2-05A parser/discovery (current)

[Parser/Discovery boundary](design/r2_2/PARSER_DISCOVERY_BOUNDARY.ko.md). 5 contract bodies synchronized. Resolver-only new path, bounded parser and explicit DOM policy, status factory and store/registry quota/cleanup. Actual accounting and ABI proof open. 41/86 unchanged. Next 05B binding/physical, 06 current diagram/index regeneration and focused independent delta review. All gates OPEN, D1 NO-GO; no product source/build/test/CI/Core change.

## 2026-12-13 — R2.2-04 TypeObject/standard/source dispositions (current)

[TypeObject/standard/reuse](design/r2_2/TYPEOBJECT_STANDARD_AND_REUSE.ko.md). COMMON/TOBJ_DTO/TYPEID/TW synchronized; existing DTO alias reuse, no duplicate decoded graph, explicit edition admission and shared budget, C01 numeric sentinel review claim not verified in 1.3 Annex C; C03 local Boolean vs strict wire distinction, C04 IDL predecessor vs descriptor max, C02/C05–C07/C10 product fixes planned. PDF text verified, screenshot failed. 41/86 unchanged. Next 05 parser/lookup/PSM/physical and 06 regenerate current indices/diagrams, then focused Delta Review before D1 approval. All G1–G7 OPEN; no product changes or build/test.

## 2026-12-13 — R2.2-03 serialization/attachment contract update (current)

[Serialization and attachment](design/r2_2/SERIALIZATION_AND_ATTACHMENT.ko.md). COMMON/STAT/SUP_STATIC/SUP_CONVERT/SUP_DYNAMIC/DDS_COMPOSE contract bodies synchronized. StaticPublishTraits reviewed opt-in, RX policy separate TX, explicit uint16 header set, immutable lease bytes/profile/quota pair, direct written failure corrected, pinned FINAL plan preserved outside XTypes runtime. No second CDR provider; actual link/allocator/trait proof pending. 41/86 unchanged. Next 04 TypeObject/identity/standard/source dispositions, 05 parser/lookup/PSM/physical, 06 regeneration and review. All G1–G7 OPEN, D1 NO-GO; no production change, compile/test.

## 2026-12-13 — R2.2-02 DAT contract update (current)

[DAT authority/typed bulk](design/r2_2/DAT_AUTHORITY_AND_BULK.ko.md). DAT/API_COMMON/DYN contract declarations synchronized; root control vs scoped payload pin, phase/operation matrix, typed bulk Loan/Binding and trusted direct fill/read, arbitrary independent staging removed, make_root success-only consume. Product preview unchanged, no ABI/compile/test. 41/86 logical graph unchanged. Next 03 static publish/receive/attachment/plan disposition, then 04–06 in [R2.2 queue](design/r2_2/README.ko.md). Historical R2.1 indices/diagrams not current; D1 NO-GO.

## 2026-12-13 — R2.2 독립 리뷰 반영 (current authority)

[현재 R2.2 계획 및 추적](design/r2_2/README.ko.md), [계약 보정 01](design/r2_2/CONTRACT_CORRECTIONS_01.ko.md), [49 관찰 추적](design/r2_2/REVIEW_DISPOSITION.tsv). Reviewer reports received; previous R2.1 "not executed" is historical. D1 NO-GO. 41 active / 86 logical edges. Product one library, 11 groups. Design-only. Read CURRENT_CHECKPOINT.ko.md first. R2.1 generated indices/diagrams are historical until regenerated. Next 02 DAT and typed block/lifetime then 03 static/dynamic serialization.

# XTypes R2.1 — 새 대화창 재개용 현재 체크포인트

저장소: ryudegel/dds-xtypes
활성 브랜치: xtypes-redesign-r2-1-impl-wire
기준: 원격 HEAD (이 파일을 포함한 커밋 또는 이후 커밋). 부모 94dc0f245ae050d65175389b5d1b50fa8c6dd848. 최초 원격 이관 76c5b43, 기존 base 1e6f1965. 고정 dds-cdr f9363e7a68124da5746da2ca1a2cc6383116c353.

## 새 창 시작 절차 (반복 작업 금지)
1. GitHub 활성 브랜치 HEAD 조회 및 이 파일 확인. AGENTS.md, RESUME.md의 최신 항목, design/r2_1/implementation/RESTART.ko.md, design/r2_1/IMPLEMENTATION_HISTORY.ko.md 읽기. 이전 로컬 ZIP 인계는 역사 기록; 원격 HEAD가 기준. 더 최신 커밋이 있으면 그 이력 확인.
2. 완료된 기존 소스 slice와 아래 설계 완료 범위를 확인. 동일 기능/클래스/다이어그램을 다시 설계하거나 구현하지 않는다. 계약/표준 결함 발견 시 근거·영향·수정 기록.
3. 다음 미완료 상세 설계부터 실제 GitHub 변경. coherent batch마다 계약 헤더/manifest 동일 확인, 변경 파일과 검증 범위 기록, 원격 HEAD 재조회. main/stable/다른 설계 브랜치/고정 Core 변경 금지, force push 금지. [skip ci] 사용, 수동 Actions 금지. 계정/창 잔여 한도를 직접 조회할 수 없으므로 매 배치마다 원격 checkpoint 보존.

## 현재 단계
상세 설계 진행 중, D1 NO-GO. 사용자 지시: 클래스·시퀀스·상태 설계 완료 → 독립 리뷰 및 승인 → 승인된 전체 구현 → 컴파일 → 모듈별 시험 → 통합시험. 컴파일/시험/CI를 먼저 수행하지 않는다. 기존 41 기능 책임/12 관리 번호는 이력 보존, runtime 11개 모듈과 독립 ddsgen 도구로 구분, 물리 타깃 수 고정 금지. XTypes의 개별 값 저장과 DDS HistoryCache는 분리; DDS history/instance/QoS/reader loan 중복 금지.

## 이번까지 완료한 설계/미검증 구현
- 기존 TypeArena/Builder/View/typed DAT, ordinary wire DTO/leaf evidence, fixed scalar key, Int32/Boolean array/sequence codec 및 loan, primitive generator: 기존 소스 재사용. 현 R2.1 신규 소스 컴파일/시험 미실행. 이전 시험 결과는 해당 SHA에만 적용.
- DAT 주소/권한/typed block/staging 및 HistoryCache 경계: 설계 동기화. DAT–DYN scalar/compound 접근 바인딩 및 root/union scalar/optional presence 선언 동기화.
- TypeInformation ordinary non-empty closure: 상세 설계 및 TOBJ_DTO/TW/TYPEID 계약 동기화, 기존 evidence 모델 재사용. 실제 구현·SCC·canonical fixture·aggregate budget 미완.

- TypeCompatibility: [WireSchema/Assignability/ConversionPlan 상세](design/r2_1/implementation/TYPE_COMPATIBILITY_DETAIL.ko.md) 및 WIRE_SCHEMA/COMP_NATIVE/COMP_EVIDENCE 선언 동기화. 기존 MinimalAssignability/RelatedKeyView 재사용. 규범 미결, producer/consumer 구현 및 독립 리뷰 남음.

- Serialization: [IR/SIZE/WirePlan 상세](design/r2_1/implementation/SERIALIZATION_DETAIL.ko.md), COMMON/IR/SIZE/DYN 설계 선언 동기화. 고정 Core 헤더 직접 대조. KeySizeProof/typed opcode/COMP-DAT binding/외부 쓰기 버퍼 한계 명시. 실제 구현/표준 미결/독립 리뷰 남음.

- [CodeGenerator 범위 결정](design/r2_1/implementation/CODEGEN_PHASE_BOUNDARY.ko.md): M11 GEN host 도구 최하위 후속 작업, 1차 runtime 자체 개발·독립 리뷰 제외(DEFERRED_GEN). 기존 GEN 소스 보존. STAT/SUP_STATIC/shared IR/SIZE 및 정적 타입 수작업/기존 fixture 검증은 1차 유지. 자동 생성기를 1차 build/test 선행 조건으로 삼지 않는다.

- TypeParser: [runtime 상세 설계](design/r2_1/implementation/TYPE_PARSER_DETAIL.ko.md), FRONT_SPI/FRONT_IDL/FRONT_XML 및 manifest 동기화. 기존 XML/ScopeRegistry/Builder/IntegerExpression 재사용, optional provider, bounded resolver, IDL subset 및 atomic publication 계약. 실제 구현/grammar matrix/독립 리뷰 남음.

- TypeDiscovery: [LOOK/REGISTRY/MATCH 상세](design/r2_1/implementation/TYPE_DISCOVERY_DETAIL.ko.md) 및 3개 계약 선언 동기화. DDS Core 기존 discovery/RPC/registry와 중복 금지, immutable evidence/pagination/assembly correlation 및 registration/endpoint pin, reader policy와 representation/revision 분리. 실제 구현/S05/S09/S12/S13/독립 리뷰 남음.

- TypeSupport: [상세 설계](design/r2_1/implementation/TYPE_SUPPORT_DETAIL.ko.md), SUP_STATIC/SUP_DYNAMIC/SUP_CONVERT/DDS_COMPOSE 동기화. native codec에서 identity/registry 의존 제거, explicit profile/initial values/typed bridge 및 DDS 광고·등록/4 builtin 분리. 기존 typed codec 재사용. 실제 구현/S05/S11 및 독립 리뷰 남음.

- LanguageBinding: [상세 설계](design/r2_1/implementation/LANGUAGE_BINDING_DETAIL.ko.md), DAT 및 7개 API 계약 동기화. 기존 Traditional/Modern type preview/interop/descriptor 재사용, common factory admission/loan/status 및 optional provider/import. 실제 public DynamicData 및 ABI/표준 검증 미완. 11개 runtime 관리 모듈 기본·상세 설계 후보 확보, 동결 아님.

- 최신 사용자 지시: CodeGenerator도 상세 설계와 전체 정합성 감사 포함. [GEN 상세](design/r2_1/implementation/CODE_GENERATOR_DETAIL.ko.md), 구현 최하위/1차 독립 리뷰 제외 유지. [전체 자체 감사](design/r2_1/implementation/INTEGRATED_DESIGN_AUDIT.ko.md) 41개 header baseline 40/41, role 수정, DAG 41/89 및 10 boundary assertions, closure 갱신. A01–A15 추적. 12개 모듈 설계 후보 확보, freeze 아님.

- 최신 사용자 명칭 확정: **ddsgen**. [독립 Python host 도구 설계 결정](design/r2_1/implementation/DDSGEN_DECISION.ko.md). C++ runtime IR/WirePlan 재사용 강제 제거. 이전 GEN C++ 계약/primitive 소스 보존. 실제 Python 상세 계약 및 인덱스 재정리는 후속. A04 parity 검증 여전히 OPEN.

- [교차 계약 보강](design/r2_1/implementation/CROSS_CONTRACT_REFINEMENT.ko.md): 활성 graph 40/82(외부 CDR 포함), ddsgen Python 독립, A04 강제 공유 제거/parity OPEN; A05 metadata-only static 준비(S05 실제 등록 차단), A07 paired registration/pin, A12 immutable BoundKeyHash. 기존 GEN C++ 자료 보존. 실제 구현 및 검증 미완.

- [공통 작업량·메모리·실패 계약](design/r2_1/implementation/RESOURCE_FAILURE_CONTRACT.ko.md): A08/A13 부분 설계 보강. pinned Core 실제 source/allocator 대조, outer reservation no refund vs Core rollback, actual owner capacity, failure/authority matrix. COMMON/DAT/LOOK/FRONT_SPI/API_COMMON 동기화. adapter/DOM cap/PSM per-method ABI 및 검증 미완.

- [공통 TypeSupport](design/r2_1/implementation/TYPE_SUPPORT_COMMON.ko.md): OMG 공개 API/RTI 참고와 공통 내부 실행 분리, SUP_COMMON 및 static/dynamic 상속, checked borrowed/owned sample, lazy static get_type projection, participant idempotence. 11 관리 모듈 유지, 활성 41/87 incl CDR, 전체 추적 42/94 incl 역사 GEN. 신규 개발 명칭은 DDS/DDS Core/dds-xtypes 등 중립 명칭 사용. 실제 ABI/구현/검증 미완.

- [공개 TypeSupport / print_data / CDR](design/r2_1/implementation/TYPE_SUPPORT_PUBLIC_PRINT_CDR.ko.md): OMG public logical contracts 7 names, derived conversions/factory, common bounded print and string, CDR borrow/exchange/attachment candidate. A09 partial, S05 and actual PSM/compatible conversion/persistent attachment quota/pass-through still OPEN. 4 contracts synchronized, active 41/87 unchanged.

- [표준 미결 감사](design/r2_1/implementation/STANDARD_REVIEW_WIRE.ko.md): S03/S04/S10 fresh text/source; 1.3 Table60/RTPS2.5 Table10.3 visual recheck, explicit Core profile support guard, flags/PL contracts. 16 decision ledger [현황](design/r2_1/implementation/STANDARD_REVIEW_R21.tsv), remaining inherited/deferred. COMMON header sync. A11 partial, S01/S02/S06/S07/S09 and A14 next, actual S05/adapter/fixtures open.

- [S03 승인 / Map·identity](design/r2_1/implementation/STANDARD_REVIEW_IDENTITY_MAP.ko.md): 기본 RTPS 송신 XTypes13 유지 사용자 승인, 1.4 beta 동일 ID; S02 count rule difference/Core zero-progress limit, S01 Minimal order discrepancy, S06 machine IDL omission. No Map default change. COMMON comment sync; 16 ledger updated. S07/S09 and A14 next, conformance open.

- [KeyHash/SCC 표준 검토](design/r2_1/implementation/STANDARD_REVIEW_KEY_SCC.ko.md): S07/S09 fresh text/source, example3 bound discrepancy, canonical projected size proof, SCC group/member measured extents separated. IR/SIZE/TYPEID sync; S07/S09 partial, SCC advertisement unsupported until size/proof resolved. Next A14 and residual standard/ABI gates.

- [A14 최신 인벤토리](design/r2_1/implementation/SOURCE_INVENTORY_AUDIT.ko.md): 139 경로(117 runtime/optional+1 historical host+21 draft), 35 누락 실제 구현 파일 추가, 13 기존 파일 변경 표시, 기존 클래스 382행 추적, 41 책임별 작업표+GEN deferred. 파일/Blob 대조 및 역할 후보, 클래스/함수 의미 전수 검증 아님. 소스 변경 없음. 다음 우선순위는 아래 인계와 최신 인벤토리의 미완료 행.

- [A14-B01 primitive codec/binding 감사](design/r2_1/implementation/SOURCE_SYMBOL_AUDIT_B01.ko.md): 11/11 source blob 일치, 6 class/template, 4 alias, 14 field, 27 method, 1 free function. 현재 제한 구현 재사용, 일반 IR/profile 및 checked owner 미완. 34 신규 runtime 중 11 감사 완료; 나머지 23 + 변경 13 = 36 경로. 제품 변경/compile/test 없음.

- [A14-B02 typed collection owner/allocator/Loan 감사](design/r2_1/implementation/SOURCE_SYMBOL_AUDIT_B02.ko.md): 9/9 source blob 일치, 172 symbol records. 공통 typed storage/lease 및 equal-allocator staging 재사용; root-wide authority/quota/journal 미완. A14 20/47, 잔여 신규 14+변경 13=27. 제품 변경/compile/test 없음.

- [A14-B03 string/map/union/scalar/structure 감사](design/r2_1/implementation/SOURCE_SYMBOL_AUDIT_B03.ko.md): 7/7 source blob 일치, 160 symbol rows, changed source 2 및 prior class 7 rows 연결. 구조체/collection preview Loan root lifetime 차이 명시, generic root revoke 별도. A14 27/47, 잔여 신규 9+변경 11=20. 제품 변경/compile/test 없음.

- [A14-B04 TypeObject wire/identity/KeyHash 감사](design/r2_1/implementation/SOURCE_SYMBOL_AUDIT_B04.ko.md): 9/9 source blob 일치, 187 symbol records; 3 prior class rows current match, 1 moved nested class historical link. 기존 Core framing/identifier/Key writer 재사용, generic evidence/edition/KeyHash proof 및 SCC 잔여. A14 36/47, 신규 3+변경 8=11. 제품 변경/compile/test 없음.

- [A14-B05 annotation/metadata/TypeRef/equality/view 감사](design/r2_1/implementation/SOURCE_SYMBOL_AUDIT_B05.ko.md): 6/6 source blob 일치, 250 symbol rows, prior class 20 current match. 기존 immutable identity/sidecar/layout 재사용, live DAT authority 및 PSM 계약 별도. A14 42/47, 신규 1+변경 4=5. 제품 변경/compile/test 없음.

- [A14-B06 TypeArena/Builder/DTO 감사](design/r2_1/implementation/SOURCE_SYMBOL_AUDIT_B06.ko.md): 2/2 source blob 일치, 451 symbol rows, prior class 21 current match / DTO 47 moved. 기존 sole publish engine 및 분리 DTO 재사용. A14 44/47, 신규 0+변경 3. 제품 변경/compile/test 없음.

- [A14-B07 Complete TypeObject native import 감사](design/r2_1/implementation/SOURCE_SYMBOL_AUDIT_B07.ko.md): 1/1 source blob 일치, 76 symbol rows, 3 prior class matches, DTO 31 prior moved rows retained. Existing native import and publication reused; verified identity, source witnesses and SCC scope separate. A14 45/47, 변경 2 remain. 제품 변경/compile/test 없음.

- [A14-B08 Minimal projection/closure/equivalence/assignability 감사](design/r2_1/implementation/SOURCE_SYMBOL_AUDIT_B08.ko.md): 1/1 source blob 일치, 155 symbol rows, 12 prior current matches / 16 prior DTO moves retained. Conservative proof and three-state compare preserved; S01/S06/S09, Minimal annotation Int8/UInt8 admission discrepancy tracked. A14 46/47, 변경 1 remain. 제품 변경/compile/test 없음.

- [A14-B09 TypeGraphDraft 감사](design/r2_1/implementation/SOURCE_SYMBOL_AUDIT_B09.ko.md): 1/1 source blob 일치, 137 symbol rows, 6 prior current matches. Draft owner, import/remap, staged vs validated edit and sole arena publication preserved. A14 상세 queue 47/47 종료 (전체 설계/구현 완료 아님). 제품 변경/compile/test 없음.

- [I01 active source index](design/r2_1/implementation/active_design/README.ko.md): A14 9 ledgers (1640 direct records) + 207 prior-only, 1847 unique rows, 382 historical reconciled (120 linked / 55 historical-only); 11 group source indexes, 70 prior-only path evidence gaps explicit. Design declarations/relationships and sequence/state regeneration next.

- [I02 active declaration/class diagrams](design/r2_1/implementation/active_design/DESIGN_CLASSES.ko.md): 42/42 current manifest/header body matches, 41 active/87 edges closure matches, 313 active declaration/retained reference records, 11 management class/interface docs and DOT, exact full contract text. Lexical relations/ambiguities separately marked; not AST/render/ABI proof. I03 sequence/state next.

- [I03 integrated sequence/state](design/r2_1/implementation/active_design/DESIGN_FLOWS.ko.md): 14 sequence/13 state diagrams, 166 messages/127 transitions, 145 API name links, 44 source blob links; 11 groups. Text structure only, no rendering/runtime/ABI proof. I04 review trace/gates next.

- [I04 review and gate reconciliation](design/r2_1/implementation/active_design/REVIEW_RECONCILIATION.ko.md): 65+18=83 existing review trace/handoff rows, 238 evidence blob links, all OPEN and independent closure 0. G1–G7 OPEN, S01–S16 preserved incl S03 approved policy only, S05 blocked, beta deferred. 17 State scope refs (14 nested definitions/3 own forward declarations) resolved overlay, raw originals not newly read. Next I05 physical/method/remaining contracts.

- [I05-A physical ownership](design/r2_1/implementation/active_design/PHYSICAL_OWNERSHIP.ko.md): 139 inventory path/blob match, 81/81 detail headers in 14 legacy INTERFACE owners, 26 actual library declaration rows, 33 selected files/60 literal includes, wire 14/static 13 leaf allowlists text closure matched. Existing wrappers/DTO separation retained; actual physical freeze/build/link/install pending. I05-B method/failure authority and residual contract audit next.

- [I05-B/I06 integrated review](design/r2_1/implementation/active_design/INTEGRATED_REVIEW_R21.ko.md): 334 Status declaration records (5 friend excluded), 1 document conflict corrected Q06 consumed unchanged, 7 further open risks, 15 A-items reconciled. [Independent review request](design/r2_1/implementation/active_design/INDEPENDENT_REVIEW_REQUEST_R21.ko.md) prepared; independent review not executed. D1 NO-GO, all G1–G7 OPEN.

- [Claude 제한형 리뷰 자료](design/r2_1/implementation/active_design/claude_review/README.ko.md): source basis `fbb717b409a18e82e2a1084d59729aac79108b22`, A DAT/Loan, B codec/key, C model/evidence. 각 파일 독립 plain Markdown, selected actual source and contract extracts with blob/line provenance; 전체 리뷰 대체 아님, review pending.

## 다음 배치 (아직 미완료)
0. **새 창 첫 작업**: [A14 감사](design/r2_1/implementation/SOURCE_INVENTORY_AUDIT.ko.md) 및 [SOURCE_INVENTORY_R21](design/r2_1/implementation/SOURCE_INVENTORY_R21.tsv), [CLASS_CARRY_FORWARD_R21](design/r2_1/implementation/CLASS_CARRY_FORWARD_R21.tsv), [IMPLEMENTATION_QUEUE_R21](design/r2_1/implementation/IMPLEMENTATION_QUEUE_R21.tsv) 확인. A14 상세 감사 queue 47/47 완료, CLASS_FUNCTION_SCAN_REQUIRED 및 CHANGED_REVIEW_REQUIRED 잔여 0. B01–B09 완료 파일 반복 금지; 근거 blob/commit 유지. GEN 1 historical deferred. I01 active source index 병합 완료. I02 current CONTRACTS/header declaration index 및 class diagrams 완료. I03 sequence/state diagrams 통합 및 name-level trace 완료. I04 review trace 65+18/G1–G7/S01–S16 대조 및 I02 State scope 17개 해소 완료(3 forward-only body 미확정). I05-A physical ownership/include/allowlist text audit 완료. I05-B/I06 integrated self-review and independent request prepared. R2.1 independent findings received; superseded by R2.2 queue at top; exact non-Status/public PSM mapping, prior-only evidence gaps, semantic/render and actual physical/ABI/standard proofs still pending. No implementation before approved D1 scope. 139 inventory paths 전체의 상세 AST 감사 완료로 간주하지 않는다. 기존 382 레코드/이전 다이어그램을 최신 전수 완료로 간주 금지. 창 한도 수치는 조회 불가, coherent batch마다 checkpoint commit 유지.

1. 전체 자체 감사 후속: A09/A11/A14 계약·표준·이관 감사, A08/A13 잔여 adapter/allocator/DOM/PSM per-method 근거 추적, A05/A07/A12 잔여 ABI/검증 및 A04 parity 추적, source/class migration 및 original review trace 전수 대조, 파생 diagram/index 재생성(컴파일 금지), S01–S16 및 G1–G7 근거 확인. GEN 상세 설계는 포함, 자체 구현·1차 독립 리뷰만 DEFERRED_GEN. S05 실제 DDS ABI 등 표준 미결은 근거 확보 전 승인/구현 확대 금지.
2. 독립 리뷰 제출 가능 gate 확인 및 자료 준비. 모든 gate 상태를 사실대로 기록. D1 승인 뒤 기존 구현 재사용하여 신규 기능 구현, 이후에만 컴파일·시험.

3. 후속 GEN: 1차 runtime 개발·검증 이후 확정 설계에 따른 별도 구현/리뷰 및 생성 결과 검증. 기존 gate/지적은 GEN 전용과 공용으로 구분하고 삭제하지 않는다.

현재 체크포인트는 설계이며 제품 소스 변경/컴파일/시험을 주장하지 않는다. 새 창 프롬프트: “ryudegel/dds-xtypes의 xtypes-redesign-r2-1-impl-wire 최신 HEAD에서 CURRENT_CHECKPOINT.ko.md와 AGENTS.md를 읽고 다음 미완료 설계부터 계속 진행해. 원격에 커밋하고 HEAD를 검증해.”
