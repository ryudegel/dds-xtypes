# DDS XTypes (redesign)
General-purpose, vendor-neutral standards-first C++17 implementation; namespace dds::xtypes, independent of any DDS product. Legacy code and evidence remain on main (465a1db). No production API or conformance claim yet. The initial independent model target is dds::xtypes_model.

Local verification commands for the post-implementation phase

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


## Current architecture and implementation status

Stage 008 is in progress. The latest scope and remaining work are recorded in [CURRENT_CHECKPOINT.ko.md](CURRENT_CHECKPOINT.ko.md) and [the design change review](design/r2_3/DESIGN_CHANGE_REVIEW.ko.md). The [review disposition](design/r2_3/REVIEW_DISPOSITION_R23.tsv) tracks independent decisions.

The adapter can project supported ordinary native types through OrdinaryTypeInformation::from_native. Closed recursive groups have a separate candidate body API, project_native_closed_group. Registration and endpoint advertisement remain separate. The stage is awaiting implementation completion before execution and independent review.
