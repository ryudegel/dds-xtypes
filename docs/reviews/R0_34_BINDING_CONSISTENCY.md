# R0.34 binding consistency parity and public API closure ledger

## R0.34 binding consistency parity and scoped enumerated equality (2026-12-09)
- Parent WIP f99a71fdbb21e460392d46f0a1df36c26c6e1439; stable remains 664f4510a8510328a01d97d00143ac30fa4c05ea. Verified all 131 parent build inputs against manifest ed65da484310731b7c9a65cffd85f88834da6f26; reused both compiler configurations. Four implementation headers and two test files changed.
- Scoped evaluated extensibility::FINAL and ::extensibility::FINAL occurrences now participate in verified Enum/Bitmask equality; existing parser already accepts these scopes. Retained lexical spelling still participates in descriptor equality. No omitted @extensibility value invented (catalog requires argument). Shared check_member_descriptor_properties now drives both binding assessments and actual add_member: definite invalid options win over unsupported projections; optional explicit nonempty default rejected, unsupported enumerated construction defaults remain unsupported, reserved union discriminator name rejected, derived structure cannot introduce a key. Existing graph validation and transactions remain authoritative.
- Supplied XTypes 1.3 formal/2020-02-04, SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae, §§7.2.2.4.4.6 (derived keys), 7.5.2.6/.7/.8, Table 50/53/55, Annex C pp294–299 reviewed in extracted text. The default restriction is the existing native model contract; the discriminator reserved-name and unsupported enumerated default policies match current graph/constructor contracts. Local assessment is not proof of all owner-dependent consistency or successful publication.
- Actual GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan: both focused 2/2 CTest, followed by complete selected dynamic_type module 24/24 each, final Ninja no work. 22 remaining incremental tasks per compiler after focused targets, including affected independent header checks. First GCC compile caught a duplicate local test variable; fixed before final successful run. No sanitizer diagnostics. Exact six changed remote blobs match local compiled bytes; candidate manifest 131 entries, Git blob 61453c62a8933057cc718f59ab5c72c8883e4702. No new all-repository 85-test, Windows, vendor or independent review claim.
- Owner requested completion through item 4. Stage 6 remains OPEN, not a completed public API. DDS-PSM-Cxx 1.0 formal/2013-11-01 §2.2 defines normative C++ headers and symbols. Official ptc/12-10-03 and ptc/12-10-04 archives still inaccessible in current runtime (official web open/download, alternate doc URLs, local DNS and available library search attempted). Do not use vendor API as normative or release candidate detail headers as standard. Annex C factory operations create_type_w_type_object / create_type_w_uri / create_type_w_document depend on TypeObject and frontends; record as unimplemented rather than pretend complete. Public allowlist, exact mappings and consumer integration remain open. Detailed four-item acceptance and operation ledger: docs/reviews/R0_34_BINDING_CONSISTENCY.md. Preserve no main/stable/CDR/Actions/paid changes and do not promote DynamicData.

## Exact current four-item closure status

| Existing owner item | Verified implementation | Remaining acceptance |
| --- | --- | --- |
| 1. General Enum/Bitmask equality | Implicit and retained supported explicit values/positions/bounds/defaults/ignore names/extensibility, scoped lexical occurrences, copies, owner/member comparisons, both internal adapters | General ANY contextual type, source provenance not reconstructible from resolved-only metadata, other annotations and all standard descriptor properties. Retain Unsupported for uncertain projections. |
| 2. TypeDescriptor and MemberDescriptor consistency | Kind/property/option local checks, type links, literals, aggregate insertion context, inherited extensibility and key restrictions, shared add/check validation | Canonical collection names (Table 7 implicit, exact spelling not established), remaining contextual checks including enum first member without valid self-reference, unsupported annotation/default forms, Annex C/Table discrepancies. |
| 3. Traditional C++ public standard API | Internal shared_ptr/status/out adapter; common implementation and tests | Exact Traditional IDL mapping and public types, ownership/nil/_var conventions where applicable, standard return codes and signatures, explicit header/export allowlist, public consumer tests. |
| 4. Modern C++ public standard API and integration | Internal Reference/Value wrappers, exceptions and cross-binding regression | Exact normative C++ PSM headers/symbols and lifecycle, value/reference mapping, API surface, installed consumer tests and full repository integration. |

None of the four is closed. No claim that native candidate functions are normative public signatures. No unverified percentage.

## DynamicType Annex C operation inventory (internal candidate level)
Source XTypes 1.3 Annex C printed pp292–299; Table 50, 53, 54, 55; §§7.5.2.1–9. Annex C has extra flags compared with Tables 50/53 and UnionCaseLabelSeq uses long while Table 53 describes Int64; retain internal wider representation and do not silently narrow a public API. The PSM dates from 2013, so later 1.3 additions require explicit mapping decisions; a vendor's API is not an automatic normative source.

| Interface/operation family | Internal candidate | Public closure blocker |
| --- | --- | --- |
| DynamicTypeBuilderFactory get_instance/delete_instance/delete_type | stateless singleton and reference release, tested | exact normative lifetime/return interface |
| get_primitive_type/create_type/create_type_copy | native handles and descriptor projection | type kinds and exact mapped signatures; remaining descriptor constraints |
| create_string_type/create_wstring_type/create_sequence_type/create_array_type/create_map_type/create_bitmask_type | common factory paths with supported limits | implicit names, full legal keys and flags, public signatures |
| create_type_w_type_object | absent | later TypeObject decoder/model integration |
| create_type_w_uri/create_type_w_document | absent | later IDL/XML/etc frontend, source provider and include-path contracts |
| DynamicType / Builder get_descriptor/get_kind/get_name | candidate | exact fields, mapping and implicit names |
| get_member/get_member_by_name/get_member_by_index/get_all_members/get_all_members_by_name/get_member_count | candidate with snapshot/weak-live handles | normative reference and mapping, unsupported kinds |
| get_annotation/get_annotation_count, get_verbatim_text/get_verbatim_text_count (where specified) | retained metadata projection | generic ANY and unprojected annotations |
| equals (types, builders, members) | supported projection plus Unknown/Unsupported | complete relevant properties/provenance |
| Builder add_member/apply_annotation/build | candidate on one TypeArena | enum bootstrap and unresolved applicability; public signatures |
| DynamicTypeMember get_descriptor/get_name/get_id | candidate | exact public sentinel, value/ownership, member context |
| AnnotationDescriptor type/get_value/get_all_value/set_value/copy_from/equals/is_consistent | candidate (check_subset, not final is_consistent) | generic contextual ANY, exact property/ref mapping |
| TypeDescriptor/MemberDescriptor copy_from/equals/is_consistent | candidate (check_subset) | complete properties and exact public mapping |
| VerbatimTextDescriptor copy_from/equals/is_consistent | candidate subset | full normative/public extension policy |

## Exact missing reference access
- https://www.omg.org/spec/DDS-PSM-Cxx/1.0/PDF (formal/2013-11-01), text accessible; screenshot attempted but unavailable.
- https://www.omg.org/spec/DDS-PSM-Cxx/20121110/sources (ptc/12-10-03) — open/download failed.
- https://www.omg.org/spec/DDS-PSM-Cxx/20121110/api-documentation (ptc/12-10-04) — open failed.
- Alternative OMG document endpoints unavailable; no matching uploaded archive found. Required headers/symbols cannot be declared exact without reading actual archives. Owner can supply unmodified official archives; then pin checksum and audit signatures. Do not substitute the 1.4 beta or vendor extensions. Do not block independent implementation of other validated semantics merely because the archives are missing.

## Actual tests and reproducibility
Existing isolated configurations and caches retained. GCC first focused attempt failed compilation due duplicate local variable name in new test; fixed, resumed, final focused both 2/2. Complete selected dynamic_type builds/test executed subsequently. Both 24/24 PASS, including 23 executable tests and module contract. No sanitizer diagnostics. The affected independent headers were rebuilt (not a new clean independent header sweep). GCC CTest 0.21s; Clang 6.58s; not benchmarks. Final Ninja dry-run no work.

```sh
cmake --build build-gcc --target enumerated_binding_test binding_mapping_test -j2
ctest --test-dir build-gcc -R '^(enumerated_binding_test|binding_mapping_test)$' --output-on-failure
cmake --build build-clang --target enumerated_binding_test binding_mapping_test -j1
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build-clang -R '^(enumerated_binding_test|binding_mapping_test)$' --output-on-failure
cmake --build build-gcc -j2
ctest --test-dir build-gcc --output-on-failure
cmake --build build-clang -j1
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build-clang --output-on-failure
ninja -C build-gcc -n
ninja -C build-clang -n
```
Both configurations XTYPES_BUILD_TESTS=ON, XTYPES_TEST_MODULES=dynamic_type, GCC Release and Clang Debug with -g0 -fsanitize=address,undefined -fno-omit-frame-pointer. Strict existing warning flags. Log SHA256:
- GCC resumed focused build f1d8894dfbfb88641761c2f1d9f5bbbbabe74fd008c0b6e4d7c0733c61d45eaf
- GCC focused test 922b08c300127133b6c065f2b5d4f3b72b55bad4a73c79d2f3e62d88cbb6605d
- GCC full module build 363c9f51e2945699aadcc48ef2c233b2bbed9129744d73e7ef88e33bd1fb5ba2
- GCC full module test 7f0ec50cd385aa77a53c4fe80f1b20bbd37134a2ba95d02488a8a8115ef8cf9a
- Clang focused build a5b89162e8a18cf3b8d2dc1b22298336b14a901e5e27262ca1dc8d6d8676e000
- Clang focused test 9d4da66ab9521202ee64d4571649aa209f032be43df5697fd64adb3464eb93f0
- Clang full module build 931721a2c54f5534a667f0fef3bd285e55853ad1dc107160d0134d57e255ee74
- Clang full module test cafaf7021b5b8536f14573ec10b9f854d4bedc4df12ab5bf395916c22859e781
Last all-repository 85-test baseline remains bd6db70. Exact tested manifest: R0_34_BINDING_CONSISTENCY_SOURCE_GIT_BLOBS.txt, 131 paths, six changed. No public installed API, full stage, performance, native Windows, vendor or independent-review acceptance claim.
