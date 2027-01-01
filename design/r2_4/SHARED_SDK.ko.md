# B34–B42 · XTypes 공유 라이브러리 설계와 시험 기록

2027-01-01 · 개발 브랜치 ci/xtypes-r24-shared · 코드 34fe7c082658c08b16fdb5a3737bb693c6fbfa1b

## 공개 계약

DDS-XTypes의 타입 기술, 빌더, 동적 데이터, 대여 및 동등성 의미는 기존 엔진에서 처리한다. C++ 공개 매핑의 이름, 참조 방식, 반환 코드 및 예외 경계를 유지하는 것이 목표다. 표준은 구현 클래스명이나 배포 형식을 강제하지 않는다. 파일 인덱스와 bare XCDR 코덱은 제품 확장이다. 이번 기록은 OMG 전체 적합성 인증이나 기존 바이너리의 교체 보증을 의미하지 않는다.

|단계|구현과 검증 위치|
|---|---|
|B34 의존성|product/include 아래 20개 공개 헤더가 설치 대상이다. 엔진 include, backend 생성물, CDR 소스, 코드 생성기, 개발자 문서는 후보 ZIP에서 제외한다. release/package.py가 경로, 파일 크기, 심볼릭 링크, 라이선스와 ZIP 무결성을 검사한다.|
|B35 수명과 ABI|참조 객체는 팩토리 생성과 가상 소멸자를 사용한다. 기술자와 열거형은 값으로 유지한다. STL, 예외, 스마트 포인터가 경계를 지나므로 호환되는 C++17 툴체인과 런타임이 필요하다. 정적 버전 사용자는 다시 빌드한다.|
|B36 Traditional|DynamicType, DynamicTypeBuilder, DynamicTypeMember를 각 Impl과 분리했다. product/Traditional.cpp의 TypeQueries가 공통 조회를 맡는다. 팩토리의 정적 진입점은 그대로 제공한다.|
|B37 데이터|DynamicDataImpl이 샘플과 대여 수명을 관리한다. 복제, 반납, descriptor 오류와 출력 보존을 release/data.cpp 및 regression.cpp에서 확인한다. 정확한 ID·종류의 읽기에서만 read_exact_field를 사용한다.|
|B38 Modern|Modern.cpp, ModernData.cpp와 ModernInternal.hpp에서 값 객체를 내부 delegate로 연결한다. backend.py가 기존 매핑을 비공개 네임스페이스에 구성한다. release/interop.cpp가 두 매핑의 변환을 확인한다.|
|B39 입력과 전송|Frontend.cpp의 범위 객체와 IdlTypeIndex가 기존 파서를 재사용한다. 새 인덱스는 성공 시 교체한다. DynamicCodec::bind로 계획을 만들고 create_sample로 수신 대상을 만든다. 프로필, 레이아웃, 예산 검사를 유지한다.|
|B40 링크|xtypes_sdk가 컴파일된 엔진을 재사용한다. Windows는 명시적 내보내기와 import LIB, Linux는 hidden visibility와 public.map을 사용한다. 정적 기준과 시험용 내부 공유 타깃은 설치하지 않는다.|
|B41 소비자|shared_sdk만 설치하고 sdk.zip을 공백 포함 디렉터리에 푼다. release/CMakeLists.txt에서 SDK의 include 및 바이너리로 별도 빌드한다. 초기 후보의 libxml2 요구 사항은 [내장 XML 리더](XML_READER.ko.md)에서 제거했다.|
|B42 시험|배포본 공개 소비자 14개와 내부 전수시험은 분리한다. 169개 엔진 시험에는 비공개 심벌과 고장 주입이 필요하다. MSVC 내부 DLL에서만 sdk_fault_bridge를 링크해 실행 파일의 할당 실패 카운터를 공유한다. 배포 DLL에는 주입 코드를 연결하지 않는다.|

## 성능과 실패 원자성

FINAL 구조체, 필드 1~128개, 전부 연속된 필수 Int32, 호스트와 같은 바이트 순서인 경우에 한해 정렬된 임시 배열을 쓴다. 송신은 방문과 비용 차감 후 결과를 복사한다. 수신은 크기, 깊이, 예산을 확인하고 commit_native_scalars로 일괄 반영한다. 다른 형식은 기존 CDR 경로를 유지한다. release/regression.cpp에서 1·8·9·128·129개 필드, 두 엔디언, XCDR1·2, 음수 바이트, 잘림과 여분 바이트를 검사한다.

로컬 비교는 기존 정적 라이브러리와 새 SO를 동일 CPU에서 교대로 20쌍 실행했다. release/extended.cpp가 27개 항목을 측정한다. [원자료](timings.csv)의 change_pct는 각 쌍의 (SO/정적 − 1) × 100이다. CI는 같은 커밋의 엔진을 정적으로 묶은 기준과 비교한다. 빌드와 장비가 다른 측정값을 합산하지 않는다.

27개 중 26개 쌍별 중앙값이 감소했다. 단일 필드 IDL 파싱·빌드는 0.353% 증가했다. 전체 환경에서 저하가 없다고 단정할 수 없다.

|측정|정적 ns|SO ns|쌍별 변화 %|
|---|---:|---:|---:|
|traditional.set_get.1|40.46|24.607|-39.286|
|modern.set_get.1|39.814|27.619|-31.065|
|traditional.create.1|760.562|746.823|-1.891|
|modern.create.1|713.62|669.537|-5.881|
|idl.parse_build.1|11804.454|11978.625|0.353|
|tx.xcdr2.1|28.881|27.99|-5.318|
|rx.xcdr2.1|30.85|21.349|-30.611|
|tx.xcdr1.1|29.376|29.325|-2.473|
|rx.xcdr1.1|30.152|20.93|-30.758|
|traditional.set_get.8|39.826|25.45|-35.601|
|modern.set_get.8|40.256|27.478|-31.248|
|traditional.create.8|1481.129|1450.371|-2.497|
|modern.create.8|1380.624|1388.322|-0.009|
|idl.parse_build.8|43815.954|41428.45|-8.12|
|tx.xcdr2.8|43.808|30.13|-29.935|
|rx.xcdr2.8|53.948|28.592|-45.201|
|tx.xcdr1.8|44.534|31.165|-30.758|
|rx.xcdr1.8|51.879|28.882|-43.946|
|traditional.set_get.128|39.987|25.31|-37.318|
|modern.set_get.128|39.94|28.347|-29.188|
|traditional.create.128|11541.706|11157.121|-5.059|
|modern.create.128|11376.027|10940.649|-3.284|
|idl.parse_build.128|620997.867|593120.958|-4.737|
|tx.xcdr2.128|130.167|119.435|-7.318|
|rx.xcdr2.128|195.612|185.581|-6.798|
|tx.xcdr1.128|130.285|117.519|-8.205|
|rx.xcdr1.128|195.766|186.553|-3.167|

## 검증 범위와 인계

- 로컬 Linux SO에서 UMAA 594개 파일의 858개 선언 모두 경로 일치 및 빌드 성공. 397개 토픽에서 IDL과 코드 생성 타입을 양방향 비교했다. 명시적 어노테이션과 플래그 전용 구성 각각 397 × 16건, 합계 12,704건 통과. 타입 equals는 각각 397건과 0건이 참이었다. 메타데이터 동등성과 전송 성공을 구분한다.
- 100회 준비 후 glibc mallinfo2의 사용 블록과 매핑 바이트 합계를 2,000회와 추가 20,000회에 확인했다. 메모리 대조군은 16,384바이트를 할당한다. 기본 설정에서 88,672 → 89,120 → 89,120 B로 448 B 증가 뒤 유지됐다. tcache를 끄면 75,152 B로 일정했다. 힙 증감은 도달 가능성 검사와 구분한다.
- 로컬 ptrace 제약으로 LSan 양성 대조군 실행이 실패했다. 이전 Linux CI의 137바이트 대조군 및 공개 소비자 LSan 통과 기록은 최종본 재검사를 대체하지 않는다. Windows Release 힙 증감과 Debug CRT 차이도 각각 판정한다.
- 최종 Actions는 사용자가 확인한다. .github/workflows/xtypes-r24.yml의 shared 두 운영체제 및 crt 작업, check 아티팩트의 XML과 basic.csv 및 timings.csv를 대조한다. 후보 ZIP 생성만으로 출하를 승인하지 않는다. 벤더 재시험과 독립 리뷰는 범위에서 제외했다.
- 저장소 공개 설정은 유지했다. 추후 비공개 전환 시 별도 Core 저장소의 읽기 권한과 워크플로 체크아웃을 재확인한다. 비공개 전환이 기존 복제본을 회수하지는 않는다.
