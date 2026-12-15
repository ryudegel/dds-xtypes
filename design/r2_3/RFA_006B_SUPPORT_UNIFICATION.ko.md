# RFA-006b — 단일 DynamicTypeSupport 실행 클래스 (2026-12-16)

부모 `ad797d0fcfd07b01c7d9d663936e4b2f9954aae7`; DCR-427 PENDING. PARTIAL / SOURCE_IMPLEMENTED_TESTS_NOT_RUN.

## 책임 및 실제 이관
- 승인 SUP_DYNAMIC은 DynamicTypeSupport final : TypeSupport 및 immutable State를 요구한다. 이전 composition은 layout/options/codec/진단, facade는 name/identity/common execution/registration/key/convert를 소유. 두 구현을 동일 클래스와 State로 통합하고 TX/RX prepare body, encoder/decoder, key projection, conversion engine 및 registry evidence 검사는 유지.
- 이름 없는 기존 PSM bare create/bind는 기존 NativeData/BindingDataReference overload를 사용한다. 새 공통 TypeSupport 인터페이스가 있어도 이름 없는 state는 binding identity를 발행하지 않으며 create_data/bind_key_hash/register_execution 거부. named create/bind는 name 검증, root 공유, 동일 native snapshot, 기존 output candidate publish 유지. 이름이 같은 별개 state는 여전히 별개 identity. 복사 handle은 동일 immutable State를 pin한다.
- DynamicExecutionTypeSupport.hpp는 이전 include 경로만 유지하고 동일 클래스 alias 사용. StaticTypeSupport.hpp는 DAT 비의존 forward alias만 유지. BindingDataReference/TypeRegistry friend를 canonical class로 정리. Scalar/Collection/Structure 변환의 execution.layout 직접 접근을 layout()으로 치환; graph gate 유지. PsmDynamicCodec 및 BuiltinExecutionTypeSupport의 이전 이름 호출은 alias를 통해 동일 실행 클래스에 결속된다.
- 실제 확인 경로: 위 헤더 및 NativeData.hpp, ValueLayout.hpp, TypeSupport.hpp, TypeRegistry.hpp, PsmDynamicCodec.hpp, TextTypeSupportConversion.hpp, BuiltinExecutionTypeSupport.hpp, native_dynamic_codec_test.cpp, psm_dynamic_codec_test.cpp 및 adapter CMake. 고정 main/승인 계약은 006a 비교 기준 유지. 전체 product/external caller/AST 전수 스캔 미완 (tool call 제한), alias 호환을 유지하며 삭제하지 않음.
- named 생성의 기존 name debit과 State+support allocation 수 유지. 이전 bare value path는 별도 State allocation이 없었으나 이제 공통 shared immutable State 한 개와 1 step/1 item/sizeof(State) logical debit 추가. bare 비용 회귀 가능성 및 ABI/성능 미측정; 정확한 budget/ABI 판단은 독립 review 및 gate에서 확인. 파일 수 152 유지. 새로운 codec/registry 없음.

## 시험 및 잔여
psm_dynamic_codec_test.cpp에 alias/base 관계 static_assert, empty handle, bare common owner 거부, 동일 named copy의 borrow/serialize 및 bare cross-binding 거부 fixture 작성. 기존 Traditional/Modern PSM root 공유 및 기존 native codec test 유지. 미실행. 006c에서 State 은닉 및 비템플릿 CPP 배치를 기존 wire archive로 이관할 예정. 전체 SUP_DYNAMIC 다중 RX/KEY/SizeProof/reader bind/SUP_COMMON 승인 계약은 OPEN. 005 잔여 backlog 및 WP13/WP14/G1~G7 OPEN. configure/build/compile/link/test/install/CI/benchmark 금지, [skip ci]. 사용자 006b/006c 명시 요청, 사용량 직접 조회 불가.
