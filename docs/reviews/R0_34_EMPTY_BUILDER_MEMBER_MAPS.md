# R0.34 full integration and empty transitional builder member maps

## R0.34 complete WIP integration gate and empty-builder member maps (2026-12-09)
- Parent WIP fdbf27b6ed371382ced305a49a3ff76b8b6c0a91; stable unchanged 664f4510a8510328a01d97d00143ac30fa4c05ea. Owner supplied exact GitHub source ZIP; all 130 source/build blobs verified, remaining 27 restored without overwriting 103 matching files. Retained GCC/Clang CMake/Ninja caches. Parent complete Linux gate 84/84 each, resolving the previous unverified annotation-order graph/facade integration and lexical attachment test scope.
- Reproduced empty enum and non-inheriting empty union builder get_member_count()==0 yet get_all_members and get_all_members_by_name returned BAD_PARAMETER (3) because of attempted publication. Original Library XTypes 1.3 SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae, printed p200 (physical page 216) visually checked, §§7.5.2.9.2/.3 and §7.5.2.9.4. Current member maps are empty before insertion; immutable publication still rejects incomplete types. Shared BindingFacade handles only these known transitional root forms, preserving weak ownership/null checks, output-on-failure and all other publication checks. Regression covers both candidate conventions, prepopulated map replacement, nil outputs, build failure preservation and post-first-member ID/name behavior. No generic first enum insertion claim.
- Final exact candidate GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan full actual CMake/Ninja CTest 84/84 each, no diagnostics; 12 incremental tasks each after the two-file fix; 130/130 exact active source/build paths, 126 valid objects and 74 executable/link records each, final no-op Ninja. Alias builtin/custom allocation recovery 151/108 and graph order custom/builtin 151/151 each compiler. Manifest docs/reviews/R0_34_EMPTY_BUILDER_MEMBER_MAPS_SOURCE_GIT_BLOBS.txt (Git blob bc1bd7de682c27514bfee600f543074d6aac46cd); report docs/reviews/R0_34_EMPTY_BUILDER_MEMBER_MAPS.md.
- NEXT Stage 4–6 remain open: normative equals/is_consistent including incomplete builders and unknown annotation provenance; generic first enum construction; inherited nonlocal member application; exact Traditional/Modern C++ PSM declarations and remaining operations. Stage 3 source adapter/parser/module cross-category provenance remains partial. Full Linux test gate is not full normative or Windows/vendor/independent acceptance. No main/stable/CDR/Actions/paid resources/external submission.

## Reproduction and exact verification
Original user ZIP dds-xtypes-fdbf27b6ed371382ced305a49a3ff76b8b6c0a91.zip, 309 archive files; all 130 manifest source/build entries matched parent tree. Only 27 missing/stale manifest paths were written; retained previous caches and all 103 unchanged manifest bytes. Parent GCC Release build 57 incremental tasks, 84/84. Parent Clang ASan/UBSan/LSan completed the same 57 tasks in two batches (18 completed, then user-independent resource rebalancing interruption after GCC finished, remaining 39 tasks); final 84/84. Interruption was not a test or compilation defect. Parent verbose CTest SHA256 GCC 8774324d414cc28d1dc7dae1af0afb606a27964a887a492172d1db5f868ad167; Clang 0819fc13b3440921f9f59e6241726f830473ff436d0a691f398861bbabb547be.

Before fix, a direct probe of the two factory-created empty builders yielded:
```
EmptyEnum count=0 get_all_members=3 get_all_members_by_name=3
EmptyUnion count=0 get_all_members=3 get_all_members_by_name=3
```
Original XTypes1.3 §7.5.2.9.2/.3 (printed p200) defines current member properties; this is a narrow candidate property query fix, not relaxation of TypeArena validation or a new language mapping. Inheriting unions and nonempty/other invalid drafts keep prior build-validation path. No new type representation, CDR or ABI change.

Final source delta BindingFacade.hpp 4ef28230c219d0a5adb04137f552ed815bf1278b, binding_mapping_test.cpp 700eb3b21fc4d7c8d815be07474a412db861d863. Each compiler incremental 7 compile and 5 link tasks; 126 active object files (74 test executable TUs + 52 isolated header TUs), 74 executable link records, 9 module dependency checks + inventory + 74 executables = 84 CTest tests. Exact 130/130 Ninja source/build closure and no-op dry runs. Final actual test log hashes:
- GCC build 841293930fa66acbe1f5f61c26cf776056dbb3dc3bd47305777a4da52edf5677; CTest 0fea7969fdc0ab4176f15726b34205f461f63693381de197755ad3839b5f50f6.
- Clang build 7a263186084147c128de8119eb67cd3a25ee8129c36f1279e7d243f6c035084b; CTest 9e8d3d588cff1eb0ca571ac5b4513f099df45189633297477e0a3e270856297e.

```sh
cmake -S . -B build-gcc -G Ninja -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=all -DCMAKE_BUILD_TYPE=Release
cmake --build build-gcc -j2
ctest --test-dir build-gcc -V
ninja -C build-gcc -n
cmake -S . -B build-clang -G Ninja -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=all -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=clang++ '-DCMAKE_CXX_FLAGS=-g0 -fsanitize=address,undefined -fno-omit-frame-pointer'
cmake --build build-clang -j1
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build-clang -V
ninja -C build-clang -n
```

No independent review or Windows/vendor execution; no claims of full PSM or Stage 6 completion. Preserve source/OBJ caches and exact manifest; no new source archive request needed while current mirror persists.
