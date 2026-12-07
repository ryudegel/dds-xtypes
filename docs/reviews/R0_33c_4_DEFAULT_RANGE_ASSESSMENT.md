# R0.33c-4 — resolved numeric default assessment

Parent 2b839f6fceda17feb8c2b3e809b9d27c11a6ec97. Owner's directive: continue all module work before external review.

## Standards and policy
Owner-supplied XTypes 1.3 formal/20-02-04 SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae §7.2.2.4.4.4.7 Table 9 pp44–45 and §7.2.2.4.4.4.9 pp46–47 preserve the implicit numeric zero, explicit member default, and optional absence. IDL4.2 formal/22-06-02 SHA256 d19db0668db2ed8d34da27d048e47b74304c035a7e822b494f04a860a0f4b59b §8.3.3–8.3.3.4 pp93–94 specifies ranges of allowed values, type compliance and min<=max; typedef restrictions propagate. Inspected extracted text from supplied PDFs. Neither cited clause mandates automatic clamping of a type default. Decision: retain normative XTypes type default and report incompatibility explicitly as a declaration diagnostic; do not impose automatic runtime initialization, clamping, or a global publication rejection for implicit defaults. Existing explicit-default publication consistency rejection unchanged. This is a local diagnostic API, not a normative DDS binding. Additional constant kinds, alias-level explicit @default, further sites and runtime enforcement are still out of scope.

## Implementation
NumericRanges::assess_default(site, defaults=nullptr, steps) returns MemberDefaultKind plus DefaultRangeStatus (Absent/Unconstrained/WithinRange/OutsideRange). Reuses the same arena-bound MemberDefaults, effective alias intersection, scalar default and exact range comparator. Optional absence needs no numeric evaluation; unconstrained complex values are not materialized. Checks target snapshot identity even for absent members; invalid site and invalid/NaN values continue to raise existing errors. Does not mutate defaults or ranges. scalar_type_default_with_budget shares the remaining caller budget, while the previous by-value-budget API retains compatibility. One site charge plus bounded alias/default/constant visits; no duplicate semantic model, no full arena scan. Union branches inspected as declaration sites, not active runtime branches. Consumers choose how to use the diagnostic. DeclarationMetadata composition-root and ScopeArena integration tests still not run.

## Actual verification
22 exact local source files (14 headers and 8 test sources), matching final source manifest. GCC14.2 Release and Clang17 ASan/UBSan/LSan each 8/8 direct test executables: name_validation_test, idl_union_default_test, annotation_test, annotation_attachments_test, member_defaults_test, model_allocation_failure_test, numeric_ranges_test, default_range_assessment_test. Existing 97 allocation-failure positions per compiler passed again. New tests cover alias inheritance, local intersection, zero outside positive range, optional absence, uint64 maximum, binary128, double, unconstrained strings/sequence, explicit defaults, union declaration, cross-arena rejection and exact 9/10 and 6/7 work-budget boundaries. Actual commands: g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Wshadow -Werror -Iinclude tests/TEST.cpp -o TEST-gcc && ./TEST-gcc; clang++ -std=c++17 -O0 -g0 -Wall -Wextra -Wpedantic -Wshadow -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude tests/TEST.cpp -o TEST-clang && ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ./TEST-clang. Partial command logs /tmp/r033c4/logs; four-test groups also executed directly via terminal. CMake registration changed but full configure/build not run. 50 intended registrations, 42 not rerun. No full model GO, no independent review requested, no main/CDR/Windows/Actions changes. NEXT recover ScopeArena and DeclarationMetadata dependencies, run actual integration, close remaining annotation scope/applicability and key projection, whole-model regression before dependent module expansion.

## Exact local closure
2d1ce7ffe8393fee3bca485df47d0c2bb5f7d5f8 include/dds/xtypes/detail/Annotation.hpp
f97d76ee388b7837957db2a44e885adf0b3dff50 include/dds/xtypes/detail/AnnotationAttachments.hpp
7f52e9ef39fec9006cf59c2a465655728e639c92 include/dds/xtypes/detail/BitsetLayout.hpp
636cdf24a0069661ce25b5287822d70f6e87745d include/dds/xtypes/detail/MemberDefaults.hpp
5d279573639c173da44464cdc31204972c5b075f include/dds/xtypes/detail/MemberId.hpp
706392e1076f8854a2a1183517271c24a95acb3c include/dds/xtypes/detail/NameValidation.hpp
747fb4756dad46049cb48c0a371e601c25847bb8 include/dds/xtypes/detail/NumericRanges.hpp
9ce3ba9e0bfcc6d2c1e9879aab56cc1a1fe1821f include/dds/xtypes/detail/Representation.hpp
c1723f66971ccbf4bb0ac4b9b6b97da3b46270b3 include/dds/xtypes/detail/ScopeDefaults.hpp
844ec30f86b693358d56b8a8fe4912940f4ddd4c include/dds/xtypes/detail/TypeArena.hpp
28a6c24904dc037c1970183e541d222e091a2db7 include/dds/xtypes/detail/TypeGraph.hpp
38631bd1866ea5e4bd191acaf849f9f1f7b079b9 include/dds/xtypes/detail/TypeMetadata.hpp
52208e1e71b4a34f86eb8f8e4dfc0f3cd5357d52 include/dds/xtypes/detail/UnionCases.hpp
1f5c43360c1432f47edccb9720f4993e44950477 include/dds/xtypes/detail/UnionMemberIds.hpp
7a73a3bfc3a861853a0fd677523b869afb6ec784 tests/annotation_attachments_test.cpp
79192735ae7af762bea5e526f79db364354be4d9 tests/annotation_test.cpp
3c1f7b5c4dfa8efe03bf398103fc70721e6bb455 tests/default_range_assessment_test.cpp
364cb72c02d77895ca94ed1f4a0a63c48af3b2b4 tests/idl_union_default_test.cpp
9b4e9ca18786d9746e0488f6945e1f2985d12b20 tests/member_defaults_test.cpp
75ac8cd5772857903ae775b7eba8bc5c21f46817 tests/model_allocation_failure_test.cpp
01993e95a88bb7a0c3429d8601386652e9028e1f tests/name_validation_test.cpp
2e54998f9525c0fa0c9c04d2b0b555508d2a4bb5 tests/numeric_ranges_test.cpp
