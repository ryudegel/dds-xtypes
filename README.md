# DDS XTypes (redesign)
General-purpose, vendor-neutral standards-first C++17 implementation; namespace dds::xtypes, independent of any DDS product. Legacy code and evidence remain on main (465a1db). No production API or conformance claim yet. The initial independent model target is dds::xtypes_model.

Build local tests:
    cmake -S . -B build -DXTYPES_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Release
    cmake --build build
    ctest --test-dir build --output-on-failure

See AGENTS.md, ARCHITECTURE.md, CONFORMANCE_XTYPES_1_3.md and DEVELOPMENT_STATUS.md.

## Windows local verification
Run `verify_windows.cmd` in a pinned source archive. See [Windows guide](docs/WINDOWS_VERIFICATION.md). CMake 3.21+, VS2019/2022 x64. Native Windows validation pending.

## Independent module tests
Configure one or several logical test groups without building unrelated suites:
    cmake -S . -B build-scope -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=scope -DCMAKE_BUILD_TYPE=Release
    cmake --build build-scope
    ctest --test-dir build-scope --output-on-failure
Groups: foundation, graph, scope, arena, scope_binding, annotations. Use a quoted semicolon-separated list for multiple groups; default all. CTest labels support filtering in a full build. These groups do not yet enforce separate library target dependency boundaries.


## Current architecture / resume (2026-12-12)
Start with [RESUME.md](RESUME.md), [AGENTS.md](AGENTS.md), [architecture and execution tracks](docs/development/ARCHITECTURE_EXECUTION.ko.md), and [three-review integrated disposition r2](docs/reviews/R0_34_ARCHITECTURE_REVIEW_CONSOLIDATED_R2.ko.md). The current next gate is T0 Model Contract, not blanket completion of historical Stage 6. The review-driven target is not yet implemented. Verify live WIP HEAD and latest evidence before continuing.
