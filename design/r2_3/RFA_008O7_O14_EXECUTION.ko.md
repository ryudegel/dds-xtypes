# RFA-008o7~o14 실행 기록 (PARTIAL)

기준 부모 `5e02373d6f4a9dfda0507516ff7eff791a965c1f`. 변경 제품 16개 및 fixture 2개. DCR-487~492.

|단계|실제 변경|설계 결정|잔여|
|---|---|---|---|
|008o7|8 immutable TypeSpec borrows; reuse map erase record|TypeRef::spec_at lvalue-only; existing lookup, ownership, budget and stage semantics retained|all mutation/loan/rollback paths and measured costs|
|008o8|Draft snapshot identity, legacy-only parameter vector and hinted NodeId insertion|reuse owning arena/metadata; canonical dependency order and charges preserved|remaining edit/epoch/metadata and arena paths|
|008o9|Reuse bound revision across aggregate sizing and encoding|avoid second bind; preserve Core and preflight|all codec/key/bounds paths and actual roundtrip|
|008o10|Minimal validator state iterator reuse|lower_bound/emplace_hint; std::map insertion keeps iterator valid; Active/Done unchanged|Complete/import/discovery/assignability semantic review|
|008o11|Bounded ParseFailure URI and IDL token/XML declaration context|first call-local witness copied before include unwind; unknown position=0; no allocation for witness|owning diagnostics list/caps; exact peak/work/depth; backend vtable ABI|
|008o12|Explicit parser injection preview URI/document paths in both PSMs|existing standard-form APIs retained; no legacy global fallback; common move selection and Modern logical result-vector debit|full standard PSM; end-to-end projection/import accounting and ABI|

- 새 제품 파일, 라이브러리, 모델 없음. 실제 실행 성능/메모리 측정 없음. 기존 map 이진 검색/직접 복사/stage publication 유지.
- ParseFailure URI 256-byte 고정 buffer, 255-byte 문자열 + NUL. IDL 현재 token, XML declaration context, unknown 위치 0. 실패 source가 살아 있을 때 첫 witness 복사. 정확한 오류 위치 전체 보장 아님. TypeParserBackend default virtual parse_with_failure 추가: 기존 source override 호환 의도, **vtable ABI 변경**, binary backend 혼용 금지 및 독립 검증 필요. Canonical ModelDocument.diagnostics, diagnostic count/byte caps, exact peak/work/depth 미완. libxml2 global hooks 미도입; AccountedPeakRequired 기존 Unsupported 유지.
- 추가 4개 PSM API는 SMART DDS preview 확장, OMG 표준 API로 주장하지 않음. 기존 legacy/static signature 유지. 명시 parser 경로는 global slot 미접근. Modern result-vector logical debit만 추가; 개별 projection과 Traditional builder import 별도 한도는 전체 작업 budget 보장 아님.
- 008o13~o14는 원장 갱신 및 canonical 보존 감사 후 별도 기록. 전체 함수 의미/외부 호출자/ABI/성능 증명 미완. configure/build/compile/link/install/test/CI/benchmark 미실행, fixture 작성만. WP13/WP14 G1~G7 OPEN, 독립 리뷰 PENDING, 008 PARTIAL, 009b HOLD. canonical/main/DynamicType/pinned Core 및 009a 기능 변경 없음. 실제 사용량 조회 불가.

## 008o13~o14 감사 결과

제품 163개(141 HPP/22 CPP), SHA/byte 원장 163/163, 변경 제품 16개 원문 재조회, manifest owner 109, lexical project include 348개, cycle/module reachability/static leaf(21)/wire leaf(20)/Traditional↔Modern 직접 교차 위반 0, canonical 42 blob 동일.

- 변경 16개 제품은 원문 재조회하여 byte와 SHA 및 lexical include/class witness 갱신, 나머지 147개는 기존 고정 원장의 동일 blob/byte 확인. 모든 소스 원문/함수 전체 의미 재검증으로 주장하지 않음.
- design/r2_3/RFA_008O13_SOURCE_CLOSURE.tsv : 직접·전이 제품 include, 소유권, 역방향 includer, leaf 경계. lexical 검사로 실제 preprocessing/compile/link 또는 외부 호출자 증명 아님.
- design/r2_3/RFA_008O14_CONTRACT_AUDIT.tsv : canonical 42개 blob을 008o7 시작 부모와 비교. 기존 원장 historical candidate mapping만 기록. 매핑 없는 행은 미확정이며 누락 기능 판정 아님. 계약별 완전한 메서드 의미 검증 잔여.
- DCR-493~494 등록. 008 PARTIAL, 009b HOLD, WP13/14 G1~G7 OPEN; 독립 리뷰 PENDING. 기존 빌드/시험 금지 준수.
