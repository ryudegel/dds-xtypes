# Stage 6 — SCC recovery (2026-12-10)

Parent 8c93d2f5bac5a362c30c4406493266879850f330; stable branch 664f4510a8510328a01d97d00143ac30fa4c05ea. Recovery archive SHA256 c032e78073d888a33690f7442d29bc242034550c136d65a73b97ec760f26b9f7. Restored exact four files via git apply; all four match candidate bytes, all 170 manifest paths match. Remote parent file blobs checked and new Git blobs match the tested candidate. No prior OBJ reused.

Scope: decoded Complete SCC member IDs and anonymous sequence objects, shared arena reservation/validation, Traditional preview component factory, recursive copy/edit isolation and rejection cases. This does not validate wire decoding, MD5 or complete Annex B coverage. Prior interrupted Clang build is not evidence of a pass. No 1.4 adoption.

Fresh local CMake/Ninja configurations:
```sh
cmake -S . -B build-gcc -G Ninja -DCMAKE_BUILD_TYPE=Release -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=type_object -DXTYPES_ENABLE_TRADITIONAL_PREVIEW=ON -DXTYPES_ENABLE_PSM2012_PREVIEW=ON -DXTYPES_ENABLE_XML_FRONTEND=ON
cmake --build build-gcc -j2
ctest --test-dir build-gcc --output-on-failure
cmake -S . -B build-clang -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Debug "-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer" -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=type_object -DXTYPES_ENABLE_TRADITIONAL_PREVIEW=ON -DXTYPES_ENABLE_PSM2012_PREVIEW=ON -DXTYPES_ENABLE_XML_FRONTEND=ON
cmake --build build-clang -j2
ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build-clang --output-on-failure
```
GCC 14.2 and Clang 17: 35/35 build actions each, 11/11 CTest each, no ASan/UBSan diagnostics. LSan not run. Independent preview headers compiled. Logs SHA256: GCC build 610bff73eb3d8e31b9c553e47afed671922efe991fac9b5c00e48d2ff50668d5, test 2d4d2d838c68aa8bfa04019982830f74f8e48303bd2e8851effb3bb5114a6056; Clang build d62bce9aa35d995b60e3d370d3e58391398b561ba431c1a240cefda7e800ee82, test 49d6b4b86387a5dbd2db695bb91242f86e6acba608c4576b167f2ece8529da27. Exact inputs: R0_34_SCC_RECOVERY_SOURCE_GIT_BLOBS.txt.

Open: complete TypeObject variants, annotation preservation, Minimal, hash/wire, source provenance and exact Traditional/Modern contracts including generic ANY. Full suite/installed consumers and native Windows/vendor acceptance not established. Independent review not requested yet. Stage 6 not complete.
