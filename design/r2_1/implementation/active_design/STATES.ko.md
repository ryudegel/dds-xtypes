# I03 — Current state diagrams (design only)

기준 `e0281e782812e144d10ac538217b3286f022ab43`. 상태명은 개념적 수명/권한 모델이며 명시된 경우 이외 C++ enum과 동일하지 않다. RAII cleanup은 새로운 operation budget이 필요하지 않다. Mermaid source only; 렌더 미검증.

## S01 — TypeGraphDraft slot 및 publication

관리 모듈: TypeModel,TypeBuilder. 기존 draft는 build 후 소비되지 않음. Published는 결과 snapshot 상태, draft와 병행 가능.

근거: [SOURCE_SYMBOL_AUDIT_B09.ko.md](../SOURCE_SYMBOL_AUDIT_B09.ko.md).

```mermaid
stateDiagram-v2
[*] --> Reserved
 Reserved --> Defined: owner-bound define
 Defined --> Defined: staged edit / import
 Defined --> Validating: build or prospective edit
 Validating --> Defined: failure retains prior valid staging for atomic edit
 Validating --> Defined: success, draft remains editable
 Validating --> PublishedSnapshot: complete arena and metadata
 PublishedSnapshot --> [*]: last snapshot ref release
 Defined --> [*]: draft destruction
```

## S02 — NativeData root와 address authority

관리 모듈: DynamicData. 개념 상태이며 API enum 아님. Revision과 address generation 별도; 실패 시 이전 값 유지.

근거: [COMPOSITE_DATA_DETAIL.ko.md](../COMPOSITE_DATA_DETAIL.ko.md).

```mermaid
stateDiagram-v2
[*] --> Empty
 Empty --> Live: create succeeds
 Live --> LoanChain: issue loan
 LoanChain --> Live: final valid return
 Live --> StageOpen: begin_write
 StageOpen --> Live: commit or abort
 Live --> Revoked: root destruction
 LoanChain --> Revoked: root destruction revokes chain
 StageOpen --> Revoked: root destruction invalidates stage
 Revoked --> Released: last pin released
 Released --> [*]
```

## S03 — LoanLease 상태

관리 모듈: DynamicData,LanguageBinding. 명시적 early return 실패는 상태 불변. RAII parent overwrite revokes descendants; physical pin release separate.

근거: [COMPOSITE_DATA_DETAIL.ko.md](../COMPOSITE_DATA_DETAIL.ko.md).

```mermaid
stateDiagram-v2
[*] --> Active
 Active --> Suspended: strict descendant loan
 Suspended --> Active: child returned
 Active --> Returned: valid return or destructor
 Active --> Revoked: root or ancestor revoked
 Suspended --> Revoked: destructor / ancestor revoke
 Revoked --> Returned: drop own pin
 Returned --> [*]
```

## S04 — StagedWrite phase

관리 모듈: DynamicData,Serialization. 계약의 Phase Open/Poisoned/Committed/Aborted. 실패한 mutating stage는 abort-only; commit 실패는 원본 불변, 정확한 phase 처분 검증 필요.

근거: [COMPOSITE_DATA_DETAIL.ko.md](../COMPOSITE_DATA_DETAIL.ko.md), [RESOURCE_FAILURE_CONTRACT.ko.md](../RESOURCE_FAILURE_CONTRACT.ko.md).

```mermaid
stateDiagram-v2
[*] --> Open: begin_write
 Open --> Open: successful prepare
 Open --> Poisoned: failed stage mutation
 Open --> Committed: valid no-throw commit
 Open --> Aborted: abort / discard
 Poisoned --> Aborted: abort or destruction
 Committed --> [*]
 Aborted --> [*]
```

## S05 — Size 및 KeyHash 증명

관리 모듈: Serialization. Finite/Unbounded/Unknown 의미 분리. Unknown 자체로 MD5/inline 선택 금지; legal >16 witness 별도.

근거: [SERIALIZATION_DETAIL.ko.md](../SERIALIZATION_DETAIL.ko.md), [STANDARD_REVIEW_KEY_SCC.ko.md](../STANDARD_REVIEW_KEY_SCC.ko.md).

```mermaid
stateDiagram-v2
[*] --> Explore
 Explore --> Finite: exact maximum proof
 Explore --> Unbounded: legal unbounded proof
 Explore --> Unknown: insufficient proof
 Explore --> Failed: invalid input or exhausted
 Finite --> Inline16: maximum at most 16
 Finite --> Md5: maximum exceeds 16
 Unbounded --> Md5
 Unknown --> Md5: separate legal value exceeds 16 witness
 Unknown --> NoDecision: no independent witness
 Inline16 --> [*]
 Md5 --> [*]
 NoDecision --> [*]
 Failed --> [*]
```

## S06 — TypeObject evidence admission

관리 모듈: TypeObject. Conceptual lifecycle; verified identity does not establish source witness or native semantic validity. SCC full support not claimed.

근거: [TYPEOBJECT_EVIDENCE.ko.md](../TYPEOBJECT_EVIDENCE.ko.md), [TYPE_INFORMATION.ko.md](../TYPE_INFORMATION.ko.md).

```mermaid
stateDiagram-v2
[*] --> Untrusted
 Untrusted --> Parsed: wire decode
 Untrusted --> Rejected: invalid decode
 Parsed --> Verified: canonical closure and scope proved
 Parsed --> Incomplete: missing dependencies
 Parsed --> Rejected: conflict or invalid proof
 Incomplete --> Parsed: new bounded candidate
 Verified --> NativeSnapshot: Complete semantic import succeeds
 Verified --> Advertisable: supported mapping / exact extents
 Verified --> Verified: native import rejected, proof unchanged
 Rejected --> [*]
 NativeSnapshot --> [*]
 Advertisable --> [*]
```

## S07 — Assignability pair memo

관리 모듈: TypeCompatibility. active pair revisit is Indeterminate, not automatic positive. Status failure different from verdict.

근거: [TYPE_COMPATIBILITY_DETAIL.ko.md](../TYPE_COMPATIBILITY_DETAIL.ko.md).

```mermaid
stateDiagram-v2
[*] --> Visiting
 Visiting --> ResolvedYes: required rules proven
 Visiting --> ResolvedNo: proven failing rule
 Visiting --> ResolvedUnknown: missing evidence or recursion
 Visiting --> Failed: invalid input / exhausted
 ResolvedYes --> [*]
 ResolvedNo --> [*]
 ResolvedUnknown --> [*]
 Failed --> [*]
```

## S08 — Parser session publication

관리 모듈: TypeParser. Conceptual private session; failure no published partial document.

근거: [TYPE_PARSER_DETAIL.ko.md](../TYPE_PARSER_DETAIL.ko.md).

```mermaid
stateDiagram-v2
[*] --> Resolving
 Resolving --> Lowering: admitted source
 Resolving --> Failed: source error
 Lowering --> Resolving: allowed include
 Lowering --> Validating: declarations complete
 Lowering --> Failed: syntax / budget error
 Validating --> Published: immutable document
 Validating --> Failed: semantic error
 Published --> [*]
 Failed --> [*]
```

## S09 — Factory lifetime

관리 모듈: LanguageBinding. Existing data/TypeRef lifetime independent; exact public factory deletion ABI blocked.

근거: [LANGUAGE_BINDING_DETAIL.ko.md](../LANGUAGE_BINDING_DETAIL.ko.md).

```mermaid
stateDiagram-v2
[*] --> Active
 Active --> Active: admit matching epoch
 Active --> Retired: retire
 Retired --> Retired: reject new factory operation
 Retired --> [*]: last context reference releases
```

## S10 — Lookup assembly

관리 모듈: TypeDiscovery. Based on existing detailed state contract; budget/allocation failure retains only consistent candidate.

근거: [TYPE_DISCOVERY_DETAIL.ko.md](../TYPE_DISCOVERY_DETAIL.ko.md).

```mermaid
stateDiagram-v2
[*] --> AwaitingReply
 AwaitingReply --> Collecting: correlated stage_reply
 Collecting --> AwaitingReply: expect_reply
 Collecting --> Ready: all required records present
 Ready --> Verifying: verify_and_publish
 Verifying --> Published: verified atomic admission
 Verifying --> Collecting: insufficient evidence
 Verifying --> Ready: recoverable failure with valid candidate
 AwaitingReply --> Closed: invalid / cancel / expire
 Collecting --> Closed: conflict / cancel / expire
 Ready --> Closed: cancel / expire
 Verifying --> Closed: invalid / expired
 Published --> [*]
 Closed --> [*]
```

## S11 — Registry name와 endpoint lease

관리 모듈: TypeDiscovery. 개념 상태의 endpoint lease count; name pin과 독립, stale token recheck mandatory.

근거: [TYPE_DISCOVERY_DETAIL.ko.md](../TYPE_DISCOVERY_DETAIL.ko.md).

```mermaid
stateDiagram-v2
[*] --> Unregistered
 Unregistered --> Registered: batch commit
 Registered --> Registered: additional registration lease
 Registered --> Pinned: independent endpoint pin
 Pinned --> Pinned: additional pin / retained name
 Pinned --> EndpointOnly: last name registration removed
 Pinned --> Registered: last endpoint pin released, name remains
 Registered --> Unregistered: last name registration removed
 EndpointOnly --> Unregistered: last endpoint pin released
 Unregistered --> [*]
```

## S12 — PendingMatch

관리 모듈: TypeDiscovery. Core owns request and expiry; stale completion returns Precondition, not new positive verdict. Conceptual state only.

근거: [TYPE_DISCOVERY_DETAIL.ko.md](../TYPE_DISCOVERY_DETAIL.ko.md).

```mermaid
stateDiagram-v2
[*] --> Evaluating
 Evaluating --> Decided: sufficient evidence or explicit policy result
 Evaluating --> Pending: missing requestable roots
 Pending --> Evaluating: current correlated completion
 Pending --> Stale: snapshot or request mismatch
 Pending --> Expired: deadline reached
 Decided --> [*]
 Stale --> [*]
 Expired --> [*]
```

## S13 — CDR attachment와 immutable lease

관리 모듈: TypeSupport. Lease holds bytes, not attachment owner; no persistent owner quota proof. Optional adapter, not DDS HistoryCache.

근거: [TYPE_SUPPORT_PUBLIC_PRINT_CDR.ko.md](../TYPE_SUPPORT_PUBLIC_PRINT_CDR.ko.md).

```mermaid
stateDiagram-v2
[*] --> Empty
 Empty --> Attached: validated candidate set
 Attached --> Attached: replace with validated candidate
 Attached --> Empty: clear
 Attached --> Attached: get lease
 Attached --> [*]: owner destruction
 Empty --> [*]
 note right of Attached
 Existing leases pin prior immutable bytes
 independently of replace or clear.
 end note
```

