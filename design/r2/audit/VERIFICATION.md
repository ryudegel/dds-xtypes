# R2 evidence scope
- Module graph from manifest: 39 nodes; logical closure checks executed by generator. No production CMake changes.
- Aggregate includes of DDS_COMPOSE, SUP_CONVERT, API_INTEROP, both full PSM roots, GEN and TXT: GCC and Clang C++17 -Wall -Wextra -Werror -fsyntax-only passed. SUP_STATIC standalone with draft include path only: both compilers passed. No production link or ABI claim. Individual header matrix is separately recorded if completed.
- Prior implementation CTest 116/116 is historical, not a new design validation.
- Current preview DTO header reaches TypeRef via TypeObjectImport.hpp. Actual leaf isolation fails until extraction. Static draft header check does not prove installed generated runtime or CDR dependency isolation.
- XTypes 1.3 PDF text Annex B top-level TypeObject union has EK_COMPLETE and EK_MINIMAL only; inner unions define future extensibility default. Do not add a top-level wire ExtendedType based solely on review wording. §7.5.2.11.7 allows one direct outstanding loan per object, nil for absent or second loan, wrong-parent return precondition. Parent destruction policy is product candidate, not a claimed normative mandate.
- No new runtime tests, no MSVC, vendor, UMAA, full sanitizer, benchmark, or external reviewer results. D1 remains No-Go; do not submit as completed R2 yet.

## DCR-001 — 2026-12-12 (parent d3870f47858d40b2975d123c091f02e7f0016d66)
- Read-only in-memory inspection of exact parent CONTRACTS.md and PSM_MAPPING.tsv. Parsed each module heading and dependency list, DFS checked missing nodes and cycle absence: 39 nodes, 84 edges PASS. Transitive SUP_STATIC={CDR, COMMON, STAT}; DAT={COMMON, FND_GRAPH, MDL, VIEW}; TW={CDR, COMMON, TOBJ_DTO}. These are logical closures, not include/link checks.
- PSM inventory parsed: 182 rows = 157 operations + 25 properties. DynamicData 83 rows = 34 scalar, 34 plural, 2 complex, 12 other operations, 1 property. Candidate routing updated, exact PSM mapping/status columns preserved. All other class rows unchanged. No operation counted as implementation/conformance PASS.
- XTypes 1.3 §7.5.2.11 text inspected; PDF screenshots returned access error. Official Modern source/api-doc archive links identified but not unpacked/verified. DCR contains provisional contracts; remaining disputed index, map, descriptor, promotion, bitset and lifetime cases OPEN.
- No generator, compiler, product test, runtime, Windows, vendor, benchmark or independent review executed in this batch. Prior evidence is historical. D1 No-Go.
