# RFA-008o18 — owning parser-side context / strict admission

## 2026-12-16 — RFA-008o18 (OWNING_PARSER_CONTEXT / STRICT_ADMISSION, PARTIAL)

부모 `e4af85100db4425b60dc8d5c943fdf8afb1cef51`, DCR-502~504 PENDING. 기존 dynamic_type 모듈에 FullBindingContext.hpp/.cpp 추가: FactoryContext epoch/retire/admission, 단일 immutable owning parser composition 및 Traditional/Modern tag context, caller budget 유지, legacy singleton/global 경로 유지. TypeParser configuration 검증 및 resolver/backend strict capability 기본 false, 미지원 AccountedPeakRequired는 I/O 전 거부. capability는 신뢰 계약이지 실제 peak 증명 아님. factory config는 보존/복사하되 별도 작업량 강제 cap으로 적용하지 않음. VerifiedTypeEvidence 기반 import 미구현, PSM 전체 계약 완료 아님. 제품 165(142 HPP/23 CPP), module owner 111, 22 modules, fixture 105; direct include 356, 기존 전이 closure 변경 0, lexical cycle/direct owner violation 0, canonical 42 blob 동일. annotation_literals→foundation 직접 manifest edge 누락 수정(008o17 OperationBudget include, 기존 전이 의존). 신규 HPP/CPP는 composition 독립 책임과 parser/DAT/type-only 의존 차단 정당화; 새 module/archive 없음. fixture 작성만, configure/build/compile/link/install/test/CI/benchmark 미실행 [skip ci]. full accounting/semantic/caller/ABI/실측/독립 리뷰 및 WP13/14 G1~G7 OPEN; 008 PARTIAL, 009b HOLD. main/DynamicType branch/pinned dds-cdr/009a 보존. 상세: design/r2_3/RFA_008O18_FULL_PARSER_CONTEXT.ko.md.

## Scope and decisions

- FactoryContext is one explicit owner with immutable copied configuration and monotonic non-reused identity per linked image. Retirement closes admission; an already admitted operation may finish. No global registry or changed legacy singleton.
- FullBindingContext owns an injected TypeParser (which owns resolver/backend), immutable copied parse options and factory epoch. Both tag contexts reuse the same implementation. This is not full canonical PSM: native verified import and additional factory-config cap enforcement remain open.
- New 83-line HPP is justified by the independent composition types and dependency boundary, not line count. CPP holds non-template lifecycle and dispatch. Existing dynamic_type runtime owns both, with direct parser runtime dependency in split mode; single archive remains unchanged in topology. FSR-001~010 applied; no helper module/archive or duplicate parser/model.
- Strict mode requires both resolver and backend to opt in before any I/O; built-in DOM backends remain unsupported. An opt-in declaration cannot establish actual allocator behavior. Additive virtual methods need ABI review.
- Source fixture exercises factory lifecycle, ownership, wrong/retired epoch, validation, strict no-I/O, budget/alloc failures and output preservation. No execution.
- Static audit: 165 product blobs/bytes matched tree; 356 direct includes; prior closures unchanged; no cycles/direct manifest edge violations after declaring annotation_literals→foundation; 42 canonical hashes unchanged. This is lexical inventory and not all-function or caller conformance.

## Remaining source and gates

VerifiedTypeEvidence issuance and verified import (do not substitute raw DTO); full PSM ABI/semantic/error mapping and factory limits; real allocator-based peak bounds and comprehensive exact work accounting; diagnostics/warnings policy; entire external-caller and function-level audit; independent review and authorized verification only. Keep 008 PARTIAL and 009b HOLD.
