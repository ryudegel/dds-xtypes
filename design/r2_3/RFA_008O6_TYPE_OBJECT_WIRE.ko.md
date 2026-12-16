# RFA-008o6 — TypeObject wire compiled placement / large file disposition

부모 `8db1d36db6ebb2e73df5a82fb28a6ccf0f3f9c32`, DCR-485~486 PENDING. Minimal/Complete Wire 공개 비템플릿 정의 21+23개를 기존 wire_core 단일 source TypeObjectWire.cpp로 이동. 44개 선언/정의 본문 및 private 구간 동일 정적 대조; 기본 인자는 HPP에 유지. DTO/CDR wire leaf 내부 closure만 사용. 기존 격리 fixture를 TypeIdentifier Minimal/Complete encode/decode 왕복 executable로 변경(작성만). 163 제품(141 HPP/22 CPP) SHA/byte 전수 일치, 345 lexical project edges, 109 manifest owner, lexical cycle/module reachability/static/wire leaf violation 0, TypeObjectWire 내부 transitive closure 18개 전부 허용 leaf. 기존 대형 16개 실제 원문/책임 개별 disposition 기록; 함수 의미/외부 호출자/링크/ABI/실측 비용은 OPEN. NativeData core/access, draft edit/template, wire/native discovery/import/Minimal 의미 및 FRONT_SPI owning diagnostics/peak/depth/semantic accounting와 full injected PSM composition 잔여. canonical 42, single TypeArena/NativeData/registry, pinned dds-cdr, main/DynamicType, 009a 보존. configure/build/compile/link/install/test/CI/benchmark 미실행; 독립 리뷰 PENDING, WP13/14 G1~G7 OPEN; 008 완료 선언 금지, 009b HOLD. 상세 design/r2_3/RFA_008O6_TYPE_OBJECT_WIRE.ko.md, design/r2_3/RFA_008O6_LARGE_FILE_DISPOSITION.tsv.

## 실제 변경

- MinimalXcdr2Wire.hpp: 1049→880줄; CompleteXcdr2Wire.hpp: 981→853줄; TypeObjectWire.cpp: 481줄. 44 public non-template 함수의 본문과 signature는 동일하며 정의에서만 default argument 제거, Result 반환 타입은 class-qualified. private 부분 동일. 클래스/상태/알고리즘 및 CDR framing 변경 없음.
- 새 CPP는 기존 wire_core에 1회 등록. Native model header를 참조하지 않으며 isolated leaf closure를 정적으로 확인. 기존 TypeInformation 격리 검사를 executable로 확장; TypeIdentifier Int32 Minimal/Complete 왕복 fixture 작성, 실행하지 않음.
- 16개 >800줄 제품 원문 검토 및 책임별 disposition: design/r2_3/RFA_008O6_LARGE_FILE_DISPOSITION.tsv. 단순 줄 수 목표나 책임 강제 분리 없음. 헤더 인라인 정의를 compiled owner로 옮긴 변경의 기존 직접 include-only 소비자, 외부 ABI와 archive extraction/link order는 실제 검증 필요.

## 잔여 및 중단 기준

008 PARTIAL. 소스 배치 검토를 전체 표준 의미/실행 검증 완료로 간주하지 않는다. NativeData/TypeGraphDraft 잔여 mutation 및 template; codec/TypeObject/Discovery/Import/Minimal 의미와 성능; FRONT_SPI 정본의 owning source diagnostics, URI/line/column, peak/depth/semantic accounting 및 완전한 주입 PSM composition을 후속 source 작업으로 유지한다. 공개 PSM static API 또는 canonical contract를 무단 변경하지 않는다. 009b HOLD. 모든 금지 검증 미실행.
