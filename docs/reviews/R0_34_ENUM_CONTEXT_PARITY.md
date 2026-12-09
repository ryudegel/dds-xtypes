# R0.34 Stage 6 — Enum/Bitmask 문맥 일관성 및 @value 비교

## 2026-12-09 검증 체크포인트
- 기준 WIP HEAD `3004abfb42ac91e1d9dc883a9b9c42625eb6896c`, 원격 Git tree `0f28477e13ab1fdcce6296124cc7bb110ea6b6b2`. Owner ZIP 전체를 synthetic local commit으로 복원하여 tree SHA가 정확히 일치함을 확인했다. 직전 전체 소스 매니페스트 150/150 및 시험 범위 71/71 일치. 이전 build cache는 존재하지 않아 GCC/Clang 별도 CMake/Ninja 디렉터리를 처음 구성하고 이후 성공한 객체를 재사용했다. 사용자 제공 XTypes 1.3 PDF 및 PSM2012 아카이브 2개의 SHA256은 직전 리뷰 기록과 일치했다.
- `DescriptorComparison.hpp`: EnumLiteral 문맥에서 반영된 표준 `@value`의 독립 AnnotationDescriptor 비교 지원. 동일 lexical map과 문맥 projection 표식, 정확한 단일 `value` Int32 필드/ID 0/기본값 없음/metadata 없음 확인 후 긍정 판정한다. 일반 ANY 타입, 동일 이름의 임의 사용자 annotation 및 불명확한 provenance를 긍정 판정하지 않는다. 기존 `@default`/`@min`/`@max`/`@range`의 일반 문맥 비교는 그대로 Unsupported. 동일 lexical map이 아닌 경우는 기존대로 NotEqual.
- `DescriptorContext.hpp`, `DescriptorConstruction.hpp`: Enum/Bitmask 삽입 계획을 동일 `plan_enumerated_insertion`으로 처리한다. 순서 기반 implicit 값/position, 기존 값/이름 중복, holder 범위 및 bit_bound, 잘못된 enum owner, 선언 순서 및 예산을 검사한다. 실제 삽입은 기존 transactional graph를 사용하며, 기존 frozen snapshot이나 sidecar를 변경하지 않는다. 기존 명시값 유지 및 처음 Enum 삽입 시 prospective frozen self-reference 확인 정책은 유지한다. 로컬 검사와 문맥 검사 및 실제 graph validation의 예산은 각각 제한되며, 하나의 전체 누적 비용 상한으로 주장하지 않는다.
- 표준 근거: XTypes 1.3 Table 4/5 (pp33–34), §7.3.1.2.1.5/.6 (pp79–80), §7.5.2.3.2 (p185), Table 53 및 §7.5.2.7.3/.6/.7/.10 (pp191–194), §7.5.2.9.4. Table 4는 빈 frozen enum을 허용하지 않으며 §7.5.2.7.10은 non-nil member type을 요구한다. 따라서 nil type을 표준 add_member의 합법적인 bootstrap으로 승인하지 않았다. 기존 prospective reference 및 native explicit insertion 이외의 bootstrap은 미해결이다. Table 7의 implicit collection name에는 표준화된 문자열 생성 방식이 없으므로 이 변경에서 임의의 이름을 도입하지 않았다.
- 실제 GCC 14.2 Release와 Clang 17 Debug ASan/UBSan/LSan: 각 영향 범위 CTest 14/14 (11 dynamic_type 실행 시험, 모듈 의존성 검사, public 소비자 2개); 독립 dynamic_type 헤더 16개 및 public 헤더 9개 compile 통과; 설치된 public package만 사용하는 별도 CMake 소비자 2/2 각 통과. 설치 헤더 54개씩 원본 byte equality 확인. 45/45 영향 대상 추가 build task 및 최종 강화 enum test 2/2 rebuild task 각 완료. 초기 compile에서 TypeRef rvalue spec accessor가 삭제된 규칙을 위반하여 실패, owning lvalue를 사용하도록 수정 후 통과. 최종 선택 target Ninja no-op. Sanitizer 진단 없음. 기존 전체 repository 85/85 baseline bd6db70는 재실행하지 않았다. Stage 6 전체 회귀시험, Windows/MSVC, vendor 및 독립 리뷰 미수행.
- 수정 소스/시험 5개 정확한 blob 매니페스트: `R0_34_ENUM_CONTEXT_PARITY_SOURCE_GIT_BLOBS.txt` (150 entries, blob `d6d72c950d5edd287c0cf0241fe99f9a293b5396`). 전체 입력의 identity 검증이며 전부 컴파일했다는 뜻은 아니다. no main/stable/dds-cdr/Actions/paid resources/Windows packaging/DynamicData changes.

## 기존 4개 목표 상태 (모두 OPEN)
1. Enum/Bitmask equality: @value 문맥 비교 및 삽입 검사 개선. 일반 ANY reflection, 다른 source-only annotations/provenance 및 확인 불가능한 native source facts 잔여.
2. TypeDescriptor/MemberDescriptor consistency: frozen enum/bitmask 문맥의 실제 삽입과 검사 공통화. implicit collection name, no-reference first enum discrepancy, 기타 contextual/Annex C property constraints 잔여.
3. Traditional C++: Annex C 정확한 public PSM과 ownership/return-code/header/export/installed consumer 검증 잔여. 이번 신규 공개 API 없음.
4. Modern C++: 기존 9개 public preview 헤더 및 설치 소비자 회귀 확인. exact PSM, remaining operations/types 및 cross-binding full stage gate 잔여.

다음: 먼저 남은 일반 ANY 및 provenance/descriptor consistency (특히 이름 및 enum bootstrap 명세 불일치의 명시적 해결)와 Annex C Traditional public mapping을 실제 구현한다. Modern 잔여 public mapping 및 전체 통합시험까지 완료 후 major functional module 독립 리뷰를 진행한다. Stage 6 완료 전 DynamicData로 진행하지 않는다.

## 재현
```sh
cmake -S . -B build-gcc -G Ninja -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=dynamic_type -DXTYPES_ENABLE_PSM2012_PREVIEW=ON -DCMAKE_BUILD_TYPE=Release
cmake -S . -B build-clang -G Ninja -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=dynamic_type -DXTYPES_ENABLE_PSM2012_PREVIEW=ON -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Debug '-DCMAKE_CXX_FLAGS=-g0 -fsanitize=address,undefined -fno-omit-frame-pointer'
targets='binding_facade_test descriptor_construction_test enumerated_binding_test annotation_type_ref_test psm2012_union_annotation_test binding_mapping_test descriptor_comparison_test factory_lifecycle_test descriptor_context_test builtin_occurrence_test psm2012_reference_test psm2012_public_consumer psm2012_public_aggregate_consumer xtypes_header_check_dynamic_type xtypes_header_check_psm2012_preview'
pattern='^(binding_facade_test|descriptor_construction_test|enumerated_binding_test|annotation_type_ref_test|psm2012_union_annotation_test|binding_mapping_test|descriptor_comparison_test|factory_lifecycle_test|descriptor_context_test|builtin_occurrence_test|psm2012_reference_test|psm2012_public_consumer|psm2012_public_aggregate_consumer|module_dynamic_type_dependencies)$'
cmake --build build-gcc --target $targets -j2
cmake --build build-clang --target $targets -j1
ctest --test-dir build-gcc -R "$pattern" --output-on-failure
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build-clang -R "$pattern" --output-on-failure
cmake --install build-gcc --prefix "$PWD/install-gcc" --component psm2012_preview
cmake -S public_api_tests -B consumer-gcc -G Ninja -DCMAKE_PREFIX_PATH="$PWD/install-gcc" -DCMAKE_BUILD_TYPE=Release
cmake --build consumer-gcc -j1
ctest --test-dir consumer-gcc --output-on-failure
cmake --install build-clang --prefix "$PWD/install-clang" --component psm2012_preview
cmake -S public_api_tests -B consumer-clang -G Ninja -DCMAKE_PREFIX_PATH="$PWD/install-clang" -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=clang++ '-DCMAKE_CXX_FLAGS=-g0 -fsanitize=address,undefined -fno-omit-frame-pointer'
cmake --build consumer-clang -j1
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir consumer-clang --output-on-failure
```

실제 최종 로그 SHA256:
- GCC impact build `ece037edad34ed679b56d11c4920f9b01d928088c8639f5ec391b68915574674`
- GCC impact CTest `f12e2d73ff0c332a7be354b19d7b6c9440f31065a4c0e4b01f7e891935d058d7`
- Clang impact build `4a70c164d3a0f29de41c4514b3b47deb9ea084738cc138d362ca699e0de62ba4`
- Clang impact CTest `375ba48acbf7fae48f1709b151dd21126c93a23f5fff1f84a74623020aa81e19`
- GCC/Clang final enum build `271f562bf0facd068c80a20aaaff2763a1b2e1be4d314a1bad3d20c03c8fe03f`
- GCC/Clang installed consumer build `8c688ab9ddd115117a7e4c9baffa0dcbdf3136567bd027e688df0a833cae4937`
- GCC installed CTest `78ccc669cc9627f98dd140b0944d995dbaae649eaf2841bdb9219afd4badd49f`
- Clang installed CTest `125f1420fec6bfd4ecb822284765d7991bc4f14b5b858b5c33bfbcf65af98d81`
