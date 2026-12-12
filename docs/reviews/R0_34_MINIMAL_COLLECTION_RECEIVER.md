# Stage 6 — Minimal Alias 및 collection TypeObject 수신

원격 WIP 9977f25eedea26349c989bcf3f0498d6c41c9a58, 로컬 부모 59d2301c4a425ddea82521646a922fe32523e29d. DDS-XTypes 1.3 §7.3.4.5/§7.4.2 및 Annex B의 ordinary Minimal Alias, Sequence, Array, Map 본문을 dds-cdr f9363e7 Core의 XCDR2 LE DHEADER 범위 안에서 읽는다. 앞서 구현한 Minimal TypeIdentifier 수신기와 rich decoded object validator를 재사용한다. 정규 본문, 주장 root hash, 도달 가능한 일반 의존성 해시를 검사한 뒤 객체를 반환한다. 완전한 수신기는 Struct/Union/Enum/Bitmask/Bitset/Annotation 및 SCC sequence의 해석을 추가해야 한다.

Linux GCC 14.2 Debug 및 Clang 19.1.7 Debug ASan/UBSan 집중 CTest 각각 5/5. 독립 골든 canonical 본문의 4개 변형, 도달 Alias dependency, 프레임 경계/잘린 본문, 불일치 hash 및 의존성, 미지원 discriminator, 작업·바이트 예산을 확인했다. LSan 환경 차단. 마지막 전체 CTest 및 독립 설치 실행 소스 92855bf. Windows/벤더/독립 리뷰 미실행. 푸시 없음.

검증 로그 SHA256

36b49f724df84fc9be955c05e5ae3b5b15e81ecd86d6e4f5026b0bcc153ddeef  ../evidence/local-object-read-gcc.log
a5e870fde85c0e108d0d553b3d0df65206d75afab35c40591eca8d4070fbfe20  ../evidence/local-object-read-clang.log
