# R0.34-AnnotationMemberId graph gate (WIP)

Parent d586e26e93df64e1495522a813b36659e6430eea; stable remains 52081174276a9e2acaae65e645c8d47903032823.

Exact TypeGraphDraft.hpp restored from candidate delta (3946b37b37d5a6980facc283d39bb95498d28f1a). Both compiler dependency closures contain the same 27 source files; all 26 unchanged blobs checked against parent tree and new test hash verified. No production behavior changed. Added annotation_member_id_graph_test, registered in dynamic_type. Tests cover pending application and imported graph clone at type/struct-member sites for 17, zero and absent IDs, argument preservation, independent snapshot equality, rollback/retry for 14 application and 74 imported-build allocation failure positions.

GCC 14.2 Release: 3/3 build tasks, 1/1 CTest PASS. Clang 17 Debug ASan/UBSan/LSan: 3/3 build tasks, 1/1 CTest PASS, no reported sanitizer findings. Both include standalone TypeGraphDraft header compilation. C++17 strict -Wall -Wextra -Wpedantic -Wshadow -Werror, CMake/Ninja external targeted harness only; full dynamic_type module CMake registration/build and dependency gate NOT verified. Reproduce with a CMake C++17 executable for tests/annotation_member_id_graph_test.cpp, include directory include, strict warnings and add_test; independent object containing only #include <dds/xtypes/detail/TypeGraphDraft.hpp>. Clang flags -fsanitize=address,undefined -fno-omit-frame-pointer -g0; ASAN_OPTIONS=detect_leaks=1.

Log SHA256 GCC 8095af6f754e97c46e25751b78af42b087e1c4906043f522dc79ba13b6564789; Clang 8c613b67005754ac1d9677ce277e6d8b631e6c169c7a649285382dd34ad83995. See tested closure file. No new normative public equality claim.

Remaining: exact TypeBuilderCore, TypeView, AnnotationStringDescriptor/AnnotationLiteral/Binary128Literal and remaining candidate files/tests; run annotation_lexical_attachment_test, full impacted module gate, then promote stable only if all required gates pass. No Actions, paid resources, main or dds-cdr changes. Windows/vendor/ABI/independent acceptance and public PSM not approved.
