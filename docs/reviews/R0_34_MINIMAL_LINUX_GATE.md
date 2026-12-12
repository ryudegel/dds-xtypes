# Stage 6 — MINIMAL Linux 전체 검증 게이트

검증한 소스는 로컬 커밋 24c7a9d219c4f5339f73cceb0847c61e2915116c (tree 71c54385af69e2916ca57384226244c3799b9aa6)이다. 원격 WIP는 9977f25eedea26349c989bcf3f0498d6c41c9a58이다. 푸시 없음.

GCC 14.2 Debug와 Clang 19.1.7 Debug ASan/UBSan의 전체 CTest 각각 103/103. Traditional/Modern preview, libxml2 XML, 고정 dds-cdr f9363e7 Core의 Minimal XCDR2가 활성화됐다. 같은 구성의 Ninja에서 각 3개 오브젝트와 2개 실행 파일을 다시 빌드했고, 전체 CTest 후 no-op을 확인했다.

서로 다른 설치 경로와 복사된 독립 소비자에서 각 도구 체인 Traditional 1/1과 Modern 2/2를 통과했다. 설치된 헤더 각각 46개/56개를 실행 소스와 바이트 대조했다. LSan이 ptrace 오류로 차단되어 Clang은 detect_leaks=0으로 실행했다. GCC Release, native Windows, vendor cross-wire runtime 및 독립 리뷰는 미실행이다.

Stage 6 OPEN. 다음은 수신 wire decoder, Complete XCDR2와 witness-free TypeRef, SCC 이름 순서/재귀 정책과 PSM 계약이다.

검증 로그 SHA256

680b77994eb3dfa00cb3ee5970fed05bc6e725958d53de6cdb1add8dc096e49f  ../evidence/local-full-gcc-24c7a9d.log
f9f27027d665bccfacf8e40999484cfed052f7c2bce9def2bd2cb5f3dc6baea1  ../evidence/local-full-clang-24c7a9d.log
e7ef7155f1d1e26919ad92460c44351da4eb4bfad2585edf75ba5464f9c431ff  ../evidence/local-install-gcc-24c7a9d.log
21485f8948a604e398b62e427f54c3b45bd6558b1ec5620e7cd1507160f89646  ../evidence/local-install-clang-24c7a9d.log
