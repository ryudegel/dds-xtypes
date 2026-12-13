# R2.1 TypeCompatibility / WireSchema / ConversionPlan 상세 설계

기준 3bf0a756e0c74cbb9077c5c4527f06ad98fca697. DDS-XTypes 1.3 formal/2020-02-04 §§7.2.2.4.6–7, 7.2.4.2–4 (Tables 14–19), 7.6.3.4.1–2에 대한 기존 저장소의 표준 감사 및 R0.34 리뷰를 이어받는다. 이번 배치는 기존 실제 소스 및 감사 기록을 대조한 설계 후보이며 규범 원문 신규 검증이나 표준 이슈 종료를 주장하지 않는다. [S01~S16 미결](../../r2/audit/STANDARD_DECISIONS_OPEN.tsv), S04/S07/S08/S13 유지.

## 1. 기존 구현 재사용 및 책임

| 기존/계약 | 역할 및 처분 |
|---|---|
| detail::ResolvedTypeComparison / TypeEquality.hpp | native 선언 동등 비교 재사용. 메타데이터·순서까지 포함하며 Minimal equivalence 또는 assignability로 바꾸지 않는다. |
| MinimalEquivalence / MinimalDependencyValidator | 기존 self-descriptive ID 비교, 검증된 hash 경계 및 alias/closure 검증 재사용. decoded hash 자체는 증거가 아니다. |
| MinimalAssignability::check_non_aggregate/check_aggregate/check_nested | primitive/string/bitmask/collection, 일부 structure/union/enum 및 strong checks 기존 알고리즘 이관·확장. 기존 opt-in API와 회귀 기준 보존. |
| RelatedKeyView | KeyErased/KeyHolder의 기존 native view 재사용. 관련 wire view도 같은 규칙 권위, synthetic TypeArena/TypeObject 생성 금지. |
| WireSchema / SCHEMA_NATIVE / SCHEMA_EVIDENCE | immutable neutral graph; native TypeRef 또는 검증된 root에서만 의미 projection. 별도 동적 타입 model 없음. |
| COMP_NATIVE / COMP_EVIDENCE | target<-source 관계, strong/normal 및 검증 근거. DDS policy 수명/endpoint match는 상위 MATCH. |
| ConversionPlan | 승인된 assignability에 대한 immutable 실행 계획; DYN/SUP_CONVERT 소비. payload/history/IO 없음. |

```mermaid
classDiagram
 class TypeRef
 class VerifiedTypeEvidence
 class WireSchema
 class MinimalAssignability
 class RelatedKeyView
 class CompatibilityContext
 class CompatibilityResult
 class ConversionPlan
 class DynamicDecoder
 TypeRef ..> WireSchema : SCHEMA_NATIVE
 VerifiedTypeEvidence ..> WireSchema : SCHEMA_EVIDENCE
 MinimalAssignability ..> WireSchema : reusable rules
 RelatedKeyView ..> MinimalAssignability : key semantics
 CompatibilityContext ..> MinimalAssignability
 MinimalAssignability ..> CompatibilityResult
 WireSchema <-- ConversionPlan : source snapshot
 TypeRef <-- ConversionPlan : target snapshot
 DynamicDecoder --> ConversionPlan : immutable binding
```

## 2. WireSchema 정보 보존 및 graph

- TypeRef의 arena+metadata+node identity, 또는 verified evidence의 root/domain/profile을 source scope로 고정한다. graph index는 해당 graph 내에서만 유효. alias link 보존, inherited member 순서는 검증된 source declaration 순서일 때만 known. base cycle/alias cycle, dangling node, duplicate ID/label, invalid bounds/flags/shape는 검증에서 실패; 허용 recursive edge는 node 참조로 유지한다.
- known_mask(키/optional/MU/external/try_construct) 및 default_knowledge/bounds_known을 기록한다. default_branch/is_default는 known일 때만 읽고 unknown을 false/0/first enum으로 합성하지 않는다. default_knowledge Present/Absent와 bool은 일치해야 한다. unknown이면 bool은 의미 없음. enum/union default와 WireDefault(값 초기화 provenance)는 별개. S04 mask의 정보 손실 보존. 실제 raw flags와 provenance는 원래 verified evidence에서 추적하고 새 중복 catalog를 만들지 않는다.
- NameKnowledge FullName/HashOnly/Absent는 구분. Absent가 실제 이름 없음인지 이름 증거 없음인지 비교 요구 문맥에서 판단; 증거 불충분이면 Indeterminate. name hash 충돌 가능성은 기존 보수적 규칙 유지. bounds_known=false는 unbounded가 아니다. known_mask=0 및 bounds_known=false는 안전한 초깃값이며 모든 projection producer가 명시적으로 채우도록 이관 감사. validation 실패 시 기존 output 유지.
- WireSchema는 관계 판단용 semantic view이며 TypeIdentifier, native declaration, runtime layout 또는 bytes를 대체하지 않는다. 형식에 따른 의미 규칙은 profile과 별도로 조회. 1.4 beta는 별도 검토이며 현 1.3 규칙 변경 없음.

## 3. Assignability: 관계, 증거, 표현 형식

- 방향: reader(target) <- writer(source). check_wire_assignability(target,source), check_assignability(source,TypeRef target), compile_conversion(source,target). exact native equality / verified Minimal equivalence / ordinary assignability / strong assignability / 실제 sample constructibility는 다른 결과다. 이름만 같거나 decoded hash만 같은 경우 shortcut 금지.
- CompatibilityContext는 reader 정책과 writer_encoding(XCDR1/XCDR2 또는 unknown)을 고정한다. representation 선택은 DDS MATCH가 담당; 여기서 자동 선택/변경하지 않는다. 기존 policy-only API는 encoding 의존 결론을 추정하지 않는다. S13 ignore_member_names 판정은 감사의 후보 규칙이며 독립 리뷰 전 동결하지 않는다. reader policy만 사용.
- 결과 verdict/strong_verdict는 각각 Assignable, NotAssignable, Indeterminate. 이전 strong bool은 strong_verdict==Assignable일 때만 true. false를 NotAssignable로 해석하지 않는다. base NotAssignable이면 strong도 NotAssignable; verified Minimal equivalence 또는 base assignability+해당 encoding에서 writer delimitable인 근거가 강한 관계의 후보 기준(기존 nested 구현 참조). writer가 non-delimited이고 동일성 미확정이면 Indeterminate; 증거 있는 non-equivalence와 비-delimitability로만 부정 판정. appendable의 XCDR1/XCDR2 차이 유지.
- pair memo key: target graph/node, source graph/node, relation view(양측의 Normal/KeyErased/KeyHolder), Base/Strong, 고정 context와 evidence scope. 한 호출 내 memo만 사용. Visiting→ResolvedYes/No/Unknown. active pair 재방문은 기존 구현처럼 Indeterminate; 재귀라는 사실만으로 긍정하지 않는다. 이미 검증된 동일성 shortcut은 scope·view·profile 일치 시 별도 적용. 후속 SCC fixed-point rule은 표준 근거 및 독립 검증 전 보류. work/edge/depth/temporary bytes 한 계정; legacy per-pass steps를 global budget으로 오인하지 않음.
- 조합은 required 조건 중 확정 실패가 우선, 그렇지 않으면 Unknown이 우선; OR/alternative rule은 각 선택지의 규범 논리 그대로 적용하고 임의 AND로 축약 금지. Status는 연산 성공/실패(InvalidArgument, Malformed, BudgetExceeded, NoMemory 등); Ok+Indeterminate는 정상적인 미확정 판단. 오류 시 output unchanged. 관계 결과의 path는 첫 근거가 있는 member ID 경로, collection 등 nonmember 위치는 diagnostics 보강 후보.
- collection bound, name, extensibility, key/optional/MU, positional order, union explicit/default coverage, enum/bitset/annotation은 기존 구현의 지원 범위 및 감사표에 따라 적용. string/seq bound QoS와 base relation 규칙, key bound 제약을 혼합하지 않는다. scalar arbitrary C++ cast는 금지. verified hash shortcut은 단순 이름·hash 충돌 문제를 회피하는 만능 증명이 아니며 기존 verifier의 canonical scope에만 유효하다.

```mermaid
stateDiagram-v2
 [*] --> Visiting
 Visiting --> ResolvedYes: all required evidence and rules satisfied
 Visiting --> ResolvedNo: proved failing rule
 Visiting --> ResolvedUnknown: missing evidence or unresolved cycle
 Visiting --> Failed: invalid input or operation exhaustion
 ResolvedYes --> [*]
 ResolvedNo --> [*]
 ResolvedUnknown --> [*]
 Failed --> [*]
```

## 4. ConversionPlan 및 실행 경계

관계 판정과 개별 표본 값 변환은 다르다. positive relation으로도 모든 sample의 constructibility를 보장할 수 없다. compile_conversion은 필요한 relation이 증명되고 실제 지원된 실행 규칙/metadata만 있을 때 plan 발행; Indeterminate→InsufficientInformation, 확정 비호환→Precondition, 미지원 execution→Unsupported 후보. DYN bind 시 exact source schema/target TypeRef snapshot, layout, writer encoding, context 일치 확인. plan에는 값/버퍼/캐시 없음. source->target edge별 action과 failure construction policy 분리.

| Edge | 계획/실행 요구 |
|---|---|
| Member | extensibility에 맞는 validated pairing; optional absence 별도; positional order unknown이면 추정 금지. |
| Element | collection bound 및 strong relation, scalar/compound dispatch, element별 recovery scope. |
| MapKey / MapValue | 각 관계와 key의 실제 유효성, converted key 충돌은 명시 처리; silent overwrite 금지. |
| Discriminator / UnionBranch | discriminator 먼저, 확정 branch/default mapping; no-active와 unknown 분리. |
| MissingTarget | optional absent 또는 표준이 허용한 default construction; required Unknown은 임의 0 초기화 금지. |
| SkipSource | 허용되는 source-only member만 skip, MU/encoding extent 검증. |

Copy/Promote/Recurse/Default/Trim/Discard/Reject는 내부 plan action이며 표준의 try_construct와 동일 enum이 아니다. ConstructionPolicy는 target edge의 명시된 DISCARD/USE_DEFAULT/TRIM 및 Unknown. 기본 plan action과 value failure recovery를 분리한다. 적용 대상·실패 종류·복구 범위는 규범 확인된 rule별로만 허용(특히 TRIM과 UTF 경계, enum default, optional, union discriminator, map key 충돌). malformed framing, truncation, must-understand 오류, resource/operation budget 및 allocation 실패를 try_construct로 삼키지 않는다. writer 값 형식은 끝까지 검사하며 skip/default/trim 이후도 reader 값 검증. 지원되지 않는 복구는 보수적으로 실패, partial publish 없음. S08 정책 미결 보존.

```mermaid
sequenceDiagram
 participant M as DDS Matcher
 participant S as Schema adapters
 participant C as COMP
 participant P as ConversionPlan
 participant D as DynamicDecoder
 participant T as DAT StagedWrite
 M->>S: verified writer root / native target
 S-->>C: immutable graphs and evidence
 M->>C: reader policy, explicit writer encoding
 C->>C: directed base/strong rules
 alt not assignable or insufficient evidence
 C-->>M: verdict; no executable plan
 else supported positive relation
 C->>P: compile immutable edge actions
 P-->>D: bind source/profile/target snapshot
 D->>T: decode into same-owner candidate
 alt allowed sample construction recovery
 D->>T: explicit target edge policy
 else decode or unrecoverable failure
 D->>T: abort
 end
 D->>T: commit only on complete valid sample
 end
```

## 5. 검증 계획 및 남은 사항

COMP-R21-01 direction/reversed pairs & native equality distinction; 02 verified vs decoded ID/incorrect domain; 03 XCDR1/2 strong and unknown evidence; 04 inherited/positional/name hash/MU/key/optional; 05 key-holder/erased views; 06 union explicit/default/no-active + missing flag; 07 bounds known/unbounded/unknown and reader policy; 08 recursive cycle + budget/no partial results; 09 conversion plan snapshot/profile mismatch; 10 sample construction/default/trim/discard, malformed/resource failure not recovered; 11 map key collision and staged rollback; 12 legacy MinimalAssignability parity with prior focused results scoped to their historical commits. No compilation/test/CI. Existing products unchanged.

Draft WIRE_SCHEMA/COMP_NATIVE/COMP_EVIDENCE headers and manifest synchronized. SCHEMA_NATIVE/SCHEMA_EVIDENCE signatures unchanged; producer known fields and scoped evidence requirements must be implemented later. COMP legacy functions and DYN/GEN consumers require explicit migration of strong_verdict/context/edge kinds. S04/S07/S08/S13 and standard rule-by-rule closure, source mapping, complete recursion, exact sample construction policies remain open. Next IR/SIZE/DYN, preserve static isolation and pinned Core. D1 NO-GO.
