# RFA-008b–d — provider/source/semantic admission (PARTIAL)

기준 ffeab071109e3c3b22194e030b03cbdeb8e94016, DCR-459~460. FRONT_SPI, FRONT_IDL/XML, X08/X09/X12, API_TRAD_FULL/API_MODERN_FULL 대조.

## 소스 개선
- ExternalTypeLoading의 기존 input/path/name/count/duplicate 검증 및 loader 호출을 하나의 load로 유지하면서 provider 획득만 인자로 분리. load_uri_from/load_document_from은 명시 shared_ptr 소유 및 null 거부; 기존 global slot을 조회하거나 변경하지 않는다. Legacy provider는 여러 snapshot의 named declaration을 허용하므로 injected TypeParser의 one-document provenance와 병합하지 않는다. 기존 static PSM API는 global 호환 경로 유지.
- TypeParser.hpp parser_source_extent/allowance, resolve_parser_source 공통화. Root/IDL include/XML include의 안전한 합산 및 max_bytes 검증; resolver가 잘못 큰 결과를 반환해도 파서에 넘기지 않으며 기존 out 보존. provider 작업량은 환불하지 않는다. 직접 IDL backend에도 canonical URI 길이 cap 적용. root source의 전체 크기 검증이 UTF-8 검증보다 앞서므로 두 오류 동시 발생 시 LimitExceeded 우선. Grammar별 empty include, UTF-8, active cycle, XML loaded-cache/IDL 반복 include 및 기존 traversal 비용 정책은 유지.
- ScopeArena snapshot의 shared step debit을 기존 typed ValidationStepsExceeded로 전환. IDL/XML의 shared freeze 호출에서만 이 타입을 BudgetExceeded로 변환; 별도 독립 local cap에서 난 length_error는 LimitExceeded 유지. 현재 parser session construction의 arena cap은 호출자 초기 steps이며 freeze 시 잔여량 이하가 아니다. 모든 semantic validator의 typed status 통합을 주장하지 않는다.
- type_parser_boundary_test에 resolver oversize/combined extent/성공, output 및 debit 보존, 명시 provider와 비설정 global 경로 분리 fixture 추가. 실행하지 않음.

## 잔여
FRONT_SPI의 owning diagnostic/ParseFailure, full PSM provider composition, global migration, full session peak/work/depth metering 및 전체 grammar 표준 지원은 OPEN. 기존 IDL/XML semantic builder 소유권과 grammar를 무리하게 통합하지 않는다. 19 modules/93 detail HPP/103 test entries, 제품 152(142 HPP/10 CPP) 유지. canonical/main/DynamicType/pinned dds-cdr 불변. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]; WP13/WP14/G1~G7 OPEN; independent review PENDING. 다음 WP09 mapping/placement 및 최종 008 audit.
