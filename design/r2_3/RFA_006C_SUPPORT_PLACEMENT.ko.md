# RFA-006c — DynamicTypeSupport 구현 배치 (2026-12-16)

부모 `871b9d84ccdc33868751460b0d038005900a0c5f`; DCR-428 PENDING. PARTIAL / SOURCE_IMPLEMENTED_TESTS_NOT_RUN.

## 1. 실제 이관

- 006b의 단일 DynamicTypeSupport final : TypeSupport, private immutable State, 이전 DynamicExecutionTypeSupport alias, named/bare authority를 유지.
- 기존 HPP 56개 비템플릿 함수 정의(생성/등록/codec/framing/diagnostic/common execution/KeyHash/conversion/private helper/생성자)를 새 DynamicTypeSupport.cpp로 이관. 각 body는 원문 byte 그대로 추출하며 static/explicit/override는 선언 쪽에만 남기고 qualified name 부여. 별도 원장 RFA_006C_MOVES.tsv. private State 정의도 CPP로 이동; HPP는 forward 선언 및 shared_ptr<const State>. 기본 생성자, 작은 operator bool, 2개 text template, alias 유지.
- HPP 39225 → 13295 UTF-8 bytes; CPP 34767 bytes. 구현 본문 은닉을 달성하되 기존 DynamicCodec/CanonicalKeyProjection/BindingDataReference 및 기타 전이 include는 현재 소비자 소스 호환을 위해 유지. 전체 include closure 최소화는 OPEN. 실제 build time/CPU/메모리 개선 실측 없음.
- 006b에서 발생한 bare State allocation 및 budget debit 변경은 이번 이관으로 제거/완화하지 않음. named 생성과 root sharing, immutable identity, independent RX/TX, 실패 원자성 본문 유지. 공개 ABI 변경 여부 및 외부 caller는 미검증.

## 2. 소유 및 링크
- 기존 adapters/dds_cdr/CMakeLists.txt의 xtypes_wire_core에 DynamicTypeSupport.cpp 한 번 등록. 기존 private model include, single product dds::xtypes와 Core object 및 DAT object 배치 유지. 별도 archive 없음.
- standalone split 구성은 dynamic primitive consumer의 link 목록을 wire archive → DAT runtime 순서로 조정. complete_xcdr2_test가 등록용 support를 직접 호출하므로 DYN target 의존 명시. 전체 CMake transitive link line/컴파일러별 linker 결과 미실행; 기존 split 모드 설치 complete preview 범위 및 static/wire staged allowlist는 변경하지 않음.
- installed_product_consumer에 설치 경로 전용 DynamicTypeSupport/compat alias, 공통 vtable, named create, serialize/deserialize, graph maximum, bare 권한 거부 fixture 추가. 기존 PSM/Native/Registry/isolated static fixture 유지. 제품 153(142 HPP + 11 CPP), 성능 판단 수치 아님.

## 3. 잔여
실제 configure/build/compile/link/test/install/CI/benchmark 실행 금지 [skip ci], 독립 리뷰 및 WP13/WP14/G1~G7 OPEN. SUP_DYNAMIC full contract, SUP_COMMON, IR/SIZE/KEY/GEN, AST/외부 caller 및 ABI/interop는 OPEN. 다음 006d SUP_CONVERT. 사용자 006b/006c 명시 요청 범위 종료; canonical/main/DynamicType/pinned Core 불변; 사용량 직접 조회 불가.
