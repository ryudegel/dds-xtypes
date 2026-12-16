# RFA-008o — RFA-001~008 전체 제품 소스 재감사 (lexical scope complete; overall PARTIAL)

기준 source `e7e989af87bb73aeaa41eed3e97256034147c7ba` + 이번 6개 제품 파일 변경. DCR-477~478 PENDING. 008k~o 전 구간 진행 및 실제 소스 변경. 전체 함수 의미·적합성·최적화 종료는 아님. 009b HOLD.

## 1. 감사 증거

- RFA_008O_SOURCE_AUDIT.tsv: 159 제품(142 HPP/17 CPP) 전부 실제 원문, blob SHA 및 UTF-8 bytes 최종 tree 159/159 일치. 6개 변경 제품 재조회/행 갱신. 물리 줄, direct includes, 선정 12개 symbol lexical witnesses, 기존 owner/WP/계약 후보. AST·전체 함수·외부 caller 보증은 아니다.
- design 이외 비제품 C++ 134개(시험/소비자/도구)의 blob SHA 대조 및 IdlTypeParser, placement_name, retained_text, retained_verbatim_count, debit_descriptor_context, plan_annotation_member_insertion, require_boolean_octets, wire_leaf_assignment, topic_eligible, apply_topic_annotation 식별자 검색. design 계약/참고 64개 제외. 결과: tests/type_graph_draft_test.cpp 및 tests/type_parser_boundary_test.cpp의 IdlTypeParser, tests/type_usage_test.cpp의 topic_eligible/apply_topic_annotation; tests/type_builder_metadata_test.cpp의 retained_text는 별개 local variable. 나머지 검색 hit 없음. macro/외부 source는 미증명.
- 93 detail HPP/14 src CPP manifest 단일 owner, project direct include 336 edges, owner reachability 이탈 0, lexical cycle 0. 외부 dds/cdr 6종 및 libxml/parser.h는 별도 외부 dependency, compiler closure 미검증. static leaf 21개 내부 include 이탈 0, PSM 13개 직접 교차 include 0. wire leaf 20개에서 1개 이탈(아래 P0). 실제 compile/link/install/ABI 미실행.

## 2. 실제 소스 개선 (DCR-477)

- placement_name/retained_text/retained_verbatim_count를 BindingModel.cpp 익명 namespace로 이동, DynamicType::get_verbatim_text_count out-of-line 본문 보존. 기존 DynamicTypeMember와 retained_verbatim 사용 재사용.
- debit_descriptor_context는 DescriptorModel.cpp 전용으로 익명 namespace 이동. DescriptorContext의 AnnotationMemberInsertion include 제거(DescriptorModel/TypeBuilderCore 직접 include 유지), 필요한 표준 헤더 직접 include.
- IdlTypeParser.hpp는 TypeParser.hpp만 include(32→17줄 전체); 문법 CPP에 직접 grammar/std include. 직접 test 두 개의 include 및 grammar name usage 확인. 외부 detail helper/전이 include 호환 및 실제 compile 검증 OPEN. 공개 parse signature/grammar 및 exception/budget 의미 보존.

## 3. 작은 파일 및 대형 파일

100줄 미만 HPP 64개. CanonicalBoolean은 TypedBlock + static PrimitiveArray/Sequence/TypeSupport 공유; WireLeafAssignment는 MinimalTypeObject/WireAssignability/NativeConversion/TypeConsistency 공유 constexpr leaf; TopicPolicy는 ScopeArena/TypeGraphDraft/TypeUsage/DescriptorModel 및 type_usage_test; AnnotationMemberInsertion은 TypeBuilderCore/DescriptorModel 공유로 builder-only INTERFACE를 유지해야 함. 동일 모듈·계약과 실제 호출 근거로 독립 유지 타당. ByteView/ScalarValue/SourceUsage 경량 계약 및 5 기존 compatibility alias는 유지, 외부 caller 증명 필요. 나머지 소형 파일은 원문/직접 include 기록, 개별 의미/예외 판정 OPEN. 강제 삭제 금지.

800줄 초과 17개, 1500줄 초과 2개:

| 파일 | 줄 |
|---|---:|
| adapters/dds_cdr/CompleteXcdr2Wire.hpp | 981 |
| adapters/dds_cdr/DynamicCodec.cpp | 1471 |
| adapters/dds_cdr/DynamicCodec.hpp | 818 |
| adapters/dds_cdr/DynamicTypeSupport.cpp | 833 |
| adapters/dds_cdr/MinimalXcdr2Wire.hpp | 1049 |
| adapters/dds_cdr/OrdinaryTypeInformation.hpp | 855 |
| adapters/dds_cdr/TypeDiscoveryXcdr2.hpp | 1371 |
| include/dds/xtypes/detail/MinimalTypeObject.hpp | 1163 |
| include/dds/xtypes/detail/NativeData.hpp | 1462 |
| include/dds/xtypes/detail/TypeArena.hpp | 844 |
| include/dds/xtypes/detail/TypeGraphDraft.hpp | 1845 |
| include/dds/xtypes/detail/TypeObjectImport.hpp | 914 |
| src/BindingModel.cpp | 933 |
| src/DescriptorModel.cpp | 1089 |
| src/IdlTypeParser.cpp | 1474 |
| src/NativeData.cpp | 4537 |
| src/NativeDataAccess.cpp | 1146 |

NativeData core 4537줄: 이번 bound/loan/stage 이관 이후 private template/underlying mutation/rollback의 추가 안전 분리 근거 OPEN. TypeGraphDraft 1845줄: builder-only INTERFACE의 compiled owner 변경 및 isolated closure 증거 필요. DynamicCodec, TypeObject wire/Discovery, DescriptorModel/BindingModel/IDL의 추가 의미/비용/물리 배치 감사 필요. 줄 수로 강제 분리하지 않는다.

## 4. P0 — 기존 wire leaf 격리 결함 (DCR-478)

wire_leaf_headers allowlist에는 OrdinaryTypeInformation.hpp가 있지만 MinimalXcdr2.hpp는 없다. 실제 OrdinaryTypeInformation.hpp line 5는 MinimalXcdr2.hpp를 include하며 describe_closure_impl의 CompleteObjectImport::import 및 OrdinarySccPairEvidence/ClosedSccPairEvidence의 native projection 검증이 ArenaLimits/MinimalXcdr2::verify_*에 의존한다. MinimalXcdr2.hpp는 TypeObjectImport.hpp를 include한다. 따라서 staged wire-only include 경계에 비허용 직접 include 1개, native closure 연결이 존재한다. 이는 이번 변경 전 e7e989a 및 이전 008k 제품에서도 존재(해당 파일 변경 없음); 008 신규 결함 아님. 실제 compile failure는 미실행이라 단정하지 않는다.

FSR-001/003/007: wire-only evidence/advertisement/codec과 native semantic projection 검증의 책임 분리 필요. 기존 class/ABI 및 009a proof/원본 bytes/예산/atomic publication 유지, native-dependent 구현의 compiled owner 이관과 ArenaLimits 선언 경계 및 직접 caller 검토. MinimalXcdr2.hpp를 allowlist에 추가하거나 MinimalXcdr2Wire.hpp로 단순 치환하면 native isolation/semantic proof가 깨질 수 있으므로 금지. 009a 기능 무단 변경 없음; 후속 008o 잔여 구조 작업 최우선.

## 5. 종료 판정

008k 지침/원장, 008l helper 및 은닉, 008m DAT 분리, 008n common binding/descriptor/parser 배치, 008o 전체 제품 원문/lexical include 및 선정 caller 감사 수행. 전체 최적화는 PARTIAL: P0 wire leaf, 대형/소형의 함수 의미·책임·성능, 외부 caller, ABI/실제 link, full FRONT_SPI diagnostics/peak accounting/PSM composition OPEN. 기존 99+008j 이동 보존. configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 및 independent review OPEN. canonical/main/DynamicType/pinned dds-cdr/009a 기능 불변. 009b HOLD. 파일/줄 수는 성능이나 진척률 아님.
