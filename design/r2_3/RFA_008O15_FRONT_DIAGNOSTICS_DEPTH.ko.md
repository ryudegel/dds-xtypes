# RFA-008o15 — owning diagnostics / injected XML depth (PARTIAL)

기준 부모 `3960811b2199f39b2b4240f459e84ba64dbc246f`. DCR-495~496. 승인 FRONT_SPI 원문과 현재 TypeParser/IDL/XML 및 양 PSM entry를 대조했다.

- TypeParseLimits에 max_diagnostic_bytes(0), diagnostics(32)를 기존 aggregate field 뒤에 추가하여 기존 positional 초기화의 의미를 보존한다. ParsedTypeDocument에 owning ParserDiagnostic vector 및 전체 swap 추가. URI+message 누적 byte cap, count cap, URI path cap, UTF-8/no-NUL 검사 및 방문 work 차감 후 root/diagnostics 동시 발행. empty string 허용, cap 0은 nonempty text 금지. 실패 시 두 vector 보존. backend 사전 materialization cap/예산 책임은 별도이고 facade 사후 검사는 임의 backend의 실제 peak allocation 보장이 아니다.
- IDL/XML direct backend 성공도 두 vector를 함께 교체한다. 현행 IDL/XML 문법은 별도 성공 진단을 생산하지 않아 빈 목록을 반환한다. 새로운 warning 생성/실패 상세 owning collection은 구현하지 않았다. 고정 ParseFailure와 COMMON 첫 실패 유지.
- injected XML include 및 module 재귀에 기존 COMMON DepthGuard 연결. local XML limit, legacy filesystem 경로, 실패 witness 및 누적 작업량 환불 없음 유지. root depth 0, module/include edge당 하나. libxml2 DOM construction 및 그 밖의 semantic recursion/peak은 보장하지 않는다.
- 기존 type_parser_boundary_test와 xml_type_source_test에 cap, owning result, 실패 원자성, 성공 stale 진단 제거, nested depth/복원 fixture 작성. 실제 실행 없음.
- 4 제품 / 2 기존 fixture 변경. 새 제품 파일/모듈/라이브러리 없음. project include 변경 없음(XML std optional 직접 include만 추가), 이전 163 제품/348 lexical edge/109 owner의 구조 유지 예상; 변경 제품 blob/byte 행 갱신, 전체 새 AST/외부 caller 재감사 아님. canonical 42 및 pinned Core/main/DynamicType/009a 변경 없음. ParsedTypeDocument/TypeParseLimits layout 및 backend binary ABI 검증 필수.
- 남은 008: exact session/semantic/peak accounting, provider diagnostic 사전 allocation enforcement 및 built-in 진단 정책, PSM projection/import end-to-end budget 및 full composition, per-method 의미/중복/외부 caller, 실제 ABI/performance/독립 검증. 008 PARTIAL, 009b HOLD, WP13/14 G1~G7 OPEN. configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci].

## 변경 제품 blob

- `include/dds/xtypes/detail/TypeParser.hpp` — `6403fc5b429464dc81d6b3b263ad1161d814da8d`, 8785 bytes, 192 lines
- `src/TypeParser.cpp` — `aaa9f56e5e99da5b099b960e518bbe0a3c00c9bf`, 8382 bytes, 150 lines
- `src/IdlTypeParser.cpp` — `dbf3de4eccf23cc6ec7c7bfee765fc930586ed90`, 88565 bytes, 1512 lines
- `frontend/xml/XmlTypeSource.cpp` — `b30b64888230ee8a2d0c9595268263bec4493e4b`, 38077 bytes, 590 lines

계정 사용량 직접 조회 불가.
