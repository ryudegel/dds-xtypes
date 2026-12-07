# Initial conformance trace (not certification)
Reference: https://www.omg.org/spec/DDS-XTypes/1.3/PDF (formal/2020-02-04).
Annex B machine-readable: https://www.omg.org/spec/DDS-XTypes/20190301/dds-xtypes_typeobject.idl
| Requirement | Status/evidence |
|---|---|
| 7.2.2.2 primitive type categories; Annex B kind codes | Partial: internal 15 primitive kind tags, all 256 octet values classified in model_test. No values/wire yet. |
| 7.2.2.3 / string type model (verify exact subclause) | Partial: narrow/wide and bound metadata; alias character element, encoding and bounds semantics not implemented. |
| 7.2.2.4 constructed types | Partial: sequence/array element and dimension metadata; zero array dimension rejected. R0.2 adds alias, map, enum and bitmask partial metadata; bitset, annotations, structure, union, recursive graph and collection flags pending. |
| 7.2.3 extensibility, 7.2.4 compatibility | Not implemented. |
| 7.3.4 TypeObject; Annex B | Not implemented. |
| 7.4 wire encoding | Not integrated; use dds-cdr, no duplicate. |
| 7.5.2 / Annex C dynamic binding | Not implemented. |
| IDL/XML/JSON and DDS integration | Not implemented. |
OMG issue https://issues.omg.org/issues/DDSXTY14-52: published 1.3 PDF Annex B/C has TK_INT8=0x0C and TK_UINT8=0x0D, missing from standalone machine-readable file. Follow 1.3 PDF values and record discrepancy; no wholesale beta adoption. PDF text inspected; page screenshot service failed. Recheck before full normative audit.
Fast DDS public Dynamic Language Binding documentation (https://fast-dds.docs.eprosima.com/en/latest/fastdds/xtypes/language_binding.html) compared at documentation level; no pinned vendor source audit, imported code or vendor execution yet.

## R0.2 requirements
- 7.2.2.4.1.1: nonempty Enum, unique literal names and Int32 values, preserve declaration order. 7.3.1.2.1.5: bit_bound 1..32; implicit value generation and value range relative to bound/holder not implemented. Default annotation marker stored, implicit default semantics pending. FINAL/APPENDABLE only (Fig.11/12).
- 7.2.2.4.1.2: Bitmask bound 1..64, sparse named positions, duplicate names/positions rejected. 7.3.1.2.1.6: implicit positions/default bound handled by future parser, no data value semantics.
- 7.2.2.4.2: alias name and base identity retained; acyclic base resolution; normative equality/annotations pending.
- 7.2.2.4.3 Table 7: Map key/value types and bound; portable integer/string keys including aliases supported. Other keys have undefined portability and are deliberately not implemented. No runtime map uniqueness or collection wire support.
- Annex B kind tags: alias 0x30, enum 0x40, bitmask 0x41, map 0x62 checked against machine-readable IDL. No TypeObject implementation.
All are partial internal model evidence, not conformance of public binding. PDF text pp.32–39 and 79–80 inspected; screenshot access failed.

## R0.3 recursion infrastructure
Generic graph partition/cycle checks are tested independently against transitive closure on all 512 directed graphs with 3 vertices (including self-edges), and 100000 vertices with indirect back-edge. This does not certify DDS recursive type legality or TypeObject SCC identifiers; member annotations, type validation, canonical ordering and serialization remain open. See https://issues.omg.org/issues/DDSXTY12-147 for recursive TypeObject rationale. The 1.3 union discriminator ID ambiguity and subsequent 1.4 beta clarification (https://issues.omg.org/issues/DDSXTY13-86 and https://issues.omg.org/issues/DDSXTY14-74) require explicit profile review before implementing Union binding. No new PDF-based normative claims in this checkpoint.

## R0.4 aggregate metadata
Reviewed DDS-XTypes 1.3 7.2.2.4.4.1–.4 and .6–.8, 7.2.2.4.5 (PDF printed pages 43–48). Explicit application MemberId 0..0x0FFFBFFF, local unique member names/IDs, declaration order, resolved flags, key implies must-understand and not optional, no new key fields on derived structures, equal effective extensibility and ancestor collisions implemented for structures. Base unspecified extensibility resolution is caller-owned at present. Full key type admissibility, namespace/name grammar, autoid/hashid, default values, collection flags, recursive legality, Union and TypeObject pending. Actual arena test covers selected valid and invalid cases; not exhaustive parity with R0.2 or standard. PDF page screenshot failed; text used. No new vendor audit or runtime verification.

## R0.5 member ID helper
7.2.2.4.4.4–.5 and 7.3.1.2.1.1: explicit id/hashid mutually exclusive; explicit takes precedence; sequential uses previous declared ID including last inherited member (not max), starts at zero; hash first four bytes MD5 of UTF-8 bytes, no terminator, little endian and 28-bit mask. Empty hashid uses member name. Reject duplicate and reserved application IDs; no probing or remapping. Actual tests use standard color=0x0FA5DD70 and shapesize=0x047790DA and Python hashlib first-word vectors, Unicode bytes and block padding boundaries. Caller resolves autoid scope and flattens inheritance; parser, Union discriminator ID, invalid UTF-8, name uniqueness at helper level, and TypeObject identity not covered. PDF text inspected; screenshot service failed.

## R0.6 Enum default and holder safety
1.3 Table 32 (printed p122) specifies signed Int8/16/32 holders by bound; screenshot successfully viewed. Holder range safety implemented, exact sub-holder semantics/sign issues remain under review (DDSXTY14-179); not a blanket conformance claim. Table 9 and 7.3.1.2.1.10 effective default is first declared literal unless explicit override; default_literal_index preserves that rule on validated declarations. Future TypeObject conversion must preserve effective default before sorting. Arena limits and checked array extent are local safety mechanisms, not additional OMG type restrictions.

## R0.7 resolved flags
7.2.2.4.9 external member/collection element representation and 7.2.2.5 / 7.3.1.2.1.7 nested metadata, 7.3.1.2.1.12 three try_construct policies and omission default, 7.3.1.2.1.14 non_serialized and forbidden key combination: partial internal metadata checks. Annex B MemberFlag/TypeFlag/CollectionElementFlag declarations reviewed; no wire encoding or masking claim. Full legal recursion, annotation application/scopes, type-level policy and runtime behavior pending. Official PDF text verified; screenshots unavailable.

## R0.8 names and hashes
Annex B MemberName/QualifiedTypeName constants 256 and NameHash octet[4] directly checked against machine-readable IDL. Local complete-name UTF-8 byte limit and no-NUL scalar validity gate; lexical identifier grammar, qualified scopes and canonical duplicate-name checks are pending. NameHash bytes and little-endian numeric ID representation now separate; explicit assignment still rejects reserved IDs under existing 1.3 policy. No wire TypeObject or full UTF-8 string codec claim.

## R0.9 key shape and ID profiles
7.2.2.4.4.8 disallows Map keys, selects array/sequence elements, nested explicit key members; 7.2.2.4.7 defines key-holder selection and 7.2.2.4.5 inheritance. Selected-key graph validation implemented for current model, no key bytes or all runtime semantics; optional/nonserialized nested projection requires further audit. String keys supported, consistent with explicit Aircraft example. Member ID default strict 1.3 application ceiling (7.2.2.4.4.4); opt-in Full28Bit addresses 28-bit hash/ceiling conflict per DDSXTY14-8 correction; not normative 1.4 implementation. Text inspected; screenshot failed and issue page direct access failed. References https://www.omg.org/spec/DDS-XTypes/1.3/PDF and https://issues.omg.org/issues/DDSXTY14-8.

## R0.10 union case foundation
1.3 section 7.2.2.4.4.3 printed pp41–43: discriminator allowed primitive kinds and enum (alias resolution later), explicit label uniqueness, at most one default, and possibility of no selected branch. Implemented and directly tested standalone helper, not full Union type model. Signed/unsigned 64-bit values preserved locally; Annex B label mapping pending. Sections 7.2.2.4.4.7/.8, 7.2.2.4.5 and 7.2.2.4.7: optional/key/inheritance/key-holder rules to apply during arena integration. Source https://www.omg.org/spec/DDS-XTypes/1.3/PDF, p42 figure/body screenshot inspected, p43 text inspected (image unavailable).

## R0.11
Root UnionSpec implementation follows 7.2.2.4.4.3 discriminator/case and reserved name rules; selected-key traversal follows 7.2.2.4.4.8 and 7.2.2.4.7. Official 1.3 PDF p42 screenshot inspected, p47 screenshot unavailable; text consulted. 7.2.2.4.5 union inheritance rules verified, implementation pending. Discriminator MemberId ambiguity (DDSXTY13-86/DDSXTY14-74), optional flag issue (DDSXTY14-95), Annex B label conversion, unknown received enum values and default discriminator generation remain open. Internal UInt64 label preservation is not a wire support claim. https://www.omg.org/spec/DDS-XTypes/1.3/PDF .

## R0.12 union inheritance
DDS-XTypes 1.3 7.2.2.4.5 (printed pp47-48): same resolved extensibility/discriminator, derived discriminator cannot newly be key, ancestor cannot have explicit default, no overlapping label across chain. Combined branch ID/name uniqueness checked using aggregate member rules. 7.2.2.4.4.8 and .4.7 guide inherited key selection. PDF text verified, both screenshot requests failed. Local discriminator identity rule and nonempty local branch requirement remain provisional until frontend/import identity audit. No wire conversion or general assignability. https://www.omg.org/spec/DDS-XTypes/1.3/PDF .

## R0.13 union initialization / label conversion
Table 9 p45 uses discriminator type default; 7.3.1.2.1.10 p81 supports explicit enum default_literal. Annex B p275 UnionCaseLabelSeq is sequence<long> ordered by value. Implement exact numeric signed 32-bit subset, no default sentinel; higher unsigned label interpretation and 64-bit representation require explicit wire-profile audit. DDSXTY14-36 records UNION64 correction in 1.4b1, not silently adopted; DDSXTY14-74 records discriminator MemberId ambiguity, still pending. PDF text verified; requested p45 and p275 screenshots unavailable. No full TypeObject interoperability claim.

## R0.14 bitset local metadata
IDL 4.2 section 7.4.13.4.3.2, supplied formal-22-06-02.pdf p74, and XTypes 1.3 machine-readable Annex B CommonBitfield (https://www.omg.org/spec/DDS-XTypes/20190301/dds-xtypes_typeobject.idl) support local bitfield layout validation. DDSXTY15-5 open issue identifies missing bitset semantics including wire representation. No wire codec, assignability or vendor compatibility claim. Local extent, name and holder profile choices documented in status. Direct issue page and online screenshot unavailable; local IDL page rendered and inspected.

## R0.15 bitset inheritance (local model)
IDL 4.2 7.4.13.4.3.2 allows single inheritance; supplied ISO edition p74 text and page image inspected. Base-prefix local layout is an internal resolved representation preserving reserved bits; IDL previously-declared base ordering deferred to parser. Annex B CommonBitfield uses uint16 position and Complete/MinimalBitsetType has field sequence without base reference, so later wire flattening and holder conversion require explicit audit. DDSXTY15-5 is still open. Local extent cap, alias handling, selected key rejection and empty layout acceptance are not normative claims. Online IDL screenshot failed. No bitset sample wire, assignability, public DynamicData, or native bitfield ABI implemented.

## R0.16 annotations
DDS-XTypes 1.3 §7.2.2.6 (pp53-54) permits primitive, string and enum annotation parameter domains; §7.3.1.2.4/.5 (pp90-92) define declarations, typed compile-time constants, optional parameters with declared or type defaults, repeated applications and case-insensitive IDL identifiers. Internal declaration and resolved index/value application implemented; no parser or attachment, lexical case resolution, repeatable instance registry, annotation inheritance, builtin annotation scope/precedence, TypeObject annotation values or full wire conformance. Local UTF-8 octet/UTF-16 code-unit bound policy and wide scalar validation require separate audit. PDF body inspected, requested page screenshots failed. https://www.omg.org/spec/DDS-XTypes/1.3/PDF .

## R0.17 local normative PDF baseline and attachment rules
Owner-provided DDS-XTypes 1.3 formal/2020-02-04 (340 pages, SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae). Printed §7.2.2.6 pp53-54 and §7.3.1.2.5 pp91-92 support annotation attachment to type/member/element/literal and alias related type, multiple instances on same element, and union discriminator attachment. Local PDF page images 70 and 107 inspected (Figure 19, Table 24). Internal resolved custom sidecar supports these sites; bitfield is local policy, not normative wire support. No automatic inheritance, lexical resolution, built-in semantic lowering, module or annotation declaration/parameter targets, NameHash or TypeObject mapping yet. Existing conformance gaps remain; no blanket compliance claim.

## R0.18 resolved IDL builtins subset
7.3.1.2.1.1/.2/.3/.4/.7/.8/.9/.12/.14 and 7.2.2.4.4.4.6-.8, IDL4.2 8.3.1/8.3.2/8.3.4 specific annotations. Absent autoid sequential (lexical module setting inherited), bare HASH; absent try_construct DISCARD, bare USE_DEFAULT; absent member boolean annotations false except key-implied must_understand; bare true. Aggregate default APPENDABLE (configurable); nested inherits module default. Key conflicts rejected. Table21 local PDF images printed88-89 checked; detailed collection rules recognized, exact map key applicability unresolved. Scope and syntax validation, remaining builtins and wire mapping pending. No XML/JSON conformance claim. See schema discrepancy register.

## R0.19 enumerated source declarations
XTypes1.3 §7.2.2.4.1.1 Table4 and §7.3.1.2.1.5/.6/.10 plus IDL4.2 §7.4.13.4.3.3 define declaration-order progression, uniqueness, bitmask source bounds and enum default selection. Implemented resolved source lowering and checked wide-to-narrow conversion. Default bit bounds32; enum1..32, bitmask1..64. Source bitmask nonempty; local/import representation kept separate. Exact sub-holder enum bound, ignore_literal_names, expression parsing and wire mapping pending. Supplied PDF text consulted; online screenshots unavailable.

## R0.21 union ID policy
7.3.1.2.1.1 general member ID allocation and 7.2.2.4.4.4 range retained. DDSXTY14-74 describes discriminator ID ambiguity. Two explicit candidate local allocation policies tested independently; neither is a certified wire profile. No automatic policy selection or change of existing IDs. Local supplied printed p77 page image inspected; online screenshot failed.

## R0.22 aggregate source lowering
7.2.2.4.5 single inheritance, 7.3.1.2.1.1 MemberId progression, .3/.4/.12 Key/External/TryConstruct. Actual base metadata used for implicit extensibility and ID progression; derived explicit mismatch, new discriminator key and ancestor default rejected. Existing freeze validates full domains and labels. Explicit UnionIdPolicy consistent along ancestry, not a normative wire ID decision. Source lowering assumes already defined bases, resolved constant expressions and syntactic validation. Printed pp47-48 rendered locally; online screenshot failed.

## R0.23 defaults
XTypes1.3 §7.2.2.4.4.9 and Table9 distinguish explicit member defaults, implicit type defaults and absent optional members. IDL4.2 §8.3.3.1 provides @default constant source syntax. Implemented resolved scalar/string/enum explicit metadata for structure members and union branches, reject optional explicit values. Alias references resolve to base constants; typedef-declaration annotations, discriminator, runtime materialization, TypeObject, TryConstruct behavior and complete source mapping pending. Not a full standard conformance claim.

## R0.24 topic and data representation
Sections 7.3.1.2.1.15-.16, 7.6.2 and 7.6.3.1.1: direct Structure/Union topic eligibility and explicit override of nested; default topic annotation name and platform, 32-bit mask default all, IDs 0/1/2. Scope intersection and strict direct aggregate/platform validation are local choices pending broader audit. Typedef semantics, full scope binding, recursive representation constraints, actual QoS/codec negotiation and wire mapping pending. No certification claim.

## R0.25 numeric range source subset
Supplied IDL/ISO formal-22-06-02 §8.3.3, .2-.4 printed pp93-94: typed endpoints, inclusive min/max ordering, typedef restrictions propagate. Implemented resolved primitive numeric subset; conservative intersection for combined restrictions, not a general annotation precedence specification. Other constant types/sites, default consistency, source syntax and TypeObject AppliedBuiltinMemberAnnotations min/max projection remain open. No automatic data validation or interoperability claim.

## R0.26 builtin text and enum name correspondence
XTypes1.3 Table18 and §7.3.1.2.1.11: ignore literal names only when both resolved annotations true. §7.3.1.2.1.13 refers to IDL verbatim. IDL4.2/ISO19516 §8.3.3.5 unit and §8.3.5.1 verbatim: preserve string, placement, language and defaults; no emission. Implemented source value helpers, not full site applicability, alias propagation, TypeObject conversion or assignability. Annex B single/bounded wire representation remains open. Unit duplicate rejection and UTF-8/no NUL are local validation choices. Full default literal and FINAL equivalence rules still require audit.

## R0.27a IDL lexical scope subset
Supplied IDL4.2 formal/22-06-02 §7.2.3–7.2.4 pp9–11, §7.4.1.4 constructed recursive types and forward declarations, §7.5.1–7.5.3 pp83–87: implemented ASCII lexical identifiers, escaped keyword handling, case-insensitive collision/exact reference spelling, module reopening, immediate scope name conflict, lexical first component search, absolute qualification and successful relative first-name introduction, matching struct/union forwards. Partial only: §7.5.3 potential scope, full incomplete-type constraints, enum injection, parser and arena binding pending; source qualified name not claimed equal to CompleteTypeObject name. XTypes1.3 supplied PDF not mounted during this checkpoint, no new normative wire claim. Local logical budgets are not standard identifier length limits.

## R0.27b-1 potential-scope subset
Owner-supplied IDL4.2 formal/22-06-02, §7.5.2–7.5.3 printed pp84–87, local extracted text inspected: relative introduction of first component, type/constant introduced into a nested non-module scope restricts later type redefinition in enclosing non-module scope; absolute names do not introduce; module boundary permits later declaration; sibling non-type member example. Implemented partial structure/union subset with explicit Constant category and collision-only guards. Full declaration ordering, inherited interface scopes, enum injection, other source categories, and immutable arena binding remain unverified/not implemented. Local resource quotas are not standard limits. No new XTypes 1.3 wire claim.

## R0.27b-2a active scope and publication subset
IDL4.2 formal/22-06-02 §7.5.2 pp84–86 and §7.4.1.4 printed pp27–28 inspected in supplied local PDF text: module reopening, scope opening/closing and forward definitions in same compilation unit. ScopeSession models source-order entry/exit for module, struct, union, rejecting out-of-order close and unfinished source snapshot. Const observation must not introduce a name; source resolve still introduces names. Snapshot is syntactic completeness only: recursively incomplete sequence-member types, general declaration categories and contextual grammar, enum literal injection, TypeArena provenance and complete wire-name normalization not implemented. No new normative wire claim; local depth quota is not an IDL limit.

## R0.27b-2b local semantic scope binding
Composition verifies source name/kind/state and graph ownership before publication, with exact witnesses for all actual descriptor dependencies. This is internal correctness infrastructure, not new normative XTypes API or wire behavior. Canonical local source spelling strips the leading :: only; the existing 256-octet model limit is applied. CompleteTypeObject name projection, full source category distinction, enum literal injection, contextual incomplete-type constraints and complete clause re-audit remain open. No claim of TypeIdentifier or assignability equivalence.

## R0.27c-1 enumeration declaration scope
Supplied IDL4.2 formal/22-06-02 §7.4.1.4 enumeration printed pp27–28 and §7.5.2 p85 inspected: nonempty ordered enumerators; enumeration value names enter enclosing scope and act like other declarations. ScopeArena now binds precise named categories and atomically registers enumeration and literal sites; exact case, escaped token normalization, collision with other enum literals and other declarations, no EnumName::Literal lookup under this IDL source profile, immutable value access from owning EnumSpec. Local quotas are implementation limits. This does not claim C++ enum-class mapping semantics, full constant-expression evaluation, bitmask/bitset scoping or wire identity. §7.4.1.4 incomplete types and §7.5.3 wider type-name redefinition audit remain.

## R0.27c-2 IDL source-time completeness
IDL4.2 formal/22-06-02 §7.4.1.4 pp28–29: incomplete struct/union, transitive incomplete sequence, sequence element/aggregate member restrictions and inline constructed member example. SourceCompleteness implements strict source subset separate from storage recursion. Named incomplete alias conservatively rejected; exact annotation extensions, full grammar and XTypes 1.3 clause reconciliation remain pending. No wire conformance claim. Actual scope/scope_binding/arena/graph tests 11/11 per GCC Release and Clang ASan/UBSan.

## R0.28a explicit default and numeric range consistency
IDL4.2 formal/22-06-02 §8.3.3 pp93–94: @default typed value, @range/@min/@max typed endpoints and typedef restrictions propagated to future members. Reuses existing numeric subset and inclusive intersection. Rejection of an explicit member default outside effective range is a local conservative consistency policy, not an independently established normative conflict/override rule. Implicit defaults, optional absence, alias default metadata and runtime behavior remain unresolved. Exact snapshot provenance is an internal ownership contract, not DDS type equivalence. No new wire claim.

## R0.28b builtin site metadata subset
Supplied IDL4.2 §8.3.3.5 p94 unit and §8.3.5.1 pp95–96 verbatim rechecked in local text. Existing XTypes1.3 Table18 name/value correspondence policy retained; no new normative claim on full enum assignability. Text and enum source settings now associated with exact arena; enum omission/bare/explicit preserved. Text stores resolved values, not lexical argument presence. Generic annotation-site validity only, no normative claim of applicability to every valid site, scope propagation, code generation or wire encoding. Local metadata quotas are implementation policy.

## R0.28c-1 source model composition
Internal publication and ownership contract only, not a normative XTypes interface. Scope and declaration metadata must refer to one immutable TypeArena snapshot; source handle owner, site kind and index checked before lookup. Full annotation source scope and TypeObject projection remain pending.

## R0.28c-2a module default resolution
Normative OMG formal/2020-02-04 §7.3.1.2.1.1 printed pp76–78 and §7.3.1.2.1.7 p80 checked via PDF text; screenshot retrieval failed. IDL4.2 formal/22-06-02 §8.3.1.2 p90 and module reopening §7.4.1.1 p18, §7.5.2 p85 checked from supplied PDF. XTypes default automatic ID policy is SEQUENTIAL absent a type or containing-module annotation, while bare autoid means HASH; default_nested inherits from enclosing module with FALSE top-level default and compiler override. ScopeRegistry/Session now store and propagate those module settings and retain first occurrence. Local policy: reopen omission preserves prior values; equivalent restatement accepted; conflicting change rejected. Normative texts do not specify this particular repeated-annotation conflict algorithm. Configurable root applies to unannotated global/lexical module contexts in this implementation. Full aggregate/alias annotation lowering, topic override, representation propagation and grammar remain pending; no wire conformance claim.

## R0.28c-2b module defaults in aggregate lowering
Implements the previously audited XTypes1.3 §7.3.1.2.1.1 and §7.3.1.2.1.7 lexical module policy in actual StructSpec/UnionSpec creation, including explicit override and actual inherited base-chain MemberIds/extensibility. Existing UnionIdPolicy choice and strict/full28 MemberId range are retained without adding normative wire claims. Current lowerer consumes already resolved source declarations, not full IDL syntax; full member lexical/collision rules, topic and representation annotation propagation, aliases/other declarations and remaining source/wire clause audit are not complete. No new normative interpretation beyond the prior audited resolver.

## R0.29a source name rules subset
Supplied formal/22-06-02 IDL4.2 text inspected directly: §7.2.3–7.2.4 printed pp9–11, §7.5.2 pp84–85, §7.4.13.4.1 p73 and §7.4.13.4.3.2–3 pp74–76. ASCII identifier grammar, keyword collisions, lexical escape, case-folded declaration uniqueness and exact-case references are existing IDL rules. Actual aggregate member names now checked against local scope, including introduced names and owner name. Source-only ancestor member case collision rejection applies the extended member-set model conservatively to Structure, Union and Bitset; not a claim that all inheritance scope visibility rules are implemented. Bitmask nonempty and local flag/field lexical uniqueness enforced. Bitmask/Bitset qualified or enclosing-scope name resolution and grammar are pending, as are exact individual-member source-order visibility and inherited nested declaration conflicts. No change to TypeArena wire/import policies, no new XTypes TypeObject or wire conformance claim.

## R0.29b-1 source-order visibility subset
Re-extracted supplied IDL4.2 formal/22-06-02 §7.5.2 pp84–85 and §7.5.3 p86: single declarations per scope, enclosing-name introduction by use (absolute scoped name does not introduce), immediate availability, search outward; introduced type name scope starts at its point of introduction. Ordered member API supports these local lexical events without claiming a full parser. Existing separate batch path remains useful for already resolved declarations. The standard text explicitly discusses interface inheritance in lookup and enumeration values in enclosing scope; §7.4.13.4.1 p73 and §7.4.13.4.3.2–3 pp74–75 describe extended structure/bitset members and bitmask values, but do not establish a complete inherited nested-name or flag/field scope algorithm in these passages. Do not infer additional namespace rules from similarity alone; continue source/standard audit. No new normative wire rule.

## R0.29b-2 bit-member lookup policy
IDL4.2 formal/22-06-02 §7.2.3–4 printed pp9–11, §7.4.13.4.3.2–3 pp74–76 and §7.5.2–3 pp84–86 reread from supplied PDF text. Bitsets contain named or anonymous fields and may inherit; bitmasks name bit positions and allow positions through size-1. IDL's explicit list of lexical scope-forming constructs does not list bitmask or bitset, and inherited lexical search example is about interfaces. XTypes1.3 formal/2020-02-04 §7.2.2.4.1.2 pp34–35 (Figure13/Table5) and §7.2.2.4.4.3 p41 checked in OMG PDF text (web screenshot inaccessible). Do not infer an IDL scope rule or nested-name inheritance from the abstract type model. Implement explicit type-local semantic lookup and effective inherited field location only, not a grammar decision on lexical flag/field names or inherited nested declarations. Existing source-local folded name checks and exact reference spelling retained. No new normative bitset wire claim.

## R0.30a DataRepresentation source mask
OMG DDS-XTypes1.3 formal/2020-02-04 §7.3.1.2.1.15 pp87–88 checked via official PDF text; screenshot page103 retrieval failed. Standard representation bits are positions 0/1/2, absence means 0xffffffff, applicability includes types and modules, required allowed_kinds argument. Retain unknown bits; implemented/known availability distinct from allowed mask. Nested scope/type intersection and reopened module equivalent-effective policy are explicitly local conservative choices; the cited clause does not prescribe this conflict resolution algorithm. Empty intersection remains metadata, not a claim of a usable wire representation. §7.3.1.2.1.16 p88 and §7.6.2 p210 confirm topic overrides nested/default_nested and only structures/unions may be DDS topic types; actual source lowering remains next. No claim of transitive serialized member restrictions, QoS negotiation, complete syntax, CDR encoder availability, or full conformance.

## R0.30b topic priority and source usage capture
Implements the previously audited DDS-XTypes 1.3 formal/2020-02-04 §7.3.1.2.1.15–16 pp87–88 and §7.6.2 p210 subset. Explicit topic on direct structure/union overrides resolved nested/default_nested before arena definition; retained existing local DDS platform validation (* or DDS) and direct aggregate eligibility profile. Optional representation settings preserve omission versus explicit zero. Derivation from actual module declaration scope prevents silently losing module restrictions on unannotated named types. Existing intersection/reopen algorithm remains a local conservative choice. Source topic argument explicitness within the resolved annotation, alias topic semantics, arbitrary other platform interpretation, anonymous inline type/use-site representation, transitive wire restrictions, QoS negotiation and parser applicability remain unimplemented or unverified; do not claim complete standard compliance.

## R0.30c publication consistency
No new normative rule or fresh clause evidence. Enforces consistency of the R0.30a/b source-profile decisions at the final declaration-model composition boundary. Exact provenance comparison is an internal invariant, not DDS type equivalence or assignability. Topic/alias semantics, arbitrary platform interpretation, serialized graph representation constraints and QoS negotiation remain open.

## R0.31a legacy parity
No new normative clause claim. Retains existing local map-key subset (integer except byte, String8/16), enum holder and bitmask metadata validation; source-only empty bitmask rejection remains separate from raw arena permissiveness. Array extent overflow is storage-planning failure rather than type invalidity. Legacy pointer API equivalence is not required by OMG. Direct differential test checks metadata and acceptance/rejection, not wire serialization or assignability.

## R0.32 first independent model review candidate
Consolidated earlier clause trace and selectively reread official 1.3 text/figures and supplied IDL 4.2 excerpts. See docs/reviews/STANDARD_TYPE_MODEL_R0_32.md for coverage, exact known limitations and proposed review priorities. No complete independent clause audit or full normative compliance claim. Existing profiles are not normative assertions; unresolved key projections, annotation namespace, alias/topic and representation policies must receive independent disposition. Full current local regression supports review entry only. No adoption of supplied 1.4 beta.

## R0.33a independent review response
Official XTypes1.3 §7.2.2.4.5 pp47–48 explicitly allows union inheritance; §7.3.1.2.1.16 p88 specifies topic override and DDS/* platform. Keep these model behaviors, do not accept Gemini contradictory removal/conflict-error proposals. Separate Annex B and IDL source grammar issues. §7.2.2.4.8.1 language matching case-insensitive, §7.2.2.4.4.4.8 and §7.2.2.4.7 key projection, §7.2.2.4.9 external incomplete aggregates, Table21 and Table11 inform fixes; TRIM rejection is allowed local strict policy. Supplied IDL4.2 p74 default 2–8-bit holder octet retained. Requested web PDF images unavailable; normative text inspected. Full disposition and remaining gaps in docs/reviews/R0_33a_GEMINI_DISPOSITION.md. No wire or certification claim.

## R0.33b follow-up
IDL4.2 §7.4.1.4.4.4 pp28–29 strict incomplete source rules and XTypes1.3 §7.2.2.4.9 p53 explicit external aggregate-member exception retained, not generalized from indirect storage graph. IDL4.2 pp86–87 potential-scope type redefinition rule retained. Source discriminator reservation and Annotation parameter folded collision tightened. Explicit representation availability and alias-base query are local API distinctions rather than normative DDS topic registration or wire negotiation. See docs/reviews/R0_33b_GEMINI_FOLLOWUP.md. No complete conformance or vendor claim.

## R0.33c-1 wide constant validation
Owner-supplied formal/2020-02-04 SHA256 verified, §7.2.2.2.1.2.7 printed p29 and §7.4.1.1.2 printed pp121–122 consulted; pp29,122 rendered locally. Validate UTF-16 String16 well-formed pairs, reject isolated surrogates; retain local code-unit bound and no-NUL constant policy, not a wire or complete source grammar claim. IDL4.2 §8.3.3.1–4 and XTypes1.3 §7.2.2.4.4.4.8 / §7.2.2.4.7 inspected for remaining default/range and key questions; no normative resolution claimed. Direct helper test passed; downstream integration not run.

## R0.33c-2 IDL union default reachability
IDL4.2 formal/22-06-02 §7.4.1.4.4.4 printed p27, PDF p35, inspected local page image. Default label prohibited when explicit case labels cover full discriminator domain. Apply to source profile only; XTypes1.3 §7.2.2.4.4.3 pp41–43 abstract union mapping unchanged. No new Annex B wire claim. Foundation tests pass; source integration pending.

## R0.33c-3 annotation omission profiles
XTypes1.3 formal/2020-02-04 §7.3.1.2.5 pp91–92 allows omitted annotation parameters with implicit type defaults (§7.2.2.4.4.4.7), while IDL4.2 formal/22-06-02 §7.4.15.4.2 p81 requires values for parameters without declared defaults. Both resolved policies now explicit, XTypes13 remains default. Parser spelling, annotation namespace, abbreviated forms, any and further sites not implemented. Table9 and §7.2.2.4.4.4.9 implicit defaults/optional absence retained; IDL range semantics reviewed, no automatic clamp or final range policy claim. Allocation safety changes are implementation robustness, not normative wire claims. See R0.33c-3 review record and scoped test results.

## R0.33c-4 implicit default/range disposition
XTypes 1.3 §7.2.2.4.4.4.7/Table9 pp44–45, §7.2.2.4.4.4.9 pp46–47 define implicit type defaults and optional absence. IDL4.2 §8.3.3–8.3.3.4 pp93–94 defines allowed range and inherited typedef restrictions. No automatic clamp established. Local resolved diagnostic detects implicit numeric zero outside effective range without changing standard default or rejecting the whole model; explicit-default consistency remains required. Additional sites, alias-level explicit default, nonnumeric constant constraints and runtime enforcement not claimed. Scoped numeric tests pass; full composition integration pending.

## R0.33c-5 key projection
XTypes1.3 §7.2.2.4.4.4.8 pp45–46 and §7.2.2.4.7 p50 distinguish root no-key from nested key projection; §7.3.1.2.1.14 p87 excludes non_serialized members from serialization and prohibits direct key/non_serialized combination. Local diagnostic differentiates NoKey, EmptyProjection and ValueProjection without claiming blanket rejection or zero wire bytes. Sequence length and union discriminator contribute structurally; recursive runtime constructibility and KeyHash remain later work. IDL4.2 §8.3.3.5 @unit does not establish numeric-only applicability; further source applicability work pending. Scoped tests pass, full integration pending.

## R0.33c-6 annotation application forms
XTypes1.3 §7.3.1.2.4–5 pp90–92 and IDL4.2 §7.2.3.1–2, §7.4.15.3–4 pp80–81 reviewed. XTypes13 case-insensitive member references and omitted/empty forms; Idl42 consistent spelling and required values, restricted bare form and no empty named parentheses. Single-member positional forms accepted, indexed resolved application unchanged. Scope namespace, raw escaped tokens and additional sites are not yet implemented. DeclarationMetadata composition regression passed, full source integration pending.

## R0.33c-7 orthogonal annotation namespace
XTypes1.3 §7.3.1.2.4–5 pp90–92: orthogonal annotation names, case-insensitive terminal names. IDL4.2 §7.4.15.4.1–2 and §7.2.3.1–2: scoped names, consistent repeated definitions and spelling. Implemented separate lexical name identity with explicit terminal spelling choice; existing ordinary scope qualifier spelling retained as local policy. Low-level duplicate registration rejected pending higher-layer semantic redefinition. Builtin keyword dispatch, body declarations, unknown annotations and additional applicability remain open. ScopeArena and ScopedDeclarationModel regression now actually passes; full conformance/wire gate not claimed.

## R0.33c-8 annotation declaration consistency
XTypes1.3 §7.3.1.2.4 and IDL4.2 §7.4.15.4.1 reviewed. IDL recommends accepting consistent repeated definitions. Resolved schema comparison and canonical binding implemented as local restricted profile (exact member name/order, explicit default and resolved type). Full lexical redefinition, annotation-body declarations, any, NaN/signed-zero equivalence and additional application sites not claimed. Same-arena source binding and canonical application identity are local publication contracts. 20/20 fresh executable tests per compiler and 8/8 module/inventory checks; full regression pending.

## R0.33c-9 repeated annotation definitions
IDL4.2 §7.4.15.4.1 pp79–80 recommends accepting consistent repeated definitions. Source occurrence registration and resolved schema validation now linked; exact spelling and same-scope identity, ordered per-symbol checks and no skipped occurrence publication. This local profile does not claim full lexical parser, body-local const/enum/typedef, any, unknown-annotation handling, all IDL sites or general declaration equivalence. §7.4.15.4.2 p81 broad application scope remains further work. Both full CMake regressions 54/54, targeted graph/union fuzz pass; native Windows, vendor and wire conformance unverified.

## R0.33c-10 typedef default applicability
IDL4.2 §8.3.3/.1 pp93–94 permits data-value annotations on constant-type typedef and requires compliant default value. XTypes1.3 §7.2.2.4.4.4.7/Table9 and .9 pp44–47 retain implicit defaults and optional absence. Implement sparse explicit alias metadata; direct member then nearest alias priority is local decision, not specified conflict resolution. Direct alias default checked against effective range; inherited narrowing diagnosed at use site. Custom parameter implicit defaults, runtime initialization, wire and codegen unchanged. Further annotation sites and source lowering remain open. Targeted 10/10 per compiler; last full regression R0.33c-9.

## R0.33c-11 module annotation applicability
IDL4.2 §7.4.15.4.2 p81 broad application rule supports resolved custom module metadata. Added module scope sidecar, not a wire type. Canonical module symbol stores supplied applications; no arbitrary implicit propagation, full lexical occurrence/source order, any, unknown annotation, all site or built-in lowering claim. Existing resolved constant parameter profile only. Targeted 11/11 each compiler, last full regression R0.33c-9. Further source sites and robustness pending.

## R0.33c-13 Char16 strict scalar profile
XTypes1.3 §7.2.2.2.1.5/.6 p29 describes UTF-16 BMP single-code-unit Char16 and BMP range. Reject isolated surrogates as strict Unicode scalar policy, not separately explicit wording; no wire/vendor conformance claim. Full-domain reachability accounts for excluded code units. Derived new-key restriction (§7.2.2.4.5 pp47–48) already enforced; no change. Official text consulted; owner 1.3 PDF unavailable, screenshot retrieval unsuccessful; 1.4 beta not adopted. Full regression 56/56 per compiler. See docs/reviews/R0_33c_13_MODEL_GATE.md for model gap disposition.

## R0.33c-14 related aggregate types
XTypes1.3 §7.2.2.4.6/.7 pp48–51 and §7.2.4.4.8 pp67–69 official text inspected; screenshot unavailable. Implement semantic view of structure/union members and effective key flags, not synthetic registered types or recursive assignability. Keyless struct all-member and keyed union discriminator-only views; preserve original descriptor flags and separate existing serialized key validation. Alias resolution and base-first flattening are internal choices. No wire or complete assignability claim. Targeted 16/16 per compiler; see docs/reviews/R0_33c_14_RELATED_KEY_VIEW.md.

## R0.33c-15 alias and representation
Official XTypes1.3 §7.2.2.4.2 Fig14 p36, §7.2.4.4.3 p61, §7.3.1.2.1.15 pp87–88, §7.6.2 p210 and §7.6.3.1.1 p211 text reviewed; screenshots unavailable. Alias base semantics preserved. Optional conservative alias-chain mask intersection is a local policy, not an asserted normative conflict rule. No recursive serialization restrictions, codec availability, topic registration or QoS claim. Targeted 18/18 per compiler; see docs/reviews/R0_33c_15_ALIAS_USAGE.md.

## R0.33c-16 model entry gate
XTypes1.3 §7.2.2.4.5 pp47–48 and §7.2.2.4.7 pp50–51 text rechecked, PDF screenshot unavailable. Fixed internal alias-base contract mismatch in related views. Full registered regression 57/57 each; no exhaustive clause audit or independent-review GO. Conditional entry for read-only binding on validated subset only; remaining profile/consumer requirements and review coverage docs/reviews/R0_33c_16_MODEL_ENTRY_GATE.md.

## R0.33c-17 independent partial review disposition
Gemini examined 18/88 files. Official XTypes1.3 text and supplied IDL4.2 pp11/74 page images establish alias keyword, union inheritance, last-base-member sequential ID and octet default holder. RelatedKeyView/wire distinction and strict DDS topic platform profile retained, other interpretation questions open. Local module reopen conflict fixed, full registered regression 57/57 each. No independent model GO; detailed 14-item ledger docs/reviews/R0_33c_17_GEMINI_DISPOSITION.md.

## R0.33c-18 second production static review
Fixed null-catalog composition and resolved floating redefinition equivalence; local equality is not an OMG NaN literal claim. XTypes1.3 §7.3.1.2.4 text inspected, screenshot unavailable; supplied IDL4.2 incomplete-type pp28–29 text supports strict sequence-only source profile, not a raw graph restriction. F01–F09 ledger docs/reviews/R0_33c_18_GEMINI_STATIC_DISPOSITION.md. Selected 13/13 each; full independent model gate remains pending.

## R0.33c-19 bounded source validation
Implementation robustness, no normative grammar change. Selected 27/27 per compiler; remaining profile questions tracked. See docs/reviews/R0_33c_19_BOUNDED_SOURCE_WORK.md.

## R0.33c-20 build evidence
Implementation/build hardening only, no normative grammar change. Full CTest 57/57 per compiler and standalone header compilation 35/35 per compiler; independent review pending. See docs/reviews/R0_33c_20_BUILD_CONTRACTS.md.

## R0.34-Design interface trace
XTypes1.3 Annex C pp291–306 selected operations/kind codes and sections 7.2–7.6 identify module contracts. Draft internal signatures are not exact OMG PSM mappings. TypeObject/Annex B, primitive access, descriptors, return codes, grammar, wire and QoS need module implementation audit; no beta adoption or conformance claim. See design/interfaces/README.ko.md.

## R0.34-Design-r1 — Dot design review
Naming and separation recommendations are architectural, not independent normative proof. No new standard clause audit or wire behavior implemented. Full Annex B/C and PSM operation/signature/missing-feature audit still pending. See docs/reviews/R0_34_DESIGN_DOT_DISPOSITION.md.

## R0.34 independent design review dispositions
docs/reviews/R0_34_ARCHITECTURE_REVIEW_DISPOSITION.md contains normative checks, original report ID ledger and limitations. Named Annex C kind codes are not proof of annotation type/wire support. No ignore_enum_literal_names field imported from 1.4. Annex B TypeInformation/SCC confirmed; TypeMapping not found in normative IDL. Annex C/body inconsistencies audited during implementation.

## R0.34-BuilderCore implementation evidence
Native graph and single-root core plus nine native factory operations are implementation progress toward §7.5.2 and Annex C, not final signatures or full conformance. Existing OMG baseline unchanged. See docs/reviews/R0_34_BUILDER_CORE.md.

## R0.34-BuilderMetadata
Internal custom application and default editing support toward §7.5.2/Annex C; local indices and native types are not exact standard public signatures. Remaining builtin semantics, equality and mapping gates tracked in docs/reviews/R0_34_BUILDER_METADATA.md.

## R0.34-EqualityBuiltin
Selected §7.5.2 and Annex C comparison operations checked. Native exact-retained comparison intentionally preserves local policy/order/float bits; full normative equals and PSM facade pending. Builtin edits limited to supported resolved flags; not a complete annotation dispatcher. See docs/reviews/R0_34_EQUALITY_BUILTIN.md.
