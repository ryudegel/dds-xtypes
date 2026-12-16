# RFA-008o21~o22 보완 — ordinary Complete multiple roots (PARTIAL)

기준 부모 `1fdda8907897c01a295f19f3ec896f636101c356`. DCR-520 PENDING. 기존 008은 WP08/09 구조 개선이며 이후 전체 FSR/선행 TYPEID 범위까지 승인 확대됐다. 이번에는 그 범위의 실제 기능 누락을 수정한다. 종료 기준을 축소하지 않는다.

- 기존 CompleteXcdr2Wire::verify_ordinary를 각 distinct root에 대해 동일 visit-state와 공통 budget으로 실행한다. root 중복/누락, 미도달 extra record, 불일치 edge/bytes/hash는 기존 또는 추가 검사로 거부한다. 순서 보존, decoded DTO는 기존 wire decode 결과를 소유한다. Minimal/SCC/mixed 및 미확정 profile은 기존 Unsupported 유지.
- VerifiedTypeEvidence::contains_root는 선언된 root만 인정. ordinary_closure는 단일 root 빠른 경로를 보존하고 multi-root에서 verified record index edge를 재사용해 root별 reachable record/edge만 반환한다. 원래 record index와 edge 정렬 유지. 작업량·임시 visited/pending 및 결과 extent 사전 차감, 실패 시 출력 보존. 실제 allocator peak/정확한 STL 내부 비용을 보장하지 않는다.
- 기존 import_complete는 다중 root 증거에서 선택된 closure만 borrowed dependency index에 입장시킨다. 단일 root 경로 유지. 새 TypeArena/decoder/registry/제품 파일/모듈/include 없음. 기존 importer의 source witness 및 semantic rejection 정책 유지. 다중 root의 unrelated DTO는 native 모델에 포함하지 않는다.
- 기존 complete_xcdr2_test에 root가 다른 root의 dependency인 경우, root 순서 변경, 중복 root 거부, root별 closure 및 native import, budget 실패 output 보존 추가. fixture 미실행, 신규 실제 지원 또는 테스트 통과의 증거는 소스에 한정.
- 008 PARTIAL, 009b HOLD. Minimal/SCC/mixed 및 다른 profile의 TYPEID 증거, strict parser peak, full Traditional/Modern API, 전체 함수/외부 caller audit 여전히 OPEN. WP13/14 G1~G7 OPEN, independent review PENDING. 기존 실행 금지 유지 [skip ci]. canonical/main/DynamicType/pinned Core/009a 유지.
