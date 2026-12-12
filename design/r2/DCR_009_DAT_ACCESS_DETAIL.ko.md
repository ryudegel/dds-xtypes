# DCR-009 — DynamicData 접근, 변환, 저장 자원 계약 (설계 전용)
기준 ab0c0bfdefd3256a6153885a4448e6f9b5cf6fec. DDS-XTypes 1.3 formal/2020-02-04 SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae, 실제 첨부 원문 pdftotext로 인쇄 p39,205–209 확인. Beta1 ptc/26-02-06 인쇄 p255–256도 대조. 본 문서는 DCR-001/002의 미결 native 계약을 구체화하며 정확한 PSM signature 전수 검증 및 D1 승인은 아님.

## 1. Map/selector/MemberId
- §7.2.2.4.3 인쇄 p39: portable map key는 signed/unsigned integer 및 narrow/wide string. alias 해제 후 이 범위만 필수 지원. bool/Byte/char/enum/float/aggregate는 1.3 필수 domain으로 확대하지 않고 Unsupported. key Kind와 payload 검증, bound 및 UTF 유효성 검사, 타입별 exact equality(정규화/대소문자 변환 없음). key는 불변; 값 변경만 허용, key 변경은 erase+insert 원자 transaction. MapValueSlots entries는 안정적인 삽입 순서 후보로 순회, 동일 키는 기존 entry 반환; 외부 정렬 보장 없음.
- §7.5.2.11.1: map name은 key의 string 표현. native parse/format 후보는 integer ASCII decimal canonical(음수 signed 허용, 부호·leading zero 및 whitespace의 비정규 표현 거부), string8 그대로, string16 UTF-8↔UTF-16 무손실 변환, embedded NUL은 IDL string representation 규칙에 맞춰 거절. 범위/인코딩/형식 실패는 InvalidArgument; unsupported key kind는 Unsupported. 구체 lexical grammar는 제품 선택이지 1.3 지정 아님. 출력은 성공 시에만 게시. map keys를 단순 hash나 locale compare로 동일시하지 않음.
- DataMemberHandle은 native capability. public MemberId 값만으로 storage/view/epoch가 다른 token을 재사용하지 않음. PSM adapter는 해당 view의 public ID→DataMemberHandle 테이블을 사용. aggregate는 선언 ID, atomic self는 MEMBER_ID_INVALID 문맥, collection/bitmask는 per-view generated ID. DiscriminatorSelector는 native union 전용으로 member ID 숫자와 분리. Beta1 §7.5.2.11.9는 ID 0으로 discriminator 접근을 명확히 함; 1.3 API mapping은 원문 union/discriminator 규칙 추가 감사 후 확정.
- index 0-based native. ExistingOnly는 실제 존재 값만, AllowInsertReservation은 optional/map key/sequence|string append intent만 발급. §7.5.2.11.9의 'one greater than current length' 문언과 zero-based 관례 차이는 1.4에도 존재하므로 S08에서 PSM adapter의 규범 결정 별도 유지. native append position = current size; gap reject. name/index lookup은 값/presence/length를 변경하지 않으며 예약된 ID read/loan은 NotFound. 실제 mutating write에서 token epoch 및 bounds 검증. token 발급 실패는 기존 ID/값 유지. 예약 table은 max_lookup_tokens 한도; structural mutation은 영향 subtree token revoke, ID 재사용 금지, 한도 초과 LimitExceeded.
- RuntimeMemberInfo는 type snapshot/존재/선언 ID/flags의 값 투영. get_descriptor는 facade에서 이를 MemberDescriptor로 복사한다. set_descriptor는 shared immutable TypeArena 수정 금지; 구조 변경 없는 동일 descriptor 검증 성공 후보, 변경 요구는 Precondition/Unsupported 후보. 표준 descriptor setter의 허용 범위와 정확한 반환 코드는 미결 S08로 명시(임의 표준 준수 주장 금지).

## 2. §7.5.2.11.9 primitive promotion 원문 allowlist
아래 표는 동일 kind를 제외한 직접 허용 간선. get은 declared→API kind, set은 API kind→declared; transitive closure 또는 C++ 일반 cast를 허용하지 않는다.
| from | to |
|---|---|
| Int8 | Int16, Int32, Int64, Float32, Float64, Float128 |
| Int16 | Int32, Int64, Float32, Float64, Float128 |
| Int32 | Int64, Float64, Float128 |
| Int64 | Float128 |
| UInt8 | Int16, Int32, Int64, UInt16, UInt32, UInt64, Float32, Float64, Float128 |
| UInt16 | Int32, Int64, UInt32, UInt64, Float32, Float64, Float128 |
| UInt32 | Int64, UInt64, Float64, Float128 |
| UInt64 | Float128 |
| Float32 | Float64, Float128 |
| Float64 | Float128 |
| Float128 | none |
| Char8 | Char16, Int16, Int32, Int64, Float32, Float64, Float128 |
| Char16 | Int32, Int64, Float32, Float64, Float128 |
| Byte | any primitive per text; conversion semantics ambiguous |
| Boolean | Int8, Int16, Int32, Int64, UInt8, UInt16, UInt32, UInt64, Float32, Float64, Float128 |

- enum exposes signed integer at least bit_bound; bitmask unsigned at least bit_bound; alias recursively ultimate base. These special accesses are checked independently from numeric promotion; setter must validate enumerator/bitmask domain. Byte is opaque in type model; 'any' conversion mapping needs explicit value semantics (Byte→numeric/Boolean/Char), do not silently make Byte equal UInt8. Float128 representation is binary128, host long double not assumed. Char8 code unit unsigned interpretation must be explicit; Char16 Unicode scalar validity enforced per accepted API/domain. Byte and enum unknown literals, bitmask unnamed bits remain precise edge decisions for S08.
- convert_access_value is DAT-only shared Traditional/Modern adapter semantics, not assignability or wire codec. API promotion failures leave output unchanged. read_collection_as/replace_collection perform same table elementwise, no partial output. Native typed writes are validated against declared kind; no double promotion. String8/16 whole scalar separate from indexed code unit; mutation that would create malformed UTF rejected, no partial codepoint state. 1.4 clarification DDSXTY14-13: string8 bound in octets and string16 in UTF16 code units; length octets distinct from element count, use explicit units not generic length.
- Bitmask flag access Boolean, index any bit within bound, get_item_count counts named set flags only. Bitset storage uses validated field widths/offsets/holder; 1.3 DynamicData bitset access not fully specified, native extension and PSM mapping remain separate. Multi-dimensional array index checked flatten in IDL order; count product checked. Union discriminator + branch update atomic, inactive branch read fails, no-branch valid when no matching/default case. Enum clear first declaration per §7.5.2.11.3, not @default literal used for construction. §7.5.2.11.5 aggregate equality ignores member order and treats missing required default as equivalent. map unordered equality is product decision (typed key/value pair equality), exact 1.3 generic equal-order tension must be recorded.

## 3. Storage resource / ownership contract
DataAccessLimits is distinct from operation budget. root factory receives explicit max live instance / token / loan / retained bytes policy. Count logical reachable records, plus actual retained capacity bytes charged by owning storage allocation ledger; checked multiplication/addition before allocation. Per-operation steps/items/bytes spent never refunded; lifetime memory reservation released on actual deallocation only. Candidate allocations charged concurrently with existing storage (peak budget), no cloning around cap. IDs monotonic checked; record slots may be reused only with fresh ID and invalid old token. Free record index internal to DAT; tombstones cannot accumulate indefinitely. Layout immutable and shared; separately budget layout compile, not each sample. root and nested loan state use same quota. Stage operation validates affected subtree loans and root revision, reserves and builds candidate, no-throw publication; failed operations leave old value/address/token semantics unchanged. Lease root destruction revokes access immediately, actual pinned storage remains until last lease drops. External synchronization for mutable data/loan, no implicit cross-thread mutation. Read-only layout shared.
- StagedWrite needs actual allocation strategy to satisfy no partial publication without whole sample copy; copy-on-write per affected subtree or mutation journal candidate, choose based on implementation performance. Not required to perform implementation before D1; algorithmic invariant is no allocation in commit and unaffected instance IDs unchanged. StorageState counters are contract fields, not a second semantic authority.
- New acceptance DAT-A12 promotion matrix all ordered pairs including negative narrowing, Float128 portability, enum clear vs creation; DAT-A13 map parsing/format/equality, alias, key collision, invalid UTF, quota, stable old handle; DAT-A14 discriminator vs member ID, optional absent/reservation, native append, root/child token misuse; DAT-A15 peak storage quota including staging and pinned leases, record reclaim, non-refunded work budget. None executed.

## 4. Review readiness
DAT declaration and draft header synchronized. Map domain and primitive promotion list are now explicit from 1.3; remaining S08 ambiguity and PSM operation exact mapping intentionally OPEN, not a full conformance claim. No compile or product modification. D1 No-Go.