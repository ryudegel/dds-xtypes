# R2.1 TypeParser runtime 상세 설계

부모 99242f09e8dc9f4c159b917036fa550ab4139a8a. M10 FRONT_SPI/FRONT_IDL/FRONT_XML의 선택 runtime provider 설계. M11 GEN은 [별도 후속 범위](CODEGEN_PHASE_BOUNDARY.ko.md). DDS-XTypes 1.3 §7.3.2, Annex A 및 §7.5.2.2와 OMG IDL 4.2는 규범 감사 기준이다. 이번 배치는 실제 repository 소스/기존 리뷰에 근거한 설계 후보이며 규범 원문 신규 대조, 전체 IDL grammar/Annex A 적합성 확정은 하지 않는다. S05/S06/S08/S11 유지.

## 1. 재사용과 책임 경계

| 기존 구성 | 유지/수정/신규 후보 |
|---|---|
| frontend/xml/XmlTypeSource.cpp 및 XmlTypeSource.hpp | 기존 libxml2 DOM, local file parser, scope/arena, annotation/default resolver, 기존 회귀 사례 유지. resolver injection, shared budget, diagnostic 및 metadata 연결만 보강. |
| IntegerExpression.hpp / ScopedIntegerConstants.hpp | 기존 checked sign/magnitude, precedence, scope constants 재사용. 음수 bitwise/unsupported expression 및 32/64 width 제약은 기존 subset. 필요한 공통 helper 최소 추출만; 기존 XML 회귀를 유지. |
| ScopeRegistry | IDL lexical identity, forward/open/complete, module defaults, introduced names, annotation namespace/definition occurrence, member binding 기존 권위. frontend가 별도 symbol semantics를 만들지 않는다. |
| TypeArenaBuilder / TypeGraphDraft / TypeBuilderCore | 기존 graph/metadata publication 및 semantic resolvers 사용. multi-root session에 single-root TypeBuilderCore를 root마다 생성하지 않는다. 기존 XML은 TypeArenaBuilder+ScopeRegistry; 새 metadata가 필요하면 owner-bound draft를 사용하고 builder bridge로 일관되게 이관. |
| ExternalTypeSource / ExternalTypeLoading | 기존 legacy preview global slot/exception API 보존; R2 full composition의 provider injection으로 전환. global slot을 신규 런타임 설계에서 사용하지 않는다. |
| IdlLexer / IdlTypeSource | 신규 bounded lexer/parser, shared source-session 의미 처리. 전체 IDL compiler나 코드 생성 기능 아님. |
| DDS Registry/TypeSupport | parser와 별도. parse는 immutable TypeRef roots까지만 생성. 등록은 caller 명시 요청, registry atomic publication. |

한 번의 성공한 document closure에서 여러 TypeRef가 한 immutable arena/metadata snapshot을 참조한다. parser가 독립 schema store/HistoryCache/Topic/TypeSupport registry를 만들지 않는다. Source text, transient grammar nodes, symbol lookup state, includes는 session 수명에만 존재. 기존 type identity와 source metadata는 필요한 범위만 snapshot에 남긴다. Runtime XML/IDL provider는 선택 링크/주입이며 GEN, CDR, DDS transport 및 discovery 역의존 없음.

```mermaid
classDiagram
 class ExternalTypeSource
 class XmlTypeSource
 class IdlTypeSource
 class SourceResolver
 class ParseSession
 class IdlLexer
 class ScopeRegistry
 class TypeGraphDraft
 class TypeArenaBuilder
 class ScopedIntegerConstants
 class ModelDocument
 ExternalTypeSource <|.. XmlTypeSource
 ExternalTypeSource <|.. IdlTypeSource
 IdlTypeSource ..> IdlLexer
 XmlTypeSource ..> ParseSession
 IdlTypeSource ..> ParseSession
 ParseSession --> SourceResolver
 ParseSession --> ScopeRegistry
 ParseSession --> ScopedIntegerConstants
 ParseSession ..> TypeGraphDraft : metadata path
 ParseSession ..> TypeArenaBuilder : existing XML path
 ParseSession ..> ModelDocument : atomic result
```

ParseSession은 개념상 하나의 session owner(공통 private source helpers를 사용); XML과 IDL 전체 파서를 공통 virtual AST 프레임워크로 재작성하지 않는다. 위 builder 2개를 동시에 독립 graph authority로 두지 않는다. IDL AST 필요 시 token/source span + 작은 declaration staging만 유지.

## 2. source resolution 및 budget

- ParseOptions는 syntax, explicit include roots, default extensibility, bounded input profile. 기존 XML default Appendable은 호환 설정 후보이며 표준 기본값 전체와 같다고 단정하지 않는다. IDL Preprocessed는 이미 전처리된 입력(지원하는 source mapping marker는 후속 명시), RestrictedIncludes는 제한된 quoted/angle include subset. 일반 macro expansion, #if, include guards 등은 현재 자체 전처리 구현 범위가 아니다. unsupported directive는 명시 실패; unknown macro를 0으로 대체하지 않는다. IDL repeated include는 XML loaded-set 규칙을 그대로 적용하지 않는다. 실제 전처리 의미는 caller가 제공한 전처리 결과 또는 확정한 restricted grammar에 따라야 한다.
- SourceResolver::resolve_source에 request kind, referring URI, reference, explicit include roots, remaining max_bytes를 전달. root request도 동일 경로 사용. resolver는 byte cap을 읽기 전/중 적용하고 안정 canonical identity와 owning UTF-8 text 반환. network/filesystem 정책은 caller resolver 소유. parser 자체 HTTP 및 임의 파일 fallback 금지. Legacy resolve seam은 기존 구현 참고용이며 bounded/injected 계약을 만족 못하면 R2 provider에 사용하지 않는다. Root document memory input은 caller source bytes 검증.
- XML local resolver 후보는 기존 local file:/// URI, current/root directory와 명시 include roots, 정규 경로 identity, duplicate suppression, active-cycle rejection을 재사용. parser와 trusted resolver는 filesystem access-control 경계가 아님. libxml2 NONET, no DTD/entities substitution/XInclude/schema retrieval, root hints inert. 기존 XML parser가 이미 따르는 제약 유지. resolver 반환 path를 root 정책 밖에서 자동 확장하지 않는다. XML include/include2 기존 수용 정책은 별도 profile로 추적.
- IDL includes는 lexical insertion site에서 선언을 처리. active source cycle 및 include depth 제한, 재포함 의미는 IDL profile에 따름. canonical URI identity를 타입 이름/IDL lexical scope와 혼동 금지. same URI의 상충 source 내용은 session 오류. include occurrence와 unique source bytes 별도 계수; 재처리되는 입력은 work를 다시 charge. parser/Resolver 계약은 I/O work 및 source byte charge 담당을 한 번 정의하고 중복 debit/예산 우회 둘 다 방지.
- source_bytes/path_bytes/include_count/type_count/include_depth/syntax_depth/syntax_items/diagnostics 상한 + 단일 OperationBudget. legacy ScopeRegistry/IntegerExpression/arena/XML DOM의 local cap은 별도 보호; aggregate debit adapter가 구현될 때까지 R2 shared-budget 지원 주장 금지. libxml DOM은 native allocator를 사용하므로 source bytes cap과 DOM peak/RSS cap 동일하지 않음. bounded DOM resource 계약 또는 streaming alternative는 실측 이후. recursion depth는 lexer/parser/type graph 각각 제한하고 operation budget 공유.

## 3. IDL grammar/lowering 설계 순서

| 범위 | 상세 계약 |
|---|---|
| Lexing | source span (URI, byte offset, line/column), identifier/escaped keyword, comments, strings/character literals, scoped name, punctuation/numeric token. UTF-8 및 NUL 확인. lexer token string은 input lifetime 내에서만 view. IDL identifiers는 기존 ASCII spelling/case rule. |
| Translation unit/module | module reopen/qualified names, source order 및 declarations. ScopeRegistry가 lexical resolution 권위. top-level named roots는 정의 완료 순서라는 기존 XML 계약과 일관되게 정리; nested/root selection 정책은 PSM 별도. |
| Type declaration | primitive/string/wstring, typedef, array/sequence/map, struct inheritance, union discriminator/case/default, enum, bitmask/bitset, forward struct/union. TypeArena/semantic resolver 사용. 해당 kind의 실제 model 지원/표준 미결에 따라 Unsupported. |
| Constant/bound | 기존 IntegerExpression/ScopedIntegerConstants 및 AnnotationLiteral 재사용, checked narrowing/overflow, qualified lookup; 새 grammar가 필요하면 증거 기반 확장. const는 symbol이며 fake TypeArena node 아님. IDL nested template closing '>>'와 shift token은 parser context로 구분, string/char escape semantics 별도 검증. |
| Annotation | existing ScopeRegistry/annotation metadata, aggregate/member resolution, @id/@hashid/@autoid/@key/@optional/@must_understand/@external/@try_construct, extensibility, defaults/ranges/representations 및 custom declarations. explicit/inherited/effective와 lexical provenance를 구분. 아직 미지원 의미는 silent ignore 금지. |
| Publication | open/forward reservation은 owner-bound Id; unresolved forward 및 illegal cycle/inheritance/duplicate ID 검증. recursive references는 기존 builder validation. publish_draft/기존 freeze 경로에서 한 번 완료, all-or-nothing. |

지원 수준은 개발 예정 범위이며 실제 구현 완료 목록이 아니다. 기존 XML 코드에서 scalar/aggregate/collection/constant subset을 확인했다. IDL grammar, bitset/annotation 및 XML 미지원 요소를 모두 완료했다고 기록하지 않는다. 실제 UMAA/RTI XML 입력에 대한 full fixture 검증은 향후 수행(Experimental Services 제외 정책은 사용자 제공 corpus 범위로만 적용). XML type representation과 XSD validation/XML sample data/JSON은 다른 기능이며 현재 후속 옵션.

## 4. 오류·발행 시퀀스

```mermaid
sequenceDiagram
 participant A as Caller / Full PSM
 participant P as Optional TypeSource
 participant R as SourceResolver
 participant B as Scope and Builder Session
 participant D as ModelDocument
 A->>P: explicit provider, syntax, limits, budget
 P->>R: root or include, remaining cap
 R-->>P: canonical URI and source
 P->>B: bounded lexical/XML declaration lowering
 loop referenced source and declarations
 P->>R: resolve permitted include
 P->>B: reserve / define / resolve
 end
 P->>B: validate complete and freeze
 alt entire document valid
 B-->>D: one immutable graph, named roots
 D-->>A: swap owning result
 else error
 B-->>P: discard private session
 P-->>A: Status and bounded diagnostic; prior output unchanged
 end
```

```mermaid
stateDiagram-v2
 [*] --> Created
 Created --> Parsing: validated input and provider
 Parsing --> Resolving: include or reference
 Resolving --> Parsing: resolved
 Parsing --> Validating: complete input
 Validating --> Frozen: graph and metadata valid
 Frozen --> Published: all roots prepared
 Created --> Failed: invalid input
 Parsing --> Failed: syntax or budget failure
 Resolving --> Failed: missing or invalid source
 Validating --> Failed: semantic failure
 Frozen --> Failed: output allocation failure
 Failed --> [*]: discard session
 Published --> [*]
```

Status + optional ParseFailure: 실패에서도 bounded first diagnostic(uri/line/column, truncation)만 갱신, ModelDocument roots/diagnostics는 변경하지 않는다. 기존 COMMON DiagnosticSink의 최초 실패 stage와 충돌 없이 기록; ParseFailure는 source-specific 위치이며 오류 메시지/전체 목록을 무제한 할당하지 않는다. 성공 ModelDocument diagnostics는 bounded warning만. line/column은 1-based 후보, unknown=0, byte column/line ending 정의는 implementation audit에서 명시. provider/legacy exception 변환은 noexcept boundary에서 catch; untrusted provider가 noexcept 위반하면 복구 보장 없음. empty valid document와 malformed 구분, first/named 조회 및 nil 반환은 PSM 계약으로 별도. parse 성공 자체는 TypeObject wire identity나 DDS 등록 성공 증거가 아니다.

## 5. 구현/수락 계획 (미실행)

PARSER-R21-01 XML legacy fixture parity; 02 injected resolver, canonical identity, local/include and byte/depth limits; 03 IDL lexer/qualified lexical names/templates/constant range; 04 forward/reopened modules/recursive and invalid cycles; 05 inheritance/union/collection/enum/bitmask/annotations 및 provenance; 06 unknown grammar/unsupported preprocessor rejection; 07 malformed/late semantic/allocation failure and unchanged document; 08 two independent parse sessions/provider lifetime; 09 runtime without XML/IDL backend and no GEN link; 10 same IDL/XML semantic type parity and separately validated TypeObject bytes; 11 UMAA 64KiB+ type declarations and Windows/Linux source resolver. 기존 XML 과거 시험은 해당 SHA에만 적용. XML resolver/resource adapter와 IDL grammar rule matrix, PSM exact ABI 및 표준 원문 감사/독립 리뷰가 남아 있다. FRONT_SPI/FRONT_IDL/FRONT_XML 선언과 manifest 동기화; 실제 제품 소스, Core, CMake 변경 없음. 컴파일/시험/CI 미실행. 다음 M08 TypeDiscovery, M09 TypeSupport, M12 LanguageBinding. GEN DEFERRED_GEN, D1 NO-GO.
