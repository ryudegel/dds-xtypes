# RFA-006a — SUP_DYNAMIC 실행 설정 단일 소유 (2026-12-16)

부모 `c935f1f8b8817aba459c65ae6d5aeefd691311a6`; DCR-426 PENDING. 상태 PARTIAL / SOURCE_IMPLEMENTED_TESTS_NOT_RUN.

## 1. 승인 계약 및 직접 확인 범위

- design/r2/contracts/SUP_DYNAMIC.hpp: DynamicTypeSupport final : TypeSupport, immutable State가 native layout/profile/receive plans/encoder/key/default limits를 소유. SUP_COMMON.hpp는 local binding identity와 sample ownership, registry 경계를 정의.
- 현재 DynamicTypeSupport.hpp: ValueLayout, DynamicSupportOptions, encoder/decoder 및 TX/RX encoding을 기존 composition에 소유. create(layout)에서 TX/RX admission 별도 수행. PsmDynamicCodec.hpp의 Traditional/Modern bare 경로가 직접 이 타입을 사용.
- DynamicExecutionTypeSupport.hpp: State가 name, options, execution을 소유. common TypeSupport vtable, owned sample adopt/borrow, canonical key 및 registration gate를 제공. 기존 execution 안에 동일 options가 다시 존재함.
- StructureTypeSupportConversion.hpp: graph admission 10개 호출이 facade state의 복제 options.graph 참조. Scalar/Collection 변환은 같은 execution.layout 사용. Text 변환은 facade get/set 경로. BuiltinExecutionTypeSupport는 create/register_execution 사용.
- TypeSupport.hpp / TypeRegistry.hpp / BindingDataReference.hpp: binding pin과 NativeData root/lease, registry native snapshot 및 Complete evidence는 독립 책임. PSM root를 별도 표본으로 복제하거나 loan을 승격하지 않음.
- 고정 main `465a1db1800869249ad7a7a0b8fae80d394e8c0a` DynamicTypeSupport.hpp 및 TypeRegistry.hpp 원문 확인: 기존 support는 등록 시 임시 TypeRegistry 사용, static/dynamic type 및 등록 중심; 현재 승인 participant registry/실행 증거/codec 경계를 그 구조로 되돌리지 않는다. 기존 main 알고리즘 전체 감사 또는 외부 caller 검증을 주장하지 않는다.

## 2. 실제 변경 및 보존 조건

- State에서 DynamicSupportOptions 필드 제거. make_bound에서 options 인수/복제 제거. create/bind admission을 통과한 기존 DynamicTypeSupport의 options_가 유일한 설정 소유자. 같은 immutable State의 이름, binding identity 및 lifetime 유지.
- common size/maximum/serialize/deserialize가 동일 실행 옵션을 참조. 기존 framed/bare 선택, RX 비활성 처리, layout/plan identity 및 budget 호출 순서 유지. StructureTypeSupportConversion의 graph admission을 private graph_enabled()로 연결하여 변환 친구에게 전체 mutable 설정 권한을 노출하지 않는다.
- 별도 shared State/TypeSupport object는 기존 local binding identity 및 수명 증거를 보존하기 위해 유지. 두 클래스를 즉시 병합하면 PSM bare caller, default/move semantics, public/installed 경계 및 registry pin에 영향. 전체 승인 SUP_DYNAMIC 단일 실행 클래스 이관은 후속 감사 대상으로 남긴다.
- 새 엔진/새 제품 파일 없음. 152개 유지. 설정 사본 한 개 감소는 구조상의 사실, allocation/CPU/ABI 효과는 미측정. wire bytes, Core, 표준 규칙 자체 변경 없음.

## 3. 시험 및 잔여 사항

native_dynamic_codec_test.cpp 기존 최대 크기 fixture에 TX-only framed + bare RX, bare TX + framed RX, RX disabled, caller options 변경 후 독립 설정, 잘못된 framing 실패 후 표본 보존, 실제 size 일치 fixture 추가. 기존 static↔dynamic structure fixture는 동일 graph gate를 재검증하도록 유지. 시험 미실행. AST/모든 외부 caller, 컴파일/링크/설치/ABI/interop/benchmark 및 독립 리뷰 OPEN.

다음 RFA-006b: SUP_DYNAMIC 단일 클래스/CPP 배치 후보, registry 이름·증거와 execution identity 및 PSM 직접 caller 경계 검토. RFA-005 잔여 IR DAT 비의존, schema-only aggregate/native binding, KEY/SIZE/GEN 계약은 여전히 OPEN. 기존 RFA-010/011/012, WP13/WP14/G1~G7 유지. [skip ci]; configure/build/test 실행하지 않음. 사용량 직접 조회 불가로 소규모 1배치만 커밋.
