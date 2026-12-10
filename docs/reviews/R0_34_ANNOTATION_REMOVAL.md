# R0.34 Stage 6 — functional aggregate and member annotation edits

Parent 2374fcde4bbde8b7acb14e95148f9f409e03e972; work branch xtypes-redesign-wip-annotation-type. Owner-supplied Modern 2012 mapping ptc-12-10-03.tar.gz, TStructType.hpp, UnionType.hpp, TMemberType.hpp: verified declarations of remove_annotation and MemberType add_annotation. The archive gives signatures, not complete behavioral semantics. This is a bounded implementation of the historical preview, not an ABI or general 1.3 conformance claim.

## Implementation
- Root removal supports direct empty-argument final, mutable, nested. It verifies retained occurrence and current semantic value, rejects unknown/ambiguous/stale cases. A fresh common graph imports the existing declaration closure, resets the selected root field, preserves all other definitions, metadata and recursive edges, and filters exactly the selected root occurrence. Validation before publication retains the old source if any operation fails.
- Preview default policy: extensibility returns to base extensibility if derived, otherwise Appendable; nested returns to false. Enclosing source defaults cannot be reconstructed from a TypeRef. Public constructors carry explicit preview-default provenance through functional edits; imported and parent views have unknown provenance and reject root removal. The internal helper requires the caller's plain-default policy. No new semantic graph or byte engine.
- MemberType add/remove_annotation returns an independent detached member value, never an edit to its owner. Allow lossless conversion only from known preview-created local declarations, not inherited/imported views. Raw reflected insertion still rejects. Detached edits preserve the referenced type and explicit annotation list; removing explicit ID permits ordinal assignment upon insertion. They do not preserve a prior implicit effective ID or promise in-place replacement.
- No general custom annotation removal, replay of arbitrary source annotations, or imported/module-default restoration. Existing public PSM limitations remain explicit.

## Actual verification
Used retained partial local source from prior checkpoint. All 55 compiler dependency paths (union of GCC and Clang -MMD lists for five executables) agree with previous tested manifest for unchanged files and final locally measured Git blob hashes for eight changed files. The 157-path source inventory is derived from the previous manifest plus eight exact replacements, not a claim all paths were present locally.
Linux C++17 direct builds, -O0 -g0 -Wall -Wextra -Wpedantic -Wshadow -Werror. GCC 14.2 and Clang 17, the latter additionally -fsanitize=address,undefined -fno-omit-frame-pointer, ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1.
Both toolchains passed:
- tests/type_graph_draft_test.cpp
- tests/type_graph_draft_allocation_test.cpp (60 new annotation deletion failure positions, 30 previous member deletion failure positions, all original sweep checks)
- public_api_tests/psm2012_aggregate_consumer.cpp (final source rerun after provenance/member edits)
- tests/descriptor_context_test.cpp
- tests/type_builder_queries_test.cpp

The initial graph test compilation rejected rvalue borrowed annotation references; tests corrected to use owning TypeRef lvalues. Final runs exit zero, no sanitizer diagnostics. Coverage includes preservation of defaults/ranges/custom annotations/builtin text/representation usage, recursive reference remap, source unchanged, stale and missing occurrence rejection, final/mutable/nested reset, derived base extensibility, unknown scope rejection, reflected member detach/edit/reinsert, explicit ID removal and union discriminator/member preservation. No full stage regression or installed consumer, Windows or vendor verification performed. Public interop consumer not rerun because partial source mirror lacks its complete inputs; the full manifest identifies exact remaining input restoration.

## Remaining gate
Enum initial self-type discrepancy, generic ANY, remaining standard equality and source provenance, Traditional mapping, TypeProvider and full stage integration remain open. Preserve all owner directives; no main/stable/CDR changes, Actions or external review submission. Do not promote DynamicData.
