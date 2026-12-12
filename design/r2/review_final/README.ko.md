# SMART DDS XTypes R2 — 독립 설계 리뷰 제출 패키지

**REVIEW_READY_WITH_LIMITATIONS. D1 NO-GO.** 본 자료는 설계 리뷰를 실시하기 위한 고정 스냅샷이다. 독립 리뷰의 결론을 받거나 구현에 착수한 상태가 아니다. 기존 6개 설계 GAP에 대한 구체적 대응 후보 및 한계를 작성했으며, 전체 G1~G7은 간소화된 누락/정합성 점검만 수행했다. 실제 public PSM ABI와 규범 해석 등 조건은 아래 명시한다. 최종 승인 설계 또는 표준 적합성 인증으로 표현하지 않는다.

## 1. 동일 기준선
- 저장소 ryudegel/dds-xtypes; 브랜치 xtypes-redesign-wip-annotation-type. 본 README를 포함한 **정확한 Git 커밋 ZIP**을 모든 독립 리뷰어에게 동일하게 전달할 것.
- 계약 기준 `50ec0378906a75bc53b4d3284e39fed93d0cc083`; 도식 생성/65건 추적 반영 `07d4260557d4b6b2755cc2966c429d1a692f1e98`.
- Product baseline `8ba382ce139f1b791b26e330bd7e0680174f4572` [ZIP](https://github.com/ryudegel/dds-xtypes/archive/8ba382ce139f1b791b26e330bd7e0680174f4572.zip); pinned dds-cdr `f9363e7a68124da5746da2ca1a2cc6383116c353` [ZIP](https://github.com/ryudegel/dds-cdr/archive/f9363e7a68124da5746da2ca1a2cc6383116c353.zip). R2 ZIP에는 기존 제품 코드 포함; 기존 제품/빌드/시험 비교 215 paths, 0 differences. Core 별도 ZIP 필수.
- 1.3 formal/2020-02-04 정식 기준. 1.4 Beta1은 확장성 검토만, 기존 1.3 동작 변경 금지.

## 2. 읽기 순서
1. [설계 원본](../CONTRACTS.md) / [계약 헤더](../contracts/) / [설계 설명](../TARGET_DESIGN.ko.md). DCR-001~019의 최신 결정이 이전 문구에 우선하며 원본 과거 기록 보존. 
2. [기존 14개 모듈과 R2 41개 모듈 대응](../R2_EXISTING_IMPLEMENTATION_MAP.ko.md), [파일 역할/전환](../README.md), [325개 class migration](../audit/CLASS_MIGRATION.tsv), [104개 source migration](../audit/SOURCE_MIGRATION.tsv), [물리 target](../audit/PHYSICAL_TARGETS.tsv), [물리 source allowlist](../audit/PHYSICAL_SOURCE_ALLOWLIST.tsv).
3. [전체 도식 HTML](index.html) — 압축 해제 후 로컬 브라우저에서 열기. [모듈 DAG](modules.svg), [전체 클래스](classes_overview.svg), [클래스 관계 DOT](class_relationships.dot), [상세 클래스 인덱스](class_contract_index.json), [모듈별 41개 SVG](modules/), [명시 관계 4개](relations/README.md), [시퀀스 8개/상태 4개](flows/README.md), [생성 manifest](diagram_manifest.json). 총 59 SVG. 기존 review_candidate 및 diagrams는 역사적 스냅샷.
4. [G1~G7 간소화 점검](GATE_STATUS.ko.md), [41/41 header agreement](HEADER_AGREEMENT.json), [기존 리뷰 65건 원문 대조](../audit/REVIEW_TRACE.tsv), [원본 자료 확인](../audit/R1_ORIGINAL_INPUTS.ko.md).
5. [Traditional 182 declarations](../audit/TRADITIONAL_PUBLIC_SURFACE.ko.md), [Traditional native routing/51 flagged decisions](../audit/TRADITIONAL_SIGNATURES.tsv), [Modern 73 documented entries + source-only](../audit/MODERN_SIGNATURES.ko.md), [표준 결정 S01~S16](../audit/STANDARD_DECISION_CANDIDATES.tsv), [Core API mapping](../audit/CORE_OPCODE_MAPPING.tsv), [Beta issue delta](../audit/XTYPES_1_4_DELTA.tsv).

## 3. 별도 전달할 규범 및 이전 리뷰 자료
- XTypes 1.3 formal-20-02-04.pdf (필수), machine-readable Annex B IDL https://www.omg.org/spec/DDS-XTypes/20190301/dds-xtypes_typeobject.idl 및 해당 표준 페이지의 규범 파일.
- Modern PSM ptc-12-10-03.tar.gz + ptc-12-10-04.tar.gz (필수).
- 1.4 Beta1 ptc-26-02-06.pdf + changebar ptc-26-02-01.pdf (향후 확장성 검토 참고).
- DDS formal-15-04-10.pdf, RTPS formal-22-04-01.pdf, IDL formal-22-06-02.pdf (관련 표준 참고).
- R1 A XTypes_Design_R1_Review.md, B DDS_XTypes_Design_R1_Independent_Review_8ba382c.ko.md.txt, C DDS XTypes 목표 상세 설계 R1 독립 아키텍처 설계 검토 보고서.md (기존 지적사항 대조 필수). 원본 3개 본문 확인 완료, Git에 원본 복제하지 않음. [원본 확인](../audit/R1_ORIGINAL_INPUTS.ko.md), [표준 입력 hash](../audit/REFERENCE_INPUTS_2026-12-12.ko.md).
- 실제 SMART DDS Core의 DDS public reference/valuetype/allocator/exception/TypeSupport header는 현재 미확보. 공개 ABI exact freeze의 조건. 독립 아키텍처 리뷰는 이 제한을 반영하여 수행하되 해당 binding 구현 승인 여부는 조건부로 판단.

## 4. 독립 리뷰 요청
1. 41개 논리 모듈과 책임, SOLID, 단일 TypeArena, 기존 코드 재사용, dds-cdr 단일 byte engine, static runtime 격리 및 PSM 독립성이 적절한가? 불필요한 분리·중복 권위·누락 경계 지적.
2. 클래스/함수/필드, explicit provider, type identity/evidence, DAT root/loan/staging, recursive wire execution, maximum key proof의 계약이 구현하기 충분한가? 반례 기반 검토.
3. OMG XTypes 1.3 및 DDS/RTPS/IDL/2012 PSM 적합성; S01–S13의 모호한 표준 선택, S14–S16 1.4 Beta 별도 검토. 원본/정정 후보/제품 확장을 구분할 것.
4. 기존 65건 각각의 원문과 현행 대응을 평가. 59 REVIEW +6 REVIEW_WITH_LIMITATION 모두 독립 판정 필요. 클래스 325/파일 104 이관에서 기능 누락 또는 불필요한 재개발 확인. 도식은 full-path/qualified inventory와 선언 text references/명시 계약 관계이며 실제 AST 소유권 전수 증명 아님.
5. G1~G7 설계 충분성 판단. 구현 단계에 수행할 C++17 Windows/Linux build/link/install, ABI, golden, vendor, fault/resource/performance tests는 별도 표로 제시; 아직 실행되지 않은 시험을 PASS 또는 FAIL로 임의 판정 금지.

## 5. 리뷰 결과 형식
- 각 finding: ID, P0/P1/P2/P3, 기준 commit, 정확한 path/section/declaration, 표준 조항 또는 설계 근거, 반례, 영향 모듈, 수정 제안, D1 blocker 여부, 기존 R1 finding 연관성.
- G1~G7별 DESIGN_SUFFICIENT / CONDITIONAL / INSUFFICIENT 및 근거.
- 전체 판단: GO / CONDITIONAL GO / NO-GO for implementation after owner approval. 실제 Core ABI 등 조건을 명시. 리뷰 결과는 Markdown(.md)로 작성. 독립 리뷰 결과 반영 및 사용자 D1 Go 전 제품 수정·컴파일 금지.

## 필수 추가 검토 — 구조 단순화와 유지보수성 (DCR-020)

**[DCR-020 모듈 단순화 및 타 벤더 비교](../DCR_020_SIMPLIFICATION_REVIEW.ko.md)를 반드시 읽고 검토하십시오.** 41개 논리 모듈/물리 타깃 후보가 XTypes 규모에 비해 과도한지, Fast DDS와 Cyclone DDS의 실제 고정 커밋 소스 구조를 비교하여 평가합니다. 12개 상위 관리 그룹 + 외부 dds-cdr 후보를 포함하되 숫자를 강제하지 않습니다. 별도 관리/빌드 타깃이 꼭 필요한 경계와 내부 클래스/함수로 충분한 경계를 구분하고, 권고 모듈·의존 DAG·기존 클래스 재사용/신규/삭제 후보·빌드 경계·유지보수 및 성능 영향과 D1 blocker 여부를 결과에 추가하십시오. 기존 기능, static/dual PSM/TW/host 격리, 단일 TypeArena, dds-cdr 재사용을 보존해야 합니다. 단순화를 별도 필수 평가 항목으로 다루고 G1/G2/G4/G7 및 최종 권고에 반영하십시오.
