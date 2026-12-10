# Stage 6 independent review disposition — first remediation batch

Baseline: 4f35b259f699f755131b460e33f75162e9dad4a3; archive SHA256 5c6cea7b2d6012fc380918ce378daae082412884ec6cc44ec1fcd8f83ba51f69; original tree c72611aae0c83f83381c32477df4b1a15d4dfa4f reconstructed exactly. User supplied Gemini final static audit of 170/170 build inputs (no reviewer execution), conformance audit, Claude partial review and reproduction/patch. Reviewer severities are not automatic engineering acceptance. No external submission.

| ID | Disposition at this checkpoint |
|---|---|
| DEF-01/02 | Open: distinguish standard SCC dependency graph from plain identifier projection; verify vendor/standard singleton cycle contract (VAL-01). |
| DEF-03 | Corrected decoded primitive import: DDS-XTypes 1.3 Table 29/printed Annex B pp.108/261; DDSXTY14-52 standalone IDL omission; no 1.4 adoption. |
| DEF-04 | Open: distinguish temporary zero-hash, actual wire and decoded/verified import boundary. |
| DEF-05 | Open: canonical generation versus receiver acceptance, including bound zero. |
| DEF-06 | Open: anonymous SCC canonical naming and ordering; remaining Complete/Minimal/wire/hash are implementation gaps, not one defect. |
| DEF-07 | Corrected invalid_argument for undefined discriminator SCC slot, independently reproduced by Claude. Duplicate labels already rejected by native graph validation; no redundant early check added. |
| DEF-08 | Open: split PSM internal headers and validate module dependency/installation closure, not just remove header entries. |
| DEF-09 | Open: definite standard property mismatch vs unknown provenance. |
| DEF-10 | Corrected decoded names: leading ASCII alpha in each scoped component, consistent with descriptor identifier grammar; IDL escape prefix is not the identifier (Annex E footnote 9). |
| DEF-11 | Corrected preview const MapType access; exact historical PSM signature still VAL-04, no final ABI claim. |
| DEF-12 | Reclassified pending VAL-02: printed Annex A pp.247–253 has memberDecl without id, structMemberDecl adds id, unionMemberDecl extends memberDecl only. Direct union id attribute is not demonstrated normative; generic annotate/@id path separately incomplete. Machine-readable XSD access failed. Do not silently add extension. |
| DEF-13 | Open: libxml2 older-version main-thread initialization contract; race not reproduced. |
| DEF-14 | Corrected unfinished enum bound setting; empty/out-of-holder enum publication remains rejected, frozen prior snapshot retained. |
| DEF-15 | Partial mitigation: optional lexical rendering length_error yields unknown lexical provenance; typed lowering still validates exact value and budgets. Regression min subnormal, explicit 1M work budget. Binary128 formatter optimization remains open. |
| DEF-16 | Open: self-contained installed consumer tests. |
| DEF-17 | Partial: current checkpoint supersedes stale historical 1.3 primitive policy; full conformance table and duplicate history cleanup open. |

VAL-01/02/03/04/05 remain open. No vendor compatibility or full conformance claim. Primary PDF extracted text checked for Table 29, Annex B and Annex A; screenshot service failed. OMG issue https://issues.omg.org/issues/DDSXTY14-52. Normative XSD file https://www.omg.org/spec/DDS-XTypes/20190301/dds-xtypes_type_definition.xsd could not be retrieved. libxml2 https://gnome.pages.gitlab.gnome.org/libxml2/html/parser_8h.html recommends early initialization for older versions.

## Actual execution
GCC 14.2.0, Clang 17.0.0, Linux. Direct individual compile and execute (not CMake/CTest): tests/type_object_import_test.cpp, public_api_tests/psm2012_consumer.cpp, tests/builtin_application_test.cpp. Each compiler 3/3 pass. Flags: -std=c++17 -O0 -g0 -Wall -Wextra -Wpedantic -Wshadow -Werror -Iinclude -Itests. Clang additionally -fsanitize=address,undefined -fno-omit-frame-pointer; ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1. No sanitizer report in these three processes. Initial builtin test failed due to test fixture ArenaLimits{} (zero nodes/work), corrected to explicit graph/step bounds and reran successfully. No full CTest, installation regression, Windows, TSan, vendor, wire/hash or benchmark execution. Full independent review of modified candidate not yet performed.
