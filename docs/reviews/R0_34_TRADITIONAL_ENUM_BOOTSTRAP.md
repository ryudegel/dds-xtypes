# R0.34 Stage 6 — Traditional enum bootstrap access

Parent 21fdb727242f9b30cfe7d75c5ea99f0b59930a72, tree 0a5a6b62f1ca6a52d6a6659ab11c5c3fdee79762, work branch xtypes-redesign-wip-annotation-type.

## Normative scope
DDS-XTypes 1.3 Table 4 (printed p.33) describes nonempty enumeration literals with unique names and Int32 values and meaningful declaration order. Section 7.5.2.7.10 (p.194) prohibits a nil member type; Table 55 (p.197) requires the enum literal type to be its owning enum. The builder has an empty transitional state, but it cannot publish an empty enum. The standard descriptor has no dedicated explicit numeric literal field in the current implementation. No standard amendment is asserted.

## Implementation and policy
Expose the existing native add_enum_literal transaction in the opt-in Traditional public preview with the explicit nonstandard extension name add_enum_literal(const ObjectName&, int32_t value, uint32_t index). It accepts only direct enum builders (alias descriptor semantics remain unchanged), uses the existing index clamping policy, and copies the literal inside the exception-to-status boundary. No new TypeArena or CDR code. Frozen snapshots remain immutable. The public user can create the first complete enum using the extension and then use the normal descriptor add_member path with the current complete enum self-type. A separate empty builder can also use an exactly matching prospective complete type. No nil shortcut; no fabricated source annotation metadata. Explicit numeric insertion is a resolved-value operation, not general source provenance or complete PSM ABI. Nonstandard method selection is documented as a deliberate engineering decision, pending eventual standard discrepancy disposition.

## Actual verification
Local partial mirror from previous checkpoint reused; original Traditional header reconstructed and verified at Git blob 11dbff8f6296a0a9d1e008a9f9cc8fe0985ba4a0. Consumer and projection baseline hashes verified. Compiled exact final source with GCC 14.2 and Clang 17 using -std=c++17 -O0 -g0 -Wall -Wextra -Wpedantic -Wshadow -Werror -Iinclude -MMD. Clang additionally -fsanitize=address,undefined -fno-omit-frame-pointer. Runtime ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1.
- traditional_api_tests/consumer.cpp: GCC PASS, Clang PASS. Existing Traditional public contract smoke test plus invalid names, wrong kind, empty build output preservation, first seed, reflected self-type, duplicate names and values, invalid/stale descriptor types, standard second literal, insertion order, independent prospective first insertion and Int32 maximum overflow.
- traditional_api_tests/projection_test.cpp: GCC PASS, Clang PASS. Existing wide union projection and mixed header test plus 32 allocation-failure injection positions per compiler, with long literal name, unchanged empty draft/output, successful retry and exact negative Int32 value. No sanitizer diagnostic.
- Both final runs of each executable exit zero. Combined Clang build command timed out before completion; individual reruns succeeded. No uncompleted command counted as a pass.
- The union of four compiler dependency lists contains 48 actual files. Their Git blob IDs agree exactly with the parent inventory plus three locally measured changed files. The 157-path candidate inventory is derived, not a claim all source paths are restored locally.

Reproduce with g++ -std=c++17 -O0 -g0 -Wall -Wextra -Wpedantic -Wshadow -Werror -Iinclude traditional_api_tests/consumer.cpp -o consumer && ./consumer. Substitute projection_test.cpp or Clang sanitizer flags. The existing projection CMake target already compiles the modified source; no new target or install requirement.

## Remaining
Generic ANY and remaining standard equality/source provenance, exact Traditional mapping, imported annotation operations, TypeProvider/frontend boundary and full Stage 6 integration remain open. No full CMake/CTest, installed consumer, Windows native/vendor/independent review or Stage 6 closure in this checkpoint. No Actions, paid resources, external submission, main/stable/CDR changes or DynamicData promotion.
