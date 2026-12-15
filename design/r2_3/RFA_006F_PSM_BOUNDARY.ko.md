# RFA-006f — Traditional / Modern PSM 실행 경계 (2026-12-16)

부모 `317e55c63b9a53f77c7d33da27d025a8bce3a060`, DCR-431 PENDING. PARTIAL / SOURCE_IMPLEMENTED_TESTS_NOT_RUN.

## 계약 및 기존 구현 대조
승인 SUP_DYNAMIC은 native codec의 TX profile과 독립 RX 정책, 명시 bare/framed 및 공통 TypeSupport를 요구한다. SUP_COMMON은 동기 borrow 중 caller가 표본을 안정적으로 유지해야 하며 local binding identity는 wire identifier가 아니다. 기존 두 public DynamicData preview는 이미 동일 BindingDataReference/NativeData 및 typed read/write를 재사용한다. 기존 BindingInterop은 타입 snapshot 투영만 제공하고 data 실행 계층이 아니다. PsmDynamicCodec은 두 public PSM을 함께 포함하는 명시 내부 extension이며, public PSM 자체는 상대 PSM 및 Core를 포함하지 않는다. 이 경계 유지.

## 실제 반영
- DynamicTypeSupport.cpp의 named/bare bind, BindingDataReference bare serialize/deserialize에 분산되었던 root 접근을 private owning_root에 통합. std::get_if 한 곳에서 nil/lease/null shared_ptr/invalid NativeData를 차단한다. 호출자의 안정된 BindingDataReference owner를 빌리므로 추가 refcount 복사나 sample/state 할당 없음. 기존 bind의 view_type availability 확인, NativeData bind_read/begin_decode 등 실제 권한/레이아웃 검사 보존. owner가 active loan/stage 상태인지 여부를 단순 root bool로 대신하지 않는다.
- 기존 native serialize_framed 및 deserialize_framed_exact에 BindingDataReference overload 추가. 각각 기존 native 실행에 위임하며 header/size/encapsulation/decoder 로직을 복제하지 않는다. 두 PsmDynamicCodec DataCodecAccess는 canonical DynamicTypeSupport를 사용하고 explicit framed serialize/deserialize exact를 동일 경로에 연결한다. 기존 serialize/deserialize는 명시 bare 경로이며 frame 설정이 있어도 의미를 변경하지 않는다. TX/RX admission 독립. Traditional null shared_ptr InvalidArgument, Modern nil reference Precondition 및 loan Precondition 보존. public ReturnCode/exception mapping/headers 변경 없음.
- psm_dynamic_codec_test에 Traditional/Modern의 independent TX/RX frame, direct/common byte equality, 기존 bare 유지, frame 미승인 거부, malformed rollback, shared vs clone, nil/loan bind/codec 거부, 실패 후 기존 support/sample/output 보존 fixture 추가. 두 공개 PSM 및 기존 public consumers 불변. 실제 시험 미실행.
- 기존 DynamicTypeSupport.cpp에만 구현 추가. 제품 153(142 HPP/11 CPP), 새 파일/라이브러리/codec/PSM layer/TypeArena 없음. 승인 canonical, main, DynamicType, pinned Core 불변.

## 제한 및 다음 단계
전체 SUP_DYNAMIC/SUP_COMMON, profile/decode-policy 다중 RX, bind_reader, key 및 PrintOptions, 최종 DDS PSM ABI/promotion, DDS entities 및 Static 등록은 OPEN. 현재 내부 extension은 표준 public API 추가가 아니며 framed exact만 연결(transport extent prefix API 추가하지 않음). 실제 컴파일/링크/시험/설치/ABI/interop/AST/외부 caller/성능 미검증. 이전 006b bare State allocation 및 006e immutable execution handle allocation trade-off 유지. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. 사용량 직접 조회 불가, 1배치 종료. 다음 RFA-006g WP11 전체 감사.
