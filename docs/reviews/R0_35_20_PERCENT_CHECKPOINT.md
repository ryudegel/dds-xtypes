# Codex 5시간 잔여 20% 체크포인트

계정의 5시간 창이 잔여 20%라는 확인이 들어와 신규 구현을 중단했다. 이 창에서 별도 한도 수치를 조회할 수 있는 도구는 없었다. 아래 전체 회귀는 20% 신호 전에 시작했다.

시험 코드 후보 로컬 `01592aafb89547b9b348df7917cd30731a75febf`, 원격 `4001290652c41bc18b4fd16c15fc89652226e346`, tree `06489c7eacb507ca8940717cf0c4637492ae9559`. 이 기록 커밋은 문서만 추가한다. dds-cdr 고정 `f9363e7a68124da5746da2ca1a2cc6383116c353`, tree `028ae8708ec419a7d86abb8ddbf868245cb9cb1e`. C++17 확장 OFF, CMake 3.31.6, Ninja 1.11.1, LibXml2 2.9.14, Linux. CMake의 all 테스트, Traditional·Modern preview, XML frontend 및 고정 Core를 켰다. ASan/UBSan은 지원하는 Clang 구성에서 사용했고 이 호스트의 LeakSanitizer 시도에는 ptrace 제약 진단이 발생했다.

| 동일 코드 후보 | 결과 |
| --- | --- |
| Linux GCC 14.2 Release 전체 CMake/CTest | 110/110 통과 |
| Linux Clang 19.1.7 ASan/UBSan 전체 CMake/CTest | 110/110 통과 |
| 이전 T2 SHA의 Clang 격리 설치 | Traditional 1/1, Modern 2/2, Complete 1/1 |
| 이전 T0 KeyHash 초안 GCC/Clang | 각 22/22 컴파일 및 금지 전이 거부 |

최종 후보의 별도 설치는 이 신호 이후 다시 시작하지 않았다. Windows, 실제 벤더 및 UMAA, 성능, KeyHash 바이트, 독립 구현 리뷰는 미검증이다. 독립 설계 리뷰는 입력 증거로 사용했다.

가변 컬렉션 주소, 구조 표본 순서, 발행 재시도(각 Complete 92개, draft 99개), native Boolean/Int32·고정 구조·optional·Unknown, Complete→Modern 직접 투영은 해당 집중 시험과 통합 시험을 통과했다. T0 OPEN, T1·T2 진행 중, T3·T4 OPEN. 다음 순서는 실제 loan/epoch, read-only와 IR/plan 및 TypeObject DTO/wire·TypeSupport 초안 경계다. 독립 T3에서 현재 Complete wire-only 경로의 named collection과 TypeInformation을 표준과 대조하고, T4는 의존 계약의 검증 이후 연결한다.

기존 체크아웃과 이전 복구본을 보존했다. 작업 지시로 열린 WIP에만 정상 fast-forward를 사용했다. 이 인계 후 같은 작업에서 신규 구현을 시작하지 않는다.
