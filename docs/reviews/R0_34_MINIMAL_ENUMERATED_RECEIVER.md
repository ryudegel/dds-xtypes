# Stage 6 — Minimal Enum, Bitmask, Bitset 수신

원격 WIP 9977f25eedea26349c989bcf3f0498d6c41c9a58, 로컬 부모 7336d6e82ae150daf0fb6b3eb10e907f699a8ef1. DDS-XTypes 1.3 §7.3.4.5, §7.4.2 및 Annex B 인쇄 282–286쪽에 맞춰 Enum literal, Bitmask bit, Bitset field의 프레임과 필드를 dds-cdr f9363e7 Core로 읽는다. 기존 semantic validation 및 정규 XCDR2와 root/dependency hash 확인을 거친다. 이 수신기에서 Enum 판별자 union key coverage 및 일반 Bitset assignability를 별도로 확장하지 않았다.

GCC 14.2 / Clang 19.1.7 ASan/UBSan Linux 집중 CTest 각각 5/5. 독립 바이트 골든으로 세 종류 decode와 hash가 맞아도 invalid bit_bound인 입력의 거부를 확인했다. LSan 환경 차단. 마지막 전체 CTest와 별도 독립 설치 실행 92855bf. Windows/벤더/독립 리뷰 미실행. 푸시 없음.

다음은 Minimal AnnotationParameterValue 수신, SCC/Complete wire 및 TypeRef, PSM 계약이다. Stage 6 OPEN.

검증 로그 SHA256

84d4ce77009c308f3233152c0102a55e97e739386aaecd6145244615c708be00  ../evidence/local-enumerated-read-gcc.log
50a7b8aa3db06a962bf4f7ec32c6d4206b326cbc425a2c6bd21353310ec78eea  ../evidence/local-enumerated-read-clang.log
