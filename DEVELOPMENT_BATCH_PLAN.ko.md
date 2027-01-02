## 2027-01-02 · DDS XTypes v2.4.0-rc.1 · B55

[후보 변경 근거와 B56·B57 실행 방법](design/r2_4/B55.ko.md) · [B54 수정](design/r2_4/B54.ko.md) · [B53 성능 기준](design/r2_4/B53.ko.md)

후보 브랜치는 `release/xtypes-v2.4.0-rc.1`이다. 개발본 05f66974와 main 783cd290을 통합하고 DDS CDR cc73df35를 고정했다. B54 Clang 후속 두 건 통과와 후보 전체 검증을 구분한다. B56 full과 B57 both-vendors는 동일한 40자리 후보 SHA로 별도 수동 실행한다. 두 시험은 결과 대기 중이다. B06 Bitset 샘플 전송과 B33 최종 승인을 보류한다. 독립 검토는 면제했다. B58 베이스라인과 main 병합은 미확정이다.

### 이전 기록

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

## 2026-12-29 · DCR-778 · 혼합 기본형 송수신

[설계와 검증 범위](design/r2_3/HOT_PATH_DCR768.ko.md). DCR-776 [선택 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52406333117) 성공. DCR-777 [벤더 비교](https://github.com/ryudegel/dds-xtypes/actions/runs/52411872564) 성공, 기본 22/28, 기존 확장 79/112, GNSS·IMU·배터리 28/36 우세. DCR-778은 Core 508825bf로 3개 pin을 갱신했다. Linux·Windows ON에서 Core cdr_value와 기존 코덱 3종 성공 후 벤더 비교 예정. B28 IN_PROGRESS / B18 유지 / AR-008 PARTIAL / 009b HOLD / B32 HOLD / 제품 NO-GO. 아래 기록은 이전 시점이다.

## 2026-12-29 · DCR-777 · B28 IN_PROGRESS

[실행 52406333117](https://github.com/ryudegel/dds-xtypes/actions/runs/52406333117)은 DCR-776 소스 d164efdd81a34c3840881ec065a68dc07b0e0bf5의 codecs-then-vendors다. gate 성공, Linux·Windows ON 코덱 3종 이후 벤더 조건부 실행. 결과 확인은 사용자 담당이다. DCR-777 [응용 표본](benchmarks/README.ko.md)은 이 실행에 포함되지 않고 미검증이다. 선행 결과 확인 후 실패를 먼저 수정하고 성공 시 최신 HEAD의 vendors만 선택한다. Core 15102fd8, B18 유지, B32 HOLD, 제품 NO-GO.

# DDS XTypes R2.3 공식 배치 개발 계획

2026-12-17 사용자 확인 및 저장 요청. 기준 HEAD 73d39975ee9c48d1d17213f1aa4a45ef66e9cc8a (DCR-587). 기존 DCR-578 상위 순서와 승인 계약 유지. 이 문서는 대화에서 합의한 B01~B33 관리 번호의 기준이다. 기존 DCR 이력을 변경하지 않는다.

## 단계

B01~B04 직렬화 엔진 → B05~B10 DynamicData 및 타입 진화 → B11~B16 TypeObject 및 Discovery → B17~B24 Parser/Binding/Static → B25~B27 전체 설계 및 결함 감사 → 구현 완료 판정 → B28~B33 빌드/시험/검증 → R2.3 릴리스 판정.

## 배치별 범위 및 완료 기준

| 배치 | 개발 영역 | 관련 AR 결함 | 작업 범위 | 완료 기준 |
|---|---|---|---|---|
| B01 | Plan 저장 및 바인딩 통합 | P0-01,P1-02 | 배타적 Plan 저장, 공통 bind, 불변 TX/RX 재사용 | 실행 객체에 하나의 유효 Plan |
| B02 | Primitive 실행 통합 | P0-01,P1-02 | scalar, String8/16, Array/Sequence bulk, 예산 및 메모리 최적화 | 공통 실행 최적화 경로 |
| B03 | FinalAggregate 실행 통합 | P1-02 | FINAL 필드 순회, 중첩 구조체, flat layout, size 중복 제거 | 공통 실행 내부 최적화 |
| B04 | WirePlan 및 Size 통합 | P0-01,P1-02 | GraphSizer/GraphMaximum, optional/union/mutable, DHEADER, prefix/exact/framed, 최대 증명 | 동일 와이어 정책; Core probe 잔여 명시 |
| B05 | DynamicData 메모리 관리 | P0-05,P1-03 | tombstone 회수, stage 변경분 journal, generation/loan, allocator peak, 실패 원자성, enum 인덱스 | 회수·수명·예산·원자성 계약 충족 |
| B06 | Bitset 와이어 지원 (HOLD) | P0-02,P2-12 | holder 정책, XCDR1/2 규범 근거, codec/size/maximum, TypeObject/schema/assignability | 근거 있는 샘플 wire 지원 및 메타데이터 일치 |
| B07 | External 처리 | P0-02 | 소유권, struct/union/collection, static/dynamic, optional 조합 | 허용되는 external 전 범위의 접근과 수명 계약 |
| B08 | TryConstruct 일반화 | P0-02 | DISCARD, USE_DEFAULT, TRIM, 선언 기본값, 복합 타입; malformed writer와 구분 | 적용 가능한 reader 정책 및 실패 원자성 |
| B09 | 다단계 타입 진화 | P0-02 | 중첩, APPENDABLE/MUTABLE, union, sequence/array/map, reader 초기화, writer 생략, MU, scratch 비용 | 방향성 변환 및 단일 발행 |
| B10 | DynamicData API 및 동등성 | P1-06,P1-13 | clear, equals, get_type, map/union, bitset/bitmask, float128, 독립 동등 타입, 양 PSM | 표준 API 및 의미 정합성 |
| B11 | TypeObject 송신 Projection | P0-03 | Complete/Minimal, TypeIdentifier, EquivalenceHash, TypeInformation, dependency, 광고 | native 투영과 광고 근거 일치 |
| B12 | Complete/Minimal 검증 통합 | P1-12,P2-04 | VerifiedTypeEvidence, 공통 검증, hash/canonical 중복 제거, evidence 재사용 | 검증 권위 단일화 |
| B13 | SCC 재귀 타입 처리 | P0-03,P1-12 | 자기/상호 재귀, canonical ordering/hash, 혼합 의존성, 호환성, 부분 공개 방지 | 폐쇄 SCC 검증 및 원자적 공개 |
| B14 | Assignability 단일화 | P1-01 | WireSchema, MinimalAssignability, 방향성, TypeConsistency, key/strong, collection/union/재귀 | 단일 의미 판정 및 변환 근거 |
| B15 | TypeLookup 서비스 | P0-01 | getTypes/getTypeDependencies, continuation, correlation, assembly, timeout/cancel, peer limits, lease | 검증된 결과 원자적 등록 |
| B16 | TypeRegistry 및 EndpointMatch | P0-01 | 등록/해제/충돌, 수명, pending evidence, lookup 후 재판정 | 등록 및 매칭 수명 계약 |
| B17 | IDL Parser | P0-04 | annotation site, default/min/max/range/unit/verbatim/topic/data_representation, enum/bitmask, 상수식 | 표준 선언 의미 전달 |
| B18 | XML Parser | P2-07 | module/include, bitset, annotation, union 문자 label, IDL 동등성, 의존성 격리 | 동등 타입 생성 |
| B19 | TypeBuilder 및 모델 | P1-04,P2-01,P2-02,P2-03 | freeze, 편집 복사, descriptor, provenance, union ID 및 상속 확장 | 모델 의미 및 비용 개선 |
| B20 | Traditional C++ Binding | P1-06 | 표준 API, DynamicDataFactory/BuilderFactory, 독립 사용 | Traditional API 계약 |
| B21 | Modern C++ Binding 및 PSM 분리 | P1-07,P1-09,P1-10 | 표준 API, 중간 binding, PsmDynamicCodec, 전역 parser/factory | 양 PSM 독립 및 공통 의미 |
| B22 | Static Codec 일반화 | P1-11 | boolean/octet, primitive collection, string/wstring, 중첩, array, enum/union, appendable/mutable | DAT 비의존 static codec |
| B23 | KeyHash 및 KeyProjection | P1-08,P2-10 | 상속/중첩/enum/bitmask, 허용 collection/union key, canonical XCDR2, 직접 16바이트/MD5 | static/dynamic key 일치 |
| B24 | Static/Dynamic 변환 및 성능 개선 | P2-08,P2-09,P2-10,P2-11 | 변환, StaticArrayField, heap/string copy, 검색/정렬, 대형 collection, 실수 진단 | 중복 비용 제거 및 기능 보존; 성능 실측 후 |
| B25 | 모듈 의존성 및 파일 구조 | 종합 | Foundation, NativeSchema/IR, DAT/Discovery, 파일/상수, CMake/install, 단일 Core | 책임 경계 및 순환 의존 제거 |
| B26 | 전체 설계·소스 정합성 | 종합 | 42 계약, 전체 제품 소스, 클래스/함수 추적, 누락/중복/미사용, 설계 및 문서 갱신 | 42 계약 메서드별 추적 |
| B27 | AR-008 최종 결함 감사 | 종합 | 32건 P0 5/P1 13/P2 12/P3 2, 근거 및 독립 판정 | 32건 처리 근거 확보 및 구현 완료 gate |
| B28 | 최초 전체 컴파일 및 빌드 | 종합 | Windows/Linux C++17, configure/build/link/install 및 오류 수정 | 전체 빌드 성공 |
| B29 | 단위시험 및 모듈 독립성 | 종합 | 단위 fixture, 모듈/PSM 독립성 | 시험 결과 기록 |
| B30 | 통합시험 및 메모리 안정성 | 종합 | 통합, 실패 원자성, 수명, allocator 및 스트레스 | 안정성 결과 기록 |
| B31 | OMG 표준 적합성 및 벤더 상호운용 | 종합 | RTI Connext, Fast DDS, OpenDDS, Cyclone DDS, XCDR1/2 및 [OMG Shapes 625쌍](tests/interop/README.ko.md) | 표준 및 상호운용 증거 |
| B32 | 성능 및 대용량 스트레스 | 종합 | static/dynamic, bulk, 진화, TypeObject, allocation/peak, 64KiB/1MiB/10MiB 이상 | 실측 결과 및 회귀 판정 |
| B33 | 최종 독립 리뷰 및 릴리스 판정 | 종합 | 독립 검토, 미해결 결함, gate, 릴리스 판정 | R2.3 최종 판정 |

## 2026-12-22 사용자 결정 · DCR-609

B06은 XTypes 1.3 기준으로 보류한다. XCDR1/XCDR2 Bitset 샘플 전송은 미지원(Unsupported)이다. 로컬 값 처리 및 TypeObject 메타데이터는 별개다. 별도 확장 프로필을 도입하지 않는다. 위 완료 기준은 재개 시 적용하며 HOLD를 완료로 집계하지 않는다. B05, B07~B10의 이후 구현 보고는 DCR-627에 기록했다.

## 관리 규칙

- 번호 및 범위 임의 변경 금지. 변경 필요 시 사용자 승인과 이력 기록.
- 상태는 [DEVELOPMENT_BATCH_STATUS.tsv](DEVELOPMENT_BATCH_STATUS.tsv)에서 관리한다. IMPLEMENTED는 구현 보고 상태이며 시험/독립 검증 완료가 아니다. OPEN은 잔여 작업으로 기존 코드가 없다는 뜻이 아니다.
- DCR-586의 B05~B06 표기는 공식 B05로 재분류한다. DCR-587의 B07~B08 표기는 external=B07, bitfield=B06으로 재분류한다. 기존 커밋/체크포인트 이력 보존. 당시 상태는 이력으로 보존한다. [DCR-621~627 구현 대조 결과](design/r2_3/B05_B10_DCR627.ko.md)와 상태 원장을 우선 참조한다.
- [B11~B16 구현 및 세부 보류 항목](design/r2_3/B11_B16_DCR638.ko.md)을 확인한 후 B17 IDL Parser부터 진행한다. 세부 HOLD는 구현 완료에 포함하지 않는다. B06은 보류 상태로 유지한다. B01~B04의 기존 컴파일 API 및 Core probe 잔여는 B26 감사에서 재확인한다.
- 각 배치에서 실제 변경 파일, DCR/커밋, 결함, 잔여 범위, 검증 상태를 갱신한다. AR-008 PARTIAL / 009b HOLD / NO-GO 유지. 기존 32건 독립 판정 PENDING.
- B27 구현 완료 판정 전 configure/build/compile/link/install/test/CI/benchmark 금지. 성능 NOT MEASURED. main, DynamicType, pinned Core, canonical 계약 보호. [skip ci] 및 비강제 expected HEAD 갱신.

## 2026-12-23 · B17~B24 변경

[구현 보고와 세부 HOLD](design/r2_3/B17_B24_DCR652.ko.md)를 우선한다. PARTIAL은 코드가 반영됐지만 배치 완료 기준 중 미해결 사항이 있음을 뜻한다. 원장은 배치별 최신 소스 커밋을 표시한다. 다음 B25 감사에서 새 의존성과 잔여 항목을 함께 추적한다.

## 2026-12-23 · 추가 구현 6건 · DCR-653~663

소스 HEAD 1718cb515a5d0963264930d63956e5ff2cbb6fc0. [함수별 근거와 범위](design/r2_3/B18_B23_DCR663.ko.md) 및 [배치 원장](DEVELOPMENT_BATCH_STATUS.tsv)을 우선한다. H18-2, H19-1, H19-2, H21-1, H22-1, H23-1의 소스와 회귀 사례를 반영했다. DCR-657로 조건부 union 상속 유지, DCR-662로 APPENDABLE 송신 스키마 필수화. B18은 H18-1로 PARTIAL, B19·B21·B22·B23은 보고 범위 IMPLEMENTED. B06, H13-1~3, H15-1 유지. 다음 B25 의존성 감사. B27 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO / 독립 검토 PENDING.

## 2026-12-23 · B25 모듈 의존성 및 파일 구조 · DCR-664~666

소스 HEAD 8ed2b7640d2b9de1f6546f8d52661bb647031223. [감사 근거 및 변경된 링크 경계](design/r2_3/B25_DCR666.ko.md) · [모듈 의존성](design/r2_3/B25_MODULE_DEPENDENCIES.tsv) · [배치 상태](DEVELOPMENT_BATCH_STATUS.tsv). B25 소스 구현 및 정적 검토 반영. wire_schema, native_schema, binding_full 분리. FullBindingContext 소비자는 dds::xtypes_binding_full을 사용한다. 다음 B26은 계약 42개와 제품 코드의 메서드별 정합성 감사다. B06, H13-1~3, H15-1, H18-1 유지. B27 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO / 독립 검토 PENDING.

## 2026-12-24 · B26 계약 추적 · DCR-667~668

소스 HEAD ff16cabb51e8e97c0a0ec78a34758c39979b4cc8. [B26 감사](design/r2_3/B26_DCR668.ko.md) · [메서드별 대조](design/r2_3/B26_METHOD_TRACE.tsv) · [제품 원장](design/r2_3/B26_PRODUCT_INVENTORY.tsv). 앞으로 규모는 같은 기능의 헤더와 분리된 구현을 한 단위로 집계한다. 제품 152단위(물리 파일 179개). 계약 42개에서 선언 539건과 경계 4건 추적. OPEN 162건은 삭제 선언을 포함한 미대응 후보이며 B27에서 정합성을 재검토한다. APPENDABLE 상한 질의의 MUTABLE 오인 수정. 기존 B06, H13-1~3, H15-1, H18-1 유지. 다음 B27 AR-008 32건 감사. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO / 독립 검토 PENDING.

## 2026-12-24 · B27 정합성 및 결함 감사 · DCR-669~671

소스 HEAD 86403a842a3c979cc07d79d83fc4e671ae3871f0. [B27 판정](design/r2_3/B27_DCR671.ko.md) · [32건 근거](design/r2_3/B27_AR008.tsv) · [계약 대조](design/r2_3/B27_METHOD_TRACE.tsv) · [제품 원장](design/r2_3/B27_PRODUCT_INVENTORY.tsv). TypeLookupService 설치 목록 누락 정정으로 153단위(180파일). 루트 키·표본 크기 공통 질의와 LOOK clock 접근 보완. 기존 OPEN 162건 중 18건 대응 후보, 잔여 144건. B27 PARTIAL, 독립 판정 0/32. 다음은 COMMON·DYN·SIZE·SUP_COMMON과 LOOK·REGISTRY 계약 차이 보완. B06, H13-1~3, H15-1, H18-1 유지. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO.

## 2026-12-24 · DDS-CDR Adapter 책임 재설계 · DCR-672~673

소스 HEAD 7cfe5e05666ec18ee04aa8f7180e7ca0de561200. [설계·이관·링크 영향](design/r2_3/CDR_ADAPTER_DCR673.ko.md) · [원장](design/r2_3/B27_PRODUCT_INVENTORY.tsv). 기존 wire 헤더 37개를 11개 책임 그룹으로 관리한다. 키 투영·표본 변환·조회 서비스 구현 분리. 기존 공개 경로 유지. TypeLookupService 사용자는 기존 wire 라이브러리에 링크한다. 제품 153단위(183파일). B27 PARTIAL, 다음 COMMON·DYN·SIZE·SUP_COMMON 및 LOOK·REGISTRY 잔여 계약. 기존 HOLD 유지. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO / 독립 검토 PENDING.

## 2026-12-24 · B27 후속 구현 · DCR-674~681

소스 b9f6022151545c6f2a10e679a0cff37a62647b4e. [구현·남은 계약·GitHub Actions 실행 조건](design/r2_3/B27_DCR681.ko.md). 프로필·크기 증명·키 해시·진단 출력, 조회 사용량·매핑·삭제, 일괄 등록 보완. OPEN 126건은 삭제 선언 24건 포함. 다음 공통 프로필/수신 정책, lease, GEN·TXT·DDS_COMPOSE의 범위 대조 및 독립 검토. B27 PARTIAL. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 컴파일 및 시험은 GitHub Actions로 진행한다. 저장소 공개 전환은 사용자가 결정한다. B06, H13-1~3, H15-1, H18-1 유지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO / 독립 검토 PENDING.

## 2026-12-24 · B27 DCR-682~685

소스 4ee337bcb8d7dd7be342fc02c330a202e353d92a. [수신 정책·광고 수명·호스트 생성기](design/r2_3/B27_DCR685.ko.md). 동적 graph 복수 수신, paired endpoint와 양쪽 의존 본문 보호, 원시 컬렉션 헤더 생성 확장. 다음 정적·동적 공통 정책, GEN 전체 모델, TXT·DDS_COMPOSE 계약 및 독립 검토. OPEN 124건(삭제 선언 24 포함). B27 PARTIAL, B28~33 HOLD. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 컴파일·시험은 GitHub Actions. 공개 전환은 사용자 결정. B06, H13-1~3, H15-1, H18-1 유지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 독립 판정 0/32 / 제품 NO-GO.

## 2026-12-24 · B27 DCR-686~696 · 설계 미결 124건 대조

소스 b2e07dd615c681e1c700dc471152207de7f8a505, 중간 저장 848447bdc29322783506f21e4758f33c44718bd8. [구현과 잔여 범위](design/r2_3/B27_DCR696.ko.md) · [124건 상세](design/r2_3/B27_DCR685_OPEN124.tsv). NAME 369 / RELATED 158 / OPEN 12 / BOUNDARY 4. 112건은 구현 위치 또는 대체 경로를 연결했으며 검증 완료 판정이 아니다. 다음 GEN 6, 정적 복합 등록·변환 3, TXT 2, TYPEID 1 및 대체 경로 독립 검토. 제품 154단위·184파일. B27 PARTIAL, B28~33 HOLD. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 컴파일과 시험은 GitHub Actions. 공개 전환은 사용자 결정. B06, H13-1~3, H15-1, H18-1 유지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 독립 판정 0/32 / 제품 NO-GO.

## 2026-12-24 · B27 DCR-697~703 · 미결 계약 후속 구현

소스 fc4bc268f9d2e220128094ad4b2fe3710666b6d2. [구현 근거와 잔여 범위](design/r2_3/B27_DCR703.ko.md) · [124건 추적](design/r2_3/B27_DCR685_OPEN124.tsv). NAME 369 / RELATED 162 / OPEN 8 / BOUNDARY 4. 정적 등록·변환 3건과 ordinary identity 1건은 대체 구현 경로로 연결했다. 남은 GEN 6, TXT 2. 제품 154단위·185파일. NativeDataText.cpp는 NativeData와 같은 단위. B27 PARTIAL, B28~33 HOLD. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 GitHub Actions, 공개 전환은 사용자 결정. B06, H13-1~3, H15-1, H18-1 유지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 독립 판정 0/32 / 제품 NO-GO.

## 2026-12-27 · B27 DCR-704~709 · GEN 및 TXT 후속 구현

소스 dfaa24aee4e7832583b0a2f61962fbb6f03daa0a. [변경 근거와 잔여 범위](design/r2_3/B27_DCR709.ko.md) · [124건 추적](design/r2_3/B27_DCR685_OPEN124.tsv). GEN 중첩 FINAL과 스칼라 배열 필드, 선택형 manifest, TXT 중첩 JSON·스칼라 컬렉션과 XML 단순 내용 처리를 확장했다. NAME 369 / RELATED 162 / OPEN 8 (GEN 6, TXT 2) / BOUNDARY 4. 제품 154단위·185파일. B27 PARTIAL, B28~33 HOLD. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 GitHub Actions, 공개 전환은 사용자 결정. B06, H13-1~3, H15-1, H18-1 유지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 독립 판정 0/32 / 제품 NO-GO.

## 2026-12-27 · B27 DCR-710~713 · 상속 필드 및 복합 컬렉션

소스 f6cdca91b1e9403a6dd02b4521fffd13859f287d. [변경 근거와 잔여 범위](design/r2_3/B27_DCR713.ko.md) · [124건 추적](design/r2_3/B27_DCR685_OPEN124.tsv). GEN은 FINAL 부모 필드를 단일 구조체에 먼저 배치하고 명시적 namespace를 지원한다. TXT는 JSON 복합 컬렉션과 다차원 배열을 처리한다. NAME 369 / RELATED 162 / OPEN 8 (GEN 6, TXT 2) / BOUNDARY 4. 제품 154단위·185파일. B27 PARTIAL, B28~33 HOLD. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 GitHub Actions, 공개 전환은 사용자 결정. B06, H13-1~3, H15-1, H18-1 유지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 독립 판정 0/32 / 제품 NO-GO.

## 2026-12-27 · B27 DCR-714~719 · XML 표본, JSON Map·Union 및 GEN

소스 fa2cc8f43db30cc3899b90ec64bc25f8b3d3f08e. [변경 근거와 잔여 범위](design/r2_3/B27_DCR719.ko.md) · [124건 추적](design/r2_3/B27_DCR685_OPEN124.tsv). TXT는 비한정 XML 구조체 문서 일부와 JSON Map·Union, GEN은 선언 scope 선택과 FINAL 스칼라 Union 헤더를 지원한다. B18 타입 정의 XML과 구분한다. NAME 369 / RELATED 162 / OPEN 8 (GEN 6, TXT 2) / BOUNDARY 4. 제품 154단위·185파일. B27 PARTIAL, B28~33 HOLD. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 GitHub Actions, 공개 전환은 사용자 결정. B06, H13-1~3, H15-1, H18-1 유지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 독립 판정 0/32 / 제품 NO-GO.

## 2026-12-27 · B18 및 B27 DCR-720~730 · GEN·TXT 구현과 기준 대조

소스 30aec213d76b464700b5de53ab9431bc51d472dd. [변경 근거 및 재개 조건](design/r2_3/B27_DCR730.ko.md) · [124건 추적](design/r2_3/B27_DCR685_OPEN124.tsv). GEN의 문서·프로파일·등록 증거·상속 경로와 TXT의 유한 Float128·XML 컬렉션·네임스페이스·Union을 추가했다. NAME 371 / RELATED 162 / 제품 OPEN 6 (호스트 GEN 6) / BOUNDARY 4. 제품 154단위·185파일. H18-1은 XTypes 1.3 Annex A에 bitset 선언이 없어 미지원 진단만 보강했다. B18·B27 PARTIAL, B28~33 HOLD. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 GitHub Actions, 공개 전환은 사용자 결정. B06, H13-1~3, H15-1 유지. NOT RUN / 성능 NOT MEASURED / AR-008 PARTIAL / 009b HOLD / 독립 판정 0/32 / 제품 NO-GO.

## 2026-12-27 · B27 DCR-731~734

소스 63e3fa47f539b3a049901e2280c953d4b8716440. [변경 근거](design/r2_3/B27_DCR734.ko.md) · [GEN 호스트 6건](design/r2_3/B27_GEN_HOST.tsv). 별도 등록 헤더 선택, 혼합 XCDR 수신 정책과 프로파일 지정 생성 진입점을 반영했다. B18은 사용자 지시로 현 상태 유지. 다음은 독립 검토에서 GEN 범위와 AR-008의 잔여 조건 대조. B06, H13-1~3, H15-1, H18-1 유지. B27 PARTIAL · AR-008 PARTIAL · 009b HOLD · 독립 판정 0/32 · 제품 NO-GO. B28~33 HOLD. B27 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 GitHub Actions 사용, 공개 전환은 사용자 결정. NOT RUN.

## 2026-12-27 · B27 DCR-735~737

소스 86b83d6627ba457e8b0f23a36b9ced8798b49ca5. [GEN 중첩 타입과 소비 시험](design/r2_3/B27_DCR737.ko.md). render_record의 깊이 오류 전달과 중첩 타입명 충돌을 수정했다. generated_static_consumer는 두 매핑의 헤더와 Union 왕복을 다루는 미실행 시험이다. B18 현 상태 유지. B06, H13-1~3, H15-1, H18-1 유지. B27 PARTIAL · AR-008 PARTIAL · 009b HOLD · 독립 판정 0/32 · 제품 NO-GO. B28~33 HOLD. B27 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 GitHub Actions 사용. 공개 전환은 사용자 결정.

## 2026-12-27 · B27 DCR-738~739 · 독립 검토 대기

대상 소스 2e407abcd0fec6b1e47675dbb292b823d0a6ec35. [독립 검토 자료 32건](design/r2_3/B27_INDEPENDENT_REVIEW_DCR739.ko.md) · [판정 원장](design/r2_3/B27_AR008.tsv). 프레임 헤더보다 작은 송수신 한도와 실패 시 출력 보존을 반영했다. 다음은 작성자와 독립된 검토자의 항목별 판정이다. B18과 B06, H13-1~3, H15-1, H18-1 유지. B27 PARTIAL · AR-008 PARTIAL · 009b HOLD · 독립 판정 0/32 · 제품 NO-GO. B28~33 HOLD. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 GitHub Actions 사용. 공개 전환은 사용자 결정.

## 2026-12-27 · B27 DCR-740 · 독립 검토 인계

검토 대상 HEAD c43088155fedc8f6f2e2a7d4ae07e89d07d97110 (제품 소스 DCR-738). [검토 지시서](design/r2_3/review_DCR740/00_REVIEW_REQUEST.ko.md) · [32건 판정 양식](design/r2_3/review_DCR740/01_REVIEW_RESULTS.tsv) · [신규 결함 양식](design/r2_3/review_DCR740/02_NEW_FINDINGS.tsv) · [표준 출처](design/r2_3/review_DCR740/03_STANDARD_REFERENCES.md). 검토 자료와 양식만 추가했다. 검토자는 작성자와 구분하며 독립 판정 0/32. B18 현 상태 및 B06, H13-1~3, H15-1, H18-1 유지. B27 PARTIAL / AR-008 PARTIAL / 009b HOLD / 제품 NO-GO. B28~33 HOLD, configure/build/compile/link/install/시험/CI/benchmark NOT RUN. 검토 완료 후 구현 판정을 별도로 처리한다.

## 2026-12-27 · B27 DCR-741~742 · Gemini 독립 검토 회신

[판정 및 후속 조치](design/r2_3/B27_DCR742.ko.md) · 검토 대상 c43088155fedc8f6f2e2a7d4ae07e89d07d97110. 32건 회신 중 소스상 해결 9, 부분 해결 21, 보류 수용 2. 후속 소스 451ba0a15694d4a7b33e3c5c9cc229a68f295b44는 재검토 전이다. NEW-05와 기존 미결, 특히 P0-01~03을 계속 추적한다. B18 현 상태와 B06, H13-1~3, H15-1, H18-1 유지. B27 PARTIAL · AR-008 PARTIAL · 009b HOLD · 제품 NO-GO. B28~33 HOLD. B27 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. 이후 GitHub Actions 사용.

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
