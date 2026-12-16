# RFA-006h2 — DAT / Serialization / KEY 물리 구현 배치 재감사 (2026-12-16)

부모 `d1db980cbdd6a3cb7dbd1adde1fde6959bd587c1`, DCR-434 PENDING. PARTIAL / SOURCE_IMPLEMENTED_TESTS_NOT_RUN. **RFA-007 HOLD**.

## 실제 변경
- GraphSizer::measure/member/scalar/parameter/optional/aggregate/node의 7개 비템플릿 정의를 DynamicCodec.hpp에서 기존 DynamicCodec.cpp로 이동. 기존 GraphMaximum/plan 구현과 같은 wire archive owner. 생성자 및 작은 v1/result/length_ok는 header 유지. Core calculator, sample access, depth, budget, output, profile/representation 분기 본문은 변경 없음.
- CanonicalKeyProjection의 lower(ValueLayout), lower(SerializationIR), append_structure와 BoundKeyHash::calculate, private visit template 5개 정의를 같은 CPP로 이동. visit은 calculate에서만 사용하는 private helper이며 CPP 내 calculate 정의 전에 배치. public Entry/State 표현과 작은 accessor/bind, layout identity, key ordering, declared maximum/hash threshold, budget 및 Core algorithm 유지. Header 이름 및 public signature 유지. 12개 정의의 본문 byte 동일성은 RFA_006H2_MOVES.tsv에 기록; qualification/static 제거 등 정의 문법만 변경.
- DynamicCodec.hpp 94760→87206 bytes, CanonicalKeyProjection.hpp 12851→3474 bytes, 합계 107611→90680(-16931, 약 15.73%); DynamicCodec.cpp 23076→41766. 실제 compile time, inlining, symbol export, binary size, runtime latency 및 archive extraction 영향 미검증. 신규 product file, archive, codec 없음. 제품 152(142 HPP/10 CPP) 유지.
- installed_product_consumer에 canonical key direct lower/bind/calculate 및 native graph plan/encoder size/encode fixture 추가. 기존 fixed_scalar_key_hash_test/native_dynamic_codec fixtures 유지. 시험 미실행. 기존 CMake target xtypes_wire_core 및 DAT dependency 경로 유지.

## 추가 배치 판정
| 대상 | 근거 및 판정 |
|---|---|
| NativeData.hpp / TypedBlock / ValueLayout / FixedScalarStorage / allocator | 기존 004-7 책임 감사와 현재 NativeData 24개 template marker, private storage, LoanLease/StagedWrite/ConstBoundAccess closure 대조. template 및 friend/access/owner 경계를 강제로 합치지 않음. 나머지 비템플릿 함수별 배치 및 전체 caller는 OPEN. |
| DynamicCodec.hpp / DynamicTypeSupport.hpp | GraphSizer 이번 이관. GraphWriter/Reader/Encoder/Decoder의 복합 body와 hot-path callback/inlining 비용, SUP 전이 include closure는 추가 검토. 모든 비템플릿 정의 이동 완료 주장은 하지 않음. |
| CanonicalKeyProjection / FixedScalarKeyLayout / FixedScalarKeyWriter / KeyHash | dynamic graph key lowering/exec, static semantic view/typed writer 및 common digest는 별도 책임. static DAT 비의존 경계를 깨는 병합 금지. full schema-only key/size proof 미완료. |
| 4 primitive XCDR2 alias headers | 설치 및 staged allowlist/installed consumer가 요구. 현재 host PrimitiveCodecGenerator::emit은 PrimitiveArrayXcdr2/PrimitiveSequenceXcdr2 template 직접 생성, alias 미사용. 이전 외부 생성물 및 호출자 전수 확인 불가; 삭제 보류. |
| SerializationIR.hpp | ValueLayout/WireSchema snapshot variant 및 private template lower_snapshot 확인. 현행 host generator가 IR을 사용; source placement 변경 시 host-only 링크 경계 확인 필요. 005h의 DAT-free semantic IR/full schema binding backlog 유지. |
| DynamicExecutionTypeSupport.hpp | 기존 설치 호환 및 내부 conversion 호출자. 006h3에서 canonical include로 이관 후보, 외부 호환 보존 우선. |

## 후속 및 게이트
이번 selected source/manifest audit는 006h1의 173개 ledger를 보완하며 전체 152개 source, AST, 외부 소비자 전수 검토 완료가 아니다. 다음 006h3 conversion typed/non-template 책임 및 파일 배치, 006h4 registry/builtin/packaging, 006h5 전체 재감사 및 007 진입 판정. 남은 DYN/DAT 이관은 실제 근거에 따라 추가 배치 가능. 실제 configure/build/compile/link/test/install/CI/benchmark 금지 유지 [skip ci]. WP13/WP14/G1~G7 OPEN, 독립 리뷰 PENDING. canonical/main/DynamicType/pinned Core 불변. 계정 사용량 직접 조회 불가, 1배치 종료.
