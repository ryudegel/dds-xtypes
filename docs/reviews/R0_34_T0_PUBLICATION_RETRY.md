# T0 Complete import·draft 발행 실패와 재시도

원격 부모 `e6a585c08140fc6950fd0a66f4bfb83156767106`, 로컬 부모 `6324e3177edd9f251ebc27a5f012d177cc74d26c`, 부모 tree `7c53685f69a28289f1c525bda9e2f9b4bb130744`. 시험 소스 Git blob `a09d91a55eadf3be6763a6d87793ef73e355c333`. 기존 테스트 전용 ordinary global allocation fixture를 사용했다.

- CompleteObjectImport가 구조·annotation·range·Unknown default를 발행하는 경로에서 allocation 실패 92개를 주입했다. 이전에 발행한 다른 선언의 snapshot이 호출자에 남는지, 동일 Complete DTO를 다시 import하면 새 TypeArena에서 정상 선언과 동일한 결과가 나오는지 확인했다.
- 같은 선언을 가져온 TypeGraphDraft에서 명시적 기본값으로 바꾼 뒤 build 실패 99개를 주입했다. 이전 snapshot은 Unknown 판정을 유지했고 같은 draft와 handle로 다시 build하면 새 arena에서 기본값과 range가 일치했다.
- Linux GCC 14.2 Release 및 Clang 19.1.7 ASan/UBSan. 각 CMake/CTest 구성에서 동일 integrated test, 기존 draft allocation test와 dynamic_type / type_object 의존성 검사 총 4/4 통과. LSan은 이 구성에서 비활성. production 코드 변경 없음.

ordinary allocation 경로와 해당 fixture 결과를 다룬다. 별도 allocator, 다른 데이터 모양과 오류 전 범위, Windows, full current regression과 독립 구현 리뷰는 이 배치에서 실행하지 않았다. T0 OPEN.
