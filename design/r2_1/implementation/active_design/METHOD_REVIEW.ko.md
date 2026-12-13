# I05-B — function-level failure / authority review

Basis `48cfe9cf4cebe50a919e50a37f60f30466160b26`. 334 active Status-returning non-friend declaration records, 5 friend declarations excluded (duplicate access declarations), GEN excluded. Exact source text and block-relative line, lexical class owner, header/evidence blob. Candidate family contracts plus explicit exceptions; not AST, full method inventory, implemented methods or normative PSM mapping. No product source reread of 70 prior-only paths. Constructors, non-Status queries/cleanup, inherited implementation, public Annex C/Modern API and exact overload-specific validation remain separate.

| responsibility | Status declaration records |
|---|---:|
| COMMON | 10 |
| MDL | 1 |
| VIEW | 1 |
| BLD_CORE | 2 |
| DAT | 85 |
| TOBJ_PROJECT | 2 |
| TW | 12 |
| TYPEID | 16 |
| TOBJ_IMPORT | 1 |
| WIRE_SCHEMA | 1 |
| SCHEMA_NATIVE | 1 |
| SCHEMA_EVIDENCE | 1 |
| COMP_NATIVE | 6 |
| COMP_EVIDENCE | 4 |
| IR | 2 |
| SIZE | 4 |
| DYN | 13 |
| STAT | 9 |
| FRONT_SPI | 6 |
| FRONT_IDL | 2 |
| FRONT_XML | 2 |
| TXT | 2 |
| API_COMMON | 22 |
| API_TRAD | 2 |
| API_MODERN | 2 |
| API_INTEROP | 2 |
| API_INTEROP_FULL | 1 |
| API_TRAD_FULL | 6 |
| API_MODERN_FULL | 6 |
| LOOK | 18 |
| REGISTRY | 9 |
| SUP_COMMON | 16 |
| SUP_STATIC | 22 |
| SUP_DYNAMIC | 25 |
| SUP_CONVERT | 2 |
| MATCH | 2 |
| DDS_COMPOSE | 16 |

[Method contract ledger](METHOD_FAILURE_CONTRACTS.tsv), [findings](INTEGRATION_FINDINGS.tsv), [A01–A15](RESIDUAL_DESIGN_R21.tsv). I05B-01 Q06 corrected based on resource contract; prefix consumed unchanged, direct encode written=0 exception. 7 further contract/evidence risks open; not runtime bugs established. No compile/test/CI; D1 NO-GO.
