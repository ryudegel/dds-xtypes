# Stage 6 — Complete ordinary anonymous collection wire

부모 `0a97e53683c1897a31d297235554c301b76cd7f7`, tree `18e115e6fc6b508e8222b88fb78daaa91bf058e5`. 부모 복구 패키지 37개 SHA256 및 전체 Git blob manifest 일치, dds-cdr f9363e7 Core 23/23 blob 일치. 원격 WIP `9977f25eedea26349c989bcf3f0498d6c41c9a58` / `cb2706dd840e004eda00cfc1d2471ca67a83ce49` 조회 일치.

## 표준 및 범위

- DDS-XTypes 1.3 §7.3.4.5–.6, §7.4.3.5, [Annex B normative IDL](https://www.omg.org/spec/DDS-XTypes/20190301/dds-xtypes_typeobject.idl), Collection 선언부(625–719행). CompleteCollectionHeader에는 bound와 optional detail, CompleteCollectionElement에는 flags/type과 두 optional annotation 필드가 있다. CompleteArrayHeader의 detail은 필수, CompleteArrayType 자체는 APPENDABLE(기존 MinimalArrayType은 FINAL). CompleteMapType은 key 다음 element. XCDR2 LE TypeObject 본문(캡슐화 헤더 없음) 및 MD5 앞 14바이트 규칙 유지. 1.4 변경은 채택하지 않는다.
- `CompleteXcdr2`에서 주석 없는 익명 Sequence/Map 및 빈 이름의 필수 detail을 가진 Array 송수신 추가. Sequence/Map의 present header detail(빈 이름 포함)과 Array의 이름 있는 detail은 현재 단일 TypeArena 표현에서 손실되므로 명시적으로 거부한다. collection type flags=0, element/key flags와 array 차원(1–32), 양의 차원 bound, 전체 byte/work 상한, canonical padding, 최상위/중첩 DHEADER를 검증. bound=0의 Sequence, 256의 Array dimension, key/value의 서로 다른 identifier와 flags를 golden에 포함.
- Complete wire의 Array framing은 Minimal과 다르므로 기존 Minimal codec을 변경하지 않고 같은 Core framing primitive만 재사용한다. Encode/decode는 기존 ordinary catalog의 모든 hash 검증 및 root 도달 TypeArena 의미 검증을 유지한다. Collection 자체와 collection hash에 의존하는 Struct 시험. SCC 대상과 present optional annotation, named collection 미지원. Plain-vs-hash TypeIdentifier 선택 생성 및 완전한 정규 이름 규칙은 별도 과제.
- Enum/Bitmask의 extensibility와 원래 선언 순서, Bitset의 상속/extent, Annotation의 선언 순서/default 존재 여부는 Annex B wire만으로 완전히 복구할 수 없다. 현재 importer의 명시적 provenance 요구를 보존한다. 후속 wire 검증과 의미 import를 분리/연계할 때 정보 추정이나 검증 생략을 허용하지 않는다.

## 검증

기존 CMake/Ninja `XTYPES_TEST_MODULES=type_object`, GCC 14.2 Debug 및 Clang 17 Debug ASan/UBSan/LSan (`-fsanitize=address,undefined -fno-omit-frame-pointer -g0`, `ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1`) 빌드 및 CTest 각각 5/5. 양쪽에서 변경된 Complete 시험 TU 재컴파일/링크. 기존 Minimal 회귀도 포함. 명령: `cmake --build ../build-gcc -j2`, `ctest --test-dir ../build-gcc --output-on-failure`, `cmake --build ../build-clang -j2`, sanitizer env로 `ctest --test-dir ../build-clang --output-on-failure`.

독립 Python fixture(복구 ZIP `collection-golden.py`):

| 타입 | bytes | MD5 prefix |
|---|---:|---|
| Sequence | 43 | 26473247cc66cbcf31b713c5abc7 |
| Array | 67 | c86bc0077411567e8991f07ae877 |
| Map | 55 | 1068ef555e4f64a6d966711ce6de |

C++ `fixture`에서 동일 바이트 및 hash, 왕복과 모든 prefix truncation(입력의 hash를 재계산), trailing bytes, 잘못된 hash, byte/work 상한 시험. 추가로 collection dependency 누락, Struct→Sequence→Alias hash closure, named/detail/annotation 부재 제한, flags/차원, optional presence와 padding 변조 거부를 시험. 로그와 adapter blob 목록은 복구 ZIP에 보관.

Stage 6 OPEN **70%**. 전체 CTest 및 설치 소비자 시험은 이번 소스에서 미실행. Windows/벤더/최종 독립 리뷰 미검증. 다음: Complete enum/bitmask/bitset/annotation wire 및 provenance 정책, present builtin/custom annotations, SCC group wire/hash와 실제 Complete 증거, TypeRef, Traditional/Modern API. 원격 push/Actions 없음, main/stable/CDR 변경 없음. Codex 잔여 한도 직접 확인 불가.

시험 증거 SHA256 (복구 ZIP):

```text
7509e9bd3ca146c6f480a28e060eafeb2e35830ae8252adf292910a2b982662d  collection-clang-build.log
aeedd6e4eeecb1a0b4cf8c77f0a06f4ff206c3f0f4450469f1c5140922b895a7  collection-clang-test.log
7509e9bd3ca146c6f480a28e060eafeb2e35830ae8252adf292910a2b982662d  collection-gcc-build.log
a77b3d401032bd26d68989a9606ab7a26b064b8d82bf2e1e4b518a6e3e84b135  collection-gcc-test.log
66ffc1be735f8b42ce6bab4b0090a9a1c492ff4b310e45e4509019e8da59ed0c  collection-golden.log
2f83c97d62a68fac6175b00508aca14ef7cbb8904b3a56191e864da964c24d54  collection-golden.py
16d1a1a4114770e36a80df87f9da0c44db2a23280936bcc90aea6823210c949b  collection-tested-adapter-blobs.txt

```
