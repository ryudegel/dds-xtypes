# DDS XTypes (redesign)

## License / 이용 조건

Copyright (c) 2026-2027 ryudegel. **ryudegel Proprietary License 1.0**.
Personal noncommercial study is permitted. Product integration, commercial
use and redistribution require separate written permission, subject to
the exceptions in [LICENSE](LICENSE). Prior grants remain intact.

개인 비상업 학습을 허용합니다. 제품 편입, 상업적 이용 및 재배포는
라이선스상 예외를 제외하고 사전 서면 허가가 필요합니다.
[한국어](LICENSE.ko.md) · [NOTICE](NOTICE) · [제3자 고지](THIRD_PARTY_NOTICES.md)
General-purpose, vendor-neutral standards-first C++17 implementation; namespace dds::xtypes, independent of any DDS product. Legacy code and evidence remain on main (465a1db). No production API or conformance claim yet. The initial independent model target is dds::xtypes_model.

The [UMAA test archive](tests/umaa/fixtures/6.0-exp/) and its contents are excluded from the repository license. Its [separate terms](tests/umaa/fixtures/6.0-exp/LICENSE) accompany the original archive and must follow it to recipients.

## R2.3 status

[B27 implementation scope](design/r2_3/B27_DCR749.ko.md) is closed for the supported subset. B28 verification is in progress. The [R2.3 release checklist](design/r2_3/RELEASE_READINESS_901.ko.md) tracks the four build configurations, installed SDK tests and remaining release gates. See the [IDL generator installation guide](tools/codegen/README.ko.md). See the [current checkpoint](CURRENT_CHECKPOINT.ko.md), [sample processing design](ARCHITECTURE.md) and [DCR-765–768 changes, rationale and limits](design/r2_3/HOT_PATH_DCR768.ko.md).

The [CDR component design](design/r2_3/CDR_ADAPTER_DCR673.ko.md) assigns the existing 37 wire headers to 11 groups. TypeLookupService now requires the wire library. The public header paths remain available.

B27 tracks 42 contracts across 154 product units (185 physical files). A header and its separately compiled implementations count once. See the [inventory](design/r2_3/B27_PRODUCT_INVENTORY.tsv), [declaration trace](design/r2_3/B27_METHOD_TRACE.tsv) and [audit limits](design/r2_3/B27_DCR671.ko.md). Candidate matches do not establish conformance.

B32 performance acceptance and B33 final review remain on hold. AR-008 PARTIAL / 009b HOLD / product NO-GO.

## Historical command reference (verification runs in GitHub Actions)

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
See [module definitions](cmake/XTypesModules.cmake) and [dependency review](design/r2_3/B25_DCR666.ko.md) for current module boundaries.


## Current architecture and implementation status

See the [source review of 32 AR-008 findings](design/r2_3/B27_AR008.tsv). The latest scope and remaining work are recorded in [CURRENT_CHECKPOINT.ko.md](CURRENT_CHECKPOINT.ko.md) and [the design change review](design/r2_3/DESIGN_CHANGE_REVIEW.ko.md). The [review disposition](design/r2_3/REVIEW_DISPOSITION_R23.tsv) tracks independent decisions.

The adapter can project supported ordinary native types through OrdinaryTypeInformation::from_native. Closed recursive groups have a separate candidate body API, project_native_closed_group. Registration and endpoint advertisement remain separate. Full installation verification and independent release review remain open.
