# RFA-007h3 — Collection Identity form 및 native 계약

부모 `4532c7d54a1558784f47e307091c1ca67afe1415`, DCR-448 PENDING. 승인 canonical MDL/VIEW/BLD_CORE 및 DCR-018, R2.1 NAMED_COLLECTION_MODEL 원문 대조. 제품 152개 유지. source-only 배치.

## 소유권/의미

| Native 상태 | 기존 sparse map 표현 | transient VIEW |
|---|---|---|
| InferFromSemantics | record 없음 | nullopt (plain eligibility 증거 아님) |
| RequireTypeObject, named | nonempty name | entry + name |
| RequireTypeObject, anonymous | engaged empty retained name | entry, name 없음 |

하나의 arena-bound sidecar만 보유. 기존 named-only 생성자는 빈 이름을 계속 거부하고 name()/visit() 호환 유지. RetainedFormsTag 생성자와 record()/visit_records()는 명시 anonymous form을 구별한다. 이름과 form의 모순은 거부한다. 실제 AliasSpec, shape/bounds/flags/annotations 소유권 불변. 기존 valid_complete_name(UTF-8/no NUL/256 bytes) 정책 유지, 별도 IDL FQN grammar나 표준 전체 적합성은 주장하지 않음.

MDL validate_collection_identities는 duplicate/wrong-kind/out-of-range/invalid requirement/name 조합 검사. VIEW collection_identity는 owned transient entry 반환, 실패 시 out 보존. BLD_CORE set_collection_identity는 기존 put_override 및 tombstone/retained quota를 사용, legacy set_collection_name(nullopt)은 record clear. Copy/remap는 visit_records를 사용하여 anonymous form을 잃지 않고 기존 reachable mapping만 적용한다. Exact ResolvedTypeComparison에 record presence/name 포함; assignability/wire identity와 동일 판정 아님. replace_type은 collection metadata가 남은 draft retarget을 거부하여 stale identity 방지.

## 예산과 검증

새 Status 경로는 visit/lookup 논리 allowance 및 이름 처리·복사 bytes, draft retained string bytes, transient validation key bytes를 차감한다. 실패한 charge는 원자적, 성공 차감 미환불. std::map/set allocator overhead나 실제 CPU/RSS 상한을 의미하지 않으며 full COMMON publication/sidecar accounting은 OPEN. 기존 raw constructor/freeze cap 유지. TypeRef record view 수명은 lvalue snapshot으로 제한. 4 제품 HPP/3 시험 변경. 직접 include 변경의 manifest 허용 경계를 원문 검사했다. 회귀 fixture: named/anonymous/inferred, sequence/array/map, invalid kind/duplicate/name/requirement/foreign draft, budget failure output/draft 보존, anonymous import-remap/equality, replace_type 차단, setter/view allocation failure. 실제 실행하지 않음.

## 제한/다음

Wire CompleteObjectImport의 기존 named-only 정책과 verified evidence 보존은 변경하지 않는다. Anonymous decoded import 및 native-to-TypeObject projection의 실제 plain eligibility/form enforcement, SCC/TypeIdentifier/canonical bytes 증거는 후속 TOBJ/TYPEID 범위. 현재 native form 자체만 보존하며 원래 wire form bytes를 보장하지 않는다. A07~09 full publication Status/OperationBudget 및 transactional copy, A03 sample ownership, A12 lower CPP/packaging, A13 full caller/AST/ABI/performance/independent review OPEN. RFA-007 PARTIAL, 008 미착수. WP13/WP14/G1~G7 OPEN. configure/build/compile/link/test/install/CI/benchmark 금지 준수, [skip ci]. canonical/main/DynamicType/pinned Core 불변.
