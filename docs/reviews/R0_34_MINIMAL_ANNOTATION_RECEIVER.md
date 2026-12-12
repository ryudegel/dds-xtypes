# Stage 6 — ordinary Minimal AnnotationParameterValue 수신

원격 WIP 9977f25eedea26349c989bcf3f0498d6c41c9a58, 로컬 부모 01d275e23df255907350509f5dfc5b7943f3715f. DDS-XTypes 1.3 §7.3.4.5, §7.4.2 및 Annex B 인쇄 270–271/277–278쪽. dds-cdr f9363e7 Core의 wire scalar, bool, UTF-8/16 및 binary128 API로 AnnotationParameterValue 18종을 읽는다. Strict 문자열 검증, 기존 typed validator, 정규 본문과 도달 ordinary hash 검증을 거친다. 제한 정책이 적용되는 ordinary Minimal TypeObject 변형 열 가지의 encode/decode 경로가 준비됐다. SCC 묶음의 수신·이름 순서와 Complete TypeObject는 남아 있다.

GCC 14.2 Linux Debug와 Clang 19.1.7 Linux Debug ASan/UBSan 집중 CTest 각각 5/5. 18개 독립 bytes/hash golden에 대한 decoding, 잘못된 UTF-8/Boolean 및 기존 잘림·범위 검증을 실행했다. LSan 환경 차단. Windows/벤더/독립 리뷰 미실행. 푸시 없음. Stage 6 OPEN.

검증 로그 SHA256

37913528ed35f58af338102e0198c9a1c3b9ea100f33cb9a144ab2f4a9bf8120  ../evidence/local-annotation-read-gcc.log
8b3400575bb6353ab84a6e49b203b1320a030fa3d92fcea3e720f306069e2dbb  ../evidence/local-annotation-read-clang.log

## 해당 소스 전체 검증

- 원격 WIP 9977f25eedea26349c989bcf3f0498d6c41c9a58, 실행 로컬 f491768694eaf1ee93cc898702f8d8e70d8d4d19, tree 2043ad2cd100a22fd37173b5b81b6108afc1a43f. 푸시 없음.
- GCC 14.2 및 Clang 19.1.7 ASan/UBSan 전체 CTest 각각 103/103, 최종 Ninja no-op. 두 도구 체인에서 별도 Traditional 1/1 및 Modern 2/2, 설치 헤더 46/56개 바이트 일치. [근거](docs/reviews/R0_34_MINIMAL_ANNOTATION_RECEIVER.md).
- Stage 6 OPEN, 70%. 다음은 SCC ordered sequence 수신 및 이름/재귀 정책, Complete wire/TypeRef 및 PSM 계약. LSan 환경 차단, Windows/벤더/독립 리뷰 미실행.

1a81fa876e3444ade2794d0447f1194509f719c94e43481e21a0af38528db7a9  evidence/local-full-gcc-f491768.log
cbb70b85521d561fa8a09b22857be64595ff4eafe05b0e8a0c9818d5f784ab7b  evidence/local-full-clang-f491768.log
e7b958dff31e6fd08f94cba976b8df6748a8dab261bdf7fce74e8a7866889d7b  evidence/local-install-gcc-f491768.log
b72e3a4f58c22c6419ea2b187c3edbb804b75e6d31b69067da3bb5c985bd8292  evidence/local-install-clang-f491768.log
