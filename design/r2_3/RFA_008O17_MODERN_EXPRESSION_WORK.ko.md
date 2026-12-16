# RFA-008o17 — Modern projection / shared constant work (PARTIAL)

기준 부모 `8c127e7e3a3d0d312f55b0f067379d0b46a69322`. DCR-499~501.

- Modern explicit TypeProvider의 기존 result-vector 계상에 root 방문, native-name borrowed view 및 문자열 복제, root annotation occurrence/lexical text/결과 vector/unique 검사/immutable vector holder의 선정 논리 work를 연결. 기존 legacy 이름/annotation/미지원 projection 정책과 호출 signature 보존. BudgetExceeded는 Binding 첫 진단 및 기존 예외 매핑. Native name borrow는 lvalue 한정. 실제 allocator overhead, lookup 전체 비교 및 모든 PSM projection 경로는 미계상.
- IntegerExpression의 입력 길이/산술 work 부족을 typed ValidationStepsExceeded로 구분, 기존 4096-byte/64-parenthesis hard cap 유지, explicit parser는 options.syntax_depth와 COMMON DepthGuard도 사용. IDL 상수 expression과 nested name lookup이 같은 active size_t counter 사용하여 중첩 독립 charge 및 뒤늦은 settlement 실패 위험 제거. ScopeRegistry/Session/Arena의 선택적 caller-step overload로 기존 lexical lookup/introduce guard 재사용; legacy resolve/lookup exception category 유지. XML constant evaluator의 기존 cumulative local cap과 COMMON의 더 작은 counter 연결, XML 직접 type lookup에도 opt-in work 연결. local scope allocation/qualified names/다른 resolver 및 전체 parser work는 아직 완전 계상 아님.
- Existing XML/type_parser_boundary fixture에 Modern bytes N-1 및 Binding witness, IDL parenthesis depth/step 부족과 결과 보존 추가. 실제 테스트 미실행.
- 제품 11개, 기존 fixture 2개 수정, 신규 제품 파일/모듈/archive 없음. lexical direct edges 349→353, 163개 중 전이 closure 변경 1: frontend/xml/ScopedIntegerConstants.hpp. XML private helper가 기존 XML facade가 이미 의존하는 TypeParser의 ParserSemanticWork를 재사용; static/wire leaf 전이 변경 0 및 cycle 0. manifest/CMake 변경 없음. Canonical 42, main/DynamicType branch, pinned Core, 009a 변경 없음.
- 승인 API_MODERN_FULL/API_TRAD_FULL create는 FactoryContext와 owning ExternalTypeSource/SourceResolver 및 VerifiedTypeEvidence import를 요구한다. 현재 FactoryContext/VerifiedTypeEvidence의 canonical 구현 부재로 기존 preview를 완전 context라고 선언하지 않는다. 009b HOLD를 유지하며 별도 선행 계약 disposition 필요.
- FRONT_SPI AccountedPeakRequired는 built-in IDL/XML에서 기존 Unsupported 유지(전용 allocator 없이 hard peak를 보장한다고 주장하지 않음). owning successful diagnostic list는 o15 구현, 내장 warning 생성은 미구현. 정확한 peak, 전 경로 allocation/items/bytes/steps, full PSM context, per-method/외부 caller/ABI/실측/독립 검증 OPEN.
- configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci]; WP13/14 G1~G7 OPEN, 독립 리뷰 PENDING, 008 PARTIAL, 009b HOLD.

## 변경 제품 blob

- `include/dds/core/xtypes/Annotations.hpp` — `e8c9a311754d14dd42e1f3c8b62bdaed470225b0`, 11930 bytes, 218 lines
- `include/dds/core/xtypes/DynamicType.hpp` — `0b618da2593ea99ef69c89c1ee88e99ed8a46369`, 6975 bytes, 125 lines
- `include/dds/core/xtypes/TypeProvider.hpp` — `d394c0c1fee3874fc6a4caa6f2d1e64f7f054875`, 3743 bytes, 70 lines
- `include/dds/xtypes/detail/Psm2012Reference.hpp` — `54e3c6c0d1b91d2dd03808f0441043a88890b3de`, 12835 bytes, 214 lines
- `include/dds/xtypes/detail/IntegerExpression.hpp` — `41e0e496631270642d72aa4c9482ca409584890c`, 8317 bytes, 167 lines
- `include/dds/xtypes/detail/ScopeRegistry.hpp` — `779356701cebc22cfc51953a21b6d83d56fdfb73`, 28347 bytes, 526 lines
- `include/dds/xtypes/detail/ScopeSession.hpp` — `01a7e454a07e9ff00045d107dd6d1e5e35e42209`, 5754 bytes, 100 lines
- `include/dds/xtypes/detail/ScopeArena.hpp` — `b4f54016248ac9a862c05f5b874f0d019a0d4e57`, 29037 bytes, 497 lines
- `src/IdlTypeParser.cpp` — `7081f20eabcac3bffb441da1451994bc5628ad78`, 89045 bytes, 1518 lines
- `frontend/xml/ScopedIntegerConstants.hpp` — `aba26190d647d7bce545a9fbd29726e728f5be63`, 2905 bytes, 50 lines
- `frontend/xml/XmlTypeSource.cpp` — `589f6e9068974d4ddda4103cf006a01c48fef3a4`, 38473 bytes, 598 lines
