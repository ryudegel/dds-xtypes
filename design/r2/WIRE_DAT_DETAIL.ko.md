# R2 DCR-002 — DAT / TypeObject / Wire / Core 상세 설계
부모 749a1ad6ee61bac2da0d909d38d2aab7f50c5952; 제품 기준 8ba382ce139f1b791b26e330bd7e0680174f4572; Core f9363e7a68124da5746da2ca1a2cc6383116c353. D1 No-Go, 설계 후보만 변경.

## DAT (D02/D03/D17)
DCR-001의 layout_id/instance_id/epoch, write intent 및 private state를 manifest에 동기화했다. InstancePayload는 scalar, aggregate, union, collection, map, bitfield 저장 후보; child는 instance ID로 참조. recursive metadata와 유한 sample instance graph는 별개. 실제 index/tombstone 회수/allocator는 성능 검증 전 동결하지 않는다. Native root 단일 소유, loan pin과 권한 분리, 강한 순환 참조 금지. StagedWrite는 candidate와 target pin, expected revision/identity를 확인하고 active loan 재검증 후 atomic publish. 기존 슬롯/complex/bulk 시험과 parity 필요. Nested read/write slot은 실제 instance_id를 요구한다. DCR-001의 map/append/promotion/bitset/PSM lifetime 규범 OPEN.

## TypeObject DTO 및 검증 (D04/D05/D12/D14)
실제 include chain: MinimalTypeObject.hpp → TypeObjectImport.hpp → TypeRef.hpp. 기존 import 헤더 안에 TypeIdentifier/Complete records와 importer 공존, Minimal 헤더에 10개 variant와 projection/validation/equivalence/assignability 공존. 따라서 논리 TW 독립성은 실제 include 독립성이 아니다.
- leaf 추출 계획: TypeMetadata.hpp의 기존 Kind enum, TypeArena.hpp의 AnnotationValue variant, NameHash/EquivalenceHash 및 순수 hash 지원을 단일 공통 leaf로 이전. qualified alias 유지. DTO는 graph/TypeRef/semantic validation 없이 wire fields 소유. has_annotations, EnumeratedProjection 등 provenance는 sidecar로 분리, wire identity에서 제외. annotation wire discriminator/domain 및 native value 표현 대응 감사 필요. DTO 실제 leaf 선언 미완.
- TW에 기존 CompleteXcdr2/MinimalXcdr2 wire codec, TYPEID에 identity/closure/equivalence 증명, TOBJ_PROJECT에 native projection 및 ordering witness, TOBJ_IMPORT에 builder validation. MinimalProjection의 pure DTO 변환과 native witness 분리. 기존 소스 삭제 전 byte/differential parity.
- EvidenceLevel IdentityOnly/VerifiedClosure, EvidenceScope selection/ordering/profile 구분. hash equality만으로 native publish 금지. fully descriptive ID는 자체 검증, indirect plain collection의 nested hash closure 확인. SCC length/index/kind/hash 및 전체 group 확인 후 atomic publish. Complete import는 Complete scope/representable provenance 요구. Minimal-only는 부족한 규칙에서 Indeterminate.
- §7.3.4.4/.5 vs Annex B ordering/mask의 불일치 OPEN; 기존 RequireAgreement/명시 alternatives 유지. §7.3.4.9.2 lexical FQN/anonymous member name, 1-based SCC index, zero hash, XCDR2 LE sequence, 14-byte MD5를 검증 조건으로 사용. self-cycle, anonymous ambiguity, TypeInformation exact size/partial dependency list 및 group boundary는 OPEN. TypeObject canonical bytes와 RTPS framed sample 구분.

## WireSchema / IR / conversion (D04/D09/D11/D17)
WireNode에 type octet/knowledge, explicit base/discriminator/element/key/alias refs, enum literals/bit flags/fields, member flags/labels 및 bounds/defaults 명시. WireName absent/hash/full 구분. raw flags/annotation은 DTO 권위, WireSchema는 검증된 projection. Validate_graph는 graph index/edge/domain/flags/bounds/duplicates/recursion 검증, missing evidence → Indeterminate/InsufficientInformation. no fabricated name/default.
Assignability target(reader)←source(writer) 방향의 pure schema pair 판정 추가. Normal negative verdict와 Status 분리; visited pair Pending/Done과 recursion condition 사용, pending을 자동 true로 처리하지 않는다. ConversionStep nested-plan/try_construct 필드 추가. all exact rule/strong assignability 검증은 미완.
IR은 semantic graph; schema pin/projection/root/explicit refs/recursive edge. static host GEN과 dynamic plan이 read-only IR 공유. WirePlan profile+IR+instructions/branch table immutable, control flow와 branch domain/bounds 검증. wire plan에는 storage slot 없음; layout binding 별도. Static bare decode는 validated explicit encoding/endian/format; static runtime STAT/COMMON/CDR만. No per-field string lookup or runtime IR in static. 최대 size와 actual size 분리.

## Profile / Core (D06/D08/D09/D10/D11)
OMG DDS-XTypes 1.3 §7.6.3.1.2 Table 60 및 DDSI-RTPS 2.5 §10.5 Table 10.3 실제 값 대조:
| Version/ext | Format | XTypes 1.3 BE/LE | RTPS 2.5 BE/LE |
|---|---|---|---|
| XCDR1 FINAL | Plain | 0000/0001 | 0000/0001 |
| XCDR1 APPENDABLE | Plain | 0000/0001 | 0000/0001 |
| XCDR1 MUTABLE | ParameterList | 0002/0003 | 0002/0003 |
| XCDR2 FINAL | Plain | 0006/0007 | 0010/0011 |
| XCDR2 APPENDABLE | Delimited | 0008/0009 | 0014/0015 |
| XCDR2 MUTABLE | ParameterList | 000a/000b | 0012/0013 |

Bare profile HeaderEdition=None; framed requires explicit XTypes13/Rtps25. Root type and format validated, no payload guessing or retry. allowed_header_ids bitset numeric IDs 0..31, NOT DDS DataRepresentation QoS ID. Unknown/vendor header out of R2 scope. Map profile applicable only XCDR2 relevant nonprimitive map, otherwise NotApplicable. legacy padded length only explicit XCDR1 PL member compatibility. RTPS low 2 options bits trailing padding; explicit sample boundary; exact/prefix semantics separate. XML data representation separate profile.
Actual pinned Core:
- Encapsulation.h WireContext RTPS(Table 60) and XTYPES(own four-byte framing), latter neither RTPS2.5 nor standalone two-byte ENC_HEADER. inspect/read do not auto change version/endian; finish_rtps_encapsulation pads. Rtps25 adapter needs separate reviewed bridge; until tested return Unsupported, no input mutation.
- CdrBuffer::configure_decode_budgets(callback_elements,bulk_bytes,max_depth): idle, depth 1..128; callback/member units distinct from primitive bulk bytes, guard depth != schema depth. detail/DecodeBudget.h restores snapshot on rollback; sample replacement resets counters. No public exact attempted counter in inspected API.
- R2 one OperationBudget, atomic checked charge; successful charges remain after operation failure; depth guard restores active depth only. Conservative one-time Core allowance reservation before outer decode (callback work→steps, bulk allowance+input bytes→bytes, checked sum); configure after input setup, no reset/retry within operation. Nested callbacks share Core budget and semantic steps/items. Failure terminates operation; no refund. Not exact attempted work or allocation cap. Explicit capacity/OOM, separate memory policy. If conservative reservation unacceptably rejects valid operation, require evidence and Core change decision, no bypass.
- CdrSizeCalculator scalar/array/string/wstring/sequence/optional/dheader/emheader/parameter_header/sized_member_header/ScopedOrigin/RTPS padding; not schema validator. Reuse writer size decisions. CollectionCodec explicit PrintedV13/Counted, zero-byte counted elements allowed, min_element_bytes lower bound. No duplicate byte engine. Strong decode/atomic Bytes, direct caller buffer partial with written=0 on failure, prefix consumed published only on success.
- §7.6.8 canonical KeyHolder: FINAL aggregate projection, if keys present remove nonkeys, order by MemberId, recursive aggregate projection, bare XCDR2 BE, zero padding. Max<=16 zero extend, max>16/proven Unbounded MD5, Unknown fails. Never use current sample size instead of maximum. Arbitrary recursive/union/collection size and keyless policy OPEN. KeyErased follows own sample rules.

## Remaining design before independent review
LOOK: verified closure per root, SCC all-or-none publication, query/equivalence/snapshot/session/cursor/expiry token, bounded sessions/records/reply, deterministic expiry, no callback with lock. Exact Annex D request/reply DTO mapping open.
REGISTRY: participant generation+token, same name/identity idempotence candidate, conflicting identity reject, all closure pins atomically with registration, aliases share pins; explicit lock ordering.
MATCH: reader/writer revisions and pending request ticket; stale reply rejected, incomplete evidence pending; representation negotiation and force-validation/coercion exact clauses open.
FRONT: explicit resolver, normalized source identity, include cycles/bounds, parse session transactional publication, IDL/XML roots; XSD/JSON separate scope.
SUP/GEN: static typed direct code plus metadata, dynamic compiled pair+owning schema/layout/identity, SUP_CONVERT only bridge. deterministic generated paths/content; DDS registration/transport external.
Physical install/link DAG, DTO leaf declarations, exact PSM mapping, class migration, all diagrams and compiler checks remain. No independent submission or implementation. D1 No-Go.

## Evidence
XTypes 1.3 official https://www.omg.org/spec/DDS-XTypes/1.3/PDF: printed pp110–113,117–118,215–216,237–241 text; PDF screenshot indices 125,230 succeeded, 132,252 inaccessible. DDSI-RTPS 2.5 uploaded formal-22-04-01.pdf Table 10.3 printed p195 text.
Core pinned blobs: CdrBuffer.h f2997740652c6f110f22ace7ae486f3664c4724c; detail/DecodeBudget.h 9ecb3bd720aa212e14a7238d5d6fcca9aa89ecb1; Encapsulation.h 6f82ab983314ec6159d0c79c82c7a6a8b0a0b0af; CollectionCodec.h 1ae1445fd779ffe946a393951c5fe6c0e1bcd11c; CdrSizeCalculator.h 08b9a7fa0c232f7b6de06cef0a91c9e24bec01c9.
Previous directly inspected normative Modern archives documented in docs/reviews/R0_34_PSM2012_REFERENCE.md; sources SHA256 274393470373c19257bf1f281616a6027dceeffa3ea07dc0ab429f28090ac44c, api-docs d197670bf3818fa4aac515ffdda16d0db78b33f711bb056dfed72b3a4bae8d01. This session archive recovery failed (no exact Library title match, container DNS). Reuse historical audit but do not claim fresh exact archive inspection. 2012 TDynamicType/TDynamicData versus Annex C Builder/Descriptor distinction and TypeKind/bounds discrepancies retained. Exact PSM mapping remains OPEN.
