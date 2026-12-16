# RFA-006h5 — 001~006 물리 배치 최종 재감사 (2026-12-16)

부모 `6b8f394872384ac93261b793636e343f9bf082b8`, DCR-437 PENDING. PARTIAL / SOURCE_IMPLEMENTED_TESTS_NOT_RUN. 006h1~5 요청된 source optimization 배치 범위 종료, 007 미착수.

## 이번 추가 실제 이관

GraphWriter 15, GraphReader 17, DynamicEncoder 6, DynamicDecoder 4 = 42개 비템플릿 정의를 DynamicCodec.hpp에서 기존 DynamicCodec.cpp로 이관. Core callback signature, exact/prefix, primitive/flat/graph branch, staging/owner/rollback, budget, wire 동작 본문은 byte-identical. private member Context qualification 보존; bind_sample 기본 인자는 header 선언에만 유지. 작은 inline helpers, constructors, typed block leaf와 primitive/static template는 유지. 이관 원장 RFA_006H5_MOVES.tsv. 원문과 staged blob 본문 재대조 42/42 동일. 006h3 10/10 및 006h4 builtin 1/1도 독립 재조회 비교 완료; h2 12/12 원격 확인 기록 유지. h2~h5 총 65개 정의 이관. 실제 compile/link/ABI/inlining 및 비용은 미검증. 기존 테스트와 설치 dynamic key fixture 유지(미실행). 신규 product 파일/target 없음.

## 전체 결과

| 구간 | 실제 source 배치 |
|---|---|
| 001~003 | 163→143, 20 전용 저장/레이아웃/binding/hash 파일의 역사 제거 |
| 004~006g | 143→153, CPP 10개 추가, 기존 header 수 142 |
| 006h1 | 153→152, NativeConversionPlan.cpp 삭제, 3개 plan 정의 + 기존 2개 실행 정의 본문 보존 |
| 006h2 | 12 definitions into DynamicCodec.cpp |
| 006h3 | 10 conversion definitions into DynamicTypeSupport.cpp |
| 006h4 | 1 builtin definition into DynamicTypeSupport.cpp, registry old-output release outside mutex |
| 006h5 | 42 graph/encode/decode definitions into DynamicCodec.cpp |

최종 152(142 HPP/10 CPP), 001 대비 순감 11, 006g 대비 순감 1. 8개 대상 header (DynamicCodec, CanonicalKeyProjection, Scalar/Collection/Text/Structure conversion, BuiltinExecutionTypeSupport, TypeRegistry) 합계 172630→109481 bytes(-63149, 약 36.58%). DynamicCodec.hpp 단독 94760→48211; DynamicCodec.cpp 23076→84740; DynamicTypeSupport.cpp 35815→46226. 이동으로 CPP 크기가 증가하므로 전체 코드량 감소 또는 실행 성능 증가로 해석하지 않는다.

## 파일별/manifest 확인

RFA_006H5_FINAL_FILE_AUDIT.tsv 173행: current 152 + deleted 21(기존 20 + h1 1); 006h 시작 SHA/bytes와 최종 staged SHA/bytes, evidence tier, disposition 기록. detail manifest 93 HPP exact tree match, src manifest 7 CPP exact tree match, wire install manifest 31 root HPP exact tree match, static leaf 12 wire + 9 detail 전체 원문 direct project include lexical closure 확인(누락 0), staged/installed wire allowlist 일치. Core의 external header closure 자체 및 실제 compiler 전처리/링크는 미검증. 기존 14개 build config source audit(006h1) 재사용. 전체 152개 파일 원문/함수/AST 전수 감사라고 주장하지 않는다.

## 유지 근거와 후속

- 5개 installed alias/compat header, 4개 typed conversion header, builtin 선언 header: 기존 설치 및 외부 caller 계약, 템플릿의 독립 include와 compatibility 유지. 해당 경로 제거의 이점/안전성 확인 전 강제 삭제하지 않는다.
- NativeData/ValueLayout/TypedBlock/FixedScalarStorage/allocator 및 NativeSchema: 별개 책임·owner/loan/stage 경계. Registry는 no-CDR discovery interface 유지. 전체 DAT header pimpl 및 Registry dedicated runtime/ABI는 후속 증거 필요. Giant header/CPP 또는 추가 실행 엔진을 만들지 않는다.
- IR의 DAT-free semantic schema/GEN/key/size proof, registry closure/endpoint lease, static metadata, PSM promotion 및 005h/006g backlog는 기능 이행 및 WP10/12/010~012 게이트에서 처리. 다른 WP의 헤더는 owner review 예정.
- 006h1~5의 계획된 물리 배치 소스 작업 범위 종료이며 더 이상 개선 여지가 없다거나 최적 파일 개수 확정, 전체 표준 적합성/독립 승인으로 오인하지 않는다. 실제 compile/link/install/ABI/AST/외부 caller/benchmark 미검증, 성능 검증 및 archive extraction 영향 OPEN. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. DCR-433~437 PENDING. 사용자 다음 지시 전 RFA-007a 시작하지 않는다. 다음 DCR-438 후보.
