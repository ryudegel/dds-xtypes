# Claude R0.5 independent review disposition — 2026-12-06
Reviewed commit ded3b5e21e783ad0b2aaf143a481c88f8c614db1. Original owner-supplied files: 클르드xtypes-r05-independent-review.md and 클로드xtypes-r05-review-attachments.zip. Attachments ZIP CRC verified; all 10 source/build blobs in supplied R0.5 source ZIP match its manifest and reviewed Git baseline. Claude verdict CONDITIONAL GO restricted to internal model/graph skeleton, not release approval. Claude reports GCC13.3 Release and GCC ASan/UBSan 4/4, 20,941 MD5 comparisons, 30,000 graph comparisons, 3M nodes and 27 injected allocation failures; no PDF comparison, Clang/CMake/MSVC or vendor execution. These are reviewer-reported results, not our reruns.
Our actual GCC14.2 CMake Release and Clang17 Debug ASan/UBSan leak detection baseline 4/4 each. Ran Claude probe.cpp on baseline; enum out-of-range, alias/sequence and collection-only cycles, unchecked array extent and key behavior reproduced. Ran inheritance sections of Claude perf.cpp before/after. No external publication.
| Finding | Disposition |
|---|---|
| XT-01 P0 conditional | Normative allegation rejected. OMG DDS-XTypes 1.3 formal/20-02-04 7.3.1.2.1.1 printed p78 explicitly LE and mask 0x0FFFFFFF, official KAT color=0x0FA5DD70 and shapesize=0x047790DA exactly match. Pinned Cyclone DDS 0.10.5 commit 2cdd114cbd18340c606573b4cc8dc20cc161ec5a src/idl/src/hashid.c blob acb9859f18a991eaf06e3b020ba3183e1095312e source also LE. No runtime vendor comparison; keep that gate open. NameHash octet array separate from numeric ID in later full MD5 API. |
| XT-02 P1 | Confirmed standard text conflict: 7.2.2.4.4.4.4 old application ceiling 0x0FFFBFFF vs 7.3.1.2.1.1 28-bit hash. OMG DDSXTY14-8 removes stale sentence in 1.4b1. Current strict 1.3 implementation remains for now; explicit policy for full-28-bit hash/received IDs vs declared IDs needs approval/design and wire validation; no silent beta adoption. |
| XT-03 P1 | Reproduced. Default literal is first unless explicit @default_literal (Table 9, 7.3.1.2.1.10). 7.4.1.1.3.1 Table 32 requires signed 8/16/32-bit wire holder; reject values that cannot fit at minimum, investigate narrower bit_bound meaning and vendor differences. Fix pending. |
| XT-04 P1 | Reproduced collection-only cycles. Validate cycles that do not pass through named aggregate, including cycles within a larger SCC that bypass the aggregate. Distinguish IDL forward declarations, optional/external and finite value semantics. Fix pending. |
| XT-05 P1 | Fixed repeated ancestor walk using iterative forest traversal, cached base alias endpoints and active member IDs/name views. Expected near-linear on ordinary hashes; no worst-case string-hash/alias-map budget claim. Tests and benchmark below. |
| XT-06 P1 | Confirmed design gap; per-field and cumulative size/work limits, checked extent planning, freeze-copy and input allocation boundaries pending. Array extent overflow is a local storage issue not automatic rejection of a normative type definition. 2M-literal case not rerun. |
| XT-07 P2 | Migration parity coverage pending. |
| XT-08 P2 | Key implies must-understand and not optional confirmed 7.2.2.4.4.4.8, sequences permitted, map not permitted; effective flags are caller responsibility at current internal layer. Derived key rule and nested-key constraints need full audit; no changes yet. |
| XT-09 P3 | Builder moved-from state policy pending. |
| XT-10 P2/P3 | Retire legacy TypeNode after parity tests; no deep crash rerun. |
| XT-11 P3 | Sequential follows previous declared ID including last base member, confirmed 7.3.1.2.1.1. Other NameHash/type identity, name lexical rules, MD5 constant layout follow-up. |
## XT-05 actual local change and verification
GCC14.2 Release 4/4 (0.03s), Clang17 Debug ASan/UBSan detect_leaks=1 4/4 (0.48s). Added sibling reuse, forward/alias base and depth-4000 valid/collision tests. Tested production blob 8d38bc2c3257e59467c43bb0f7e0a2b6951e27a0, test blob 33a2c4d6e4fcaf8327883003cfd49d4912d46ca7. Same environment, GCC -O2 Claude perf.cpp inheritance-only sections, one run each:
| depth | baseline ms | candidate ms |
|---:|---:|---:|
|500|12.9005|0.170186|
|1000|55.8301|0.296426|
|2000|210.413|0.581375|
|4000|935.972|1.0414|
|8000|4191.63|2.03169|
Minimum validation_steps depth 100: 10100 -> 501; depth 200: 40200 -> 1001. Synthetic timing only, not full product performance or worst-case guarantee. No randomized inheritance oracle or native Windows. Remaining P1 gates before dependent functionality. No vendor SDK test, Actions, paid services, CDR/DSS modifications. OMG PDF page screenshot unavailable; text verified. References: https://www.omg.org/spec/DDS-XTypes/1.3/PDF ; https://issues.omg.org/issues/DDSXTY14-8 .
