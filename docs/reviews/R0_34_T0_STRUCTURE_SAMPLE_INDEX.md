# T0 구조 표본 위치 계약

원격 부모 5ae241ec4a0b666023a9759a0323dc3536c345df, 검증 로컬 부모 b62970d51d554c89a962f52466e80f32f08f470a, 동일 source tree d05146d1f2676a00d0c43020178c6ee074b45938. 기존 완료한 고정 배열/가변 컬렉션 주소를 재구현하지 않았다.

OMG DDS-XTypes 1.3 §7.5.2.11.1 및 .6, 인쇄 205–207쪽. 보이는 구조 표본 순서는 선언 순서/MemberId/slot의 의미에서 독립적이다. StructureSampleIndexView는 현재 표본에서 실제로 보이는 슬롯을 저장소가 제공한 순서대로 소유해 SampleIndex와 슬롯의 양방향 조회를 제공한다. SampleIndex를 기존 가변 컬렉션 내부 인덱스와 공유하되 배열의 FlatIndex 및 schema MemberIndex/MemberId/SlotIndex와 구분한다. 생략된 슬롯을 나타낼 때 schema를 수정하거나 기본값 및 Optional 값을 추측하지 않는다. 범위·중복·항목/작업 한계 위반 시 발행하지 않는다. schema snapshot을 보유한다. 표본 변화 후 view 갱신, 실제 값의 존재/기본값, epoch, 대여 및 공개 오류 변환은 후속 값 저장소가 소유한다.

동일한 CMake/Ninja/C++17 입력에서 소스 의존성이 일치한 오브젝트를 사용하고 변경된 TypeView 및 영향 소비자를 증분 빌드했다. Linux GCC 14.2 Release와 Clang 19.1.7 Debug ASan/UBSan 각각 module/독립 소비자/의존성 3/3, 동일 후보의 Complete import → draft → sample index 1/1, 전체 모듈 inventory 스크립트 통과. 선언과 다른 순서, optional 누락과 명시 노출, snapshot 구분, caller 목록의 독립 소유, out-of-range/중복/한도 실패와 재시도 포함. LSan, 전체 107/설치, Windows/벤더/UMAA/성능/독립 구현 리뷰 미실행. 공개 PSM, TypeArena 권위, dds-cdr Core 변경 없음.

다음은 Unknown 초기화, 실제 value/loan 상태·epoch, native/import 공통 발행 및 실패 재시도, 독립 DAG 확인이다. 해당 계약이 확보된 뒤 T1 scalar/struct. T0 OPEN, T1 미착수.

검증 로그 SHA256

8bca43557a9f0c150c711e2139db1201bdc3ee862a27e6fe63265a14bd542481  ../evidence/t0-sample-gcc.log
791d3056b934a75ab9fed9fb6a5751df5a6df44b2496fef0effb5f4108bbd854  ../evidence/t0-sample-clang.log
