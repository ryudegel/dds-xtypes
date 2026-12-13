# R2.1 표준 미결 감사 A11 — wire edition/flags/PL framing

기준 부모 431c02abb89d983c08b6cee720f0de3c29102b20, 2026-12-13. 1.3 formal/2020-02-04 remains baseline; 1.4 beta separate. This is a fresh limited normative/source cross-check, not closure of all standard decisions or vendor conformance. Prior DCR-006/012/015/016 and STANDARD_DECISIONS_OPEN.tsv / STANDARD_DECISION_CANDIDATES.tsv preserved. New ledger STANDARD_REVIEW_R21.tsv distinguishes newly checked and inherited evidence.

## 1. Evidence and limits
- [OMG DDS-XTypes 1.3 PDF](https://www.omg.org/spec/DDS-XTypes/1.3/PDF): original text §7.4.1.2.1 printed pp125–128, §7.4.3.5.3 rules 24–30 pp147–149, §7.6.3.1.2 Table 60 pp215–216, Annex B printed p264 MemberFlag. Screenshot of PDF index231 (printed216) visually verified. Screenshot attempts index279 and141 failed; respective text read only. No fresh download/hash or machine IDL check claimed. Table60 mutable LE label typo distinguished from numeric value.
- Attached formal/2022-04-01 DDSI-RTPS 2.5, §10.5 Table 10.3 printed195 (physical page201): text and local raster visually verified. Attached ptc/2026-02-06 is 1.4 beta not replacement for 1.3. Other attachment titles checked (DDS 1.4 and IDL 4.2); no fresh full clause audit.
- Pinned dds-cdr f9363e7a68124da5746da2ca1a2cc6383116c353: directly inspected include/dds/cdr/Encapsulation.h, src/Encapsulation.cpp, include/dds/cdr/Xcdr1Codec.h, src/Xcdr1Codec.cpp, include/dds/cdr/AggregateCodec.h and src/AggregateCodec.cpp relevant paths. Existing engine is unchanged. No compile/test/CI or interoperability run.

## 2. S03 — explicit executable profile guard

| Encoding | 1.3 Table60 BE/LE | RTPS2.5 Table10.3 BE/LE |
|---|---|---|
| XCDR1 plain | 0000/0001 | 0000/0001 |
| XCDR1 parameter list | 0002/0003 | 0002/0003 |
| XCDR2 plain | 0006/0007 | 0010/0011 |
| XCDR2 delimited | 0008/0009 | 0014/0015 |
| XCDR2 parameter list | 000a/000b | 0012/0013 |

XML identifier 0004 is not CDR and requires separate supported text profile. DDS DataRepresentation QoS IDs are not these encapsulation IDs. Pinned Core Encapsulation.cpp xcdr2_encoding_id selects Table60 for RTPS context; XTYPES context uses Table39-like numeric IDs but four-octet non-RTPS framing, zero options and no RTPS padding. Do not map Rtps25 to XTYPES merely because numbers match. Core inspect/read/write/finish must use one consistent context. Header padding options and actual complete extent validated together. The header number alone does not validate sample data, type, key or supported representation.

New design contract validate_core_profile_support(ValidatedProfile) separates mathematical/standard profile validation and numeric resolve_header_id from executable capability. Require valid profile before bind and before framed attach/receive or encode: bare with HeaderEdition::None uses body codec, RTPS framing + XTypes13 uses pinned RTPS context; Rtps25 + XCDR2 returns Unsupported until a separately approved bridge/Core capability exists. Rtps25 XCDR1 identifiers coincide, but edition-specific RTPS options/transport contract still requires reviewed adapter mapping; conservative first implementation may reject Rtps25 framed entirely until verified. No silent downgrade, alternate header trial, modifying borrowed network bytes or translating only ID while leaving incompatible options. This guard is an adapter design, not a new engine. Ensure StaticTypeSupport::create, DynamicTypeSupport::create, DYN/STAT direct entry, CdrSampleAttachment and DDS Core reader binding check supported profile before work/publication. Unsupported does not mean malformed wire; preserve outputs per resource contract. DecodePolicy validates edition and allowed_header_ids (bit position is numeric ID, check range before shift; no QoS bitset conflation). S03 DESIGN_REFINED, standard difference confirmed but vendor/adapter closure OPEN.

## 3. S04 — raw flags and default semantics

Annex B declares IS_EXTERNAL at bit2, IS_DEFAULT at bit6; numeric MemberFlagMinimalMask 0x003f contradicts its list of selected flags (named-bits mask 0x007b). This repeats prior machine IDL review, fresh PDF text confirms only the printed contradiction. Preserve raw DTO flags, complete semantic default and known_mask separately. Existing CanonicalIdentityProfile RequireAgreement default only admits objects/closures unaffected by alternatives; explicit reviewed numeric vs named-bits profile for affected case, never silently switch hash after mismatch. Do not reconstruct missing default from Minimal alone. Existing TYPEID/TW/COMP design retained. Independent canonical bytes/hash fixture and normative issue resolution still needed. No new wire value or normative preference asserted.

## 4. S10 — XCDR1 exact member length and appendable

§7.4.1.2.1 extended header: slength=8, llength excludes following alignment padding. §7.4.3.5.3 rules24/25 encode serialized member size and separate ALIGN(4). Rule29 XCDR1 appendable AsFinal, rule30 XCDR2 appendable includes DHEADER. Short form boundary uses representable uint16 length and member ID <=0x3f00 (text mapping §7.4.1.2.2), not off-by-one rule comment. Strict writer emits actual member extent; use existing Xcdr1Codec short/extended, AggregateCodec streaming long-header candidate is legal even for small values. Existing code supports Xcdr1CompatOptions.header and allow_padded_length independently, receive-only, known fully decoded XCDR1 member path; AggregateCodec mutable/optional paths checked. Only permitted exact alignment zero padding accepted by Core compat helper; no blanket trimming, no extension to every member/union path without verified support. Unknown MU, reserved/discovery PID and sentinel semantics separately maintained. Bounded appendable tail uses known schema + actual enclosing extent, not heuristic delimiter scanning. Nested XCDR1 evolution with insufficient boundary unsupported; same-type XCDR1 appendable valid. XCDR2 does not inherit XCDR1 padded-length relaxation. Existing Core untouched, S10 DESIGN_REFINED; normative short/long/golden, vendor compatibility and unsupported scope review remain.

## 5. Full decision inventory and next step

All S01–S16 tracked; this batch fresh evidence is S03/S04/S10 only. Remaining rows inherit prior evidence, not independently re-certified. D1 NO-GO, G1–G7 OPEN. A11 partial, next S01/S02/S06/S07/S09 normative and canonical fixture review; A14 source/class inventory/derived diagrams; S05 actual Core ABI blocked. No product implementation/compilation. ddsgen independent, no shared C++ engine requirement. Use neutral DDS naming. 

## 2026-12-13 S03 승인 및 S01/S02/S06 후속

[상세](STANDARD_REVIEW_IDENTITY_MAP.ko.md): 사용자 승인 XTypes13/1.4 beta 공통 RTPS ID 기본 송신 유지; 1.4 rule15 Counted Map 확인, pinned Core explicit profiles and zero-progress restriction; Minimal order discrepancy retained, machine IDL primitive edition. No Map default change. S03 policy approved only, S01/S02/S06 partial, S07/S09 and A14 next. 11 modules, active 41/87; D1 NO-GO, no product/Core/compile/test.
