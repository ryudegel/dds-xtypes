# RFA-005g — DYN/SIZE implementation placement and duplicate compile cleanup

부모 `2775f04f4e3363724f4246e637e5260f67d7a494`, DCR-423 PENDING. RFA-005g (PARTIAL): WirePlan native/schema의 중복 state allocation/budget/publish 통합, 기존 native/schema fill 및 GraphMaximum 5 비템플릿 정의를 DynamicCodec.cpp로 이관. 기존 xtypes_wire_core 단일 archive source owner, private model include만 추가; static/wire leaf staging/설치 allowlist 유지. 설치 소비자 DYN/SIZE link fixture 추가(미실행). DynamicCodec.hpp 115179→93657 UTF-8 bytes, CPP 21069 bytes. 4개 Boolean/Int32 XCDR2 alias header는 실제 product 및 staged/installed allowlist에 포함되고 이전 GEN 생성물에 의존할 수 있어 유지(신규 GEN은 공용 template 사용). 제품 152(142 HPP+10 CPP), 파일 수 강제 목표 없음. 전체 schema/native binding, schema-only aggregate/KEY/GEN, DYN remaining HPP 및 독립 검증 OPEN. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용자 005g까지 명시 지시, 사용량 직접 조회 불가. 다음 005h 교차 감사 및 남은 source 계약 이행.

## 이관 범위

- WirePlan::compile(IR): 기존 양쪽 snapshot의 state 크기/예산/할당/publish 공통화. native/schema fill은 서로 다른 원본 authority 때문에 별도 함수로 유지. 기존 native slot/flag/bound 처리 및 schema-only admission 유지. invalid/failed output은 발행하지 않는다.
- GraphMaximum: prove (16 lines), recursive_growth (21 lines), union_members (36 lines), map (37 lines), node (97 lines). 기존 본문은 indentation/qualified name 외 변경하지 않음. constructor/v1 및 compile_collection template는 HPP 유지.
- adapters/dds_cdr/CMakeLists.txt에서 기존 xtypes_wire_core가 단일 CPP owner. pinned Core object target에는 수정 없음. static consumer header allowlist 변경 없음. 단일 product archive 및 standalone CDR archive에서 같은 구현을 컴파일한다. 신규 object의 실제 link/ABI 영향은 검증 전이다. installed_product_consumer에 semantic plan 및 exact proof symbol fixture 추가.

## 파일 삭제 판정

BooleanArrayXcdr2.hpp / BooleanSequenceXcdr2.hpp / Int32ArrayXcdr2.hpp / Int32SequenceXcdr2.hpp는 단순 alias이고 신규 GEN에서 직접 사용하지 않는다. 그러나 adapters/dds_cdr/CMakeLists.txt의 product 및 static staging 목록과 installed_product_consumer의 allowlist에 포함되며, 이전 생성물의 include 계약이다. 외부 caller 및 호환 정책이 확정되기 전 물리 삭제 금지. RFA-005c~g는 각 source 부분 이행 배치이며 전체 완료가 아니다.

## 005g2 — 소스 재감사 보정

부모 `c2e91fe5af2b4238c4e6f79b9fcb27cf4e17e29a`, DCR-424 PENDING. RFA-005g2 (PARTIAL, source 재감사 보정): 005b의 trailing optional 필드 명시 default initializer로 aggregate initializer의 strict warning 위험 감소, PrimitiveWirePlan의 schema-only validity를 명시해 기존 native moved-from empty 의미 복원, schema-only graph shape validation만으로 recursive Unbounded를 발행하지 않도록 native evidence gate 유지. moved-from 및 arbitrary recursive schema Unknown fixture 보강(미실행). 005g의 실제 wire archive owner 및 HPP/CPP 배치 불변, 제품 152. 005c~g source 부분 반영 종료, 전체 schema-only aggregate/native binding/KEY/GEN 계약 미완, 다음 005h 교차 감사 및 잔여 source 이행. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용자 005g까지 명시 지시, 사용량 직접 조회 불가.
