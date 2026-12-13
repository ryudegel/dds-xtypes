# R2.3 final-review state diagrams

Basis 1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4. Conceptual lifecycles, not new production enums. S05 split into sample size and key proof. S01/S06 independent outputs no destructive transition of draft or verified evidence. S02/S03 distinguish authority vs physical release. Mermaid source, not rendered or model-checked.

## S01 — draft and publication

```mermaid
stateDiagram-v2
[*] --> Reserved
Reserved --> Defined: owner-bound definition
Defined --> Defined: staged edit
Defined --> Validating: explicit root union
Validating --> Defined: success or failure; draft survives
note right of Defined
Published snapshot is separate lifetime.
Only complete arena and metadata produce output.
end note
Defined --> [*]: destroy draft
```

## S02 — root authority

```mermaid
stateDiagram-v2
[*] --> Empty
Empty --> Live: create Ok
Live --> LoanChain: loan Ok
LoanChain --> Live: last valid return
Live --> StageOpen: begin_write or private begin_decode Ok
StageOpen --> Live: commit Ok or abort
Live --> Revoked: destruction or overwrite
LoanChain --> Revoked: revoke all
StageOpen --> Revoked: invalidate stage
Revoked --> Detached: detach payload
Detached --> Released: last scoped access releases
Released --> [*]
```

## S03 — LoanLease

```mermaid
stateDiagram-v2
[*] --> Active
Active --> Suspended: strict child admitted
Suspended --> Suspended: rejected early return
Suspended --> Active: child returned
Active --> Returned: valid explicit return
Active --> Revoked: root or ancestor revoke
Suspended --> Revoked: ancestor revoke or RAII destruction
Revoked --> Returned: drop control
Returned --> [*]
note right of Revoked
Ordinary lease retains no payload.
Only active scoped access may retain data.
end note
```

## S04 — StagedWrite

```mermaid
stateDiagram-v2
[*] --> Open: Edit or Decode admitted
Open --> Open: success or proven pre-mutation rejection
Open --> Poisoned: partial change failure or lost authority
Open --> Poisoned: commit invalid/stale
Open --> Verified: Decode only, seal after full validation
Open --> Committed: Edit only, checked no-throw publish
Verified --> Committed: authority recheck, no-throw publish
Verified --> Aborted: stale or abort
Open --> Aborted: abort or RAII
Poisoned --> Aborted: abort or RAII
Committed --> [*]
Aborted --> [*]
```

## S05a — sample maximum proof

```mermaid
stateDiagram-v2
[*] --> Explore
Explore --> Finite: exact maximum
Explore --> Unbounded: proven legal unbounded
Explore --> Unknown: insufficient proof
Explore --> Failed: invalid or exhausted
Finite --> [*]
Unbounded --> [*]
Unknown --> [*]
Failed --> [*]
```

## S05b — key decision proof

```mermaid
stateDiagram-v2
[*] --> KeyEligibility
KeyEligibility --> Keyless: root has no key
KeyEligibility --> Explore: keyed projection admitted
Explore --> Inline16: exact finite maximum at most 16
Explore --> Md5: exact finite maximum above 16
Explore --> Md5: proven unbounded
Explore --> Md5: independently legal value above 16
Explore --> NoDecision: insufficient proof
Explore --> Failed: invalid or exhausted
Keyless --> [*]
Inline16 --> [*]
Md5 --> [*]
NoDecision --> [*]
Failed --> [*]
```

## S06 — evidence admission

```mermaid
stateDiagram-v2
[*] --> Untrusted
Untrusted --> Parsed: bounded edition decode Ok
Untrusted --> Rejected: failure
Parsed --> Verified: canonical hash and closure proof
Parsed --> Incomplete: missing evidence
Parsed --> Rejected: malformed/conflict/unsupported
Incomplete --> Parsed: bounded new candidate
Verified --> Verified: native import rejected or independent advertisement failure
note right of Verified
NativeSnapshot and ordinary advertisement are independent outputs.
No SCC advertisement without proof.
end note
Verified --> [*]: last evidence release
Rejected --> [*]
```

## S07 — assignability memo

```mermaid
stateDiagram-v2
[*] --> Visiting
Visiting --> Yes: all rules proved
Visiting --> No: failing rule proved
Visiting --> Unknown: incomplete or recursion
Visiting --> Failed: status failure
Yes --> [*]
No --> [*]
Unknown --> [*]
Failed --> [*]
```

## S08 — parser session

```mermaid
stateDiagram-v2
[*] --> Admission
Admission --> Failed: hard-bound backend unavailable or bad policy
Admission --> Resolving: accepted
Resolving --> Lowering: admitted source
Resolving --> Failed: resolver error
Lowering --> Resolving: permitted include
Lowering --> Validating: declarations complete
Lowering --> Failed: syntax or budget
Validating --> Published: complete model
Validating --> Failed: semantic failure
Published --> [*]
Failed --> [*]
```

## S09 — factory

```mermaid
stateDiagram-v2
[*] --> Active: create Ok
Active --> Active: admit matching epoch
Active --> Retired: retire
Retired --> Retired: reject new work or idempotent retire
Retired --> [*]: last context releases
```

## S10 — lookup

```mermaid
stateDiagram-v2
[*] --> AwaitingReply: admitted
AwaitingReply --> AwaitingReply: stale/wrong reply rejected
AwaitingReply --> Collecting: matching valid reply
Collecting --> AwaitingReply: expect_reply
Collecting --> Ready: full candidate
Ready --> Verifying: verify_and_publish
Verifying --> Published: locked monotonic clock and correlation recheck succeeds
Verifying --> Collecting: incomplete
Verifying --> Ready: recoverable consistent failure
AwaitingReply --> Closed: matching conflict/cancel/expire
Collecting --> Closed: cancel/expire
Ready --> Closed: cancel/expire
Verifying --> Closed: invalid/expired
Published --> [*]
Closed --> [*]
```

## S11 — registry and endpoint pin

```mermaid
stateDiagram-v2
[*] --> Unregistered
Unregistered --> Registered: name/token commit
Registered --> Registered: additional name lease
Registered --> Pinned: independent evidence and execution pin
Pinned --> Pinned: additional leases
Pinned --> EndpointOnly: last name released
Pinned --> Registered: last endpoint pin released
Registered --> Unregistered: last name released
EndpointOnly --> Pinned: new name registration
EndpointOnly --> Unregistered: last endpoint lease released
Unregistered --> [*]
```

## S12 — pending match

```mermaid
stateDiagram-v2
[*] --> Evaluating
Evaluating --> Decided: sufficient proof or explicit policy
Evaluating --> Pending: requestable evidence
Pending --> Evaluating: current correlated reply in same clock domain
Pending --> Stale: request or snapshot mismatch
Pending --> Expired: deadline
Decided --> [*]: advisory result; Core rechecks before commit
Stale --> [*]
Expired --> [*]
```

## S13 — attachment and independent immutable lease

```mermaid
stateDiagram-v2
[*] --> Empty
Empty --> Attached: set Ok
Empty --> Empty: set failure
Attached --> Attached: replacement Ok or failure; old lease independent
Attached --> Attached: get lease
Attached --> Empty: clear
Attached --> [*]: owner destruction
Empty --> [*]
note right of Attached
Snapshot bytes/profile/account charge remain with leases.
Last actual release returns capacity; no separate current profile lookup.
end note
```
