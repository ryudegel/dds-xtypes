# R0.34 Stage 6 — functional aggregate member removal

## Scope and standards
Parent: d3d99904bf5706dac448f247f4cb46057c45b698. Owner-supplied Modern 2012 C++ mapping archive ptc-12-10-03.tar.gz (SHA256 274393470373c19257bf1f281616a6027dceeffa3ea07dc0ab429f28090ac44c), TStructType.hpp and UnionType.hpp: const functional remove_member operations returning aggregate type. The public preview follows their argument/return shape. The native engine remains one immutable TypeArena; no ABI or complete PSM conformance claim.

The fresh TypeGraphDraft imports a filtered closure and remaps surviving site indices. The selected local struct member or union branch is removed before graph publication; its annotation-only dependencies are skipped. Other declarations, member IDs, recursive references, custom/builtin annotation order, explicit defaults, numeric ranges and builtin text survive. Allocation/validation failure leaves the source unchanged. Root/base metadata is retained. Empty structs are supported; an empty union is rejected by existing validation.

Policy: reflected arguments must identify the current declaring snapshot; detached arguments must match name, exact retained type and ordered explicit annotations, and union discriminator. Reject stale, mismatching or inherited removal rather than silently edit a base type. Existing implicit-ID collision policy unchanged. These conservative policies are not asserted as complete standard semantics.

## Actual verification
Local workspace reconstructed from an older archive plus hash-checked changed files; previous cache unavailable. Final compiler dependency union is exactly 55 files (tested manifest). Full 157-path candidate inventory is a derivation from the parent manifest, not a claim all paths were locally present. All 55 tested hashes agree with candidate inventory; seven changed source/test blobs reproduced in GitHub.

Linux direct builds, C++17, -Wall -Wextra -Wpedantic -Wshadow -Werror.
- GCC 14.2: type_graph_draft_test and type_graph_draft_allocation_test -O2; psm2012_aggregate_consumer, descriptor_context_test, type_builder_queries_test -O0 -g0. Five final runs exit 0.
- Clang 17: same five -O0 -g0 -fsanitize=address,undefined -fno-omit-frame-pointer; ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1. Five final runs exit 0.
- Allocation test: 30 removal failure positions per compiler; original snapshot preserved and retry successful. Existing import/build/apply/edit/undo/topic sweeps also pass.
- Graph tests: first/tail/empty struct, invalid kind/index, budget rejection, recursive member, derived/base metadata, orphan annotation dependency pruning, union final-branch rejection.
- Consumer: detached/reflected removal, member IDs, root annotations, preserved base, stale/nil/mismatch/inherited rejection. Initial test incorrectly compared rebuilt base by Modern reference identity; corrected to check projected properties, with native exact retained declaration check in graph test. Initial combined build attempt exceeded execution limit; final executable builds/runs individually succeeded.

Reproduce from candidate root, e.g. g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Wshadow -Werror -Iinclude tests/type_graph_draft_test.cpp -o graph && ./graph. Substitute other source paths and flags above. See tested and full manifests alongside this report.

No whole-repo CMake/CTest, installed consumer, Windows, vendor interop, independent review or stage-gate pass in this checkpoint. Existing prior results are historical, not transferred to new candidate.

## Open Stage 6
Annotation removal requires safe semantic recomputation, not deleting only occurrences. Enum first-literal bootstrap (XTypes 1.3 Table 4, Table 55, section 7.5.2.7.10) remains a discrepancy between valid complete enum and member self-type; do not weaken immutable publication. Generic ANY/owner equality provenance, exact Traditional contract and TypeProvider frontend integration remain open. TypeProvider mapping declares load_type(uri), load_types(uri), load_type(uri,name); do not pretend a loader exists. Full stage integration is required before promotion. No change to main, stable or dds-cdr; no GitHub Actions.
