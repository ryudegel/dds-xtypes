# RFA-008a — WP08/09 parser / lexical ownership (PARTIAL)

기준 6a3d38476646e941c8e573906add04300d262f3e, DCR-458. RFA-007h9의 소스 disposition 이후 착수. 승인 FRONT_SPI/FRONT_IDL/FRONT_XML 및 실행계획 116~145, 교차 책임 X08/X09/X10/X12의 parser/model/binding 경계 확인. RFA-008은 WP08/09 구조 개선이며 신규 전체 기능/검증 단계가 아니다.

## 실제 변경
- 기존 dynamic_type 소유 8개 HPP의 경로와 책임을 annotation_literals(4: Binary128Literal, AnnotationLiteral, IntegerExpression, AnnotationStringDescriptor) 및 type_parser(4: ExternalTypeSource, TypeParser, IdlLexer, IdlTypeParser) INTERFACE module로 분리. 새로운 archive, product source, 공개 ABI 없음. literal helper는 descriptor/annotation과 양쪽 grammar에서 재사용하며 parser에 DAT/PSM/CDR 의존 없음.
- 기존 dynamic_type은 compatibility dependency로 두 module을 포함. 기존 17개 module 전이 header 집합 동일, xtypes_model 기존 집합 유지, legacy dynamic_type test 선택과 label 유지, WP08 명시 module 등록. annotation_string_descriptor_test owner 이관, type_parser_boundary_test 신규 등록. XML 실제 CPP owner/설치 closure 및 legacy provider ABI 그대로 유지.
- IDL Session::document 및 XML Session::finish의 root vector logical steps/items/bytes/overflow 계산을 TypeParser.hpp charge_parser_root_storage로 통합. 기존 charge 시점/값 유지; XML legacy no-budget path 불변. TypeParser는 첫 root의 arena/metadata 공유 owner를 한 번 확보하여 동일 document provenance 검증에 재사용. malformed/empty policy 및 성공시에만 output swap 유지.
- 신규 fixture는 실제 IDL resolver load_uri, document root 순서/identity, 혼합 arena/nil root 실패 보존, root reservation exact/denied/overflow 및 기존 named selection 확인. 작성만 했으며 미실행.

## 증거 및 잔여
JS로 manifest 텍스트를 대조: 19 modules, 93 detail headers 단일 소유, 103 tests 단일 소유(기존 102 + 1), 기존 17 전이 header 집합 동일, module 순서 DAG 정상, type_parser 전이 header 집합 57. 선택된 moved headers 및 남은 dynamic_type, psm2012_bridge의 직접 include 원문 확인. 실제 CMake configure, compile, link, install, ABI 또는 전체 caller AST 검증은 아님. 제품 152(142 HPP/10 CPP) 유지.
- 다음 008b: 기존 global ExternalTypeLoading compatibility와 injected resolver/TypeParser의 책임/상태/수명, IDL/XML source/session/diagnostic/work accounting 및 parser/model publication 중복 감사. legacy provider와 injected parser를 동작 차이 없이 단순 병합하지 않는다. 이어서 WP09 독립 Traditional/Modern binding mapping 및 HPP/CPP placement, 종합 감사. 009 미착수.
- FRONT_SPI 완전 구현(진단/실패, provider 주입 전환, memory accounting), PSM provider/lifetime, 전체 표준/성능 및 007 잔여 검증 OPEN. canonical/main/DynamicType/pinned dds-cdr 불변. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]; WP13/WP14/G1~G7 OPEN; independent review PENDING.
