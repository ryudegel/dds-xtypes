# Stage 6 — 검증된 일반 MINIMAL identity의 strong assignability 연결

원격 WIP 9977f25eedea26349c989bcf3f0498d6c41c9a58. 로컬 부모 f3aa319e9a59d17f5b929fa26e1637f9dc2743c1. OMG DDS-XTypes 1.3 §7.2.4.3–4.1, 인쇄 60–61쪽 및 §7.3.4.7, 113–114쪽에 따라, 두 ordinary 의존성 집합의 해시를 dds-cdr f9363e7 Core의 XCDR2 LE로 각각 검증한 경로에서 동일 TypeIdentifier를 일반 및 strong assignability 근거로 사용한다. 예제는 bound가 다른 두 sequence가 동일한 non-delimited FINAL 원소를 갖는 경우로, outer TypeIdentifier가 서로 달라도 원소를 strong으로 판단한다. XCDR1/2 샘플 encoding 선택과 TypeObject hash의 XCDR2 LE 규칙은 독립적이다. 기존 미검증 API, KeyErased/KeyHolder 처리 및 annotation 선언의 sample 할당 가능성 경계는 유지한다. SCC 이름 정규성이나 일반 bitset/enum 규칙을 추정하지 않았다.

Linux GCC 14.2 Debug 및 Clang 19.1.7 ASan/UBSan Debug의 기존 일치 CMake/Ninja 작업에서 집중 CTest 각각 5/5, 독립 TypeObject 헤더 및 전체 dependency inventory 통과. FINAL 원소의 XCDR1/2 strong 경로, 위조된 해시 및 annotation 정의의 동등성/할당 가능성 구분을 추가했다. 이전 1차 로컬 게이트 e1d5338adfe9b2a7d28e22be7d7194e9a323f16a의 전체 CTest는 양쪽 103/103이고, 독립 설치 Traditional 1/1 및 Modern 2/2가 양쪽 통과했다. 이 기록의 신규 SHA에서는 집중 시험까지 실행했다. LSan은 환경의 ptrace 오류로 차단되고 재시도는 detect_leaks=0이었다. Windows/벤더/독립 리뷰 미실행.

남은 범위는 수신 decoder, Complete XCDR2 및 원본 증거 없는 TypeRef, SCC canonical FQN/receiver 정책과 재귀 strong, 완전한 PSM 계약이다. Stage 6 OPEN. 원격 푸시 없음. 작업자가 300분 계정 사용량 API에서 값을 얻을 수 없었고, 조정 Dot이 이 배치 진행 중 64%를 확인했다.

검증 로그 SHA256

- local-strong-gcc.log 33172a98f50cbc778492b3983f42f766928c528db31f005141708052e20410f2
- local-strong-clang.log a8455b468ce0185bbde9dadbb421193fd418091fe5ba568f2532d92b4d6d43de
- local-full-gcc.log 8b0f7eb78127e7fd7909e9d97e9481b2903f9debfa40eda8bf4571c0a78dabde
- local-full-clang.log 7ccb3be14aea744c3fe01893f2be9adb888ae01fb81a6373fffc019cd8efbb5c
- local-install-gcc-e1d5338.log 0531158e5d02cb1d5acdc572f8924ed7ef6142507eb44eeb5a6caad790337b44
- local-install-clang-e1d5338.log bf79cd5fc6e60011987901b1c75022b934b09687d4e24584e31960a7a13ae8ca
