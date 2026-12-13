# I03 — Current sequence diagrams (design only)

기준 `e0281e782812e144d10ac538217b3286f022ab43`. 기존 구현과 승인 전 신규 계약을 구분한다. 화살표는 논리적 호출/결과 흐름이며 반드시 직접 함수 호출 또는 물리 링크를 뜻하지 않는다. 실패 분기는 중단, partial output/authority 금지. Mermaid source only; 렌더 미검증.

## Q01 — 공통 예산과 오류 전달

관리 모듈: Common,Serialization,DynamicData. 논리 작업량과 실제 allocation quota 및 Core local rollback은 서로 다른 회계. 첫 terminal failure만 기록; cleanup 신규 budget 불필요.

근거: [RESOURCE_FAILURE_CONTRACT.ko.md](../RESOURCE_FAILURE_CONTRACT.ko.md).

```mermaid
sequenceDiagram
participant U as Caller
 participant B as OperationBudget
 participant X as Execution adapter
 participant C as Pinned dds-cdr
 participant A as Owner allocator
 U->>X: validated operation and limits
 X->>B: charge / enter
 alt quota or depth rejected
   B-->>X: unchanged failed charge
   X->>B: record_failure
   X-->>U: typed status, output unchanged
 else admitted
   X->>B: reserve_core_decode if decode
   X->>C: configure local allowance once
   X->>A: reserve candidate capacity if needed
   alt failed decode or allocation
     X->>C: rollback local transaction
     X->>A: release actual candidate storage
     X->>B: record_failure / leave
     X-->>U: error; consumed operation credits retained
   else completed
     X->>B: leave
     X-->>U: success
   end
 end
```

## Q02 — 타입 편집·불변 발행

관리 모듈: TypeModel,TypeBuilder,LanguageBinding. 기존 TypeGraphDraft::build / TypeArenaBuilder::freeze 근거. publish_draft multi-root API는 설계 후보; 기존 단일 root build를 완전한 batch 구현으로 간주하지 않음.

근거: [SOURCE_SYMBOL_AUDIT_B09.ko.md](../SOURCE_SYMBOL_AUDIT_B09.ko.md), [SOURCE_SYMBOL_AUDIT_B06.ko.md](../SOURCE_SYMBOL_AUDIT_B06.ko.md).

```mermaid
sequenceDiagram
participant U as Binding / caller
 participant D as TypeGraphDraft
 participant A as TypeArenaBuilder
 participant M as DeclarationMetadata
 U->>D: owner-bound reserve / define / import
 U->>D: edit or set_collection_identity
 alt prospectively validated edit
   D->>D: candidate and validate original root
   alt failed validation
     D->>D: rollback previous state
     D-->>U: failure
   else valid
     D-->>U: staged change retained
   end
 else deferred semantic validation
   D-->>U: staged change retained
 end
 U->>D: publish_draft with shared budget
 D->>A: remap reachable nodes and dependencies
 A->>A: freeze and validate
 alt invalid or exhausted
   A-->>U: failure, no new published type
 else frozen candidate
   A-->>D: immutable arena
   D->>M: copy/remap sidecars and validate
   alt metadata failure
     D-->>U: prior output unchanged
   else complete
     D-->>U: owning TypeRef roots
   end
 end
```

## Q03 — NativeData 생성·조회·쓰기

관리 모듈: DynamicData,TypeModel. layout snapshot과 live owner authority 구분. primitive block은 원소별 instance record 생성 금지; Unknown required default는 명시 초기값 필요.

근거: [COMPOSITE_DATA_DETAIL.ko.md](../COMPOSITE_DATA_DETAIL.ko.md), [DYNAMIC_DATA_STORAGE.ko.md](../DYNAMIC_DATA_STORAGE.ko.md).

```mermaid
sequenceDiagram
participant U as Caller
 participant L as ValueLayout
 participant N as NativeData
 participant J as StagedWrite
 U->>L: compile exact TypeRef
 U->>N: create layout, initial values, limits
 alt missing required default or allocation failure
   N-->>U: no new owner
 else valid
   N-->>U: live root
   U->>N: resolve_existing for read
   N-->>U: checked address or absent / error
   U->>N: resolve_for_write
   N-->>U: revision-bound WriteIntent
   U->>N: apply_write
   N->>J: begin_write when staging required
   J->>J: prepare affected candidate and check quotas
   alt valid and current
     J->>N: commit, advance revision
     N-->>U: Ok
   else stale, invalid or exhausted
     J->>J: abort
     N-->>U: unchanged value and revision
   end
 end
```

## Q04 — 중첩 Loan 권한 및 반환

관리 모듈: DynamicData,LanguageBinding. 한 활성 root chain; parent suspended, descendant strict, read-only 승격 금지. 기존 typed preview와 새 generic loan 계약 혼용 금지.

근거: [COMPOSITE_DATA_DETAIL.ko.md](../COMPOSITE_DATA_DETAIL.ko.md), [LANGUAGE_BINDING_DETAIL.ko.md](../LANGUAGE_BINDING_DETAIL.ko.md).

```mermaid
sequenceDiagram
participant R as NativeData
 participant P as Parent LoanLease
 participant C as Child LoanLease
 participant S as StorageState
 R->>S: loan(scope,mode)
 S-->>P: token and pin
 P->>S: loan strict descendant
 S-->>C: child token, suspend parent
 R->>S: direct mutation or early parent return
 S-->>R: Precondition, authority unchanged
 C->>S: return_loan matching child
 S-->>P: resume parent authority
 P->>S: return_loan through root
 S-->>R: root mutation permitted
 Note over S,C: root or ancestor destruction revokes authority; physical pins may remain
```

## Q05 — 정적·동적 계획 및 KeyHash

관리 모듈: Serialization,TypeCompatibility,TypeSupport. Static runtime에는 DAT/IR/SIZE 링크 강제 금지. static proof는 생성 시 또는 hand-authored fixture; ddsgen deferred. KeyHash maximum proof와 현재 sample 길이 분리.

근거: [SERIALIZATION_DETAIL.ko.md](../SERIALIZATION_DETAIL.ko.md), [WIRE_PLAN_BOUNDARIES.ko.md](../WIRE_PLAN_BOUNDARIES.ko.md), [STANDARD_REVIEW_KEY_SCC.ko.md](../STANDARD_REVIEW_KEY_SCC.ko.md).

```mermaid
sequenceDiagram
participant U as Caller
 participant P as Profile validation
 participant I as IR and SIZE
 participant D as DYN binding
 participant S as Static support
 U->>P: explicit encoding, endian, map and framing
 alt unsupported executable profile
   P-->>U: reject before Core
 else dynamic
   U->>I: lower schema and prove_size
   I->>I: decide_key_hash from legal maximum proof
   alt proof missing for requested key contract
     I-->>U: unsupported or insufficient information
   else supported
     I->>D: compile WirePlan and bind exact ValueLayout
     D-->>U: immutable plan and BoundKeyHash
   end
 else static
   U->>S: create from reviewed typed codec / proof
   S-->>U: independent support
 end
```

## Q06 — 직렬화·역직렬화와 실패 복구

관리 모듈: Serialization,DynamicData,Common. encode_direct 실패한 unpublished span bytes 폐기; written=0. encode_atomic 기존 owned output 불변. Prefix consumed 실패 시 기존 값 유지; exact extent 요구. malformed/resource failure를 try_construct로 복구하지 않음.

근거: [RESOURCE_FAILURE_CONTRACT.ko.md](../RESOURCE_FAILURE_CONTRACT.ko.md), [WIRE_PLAN_BOUNDARIES.ko.md](../WIRE_PLAN_BOUNDARIES.ko.md), [TYPE_SUPPORT_PUBLIC_PRINT_CDR.ko.md](../TYPE_SUPPORT_PUBLIC_PRINT_CDR.ko.md).

```mermaid
sequenceDiagram
participant U as Caller
 participant E as DynamicEncoder
 participant D as DynamicDecoder
 participant C as dds-cdr
 participant J as StagedWrite
 U->>E: encode_atomic or encode_direct
 E->>E: checked revision-bound read
 E->>C: encode using pinned rule profile
 alt complete
   E-->>U: publish bytes or written
 else error
   E-->>U: prior owned bytes unchanged; direct scratch discarded
 end
 U->>D: exact or explicit bounded prefix
 D->>D: validate extent, plan, conversion, reserve budget
 D->>J: begin_write same owner account
 loop validated field or typed block
   D->>C: decode
   C-->>D: value or error
   D->>J: prepare semantic value on successful read
 end
 alt complete valid extent and stage current
   D->>J: commit
   D-->>U: Ok and consumed if prefix
 else invalid, exhausted or stale
   D->>C: rollback local read where applicable
   D->>J: abort
   D-->>U: old value and consumed unchanged on failure
 end
```

## Q07 — TypeObject 검증과 TypeInformation

관리 모듈: TypeObject,TypeModel,TypeBuilder. DTO parse와 canonical hash/closure proof, Native import, source witness 별개. SCC/edition 지원 미결; 일반 SCC 광고 금지.

근거: [TYPEOBJECT_EVIDENCE.ko.md](../TYPEOBJECT_EVIDENCE.ko.md), [TYPE_INFORMATION.ko.md](../TYPE_INFORMATION.ko.md), [SOURCE_SYMBOL_AUDIT_B07.ko.md](../SOURCE_SYMBOL_AUDIT_B07.ko.md), [SOURCE_SYMBOL_AUDIT_B08.ko.md](../SOURCE_SYMBOL_AUDIT_B08.ko.md).

```mermaid
sequenceDiagram
participant U as Caller
 participant W as TW
 participant I as TYPEID
 participant N as TOBJ_IMPORT
 U->>W: canonical candidate bytes and explicit extent
 W-->>U: parsed DTO or failure
 U->>I: verify_closure of parsed set
 alt missing or conflicting identity evidence
   I-->>U: no verified root publication
 else verified root
   I-->>U: immutable scoped evidence
   opt verified Complete native import requested
     U->>N: import_complete
     N->>N: existing arena builder and sidecars
     N-->>U: valid TypeRef or unchanged output
   end
   opt paired ordinary advertisement
     U->>I: verify_ordinary_mapping
     I->>I: describe_information with exact extents
     U->>W: encode_information on success
     W-->>U: bounded description bytes
   end
 end
```

## Q08 — 호환성 판단과 변환계획

관리 모듈: TypeCompatibility,Serialization,TypeDiscovery. Reader target <- writer source. Status와 verdict 분리. positive relation도 모든 sample 변환 성공을 보장하지 않음; active recursion은 Indeterminate.

근거: [TYPE_COMPATIBILITY_DETAIL.ko.md](../TYPE_COMPATIBILITY_DETAIL.ko.md).

```mermaid
sequenceDiagram
participant U as Matcher / caller
 participant S as Schema adapters
 participant C as Compatibility
 participant D as DynamicDecoder
 U->>S: native target and verified writer evidence
 S-->>U: immutable wire schema views or error
 U->>C: check_wire_assignability with context
 C->>C: reader policy, base and strong rules
 alt NotAssignable or Indeterminate
   C-->>U: verdict; no executable plan
 else proven supported relation
   U->>C: compile_conversion
   alt missing construction rule
     C-->>U: Unsupported or InsufficientInformation
   else valid plan
     C-->>U: immutable conversion actions
     U->>D: bind exact writer profile and target snapshot
     D-->>U: bound decoder or unchanged output
   end
 end
```

## Q09 — Runtime IDL/XML source provider

관리 모듈: TypeParser,TypeBuilder,LanguageBinding. Optional provider; XML DOM memory separate from source byte cap; no implicit network/loader. IDL grammar remaining; ddsgen not linked.

근거: [TYPE_PARSER_DETAIL.ko.md](../TYPE_PARSER_DETAIL.ko.md), [RESOURCE_FAILURE_CONTRACT.ko.md](../RESOURCE_FAILURE_CONTRACT.ko.md).

```mermaid
sequenceDiagram
participant U as Caller / full PSM
 participant P as ExternalTypeSource
 participant R as SourceResolver
 participant B as Scope and Builder
 U->>P: load_uri or load_document
 P->>R: resolve_source with policy and remaining cap
 R-->>P: canonical source or error
 loop admitted declarations and includes
   P->>B: reserve, define, resolve
 end
 P->>B: validate and publish_draft
 alt complete document valid
   B-->>P: immutable roots
   P-->>U: owning ModelDocument
 else source / parse / validation failure
   P->>P: discard private session
   P-->>U: bounded diagnostic and unchanged output
 end
```

## Q10 — Traditional / Modern façade

관리 모듈: LanguageBinding,DynamicData,TypeBuilder. PSM独立, per-method status/nil/throw/return mapping pending S05. Factory retire stops new factory operations; existing independent values remain governed by own authority.

근거: [LANGUAGE_BINDING_DETAIL.ko.md](../LANGUAGE_BINDING_DETAIL.ko.md), [RESOURCE_FAILURE_CONTRACT.ko.md](../RESOURCE_FAILURE_CONTRACT.ko.md).

```mermaid
sequenceDiagram
participant U as Application
 participant P as Selected PSM facade
 participant F as FactoryContext
 participant B as BindingDataReference
 participant N as NativeData / LoanLease
 U->>P: create or access data
 opt factory operation
   P->>F: admit expected epoch
   F-->>P: context or Precondition
 end
 P->>B: checked handle operation
 B->>N: native read / write / loan
 N-->>B: status and candidate result
 B-->>P: native result
 P->>P: translate_failure per binding method
 P-->>U: exact PSM result when ABI verified
```

## Q11 — TypeLookup 수신 조립 및 광고 페이지

관리 모듈: TypeDiscovery,TypeObject. Core owns RPC/clock/peer; bounded store only. Partial data never evidence. Page token tied to peer/root/store/snapshot/deadline; consumed replay policy pending S12.

근거: [TYPE_DISCOVERY_DETAIL.ko.md](../TYPE_DISCOVERY_DETAIL.ko.md).

```mermaid
sequenceDiagram
participant C as DDS Core
 participant L as TypeLookupStore
 participant V as TYPEID
 C->>L: begin_assembly(peer,request,roots,now)
 L-->>C: local ticket
 loop correlated replies until complete
   C->>C: send existing standard RPC
   C->>L: stage_reply
   L-->>C: progress or missing IDs
   opt more dependencies
     C->>L: expect_reply for new request
   end
 end
 C->>L: verify_and_publish
 L->>V: verify_closure and required mapping
 V-->>L: proof or explicit failure
 L-->>C: atomic admission or bounded retained session
 opt remote query
   C->>L: get_dependencies or get_types
   L-->>C: pinned page / bounded reply
 end
```

## Q12 — 등록과 독립 Endpoint pin

관리 모듈: TypeDiscovery,TypeSupport,TypeObject. Paired registration/static no-native registration seam unresolved A05/A07/S05. Verified cache entry may remain after failed registration; not global rollback. Core owns endpoint.

근거: [TYPE_DISCOVERY_DETAIL.ko.md](../TYPE_DISCOVERY_DETAIL.ko.md), [TYPE_SUPPORT_COMMON.ko.md](../TYPE_SUPPORT_COMMON.ko.md).

```mermaid
sequenceDiagram
participant C as DDS participant
 participant R as TypeRegistry
 participant L as TypeLookupStore
 C->>R: register batch or paired batch
 R->>L: admit verified evidence and prepare pins
 alt all valid and revision current
   R->>R: atomic name/token publication
   R-->>C: registration tokens
   C->>R: pin_endpoint or paired pin
   R->>L: independent advertisement pin
   R-->>C: lease if token still current
   C->>R: unregister_batch
   R->>R: release final name pin
   Note over C,L: independent endpoint lease survives unregister
 else validation, quota or revision failure
   R->>L: release prepared pins
   R-->>C: unchanged registry and output
 end
```

## Q13 — Endpoint type matching / pending

관리 모듈: TypeDiscovery,TypeCompatibility. Representation ID != encapsulation ID. Compatible is type+representation only; no association ownership. Missing vs absent vs invalid separate.

근거: [TYPE_DISCOVERY_DETAIL.ko.md](../TYPE_DISCOVERY_DETAIL.ko.md).

```mermaid
sequenceDiagram
participant C as DDS Core
 participant M as EndpointMatcher
 participant L as TypeLookupStore
 C->>M: match immutable endpoint snapshots
 M->>M: validate representation and reader policy
 M->>L: find required verified roots
 alt absent and approved name fallback applies
   M-->>C: policy-scoped decision
 else evidence missing but requestable
   M-->>C: PendingMatch with request and deadline
   C->>C: request evidence through existing discovery
   C->>M: resolve_pending with current snapshots
   M->>M: recheck incarnation, revisions, request, deadline
   M-->>C: fresh decision or Precondition
 else verified or invalid
   M->>M: evaluate identity or assignability when admitted
   M-->>C: Compatible / Incompatible / Indeterminate
 end
```

## Q14 — TypeSupport 공통 실행 및 CDR attachment

관리 모듈: TypeSupport,Serialization. One sample-level dispatch; static independent. Buffer conversion != attachment; immutable lease, no pass-through or persistent quota claim before S05/A09.

근거: [TYPE_SUPPORT_COMMON.ko.md](../TYPE_SUPPORT_COMMON.ko.md), [TYPE_SUPPORT_PUBLIC_PRINT_CDR.ko.md](../TYPE_SUPPORT_PUBLIC_PRINT_CDR.ko.md).

```mermaid
sequenceDiagram
participant U as Application / DDS Core
 participant S as TypeSupport
 participant E as Concrete support
 participant A as CdrBufferAttachment
 U->>S: borrow_data or typed borrow
 S-->>U: binding-checked ref
 U->>S: serialize or deserialize
 S->>E: single sample-level virtual dispatch
 E-->>U: status and completed output
 opt diagnostic print
   U->>S: print_data
   S->>E: bounded data_to_string
   E-->>S: complete text or error
   Note over S: sink called only after successful render
 end
 opt independent attachment adapter
   U->>A: set_cdr_buffer
   A->>A: validate profile/extent, allocate candidate then swap
   U->>A: get_cdr_buffer
   A-->>U: immutable owning lease
   U->>A: clear or replace
   Note over U,A: previous lease still pins bytes
 end
```

