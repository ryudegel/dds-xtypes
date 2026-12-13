# I03 — Integrated runtime sequence and state design

기준 `e0281e782812e144d10ac538217b3286f022ab43`. 11 관리 모듈, 41 active logical responsibilities/87 dependency edges 유지. [시퀀스](SEQUENCES.ko.md) 14개/166 message rows, [상태](STATES.ko.md) 13개/127 transition rows. [API trace](FLOW_API_TRACE.tsv) 145 name-level links, [source trace](FLOW_SOURCE_TRACE.tsv) 44 exact blob links. [manifest](FLOW_MANIFEST.json). 전부 design only.

| 관리 모듈 | 관련 시퀀스 / 상태 |
|---|---|
| Common | Q01, Q06 |
| TypeModel | Q02, Q03, Q07, S01 |
| TypeBuilder | Q02, Q07, Q09, Q10, S01 |
| DynamicData | Q01, Q03, Q04, Q06, Q10, S02, S03, S04 |
| TypeObject | Q07, Q11, Q12, S06 |
| TypeCompatibility | Q05, Q08, Q13, S07 |
| Serialization | Q01, Q05, Q06, Q08, Q14, S04, S05 |
| TypeParser | Q09, S08 |
| LanguageBinding | Q02, Q04, Q09, Q10, S03, S09 |
| TypeDiscovery | Q08, Q11, Q12, Q13, S10, S11, S12 |
| TypeSupport | Q05, Q12, Q14, S13 |

## Cross-contract invariants / blockers
- One immutable TypeArena per published snapshot, staging graph is not native authority. Multi-root publish, shared global operation budget, atomic per-method parity pending.
- One DAT owner/account/loan chain/stage; separate address generation and revision, no published candidate on failure. Existing typed preview remains compatibility slice.
- Static runtime no DAT/IR/SIZE link; existing typed codec and proof paths retained. Core external pinned; no automatic encoding fallback, no universal zero-copy. Exact header/map/key/SCC/annotation edition constraints remain S01–S16.
- TypeObject parsed DTO vs verified identity vs native semantic publication separate. Verified Minimal equality and assignability have separate proof requirements. Recursive comparison uncertainty preserved.
- LOOK pending assembly/store cache vs registration/name/endpoint pin separate; Core owns transport, endpoint and QoS, no duplicate history. Static registration seam and paired atomic pins remain A05/A07/S05. 
- PSM exact per-method public ABI, owner retirement, compatible nonidentical conversion, persistent attachment quota, parser DOM memory and resource status mapping remain OPEN. No product code/CMake changes, no compilation/test/CI.
- Verified syntactic reference name presence and declared participant endpoints, not semantic call graph, overload resolution, reachability proof or rendering. Prior I02 17 ambiguous lexical references still open. I04 original review trace 65+18, A04–A14 and G1–G7/S01–S16 reconciliation next; no D1 approval claimed.

[Classes and interfaces](DESIGN_CLASSES.ko.md) · [Source index](README.ko.md)
