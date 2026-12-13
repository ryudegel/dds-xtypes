# A14-B08 — Minimal projection, dependency, equivalence and assignability audit

부모 `d07c6c59be400010d979e1e2bae815b7a539ee44`. 1/1 current body/blob match (`39cf66450942fc2dcf1291f411709f4ed80b2bb3`). [심볼 장부](SOURCE_SYMBOL_AUDIT_B08.tsv) 155 manual declaration records (STRUCT 8, FIELD 44, ENUM 7, CLASS 4, METHOD 79, ALIAS 12, LOCAL_STRUCT 1); 12 historical current matches, 16 B06 DTO moves retained. Explicit overloads, named local aliases/RAII struct included; friend/lambda/implicit specials excluded. Not AST/compile/runtime/standard conformance verification.

## 실제 구현 및 재사용
- MinimalProjection converts Complete DTO via caller-supplied ordinary/SCC ID mappings, strips/projects fields and hashes names. Does not prove mapping, source authenticity or closure. RequireAgreement remains default for 1.3 §7.3.4.5 / Annex B order and member masks. Explicit alternatives do not authorize standard policy changes. Preserve S01.
- MinimalDependencyValidator::validate closure-only; validate_objects adds policy-dependent field checks, bounded alias resolution, map key subset, annotation value checks, aggregate recursion and SCC forward/reverse reachability. Does not prove canonical hash, FQN order or inline-vs-external legality. Keep ordinary Active/Done and SCC local edges. The validator's annotation_default accepts is_primitive including Int8/UInt8 when matching tag, and MinimalXcdr2Wire internal reader/writer has those arms (B04); Complete wire rejects them. This is a concrete edition admission discrepancy to adjudicate against normative 1.3 AnnotationParameterValue and fixtures; no product fix or conformance verdict in this audit.
- MinimalEquivalence::check is direct descriptive-only positive/negative comparison; hash dependency gives Indeterminate absent verified wire closure. equal_identifiers assumes validated shape; handles ordinary hash and plain collection but not SCC variant. B04 wire closure gate excludes SCC; do not broaden verified_equivalence_ until SCC-aware proof and comparison are defined.
- MinimalAssignability supports nonaggregate and aggregate/nested subsets with reader<-writer direction. Three-state results retained. Encoding-dependent strong comparison uses verified equivalence or delimited writer; recursive active pair returns Indeterminate. NameHash collisions, absent enum source evidence, positional order without witness, default bit loss under non-NamedBits policies remain conservative. KeyErased/KeyHolder views, key bounds and primitive union domain partition reuse existing algorithms. Not QoS or sample-construction compatibility.
- Current limits are per validation pass/comparison; not total operation memory/work. Existing DTO moved to TypeObjectDto; no duplicate native model or projection/assignability engine. Physical header split into evidence/identity/compatibility leaves only where dependency audit requires.

## 후속 계약
| ID | 남은 계약 | 처리 |
|---|---|---|
| B08-01 | S01 ordering/flags conflict | Preserve RequireAgreement; independent normative evidence and fixtures before policy change |
| B08-02 | S06 annotation tag admission | Review Minimal Int8/UInt8 arm and validator against exact 1.3 Annex B; distinguish native support from wire support |
| B08-03 | SCC equivalence | S09 closure/order/hash and member extent proof; no expanded shortcut/advertisement |
| B08-04 | Recursive/strong compatibility and source evidence | Preserve Indeterminate, key-holder/enum/order evidence and encoding policy; verify standard per-method and QoS boundary |
| B08-05 | Budget and native-free boundary | shared OperationBudget, typed status, separate evidence/compatibility ownership; retain algorithm parity |

A14 46/47; only TypeGraphDraft.hpp remains. No product/Core/CMake change, compile/test/CI; D1 NO-GO. Original review trace, public ABI and standard gates remain.
