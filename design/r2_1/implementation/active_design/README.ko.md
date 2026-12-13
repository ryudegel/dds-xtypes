# R2.1 active design source index — I01

기준 `e5e104ca2c52579f7c6d36299cafc50c7a23751e`. 이전 47개 source audit 반복 없이 9개 장부 + 기존 carry-forward + DTO 이동 장부를 exact path/blob/symbol 기준으로 병합. 139 inventory paths (117 runtime/optional, historical host 1, historical draft 21). 직접 감사 47 paths, 1640 symbol records; prior-only 70 paths, 207 class records. 382 prior rows 전수 추적: 120 current/moved links, 207 prior-only, 55 historical-only. 기존 source는 수정하지 않음.

## 현행 인덱스
- [manifest](SOURCE_INDEX_MANIFEST.json) — 입력 blob 및 row counts.
- [historical reconciliation](HISTORICAL_RECONCILIATION.tsv) — 382 prior rows, DTO 이동 및 nested identifier 이동 보존.
- [evidence gaps](SOURCE_EVIDENCE_GAPS.tsv) — 70 unchanged-blob prior-only source paths; method/field 재계수 미확정. 과거 파일 전체 재감사 요구가 아니라 current contract에 필요한 부분만 별도 검토.
- 11 management groups 아래 table. 하나의 record가 여러 그룹에 걸치면 동일 path/blob/symbol로 참조되므로 그룹 합계는 unique total이 아니다. Candidate responsibility 분류를 physical owner/target으로 확정하지 않는다.

| 관리 모듈 | 참조 행 | 소스 인덱스 |
|---|---:|---|
| Common | 1 | [Common.tsv](source/Common.tsv) |
| TypeModel | 498 | [TypeModel.tsv](source/TypeModel.tsv) |
| TypeBuilder | 370 | [TypeBuilder.tsv](source/TypeBuilder.tsv) |
| DynamicData | 502 | [DynamicData.tsv](source/DynamicData.tsv) |
| TypeObject | 602 | [TypeObject.tsv](source/TypeObject.tsv) |
| TypeCompatibility | 112 | [TypeCompatibility.tsv](source/TypeCompatibility.tsv) |
| Serialization | 68 | [Serialization.tsv](source/Serialization.tsv) |
| TypeParser | 12 | [TypeParser.tsv](source/TypeParser.tsv) |
| LanguageBinding | 77 | [LanguageBinding.tsv](source/LanguageBinding.tsv) |
| TypeDiscovery | 0 | [TypeDiscovery.tsv](source/TypeDiscovery.tsv) |
| TypeSupport | 0 | [TypeSupport.tsv](source/TypeSupport.tsv) |

Unique source-ledger records 1847 = 1640 direct + 207 prior-only. class/struct records 371 (manual classifications, not AST count; local structs separately). Cross-group 395 rows. Field/method/alias/enum records are not classes. No duplicate path+qualified symbol in direct or prior-only merged view; historical archives retained. Every direct and historical carry path/blob checked against SOURCE_INVENTORY, all moved target links checked against direct audit. Evidence is record-level and not proof that the manual description is exhaustive or accurate for all overloads.

## 다음
I02 current CONTRACTS manifest and design header/index/diagram regeneration for 41 active logical responsibilities incl CDR, 11 management modules; GEN deferred. Per-method exact declaration and class relationship check, sequence/state integration next. Old review_candidate/review_final diagrams remain historical. Original review trace 65+18 and G1–G7/S01–S16 still open. D1 NO-GO, no compile/test/CI or product changes.

## I02 current design declarations

[11 module class/interface designs and relationships](DESIGN_CLASSES.ko.md). Exact contract bodies and candidate reference diagrams separate from source evidence. I03 sequence/state next.

## I03 sequence/state integration

[Integrated flow design](DESIGN_FLOWS.ko.md): 14 sequence, 13 state diagrams, name-level API links and source blob trace. I04 review trace and gate reconciliation next.

## I04 review reconciliation

[83 review rows and G1–G7/S01–S16](REVIEW_RECONCILIATION.ko.md). All independent closure OPEN. 17 lexical State refs scoped (3 forward-only); I05 physical/method/remaining design contracts next.

## I05-A current CMake ownership and physical routes

[Physical ownership audit](PHYSICAL_OWNERSHIP.ko.md): 139 paths, 81/81 detail manifest owner, wire/static build-only leaf direct literal closure; no actual build/link/install proof. I05-B per-method/remaining contracts next.

## I05-B / I06 integrated review

[Method review](METHOD_REVIEW.ko.md), [integrated self-review](INTEGRATED_REVIEW_R21.ko.md), [independent review request](INDEPENDENT_REVIEW_REQUEST_R21.ko.md). Candidate with limitations; D1 NO-GO. Independent reviewer and user approval pending.
