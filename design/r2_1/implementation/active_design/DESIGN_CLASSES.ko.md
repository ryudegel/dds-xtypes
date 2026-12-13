# I02 — Current design declaration and class diagrams

Basis `1eaf3d2a62c90a266e13f57cf403e81594e6b32e`. [Header agreement](HEADER_AGREEMENT.tsv): 42/42 namespace declaration bodies directly compared with CONTRACTS.md, same header blobs verified against exact Git tree. 41 active responsibilities (40 internal + pinned CDR), 87 direct edges, 11 management modules; closure recomputed and all matched. GEN one historical host contract retained separately. This is design-only.

[Declaration index](CLASS_DECLARATIONS.tsv) 313 records (struct 197, enum class 62, class 41, retained_reference 13), not class count of production. [Relationship index](CLASS_RELATIONS.tsv) 656 relations: TEXT_TYPE_REFERENCE_CANDIDATE 633, NESTED_DECLARATION 19, EXPLICIT_BASE 4. [Ambiguous names](AMBIGUOUS_REFERENCES.tsv) 17 lexical candidates are not resolved by guessing. Character offsets are within each manifest responsibility block. Exact full body including fields, methods, free functions, aliases and forward declarations in each module file; declaration parser does not claim full C++ AST/overload inventory. DOT sources are not rendered/validated by Graphviz in this run. Mermaid class diagrams show local nested/base relations; full group DOT includes lexical type-reference candidates. No inferred aggregation or ownership from a textual mention.

| 관리 모듈 | 논리 책임 | 선언 기록 | 클래스·함수 계약 | 클래스 관계도 |
|---|---:|---:|---|---|
| Common | 1 | 33 | [설계](modules/Common.ko.md) | [DOT](diagrams/Common.dot) |
| TypeModel | 3 | 11 | [설계](modules/TypeModel.ko.md) | [DOT](diagrams/TypeModel.dot) |
| TypeBuilder | 2 | 4 | [설계](modules/TypeBuilder.ko.md) | [DOT](diagrams/TypeBuilder.dot) |
| DynamicData | 1 | 37 | [설계](modules/DynamicData.ko.md) | [DOT](diagrams/DynamicData.dot) |
| TypeObject | 5 | 79 | [설계](modules/TypeObject.ko.md) | [DOT](diagrams/TypeObject.dot) |
| TypeCompatibility | 5 | 30 | [설계](modules/TypeCompatibility.ko.md) | [DOT](diagrams/TypeCompatibility.dot) |
| Serialization | 5 | 33 | [설계](modules/Serialization.ko.md) | [DOT](diagrams/Serialization.dot) |
| TypeParser | 3 | 12 | [설계](modules/TypeParser.ko.md) | [DOT](diagrams/TypeParser.dot) |
| LanguageBinding | 7 | 20 | [설계](modules/LanguageBinding.ko.md) | [DOT](diagrams/LanguageBinding.dot) |
| TypeDiscovery | 3 | 33 | [설계](modules/TypeDiscovery.ko.md) | [DOT](diagrams/TypeDiscovery.dot) |
| TypeSupport | 5 | 21 | [설계](modules/TypeSupport.ko.md) | [DOT](diagrams/TypeSupport.dot) |

[Runtime module DAG](diagrams/runtime_modules.dot), [deferred host](DEFERRED_GEN.ko.md), [source index and gaps](README.ko.md). Previous review candidate/final artifacts are historical. No product code, CMake, compiler/tests/CI. G1–G7, actual DDS ABI and standard evidence remain open. Next I03 sequence/state diagrams and cross-contract consistency, I04 review trace 65+18 and remaining gates. D1 NO-GO.
