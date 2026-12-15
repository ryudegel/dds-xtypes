# RFA-005a — WP07 교차 책임 감사 및 IR lowering 첫 이행 (2026-12-15)

기준 78fada15bed188160412ff8bb8622d392eb582ef, DCR-417 PENDING. RFA-005의 소규모 1차 배치이며 전체 RFA-005/WP07 완료가 아니다.

## 실제 원문/승인 계약 비교

| 책임 | 실제 원문 관찰 | 승인 계약 및 후속 |
|---|---|---|
| IR | SerializationIR.hpp (2c42aab40df241fb881458a61748476bcf425edb)는 ValueLayout node opcode/alias 해소, resolved root 및 native layout을 보유 | design/r2/contracts/IR.hpp: WireSchema + SampleProjection, semantic node 및 provenance. 첫 이행은 full-sample graph snapshot 및 공통 alias 해소만. |
| SCHEMA | NativeSchema.cpp (98215d87c81da6d3a8ab2edeb62edefb9ebb5c52)는 layout index를 유지하면서 직렬화 멤버만 투영, unknown bound를 실행 cap으로 보충하지 않음; WireSchema.hpp는 graph와 native evidence를 구분 | WIRE_SCHEMA.hpp의 source declaration index/base/known mask/default evidence 및 별도 remote projection 보완 필요. NativeSchema::from_type도 현재 ValueLayout을 생성하므로 GEN에 직접 연결하면 정적 경계 위반. |
| DYN | DynamicCodec.hpp (1ab7fb9e3cf223c1d56a1b4b13841d943d8e6b44) WirePlan::compile(IR)에서 Arena/slot/union policy/PrimitiveWirePlan 사용; TX/RX는 DynamicTypeSupport에서 같은 native IR을 공유 | DYN.hpp의 schema-only wire compile vs native bind 분리. Native 주소와 source member index의 명시 mapping 없이 기존 plan을 무조건 바꾸면 안 됨. |
| SIZE/KEY | CanonicalKeyProjection.hpp (b58cd1c0d2e9b14053dfdb237fd03c14c5bbf859)는 native IR, native layout slot, leaf plan, CdrSizeCalculator 최대 계산; DynamicCodec의 GraphMaximum과 StaticTypeSupport.hpp의 별도 maximum 경로 | SIZE.hpp 공통 semantic maximum/threshold proof, canonical key projection과 bound execution 분리; 정확한 최대와 실행 cap 구분. |
| GEN | tools/codegen/PrimitiveCodecGenerator.hpp (47e14f02f016982a8596f551415e76f25fb5193b)는 TypeDescriptorView 및 alias 해소로 primitive array/sequence header 생성 | GEN.hpp의 host plan과 공통 IR/SIZE; 생성물은 DAT/TypeRef 비의존 유지. 기존 generator를 native layout과 연결하지 않음. |

## 실제 반영

- SerializationIR 기존 클래스 안에 full-sample WireSchema 입력 경로를 추가하고 동일 private template lowering으로 native 및 schema의 opcode/alias 해소를 공유한다. 하나의 variant immutable source를 보유하며 schema 경로에 layout이 없다. alias 해소 결과 및 예산 차감 방식 유지; State 크기 변화에 따른 byte debit 차이는 있을 수 있다. 기존 native 호출에서 추가 schema projection 없음.
- 기존 WirePlan::compile(IR)은 native layout이 없는 유효 schema-only IR을 Unsupported로 거부한다(기존 out 보존). null native state 역참조 방지. 아직 실제 실행 compile/bind를 분리한 것은 아니다.
- value_layout_test: 직접 검증한 schema의 unknown vs known-unbounded bound, collection cycle 보존, alias/root 해소, snapshot lifetime, 실패 출력 보존, native/schema opcode 대조 fixture. native_dynamic_codec_extended_test: schema-only 기존 native plan admission 거부 및 prior plan 보존 fixture.
- 별도 제품 클래스/파일/엔진, CDR, static runtime 의존 추가 없음. 현행 IR header는 아직 DAT 모듈이며 ValueLayout include도 유지한다. 승인된 전체 IRNode/SampleProjection/KeyProjection 구현이나 정적 DAT 비의존 IR header 완료를 주장하지 않는다.

## 다음 배치

RFA-005b: 실제 NativeSchema/WireSchema 및 원격 source에서 필요한 source member provenance, union discriminator policy/labels, flags/bounds의 unknown과 known을 비교한다. 기존 WirePlan의 native slot bind와 schema compile을 구분할 안전한 index mapping을 설계/이관하고, KEY/SIZE/GEN 및 모든 caller와 manifest 경계를 이후 소규모 배치로 검증한다. 기존 지원 shape/거부 규칙 및 static allowlist를 보존한다.

원문 범위 한정 감사이며 전체 함수/AST/외부 caller/표준/독립 검토 미완료. configure/build/compile/link/test/install/CI/benchmark NOT RUN [skip ci]. WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned dds-cdr 불변. 사용량 직접 조회 불가로 1배치에서 종료.
