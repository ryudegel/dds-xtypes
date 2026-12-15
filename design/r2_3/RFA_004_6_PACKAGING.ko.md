# RFA-004-6 단일 제품 소스 아카이브 설치 및 링크 배치 (2026-12-15)

기준 bb2b260690af859ed96eb69aff7f7b4adbd3e7a1, 004-6a ee76729a1440e00487831a3c9293d6273a233916 DCR-414, 004-6b DCR-415.

- 기존 xtypes_dat_objects OBJECT: DAT/COMP_NATIVE 8 CPP. pinned dds-cdr f9363e7a68124da5746da2ca1a2cc6383116c353 CMake 실제 10 CPP OBJECT(direct reuse). XML opt-in 1 CPP. single product xtypes_wire_core STATIC에 각각 한 번 포함; output dds_xtypes, export dds::xtypes. no separate DAT or CDR archive in single mode. standalone no-CDR DAT runtime / standalone CDR wire archive are verification/preview boundaries.
- XTYPES_BUILD_SINGLE_PRODUCT_ARCHIVE remains OFF by default; explicit pinned local source required. Path selection not cryptographic checkout verification; exact pin and clean source independently checked later.
- canonical dds_xtypesConfig.cmake and single archive export. xtypes_product contains all internal and enabled optional public header payload. Each enabled preview component receives same actual artifact/export and payload, no separately compiled DAT. Complete/Traditional/Modern/XML import canonical target. Standalone previews import existing DAT runtime; XML-only standalone builds/installs it.
- manifest transitive closure fixes omitted scope/scope_binding/declaration_model. DAT direct deps foundation/model_ref/type_view explicit. PsmDynamicCodec.hpp installed only when both PSM headers enabled. BindingInterop standalone additive; full product includes it when both enabled.
- static/wire leaf uses LINK_ONLY + staged allowlist + explicit Core includes and C++17, no full model/DAT root via that edge. Link symbol/member selection not yet verified.
- installed_product_consumer fixture uses installed archive only, asserts canonical static target and absence of legacy archive targets; multi-TU DAT identity/stage, isolated static header/real Core KeyHash, optional Traditional/Modern/Complete/XML. Import guard rejects unavailable runtime. Existing fixtures retained.
- Same-prefix packages must come from same build/configuration; clean prefixes for distinct modes. Archive update requires relink. No shared DLL/SO ABI claim. S05-B/WP12 export/visibility/compiler/STL/CRT/version/unchanged executable replacement still OPEN.
- Gate matrix NOT RUN: no-CDR DAT preview independently/both/XML only; single product all flags off/on; component-only and relocated prefix; static/wire isolation and archive symbol map; ABI/update later.
- configure/build/compile/link/test/install/CI/benchmark NOT RUN. independent review PENDING; canonical/main/DynamicType/pinned Core unchanged. quota unavailable.
