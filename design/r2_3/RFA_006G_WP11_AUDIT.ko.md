# RFA-006g — WP11 TypeSupport 교차 책임 감사 (2026-12-16)

부모 `ec1cd4dc4601adf85f3676f2d486c050fe0f2302`, DCR-432 PENDING. PARTIAL / SOURCE_IMPLEMENTED_TESTS_NOT_RUN.

## 범위
승인 SUP_COMMON/SUP_DYNAMIC/SUP_STATIC/SUP_CONVERT/REGISTRY/DDS_COMPOSE 계약과 현 주요 TypeSupport/DynamicTypeSupport/StaticTypeSupport, registry/PSM 연결 및 006a~f 변경 기록, 005h backlog, CMake source ownership와 WP11 verification group을 대조. 상세 11개 항목은 RFA_006G_WP11_AUDIT.tsv. 이전 단계의 검토 근거를 재사용하며 전체 product/external caller의 새 전수 lexical/AST 검토는 하지 않았다.

## 실제 수정
- 기존 공통 TypeSupport::serialize_into 및 DynamicTypeSupport::serialize_into(NativeData)의 sizing/encode/budget/final copy 중복을 DAT 비의존 protected template serialize_into_checked로 통합. 동기 호출에서 기존 sample pin 및 bare/common profile 선택은 각각의 callable로 유지한다. output span과 written/budget/sample 객체가 겹치면 쓰기 전에 InvalidArgument; 이 경우 written도 변경하지 않는다. 정상적인 독립 span의 다른 실패는 written=0 및 기존 span 불변. 유효하고 독립적인 writable storage, stable sample과 관리 객체는 caller 전제이며 모든 내부 backing storage alias를 검사한다는 주장이 아니다.
- SUP_COMMON의 protected default/copy/move 및 대입 연산 반영. 구체 handle은 이전처럼 copy/move 가능. public base 대입을 허용하지 않는다.
- 기존 80KB Int32 sequence 양 endian fixture에 직접 경로의 short span/denied budget/overlap(written, budget, native sample) 및 common overlap(written, borrow), 성공 byte equality 추가. 기존 common 시험 유지. 실제 실행 없음.
- 신규 product 파일/라이브러리 없음. 기존 static leaf header 목록 및 CPP ownership 변경 없음. 제품 153(142 HPP/11 CPP).

## 미완료 및 후속
006a~g의 요청된 구조 정리/주요 source 감사 범위 종료이지 WP11 승인 계약의 전체 구현이나 독립 승인, 표준 적합성 인증이 아니다. 다중 RX, reader bind, 공통 max/profile/key/PrintOptions, StaticPublishTraits 전면 적용, typed correspondence, REGISTRY injected TypeLookupStore/closure pin/EndpointSupportLease/batch/retained limits, DDS_COMPOSE/public PSM ABI/actual DDS entity integration 및 005h IR/SIZE/KEY/GEN backlog 유지. 006b bare State allocation/debit, 006e 등록마다 frozen handle allocation/debit, 전이 include 및 전체 caller/AST/ABI/성능 미검증. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]; WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변.

다음 RFA-007은 restart 우선순위에 맞춘 WP02/03 TypeModel/TypeBuilder 책임/호출자 감사 후보이며 확정 canonical 변경 아님. WP08/09, WP05/10 검토 이후 기존 RFA-010 전체 감사, 011 독립 리뷰 자료, 012 잔여 기능 개발 순서 유지. 사용량 직접 조회 불가, 이번 배치 종료.
