# DCR-014 — 클래스별 이관 설계 및 실제 경계 충돌 수정

기준 0db74a5dee6a65c41b5d2719d3eb4cd54125a63d. 41 logical nodes/93 edges (CDR 포함), DAG/negative closure 검사 완료. 제품 소스 수정 없음. [CLASS_MIGRATION.tsv](audit/CLASS_MIGRATION.tsv) 기존 382개 레코드 각각에 owner/disposition/new target/reason/acceptance/evidence 추가. [SOURCE_MIGRATION.tsv](audit/SOURCE_MIGRATION.tsv) 104개 파일별 소유자 및 0-class 자유함수 파일 12개도 분류. 레코드는 클래스/struct/중첩 선언의 기존 inventory이며 유일 제품 클래스 수라고 주장하지 않음. 55 draft records are historical, not installed. 140 rows in 14 directly inspected source files; remaining rows are inventory-based candidate routing, not individual semantic verification. No parity PASS, no deletion.

## 실제 source에서 확인한 설계 경계
- TypeArena.hpp contains TypeArenaBuilder with 48 inventoried methods. BLD_CORE extracts builder, graph validation and publish; MDL keeps TypeArena immutable, specs and declaration metadata; friend forward declaration does not import BLD_CORE. Existing API alias stable. Builder validation, ArenaLimits and self/mutual recursive legality are preserved; no graph authority duplication.
- TypeView.hpp has StructureSlotLayout, StructureSampleIndexView, ArrayIndexLayout, VariableCollectionIndexLayout. These go DAT (including typed MemberId/index/slot wrappers); VIEW retains immutable type/member/descriptor reflection. AnnotationDescriptorCore owns editable value copy, not mutable arena. FixedScalarKeyLayout currently references StructureSlotLayout; migrate its type-only semantic projection to IR, actual slot binding to DYN. No DAT dependency in IR/GEN.
- TypeObjectImport.hpp holds wire DTO and CompleteObjectImport; move pure DTO to TOBJ_DTO and importer to TOBJ_IMPORT. MinimalTypeObject.hpp holds wire DTOs, MinimalProjection, dependency validator, equivalence and assignability. Move pure Complete-to-Minimal identity projection/validation to TYPEID; SCHEMA_EVIDENCE/COMP_EVIDENCE and COMP_NATIVE share assignability. Native projection delegates pure identity conversion (next DCR contract sync). Preserve source witnesses separately.
- ScalarSample/StructureScalarSample limited Boolean/Int32 storage → DAT generalized sample/loan/staging; preserve wrappers until old/new parity, explicitly review difference in owner destruction behavior. No change to old code in design phase.
- KeyHash.hpp has no class but existing finish_key_hash and MemberId.hpp MD5. COMMON owns single digest_md5 and finish_key_hash, no model dependency; native TypeObject truncated digest and key digest share algorithm, distinct typed outputs. Unknown fails, finite max <=16 inline zero fill, else known >16/unbounded MD5; reject sample bytes larger than proven max; byte budget checked. SIZE owns proof, COMMON finalizes bytes. STAT/SUP_STATIC remain independent.
- ExternalTypeSource.hpp global slot is a coupling risk. FRONT_SPI owns explicit provider/ParseLimits; API_TRAD_FULL/API_MODERN_FULL inject owning provider, caller resolver, operation budget. TypeProvider moves to API_MODERN_FULL. Existing public factory ABI decisions in S05; preserve old convenience calls only via explicit configured context, no hidden loader slot. BLD_SCOPE not dependent on frontend.
- BindingInterop.hpp includes both facades. API_INTEROP owns conversion; VerifiedCompleteType currently includes BindingInterop and CompleteXcdr2. Add optional API_INTEROP_FULL (not core runtime) for verified receive/import then explicit PSM conversion; SUP_DYNAMIC remains PSM-free. New logical module chosen to keep basic interop independent of TypeObject import and transport. Old verified receive_projected source witness semantics must be separately preserved in compatibility wrapper; current candidate receive is evidence-based new entry, not a silent signature replacement.
- Modern PSM source archive: prior 17 referred to top-level xtypes headers only. 10 additional detail/*.hpp files inspected in supplied ptc-12-10-03.tar.gz: Annotation, CollectionTypes, DynamicData, DynamicType, MemberType, PrimitiveTypes, StructType, TypeProvider, UnionCase, UnionType. Mostly placeholder delegate classes or forward declarations; PrimitiveTypes defines traits. 27 total xtypes header members (17 public +10 detail). Do not mistake stubs for finished native implementations; retain archive defect ledger and API-doc exact audit.

## Source evidence
- `include/dds/xtypes/detail/TypeArena.hpp` — `bc21521dca05ca79eb696180e85ba94bb76a78d3`
- `include/dds/xtypes/detail/TypeView.hpp` — `4a939567eb27ffcf89b1645f1d41b32ecc8ac495`
- `include/dds/xtypes/detail/TypeObjectImport.hpp` — `611353e1b6a3bd88472e931bc39bbedb4831ec54`
- `include/dds/xtypes/detail/MinimalTypeObject.hpp` — `dd81b9d104164881b78d88ad8a5ef401738d6435`
- `include/dds/xtypes/detail/BindingMapping.hpp` — `ce3990ab3a561b27b174f9fc237a17d891fda11c`
- `include/dds/xtypes/detail/StructureScalarSample.hpp` — `795c7da578fc42bae8106dbd07c524ddb8347dd4`
- `include/dds/xtypes/detail/ScalarSample.hpp` — `b1c8f2cc309b1b6911aba9a3dd2a2d610504c17e`
- `include/dds/xtypes/detail/ExternalTypeSource.hpp` — `7b3bdd454b05659c26fb256966fd4db2aa8d1c6d`
- `include/dds/xtypes/detail/KeyHash.hpp` — `d5b971c2a6c16c267c884402f4cb300c0be96592`
- `include/dds/xtypes/detail/BindingFacade.hpp` — `e14b4a2fded3225a3d29a4a638fa1fe1d72e7b47`
- `include/dds/xtypes/extensions/BindingInterop.hpp` — `f43cdb86780fa5073662fa585aa91bcc698801da`
- `include/dds/core/xtypes/TypeProvider.hpp` — `6b986a675d984041b15f6b7b4db38cbd430188eb`
- `adapters/dds_cdr/include/dds/xtypes/extensions/CompleteTypeObjectBinding.hpp` — `c9bbb680ef3e1dc5abb0b2882081e4ea93087062`
- `include/dds/xtypes/detail/FixedScalarKeyLayout.hpp` — `4fe867f8e8b7a819ad637b378f968b8c8162dd05`

## Remaining
Owner route candidate coverage 382/382, source 104/104, not complete per-method semantic audit. Exact declaration contract synchronization for pure TYPEID minimal projection and old verified receive facade, legacy ABI decisions, complete final diagram generation and raw review original checks remain. Design only, D1 No-Go. 
