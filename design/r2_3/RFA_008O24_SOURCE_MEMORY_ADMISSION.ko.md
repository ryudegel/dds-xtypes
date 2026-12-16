# RFA-008o24 — source materialization admission (PARTIAL)

## 2026-12-16 — RFA-008o24 (SOURCE MATERIALIZATION ADMISSION, PARTIAL)

부모 `c58746975c785e4f12d868d50537cb1a6f56522d`, DCR-514 PENDING. 기존 resolve_parser_source의 root/include 요청 cap에 caller remaining logical bytes 및 session extent 연결; zero allowance 사전 거부, 응답 URI+text extent는 pre-call allowance와 비교하여 이미 debit한 provider의 이중 차감 없음. 초과/실패 output 보존, provider 소비 환불 없음. Strict AccountedPeakRequired의 기존 built-in IDL/XML 미지원 유지. 전체 allocator peak와 libxml2 DOM/STL/type arena allocation coverage는 구현되지 않음; 외부 capability는 신뢰 계약. 168 product, 22 modules, canonical42 및 include363 유지. fixture 작성만, configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci]; WP13/14 G1~G7 OPEN, 독립 리뷰 PENDING, 008 PARTIAL, 009b remainder HOLD. 다음 o25. 상세 design/r2_3/RFA_008O24_SOURCE_MEMORY_ADMISSION.ko.md.

### Scope
The shared provider boundary caps request.max_bytes before resolve and rejects returned URI + text beyond initial caller byte allowance. Existing source/path/session status takes precedence. A provider that consumes its allowance before returning can succeed; no duplicate debit. A nonconforming provider can still allocate beyond cap internally; the facade cannot prove allocation behaviour by inspecting the returned strings.

### Hard peak remains OPEN
- SourceBoundedDom does not bound libxml2 DOM heap, parser STL capacity/temporary allocations, TypeArena construction, sidecars or provider-internal allocations.
- SampleStorageAllocator measures sample-owner allocation requests and is not an authority for grammar/source memory. Do not share the DAT owner's lifetime or ledger with the parser or add process-global libxml2 allocator hooks. A complete strict path must bound all allocation owners and preserve their lifetimes/rollback, then be independently tested.
- Existing AccountedPeakRequired fails before I/O for built-in unsupported components; custom opt-in is a contract, not a measured proof. No global memory policy, no new allocator or module. 
- Added zero/small allowance and fully prepaid provider fixtures; not executed. Exact accounting, peak and ABI review OPEN. 008 cannot be closed from this batch.
