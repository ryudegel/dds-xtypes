# Stage 6 — MINIMAL 동등성과 일반 TypeObject XCDR2

원격 기준은 9977f25eedea26349c989bcf3f0498d6c41c9a58, 원격과 같은 source tree는 cb2706dd840e004eda00cfc1d2471ca67a83ce49다. GitHub 비공개 clone 인증이 없어 Library ZIP의 466개 파일과 커넥터에서 받은 13개 문서를 479개 Git index 항목 및 전체 tree로 확인했다. 로컬 기준 커밋 80e4ac3f66913e634e9dcb56ef9455bbaa947dbe는 해당 tree로 재구성했으며 원격 Git 이력의 일부가 아니다. 이전 SCC 복구 ZIP은 적용하지 않았다.

OMG formal/2020-02-04 SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae, §7.3.4.5–7 (인쇄 110–114쪽), §7.4.2 (XCDR2) 및 Annex B (261–288쪽). Fully-descriptive 식별자는 원시/문자열/재귀 plain collection의 디스크리미넌트, 경계, 플래그와 자식 식별자로 비교한다. 검증 전 hash 식별자는 Indeterminate다. 선택적 dds-cdr f9363e7a68124da5746da2ca1a2cc6383116c353 Core에서는 일반 Minimal Alias/Struct/Union/Sequence/Array/Map/Enum/Bitmask/Bitset TypeObject 본문을 XCDR2 LE로 쓴다. Annex B DHEADER, 플래그 폭, 필드 순서 및 4바이트 정렬을 반영한다. 봉투 없이 14바이트 MD5 prefix를 다시 계산한다. 입력의 도달 가능한 양쪽 일반 의존성 hash를 각각 검사하며 불일치 및 누락을 거부한다. 순서와 플래그는 기존 RequireAgreement 검증 정책을 사용한다. 입력은 decoded DTO이며 원본 IDL 또는 피어를 인증하지 않는다. 같은 TypeArena와 기존 MD5/Core를 사용한다. 별도 PSM API 또는 샘플 코덱을 도입하지 않았다.

Linux GCC 14.2 Debug 및 Clang 19.1.7 Debug ASan/UBSan에서 집중 CTest 각각 5/5. TypeObject 독립 헤더 컴파일 2개, 전체 모듈 의존성 검사 통과. 시험은 TypeObject import/Minimal 및 결합 복사와 wire를 포함한다. Annex B 필드 배치를 독립 Python struct로 계산한 9개 XCDR2 LE 골든과 Python hashlib MD5에 대조했다. 깊이/작업량, 바이트 한계, plain/ordinary 식별자, 잘못된 단일/전이 identity, 미지원 SCC/annotation도 확인했다. 초기 GCC의 시험 변수 shadow 경고 수정 후 증분 재실행했다. LSan 활성 시험 실행은 환경 ptrace 오류로 실패했고 그 뒤 ASan/UBSan 통과 재실행은 detect_leaks=0이었다. 기존 9977f25 독립 증거는 원래 범위의 기준 자료로 유지했다.

재현 시 XTYPES_BUILD_TESTS=ON, XTYPES_TEST_MODULES=type_object;dynamic_type와 검증된 dds-cdr 로컬 경로의 XTYPES_DDS_CDR_SOURCE_DIR을 설정한다. Debug -g0 및 기존 strict flags를 사용했다. Clang은 -fsanitize=address,undefined -fno-omit-frame-pointer를 추가했다. Ninja 대상은 xtypes_header_check_type_object, minimal_type_object_test, type_object_import_test, type_object_metadata_copy_test, minimal_xcdr2_test이며 ctest -L type_object를 실행했다. 검증 배치 전후 컴파일러와 전체 테스트 입력이 다른 오래된 scc-build 캐시는 재사용하지 않았다.

남은 범위는 SCC TypeObjectSeq와 정규 순서, Minimal AnnotationParameterValue, Complete wire, 수신 wire decoder, strong assignability 연결, 원본 없이 Complete TypeRef, PSM, 최종 전체 회귀/별도 설치/Windows/벤더/독립 리뷰다. §7.3.4.5와 Annex B 순서 또는 마스크가 서로 다른 영역은 기존 보수적 정책을 유지한다. 일반 bitset 호환성 및 enum 판별자 key coverage는 확정하지 않았다. 300분 계정 사용량 조회는 사용할 수 없었다. Stage 6 OPEN, 직전 보고 70%.

검증 로그 SHA256

- local-target-gcc.log 44a946bf1dc79c6fd043390dd7e2b94c458357a08b8ade16770cc46ed64ce20d
- local-target-clang.log 55c891626f1c78d7d10df5146d0690548c17834c090f3bc0ac9fa3007b57ee94
- dds-cdr-f9363e7-git-blobs.txt e0a1836f8c236cef10034f34a1859e112e452ab3a4f9e65bedb3000b8b9f7cbb
