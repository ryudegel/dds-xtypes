# RFA-005h — IR/SIZE/DYN/KEY/GEN 교차 책임 감사 (2026-12-16)

부모 `8f88f65b08473231b1cb629b7c0d2701323e1ade`, DCR-425 PENDING. RFA-005h (교차 책임 소스 감사 + 부분 이행): X03~X05/X07/X11/X13을 승인 IR/WIRE_SCHEMA/DYN/SIZE/GEN 및 현재 NativeSchema/SerializationIR/WirePlan/GraphMaximum/KEY/GEN/SUP source와 대조. 검증된 NativeSchema의 FINAL struct(필수, nonexternal, Discard) schema-only plan compile을 추가하고 native/schema member reserve/alias child/required list 처리 공통화. schema-only plan의 LayoutAddress는 0, execution admission 및 직접 graph size/write/read 입구 거부. 선언 array extent 조회 일치, 비-bound kind는 Unknown. XCDR1/2 inherited gap 및 8-byte semantic/native proof, binding 거부/예산 실패/array fixture(미실행). 제품 152 유지, 신규 엔진 없음. 전체 IR DAT 비의존/aggregate/실제 native binding/KEY/SIZE/GEN 및 SUP_DYNAMIC 책임 이관은 OPEN. 005a~h 요청 배치 소스 감사 범위는 종료, 계약 완료/독립 승인 아님. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci], WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 사용량 직접 조회 불가 1배치 종료. 다음: RFA-005 잔여 source boundary 및 WP11 SUP_DYNAMIC (RFA-006 후보), 이후 WP02/03/08/09/05/10 교차 책임 감사.

## 1. 승인 계약과 현재 구현의 차이

| ID | 승인 계약 및 확인 원문 | 실제 소유자 / 잔여 사항 |
|---|---|---|
| X03a | IR.hpp, SerializationIR.hpp, cmake/XTypesModules.cmake | 동일 alias/opcode lowering 존재. IR이 ValueLayout을 include하고 variant에 보유, DAT 모듈 소유. SampleProjection, full IRNode 및 schema-only semantic ownership 미완. WP07/06. |
| X03b | WIRE_SCHEMA.hpp, WireSchema.hpp, NativeSchema.cpp, TypeDiscoveryXcdr2.hpp | 원본 순번, discriminator action/policy 보존. base edge, typed label, known mask, default knowledge 및 remote declaration order의 전체 계약 미완. NativeSchema::from_type은 ValueLayout::compile을 거친다. WP06/05. |
| X05a | DYN.hpp, DynamicCodec.hpp/.cpp | Native/Schema compile state/trait 및 member reserve/append 공유. schema-only FINAL 필수 struct는 이번 추가; remote, union, appendable/mutable 및 optional schema compile 미완. 기존 WirePlan::Member에 LayoutAddress, native compile에서 직접 생성. 실제 BindingContextNode 및 conversion RX, direct buffer 계약 미완. WP07. |
| X05b | SIZE.hpp, GraphMaximum, StaticTypeSupport::maximum_serialized_size | Core calculator 재사용, declared bound/실행 cap 구분. proof는 제한 shape에서만 exact/unbounded. immutable SizeProof, cap 독립 전체 admission, static 공통 proof, threshold witness 미완. WP07. |
| X04 | IR.hpp, CanonicalKeyProjection.hpp, FixedScalarKeyLayout.hpp, StaticFinalStructCodec.hpp, KeyHash.hpp | graph TX/RX IR 재사용, hash threshold/finish 공통. dynamic/static의 key selection 및 maximum 경로는 별도. canonical schema-only KeyProjection과 binding/proof 공통화 미완. WP07. |
| X05c | GEN.hpp, PrimitiveCodecGenerator.hpp | host TypeRef/IR 입력 및 공통 template 출력, runtime DAT/model 미노출. 전체 ModelDocument/mapping/metadata generation 및 IR/SIZE 공통 plan 미완. GEN host 전용. |
| X07 | DynamicTypeSupport.hpp, DynamicExecutionTypeSupport.hpp | composition과 TypeSupport vtable facade 두 class, 동일 NativeData/plan 사용. owner/registry/PSM caller 추적 후 SUP_DYNAMIC 단일 실행 정체성 이관 후보. WP11. |
| X11 | TypeDiscoveryXcdr2.hpp, NativeSchema.cpp, WireSchema.hpp | 원격 evidence/native projection/endpoint match의 권한은 서로 다름. registration 및 remote identity와 support cache의 중복 여부 추가 감사 필요. WP05/10/11. |
| X13 | adapters/dds_cdr/CMakeLists.txt, installed_product_consumer/CMakeLists.txt | DynamicCodec.cpp의 기존 wire archive 소유 및 static staged header 격리; 실제 configure/link/install/ABI 미검증. WP12. |

## 2. 이번 소스 변경 및 보존 조건

- reserve_members/append_member의 단일 구현으로 native/schema member vector 준비, alias child 해소 및 mutable required ID 추가. native path는 기존 slot 수 budget, non_serialized 제외, flag admission, LayoutAddress 및 publish policy 유지.
- NativeSchema의 validated native graph evidence + FINAL + known source_declaration_index + required + nonexternal + Discard에서만 schema-only 구조체 compile. base-first 직렬화 멤버 순서 그대로 사용. LayoutAddress는 0으로 남겨 저장소 권한을 만들지 않는다. 원격 TypeObject 순서를 추측하지 않는다.
- WirePlan::admit_execution 및 graph direct entry에서 schema-only 실행 거부. Encoder/Decoder의 동일 layout identity gate 유지. 이는 승인 DYN compile/bind 전체 구현이 아니다. declared_bound는 array의 flattened extent, sequence/map/text의 선언 bound만 반환한다.
- 기존 test 파일에 XCDR1/2 inherited gap/semantic proof 및 TX/RX 거부, budget 실패 prior plan, schema array extent fixture 추가. 시험 미실행. 기존 제품 파일의 물리적 삭제 없음.
- 4개 전용 array/sequence alias는 기존 설치 및 이전 생성물 호환 근거로 유지. static fast path와 graph path의 성능 및 byte 동치 검증 전 강제 통합 금지.

## 3. 후속 순서 및 검증 경계

RFA-005a~h는 요청된 소스 부분 이행/교차 감사 범위 종료이며 IR/SIZE/DYN/KEY/GEN 승인 계약 완료가 아니다. 남은 IR의 DAT 의존 및 full semantic lowering, aggregate/actual binding, KEY/GEN은 WP07 source backlog로 명시적으로 남긴다. RFA-006 번호는 WP11 SUP_DYNAMIC의 caller/owner 감사 후보이며 확정 계약 변경이 아니다. 이후 RFA-010 전체 설계 감사, RFA-011 독립 리뷰, RFA-012 잔여 개발 기존 순서를 유지한다. AST/전체 외부 호출자/실제 빌드·링크·시험·interop·성능 검증 및 독립 승인 미수행. 제품 수 152는 수치 목표가 아니다.
