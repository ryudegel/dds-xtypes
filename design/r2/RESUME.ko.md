## DCR-020 — 사용자 요청: 구조 단순화 필수 독립 리뷰
- 현재 41개 계약/92 edges 및 제품 코드는 그대로. Fast DDS/Cyclone DDS 실제 고정 소스 트리 비교, 12개 관리 그룹+외부 CDR의 41/41 매핑 및 그룹 DAG(35 edges, cycle 0) 추가. [검토 요구](DCR_020_SIMPLIFICATION_REVIEW.ko.md). 최종 리뷰 README/PROMPT/GATE에 반영. 숫자 강제 금지, static/dual PSM/TW/host 격리 및 기능 보존. 독립 리뷰 결과와 사용자 승인 전 실제 구조 변경/구현 금지. D1 No-Go.

## R2 독립 리뷰 제출 자료 (DCR-019 및 최종 도식)
- 계약 기준 50ec0378906a75bc53b4d3284e39fed93d0cc083; 도식 생성 07d4260557d4b6b2755cc2966c429d1a692f1e98. 41 modules/92 edges, no cycle; 41/41 header blob agreement; 59 SVGs; 325 canonical existing records, 104 source paths, 182 Traditional rows/51 flagged choices, 73 Modern documented entries plus source-only; 65 findings = 59 REVIEW + 6 REVIEW_WITH_LIMITATION; all independent disposition OPEN. Product/build/test source 215 paths unchanged.
- 현재 **REVIEW_READY_WITH_LIMITATIONS / D1 NO-GO**. [최신 리뷰 패키지](review_final/README.ko.md), [G1~G7 간소화 점검](review_final/GATE_STATUS.ko.md), [프롬프트](review_final/REVIEW_PROMPT.ko.md). 독립 리뷰에서 설계 적절성 판단, 기존 지적사항 확인, 표준 해석 선택. 실제 SMART DDS Core public PSM ABI headers 미확보, 완전한 source method parity 및 AST 검증 아님; exact ABI freeze 아직 아님. 사용자 D1 Go 전 구현/컴파일 금지. 이전 review_candidate/diagrams/기존 상태 항목은 역사적 자료. A/B/C 원본 지적사항 확인 완료. G1~G7은 제출 전 간소화된 누락·일치 점검이며 별도 컴파일 게이트 없음.

## DCR-018 — model/default 및 XML inventory 정밀 대조
- [설계](DCR_018_MODEL_DEFAULT_INVENTORY.ko.md): actual TypeRef/Metadata/Arena/MemberDefaults and XML source inspected. Named collection sidecar, bare arena provenance invariant, Unknown default 5-operation matrix, FactoryContext lifecycle. XML 4 historic rows = 2 declarations; 2 duplicate aliases explicitly marked, raw 382 records retained. Original audit 59 REVIEW/6 GAP, independent closure none. 4 header groups synchronized, DAG unchanged. Old review candidate explicitly stale, final diagrams deferred. D1 No-Go, no production edits.

## DCR-017 — 원본 리뷰 대조 및 파일 전환 원칙
- R1 A/B 사용자 업로드 원본, C Library의 18 findings 원문 확인; 65/65 original IDs matched; 56 review candidates, 9 design gaps. Independent closure 없음.
- DCR-017: framed prefix requires explicit transport extent; receive-only compatibility, optional allocation-free diagnostics, bulk capacity measurement, Core symbol routing and concurrency/cache policies. 5 contract headers + manifest synchronized. Existing candidate diagrams stale, final freeze 후 재생성. [파일 역할/구현 전환](design/r2/README.md). D1 No-Go. 제품 소스 및 컴파일 없음.

## 2026-12-12 — R2 DCR-013~016 및 독립 리뷰 후보 패키지

- DCR-013 0db74a5dee6a65c41b5d2719d3eb4cd54125a63d (recursive execution/SIZE), DCR-014 e92b62bc4cbdf0693d6e1bbbefadf7d706366b0f (class migration/optional interop), DCR-015 431a406cdcc69ff9104626a1c23ed50789c00fb0 (canonical identity profile/standard decisions), DCR-016 aae04ae61971af7b6644d71cce60bdb85317ce16 (key proof/PSM/built-ins). 41 logical nodes/94 edges; 41 physical target rows; 41/41 exact Git blob agreement, 252 draft declaration/alias records. 382/382 class candidate dispositions (140 records in 14 directly inspected files, 327 product +55 draft); 104/104 source paths, 65/65 finding evidence links (OPEN). Product/build/test comparison 215 paths, 0 changes. 
- 도식 생성 c26f8dd6234cf27fd0c68baf0d4e08524cfa69e3: 53 SVGs (41 module declaration/migration + 2 overview + 6 sequence + 4 state), source DOT/index/HTML and reproducible JS generator. Latest candidate diagrams in design/r2/review_candidate; old diagrams historical. [review packet](design/r2/review_candidate/README.ko.md), [G1–G7](design/r2/review_candidate/GATE_STATUS.ko.md). Independent architecture/gap review candidate only, NOT final closed detailed design. D1 No-Go; exact S05 PSM ABI/API docs, remaining class/method and original A/B report verification, detailed Core/rule contracts remain. Original A/B exact raw files not found via Library search, C found. No implementation/compile/test. Final diagram regeneration and identical final review commit only after remaining full design freeze per owner. 

## DCR-016 — KeyHash/PSM/Built-in 계약

- [설계](DCR_016_KEY_PSM_BUILTINS.ko.md): threshold proof shared SIZE/COMMON, DAT Byte/descriptor/append choices, built-in exact Annex E shapes + atomic registry batch, 1.3 profile boundary. 5 design headers synchronized. S07/S08/S11 proposal with limitations; S05 exact DDS ABI/Modern signature still open. D1 No-Go, no compilation.

## DCR-015 — 표준 결정/CanonicalIdentityProfile

- [상세 설계](DCR_015_CANONICAL_PROFILE_DECISIONS.ko.md), S01–S16 concrete design decisions matrix, typed identity profile & TW edition, pure TYPEID projection, explicit TypeInformation roots. Correct PDF vs machine IDL Int8/UInt8 discrepancy. 41 nodes/94 edges acyclic, 8 headers synced. S05/S07/S08/S11 full design blockers remain; no product code/compile. D1 No-Go.

## DCR-014 — 클래스/파일 이관 후보 및 경계 보강

- [설계](DCR_014_CLASS_MIGRATION_BOUNDARIES.ko.md): 382/382 class records owner/disposition/target; 104/104 paths, 140 records in 14 directly inspected source files, rest inventory-routing only. 10 extra Modern detail headers inspected (27 total). Add optional API_INTEROP_FULL, COMMON digest/key finish, FRONT_SPI explicit provider. 41 nodes/93 edges DAG, static leaf and SUP_DYNAMIC PSM isolation preserved. D1 No-Go, no compiler/product changes. Final diagram generation pending.

## DCR-013 — 재귀 실행 및 최대 크기 단일 권위

- [상세 설계](DCR_013_RECURSIVE_EXECUTION_SIZE.ko.md): recursive entry/context/frame 및 Return, SIZE(IR,CDR) shared size/key branch authority. 40 nodes/89 edges(외부 CDR 포함), acyclic, GEN excludes DAT/DYN, static leaf and TW isolation unchanged. Manifest/5 headers/physical target/generator synced. No product code or compile. S07 and final diagrams remain OPEN. D1 No-Go.

## 2026-12-12 — DCR-011/012 PSM 및 wire binding 상세 보강

- DCR-011 e67b0ea33ea4c9463081bb83bca361364d53d902: Annex C 182/182 normalized count/checksum, Traditional 182 signature candidates (51 flagged), Modern 17 source surfaces. Exact ABI/API docs/semantic decisions OPEN.
- DCR-012: WireSchema/ConversionPlan/DYN/SUP_DYNAMIC private states, DAT binding/transaction boundary 및 quota propagation; 5 headers + manifest synchronized. Annex B mask conflict S04 and DTO legality audited. 65 review rows linked to candidate design evidence, status unchanged OPEN. DAG 39 modules/85 edges, acyclic; static and TW closures checked. No compilation/implementation. D1 No-Go; final diagrams not regenerated yet. Remaining: exact PSM/ABI, standard decisions, recursive execution/binding, 382 class disposition, individual review original comparison and final G1–G7 audit.

## DCR-011 — PSM 매핑 원문 감사

- [설계](DCR_011_PSM_CONTRACT_MAPPING.ko.md): Annex C 182/182 inventory normalized count/checksum match, 182 Traditional signature candidate rows, 17 Modern archive source surfaces. C++1.2 text Table4.2 verified; screenshot inaccessible, actual DDS Core ABI and exact Modern API-doc/semantic decisions OPEN. D1 No-Go.

## 2026-12-12 — DCR-009/010 DAT 및 Beta 확장 설계

- DCR-009 83a7a6f4d8161ce8d2ba5176216fad6e1c1c5fdc: DAT contract/header, native MemberId handle/selector, map key domain, explicit promotion allowlist, storage quota, 83 PSM rows의 의미 근거 보강. 1.3 p39/205–209 및 Beta p255–256 실제 첨부 확인. S08/PSM exact mapping OPEN.
- DCR-010: 1.4 changebar 63/63 issue별 영향 모듈/대응 후보 매트릭스; clean Beta의 fixed decimal, key payload, QoS 옵션, RTPS ID 차이, discriminator, XML/profile 원문 주요 부분 대조. S14–S16 OPEN_BETA. 1.3 정식 기준 유지; 1.4 전체 규범 및 IDL exact mapping 미완. 독립 리뷰 제출 전 G1~G7 미결 및 최종 도식 재생성 필요. D1 No-Go, 제품 코드/컴파일 없음.

## DCR-009 — DAT 접근 및 자원 계약

- [DAT 상세 설계](DCR_009_DAT_ACCESS_DETAIL.ko.md), DAT manifest/header 동기화. 실제 1.3 인쇄 p39/205–209 및 1.4 p255–256 원문 확인. 83 DAT PSM inventory routing 상태에 근거 추가; native map key domain, promotion allowlist, member handle, discriminator selector, storage quota. 미결 S08 및 정확한 PSM 매핑 OPEN. D1 No-Go, 컴파일 없음.

## 2026-12-12 — DCR-007/008 독립 리뷰 설계 보강

- DCR-007 (0018148c6b2046a0c2dfb4d9a8f4dbeedad42c27): TW/TYPEID/LOOK/REGISTRY/MATCH 설계 계약 5개와 manifest 동기화; 39 modules/85 edges, no cycle. DCR-008: physical target 39개 후보, baseline source tree 경로 104/104 및 382 class record path coverage, 대상 제품 소스 baseline 차이 0. Modern 2012 원본 source/doc 초기 대조, 정확한 전체 매핑은 OPEN. Changebar 63 issue markers 확보. 독립 리뷰 요청서 초안: design/r2/INDEPENDENT_REVIEW_REQUEST_DRAFT.ko.md. D1 No-Go: G1~G7 전체 상세 설계 완성/최종 다이어그램 재생성 후 단일 commit 리뷰. 실제 구현/컴파일은 D1 Go 이후. 새 파일: design/r2/DCR_008_PHYSICAL_BOUNDARIES.ko.md, audit/PHYSICAL_TARGETS.tsv, audit/PSM2012_SOURCE_CHECK.ko.md. 기존 도식 및 dependency_closure.json은 이전 기준이며 최종 갱신 전 최신 증거로 사용 금지.

## DCR-007 — TypeLookup/Match 계약 동기화

- [상세 설계](DCR_007_LOOKUP_MATCH_CONTRACTS.ko.md): TW/TYPEID/LOOK/REGISTRY/MATCH 선언 및 5개 header 동기화. 39 nodes/85 edges DAG 검사, static 및 TW leaf 유지. 1.3 원본 재확인; SCC group index=0, multi-root, pending staging, native root proof, strict equivalence/reader QoS. D1 No-Go. 잔여 G1~G7/PSM/1.4 차이/전체 다이어그램은 완료 전까지 OPEN. 컴파일은 D1 Go 이후.

## 2026-12-12 — 원본 기준 자료 재확보 및 1.4 Beta 추적

- 사용자 업로드 XTypes 1.3 PDF 및 Modern PSM 소스/API 아카이브 SHA-256 기존 기준과 3/3 일치. 기존 프로젝트 1.4 Beta PDF도 해시 확인. [자료 확인 및 버전 추적 방침](audit/REFERENCE_INPUTS_2026-12-12.ko.md). 1.3 정식 적합성 유지, 1.4 Beta 변경 영향은 별도 추적하고 기존 동작 변경은 승인 후 결정. 원본은 Git에 복제하지 않았으며 새 작업 환경은 첨부 접근 확인 필요. G6 전체 매핑/버전 차이 감사 미완료, D1 No-Go. 설계 완료 및 독립 리뷰 직전 전체 다이어그램 생성, D1 Go 이후 실제 구현/컴파일.

## 2026-12-12 — 최신 사용자 지시: R2 설계/구현 검증 분리 (D1)

- R2 상세 설계 완료 → G1~G7 설계 관점 검증 → 전체 모듈/클래스/시퀀스/상태 다이어그램 일괄 재생성 → 동일 설계 기준 독립 리뷰 → 리뷰 반영 및 사용자 D1 Go 승인 → 실제 구현 및 컴파일/시험 순서. 이 지시가 기존의 독립 리뷰 전 컴파일/물리 빌드/실행 요구에 우선한다.
- 설계 단계는 계약 선언, 상태/수명/오류/예산/ABI 방침, 논리 DAG, 표준 조항 추적, 클래스별 이관, 검증 시나리오 및 CMake target/include/link/install 경계의 설계 명세를 감사한다. 구현 코드를 만들거나 컴파일/링크/설치/실행/골든 바이트/벤치마크를 수행할 필요 없다. 설계 선언도 컴파일 선행 조건이 아니다. 미실행 시험은 구현 검증 단계로 명시 이관하며 PASS로 기록하지 않는다. 설계 증거와 구현 검증 증거를 분리한다. 기존 G1~G7의 설계 미결 항목은 그대로 해결해야 한다.
- 전체 다이어그램은 상세 설계 완료 후 독립 리뷰 직전에 한 번 일괄 갱신; 제품 소스 및 설계 인터페이스만 포함하고 시험/예제 제외. D1 승인 전 제품 구현 변경 금지. 필요한 원본 표준/자료를 확보할 수 없으면 정확한 파일명/버전/링크/필요 이유를 사용자에게 알려 업로드 요청하고 독립적으로 진행 가능한 설계를 계속한다.
- DDS-XTypes 1.3 formal/2020-02-04 및 Annex B/C normative IDL, DDS-PSM-Cxx 1.0 ptc/12-10-03 sources / ptc/12-10-04 API documentation은 정확한 PSM 검토에 우선 확보. 1.4 beta는 별도 참고. 고정 Core/제품 소스는 우선 GitHub/Space 활용. main/stable/CDR 및 수동 Actions 변경 금지.

## 2026-12-12 — R2 DCR-006 규범 및 게이트 상세 후보

- [DCR-006](DCR_006_NORMATIVE_GATE_DETAIL.ko.md) (commit `34642ba6972075ce93b8084dc5c65d36402a88ff`): XTypes 1.3 TypeLookup 다중 root/opaque continuation/SCC 및 MATCH reader policy, writer offered representation 대조. 인터페이스와 상태/시퀀스 상세 후보, FRONT/GEN/SUP 계약 및 G1~G7 종료 근거 추가. 논리 DAG 39 nodes/84 edges, 선택 헤더 10/10 manifest 본문 일치, Annex C inventory 157 operations+25 properties 확인. 컴파일/런타임 검증 아님.
- D1 No-Go. 다음: DCR-006 선언 동기화 → 정확한 PSM/archive/remaining DAT/Core 설계 → 물리 target/클래스별 이관 및 전체 generator 검증 → 동일 review candidate 동결. 제품 소스 수정 및 독립 리뷰 제출 금지. Codex 사용량 직접 확인 불가.

## DCR-005 — LOOK/REGISTRY/MATCH declaration synchronization
- Added store incarnation and retained-byte/pinned-snapshot limits, explicit registration root, endpoint participant incarnation and pending policy revision/requested root. Manifest and three header bodies checked for exact agreement. These fields are design candidates; native-evidence proof, token uniqueness, normative QoS/wire mapping and implementation semantics remain OPEN. No compiler/runtime test in this batch. D1 No-Go.

## DCR-004 — 상태 계약 후보
- [LOOK/REGISTRY/MATCH 상세 설계](LOOK_REGISTRY_MATCH_DETAIL.ko.md) 추가. 선언 보강 및 표준 대조/검증 미완. D1 No-Go, 제품 변경 없음. 다음: 계약 manifest 동기화 및 G1~G7 잔여 설계.

# R2 설계 재개 체크포인트
- 활성 브랜치 `xtypes-redesign-wip-annotation-type`, 기존 구현 기준 `8ba382ce139f1b791b26e330bd7e0680174f4572`, Core `f9363e7a68124da5746da2ca1a2cc6383116c353` (dds-cdr Space 우선 사용).
- 사용자 최신 지시: 전체 상세 클래스/함수/모듈 인터페이스 설계를 먼저 완성하고 독립 리뷰를 다시 받은 뒤 구현 시작. 설계 변경도 GitHub 활성 브랜치에 커밋. 새 창은 HEAD와 root AGENTS/RESUME/HANDOFF/DEVELOPMENT_STATUS부터 읽기. 기존 제품 코드 변경 금지, main/stable/CDR 변경 금지, 수동 Actions 금지.
- R2는 아직 D1 No-Go. `CONTRACTS.md`, `TARGET_DESIGN.ko.md`, `generate.py`, `audit/`의 원본 리뷰 65건/21묶음 및 표준 결정 OPEN 추적을 읽는다. `python3 generate.py --source <checkout> --check`는 설계 선언 문법/DAG 검사이며 제품 구현, ABI, 런타임 통과가 아니다. Graphviz dot 및 GCC/Clang 필요.
- 우선순위: (1) Annex C/Traditional/Modern PSM 원문 정확한 시그니처/오류/nil/수명 전수 매핑, (2) DAT storage private fields, mutable access/insertion 및 default/promotion/bitset/map, (3) DTO leaf extraction 설계와 identity/closure/wire schema/IR 완전 필드, (4) profile legality, Core budget bridge/Key sizing, (5) 독립 include/install/link 검증용 설계 harness 및 전체 기존 클래스 매핑, (6) 전체 및 모듈별 class/sequence/state diagrams와 계약별 gate 확인. 필요 자료가 없으면 정확한 파일/커밋과 이유 기록. R2 완료 후 재리뷰용 동일 커밋 고정, 사용자가 리뷰 전달. 사용자 D1 승인 전 구현 재개 금지.
- Codex 사용량 직접 확인 불가: 임의 추정 금지. 현재 소스 이전 GCC116/116 등은 이전 구현 증거이며 R2 검증이 아니다.

## DCR-001 후속 재개
- [DAT/PSM 상세 후보](DAT_PSM_DETAIL.ko.md), [PSM inventory](audit/PSM_MAPPING.tsv), [검증](audit/VERIFICATION.md) 참조. 83 DAT operation/property routing 완료(정확한 PSM 매핑 아님). 다음은 공식 Modern archive 확보 및 Traditional/Modern 전수 signature/error/lifetime audit, 이후 DCR의 DAT 상태·selector를 manifest/생성 헤더에 동기화. D1 No-Go.

## DCR-002 후속 재개
- WIRE_DAT_DETAIL.ko.md 및 manifest 변경 선언 확인. 2012 PSM 기존 원문 감사 기록 docs/reviews/R0_34_PSM2012_REFERENCE.md 활용, 원본 archive 복구 및 전수 검증 필요. 다음 DTO leaf / exact PSM / LOOK/REGISTRY/GEN/front 계약, 물리 target 및 클래스 이관, 전체 생성 도식/검증. 구현·독립 리뷰 제출 금지(D1 No-Go).

## DCR-003 후속
- TYPEOBJECT_DTO_DETAIL.ko.md 및 계약 manifest 확인. draft DTO leaf 격리 8/8 각 compiler. 다음 TW/TYPEID wire contracts 및 sidecar, LOOK/REGISTRY/MATCH, GEN/front/support, exact PSM 및 physical targets, full diagrams/syntax/migration gate. 리뷰 제출/제품 구현 보류.
