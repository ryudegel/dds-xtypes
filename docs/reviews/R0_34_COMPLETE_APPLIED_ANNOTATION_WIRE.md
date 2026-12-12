# Stage 6 — Complete 적용 Annotation wire

원격 기준 `f04cd927b2a2304b1ce20f7629f8520d405edd11`, 로컬 합성 이력 부모 `8ce4133f5fdcdd800dbecb67ca7c70f9b9bfc6d6`, 동일 tree `8f23a640fe7480c2d957d2d786f6a35f76b9cc79`.

## 구현 경계
- OMG DDS-XTypes 1.3 §7.4.3.5 및 Annex B normative IDL (`https://www.omg.org/spec/DDS-XTypes/20190301/dds-xtypes_typeobject.idl`)의 CompleteTypeDetail, CompleteMemberDetail, CompleteElementDetail, CompleteAliasBody, CompleteDiscriminatorMember, AppliedBuiltinTypeAnnotations, AppliedBuiltinMemberAnnotations, AppliedAnnotation/Parameter에 따른 XCDR2 LE 적용 주석의 optional presence와 APPENDABLE DHEADER. 단일 dds-cdr Core를 사용한다.
- 기존 decoded DTO가 모델링하는 type/member/alias body/discriminator/collection element/array detail/enum literal/bitflag/bitfield에 공통 codec 적용. Custom CompleteHash, NameHash 및 AnnotationParameterValue; parameter hash의 strict order와 annotation hash의 nondecreasing order 검사, param_seq absent/present-empty 구분. Complete 1.3 AnnotationParameterValue에 없는 Int8/UInt8 태그는 거부한다. Root와 supplied ordinary dependency hash, canonical bytes 및 기존 TypeArena 의미 import를 연계한다. UTF-8 Strict writer/reader, frame/byte/work bounds 유지.
- 외부 optional ann_custom present-empty는 기존 DTO에 presence 표현이 없어 거부한다. annotation_typeid는 CompleteHash만 지원. Named sequence/map/array, SCC group/hash, future extensions, 불명확한 원본 선언 증거는 아직 미지원. Empty builtin wrapper는 wire에서 보존되지만 semantic sidecar는 적용 내용 없는 wrapper를 노출하지 않는다. Enum/Bitmask/Bitset/Annotation 원본 증거 정책 유지. Wire에 없는 lexical spelling을 생성하지 않는다.
- 공개 binding consumer의 root/member custom annotation 보존·Traditional/Modern generic roundtrip 확인. 기존 Traditional get_annotation은 lexical provenance 부재로 RETCODE_UNSUPPORTED, Modern typed annotations()는 custom projection 거부. 이 제한을 확인하기 위한 시험이며 표준 API 완성으로 간주하지 않는다.

## 시험
- GCC 14.2 Debug와 Clang 17 Debug ASan/UBSan/LSan incremental builds. `cmake --build <build> --target complete_xcdr2_test complete_binding_consumer`; `ctest --test-dir <build> -L type_object --output-on-failure`. 최종 각 6/6 PASS. Clang 중간 병렬 build 시간 제한으로 중단 후 각 대상 순차 build와 실제 최종 실행 성공. 초기 공개 API 시험에서 lexical 부재의 RETCODE_UNSUPPORTED 확인 후 테스트 계약 수정(lexical projection 개발 과제는 계속 open).
- 독립 fixture generator `R0_34_COMPLETE_APPLIED_ANNOTATION_GOLDEN.py` : builtin Alias 122 B, MD5 prefix b2b0d0bafa5125f6a2a1507fed3d; custom Struct 140 B, 65c4ec3265339637c4e05dfb95dc. C++ 바이트/해시 및 모든 prefix truncation, trailing, wrong hash, budget, missing/wrong dependency, duplicate parameter, malformed UTF-8, bounds, explicit empty parameter, unsupported tag, 각 모델링된 site roundtrip 검증. 기존 일반 Minimal 시험 포함 영향 범위 검증.
- 기존 relocatable install component를 재설치하고 변경 헤더 byte cmp, 독립 소비자 소스 갱신 후 GCC와 Clang 각각 1/1 PASS. 전체 CTest, Windows, 실제 vendor 및 최종 독립 리뷰 이번 소스에서는 미실행. 이전 전체 Linux 103/103 기록은 f491768 기준이다.
- 최종 CTest 로그 SHA256 GCC `8db4b82106dbcded86627c04506571ef5ded8b042250172eaaa50318aafe1c0f`, Clang `0b2fe32d0049cda1c05ec4cd57212f879d6002f621122e6041745f4b604eeba0`. 설치 소비자 GCC `66732c0ac59ded62bae3021f2fae39a6d879b29e3d5ae5c8093bb0814a0cf307`, Clang `42a5aec152e685852b2c4ffc92781f2bfa7d66fc5ba0b5b7fed3db17a982aeb2`.

다음 coherent batch: named collection wire-only 정책/원본 정보, Complete SCC group/hash 및 재귀·이름 검증, decoded Annotation의 표준 조회 계약(원본 lexical provenance와 canonical value를 구분), 전체 Traditional/Modern PSM 및 통합 시험. Stage 6 OPEN. main/stable/CDR 변경 금지 및 수동 Actions 금지.
