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
