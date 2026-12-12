## R2 독립 리뷰 제출 자료 (DCR-019 및 최종 도식)
- 계약 기준 50ec0378906a75bc53b4d3284e39fed93d0cc083; 도식 생성 07d4260557d4b6b2755cc2966c429d1a692f1e98. 41 modules/92 edges, no cycle; 41/41 header blob agreement; 59 SVGs; 325 canonical existing records, 104 source paths, 182 Traditional rows/51 flagged choices, 73 Modern documented entries plus source-only; 65 findings = 59 REVIEW + 6 REVIEW_WITH_LIMITATION; all independent disposition OPEN. Product/build/test source 215 paths unchanged.
- 현재 **REVIEW_READY_WITH_LIMITATIONS / D1 NO-GO**. [최신 리뷰 패키지](../review_final/README.ko.md), [G1~G7 간소화 점검](../review_final/GATE_STATUS.ko.md), [프롬프트](../review_final/REVIEW_PROMPT.ko.md). 독립 리뷰에서 설계 적절성 판단, 기존 지적사항 확인, 표준 해석 선택. 실제 SMART DDS Core public PSM ABI headers 미확보, 완전한 source method parity 및 AST 검증 아님; exact ABI freeze 아직 아님. 사용자 D1 Go 전 구현/컴파일 금지. 이전 review_candidate/diagrams/기존 상태 항목은 역사적 자료. A/B/C 원본 지적사항 확인 완료. G1~G7은 제출 전 간소화된 누락·일치 점검이며 별도 컴파일 게이트 없음.

## DCR-017 — 원본 리뷰 대조 및 파일 전환 원칙
- R1 A/B 사용자 업로드 원본, C Library의 18 findings 원문 확인; 65/65 original IDs matched; 56 review candidates, 9 design gaps. Independent closure 없음.
- DCR-017: framed prefix requires explicit transport extent; receive-only compatibility, optional allocation-free diagnostics, bulk capacity measurement, Core symbol routing and concurrency/cache policies. 5 contract headers + manifest synchronized. Existing candidate diagrams stale, final freeze 후 재생성. [파일 역할/구현 전환](design/r2/README.md). D1 No-Go. 제품 소스 및 컴파일 없음.

## 2026-12-12 — R2 DCR-013~016 및 독립 리뷰 후보 패키지

- DCR-013 0db74a5dee6a65c41b5d2719d3eb4cd54125a63d (recursive execution/SIZE), DCR-014 e92b62bc4cbdf0693d6e1bbbefadf7d706366b0f (class migration/optional interop), DCR-015 431a406cdcc69ff9104626a1c23ed50789c00fb0 (canonical identity profile/standard decisions), DCR-016 aae04ae61971af7b6644d71cce60bdb85317ce16 (key proof/PSM/built-ins). 41 logical nodes/94 edges; 41 physical target rows; 41/41 exact Git blob agreement, 252 draft declaration/alias records. 382/382 class candidate dispositions (140 records in 14 directly inspected files, 327 product +55 draft); 104/104 source paths, 65/65 finding evidence links (OPEN). Product/build/test comparison 215 paths, 0 changes. 
- 도식 생성 c26f8dd6234cf27fd0c68baf0d4e08524cfa69e3: 53 SVGs (41 module declaration/migration + 2 overview + 6 sequence + 4 state), source DOT/index/HTML and reproducible JS generator. Latest candidate diagrams in design/r2/review_candidate; old diagrams historical. [review packet](design/r2/review_candidate/README.ko.md), [G1–G7](design/r2/review_candidate/GATE_STATUS.ko.md). Independent architecture/gap review candidate only, NOT final closed detailed design. D1 No-Go; exact S05 PSM ABI/API docs, remaining class/method and original A/B report verification, detailed Core/rule contracts remain. Original A/B exact raw files not found via Library search, C found. No implementation/compile/test. Final diagram regeneration and identical final review commit only after remaining full design freeze per owner. 

## 2026-12-12 — DCR-011/012 PSM 및 wire binding 상세 보강

- DCR-011 e67b0ea33ea4c9463081bb83bca361364d53d902: Annex C 182/182 normalized count/checksum, Traditional 182 signature candidates (51 flagged), Modern 17 source surfaces. Exact ABI/API docs/semantic decisions OPEN.
- DCR-012: WireSchema/ConversionPlan/DYN/SUP_DYNAMIC private states, DAT binding/transaction boundary 및 quota propagation; 5 headers + manifest synchronized. Annex B mask conflict S04 and DTO legality audited. 65 review rows linked to candidate design evidence, status unchanged OPEN. DAG 39 modules/85 edges, acyclic; static and TW closures checked. No compilation/implementation. D1 No-Go; final diagrams not regenerated yet. Remaining: exact PSM/ABI, standard decisions, recursive execution/binding, 382 class disposition, individual review original comparison and final G1–G7 audit.

## 2026-12-12 — DCR-009/010 DAT 및 Beta 확장 설계

- DCR-009 83a7a6f4d8161ce8d2ba5176216fad6e1c1c5fdc: DAT contract/header, native MemberId handle/selector, map key domain, explicit promotion allowlist, storage quota, 83 PSM rows의 의미 근거 보강. 1.3 p39/205–209 및 Beta p255–256 실제 첨부 확인. S08/PSM exact mapping OPEN.
- DCR-010: 1.4 changebar 63/63 issue별 영향 모듈/대응 후보 매트릭스; clean Beta의 fixed decimal, key payload, QoS 옵션, RTPS ID 차이, discriminator, XML/profile 원문 주요 부분 대조. S14–S16 OPEN_BETA. 1.3 정식 기준 유지; 1.4 전체 규범 및 IDL exact mapping 미완. 독립 리뷰 제출 전 G1~G7 미결 및 최종 도식 재생성 필요. D1 No-Go, 제품 코드/컴파일 없음.

## 2026-12-12 — DCR-007/008 독립 리뷰 설계 보강

- DCR-007 (0018148c6b2046a0c2dfb4d9a8f4dbeedad42c27): TW/TYPEID/LOOK/REGISTRY/MATCH 설계 계약 5개와 manifest 동기화; 39 modules/85 edges, no cycle. DCR-008: physical target 39개 후보, baseline source tree 경로 104/104 및 382 class record path coverage, 대상 제품 소스 baseline 차이 0. Modern 2012 원본 source/doc 초기 대조, 정확한 전체 매핑은 OPEN. Changebar 63 issue markers 확보. 독립 리뷰 요청서 초안: design/r2/INDEPENDENT_REVIEW_REQUEST_DRAFT.ko.md. D1 No-Go: G1~G7 전체 상세 설계 완성/최종 다이어그램 재생성 후 단일 commit 리뷰. 실제 구현/컴파일은 D1 Go 이후. 새 파일: design/r2/DCR_008_PHYSICAL_BOUNDARIES.ko.md, audit/PHYSICAL_TARGETS.tsv, audit/PSM2012_SOURCE_CHECK.ko.md. 기존 도식 및 dependency_closure.json은 이전 기준이며 최종 갱신 전 최신 증거로 사용 금지.

## 2026-12-12 — 최신 사용자 지시: R2 설계/구현 검증 분리 (D1)

- R2 상세 설계 완료 → G1~G7 설계 관점 검증 → 전체 모듈/클래스/시퀀스/상태 다이어그램 일괄 재생성 → 동일 설계 기준 독립 리뷰 → 리뷰 반영 및 사용자 D1 Go 승인 → 실제 구현 및 컴파일/시험 순서. 이 지시가 기존의 독립 리뷰 전 컴파일/물리 빌드/실행 요구에 우선한다.
- 설계 단계는 계약 선언, 상태/수명/오류/예산/ABI 방침, 논리 DAG, 표준 조항 추적, 클래스별 이관, 검증 시나리오 및 CMake target/include/link/install 경계의 설계 명세를 감사한다. 구현 코드를 만들거나 컴파일/링크/설치/실행/골든 바이트/벤치마크를 수행할 필요 없다. 설계 선언도 컴파일 선행 조건이 아니다. 미실행 시험은 구현 검증 단계로 명시 이관하며 PASS로 기록하지 않는다. 설계 증거와 구현 검증 증거를 분리한다. 기존 G1~G7의 설계 미결 항목은 그대로 해결해야 한다.
- 전체 다이어그램은 상세 설계 완료 후 독립 리뷰 직전에 한 번 일괄 갱신; 제품 소스 및 설계 인터페이스만 포함하고 시험/예제 제외. D1 승인 전 제품 구현 변경 금지. 필요한 원본 표준/자료를 확보할 수 없으면 정확한 파일명/버전/링크/필요 이유를 사용자에게 알려 업로드 요청하고 독립적으로 진행 가능한 설계를 계속한다.
- DDS-XTypes 1.3 formal/2020-02-04 및 Annex B/C normative IDL, DDS-PSM-Cxx 1.0 ptc/12-10-03 sources / ptc/12-10-04 API documentation은 정확한 PSM 검토에 우선 확보. 1.4 beta는 별도 참고. 고정 Core/제품 소스는 우선 GitHub/Space 활용. main/stable/CDR 및 수동 Actions 변경 금지.

## 2026-12-12 — R2 DCR-006 규범 및 게이트 상세 후보

- [DCR-006](../DCR_006_NORMATIVE_GATE_DETAIL.ko.md) (commit `34642ba6972075ce93b8084dc5c65d36402a88ff`): XTypes 1.3 TypeLookup 다중 root/opaque continuation/SCC 및 MATCH reader policy, writer offered representation 대조. 인터페이스와 상태/시퀀스 상세 후보, FRONT/GEN/SUP 계약 및 G1~G7 종료 근거 추가. 논리 DAG 39 nodes/84 edges, 선택 헤더 10/10 manifest 본문 일치, Annex C inventory 157 operations+25 properties 확인. 컴파일/런타임 검증 아님.
- D1 No-Go. 다음: DCR-006 선언 동기화 → 정확한 PSM/archive/remaining DAT/Core 설계 → 물리 target/클래스별 이관 및 전체 generator 검증 → 동일 review candidate 동결. 제품 소스 수정 및 독립 리뷰 제출 금지. Codex 사용량 직접 확인 불가.

## DCR-005 — LOOK/REGISTRY/MATCH declaration synchronization
- Added store incarnation and retained-byte/pinned-snapshot limits, explicit registration root, endpoint participant incarnation and pending policy revision/requested root. Manifest and three header bodies checked for exact agreement. These fields are design candidates; native-evidence proof, token uniqueness, normative QoS/wire mapping and implementation semantics remain OPEN. No compiler/runtime test in this batch. D1 No-Go.

# R2 evidence scope
- Module graph from manifest: 39 nodes; logical closure checks executed by generator. No production CMake changes.
- Aggregate includes of DDS_COMPOSE, SUP_CONVERT, API_INTEROP, both full PSM roots, GEN and TXT: GCC and Clang C++17 -Wall -Wextra -Werror -fsyntax-only passed. SUP_STATIC standalone with draft include path only: both compilers passed. No production link or ABI claim. Individual header matrix is separately recorded if completed.
- Prior implementation CTest 116/116 is historical, not a new design validation.
- Current preview DTO header reaches TypeRef via TypeObjectImport.hpp. Actual leaf isolation fails until extraction. Static draft header check does not prove installed generated runtime or CDR dependency isolation.
- XTypes 1.3 PDF text Annex B top-level TypeObject union has EK_COMPLETE and EK_MINIMAL only; inner unions define future extensibility default. Do not add a top-level wire ExtendedType based solely on review wording. §7.5.2.11.7 allows one direct outstanding loan per object, nil for absent or second loan, wrong-parent return precondition. Parent destruction policy is product candidate, not a claimed normative mandate.
- No new runtime tests, no MSVC, vendor, UMAA, full sanitizer, benchmark, or external reviewer results. D1 remains No-Go; do not submit as completed R2 yet.

## DCR-001 — 2026-12-12 (parent d3870f47858d40b2975d123c091f02e7f0016d66)
- Read-only in-memory inspection of exact parent CONTRACTS.md and PSM_MAPPING.tsv. Parsed each module heading and dependency list, DFS checked missing nodes and cycle absence: 39 nodes, 84 edges PASS. Transitive SUP_STATIC={CDR, COMMON, STAT}; DAT={COMMON, FND_GRAPH, MDL, VIEW}; TW={CDR, COMMON, TOBJ_DTO}. These are logical closures, not include/link checks.
- PSM inventory parsed: 182 rows = 157 operations + 25 properties. DynamicData 83 rows = 34 scalar, 34 plural, 2 complex, 12 other operations, 1 property. Candidate routing updated, exact PSM mapping/status columns preserved. All other class rows unchanged. No operation counted as implementation/conformance PASS.
- XTypes 1.3 §7.5.2.11 text inspected; PDF screenshots returned access error. Official Modern source/api-doc archive links identified but not unpacked/verified. DCR contains provisional contracts; remaining disputed index, map, descriptor, promotion, bitset and lifetime cases OPEN.
- No generator, compiler, product test, runtime, Windows, vendor, benchmark or independent review executed in this batch. Prior evidence is historical. D1 No-Go.

## DCR-002 parent 749a1ad6ee61bac2da0d909d38d2aab7f50c5952
- Connector JS parsed current manifest, checked all dependency nodes and cycles: 39 nodes / 84 edges, SUP_STATIC/DAT/TW expected closures PASS. Changed module headers (COMMON, DAT, TYPEID, WIRE_SCHEMA, COMP_NATIVE, IR, DYN, STAT) generated from manifest with same header format as generate.py; no native compilation, full generator/diagrams, install/link or runtime test executed. Previous diagrams are historical. XTypes PDF text and screenshots 125/230, RTPS attached Table 10.3, pinned Core five headers inspected. Exact archive, remaining design and external review OPEN. D1 No-Go.

## DCR-003 (parent 2c5e05fa91901f46ee31b2d780619954cf58225c)
- DTO draft native include removed; generator configured to compile leaf closures without production include path. Actual isolated syntax: GCC 14.2.0 and Clang 17.0.0, each 8/8. Command for each header: printf '#include "<module>.hpp"\\n' | <compiler> -std=c++17 -Wall -Wextra -Werror -fsyntax-only -x c++ -I. -
- Exact compiled Git blobs: CDR b66341d68c0ff8bf58eb46595755a0dedef9c78e; COMMON 97683ef836b2fe46c5382d7f354f78c43a77c675; LOOK 9ebfe3001508474f91e5752afb393af51d4347e3; STAT f9fd67902af21997799aaded10cf6b43b066143a; SUP_STATIC 757ef9993bbcc5599cd425d1f0724696828aef59; TOBJ_DTO 309db6fa6bef0c920ebee93e99f31738f66aa114; TW 8683170658e6669dd0b3e29f330a3bd289fa1427; TYPEID aabb7073f984f934384069421c505c405f510f47. All 7 unchanged parent blob SHAs checked against connector fetch, new DTO create_blob SHA matched compiled bytes. No production include or CDR source in isolated directory; CDR.hpp is design placeholder.
- No complete source checkout, production CMake/link/ABI/runtime/golden/vendor tests, full generator/diagrams or external review executed. D1 No-Go. See TYPEOBJECT_DTO_DETAIL.ko.md.
