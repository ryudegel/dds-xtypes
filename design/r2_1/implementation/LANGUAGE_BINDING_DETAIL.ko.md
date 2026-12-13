# R2.1 LanguageBinding 상세 설계 — Traditional / Modern 독립 표면

부모 1a7735a85b3c8298c8b31346d89f0ef5648bf41b. [DCR-011](../../r2/DCR_011_PSM_CONTRACT_MAPPING.ko.md), [DCR-016](../../r2/DCR_016_KEY_PSM_BUILTINS.ko.md), [DCR-019](../../r2/DCR_019_PSM_MIGRATION_FREEZE.ko.md), [DAT 상세](COMPOSITE_DATA_DETAIL.ko.md), [TypeSupport 상세](TYPE_SUPPORT_DETAIL.ko.md)를 이어받는다. 기존 감사의 Annex C 182 선언(157 operation/25 property, DAT 83) 및 Modern 2012 source/docs 73 documented entries와 source-only 목록은 그대로 권위로 유지. 이번 배치에서 repository TSV의 182개 행을 확인했으나 표준 PDF/2012 archive를 신규 원문 전수 대조하지 않았다. 1.3 및 독립 Modern 역사적 mapping의 차이 유지. SMART DDS 실제 public reference/allocator/exception/ABI 자료 미제공, S05/S08 OPEN, D1 NO-GO.

## 1. 기존 구현과 책임 경계

| 기존 구성 | 재사용 및 잔여 |
|---|---|
| BindingFacade.hpp / BindingMapping.hpp | 기존 descriptor/type builder operations, explicit ReturnCode 및 exception boundary 재사용. 새 COMMON Status 세분화는 mapping table로 이관; 기존 enum 값과 numeric cast 금지. |
| traditional/DynamicType.hpp | 기존 독립 preview, shared_ptr 및 std::string 기반 owning handle. 실제 Annex C _ptr/_var/valuetype/allocator ABI가 아님. |
| dds/core/xtypes/DynamicType.hpp, StructType.hpp, CollectionTypes 등 | 기존 Modern immutable TypeRef, delegate projection, explicit kind mapping, copy-on-edit. 현재 공개 DynamicData.hpp 없음. |
| Psm2012Reference / BindingInteropAccess | 기존 immutable snapshot projection; optional interop extension 유지. mutable sample cross-PSM aliasing은 별도 범위. |
| API_COMMON | FactoryContext, common typed member routing, errors, reference ownership. DAT/BLD/VIEW의 단일 권위. |
| API_TRAD / API_MODERN | 각각 독립 signature/ownership/error boundary. 다른 facade를 링크하지 않음. |
| FULL / INTEROP_FULL | 선택 parser/verified import 및 explicit type conversion. native basic facade에 parser/CDR/TypeObject 의존 강제 금지. |
| DDS_COMPOSE | participant registration, TypeSupport와 제품 ABI glue. basic PSM에 DDS registry/history 기능 중복 금지. |

```mermaid
classDiagram
 class TraditionalTypeReference
 class ModernTypeDelegate
 class TraditionalDataReference
 class ModernDataDelegate
 class BindingDataReference
 class FactoryContext
 class TypeRef
 class NativeData
 class LoanLease
 class TypeGraphDraft
 class TraditionalFullContext
 class ModernFullContext
 class ExternalTypeSource
 TraditionalTypeReference --> TypeRef
 ModernTypeDelegate --> TypeRef
 TraditionalDataReference --> BindingDataReference
 ModernDataDelegate --> BindingDataReference
 BindingDataReference --> NativeData : root owner
 BindingDataReference --> LoanLease : or shared lease
 FactoryContext ..> TypeGraphDraft : draft construction
 TraditionalFullContext --> FactoryContext
 ModernFullContext --> FactoryContext
 TraditionalFullContext --> ExternalTypeSource
 ModernFullContext --> ExternalTypeSource
```

표면별 typed wrappers는 동일 semantic validator, TypeArena 및 NativeData를 호출. Traditional을 Modern으로 wrapping하거나 그 반대 금지. borrowed reference가 필요한 Modern member/name/annotations는 delegate가 immutable projection을 소유하며 temporary reference 반환 금지. 기존 preview의 identity operator==와 Annex C semantic equals를 혼동하지 않는다. Modern equality 정책은 기존 preview identity를 보존하는 후보이며 2012 원문 의미 확정 전 제품 freeze 금지. descriptor는 detached editable value, published TypeRef 수정 금지. Traditional builder edits transaction, build immutable snapshot; Modern add/remove returns independent new delegate (기존 preview 재사용, S05 review).

## 2. factory / owner / loan

FactoryContext는 설정된 Limits/DataAccessLimits와 epoch(context,generation) 보관, TypeArena 전역 singleton이 아님. admit(expected,out)은 retire와 선형화하여 Active+epoch 일치 시 설정 복사. 이미 admit한 작업은 기존 context pin으로 완료 가능(신규 호출은 거절); retire가 이미 발행된 immutable type이나 sample/loan을 무효화하지 않음. draft builder/child factory validity는 public operation별 원문 계약에 맞춰 후속 검증. thread-confined mutable sample/draft는 외부 동기화. shared_ptr atomic refcount가 내부 객체 thread-safety를 뜻하지 않는다. budget은 호출자가 하나만 소유; facade mapping→native→output conversion에서 공유. existing caller budget을 admit/alias마다 재설정하지 않는다.

BindingDataReference는 monostate/root shared NativeData/shared LoanLease 중 하나. facade copy는 같은 owner/lease, clone은 새 값 owner. root facade 마지막 소유자 destruction은 DAT root revoke 규칙, loan physical pin과 access authority 분리. LoanLease::view_type은 active valid view의 TypeRef만 성공, suspended/returned/revoked는 Precondition, metadata가 필요할 때 root type을 대신 반환하지 않음. legacy type() helper의 nil은 공개 오류 매핑과 별개. member handle resolution→read/write typed conversion은 root 또는 loan의 기존 DAT service로 routing. lookup for write의 reservation은 read/loan에서 값으로 취급하지 않음. map/string/sequence index, member ID, declaration index, native selector 분리. primitive self sentinel/append position 등 S08 유지.

LoanMode explicit internal path 보강: read-only에서 write 승격 금지, 한 active chain, nested descendant만 가능, parent suspended, wrong-parent/double/stale return Precondition. public loan_value 기본 권한은 S05/S08에서 결정; DDS DataReader loan과 별도. shared loan copies는 같은 권한을 참조하고 return 성공 시 모두 revoked/returned 상태 확인. loan acquisition 시 facade owner allocation을 먼저 준비하여 native loan 성공 후 wrapper allocation 실패로 authority가 유출되지 않도록 함. return 실패는 기존 owner/authority 보존. root/child alias complex copy는 affected subtree stable source 후보 후 target stage 또는 reject, 별도 global store 없음.

```mermaid
stateDiagram-v2
 [*] --> Root
 Root --> ActiveLoan: approved member loan
 ActiveLoan --> Suspended: descendant loan
 Suspended --> ActiveLoan: child returned
 ActiveLoan --> Returned: correct parent return
 ActiveLoan --> Revoked: owner destruction
 Suspended --> Revoked: owner destruction
 Returned --> [*]
 Revoked --> [*]
```

## 3. API/error mapping

| native Status | Traditional 후보 | Modern 후보 |
|---|---|---|
| Ok | RETCODE_OK 또는 성공 결과 | 성공 값 |
| InvalidArgument | BAD_PARAMETER | InvalidArgumentError |
| NotFound | operation별 NO_DATA/BAD_PARAMETER/정의된 nil | operation별 예외/정의된 nil |
| Precondition | PRECONDITION_NOT_MET | PreconditionNotMetError |
| Unsupported | UNSUPPORTED | UnsupportedError |
| BudgetExceeded/LimitExceeded/NoMemory | OUT_OF_RESOURCES | OutOfResourcesError |
| Malformed | caller argument vs wire error 구분 | 같은 의미의 제품 예외 |
| InsufficientInformation | 명시 not-ready/error 후보, positive 금지 | 명시 exception/결과 후보 |
| Error | ERROR | Error |

BindingErrorPolicy는 result kind 및 operation category; 실제 182개 Traditional method와 Modern source/docs별 nil/exception/out rule이 우선. generic mapping으로 predicate false, arbitrary 0, 빈 collection 또는 nil을 숨기지 않는다. descriptor output, string/sequence inout은 candidate 준비/allocator 변환 완료 후 교체; failure old value 보존. 반환 raw memory는 동일 DDS allocator/release ABI; STL container across DLL/CRT 안전을 주장하지 않는다. C++17 typed overload의 template은 얇은 native dispatch, 복잡한 알고리즘은 library 내부 재사용. 실제 SMART DDS alias/returncode/refcount/exception headers 없이 public binary freeze 금지. Traditional Annex C create_data signature, StringSeq, apply_annotation_to_member, TypeSupport ambiguity 및 Modern legacy typo/name setter, enum/UNBOUNDED, sequence key_type(), annotation kind, union default cases는 기존 audit의 proposed correction을 유지하고 표준 원문과 분리한다. 기존 182/83/73 수치가 구현 coverage가 아님.

```mermaid
sequenceDiagram
 participant U as Traditional or Modern caller
 participant P as Independent facade
 participant B as BindingDataReference
 participant D as DAT
 U->>P: typed get/set or loan
 P->>P: validate handle and configure call budget
 P->>B: resolve member and typed operation
 B->>D: existing value access or staged mutation
 D-->>B: Status and prepared result
 alt success
 B-->>P: typed result
 P-->>U: publish inout / value / reference
 else error
 B-->>P: failure, unchanged target
 P-->>U: operation-specific return code or exception/nil
 end
```

## 4. optional full context and interop

TraditionalFullContext/ModernFullContext own factory, captured epoch, optional provider/resolver pair, parse options. both absent permits import-only context, half-configured pair InvalidArgument. create validates active epoch and options for installed provider; load checks admit + provider presence, uses same OperationBudget/ParseFailure and atomic ModelDocument. no hidden global file/network fallback. import verifies exact root and immutable evidence through existing TOBJ_IMPORT; no provider needed. first/named selection is facade-specific checked query with explicit NotFound/ambiguity handling (exact PSM behavior S05). Full context uses independent PSM, optional FRONT_SPI, no GEN. API_INTEROP only explicit immutable type projection retains same TypeRef identity and metadata; nil propagation, no mutable data conversion/loan alias across PSM without later lifetime policy. VerifiedCompleteType receive verifies requested Complete domain/root/closure then semantic import; existing wire verification/projection reused; no claim of authenticating network peer or missing source witnesses.

## 5. DDS/DSS extension boundary

Public serialization names are not frozen by this internal PSM contract. TypeSupport codec-only functions and DDS_COMPOSE remain separate. RTI-compatible convenience naming to_cdr_buffer/from_cdr_buffer/get_cdr_buffer/set_cdr_buffer is a separately verified adapter design, not Annex C automatic API. to/from direction, explicit extent/framing and buffer ownership must match actual target headers; get/set borrowed vs owning lifetime and zero-copy claims require measured Core support. Existing pinned dds-cdr external writable view unconfirmed. DSS/SMART integration must not add second CDR engine or HistoryCache. Actual product ABI evidence and approved mapping required before implementation expansion.

## 6. validation plan and next audit

PSM-R21-01 per-method Traditional signature/return and ownership; 02 Modern source/docs parity and legacy corrections; 03 independent include/link per PSM and optional interop; 04 shared TypeRef identity / immutable edit; 05 factory retire/admission and handle lifetimes; 06 typed data scalar/complex/bulk/member reservation and failures; 07 nested loan permissions/shared aliases/revocation; 08 detached descriptors and annotation/default provenance; 09 optional provider/import/retirement/diagnostics; 10 actual Windows/Linux DDS ABI and allocator/CRT; 11 static/native TypeSupport/DSS serialized-buffer compatibility; 12 same sample static/dynamic bytes with hand-authored fixture, no GEN. No tests executed. DAT/API_COMMON/API_TRAD/API_MODERN/API_INTEROP/API_TRAD_FULL/API_MODERN_FULL/API_INTEROP_FULL and manifest synchronized. Existing product sources untouched.

All 11 first-phase management modules now have base/detail design candidates, NOT a design freeze or completion percentage. Next: whole runtime contract consistency audit, generated diagram/index refresh (current derived artifacts stale), review scope/G1–G7 and S01–S16 status, prioritize actual blockers and evidence matrix, prepare independent reviewer package only when gate permits. GEN DEFERRED_GEN. No compile/test/CI before approved implementation. D1 NO-GO.

## 2026-12-13 A08/A13 공통 계약 후속

[공통 budget/오류 계약](RESOURCE_FAILURE_CONTRACT.ko.md)이 상세 경계를 보강한다. 기존 Core local counters rollback과 outer nonrefundable reservation 구분, owner allocator actual capacity 및 stage/pin/candidate accounting, opaque Core false의 원인 추정 금지, API family output/authority matrix. 실제 adapter/allocator/DOM 및 per-method mapping, ABI/검증은 OPEN. 제품 소스/고정 Core/CMake 불변, compile/test 없음. 다음 A09/A11/A14. D1 NO-GO.
