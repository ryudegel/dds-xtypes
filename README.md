# SMART DDS XTypes (redesign)
New standards-first C++17 implementation. Legacy code and evidence remain on main (465a1db). No production API or conformance claim yet. The initial independent model target is dds::xtypes_model.

Build local tests:
    cmake -S . -B build -DXTYPES_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Release
    cmake --build build
    ctest --test-dir build --output-on-failure

See AGENTS.md, ARCHITECTURE.md, CONFORMANCE_XTYPES_1_3.md and DEVELOPMENT_STATUS.md.

## Windows local verification
Run `verify_windows.cmd` in a pinned source archive. See [Windows guide](docs/WINDOWS_VERIFICATION.md). CMake 3.21+, VS2019/2022 x64. Native Windows validation pending.
