# R0.33c-3 — Annotation omission profiles and allocation-failure safety

Parent 55e2486ee01c79ddc0989868fe8f787c8c8b40f2, tree d4916f501a8d2ebc0ebe879d436dfd37bebc4fd4. Owner requests continuing all module development until independent review request; do not stop merely for a review. Source-level correctness and actual internal gates remain mandatory.

## Standard disposition (R032-09 subset)
Owner-supplied normative XTypes 1.3 SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae, §7.3.1.2.5 pp91–92 explicitly permits omitted annotation members even without declared defaults, using type defaults per §7.2.2.4.4.4.7. IDL4.2 formal/22-06-02 §7.4.15.4.2 printed p81 requires values for members without defaults. Local supplied text inspected. Keep XTypes13 as default application policy, add explicit Idl42 omission policy to resolved application and attachment, reject invalid policy enum and missing required arguments; no parser spelling/abbreviated-form, name scope, any, annotation body declarations or additional-site support implied. Required policy failures consume no retained quota. No change to normative XTypes default semantics. IDL4.2 §8.3.3.1–4 pp93–94 and XTypes §7.2.2.4.4.4.9/Table9 reread: retain type-default zero and optional absence; range policy and diagnostics remain open, no automatic clamping. §7.2.2.4.7 and §7.2.2.4.4.4.8 key projection reviewed; empty key policy still open.

## Reproduced safety failure and remediation
While injecting std::bad_alloc, staged application with omission policy but before safe-copy fix crashed with GCC14.2 -O2 and Clang17 UBSan (libstdc++14 variant:1844 unreachable, stack _Variant_storage::_M_reset / _Copy_ctor_base / vector<AnnotationValue>::push_back / AnnotationDeclaration::apply). At the third allocation of new attachment (index 2) copying a 64-byte string variant failed; original first script had erroneous unconditional PASS echo, corrected and rerun with fail-fast commands. This is a reproduced failure in this installed STL/configuration, not a claim all GCC/libstdc++ or all variants are defective. Workaround clones the held alternative with in_place_type, then moves variants; apply, declaration parameter/default retention, attachments snapshot copy, member default add/freeze. Constructor now borrows input vector const& and builds owned values after budget validation instead of a by-value vector copy before entry. Keeps current value alternatives, source flags, metadata structure and frozen ownership; extra copying for rvalue declaration vectors is a local tradeoff on construction path, not measured. No custom STL patch or second model. Caller-side direct copies of raw variant or vectors outside the library remain outside this guarantee. No full allocator or aligned allocation replacement in production. Test-only global new/delete replacement, ordinary allocations only, single-threaded, bounded sweep of each individual allocation until operation succeeds. No claim simultaneous/multiple failures, arbitrary model sizes or all platforms are covered.

## Actual verification
Restored exact dependency closure 13 headers, six test sources (19/76 final source/build entries; changed tested source hashes match remote blobs). Original annotation_test (R0.33c-2 UTF-16 integration) passed GCC before changes; final direct GCC14.2 C++17 -O2 and Clang17 -O0 -g0 ASan/UBSan/LSan each 6/6:
name_validation_test, idl_union_default_test, annotation_test, annotation_attachments_test, member_defaults_test, model_allocation_failure_test.
Both compiler runs hit 97 allocation-failure positions: reserve 2, define 9, arena freeze 57, annotation declaration 8, new attachment 5, existing attachment 4, attachment freeze 6, default add 2, default freeze 4. Each retry checks state/snapshot/quotas within exercised operation. TypeArena effective inherited Boolean labels (base covers false, derived covers true and default) and raw vs strict reachability checked in same fault test, so TypeArena integration is verified; ScopeArena publication integration still not run. GCC and Clang use strict -Wall -Wextra -Wpedantic -Wshadow -Werror. No diagnostics after fix; earlier test-only braced scalar warning corrected. Actual commands for each test:
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Wshadow -Werror -Iinclude tests/TEST.cpp -o TEST-gcc && ./TEST-gcc
clang++ -std=c++17 -O0 -g0 -Wall -Wextra -Wpedantic -Wshadow -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude tests/TEST.cpp -o TEST-clang && ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ./TEST-clang
Logs local /tmp/r033c3/logs. SHA256 baseline UBSan 0cbd4989623cb94242e3f48704a784abb4bcd14607080b951fafcb82ea0bd311; fixed fault GCC 7dbe1fd605469d2b0722fc9f49476eb0e47a17c54bd1fd129b28f93799b2e879, fixed fault Clang 5a9df1be8df87d231693c52bd4c6424fb4e83e5fa133d30aa2b20b994f42bdc9.
CMake registers new fault test in annotations. 49 intended registrations (41 executables + 8 module contracts); 6 direct executed, other 43 not rerun; no CMake build/inventory executed. Full source unavailable locally; no complete model GO, native Windows, Actions, vendor, performance, whole-model fuzz or full conformance claim. NEXT R0.33c-4 recover remaining closure, run ScopeArena and NumericRanges/DeclarationMetadata integration, resolve range/default diagnostic, remaining annotation source namespace/applicability, empty key, robustness, complete full regression before dependent module expansion. No main/CDR/Windows package changes; no external review requested.

## Exact tested local closure
f19552644e9b20afb438ea923a8ea2c608895efe include/dds/xtypes/detail/Annotation.hpp
f97d76ee388b7837957db2a44e885adf0b3dff50 include/dds/xtypes/detail/AnnotationAttachments.hpp
7f52e9ef39fec9006cf59c2a465655728e639c92 include/dds/xtypes/detail/BitsetLayout.hpp
636cdf24a0069661ce25b5287822d70f6e87745d include/dds/xtypes/detail/MemberDefaults.hpp
5d279573639c173da44464cdc31204972c5b075f include/dds/xtypes/detail/MemberId.hpp
706392e1076f8854a2a1183517271c24a95acb3c include/dds/xtypes/detail/NameValidation.hpp
9ce3ba9e0bfcc6d2c1e9879aab56cc1a1fe1821f include/dds/xtypes/detail/Representation.hpp
c1723f66971ccbf4bb0ac4b9b6b97da3b46270b3 include/dds/xtypes/detail/ScopeDefaults.hpp
844ec30f86b693358d56b8a8fe4912940f4ddd4c include/dds/xtypes/detail/TypeArena.hpp
28a6c24904dc037c1970183e541d222e091a2db7 include/dds/xtypes/detail/TypeGraph.hpp
38631bd1866ea5e4bd191acaf849f9f1f7b079b9 include/dds/xtypes/detail/TypeMetadata.hpp
52208e1e71b4a34f86eb8f8e4dfc0f3cd5357d52 include/dds/xtypes/detail/UnionCases.hpp
1f5c43360c1432f47edccb9720f4993e44950477 include/dds/xtypes/detail/UnionMemberIds.hpp
7a73a3bfc3a861853a0fd677523b869afb6ec784 tests/annotation_attachments_test.cpp
79192735ae7af762bea5e526f79db364354be4d9 tests/annotation_test.cpp
364cb72c02d77895ca94ed1f4a0a63c48af3b2b4 tests/idl_union_default_test.cpp
9b4e9ca18786d9746e0488f6945e1f2985d12b20 tests/member_defaults_test.cpp
75ac8cd5772857903ae775b7eba8bc5c21f46817 tests/model_allocation_failure_test.cpp
01993e95a88bb7a0c3429d8601386652e9028e1f tests/name_validation_test.cpp
