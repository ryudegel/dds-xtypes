# Supplied machine-readable schema discrepancy register (2026-12-06)
Sources: owner-pasted DDS-XML 20180501 type definitions XSD and nonamespace XSD; DDS-JSON 20190601 types and data samples schemas; earlier pasted XTypes 20190301 TypeObject IDL. Exact official-file equality not yet verified. Preserve source schema unchanged. Do not silently apply validator-injected defaults as explicit source annotations; preserve source presence before validation/default expansion. Syntax conformance and semantic validity are distinct, and incompatible literal schema constraints require explicit diagnostics/profile decisions rather than silently claiming both.
| Source observation | Consequence / planned resolution |
|---|---|
| XML member external/optional/key/nonSerialized/mustUnderstand defaults true, autoid hash, tryConstruct use_default; enumerator defaultLiteral true | Compare source presence and XTypes/IDL semantics; XML-specific default semantics must be audited independently before choosing a frontend profile. |
| XML append, sequencial vs JSON appendable, sequential | Preserve exact schema tokens; normalize to semantic enum after grammar validation. |
| XML type kinds omit int8/uint8 and bitset; JSON has both | Separate representability by frontend and wire version. |
| XML memberId allows 0x0FFFFFFF | Keep explicit range policy; do not claim strict schema and 1.3 reserved-range policy identical. |
| JSON sample int8 min -127 max 128 | Reject actual numeric overflow; track conflict with signed 8-bit range -128..127. |
| JSON uint64 numeric maximum 2^53-1, no string alternative | Audit DDS-JSON prose vs schema; preserve exact uint64 and never convert through double; explicit profile required for wider values. |
| JSON bitmaskDecl annotations do not explicitly define bit_bound; additionalProperties not restricted there | Schema does not constrain bit_bound there; semantic validation required, not a claim it forbids attribute. |
| JSON unionDecl does not require discriminator/cases; array and annotation domains may be underconstrained | Semantic checks independent of schema validation. |
| JSON float32/64 number only, float128 string | Audit special values and exact representation against prose. |
| TypeObject IDL 0x003F minimal member flag mask differs from comment 0x007B; 32-bit union label; no explicit Int8/UInt8 discriminator codes; annotation strings bound128 | Preserve original and audit formal PDF, issue resolutions and pinned vendors before wire profile decisions. |
No parser, schema validator, wire projection or corrected schema produced here. R0.18 implements source-presence-aware IDL semantic helper, not an XML/JSON semantic profile. Additional Discovery builtin topics IDL and exact XTypes schema versions to be verified before those phases.
