# Stage 6 — Minimal Struct 및 Union의 XCDR2 수신

원격 WIP 9977f25eedea26349c989bcf3f0498d6c41c9a58, 로컬 부모 8f7ee60df0b9943c8543d2b7df832c5272123adf. DDS-XTypes 1.3 §7.3.4.5/§7.4.2 및 Annex B 인쇄 273–276쪽의 MinimalStructType/MinimalUnionType을 dds-cdr f9363e7 Core로 수신한다. Struct base의 TK_NONE, Union discriminator, member ID/flags/name hash와 레이블 순서를 유지한다. 현재 DHEADER에 남은 범위 및 작업량으로 sequence 원소 수를 제한하고, 기존 validator와 정규 bytes/identity 검증을 통과한 결과만 반환한다. 순서·플래그의 기존 RequireAgreement 정책을 적용한다.

GCC 14.2 Debug / Clang 19.1.7 Debug ASan/UBSan 집중 CTest 각각 5/5. 독립 골든 Struct/Union 수신, 잘못된 원소 수와 hash가 일치하는 범위 밖 Boolean 레이블을 거부하는 시험을 추가했다. LSan 환경 차단. 마지막 103/103 회귀 및 두 독립 설치 실행 소스는 92855bf. Windows/벤더/독립 리뷰 미실행. 푸시 없음.

검증 로그 SHA256

1c635057e0118596a0cc1e84055c36e2ea652b4f7d89b17dd878f16a79c3af7a  ../evidence/local-aggregate-read-gcc.log
7c9a07061067d7825792d03ff9d5a40d86f18bdd3041004294adb1b64775f6bb  ../evidence/local-aggregate-read-clang.log
