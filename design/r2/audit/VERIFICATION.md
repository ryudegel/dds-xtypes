# R2 evidence scope
- Module graph from manifest: 39 nodes; logical closure checks executed by generator. No production CMake changes.
- Aggregate includes of DDS_COMPOSE, SUP_CONVERT, API_INTEROP, both full PSM roots, GEN and TXT: GCC and Clang C++17 -Wall -Wextra -Werror -fsyntax-only passed. SUP_STATIC standalone with draft include path only: both compilers passed. No production link or ABI claim. Individual header matrix is separately recorded if completed.
- Prior implementation CTest 116/116 is historical, not a new design validation.
- Current preview DTO header reaches TypeRef via TypeObjectImport.hpp. Actual leaf isolation fails until extraction. Static draft header check does not prove installed generated runtime or CDR dependency isolation.
- XTypes 1.3 PDF text Annex B top-level TypeObject union has EK_COMPLETE and EK_MINIMAL only; inner unions define future extensibility default. Do not add a top-level wire ExtendedType based solely on review wording. §7.5.2.11.7 allows one direct outstanding loan per object, nil for absent or second loan, wrong-parent return precondition. Parent destruction policy is product candidate, not a claimed normative mandate.
- No new runtime tests, no MSVC, vendor, UMAA, full sanitizer, benchmark, or external reviewer results. D1 remains No-Go; do not submit as completed R2 yet.
