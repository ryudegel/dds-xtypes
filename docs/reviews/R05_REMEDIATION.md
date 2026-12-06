# R0.6 follow-up to independent R0.5 reviews
Baseline 6259560. Claude XT-03 and Gemini XT-R05-006: holder-overflow and default index fixed, exact bit-bound semantics and wire sorted flag pending. Claude XT-06 and Gemini XT-R05-010: logical metadata budgets and array extent planning fixed, full allocation/work/name limits pending. Claude XT-09: mutable builder copy/move prohibited. Previous fixed XT-05/XT-R05-011 and XT-04/XT-R05-001 scoped results retained. Remaining items not closed; original reviewer reports remain historical evidence, new reviewer re-execution not performed.
Reference https://www.omg.org/spec/DDS-XTypes/1.3/PDF Table 32 p122 screenshot successfully inspected, Table 9 and 7.3.1.2.1.10 text; https://issues.omg.org/issues/DDSXTY14-179. No full conformance or 1.4 adoption. See DEVELOPMENT_STATUS.md for actual tested results and exact blobs. Windows response pending.

## R0.7
Gemini XT-R05-003 partially resolved: internal metadata and external storage dependency checks with regressions. Wire flags, annotation scopes, runtime handling and remaining applicability validation open. Owner reports Gemini Windows execution unavailable; retain native Windows gate, do not stop unrelated Linux development. See DEVELOPMENT_STATUS.md for local results and tested hashes.

## R0.8
Gemini XT-R05-008/009 and Claude XT-11 partial remediation: UTF-8/NUL and name bounds, local duplicate name checks, NameHash byte interface, static MD5 tables. Reserved policy and lexical/scope/canonical identity remain pending. Owner requests final full independent Gemini/Claude review only at overall implementation completion; no intermediate external review submission. Continue internal checks and verified fixes.
