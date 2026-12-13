# R2.3 final-review sequence diagrams

Basis 1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4; 14 conceptual flows revised against R2.3 contracts. Historical R2.2 flow trace is not a current proof; diagram messages may describe several internal actions, not actual call graph. Failures stop publication; no claim of render/AST/runtime validation. Existing R2.1 diagrams preserved as historical.

## Q01 — 공통 예산 및 오류

```mermaid
sequenceDiagram
participant U as Caller
participant B as OperationBudget
participant C as pinned CDR
participant A as Owner account
U->>B: charge and enter
alt admission failure
 B-->>U: status; no failed debit
else admitted
 U->>B: reserve_core_decode when required
 alt reservation failure
  U->>B: record_failure and leave
 else reserved
  U->>A: reserve measured capacity
  alt allocation rejected
   U->>B: record_failure and leave
  else admitted
   U->>C: execute with local allowance
   alt failure
    U->>C: local rollback
    U->>A: release actual candidate
    U->>B: record_failure
   else success
    C-->>U: completed result
   end
   U->>B: leave
  end
 end
end
Note over B,A: successful logical debit never refunded; cleanup needs no new credits
```

## Q02 — 다중 root 불변 발행

```mermaid
sequenceDiagram
participant U as Caller
participant D as TypeGraphDraft
participant A as TypeArenaBuilder
participant M as DeclarationMetadata
U->>D: owner-bound edits and roots
U->>D: publish_draft(roots,budget,output)
alt empty or foreign or undefined roots
 D-->>U: error; unchanged
else admitted
 D->>A: remap reachable union once
 A->>A: freeze and semantic validation
 alt freeze failed
  D-->>U: error; unchanged
 else candidate frozen
  D->>M: copy and remap sidecars once
  alt metadata or quota failed
   D-->>U: old output and draft unchanged
  else complete
   D-->>U: ordered TypeRefs, same arena
  end
 end
end
```

## Q03 — NativeData 및 원자적 변경

```mermaid
sequenceDiagram
participant U as Caller
participant L as ValueLayout
participant N as NativeData
participant J as StagedWrite
U->>L: compile exact TypeRef
alt layout success
 U->>N: create(layout,initial,limits)
 alt valid root
  U->>N: resolve_existing or resolve_for_write
  N-->>U: checked address or intent
  U->>N: apply_write
  N->>J: begin_write when staging required
  J->>J: validate and prepare affected candidate
  alt prepare succeeds
   J->>J: commit and recheck authority
   alt commit Ok
    J-->>N: publication complete
   else rejected
    J->>J: abort
   end
  else prepare fails
   J->>J: abort
  end
  N-->>U: status; old data unchanged on failure
 else failure
  N-->>U: no new root
 end
else failure
 L-->>U: unchanged output
end
```

## Q04 — Loan 권한과 호출 범위 pin

```mermaid
sequenceDiagram
participant R as NativeData
participant P as Parent LoanLease
participant C as Child LoanLease
participant S as StorageState
participant B as PayloadState
R->>S: loan explicit mode
alt admitted
 S-->>P: control and token
 P->>S: loan strict descendant
 alt child admitted
  S-->>C: child token; parent suspended
  P->>S: premature return
  S-->>P: Precondition; unchanged
  C->>S: scoped read / write
  S->>B: call-local physical pin
  B-->>C: checked result; release pin
  P->>S: return_loan(child)
  S-->>P: resume parent
 end
 R->>S: return_loan(parent)
 S-->>R: root authority restored
else failure
 S-->>R: unchanged
end
Note over S,B: destruction revokes control and detaches payload; only active scoped access retains data
```

## Q05 — Static/Dynamic 준비 및 KeyHash

```mermaid
sequenceDiagram
participant U as Caller
participant P as Profile admission
participant I as IR and SIZE
participant D as Dynamic support
participant S as Static support
U->>P: validate TX and bounded RX capabilities
alt invalid or unsupported
 P-->>U: reject before Core
else admitted
 alt dynamic
  U->>I: lower and prove_size per profile
  opt requested keyed support
   I->>I: decide_key_hash with independent maximum or witness
  end
  I->>D: compile/bind immutable TX and RX plans
  D-->>U: status; publish only all required plans proven
 else static
  U->>S: create with reviewed typed codec and publish traits
  S-->>U: independent support or rejection
 end
end
Note over I,D: keyless root does not request canonical hash; missing proof is not MD5 decision
```

## Q06 — 직렬화·역직렬화 및 실패 출력

```mermaid
sequenceDiagram
participant U as Caller
participant E as DynamicEncoder
participant D as DynamicDecoder
participant N as NativeData
participant C as pinned CDR
participant J as StagedWrite
U->>E: encode_atomic or encode_direct
E->>N: bind_read
E->>C: encode through guarded read; typed block when admitted
alt encode Ok
 E-->>U: publish bytes or written
else failure
 E-->>U: owned bytes unchanged; direct written=0; discard scratch
end
U->>D: exact or explicit bounded prefix
D->>D: validate RX profile/extent and reserve budget
D->>N: private begin_decode
alt stage admitted
 D->>J: prepare_collection and fill_collection_block
 J->>C: trusted fill candidate once
 C-->>J: result
 alt full frame and semantics valid
  D->>J: seal_verified_decode
  D->>J: commit
  alt commit Ok
   D-->>U: Ok; publish consumed only now
  else commit rejected
   D->>J: abort
   D-->>U: target and consumed unchanged
  end
 else failure
  D->>J: abort
  D-->>U: target and consumed unchanged
 end
else failed admission
 D-->>U: unchanged
end
Note over U,E: public serialize_into failure written=0 and span unchanged; owned-copy fallback
```

## Q07 — DTO / evidence / native / 광고

```mermaid
sequenceDiagram
participant U as Caller
participant W as TW existing DTO
participant I as TYPEID
participant N as TOBJ_IMPORT
U->>W: decode_object_exact with edition and extent
alt parse failed
 W-->>U: stop; no proof
else parsed
 U->>I: verify_closure, same budget
 alt incomplete or invalid or unsupported
  I-->>U: unchanged evidence
 else verified
  I-->>U: immutable scoped proof
  opt Complete native requested
   U->>N: import_complete exact root
   N-->>U: semantic validation then TypeRef or unchanged
  end
  opt paired ordinary advertisement
   U->>I: verify_ordinary_mapping
   alt mapping Ok
    U->>I: describe_information
    alt description Ok
     U->>W: encode_information
     W-->>U: status and bytes on success
    end
   end
  end
 end
end
```

## Q08 — Reader ← Writer 호환성

```mermaid
sequenceDiagram
participant U as Matcher / caller
participant S as Schema adapters
participant C as COMP
participant D as DynamicTypeSupport
U->>S: target native and source verified evidence
alt schema projection fails
 S-->>U: no plan
else valid schemas
 U->>C: check_wire_assignability(TargetSchema,SourceSchema,context)
 alt Status failure
  C-->>U: unchanged result
 else Ok with negative or unknown
  C-->>U: verdict; no executable plan
 else admitted positive
  U->>C: compile_conversion(target TypeRef,SourceSchema,context)
  alt plan Ok
   U->>D: bind_reader with admitted writer/profile and conversion
   D-->>U: status; immutable decoder on Ok
  else unsupported or failed
   C-->>U: unchanged plan
  end
 end
end
```

## Q09 — SourceResolver 및 parser 정책

```mermaid
sequenceDiagram
participant U as Caller
participant P as Provider
participant R as SourceResolver
participant B as Scope and Builder
U->>P: load_uri or load_document
P->>P: admit bounded parser memory policy
alt backend not admitted
 P-->>U: Unsupported
else admitted
 opt URI root or include
  P->>R: resolve_source with remaining cap
  R-->>P: owning source or error
 end
 P->>P: parse only admitted sources
 alt source or parse failure
  P-->>U: unchanged ModelDocument; optional bounded diagnostic
 else declarations complete
  P->>B: publish_draft explicit roots
  B-->>P: status and roots on Ok
  P-->>U: complete document only on success
 end
end
```

## Q10 — 독립 PSM과 공통 native authority

```mermaid
sequenceDiagram
participant U as Application
participant P as Selected PSM
participant F as FactoryContext
participant B as BindingDataReference
participant N as NativeData or LoanLease
U->>P: checked operation
opt factory work
 P->>F: admit expected epoch
 F-->>P: status and context
end
alt admission and handle valid
 P->>B: read/write/loan or bulk
 B->>N: resolve once, native operation
 N-->>B: status and output on Ok
 B-->>P: native result
else rejected
 P->>P: retain prior output and authority
end
P->>P: translate_failure per exact binding
P-->>U: standalone public mapping pending per-method validation S05-A/B/C and S08
```

## Q11 — Lookup 조립·검증·페이지

```mermaid
sequenceDiagram
participant C as DDS Core
participant L as TypeLookupStore
participant V as TYPEID
C->>L: begin_assembly
alt admitted
 loop correlated replies
  C->>L: stage_reply
  alt matching valid reply
   C->>L: progress
   opt missing roots
    C->>L: expect_reply new request
   end
  else stale or conflict
   L-->>C: reject; conflict may close private assembly
  end
 end
 C->>L: verify_and_publish if ready
 L->>V: verify closure and mapping
 V-->>L: status
 L->>L: locked current_tick and correlation/deadline recheck
 L-->>C: atomic verified publication or bounded pending policy
else admission failure
 L-->>C: unchanged
end
opt remote query
 C->>L: get_dependencies or get_types
 L-->>C: bounded page / reply only on Ok
end
```

## Q12 — 등록 이름과 독립 endpoint pin

```mermaid
sequenceDiagram
participant C as ParticipantRegistration
participant R as TypeRegistry
participant L as TypeLookupStore
C->>C: validate correspondence and immutable execution copy
C->>R: private register_support_batch
R->>L: verified cache admission and prepare closure pins
alt valid and current
 R->>R: nonthrow atomic name/token publication
 R-->>C: tokens
 C->>R: pin_support_endpoint
 R->>L: independent advertisement reservation
 alt token recheck Ok
  R-->>C: EndpointSupportLease (evidence + execution)
  C->>R: unregister_type
  R-->>C: status; accepted name release
  Note over C,L: endpoint evidence and immutable execution remain pinned
 else stale
  R-->>C: unchanged output; release prepared pin
 end
else failure
 R-->>C: registry/output unchanged; release prepared pins
end
Note over R,L: independent valid cache admission may remain
```

## Q13 — Matching 및 pending evidence

```mermaid
sequenceDiagram
participant C as DDS Core
participant M as MATCH
participant L as TypeLookupStore
C->>M: match reader and writer snapshots
M->>M: representation mapping and reader policy
alt invalid or representation rejected
 M-->>C: error or incompatible, no positive
else admitted
 M->>L: find exact verified roots
 alt absent and permitted legacy policy
  M-->>C: scoped name result
 else missing requestable evidence
  M-->>C: PendingMatch
  C->>M: resolve_pending current snapshots
  M->>L: current_tick and store incarnation
  M->>M: check incarnation/revision/request/deadline
  M-->>C: advisory decision or unchanged failure
  C->>C: recheck endpoint revisions/deadline before association commit
 else sufficient evidence
  M->>M: directed identity or assignability
  M-->>C: compatible/incompatible/indeterminate
 end
end
```

## Q14 — TypeSupport 및 Attachment

```mermaid
sequenceDiagram
participant U as Application / Core
participant S as TypeSupport
participant E as Concrete support
participant A as CdrSampleAttachment
participant L as CdrBufferLease
U->>S: borrow_data or typed borrow
alt valid synchronous reference
 U->>S: serialize or deserialize
 S->>E: one sample-level dispatch
 E-->>U: status and completed result
else invalid
 S-->>U: reject unchanged
end
opt print
 U->>S: print_data
 S->>E: bounded data_to_string
 Note over S: write sink only after successful render
end
opt attachment independent of conversion
 U->>A: set_cdr_buffer(bytes,profile)
 alt reserve/validate/copy Ok
  A->>A: atomic immutable pair
  U->>A: get_cdr_buffer
  A-->>L: lease pins pair and quota
  U->>A: clear or replace
  L-->>U: old bytes and get_profile from same snapshot
 else rejected
  A-->>U: old pair unchanged
 end
end
```
