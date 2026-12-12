# Stage 6 — Minimal TypeIdentifier의 XCDR2 수신

원격 WIP 9977f25eedea26349c989bcf3f0498d6c41c9a58, 로컬 부모 e8668759f0f6f929a7d47623506d7bb3315becb0. DDS-XTypes 1.3 §7.3.4.2 Table 29, §7.3.4.9.3과 Annex B에 따라 원시 및 좁은/넓은 문자열, plain sequence/array/map, 일반 Minimal hash, resolved SCC 멤버 식별자를 dds-cdr f9363e7 Core의 XCDR2 LE로 읽는다. 정규 재직렬화를 원문과 대조한다. 문자열 폭, 출력 전에 전체 범위 소비, 컬렉션 dimension/flags와 의존 도메인, SCC frame/index, 바이트/작업/깊이 한계를 확인한다. SCC 그룹 lookup의 index 0과 Complete 도메인, 참조 대상 및 실제 TypeObject 본문 수신은 별도 계약이다.

Linux GCC 14.2 및 Clang 19.1.7 ASan/UBSan 집중 CTest 각각 5/5. 독립 바이트 예제, 잘못된 width/padding/EK, 초과 dimension, 잘림과 추가 바이트, 잘못된 SCC index 및 zero hash, 바이트와 작업 예산을 검증했다. LSan 환경 차단. 마지막 전체 회귀와 별도 설치는 92855bf R0_34_MINIMAL_RECEIVED_BYTES.md 근거 참조. 푸시 없음.

다음은 같은 Core의 TypeObject 본문 수신기, Complete wire/TypeRef, SCC 정규 순서/재귀와 PSM 계약이다. Stage 6 OPEN. Windows/벤더/독립 리뷰 미실행.

검증 로그 SHA256

1e1473a20d0024132584107a2736d63d09c876a150a59b8d7a2bda3ffdf6a669  ../evidence/local-identifier-gcc.log
e7a7b7578765aa22d42874aef08af82fea9c71cf64ecd527618c9ad2f61a51f6  ../evidence/local-identifier-clang.log
