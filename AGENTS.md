## 저장소 표기 원칙

커밋 제목·본문과 저장소 파일에는 내부 제품명을 쓰지 않는다. 공개 표기는 `dds-xtypes`, `DDS XTypes`를 사용한다. 커밋 전에 소스 헤더, 라이선스 식별자, 문서, 배포 메타데이터 및 커밋 메시지에서 공백·붙임표·밑줄·붙여쓰기 변형을 함께 점검한다.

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

## 2026-12-16 — R5 합의 방향 반영 및 자체 상세 감사 재개 (DCR-532, CURRENT)

사용자 재확인: Gemini와 합의된 내용을 후속 설계에 반영한다. DCR-530 R1~R5 기록 및 판정 이력을 보존하고, 원본 168 경로 우선 유지/92 MOVE 및 6 설치 헤더 MERGE 철회/나머지 MERGE·REMOVE 보류, Boolean·Byte·UInt8 의미 분리, 단일 TypeArena·NativeData·TypeRegistry/pinned dds-cdr, 두 PSM 독립 표준 API와 공통 의미 엔진, Static DAT-free, abort/rollback 신규 논리 identity 재발행 금지, Canonical 42/WIRE_SCHEMA/DYN 의미 보존을 상세 설계 제약으로 적용. +4 신규/+20 CPP split/24 타깃은 검증 후보일 뿐 확정하지 않는다. 전체 Gemini 반복 대신 새로운 실제 근거 및 미해결 쟁점 위주로 자체 상세 감사, FSR-001~010 준수. DCR-531 및 532 반영, 15 부분/153 예비/최종 0. 다음 AR-008A-03 P0 IDL Parser. 008 PARTIAL, 009b HOLD, WP13/14 G1–G7 OPEN; 사용자 최종 설계 승인 전 제품 수정 및 configure/build/compile/link/install/test/CI/benchmark 금지, [skip ci], expected HEAD 비강제 저장; main/DynamicType/pinned Core/009a/canonical 보호.

## 2026-12-16 — AR-008A ChatGPT ↔ Gemini 상호 교차 리뷰 (DCR-524, CURRENT)

사용자 지시: Gemini 독립 리뷰에 대한 ChatGPT 자체 검토 결과를 지금처럼 GitHub에 배치별 저장하고, 그 결과를 Gemini에 재전달하여 반론·보완 리뷰를 수신한 후 고도화한다. DESIGN_CHANGE_REVIEW.ko.md §5.2의 교차 리뷰 프로토콜 적용. 원본 Gemini 제안/ChatGPT 부분 판정/Gemini 재리뷰/ChatGPT 재검증/사용자 승인 및 실제 구현 검증을 구분하며, 합의 자체를 표준 적합성 또는 종료 증거로 간주하지 않는다. 기존 ID, 원문, SHA, 판정 변경 이력 보존; 이견/근거 부족은 OPEN. 각 배치 또는 응집된 모듈 묶음마다 고정 SHA와 실제 소스/근거를 전달하고 사용자 제공 응답을 검증 후 원장에 반영한다. Gemini 직접 연결·응답 자동 수신 능력은 확인되지 않음; 사용자 중계 방식, 실제 수신 전 PENDING 유지. 재리뷰 대기 중 다른 읽기 전용 AR-008A 배치 가능, 충돌 판정 확정/제품 변경 금지. 무한 반복 대신 새로운 반증·실질적 쟁점이 있을 때 재검토, 미해결은 명시 및 사용자 판단. 첫 요청 AR-008A-01/DCR-523, 검토 스냅샷 `d2c3dbd9312a053928a1a7f16201533bf3ad25a8`; 6개 부분 파일 판정/3개 부분 이슈, 완결 0/168·0/32·0/25 불변. 다음 실제 자체 감사 AR-008A-02(Static TypeSupport). 008 PARTIAL, 009b HOLD, canonical 42/pinned Core/main/DynamicType/009a 보존, 제품 코드 수정 및 configure/build/compile/link/install/test/CI/benchmark 금지, [skip ci], expected HEAD 비강제 커밋. 전체 구조 확정 및 사용자 승인 전 제품 변경 없음.

## 2026-12-16 — 파일 생성·통합 및 구현 배치 최적화 규칙 (FSR-001~010, CURRENT)

사용자 승인: 직전 4개 제안 및 보완 10개 규칙 적용. 2026-12-15 파일 수 강제 목표 폐기 지침을 구체화하며 대체하지 않는다. OMG 표준의 줄 수 규정이 아니라 프로젝트 내부 감사 기준이다. 승인 canonical 42 계약/표준 의미·정확성·실패 원자성·소유권·자원 한도·wire 호환성/모듈 DAG/API·ABI를 우선 보존한다.

- **FSR-001 파일 분리 정당성:** 새 제품 파일은 빌드·링크·모듈 격리, 표준 공개 API/기존 include 호환, 컴파일 의존성 차단, 독립 책임·소유권·수명·트랜잭션, template/constexpr/플랫폼 특성 또는 대형 파일의 응집도 개선 중 구체적 근거가 있는 경우만 생성한다. 기존 파일에 통합할 수 없는 이유도 기록한다.
- **FSR-002 유틸·보조 로직 통합:** 해시, 검증, 검색, 레이아웃, 변환, annotation/flag 판별은 같은 의미·책임의 기존 구현을 우선 재사용하고 소유 모듈의 응집된 기존 파일에 배치한다. 불필요한 Helper/Utils/Adapter/Wrapper 파일 생성 금지. 서로 다른 표준 의미, 검증 단계, native/wire layout 및 소유권을 무리하게 합치지 않는다.
- **FSR-003 내부 구현 은닉:** 단일 CPP 전용 자유 함수·보조 타입·임시 상태·상수는 익명 namespace 또는 함수 내부로 배치한다. 클래스 private 상태에 접근하는 함수와 private nested class는 해당 클래스의 책임을 유지한다. 외부 인스턴스화 template 및 여러 TU의 실제 공유 계약은 근거 있는 예외. 구현 전용 선언을 별도 detail HPP로 노출하지 않는다.
- **FSR-004 초소형 파일 생성 제한:** 단순 alias, 상수 모음, 100줄 미만 단일 보조 기능만의 신규 내부 HPP는 원칙적으로 금지. 기존 파일 통합 우선. 표준 API, 설치·include 호환, 경량 공통 타입 계약, template/constexpr 및 의존성 격리는 근거를 기록하여 예외 허용. 기존 소형 파일은 자동 삭제하지 않는다.
- **FSR-005 대형 파일 책임 감사:** HPP/CPP 800줄 초과는 책임·응집도·의존성·변경 영향 감사, 1500줄 초과는 우선 감사. 물리 줄 수는 분리 강제/완료 기준이 아니다. 단일 클래스·상태를 유지하며 멤버 구현을 책임별 CPP로 배치할 수 있다. private 노출/중복/비용을 늘리는 분리는 금지한다.
- **FSR-006 HPP/CPP 배치:** HPP는 공개 선언·필수 타입·template·constexpr·근거 있는 inline, CPP는 무거운 비템플릿 알고리즘·파싱·복합 검증·변환·예외·내부 상태 처리 우선. hot path는 코드 크기/호출 비용/최적화 가능성을 고려하고 이후 실측한다.
- **FSR-007 include 최소화:** 실제 사용하는 선언의 소유 헤더를 직접 include하고 안전한 C++17 전방 선언을 활용한다. 전이 include는 실제 호출자 보완 후 제거. cycle/불필요한 umbrella 금지, static DAT 비의존 및 기존 DAG 유지.
- **FSR-008 단일 구현·소유:** 동일 의미의 권위 구현 하나. Traditional/Modern 독립 표준 API는 공통 의미 엔진 재사용. 단일 TypeArena/NativeData/registry 및 pinned dds-cdr 직접 재사용, 중복 상태/실행 엔진 금지.
- **FSR-009 메모리·실행 성능:** 불필요한 allocation/copy/revalidation/search/virtual dispatch/synchronization을 줄인다. 파일 수 감소를 위한 새 wrapper, 불필요한 PImpl, 간접 참조, 과도한 추상화 금지. 실측 전에는 비용 가설로만 기록한다.
- **FSR-010 변경 정당성 감사:** 제품 파일 생성·삭제·통합·분리 시 전후 책임/계약/실제 caller와 include/필요성·대안/API·ABI·설치·링크/메모리·실행 비용 가설/기능 보존·회귀 계획/예외 근거를 DCR 및 감사 원장에 남긴다. 줄 수·파일 수로 진척률/완료/성능을 판정하지 않는다.

기존 빌드·configure·compile·link·install·시험·CI·benchmark 금지, [skip ci], 비강제 expected HEAD 저장, 사용량 규칙, WP13/WP14/G1~G7 OPEN 및 독립 리뷰 유지. main/DynamicType/승인 canonical/pinned Core/009a 불변. RFA-009b는 008 전체 소스 최적화와 최종 감사 종료 전 HOLD.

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

## 2026-12-14 — RFA 제품 파일 목표와 Core 책임 분리 (CURRENT)

부모 `b0c2766230ec0bd4ab4b879c03c99b5e44b9da15`. 제품 50개 이하(잠정 내부 34 + 공개/경계 헤더 16) 목표, 기능/표준/격리 보존 우선. dds-cdr `f9363e7a68124da5746da2ca1a2cc6383116c353` 실제 ValueCodec/CollectionCodec/CdrBuffer와 소비자 경계 문서 대조: XTypes는 native 값·타입·owner/loan/default만 관리, wire framing/alignment/endian/primitive/collection 규칙은 Core 호출. Static은 native storage 비의존. 기존 String8/16Sample 시험을 NativeData로 이관(UTF, bound, clear, Unknown, owner cap), root scalar/text clear의 전체 payload clone을 제거하고 기존 동일 owner 문자열 후보를 사용. 복합 clear 기존 경로 유지. 기존 전용 헤더 삭제는 GitHub code search incomplete 및 활성 브랜치 전체 caller 미증명으로 보류. 제품 163개 유지. DCR-373 독립 검토 대기. 다음 RFA-002b: 17개 후보의 활성 브랜치 직접 include/클래스 사용 전수 검사 및 삭제 가능 그룹 확정. 구조 정리 완료 후 독립 리뷰(코드/기능/경계/성능), 그 전 리뷰 완료 주장 금지. [skip ci], configure/build/compile/test 미실행; WP13/WP14/G1~G7 OPEN. Codex 잔여량 직접 조회 불가, 소규모 배치 저장.

50개 이하는 제품 소스 목표이며 시험/설계/CMake/외부 Core 제외. 단순 파일 합치기가 아니라 필요한 설계 책임과 알고리즘 중심. 독립 리뷰 시 실제 줄어든 파일, 제거된 중복 engine, 단일 authority, 독립 static/PSM, ABI, wire/실패·성능 보존을 명확히 제출. 기존 dds-cdr 수정 금지.

## 2026-12-14 — RFA 구조 정리 우선 (CURRENT)

부모 `ef0bd0355153b769ebdcf4f867c6296c3876516f`. 사용자 재사용 의미 정정: 필요한 구현/알고리즘을 참조하며 기존 파일/클래스를 유지할 의무 없음. 승인 canonical `1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4` 유지; 42 계약 및 실제 163 파일 전수 후보 매핑, 17 legacy 통합/삭제 후보 표시, 원래 117→163 비교. [구조 정리](design/r2_3/RFA_REFACTOR_ALIGNMENT.ko.md), [원장](design/r2_3/RFA_SOURCE_INVENTORY.tsv). native_data_test.cpp 064b/c 잘못된 함수명 2개 실제 공개 union_active_member로 수정. 전체 클래스/함수·caller 감사 및 실제 파일 통합은 다음 RFA-002부터. 064d~064l/164q 기능 추가 보류. [skip ci], configure/build/compile/test 미실행. WP13/WP14/G1~G7 OPEN. DCR-372 독립 검토 대기. 사용량 직접 조회 불가, 1배치 저장 후 중단.

기존 구현은 참고 자료이며 설계 클래스/책임이 우선한다. 임의 파일수 목표·중복 엔진·불필요한 adapter 금지. 기존 dds-cdr 실제 공통 엔진 재사용은 유지. 현재 승인된 구조 정리 범위 밖 canonical 변경은 별도 사용자 승인/DCR. 기존 기능 개발은 정합성 감사 후 재개.

## 2026-12-13 — 설계 변경 사유 및 독립 리뷰 추적 필수 (CURRENT)

사용자 추가 지시: 각 구현 배치의 승인 설계 정합성을 확인한다. 설계 변경 필요 시 [지침](design/r2_3/DESIGN_CHANGE_REVIEW.ko.md) 및 [DCR 원장](design/r2_3/DESIGN_CHANGE_REGISTER_R23.tsv)에 변경 전후 계약, 사유, 대안, 영향, 소스/기준 SHA, 검증·리뷰 조건을 기록한다. 실제 canonical 변경은 관련 헤더/명세/파생 문서 동기화, 상세 보완/legacy 차이는 구분한다. 코드 독립 리뷰에서 변경된 설계도 개별 DCR로 별도 판정받고 결과를 추적한다. 일반 승인 범위 구현은 계속하되 구조 변경은 사용자 재승인. Codex/ChatGPT 모두 한글 주석, 실제 소스 작업, 전체 구현 전 컴파일/시험/CI 금지 유지.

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

## 2026-12-13 — R2.2-06 synchronized design / independent delta review candidate (CURRENT)

[Current R2.2 design](design/r2_2/current_design/README.ko.md), [integrated review](design/r2_2/current_design/INTEGRATED_DELTA_REVIEW.ko.md), [Gemini request](design/r2_2/INDEPENDENT_DELTA_REVIEW_REQUEST_R22.ko.md). Canonical basis c0b4d1ac88dbc5a455a992d9f733b1f4ea2ef3d2; 42/42 body agreements, 41/86 acyclic, 11 module docs/DOT, 365 lexical rows, 337 active nonfriend Status rows, 14 sequences/14 state sources, 108 name links, 83 historical and 49 current observations tracked. 23 historical blob changes explicitly separated; 12 ambiguous text candidates, 159 non-Status candidate lines and 70 prior-only paths not fully verified. S01–S16 candidate admission/exclusion; 8 residual risks. All G1–G7 open; S05 ABI blocked. D1 NO-GO. **STOP at independent review submission; next receive reviewer findings and owner approval, not implementation.** User requested OMG standards and RTI/Fast DDS/Cyclone/OpenDDS comparison plus precise missing file/URL requests. No actual independent R2.2 review, render/compile/test/CI or product/Core changes. R2.1 derived artifacts historical; current_design authoritative derived set. Actual external plaintext package download not yet generated; request/source delta index ready. 

## 2026-12-13 — R2.2-05A/B provider/discovery/binding/physical boundary (current)

[Parser/discovery](design/r2_2/PARSER_DISCOVERY_BOUNDARY.ko.md), [binding/physical](design/r2_2/BINDING_PHYSICAL_BOUNDARY.ko.md). 14 affected contract bodies synchronized across 05A/B. Explicit bounded resolver, strict DOM capability/explicit opt-in, status factories, lifecycle/pin/quota, common private full composition, protected/noncopy bases, null-safe immutable borrows. C09 and other production fixes planned. 41/86 unchanged. Next 06 regenerate current class/method/flow/trace indices/diagrams and cross-check contracts, prepare focused independent delta review. Actual ABI S05, resource proof, standards and G1–G7 open, D1 NO-GO. No product/build/test/CI/Core changes.

## 2026-12-13 — R2.2-04 TypeObject/standard/source dispositions (current)

[TypeObject/standard/reuse](design/r2_2/TYPEOBJECT_STANDARD_AND_REUSE.ko.md). COMMON/TOBJ_DTO/TYPEID/TW synchronized; existing DTO alias reuse, no duplicate decoded graph, explicit edition admission and shared budget, C01 numeric sentinel review claim not verified in 1.3 Annex C; C03 local Boolean vs strict wire distinction, C04 IDL predecessor vs descriptor max, C02/C05–C07/C10 product fixes planned. PDF text verified, screenshot failed. 41/86 unchanged. Next 05 parser/lookup/PSM/physical and 06 regenerate current indices/diagrams, then focused Delta Review before D1 approval. All G1–G7 OPEN; no product changes or build/test.

## 2026-12-13 — R2.2-03 serialization/attachment contract update (current)

[Serialization and attachment](design/r2_2/SERIALIZATION_AND_ATTACHMENT.ko.md). COMMON/STAT/SUP_STATIC/SUP_CONVERT/SUP_DYNAMIC/DDS_COMPOSE contract bodies synchronized. StaticPublishTraits reviewed opt-in, RX policy separate TX, explicit uint16 header set, immutable lease bytes/profile/quota pair, direct written failure corrected, pinned FINAL plan preserved outside XTypes runtime. No second CDR provider; actual link/allocator/trait proof pending. 41/86 unchanged. Next 04 TypeObject/identity/standard/source dispositions, 05 parser/lookup/PSM/physical, 06 regeneration and review. All G1–G7 OPEN, D1 NO-GO; no production change, compile/test.

## 2026-12-13 — R2.2-02 DAT contract update (current)

[DAT authority/typed bulk](design/r2_2/DAT_AUTHORITY_AND_BULK.ko.md). DAT/API_COMMON/DYN contract declarations synchronized; root control vs scoped payload pin, phase/operation matrix, typed bulk Loan/Binding and trusted direct fill/read, arbitrary independent staging removed, make_root success-only consume. Product preview unchanged, no ABI/compile/test. 41/86 logical graph unchanged. Next 03 static publish/receive/attachment/plan disposition, then 04–06 in [R2.2 queue](design/r2_2/README.ko.md). Historical R2.1 indices/diagrams not current; D1 NO-GO.

## 2026-12-13 — R2.2 독립 리뷰 반영 (current authority)

[현재 R2.2 계획 및 추적](design/r2_2/README.ko.md), [계약 보정 01](design/r2_2/CONTRACT_CORRECTIONS_01.ko.md), [49 관찰 추적](design/r2_2/REVIEW_DISPOSITION.tsv). Reviewer reports received; previous R2.1 "not executed" is historical. D1 NO-GO. 41 active / 86 logical edges. Product one library, 11 groups. Design-only. Read CURRENT_CHECKPOINT.ko.md first. R2.1 generated indices/diagrams are historical until regenerated. Next 02 DAT and typed block/lifetime then 03 static/dynamic serialization.

## 2026-12-13 — A14 최신 인벤토리 및 새 창 인계 (최신)

부모 94dc0f245ae050d65175389b5d1b50fa8c6dd848. [A14 인벤토리](design/r2_1/implementation/SOURCE_INVENTORY_AUDIT.ko.md), [소스 목록](design/r2_1/implementation/SOURCE_INVENTORY_R21.tsv), [클래스 인계](design/r2_1/implementation/CLASS_CARRY_FORWARD_R21.tsv), [구현 작업표](design/r2_1/implementation/IMPLEMENTATION_QUEUE_R21.tsv), [체크포인트](CURRENT_CHECKPOINT.ko.md). 118 실제 경로(117 runtime/optional+1 historical host) +21 historical drafts =139. 이전 104행 중 13 변경, 35 누락 실제 파일 추가; 382 기존 클래스 행 추적, 최신 전체 클래스/함수 수 미확정. 다음 34 runtime 누락 파일 +13 변경 파일 class/function source audit, GEN 1 deferred, active diagram/index and original trace, residual gates. 11 모듈/41 활성/87 의존. D1 NO-GO. 제품/Core/CMake 변경·compile/test/CI 없음. 중립 DDS 명칭. 사용자가 새 창에서 저장소 이름만 알려주거나 작업 계속 요청 시 HEAD/체크포인트를 읽고 다음 미완료부터 시작; 임의로 이전 설계를 반복하지 않음.

## 2026-12-13 — S07/S09 KeyHash 및 SCC 감사 (최신)

부모 46087e61f389e2ab3c85c48fbedb73037c3df22a. [상세](design/r2_1/implementation/STANDARD_REVIEW_KEY_SCC.ko.md), [현황](design/r2_1/implementation/STANDARD_REVIEW_R21.tsv). §7.6.8 canonical KeyHash vs semantic holder; example3 bound discrepancy, source bound preserved; existing fixed key and evidence reuse, SCC group/index/size evidence separate, no unsupported advertisement. IR/SIZE/TYPEID sync; S07/S09 partial. Next A14 source/class reuse and diagram/index generation, residual S05/ABI/normative/fixtures gates. 11 modules active 41/87; neutral DDS naming, D1 NO-GO, no product/Core/compile/test. HEAD 기준 재개.

## 2026-12-13 — S03 승인 / Map·identity 표준 감사 (최신)

부모 61137f75e7e3f6d361c326e35646a70390e8ab9b. [상세](design/r2_1/implementation/STANDARD_REVIEW_IDENTITY_MAP.ko.md), [현황](design/r2_1/implementation/STANDARD_REVIEW_R21.tsv). 사용자 승인 RTPS XTypes13 기본 송신(1.4 beta Table57 동일); 기존 Core 유지, Rtps25 별도 미지원. S02 1.4 Counted rule15 확인 및 pinned Core 두 모드/zero progress 제한, 기존 1.3 정책 유지. S01 Minimal order 및 S06 IDL omission 부분 재검토. S07/S09, A14 및 잔여 S05 next. D1 NO-GO; 설계만, 제품/Core/compile/test 없음. HEAD 기준 재개.

## 2026-12-13 — A11 표준 미결 wire 감사 (최신)

부모 431c02abb89d983c08b6cee720f0de3c29102b20. [상세](design/r2_1/implementation/STANDARD_REVIEW_WIRE.ko.md), [결정 현황](design/r2_1/implementation/STANDARD_REVIEW_R21.tsv), [체크포인트](CURRENT_CHECKPOINT.ko.md). 1.3 Table60 vs 첨부 RTPS2.5 Table10.3 visual, S03/S04/S10 fresh text + pinned Core source. COMMON executable profile guard, no automatic header fallback; existing raw flag/PL contract retained. 13 baseline open + 3 beta deferred, only three fresh. Next S01/S02/S06/S07/S09 and A14, actual S05/adapter/fixtures OPEN. 11 modules, active 41/87; neutral DDS naming, ddsgen independent. No product/Core/CMake/compile/test, D1 NO-GO. HEAD 기준 재개.

## 2026-12-13 — 공개 TypeSupport 및 print_data/CDR (최신)

부모 f1f52c9202f23697e98aadb5d23d5a51ce956d5e. [상세](design/r2_1/implementation/TYPE_SUPPORT_PUBLIC_PRINT_CDR.ko.md), [현재 체크포인트](CURRENT_CHECKPOINT.ko.md). OMG 1.3 §7.6.6.1 text and RTI 7.7 print docs rechecked; all applicable public methods logically declared, separate neutral execution; bounded diagnostic print, CDR conversion/attachment distinction, actual Core borrow/exchange. A09 partial, S05 exact PSM/ABI, compatible conversion, attachment ownership and pass-through OPEN. 11 관리 모듈, active 41/87, ddsgen deferred. 중립 DDS 명칭 유지. No product/Core/CMake changes, compile/test 없음, D1 NO-GO. Next A11/A14 and residual gates.

## 2026-12-13 — 공통 TypeSupport 및 개발 용어 지침 (최신)

부모 3434e64be6d5db254a2ca29ec491323a1310304f. [공통 TypeSupport](design/r2_1/implementation/TYPE_SUPPORT_COMMON.ko.md), [체크포인트](CURRENT_CHECKPOINT.ko.md). 사용자 지시: 신규 설계/소스/주석/개발 보고에서 기존 제품 브랜드 용어 제외, DDS/DDS Core/dds-xtypes/dds-cdr/ddsgen 등 중립 명칭 사용. 과거 Git 이력 및 실제 기존 제품 심볼은 임의 삭제/이름변경 금지. M09 SUP_COMMON 공통 기반(TypeSupport), StaticTypeSupport<T>/DynamicTypeSupport 상속, checked sample refs, move-only owned sample, public OMG TypeSupport projection/conversion vs internal execution, RTI 호환은 optional adapter, S05 actual ABI 미확정. 11 관리 모듈 유지; 활성 41/87 incl CDR, 역사 GEN 포함 전체 42/94. A09/A11/A14 다음, 제품/CMake/Core 불변, compile/test 없음, D1 NO-GO. 원격 HEAD 기준 재개.

## 2026-12-13 — A08/A13 공통 resource/failure 계약 보강 (최신)

부모 8865aaf7ed117b0314dbd80b067405030acccc2d. [상세](design/r2_1/implementation/RESOURCE_FAILURE_CONTRACT.ko.md), [현재 체크포인트](CURRENT_CHECKPOINT.ko.md). 고정 Core DecodeBudget/CdrBuffer/Collection/Aggregate/ValueCodec 실제 source 및 SampleStorageAllocator 대조. outer cumulative budget vs local rollback vs retained quota, conservative reservation, owner peak, failure output/authority. COMMON/DAT/LOOK/FRONT_SPI/API_COMMON 동기화. A08/A13 부분 설계, actual adapter/DOM/PSM per-method/S05 미결. 다음 A09/A11/A14 및 잔여 gate. 활성 40/82, ddsgen 독립 후속, D1 NO-GO, 제품/CMake/Core 불변, compile/test 없음. HEAD 기준 재개.

## 2026-12-13 — ddsgen 분리 및 교차 계약 보강 (최신)

부모 eb6c3a1159eddd29df350dc8ac57720fc234e4c8. [교차 계약](design/r2_1/implementation/CROSS_CONTRACT_REFINEMENT.ko.md), [현재 의존성](design/r2_1/implementation/CURRENT_DEPENDENCY_GRAPH.ko.md). 11 runtime 관리 모듈/39 내부 책임+외부 CDR, 활성 40 nodes/82 edges; 기존 41/89와 GEN C++ draft 역사 보존. ddsgen Python 독립, A04 강제 공유 제거, parity OPEN. A05 static metadata 준비와 실제 등록 ABI 구분, A07 paired native registration/dual pins, A12 BoundKeyHash 사전 바인딩 설계. 4개 계약 동기화. 다음 A08/A13/A09/A11/A14, S05 및 gate 미결. 제품 소스/CMake/Core 불변, compile/test 없음, D1 NO-GO. [현재 체크포인트](CURRENT_CHECKPOINT.ko.md).

## 2026-12-13 — ddsgen 명칭 확정 및 독립 도구 방향 (최신)

사용자 확정 이름 **ddsgen**. [최신 설계 결정](design/r2_1/implementation/DDSGEN_DECISION.ko.md)이 이전 GEN 관련 명칭/공통 IR 의존 강제 설명보다 우선한다. Python 기반 독립 host 도구 방향, XTypes runtime 11개 모듈, 기존 41 계약/번호는 이력 유지. A04는 강제 공유 제거 방향으로 재검토, static/dynamic parity OPEN. ddsgen 자체 구현 최하위/1차 독립 리뷰 제외, 생성 결과 검증 유지. 실제 Python 패키지/새 repo 생성 및 기존 C++ GEN 삭제 없음. 다음 runtime 계약 감사 및 GEN inventory/diagram 재정리. D1 NO-GO, compile/test 없음. 원격 HEAD 기준 재개.

## 2026-12-13 — 사용자 요청: GEN 상세 설계 및 전체 자체 감사 (최신)

- 부모 81252ac68cac31fd2e18cfb25f8760cc16f3e174. [GEN 상세](design/r2_1/implementation/CODE_GENERATOR_DETAIL.ko.md)와 [전체 감사](design/r2_1/implementation/INTEGRATED_DESIGN_AUDIT.ko.md), [현재 체크포인트](CURRENT_CHECKPOINT.ko.md). 12개 모듈 설계 후보 확보, GEN 최하위 구현/1차 독립 리뷰 제외 유지. 41 header baseline 40/41 exact blob, FRONT_IDL role 수정, 41/89 DAG 및 10 isolation checks, closure/index 부분 갱신. A01–A15 추적, A04/A05/A07/A08/A12/A13 및 source/class/review trace/diagram/standard gate 후속. D1 NO-GO, G1–G7 OPEN. 제품/CMake/고정 Core 불변, compile/test 없음. 원격 HEAD 기준 재개.

## 2026-12-13 — R2.1 LanguageBinding 상세 설계 (최신)

- 부모 1a7735a85b3c8298c8b31346d89f0ef5648bf41b. [현재 체크포인트](CURRENT_CHECKPOINT.ko.md), [LanguageBinding 상세](design/r2_1/implementation/LANGUAGE_BINDING_DETAIL.ko.md). DAT/7 API 설계 계약 및 manifest 동기화, 기존 Traditional/Modern type preview/interop/descriptor 재사용, common factory admission/loan/error, optional full provider/import. 실제 public DynamicData/DDS ABI와 S05/S08 미결. 11개 runtime 기본·상세 설계 후보 확보, freeze 아님. 다음 전체 runtime 계약·파생 다이어그램/인덱스 갱신 및 G1–G7 감사, GEN DEFERRED_GEN. 제품/CMake/고정 Core 불변, compile/test 보류, D1 NO-GO. 원격 HEAD 기준 재개.

## 2026-12-13 — R2.1 TypeSupport 상세 설계 (최신)

- 부모 a3f1b7a56c734e7dc4f6d60b41d53d7d1c162e90. [현재 체크포인트](CURRENT_CHECKPOINT.ko.md), [TypeSupport 상세](design/r2_1/implementation/TYPE_SUPPORT_DETAIL.ko.md). SUP_STATIC/SUP_DYNAMIC/SUP_CONVERT/DDS_COMPOSE와 manifest 동기화, native codec에서 identity/registry 의존 제거, static isolation, explicit reader plan/initial values/typed bridge 및 DDS metadata/registration/builtin 조립 분리. 기존 typed codec 및 TYPEID 재사용. 다음 LanguageBinding → 전체 runtime 계약/다이어그램/gate 감사. GEN DEFERRED_GEN. 제품 소스/CMake/고정 Core 불변, compile/test 보류, S05/S11 및 독립 리뷰 미결, D1 NO-GO. 원격 HEAD 기준 재개.

## 2026-12-13 — R2.1 TypeDiscovery 상세 설계 (최신)

- 부모 f68e04deb443dd2dd02f129fdb2cc85465b32e5d. [현재 체크포인트](CURRENT_CHECKPOINT.ko.md), [TypeDiscovery 상세](design/r2_1/implementation/TYPE_DISCOVERY_DETAIL.ko.md). LOOK/REGISTRY/MATCH 선언 동기화, DDS Core 기존 discovery/RPC/registry와 중복 금지, immutable evidence/assembly request·pagination·quota/registration pin·endpoint pin, reader policy/representation/revision 구분. 기존 TYPEID/COMP 재사용. 다음 TypeSupport→LanguageBinding. GEN DEFERRED_GEN. 제품 소스/CMake/고정 Core 불변, compile/test 보류, S05/S09/S12/S13 및 독립 리뷰 미결, D1 NO-GO. 원격 HEAD 기준 재개.

## 2026-12-13 — R2.1 TypeParser runtime 상세 설계 (최신)

- 부모 99242f09e8dc9f4c159b917036fa550ab4139a8a. [현재 체크포인트](CURRENT_CHECKPOINT.ko.md), [TypeParser 상세](design/r2_1/implementation/TYPE_PARSER_DETAIL.ko.md). 기존 XML/ScopeRegistry/Builder/IntegerExpression 실제 소스 대조, 선택 provider 및 bounded resolver, IDL subset/atomic model publication/diagnostics. FRONT_SPI/FRONT_IDL/FRONT_XML 및 manifest 동기화. GEN DEFERRED_GEN. 다음 TypeDiscovery/TypeSupport/LanguageBinding. 제품 소스/CMake/고정 Core 불변, compile/test 보류, grammar/표준 및 독립 리뷰 미결, D1 NO-GO. GitHub HEAD 기준 재개.

## 2026-12-13 — 사용자 요청: GEN 최하위 후속 범위 (최신)

- 부모 b32f7bf1b367941b68a3c313c8d36b927192f861. [CodeGenerator 범위 결정](design/r2_1/implementation/CODEGEN_PHASE_BOUNDARY.ko.md). M11 GEN host tool 자체는 1차 XTypes runtime 개발/독립 리뷰에서 제외하고 최하위 후속 작업(DEFERRED_GEN). 41 책임/12 관리 모듈 및 기존 소스/이력 유지. STAT/SUP_STATIC/shared IR/SIZE 및 runtime 정적 타입 기능 검증은 제외하지 않는다. 기존 typed/hand-authored fixture로 GEN 없는 runtime build/test를 검증할 계획. 후속 GEN은 별도 release review 및 output 검증. 다음 TypeParser runtime 범위 → Discovery/Support → LanguageBinding → runtime 설계 감사/독립 리뷰 및 승인. [현재 체크포인트](CURRENT_CHECKPOINT.ko.md). D1 NO-GO, 제품/CMake/고정 Core 불변, compile/test 보류.

## 2026-12-13 — R2.1 Serialization 상세 설계 (최신)

- 원격 부모 bc5405337baeb13467860c104ab74c2bfecd41b6. [현재 체크포인트](CURRENT_CHECKPOINT.ko.md). [Serialization 상세](design/r2_1/implementation/SERIALIZATION_DETAIL.ko.md): 실제 고정 Core 헤더 및 기존 typed codec/KeyHash 대조, IR/profile/recursive size proof, threshold witness, Core opcode, COMP-DAT binding 및 외부 쓰기 buffer 미확정 경계. COMMON/IR/SIZE/DYN과 manifest 동기화. 다음 TypeParser/GEN, Discovery/Support, LanguageBinding. 제품 소스/고정 Core 불변, compile/test 보류, S02/S03/S04/S05/S07/S10 및 D1 NO-GO. 원격 HEAD 기준 재개.

## 2026-12-13 — R2.1 TypeCompatibility 상세 설계 (최신)

- 원격 부모 `3bf0a756e0c74cbb9077c5c4527f06ad98fca697`. [현재 체크포인트](CURRENT_CHECKPOINT.ko.md). [TypeCompatibility 상세](design/r2_1/implementation/TYPE_COMPATIBILITY_DETAIL.ko.md): 기존 MinimalAssignability/MinimalEquivalence/RelatedKeyView 및 TypeEquality를 대조하고 WireSchema 정보 보존, target<-source, explicit encoding/strong verdict, bounded pair memo 및 ConversionPlan edge/failure 분리 설계. WIRE_SCHEMA/COMP_NATIVE/COMP_EVIDENCE 및 manifest 동기화. 다음 IR/SIZE/DYN (COMP 소비자 연동 포함). S04/S07/S08/S13 미결·D1 NO-GO. 제품 소스/빌드 변경 없음, compile/test 보류. GitHub 원격 HEAD가 재개 기준.

## 2026-12-13 — R2.1 DAT–DYN/TypeInformation 계약 동기화 및 새 창 인계 (최신)

- [현재 체크포인트](CURRENT_CHECKPOINT.ko.md)를 새 창 진입점으로 사용. 원격 HEAD 기준, 로컬 ZIP 재개 불필요. 부모 `a0fa96283030ca2c7e831ede80f3b31bc5813c0d`. DAT/DYN/TOBJ_DTO/TW/TYPEID 설계 선언과 manifest 동기화, [WirePlan](design/r2_1/implementation/WIRE_PLAN_BOUNDARIES.ko.md), [TypeInformation](design/r2_1/implementation/TYPE_INFORMATION.ko.md) 상세 보강. 다음 COMP/WIRE_SCHEMA→IR/SIZE/DYN. 기존 제품 소스 불변, 독립 리뷰 및 표준/ABI 미결, D1 NO-GO. 컴파일/시험 보류. 각 설계 배치 후 GitHub 원격 HEAD와 이력을 확인하고 checkpoint 갱신. 잔여 한도 직접 조회 불가.

## 2026-12-13 — R2.1 DAT 선언 동기화 및 ordinary closure 설계 (최신)

- GitHub 기준 부모 `e67d3f0c99eac85d650526773a604eebd42cb8d7`. [DAT 상세](design/r2_1/implementation/COMPOSITE_DATA_DETAIL.ko.md#7-r21-선언-동기화와-구현-전-세부-계약-2026-12-13): DAT.hpp/CONTRACTS.md 본문 동기화, scalar block/compound 분리, 64-bit selector, explicit loan mode, affected-container journal. DDS history 소유권 그대로. [TypeInformation](design/r2_1/implementation/TYPE_INFORMATION.ko.md): existing verified root/size evidence와 leaf mapping을 재사용하는 ordinary closure proof 상세 후보. DYN/TYPEID/TW 후속 선언 동기화 및 독립 리뷰 남음. D1 NO-GO, 제품 코드·고정 Core 불변, 컴파일/시험 보류. GitHub 직접 체크포인트, [재개](design/r2_1/implementation/RESTART.ko.md).

## 2026-12-13 — 사용자 지시: GitHub 기준 개발 및 DDS HistoryCache 경계 (최신)

- 활성 GitHub 브랜치 `xtypes-redesign-r2-1-impl-wire`의 원격 HEAD가 유일한 개발 기준이다. 사용자 PC가 기존 73개 로컬 커밋을 `76c5b43005c62eec6b6fa27840028c1e6d52a93c`까지 원격에 보존했다. 새 작업 시작 시 원격 HEAD와 AGENTS.md, RESUME.md, R2.1 RESTART/IMPLEMENTATION_HISTORY를 읽고, 현재 브랜치에 설계/승인 범위 변경을 직접 커밋하고 원격 HEAD 및 parent/diff를 확인한다. 로컬 임시 작업물은 기준이 아니며 원격 미저장 작업을 완료로 기록하지 않는다. 이전의 로컬 전용/미검증 push 금지 지시는 이 활성 작업 브랜치의 사용자 승인된 설계 및 구현 체크포인트 원격 저장에 한해 대체한다. 검증 미실행은 명시한다. force push, main/stable/다른 설계 브랜치, 고정 dds-cdr 및 수동 Actions 변경 금지. 설계 커밋은 [skip ci]를 사용하며 자동 CI 여부는 별도 확인한다.
- XTypes는 타입 모델/메타데이터, 개별 DynamicData 값 표현/접근, 타입 호환성, TypeObject/TypeInformation, 직렬화/역직렬화 및 키 기능을 담당한다. **DDS 송수신 표본의 HistoryCache, instance lifecycle, QoS history/resource limits, 큐/재전송, DataReader read/take/return_loan은 DDS Core 소유**다. XTypes에서 별도 송수신 표본 저장소/SHM datastore/cache를 구현하지 않는다. DAT의 NativeData/StorageState/allocator/LoanLease/StagedWrite는 단일 데이터 객체의 값과 수명 및 임시 작업 공간에 한정한다. TypeRegistry/Lookup의 타입 메타데이터는 표본 저장소가 아니다. [책임 경계 상세](design/r2_1/implementation/DDS_HISTORY_BOUNDARY.ko.md).
- 전체 상세 설계 및 독립 리뷰/승인 게이트 유지. 기존 구현 재사용. 다음 DAT 계약 동기화 → TypeInformation ordinary closure 등 독립 설계. 승인된 전체 구현 완료 후 컴파일 → 모듈 시험 → 통합시험. D1 NO-GO, 공개 ABI/S08/S09 등 미결 유지.

## 2026-12-13 — R2.1 복합 DAT 상세 설계 (최신)

- 입력 `9ba7762` 복원 검증. [복합 DAT 설계](design/r2_1/implementation/COMPOSITE_DATA_DETAIL.ko.md)와 [빌드/배포 경계](design/r2_1/implementation/BUILD_DEPLOYMENT_BOUNDARIES.ko.md) 추가. 설계만 변경, 기존 소스 보존.
- R2 DAT.hpp/manifest의 private 계약 델타 동기화 및 독립 리뷰 미완. [재개](design/r2_1/implementation/RESTART.ko.md), [이력](design/r2_1/IMPLEMENTATION_HISTORY.ko.md). TypeInformation ordinary closure, COMP/IR/DYN/GEN 후속 설계. 41 추적 책임, 12 관리 그룹 유지; 9 타깃 숫자 고정 금지. D1 NO-GO, 제품 ABI/표준 미결 유지. 승인 구현 완료 이후 컴파일 → 모듈시험 → 통합시험. push/CI 없음.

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

## DCR-017 — 원본 리뷰 대조 및 파일 전환 원칙
- R1 A/B 사용자 업로드 원본, C Library의 18 findings 원문 확인; 65/65 original IDs matched; 56 review candidates, 9 design gaps. Independent closure 없음.
- DCR-017: framed prefix requires explicit transport extent; receive-only compatibility, optional allocation-free diagnostics, bulk capacity measurement, Core symbol routing and concurrency/cache policies. 5 contract headers + manifest synchronized. Existing candidate diagrams stale, final freeze 후 재생성. [파일 역할/구현 전환](design/r2/README.md). D1 No-Go. 제품 소스 및 컴파일 없음.

## 2026-12-12 — R2 DCR-013~016 및 독립 리뷰 후보 패키지

- DCR-013 0db74a5dee6a65c41b5d2719d3eb4cd54125a63d (recursive execution/SIZE), DCR-014 e92b62bc4cbdf0693d6e1bbbefadf7d706366b0f (class migration/optional interop), DCR-015 431a406cdcc69ff9104626a1c23ed50789c00fb0 (canonical identity profile/standard decisions), DCR-016 aae04ae61971af7b6644d71cce60bdb85317ce16 (key proof/PSM/built-ins). 41 logical nodes/94 edges; 41 physical target rows; 41/41 exact Git blob agreement, 252 draft declaration/alias records. 382/382 class candidate dispositions (140 records in 14 directly inspected files, 327 product +55 draft); 104/104 source paths, 65/65 finding evidence links (OPEN). Product/build/test comparison 215 paths, 0 changes. 
- 도식 생성 c26f8dd6234cf27fd0c68baf0d4e08524cfa69e3: 53 SVGs (41 module declaration/migration + 2 overview + 6 sequence + 4 state), source DOT/index/HTML and reproducible JS generator. Latest candidate diagrams in design/r2/review_candidate; old diagrams historical. [review packet](design/r2/review_candidate/README.ko.md), [G1–G7](design/r2/review_candidate/GATE_STATUS.ko.md). Independent architecture/gap review candidate only, NOT final closed detailed design. D1 No-Go; exact S05 PSM ABI/API docs, remaining class/method and original A/B report verification, detailed Core/rule contracts remain. Original A/B exact raw files not found via Library search, C found. No implementation/compile/test. Final diagram regeneration and identical final review commit only after remaining full design freeze per owner. 

## 2026-12-12 — 최신 사용자 지시: R2 설계/구현 검증 분리 (D1)

- R2 상세 설계 완료 → G1~G7 설계 관점 검증 → 전체 모듈/클래스/시퀀스/상태 다이어그램 일괄 재생성 → 동일 설계 기준 독립 리뷰 → 리뷰 반영 및 사용자 D1 Go 승인 → 실제 구현 및 컴파일/시험 순서. 이 지시가 기존의 독립 리뷰 전 컴파일/물리 빌드/실행 요구에 우선한다.
- 설계 단계는 계약 선언, 상태/수명/오류/예산/ABI 방침, 논리 DAG, 표준 조항 추적, 클래스별 이관, 검증 시나리오 및 CMake target/include/link/install 경계의 설계 명세를 감사한다. 구현 코드를 만들거나 컴파일/링크/설치/실행/골든 바이트/벤치마크를 수행할 필요 없다. 설계 선언도 컴파일 선행 조건이 아니다. 미실행 시험은 구현 검증 단계로 명시 이관하며 PASS로 기록하지 않는다. 설계 증거와 구현 검증 증거를 분리한다. 기존 G1~G7의 설계 미결 항목은 그대로 해결해야 한다.
- 전체 다이어그램은 상세 설계 완료 후 독립 리뷰 직전에 한 번 일괄 갱신; 제품 소스 및 설계 인터페이스만 포함하고 시험/예제 제외. D1 승인 전 제품 구현 변경 금지. 필요한 원본 표준/자료를 확보할 수 없으면 정확한 파일명/버전/링크/필요 이유를 사용자에게 알려 업로드 요청하고 독립적으로 진행 가능한 설계를 계속한다.
- DDS-XTypes 1.3 formal/2020-02-04 및 Annex B/C normative IDL, DDS-PSM-Cxx 1.0 ptc/12-10-03 sources / ptc/12-10-04 API documentation은 정확한 PSM 검토에 우선 확보. 1.4 beta는 별도 참고. 고정 Core/제품 소스는 우선 GitHub/Space 활용. main/stable/CDR 및 수동 Actions 변경 금지.

## 2026-12-12 — R2 DCR-006 규범 및 게이트 상세 후보

- [DCR-006](design/r2/DCR_006_NORMATIVE_GATE_DETAIL.ko.md) (commit `34642ba6972075ce93b8084dc5c65d36402a88ff`): XTypes 1.3 TypeLookup 다중 root/opaque continuation/SCC 및 MATCH reader policy, writer offered representation 대조. 인터페이스와 상태/시퀀스 상세 후보, FRONT/GEN/SUP 계약 및 G1~G7 종료 근거 추가. 논리 DAG 39 nodes/84 edges, 선택 헤더 10/10 manifest 본문 일치, Annex C inventory 157 operations+25 properties 확인. 컴파일/런타임 검증 아님.
- D1 No-Go. 다음: DCR-006 선언 동기화 → 정확한 PSM/archive/remaining DAT/Core 설계 → 물리 target/클래스별 이관 및 전체 generator 검증 → 동일 review candidate 동결. 제품 소스 수정 및 독립 리뷰 제출 금지. Codex 사용량 직접 확인 불가.

## 2026-12-12 — 최신 사용자 지시: R2 전체 상세 설계 우선, 구현 보류

- 기존 제품 구현 기준 `8ba382ce139f1b791b26e330bd7e0680174f4572` 유지. 3개 R1 독립 리뷰 65건/21묶음 통합. R2 상세 설계 후보와 선언은 [design/r2/TARGET_DESIGN.ko.md](design/r2/TARGET_DESIGN.ko.md), [계약 manifest](design/r2/CONTRACTS.md), [재개 지침](design/r2/RESUME.ko.md).
- D1 No-Go 유지. 전체 모듈/클래스/함수/인터페이스 및 표준 PSM·Core 계약을 먼저 확정하고, 동일한 완성 설계로 독립 리뷰를 다시 받은 뒤 사용자 승인 후 구현 시작. 신규 기능 구현 및 제품 소스 수정 금지. 이 최신 지시는 아래 이전 기능 구현 순서에 우선한다.
- dds-cdr은 Space 보관 자료의 고정 `f9363e7a68124da5746da2ca1a2cc6383116c353` 우선 활용. 기존 검증 소스 삭제 금지. 설계 변경은 활성 브랜치에 커밋하고 root 재개 문서 갱신. main/stable/CDR 및 수동 Actions 변경 금지.
- 39개 논리 경계/84개 간선 후보, 논리 DAG 검사 통과. GCC/Clang 조립 헤더 및 Static Support 문법 검사 통과. R2 PSM 정확한 매핑, DTO 분리, 내부 상태·IR·wire profile·Core budget·실제 target 경계, class-level 이관 감사와 D1 승인 미완. 현재 재리뷰 완료본 아님.

---

## 다이어그램 갱신 규칙 (2026-12-12)

- 클래스 및 블록 다이어그램은 실제 라이브러리 소스와 설계 인터페이스만 대상으로 한다. 시험 프로그램, 시험 소비자, 설계 사용 예제는 제외한다. 매 배치 갱신은 불필요하며 독립 리뷰 직전에 갱신한다.

## Latest owner direction — SOLID, contract-first multi-module batches (2026-12-12)

- Use SOLID as a practical C++17 design discipline: SRP (one semantic responsibility/authority), OCP (extend through stable contracts without needless core edits), LSP (substitutable implementations must satisfy identical behavioral, ownership, lifetime, error and resource contracts), ISP (narrow consumer-specific interfaces), DIP (depend on stable abstractions/contracts; no reverse dependencies). Apply high cohesion, loose coupling, SSOT, DRY, RAII, immutability, KISS/YAGNI and measured performance. Do not equate SOLID with mandatory inheritance, virtual calls, heap allocations, PIMPL, or DLL proliferation. Preserve static direct CDR and dynamic compiled/bound access.
- Develop multiple independent functional modules in coherent batches rather than waiting for all T0/T1/T2/T3 to close in order. For each batch identify owners, stable required contracts, changed paths, shared dependencies, risks, acceptance tests and integration edges. Separate independent write sets; coordinate changes to shared interfaces once and revalidate affected consumers. Use parallel workers only when actually available; otherwise interleave tasks. Never claim parallel execution or completion without evidence.
- Contract-first means signatures plus semantics, identity, ownership, lifetime, error mapping, resource budgets, exception safety, publication/rollback, thread-safety scope and ABI where relevant. Draft/test doubles are not implemented production APIs. A missing contract blocks only its dependents, not unrelated work. Freeze tested contract versions for each batch; standard or proven defect corrections remain allowed with impact audit and affected regression.
- Verification order: each owning module's focused build and positive/negative/boundary/failure tests; independent dependency/header/link isolation as applicable; then actual producer-consumer and integration tests for changed edges on the combined candidate. Integrate early within each batch (do not accumulate weeks of unintegrated work). Full module and affected integration at completion, full repository regression at major gates. Stop dependent expansion for verified P0/P1, standard or safety blockers; continue unrelated work. No stale executable/cache counted as a new pass.
- A module is not done merely because it compiles or has unit tests: test contract behavior, dependency direction and downstream compatibility; record unsupported or untested behavior. Preserve existing mandatory gates, final independent Gemini/Claude review, Windows and vendor tests, pinned dds-cdr, no main/stable/CDR edits or manual Actions. T0–T4 one-week target is a planning objective, not a waiver or guarantee.
- Minimize user-facing routine reporting. Continue actual work in substantial batches within available execution; record exact baseline/commands/test scope, decisions, blockers and next tasks in repository documents. Report significant milestones, blocking issues, and final actual HEAD with concise results and restart prompt per existing rule.


## 현재 개발 체크포인트 (2026-12-12)

활성 체크포인트와 다음 순서는 [RESUME.md](RESUME.md), 전체 회귀와 한도 인계는 [검증 기록](docs/reviews/R0_35_20_PERCENT_CHECKPOINT.md)을 참조한다. 검증 근거는 [T0 가변 컬렉션](docs/reviews/R0_34_T0_VARIABLE_COLLECTION_ADDRESS.md), [T0 구조 표본 순서](docs/reviews/R0_34_T0_STRUCTURE_SAMPLE_INDEX.md), [T0 발행 재시도](docs/reviews/R0_34_T0_PUBLICATION_RETRY.md), [T0 KeyHash DAG](docs/reviews/R0_34_T0_DRAFT_KEY_BOUNDARY.md), [T1 scalar](docs/reviews/R0_35_T1_SCALAR_SAMPLE.md), [T1 고정 구조](docs/reviews/R0_35_T1_STRUCTURE_SCALAR_SAMPLE.md), [T2 Modern 직접 투영](docs/reviews/R0_34_T2_DIRECT_MODERN_PROJECTION.md)에 기록했다. 위 개발·검증 계약을 적용한다.

---

# DDS XTypes redesign — owner directive 2026-12-06
Start from the standard, not legacy source compatibility. DSS is out of scope; no DSS requirements, adapter, comparisons or dependency. Preserve legacy main at 465a1db1800869249ad7a7a0b8fae80d394e8c0a; redesign branch replaces the working tree, not history.
- DDS-XTypes 1.3 formal/2020-02-04 normative baseline; record applicable DDS/IDL/XML/JSON/RTPS/C++ mapping versions and profile. Beta standards separate. Never silently adopt vendor behavior.
- Use existing private dds-cdr Core (initial reference f9363e7a68124da5746da2ca1a2cc6383116c353); pinned offline dependencies only. No duplicate CDR, reverse dependency, or unproven changes to frozen core. Serialization Framework optional and currently incomplete for aggregate shapes. Prove defects before changing core.
- C++17 Windows/Linux VS2019/2022. Acyclic independent logical targets, no unnecessary DLLs, parsers optional, static codecs do not require DynamicData. Immutable model, checked semantics, measured performance, optional nonstandard extensions distinct.
- Include IDL, DDS-XML, DDS-JSON type and data syntax, Traditional/Modern C++ mapping and codegen, TypeObject/Identifier/assignability, TypeLookup/key integration. DDS resource/QoS configuration belongs to DDS product, not this model.
- Reference Fast DDS/Fast DDS-Gen, Cyclone DDS/IDLC, OpenDDS source, RTI 7.7 public docs; record immutable reference revision and license before source-level reuse/analysis. Independent implementation. RTI runtime verification deferred, not waived.
- Use OMG operation names only with matching semantics; internal incomplete helpers must not claim standard API. Track clause evidence, unsupported features, exact test results and performance. Independent golden bytes, fuzz, cross-vendor tests and native Windows before release. UMAA 6.0 non-experimental 352 IDL primary, 242 additional experimental IDL expanded fixture; keep external corpus private.
- No GitHub Actions, paid resources, external publication or mandatory network fetch without approval. Keep DEVELOPMENT_STATUS.md current with commits, tests, next work and blockers. Final source comments/manual in Korean.

## Independent Gemini and Claude review (owner request 2026-12-06)
Use independent reviews at major correctness checkpoints, especially before declaring the type model complete, public API, CDR integration, TypeObject/assignability, and final acceptance. Freeze the same source commit for both, separate normative analysis from C++/runtime/safety/performance evidence, request reproducible minimal tests and exact clauses, and track findings and dispositions by reviewer. User transfers private source and returns reviews; never claim external reviewer execution or approval without received evidence. Do not publish or send private source to external services automatically. Review pending is not GO. Fix verified P0/P1 defects before moving to dependent functionality; nonblocking work may continue while review is pending. Record unsupported and unverified features separately.

## Final independent review schedule (latest owner direction, 2026-12-06)
Supersedes the earlier per-stage external review schedule. Continue development with internal clause audits, reproducible regression tests and verified P0/P1 remediation at each checkpoint. Request the next Gemini/Claude independent full-source reviews only when the overall implementation candidate is complete. Freeze one identical candidate for both reviewers; distinguish implementation completion from final acceptance. Resolve verified findings and rerun affected tests before final acceptance. Native Windows and actual vendor gates remain open, not waived. No external submission or Actions without authorization.

## Owner-approved hybrid serialization direction (2026-12-06)
Keep one XTypes semantic model and one dds-cdr Core wire engine. Do not force generated Static Type or TypeObject codecs through a runtime SerializationPlan or DynamicData. Lower validated XTypes metadata to a minimal serialization IR (not a second semantic type system); static code generation specializes the IR into direct typed access and shared Core/framing calls; runtime DynamicData uses compiled, immutable, reusable execution plans and checked slot binding. The optional dds-cdr serialization module owns common execution IR/plan mechanics, not XTypes annotations, type identity, assignability or value storage. XTypes owns semantic lowering and consumer binding. Separate wire-plan identity from storage/access-plan identity; include representation/profile and layout revision where relevant. No per-member string/ID lookup or obligatory callback dispatch on the optimized hot path, no unsafe native struct memcpy, and no safety-check bypass. Preserve transactional publication, untrusted-input budgets and schema/lifetime validation. Opcode vs prebound handlers and IR details are candidates, not finalized performance results. After model completion, compare prototypes with existing SerializationPlan and equivalent direct Core path before broad expansion. Measure cold compile/bind, warm, bind-each, size/encode/decode, allocations, peak memory, p50/p99/max, equal wire/validation semantics, scalar and nested/optional/union/map, XCDR1/2 LE/BE and 64KiB/1MiB/10MiB+ including UMAA. Independent golden bytes and vendor interoperability remain mandatory. Core remains pinned f9363e7 functional baseline unless a proven defect/necessary gap; no reverse dependency, new mandatory runtime layers, duplicate byte engine, paid resources or Actions. DSS excluded from XTypes scope. Final full independent review only after implementation candidate complete.

## Normative reference supplied by owner (2026-12-06)
Use supplied formal-20-02-04.pdf, OMG DDS-XTypes 1.3, SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae, as primary normative baseline. Record printed page and clause; inspect relevant tables/figures as needed, distinguish direct evidence from provisional interpretation and external errata. Do not publish or copy reference PDF to source repository. Reaudit prior model decisions before declaring Standard Type Model complete. Maintain existing hybrid CDR boundary and final independent review schedule.

## Owner-run Windows verification (2026-12-07)
Provide a pinned source ZIP via private GitHub archive and local verify_windows.cmd (VS2019/2022 x64 Release/Debug), report.html and evidence ZIP. Keep test inventory and source manifest synchronized with distributable code. Do not claim MSVC pass until native evidence returned. Preserve strict warnings, no paid Actions, distinguish test failure vs not run. Current R0.20 tooling baseline R0.19 100f98521d1e9e1ff12e6a45ca2701ba48e75b5d.

## Windows verification delivery — latest owner directive (2026-12-07)
Supersedes earlier per-checkpoint Windows packaging instructions. Provide the Windows test environment, pinned source archive link, separate runner kit, report demonstration and evidence bundle only when the owner explicitly requests Windows verification delivery. Do not automatically regenerate these packages, run Windows-specific report fixtures, or include Windows download links in routine progress reports. Keep portable CMake test registration and strict C++17 MSVC compatibility as normal development requirements. The last packaged Windows baseline is R0.26: source dd36d4d1805fe13890dd4f2857c0f229b2587d9c, delivery commit 9b726946a83d84e22e5795c57bf68a255a36458c, 19 tests per configuration. Runner and source manifest may intentionally remain pinned to that baseline between delivery requests. On an explicit request, refresh inventory, raw Git blob manifest, pinned source, guide and runner against the selected actual source tree, verify the delivery configuration, then provide it. Never imply stale runner metadata validates newer code. Native Windows execution and evidence remain a release gate, not waived. No Actions or paid resources without authorization.

## Resuming in a fresh chat
Read HANDOFF.md first, then DEVELOPMENT_STATUS.md, ARCHITECTURE.md, CONFORMANCE_XTYPES_1_3.md, and applicable standard clauses. Confirm actual remote branch head and tree before editing. Continue from first unfinished item without asking the owner to repeat already recorded context. Do not assume local files, prior tool sessions or a reconstructed full repository persist. Before claiming compilation/tests, use actual source bytes with matching Git blob hashes and retain commands/logs; if full source cannot be acquired, explicitly limit test scope and record the blocker. Every development checkpoint must include a source/status commit (or explicitly report failed remote write), exact verification scope, remaining tasks, and current next step. No claims of background execution.

## Product-neutral library, module boundaries and independent review (owner direction 2026-12-07)
- DDS XTypes is a general-purpose implementation, not DDS-specific. Use neutral C++ namespace dds::xtypes (detail for internals), include paths and CMake names. No product prefixes in namespaces, public types or generic targets. Consumer-specific integration belongs outside generic modules. Preserve user-declared IDL namespaces verbatim; never rename a user's type to enforce the library naming policy. Frozen legacy main remains unchanged.
- Maintain acyclic logical modules with narrow documented interfaces, single ownership of semantic data, and no reverse dependency on parsers, runtime, vendor adapters or DDS product code. Separate low-level name/ID/graph helpers, semantic model, declaration lowering and metadata, bindings, TypeObject/assignability, serialization integration, frontend, codegen, DDS integration. Prefer logical CMake targets over gratuitous DLL boundaries. Do not split into duplicate semantic models or byte engines.
- Each module requires focused positive, negative, boundary and failure/retry tests, and independent build/test selection where practical. Test dependencies against their contracts, run affected downstream integration and full regression at major gates; keep exact test scope, baseline/hash and untested items in DEVELOPMENT_STATUS.md. Test grouping alone is not proof of enforced dependency isolation. Add actual target/interface dependency checks as modules mature. Default complete test inventory remains available.
- Latest review direction supersedes final-only external-review timing: first independent Gemini and Claude review at a sufficiently mature Standard Type Model checkpoint (scope/arena integration, unified declaration metadata, legacy parity/migration, clause audit and complete regression evidence), before expanding dependent public bindings and serialization. Freeze the same source commit for both, obtain user-transferred reviews, disposition each finding and rerun affected tests. Later cross-module/final review remains required. No automatic external submission, paid services or GitHub Actions. Windows packages on request only.

## Latest owner direction — Claude review deferral (2026-12-07)
Continue actual development without waiting for Claude review (usage limit). Incorporate Claude findings when available later; do not mark that independent review passed or waived. Gemini findings, normative audits, internal robustness and regression remain required; fix verified P0/P1 before dependent expansion, retain release-level native MSVC/vendor/independent review gates. Owner prefers no routine intermediate detailed reports. Continue within the current task execution, not background promises.

## Latest owner direction — continue module development before independent review request (2026-12-07)
Continue all planned module development until the next independent review request, without stopping merely to request routine intermediate independent reviews. Resolve verified P0/P1 and intended-profile defects and obtain actual internal integration/regression evidence before dependent expansion. Claude feedback can be incorporated later, independent review is neither waived nor assumed passed. Keep checkpoints and actual evidence current. Windows delivery only on request; no Actions, paid resources, automatic external review submission, main changes or unproven dds-cdr changes.

## Latest owner direction — impact-based testing and stage regression (2026-12-07)
- Routine implementation checkpoints must use change-impact-based testing, not unconditional whole-repository builds or full CTest runs. Identify the owning module from cmake/XTypesModules.cmake, changed contracts and actual reverse dependencies, including transitive consumers when behavior or public/header contracts can affect them.
- Compile changed tests and affected consumers, execute focused positive/negative/boundary/failure/retry cases and appropriate affected-module regression and dependency contracts. Include affected downstream integration when a shared interface or semantic behavior changes. Do not assume all consumers are unaffected merely because signatures did not change. Use existing CMake module selection and/or explicit targets/CTest filters; reuse incremental builds when source and configuration identity are verified.
- Run full module and integration tests at module completion; run full repository build/regression with the required compiler/sanitizer configurations at major development-stage gates, particularly immediately before requesting independent review and after stage-level review fixes, and at final release validation. Broaden earlier only for justified cross-cutting changes, uncertain impact, build/configuration changes, or a suspected regression. Record the reason, not a blanket full-suite requirement.
- Record actual selected scope, source baseline, commands/results, tests not rerun and the last full-regression baseline in DEVELOPMENT_STATUS.md/checkpoint evidence. A targeted pass is not a new whole-suite pass. Retain P0/P1, standard conformance, robustness, independent review, Windows and vendor release gates; no Actions, paid services or Windows package without owner authorization. Continue actual development without routine review interruption.

## Latest owner direction — bounded independent review packages (2026-12-07)
- Do not require Gemini or Claude to ingest the entire XTypes repository in one review. At each independent-review gate, partition the frozen stage into manageable module or risk-oriented packets, prioritized by normative complexity, security/memory safety, changed contracts and cross-module impact. Split a large module into coherent sub-packets when required by reviewer input limits.
- Each packet identifies exact commit and file/blob manifest, included/excluded paths, relevant standard clauses, review questions, direct dependency interfaces and necessary implementation excerpts, actual test evidence and known limitations. Include enough context for a defensible review; never imply an omitted implementation was inspected. Prefer plain text packets with separate test and build instructions if review tooling cannot unzip/build.
- Maintain a review coverage ledger by module/path, baseline, reviewer, finding/disposition and explicit status (not reviewed, partial, reviewed with open findings, reviewed and resolved). Reviewers may inspect overlapping critical code; coverage is not assumed identical. Reuse prior review evidence only when the relevant implementation and contracts remain unchanged; send deltas and affected downstream interfaces after changes. Keep cross-module contract/integration review separate to address gaps between packets.
- Full automated stage regression still required per impact-based test policy; automated tests are not independent review. Freeze one stage commit for the packets, preserve release gates, disclose unreviewed code and unavailable reviewer results. Do not ask for routine reviews before the requested gate, automatically submit external material, or claim whole-repository review from limited packets.

## New-window quick entry (2026-12-07)
RESUME.md provides a short restart route and latest checkpoint pointer. Still verify actual remote HEAD, read current HANDOFF/DEVELOPMENT_STATUS and applicable clauses, use exact source manifest. Refresh RESUME or point it to latest HANDOFF at subsequent checkpoints; do not depend on prior chat or temporary workspace.

## Latest owner clarification — major functional review units (2026-12-07)
Independent review unit means a major functional module (Standard Type Model, DynamicType/Builder, DynamicData, Static Type Binding, serialization integration, TypeObject/Identifier, Assignability, frontend, codegen, DDS integration), not each internal CMake dependency target. Review Standard Type Model as a single integrated unit by default; split only when actual input limits require it. Preserve exact source pin, coverage ledger, reproducible evidence, cross-module review, and all existing safety and delivery rules.

## Latest owner direction — interface-first and larger development batches (2026-12-07)
Supersedes fine-grained bottom-up sequencing. Define all major XTypes module interface drafts, dependency contracts and usage examples first; adapt them as implementation evidence requires. Batch coherent module functionality and associated fixes, run affected tests, full regression at major module gates, concise evidence/commits. Fix P0 immediately and verified P1/standard/safety blockers before dependent use; track nonblocking P2/P3 for relevant implementation or integration stabilization. Do not spend repeated micro-checkpoints on speculative optimization. Keep one semantic model and dds-cdr Core, separate static/direct and dynamic/compiled access, product neutrality, offline and all final gates. Draft headers are not public implemented APIs. Do not wait for routine external review or redo unchanged evidence. Major module review granularity remains. See design/interfaces/README.ko.md.

## Owner-supplied Dot design review and naming policy (2026-12-08)
Prefer standard names for standardized public API, meaningful responsibility names for internal modules. No unnecessary whole-model rename/retest cycles. Apply naming cleanup in coherent implementation batches. Keep internal ModelAccess and declaration snapshot opaque; no parser dependency for data codecs; separate registration, local type lookup and key hashing; public allowlist/install/export contract before release, draft/detail not supported API. Review disposition docs/reviews/R0_34_DESIGN_DOT_DISPOSITION.md. Retain all prior review/implementation gates.

## Combined R0.34 independent review gate
Use docs/reviews/R0_34_ARCHITECTURE_REVIEW_DISPOSITION.md as current implementation contract over conflicting draft declarations. One production TypeRef/Kind, internal TypeView/MemberView, public standard mapping separate. Builder metadata-preserving root closure, complete typed data/loan API and Annex B DTOs are dependent module gates. Do not import 1.4 policy into 1.3. Batch coherent implementation, not rename-only checkpoints.

## Latest owner direction — legacy main reference
When concrete missing functionality warrants it, selectively inspect existing legacy main implementation as a read-only reference. Record actual commit/path, compare to OMG baseline and redesign contracts, reuse only suitable logic. No obligation to inspect irrelevant code, no wholesale merge, no main changes. Existing development and independent-review gates remain.

## Latest owner direction — development efficiency and Git workflow (2026-12-08)
- Preserve verified source workspaces and per-toolchain build directories/OBJ files, Ninja dependency/log state and compiler caches where permitted. Use Git fetch/diff and blob identity to synchronize only actual changes; never rewrite byte-identical files or restore the entire source archive unnecessarily. Do not reset or clean a dirty workspace without inspecting and preserving user changes. If a complete clone is unavailable, use the verified partial source mirror, remote tree/manifest and changed blobs; label synthetic local checkpoints as such, never as upstream commits. Revalidate the intended source/configuration before relying on cached objects.
- Default to incremental CMake/Ninja builds. Check actual dependencies and dry-run/explain output; changes to headers, definitions, generated files, dependencies, compiler, flags or ABI must invalidate affected outputs. Keep GCC/Clang/MSVC, Debug/Release, sanitizer and module configurations isolated. Never bypass dependencies by touching files or copying arbitrary OBJ files. Optional local ccache/sccache only if installed and authorized; no network cache or paid service. Do not commit generated objects, build trees, credentials, private inputs or caches.
- Prefer narrow stable interfaces, forward declarations where valid, and out-of-line non-template implementation for cold/heavy code when justified by measured build cost. Retain hot-path inline/templates where beneficial; do not introduce runtime indirection, gratuitous DLLs, PIMPL or broad refactors solely to shorten builds. Maintain static/direct and dynamic/compiled serialization contracts. Measure representative no-op, single-CPP and shared-header rebuild time/task counts before/after structural optimization; record runtime/ABI/dependency impact. PCH/unity builds are optional measured optimizations, not substitutes for independent header checks.
- Separate build scope from test scope: full regression may reuse correctly built objects. Select changed/affected modules and downstream consumers for routine work; full module/integration and stage regression remain mandatory. Reserve fresh isolated clean builds for final release/reproducibility, suspect cache, incompatible configuration or specifically required gates; never weaken MSVC/vendor/sanitizer/independent review evidence. Use resource-aware parallelism and resumable target batches, not repeated clean rebuilds.
- Use Git as the durable checkpoint: verify live branch HEAD before work, inspect diff and relevant contracts, implement coherent batches, review diff/check whitespace, run tests on exact candidate bytes, commit source/tests/docs together (or docs-only when appropriate), atomically update expected HEAD and confirm remote HEAD. Avoid forced pushes, speculative rewrites and overlapping edits. For a full local clone use normal branch/fetch/diff/stage/commit operations; for connector-only partial mirrors prefer minimal verified tree deltas, not repeated whole-tree retrieval. If upstream changes, reconcile before pushing. Reuse unchanged test/review evidence only within its exact scope.
- Keep RESUME/HANDOFF/DEVELOPMENT_STATUS concise with latest verified source manifest, configuration, evidence, blockers and next coherent batch; do not regenerate large artifacts, duplicate historical material or Windows delivery kits for routine work. Record cache loss honestly. Continue actual functionality; efficiency must not defer required correctness or standard conformance. Practical workflow: docs/development/INCREMENTAL_WORKFLOW.ko.md. No Actions, paid resources, automatic external submissions, main changes or unproven dds-cdr changes.

## Latest owner direction — remote checkpoint and progress batching (2026-12-12)
- Supersedes temporary no-push instructions for the active `xtypes-redesign-wip-annotation-type` branch only. Preserve existing remote history, publish verified code/tests/docs in coherent batches with a non-forced fast-forward and expected HEAD check. No changes to main, stable redesign or dds-cdr, no manual Actions or unrelated publication. If direct Git is unavailable, use a verified connector tree/commit replay, comparing each exact tree; otherwise preserve bundle and format-patch recovery. Never claim push success without remote ref confirmation.
- Do not report arbitrary unchanged percentages or routine micro-checkpoints before the requested 90% implementation milestone. Keep mandatory gates and honestly distinguish blocked/unverified scope. Do not infer Codex usage limits or run work after response ends.


## Latest owner direction — integrated architecture review r2 and dependency-based tracks (2026-12-12)
- The owner requests durable adoption of the three-review design for new-window continuation. Read [docs/development/ARCHITECTURE_EXECUTION.ko.md](docs/development/ARCHITECTURE_EXECUTION.ko.md) and [docs/reviews/R0_34_ARCHITECTURE_REVIEW_CONSOLIDATED_R2.ko.md](docs/reviews/R0_34_ARCHITECTURE_REVIEW_CONSOLIDATED_R2.ko.md) after the live HEAD check and RESUME.md. They supersede older NEXT ordering and conflicting draft dependencies, not normative obligations or evidence gates. Preserve existing implementation and historical records.
- T0 relevant Model Contract is the next gate: one semantic authority with source/typed/unknown separation, independent read-only TypeView/TypeRef, typed defaults/ranges/key, ID/index/slot, bounded validation, immutable snapshot ownership, publish/rollback and actual independent-consumer/current Linux evidence. T0-design addresses draft DAG and DynamicData value/loan state contract. Reuse existing evidence only for the verified scope and fix actual gaps; do not perform a speculative broad rewrite.
- T1 native DynamicData may enter supported subsets after their T0 contracts are verified, without waiting for complete SCC, full PSM or frontend completion. T2 remaining public API and T3 TypeObject/assignability/frontends are independent work tracks where contracts permit. T4 static direct and dynamic compiled serialization/key/codegen use one CDR Core; static path must not require DynamicData or runtime plan. T5 retains DDS product integration, native Windows, vendor, performance and independent-review gates. No release conformance claim until the relevant profile is actually satisfied.
- Traditional/Modern independently selectable over one native implementation; standard factory entry points retained in full profile via appropriate imports/frontends. Keep TypeObject DTO/wire separate, key adapters separate, no parser/CDR/PSM dependency in native storage. Count logical modules separately from physical libraries; decide ABI/packaging/performance from evidence. No mandatory new DLLs or speculative cache/PIMPL refactors.
- Standard profile and ambiguities remain explicit: XTypes 1.3, XCDR1/2, both mappings, IDL/XML/XSD/JSON, TypeSupport/default DDS types, TypeInformation/Lookup, KeyHash and RTPS version differences. Do not treat reviewed proposals as code or certification, or silently adopt 1.4 beta. Maintain existing requirements and pinned CDR until proven and approved changes. No arbitrary progress estimates or claims of tests not run. Continue active WIP verified non-force checkpoints and refresh handoff documents; main/stable/CDR changes and manual Actions remain prohibited.


## Latest owner direction — mandatory new-chat continuation prompt (2026-12-12)
- At the end of every substantive development work session or handoff (including partial completion, interruption, a blocked build, or an observable quota threshold), include a ready-to-copy Korean prompt for a NEW chat in the final user-facing response. This is a handoff requirement, not a request to create a new chat after every small commit or repeat progress reports during a batch.
- Before closing, update RESUME.md, HANDOFF.md and DEVELOPMENT_STATUS.md as appropriate with actual completed scope, current track/gate, exact tested source/configuration, test evidence, limitations, and concrete next work; checkpoint verified changes on the active WIP branch and confirm remote HEAD. Preserve any uncommitted/unpushed work with an exact recovery reference if needed. Never invent a commit, successful push, test result, or available recovery file.
- Generate the prompt from the actual end-of-session state, not a stale fixed SHA: include repository, branch, last confirmed remote HEAD, latest local checkpoint/dirty or recovery state if different, completed and verified scope, remaining blockers and next coherent implementation batch. Instruct the new chat to fetch live HEAD and read AGENTS.md, RESUME.md and the architecture execution/review documents before resuming, prefer newer verified evidence, and avoid redoing completed work. Keep C++17/Windows/Linux, standard-first XTypes 1.3, single semantic model and pinned dds-cdr, independent T0–T5 tracks and non-force verified WIP checkpoints. Do not modify main/stable/CDR or manually trigger Actions. See docs/development/ARCHITECTURE_EXECUTION.ko.md §8 for the handoff template.
