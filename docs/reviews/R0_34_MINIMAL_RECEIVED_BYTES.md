# Stage 6 — 수신 Minimal TypeObject 본문 대조

로컬 부모 4d7f6bab372f76aa658617d4010b14840939e35f, 원격 WIP 9977f25eedea26349c989bcf3f0498d6c41c9a58. DDS-XTypes 1.3 §7.3.4.5와 Annex B의 ordinary TypeObject에 대해, 이미 해석한 레코드를 dds-cdr f9363e7 Core로 정규 XCDR2 LE 직렬화하고 실제 수신 본문 전체 및 14바이트 EquivalenceHash와 대조한다. 도달 가능한 ordinary 의존성 해시도 재계산하며 바이트 한계는 본문과 의존성에 함께 적용한다. DDS encapsulation 제거 및 TypeObject byte stream decode는 호출 측의 남은 계약이다.

GCC 14.2 및 Clang 19.1.7 ASan/UBSan 집중 CTest 각각 5/5. 정상 본문, 잘못된 식별자, 내용이 변조되고 주장 해시도 바뀐 본문, 잘림/추가 바이트, 바이트 한계 및 전이 의존성 변조를 검증했다. LSan 환경 차단. 마지막 전체 CTest 103/103 및 별도 Traditional/Modern 설치 근거는 실행 소스 24c7a9d의 R0_34_MINIMAL_LINUX_GATE.md 참조. GitHub push 없음.

다음은 수신 XCDR2 디코더, Complete wire와 witness-free TypeRef, SCC 이름/재귀 및 PSM 계약이다. Stage 6 OPEN. Windows/벤더/독립 리뷰 미실행.

검증 로그 SHA256

7824074267bf2800f5df6580348309cccba3ab6fbce87b1c730c8299863787c5  ../evidence/local-received-gcc.log
9354b716265d65fc96336de953f5f7e19138d6c7d1d8ca2bb4710e4d839e4248  ../evidence/local-received-clang.log

## 해당 소스 전체 검증

- 원격 WIP 9977f25eedea26349c989bcf3f0498d6c41c9a58, 실제 실행 로컬 92855bfb0fc82e969c904d6c38068a032be4c2e1, tree 1e0c85ac9e8271ae04e2829848ac41420e2e7a42. 푸시 없음.
- GCC 14.2 Debug 및 Clang 19.1.7 Debug ASan/UBSan 전체 CTest 각각 103/103 및 최종 Ninja no-op. 독립 설치 Traditional 1/1과 Modern 2/2가 양쪽에서 통과했고 헤더 46/56개를 대조했다. [근거](docs/reviews/R0_34_MINIMAL_RECEIVED_BYTES.md).
- Stage 6 OPEN, 70%. 다음은 수신 TypeIdentifier/TypeObject decoder, Complete wire/TypeRef, SCC 정규 순서/재귀 정책과 PSM 계약. LSan 환경 차단, Windows/벤더/독립 리뷰 미실행.

4dc0320a5ada2c1f74b046386f510d750d916f3d2715bb493f4ebb9f7db03566  evidence/local-full-gcc-92855bf.log
8932802ca075be37455f4cdcf55e0f4084622a74c907895b725a06c0d2626355  evidence/local-full-clang-92855bf.log
086b23d26d27dc6e74d4427d2a6a697324ab5392d00c10e4520deb320a13da07  evidence/local-install-gcc-92855bf.log
cc66f45c57929bacd6f4a623c277ba1fa2332ac5ec0c86846ddb2e03559c876c  evidence/local-install-clang-92855bf.log
