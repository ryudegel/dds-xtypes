# T2 Complete import의 Modern 직접 투영

원격 부모는 `f7a654c06716fbc562b6c50e14712067c1389344`, 대응 로컬 부모는 `b948c8c9abc5a3665a048a0984f4faf1ca23cfb6`이다. 부모 tree는 `6b97f5d73eb2b1ad778d670240e9899fd2d5f8a3`이다. dds-cdr 고정 Core `f9363e7a68124da5746da2ca1a2cc6383116c353`을 사용했다.

VerifiedCompleteType은 검증한 TypeRef 하나로 양쪽 preview를 제공한다. Modern generic, annotation, structure, union 및 map은 기존 내부 접근 권한을 통해 그 참조를 직접 받는다. BindingInterop의 공개 변환은 동일한 Modern 투영과 이전 nil·종류 검사를 사용한다. Complete 확장의 결합 패키지는 두 매핑을 계속 제공한다. 각 독립 매핑 소비자는 자신의 공개 패키지를 사용한다. 기존 TypeArena, 소유권, Complete 검증 및 CDR 경계를 적용한다.

Complete 소비자는 새 import 값에서 Traditional 조회 전에 Modern generic·typed 구조를 읽고, 구조를 map/union으로 요청하면 거부하는지 확인한다. 기존 annotation, union, map 및 왕복 interop 시험도 실행했다.

| 실제 실행 | 결과 |
| --- | --- |
| Linux GCC 14.2 Release, 저장소 CMake/Ninja, Complete binding·interop·Traditional·Modern·Modern aggregate | 5/5 |
| Linux Clang 19.1.7 Debug ASan/UBSan, 동일 5개 CTest | 5/5 |
| 별도 Clang 설치 트리의 Traditional 소비자 | 1/1 |
| 별도 Clang 설치 트리의 Modern 일반·aggregate 소비자 | 2/2 |
| 별도 Clang 설치 트리의 Complete 확장 소비자와 고정 Core | 1/1 |

C++17, 확장 옵션 OFF. 변경한 세 코드 파일의 Git blob은 각각 BindingInterop `f43cdb86780fa5073662fa585aa91bcc698801da`, CompleteTypeObjectBinding `c9bbb680ef3e1dc5abb0b2882081e4ea93087062`, Complete 소비자 `c5dd33244cffeb1bc4ac83af32d0805f9fbac6e5`이다. 이 배치에서 전체 회귀, GCC 별도 설치, LSan, Windows, 실제 벤더, UMAA, 성능과 독립 구현 리뷰를 실행하지 않았다. T2는 진행 중이다.
