# Stage 6 — ordinary Minimal AnnotationParameterValue 수신

원격 WIP 9977f25eedea26349c989bcf3f0498d6c41c9a58, 로컬 부모 01d275e23df255907350509f5dfc5b7943f3715f. DDS-XTypes 1.3 §7.3.4.5, §7.4.2 및 Annex B 인쇄 270–271/277–278쪽. dds-cdr f9363e7 Core의 wire scalar, bool, UTF-8/16 및 binary128 API로 AnnotationParameterValue 18종을 읽는다. Strict 문자열 검증, 기존 typed validator, 정규 본문과 도달 ordinary hash 검증을 거친다. 제한 정책이 적용되는 ordinary Minimal TypeObject 변형 열 가지의 encode/decode 경로가 준비됐다. SCC 묶음의 수신·이름 순서와 Complete TypeObject는 남아 있다.

GCC 14.2 Linux Debug와 Clang 19.1.7 Linux Debug ASan/UBSan 집중 CTest 각각 5/5. 18개 독립 bytes/hash golden에 대한 decoding, 잘못된 UTF-8/Boolean 및 기존 잘림·범위 검증을 실행했다. LSan 환경 차단. Windows/벤더/독립 리뷰 미실행. 푸시 없음. Stage 6 OPEN.

검증 로그 SHA256

37913528ed35f58af338102e0198c9a1c3b9ea100f33cb9a144ab2f4a9bf8120  ../evidence/local-annotation-read-gcc.log
8b3400575bb6353ab84a6e49b203b1320a030fa3d92fcea3e720f306069e2dbb  ../evidence/local-annotation-read-clang.log
