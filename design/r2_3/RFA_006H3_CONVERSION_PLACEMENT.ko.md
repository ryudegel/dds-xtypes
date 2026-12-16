# RFA-006h3 — TypeSupport conversion 배치 (2026-12-16)

부모 `9f85ef2cdf11808c720d3abbdb2a88cd4411b22a`, DCR-435 PENDING. PARTIAL / SOURCE_IMPLEMENTED_TESTS_NOT_RUN. 007 HOLD.

- Scalar::check_root, Collection::check_collection 및 Structure::resolve_member/select_child/walk_edit_path/clear_and_commit/read_path_instance/select_path/resolve_declared_node/matching_profile 총 10개 non-template 정의를 기존 DynamicTypeSupport.cpp로 이관. 본문은 byte-identical, declaration/qualification만 변경. private access, layout evidence, alias, budget, stage 및 publication 계약 유지. 기존 typed template fixture 유지(미실행).
- 네 conversion header는 DynamicTypeSupport canonical 명칭 사용; 기존 alias와 같은 type. Structure는 scalar transfer template를 사용하므로 해당 include 유지. StaticTypeSupport.hpp의 DAT 비의존 및 friend forward 선언 유지. 4개 header 각각은 설치 목록에 있는 typed adapter이고 외부 caller 호환성은 미확인이라 물리 삭제/umbrella 통합 보류. 불필요한 신규 forwarding header 생성하지 않음. 
- 헤더 합계 54942→48109 bytes(-6833), DynamicTypeSupport.cpp 35815→44733 bytes. 신규 product 파일/target 없음. 152(142 HPP/10 CPP). RFA_006H3_MOVES.tsv 기록. 실제 링크 및 인라인 비용/컴파일 시간 미검증.
- 남은 generic SUP_CONVERT/typed metadata/evolution은 기능 단계에서 개발. configure/build/compile/link/test/install/CI/benchmark 없음 [skip ci]. WP13/WP14/G1~G7 및 독립 리뷰 OPEN. 다음 006h4 registry/builtin, 006h5 재감사. canonical/main/DynamicType/pinned Core 불변.
