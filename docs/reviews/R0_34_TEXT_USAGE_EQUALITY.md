# R0.34 Stage 6 — direct text and usage annotation equality

Parent ca8d3453a49ebafd200c4f068170242eeb5e7976; work branch xtypes-redesign-wip-annotation-type.

## Normative scope and decisions
Owner-supplied OMG DDS-XTypes 1.3 formal/2020-02-04, clauses 7.3.1.2.1.13, 7.3.1.2.1.15/16, Table 21, 7.5.2.3.2, 7.5.2.6.3 and 7.5.2.8.4; IDL 4.2 formal/22-06-02 clauses 8.3.3 and 8.3.3.5. The evaluated lexical string map and actual retained semantic sidecars are distinct evidence. Equality is not just native resolved equality.
- Share the bounded canonical builtin lexical resolver between @verbatim, @unit and @topic. Verify one direct @unit at alias root or constant-compatible struct/union member, its actual text, and ordered verbatim entries. Alias resolution consumes the caller's remaining budget. Existing scalar/string/enum constant subset only; not a new interpretation of arbitrary constructed type units.
- Verify direct @topic's defaulted/explicit name and platform, actual topic eligibility and direct usage sidecar. For @data_representation verify allowed_kinds through existing evaluated mask literal parser, preserving zero and unknown 32-bit flags, and exact explicit declaration mask. Do not infer enclosing module provenance. The source-level bitwise expression parser remains outside this adapter.
- Reject proof for missing lexical or missing/stale sidecar, duplicate unit/topic/representation occurrences, unsupported sites and out-of-profile values. Explicit lexical differences remain significant even with equal final semantics. Native subset comparison retains its conservative behavior. No broad change to enum projection policy or imported scope semantics.
- Table 4 (p.33) requires at least one literal in a complete enumeration; 7.5.2.7.10 (p.194) requires a non-nil member type, and Table 55 gives enum literal lookup. Preserve existing prospective complete self-type checks; do not weaken validation to resolve first-member bootstrap. Public seed access and exact normative discrepancy remain pending.

## Verification
Reused previous local source; actual compiler dependency union from final GCC and Clang -MMD files is 43 inputs. Each hash matches parent inventory plus the two candidate replacements. The derived 157-path inventory is not a claim all paths were restored or built.
- Linux GCC 14.2 and Clang 17, C++17 -O0 -g0 -Wall -Wextra -Wpedantic -Wshadow -Werror -Iinclude. Clang additionally -fsanitize=address,undefined -fno-omit-frame-pointer; runtime ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1.
- Both toolchains 3/3 final direct tests: tests/descriptor_comparison_test.cpp, tests/binding_facade_test.cpp, tests/binding_mapping_test.cpp. All exit zero, no sanitizer diagnostics. Binding mapping existing allocation-injection checks passed (annotation map/copy, verbatim copy, incomplete descriptor query, alias/custom annotation, inherited struct/union custom/builtin annotations, descriptor copy).
- New regressions: independent and copied unit+verbatim equality across alias/struct/union, lexical difference, stale/native-only unit, duplicate rejection, budget rejection; direct topic/defaulted strings, explicit lexical difference, representation values including zero, single named bit and high bit, stale/absent usage and enclosing restriction remain unavailable.
- Initial strict compile detected deleted rvalue TypeRef::spec accessor; final implementation uses shared bounded alias resolver and arena lookup. Final candidate rebuilt and rerun under both compilers.
- No full CMake/CTest, installed public preview or vendor/Windows/independent test execution this checkpoint. Older enum and builtin occurrence tests were present locally at nonmatching revisions and were not used as evidence. Stage-wide regression required after restoring their exact remote versions and missing public build inputs.

Reproduce from pinned candidate root with g++ -std=c++17 -O0 -g0 -Wall -Wextra -Wpedantic -Wshadow -Werror -Iinclude tests/descriptor_comparison_test.cpp -o comparison && ./comparison; substitute other test paths and Clang sanitizer flags above.

## Remaining
Stage 6 remains OPEN: enum bootstrap public access, generic ANY, remaining provenance/equality and Traditional ABI, imported/module annotation edits, TypeProvider frontend and full integration. Preserve owner rules; no Actions, paid resources, main/stable/CDR changes, external submission or DynamicData promotion.
