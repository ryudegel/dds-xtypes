# Actual XTypes standalone runtime checkpoint
Pinned XTypes 7a195d17f13b46fe88b371d74c3c74a6b34ed4d2; common CDR 07fe7c197abe2f221fa7be645e63e7f0f223eca3. Actual five original header dependencies verified; source hashes in AGENTS. Tested new blobs:
43abc6c1de3fbc824a46fe3560fa56c27f3bfc5b  tests/standalone_runtime/CMakeLists.txt
58b1b2fc0fbe75d6afbf1c13e31c9ab22ad8feb7  tests/standalone_runtime/bench_dynamic_data.cpp
```sh
cmake -G Ninja -S tests/standalone_runtime -B build-runtime -DDDS_CDR_SOURCE=/local/dds-cdr -DCMAKE_BUILD_TYPE=Release
cmake --build build-runtime
ctest --test-dir build-runtime -V
for i in 1 2 3; do
  taskset -c 2 build-runtime/bench_dynamic_data 10000 > bench-$i.csv 2> bench-$i.stderr
done
# ASan/UBSan: separate build directory, clang++, Debug,
# -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
```
Actual GCC Release and Clang ASan/UBSan each 1/1. Programmatic known FINAL schema; mixed scalar test compares bytes and decoded values, not vendor or full standard certification. Benchmark U32-only 1/16/64 members; each path 15 runs x10k. Summary is median of run-level statistics, max over observed maxima. Per-operation timings include clock overhead; type/instance creation includes destruction; no parser timing. Existing raw set_member_variant type-validation issue reproduced; diagnostic prints observation and validates common encoder rejection. Full archive (not stored in this commit) SHA256 603cbd56dd59c84df78eb08ea88c96a7de8a73312eabce87022e9a0d3fa62db2, includes build/test logs, original failed compiler warning, three CSVs, stderr, environment and source hashes. Source-level scope and limitations in AGENTS. No production code modifications, legacy DSS comparisons or actual UMAA.
