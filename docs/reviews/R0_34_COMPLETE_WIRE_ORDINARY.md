# Stage 6 — Complete TypeIdentifier / ordinary alias·struct·union XCDR2

부모 `29faeb92d6175fb41bb4a6a9225d5e412d37dcce`, tree `0958a2a65eca1ddc7fff466063cd853c3e1354b2`. 복구 ZIP SHA256 29개 및 부모 Git blob 목록 일치. 원격 WIP `9977f25eedea26349c989bcf3f0498d6c41c9a58`, tree `cb2706dd840e004eda00cfc1d2471ca67a83ce49` 재조회 일치. dds-cdr f9363e7 Core 입력 23/23 blob 일치.

## 표준과 구현
- [DDS-XTypes 1.3](https://www.omg.org/spec/DDS-XTypes/1.3/PDF) §7.3.4.2–.6 (인쇄 p108–113), §7.4.3.5.2–.3 (p142–143), [Annex B normative IDL](https://www.omg.org/spec/DDS-XTypes/20190301/dds-xtypes_typeobject.idl) TypeIdentifier, TypeObject, CompleteTypeDetail, CompleteMemberDetail, CompleteAliasType, CompleteStructType, CompleteUnionType. XCDR2 LE, encapsulation 없는 TypeObject 본문, 최상위 DHEADER 및 Annex B 각 APPENDABLE frame, optional 부재 boolean 0, 이름 문자열과 멤버 선언 순서, union label 값 순서. 1.4 beta 변경 미채택. 기존 Int8/UInt8 및 SCC index 정책 유지.
- `CompleteXcdr2.hpp`: 내부 preview adapter. primitive, canonical string, plain sequence/array/map SMALL/LARGE, EK_COMPLETE direct hash 및 resolved SCC member TypeIdentifier 송수신. Complete와 Minimal domain은 구분. SCC identifier만 다루며 그 SCC 내용/해시를 검증하는 것은 아니다. index 0 및 singleton은 기존 정책상 미지원. identifier만으로 참조 대상 identity는 확정하지 않는다.
- ordinary alias/struct/union의 주석 부재 부분집합에 대해 encode/decode, canonical byte 대조 및 EquivalenceHash 확인. 원본의 present optional(빈 annotation sequence 포함)이나 지원되지 않는 객체 종류는 무시하지 않고 거부한다. Complete member index 순서 보존, union label 정렬 확인. Complete decoded dependency catalog의 모든 항목은 지원 wire shape와 hash 검사(누적 byte/work 상한); root 도달 그래프의 의미는 기존 `CompleteObjectImport`/TypeArena 검증을 사용한다. 미도달 항목의 의미 import는 이 계약 밖이다. 수신/검증 실패는 결과나 catalog 상태를 변경하지 않는다.
- 기존 `MinimalXcdr2`의 private identifier/framing 경로를 friend adapter에서 재사용. Minimal 공개 계약은 변경하지 않는다. 공통 helper의 domain 전달과 오류 문구만 확장한다. Core 엔진 및 semantic model 추가/변경 없음. 별도 TypeRef 공개 API/설치 API 미추가.
- Complete collection TypeObject/enum/bitmask/bitset/annotation 및 builtin/custom annotation present 옵션, 선언 provenance witness, SCC group wire/hash 및 Minimal 연계는 다음 단계. 원본 정보 복원 불가능한 경우 provenance 추정 금지. 작업 단계별 상한은 exact RSS 상한이 아니며 성능 미측정.

## 실제 집중 시험
- GCC 14.2 Debug 및 Clang 17 Debug `-fsanitize=address,undefined -fno-omit-frame-pointer -g0` 각각 CTest 5/5. `ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1`. CMake `XTYPES_TEST_MODULES=type_object`, pinned local Core. 최초 GCC shadow 경고 오류 수정, 이후 최종 GCC/Clang 모두 strict build/CTest 통과.
- 독립 Python fixture(복구 ZIP `complete-golden.py`) 및 C++ golden: Alias 37B `da50296609906a172b59297a27bf`, Struct 97B `69416584cfc462075a6408f91b49`, Union 80B `7bb95ee07b460bd7f39dcd36d4d1`. Struct는 ID 9, 2 순서 유지 및 ordinary alias dependency. 모든 prefix truncation에서 입력 자체 hash를 재계산한 뒤 실패 확인, 추가 바이트, 비정규 패딩, malformed UTF-8, 잘못된 hash, missing/forged dependency, 주석 부재 제한, 잘못된 label 순서, domain/index/shape/width/byte/work/depth 제한 확인. 영향 범위 Minimal regression 포함(재개발 아님).
- 명령: `cmake --build ../build-gcc -j2`; `ctest --test-dir ../build-gcc --output-on-failure`; `cmake --build ../build-clang -j2`; 위 sanitizer env로 `ctest --test-dir ../build-clang --output-on-failure`. 기존 빌드 캐시 재사용. 복구 ZIP에 로그/fixture 및 정확한 시험 adapter Git blob 목록 보관.

Stage 6 OPEN **70%**. 이전 f491768의 전체 103/103 및 설치 소비자 시험은 이번 변경에 대해 재실행하지 않았다. Windows/벤더/최종 독립 리뷰 미검증. 원격 push/Actions 없음, main/stable/CDR 변경 없음. 다음: Complete collection 및 enumerated/bit/annotation wire, optional annotation encoding/decoding과 hash, 실제 Complete SCC 증거, TypeRef 및 Traditional/Modern API. Codex 잔여 한도 직접 확인 불가.

시험 증거 SHA256 (복구 ZIP의 complete- 접두 로그)

```text
f248c3691d8938e61ba1369bc25b8f176d0575f3bdcc045059f69291f94c24fa  complete-gcc-build.log
4089f0b668ef3eae8251160d3ddc7bce835d8f081681025b3fdbed30d273c355  complete-gcc-build-final.log
575ef2c4b08fe121f17b69198e5ecf0385bd842648051ff24c3b9adcbf977d2a  complete-gcc-test.log
4089f0b668ef3eae8251160d3ddc7bce835d8f081681025b3fdbed30d273c355  complete-clang-build.log
7d5f8e53820fe1cb3a41b94025cc019c6c3c36ea845435c2e1d13d80094c5d98  complete-clang-test.log
cb1a26bf50c55f0b80fbdc6e5deb3d53318d7fe2b701a9790b46482ada2f656f  complete-golden.py
10d3331583396d0d5b11441bef73891794e8bf8314cd6b8c8196074d15adc58d  complete-golden.log
```
