# SMART DDS XTypes R2.3 — AR-008 독립 아키텍처·소스 리뷰 최종 확정 보고서

- **검토 대상 기준:** 번들 커밋 `5842238ec38afd1847696bd2e157ae6487b4b026` / 원 저장소 HEAD `5ab3ed35b1bbde9ea4e53b6f11e2773273ea55c3` / 제품 소스 최종 변경 `0f0ae35a5fec8cbcb7d9550f28433a94e6d5a995` / 승인 설계 계약 `1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4`
- **기준 표준:** OMG DDS-XTypes 1.3 (`formal/2020-02-04`), IDL 4.2, DDS-PSM-Cxx 1.0
- **검토 성격:** 정적 설계·제품 소스 독립 아키텍처 리뷰 (컴파일·링크·CTest·ASan/UBSan/TSan·ABI·실측 성능·`dds-cdr` 외부 소스 검증 제외 — 모두 **미검증 / NOT MEASURED**)
- **최종 열람 커버리지:** 전체 제품 소스 **168 / 168개 (100.0%) 완전 열람 완료** (미열람·절단 제품 파일 0건)

---

## 1. 총괄 판정 및 검증 범위

### 1.1 분리 판정 (설계 방향 vs 제품 코드 vs AR-008 게이트)

| 판정 영역 | 최종 판정 | 핵심 근거 |
| :--- | :---: | :--- |
| **목표 아키텍처 방향 (R2.3 설계 골격)** | **CONDITIONAL GO** | 단일 불변 `TypeArena`, `OperationBudget`+`SampleStorageAllocator` 방어 모델, 단일 `dds-cdr` 공유, **Static Leaf 및 Wire Leaf 실물 격리(100% 확인)**, 이중 PSM 방향은 우수함. 단, **42계약 / 22 CMake 모듈 / 11그룹의 3중 분류 과분할**과 과잉 provenance 설계의 단순화가 필수 조건 |
| **현행 제품 코드 적합성 (`0f0ae35a`)** | **NO-GO (008 종료 불가 / 009b 진입 보류)** | ① 승인 계약(R2.3)과 실제 구현체 간 광범위한 구조 괴리, ② OMG DDS-XTypes 1.3 필수 기능 다수 미구현·거부(`TOBJ_PROJECT`, `APPENDABLE` tail-skip, `Bitset`/`@external`/`@try_construct` XCDR, 일반 `KeyHash`, IDL 4.2 `int16`~`uint64` 파싱 버그, Traditional `DynamicData`의 `Map`/`Union`/`Bitset`/`Bitmask` 미지원), ③ `NativeData` tombstone 영구 누적 누수 및 `DynamicTypeBuilder` 쿼리당 전체 `build()` 성능 결함, ④ `MinimalAssignability`와 `WireAssignability` 이중 구현·3중 `DynamicCodec` 중복·`verify_closure`와 `TypeDiscoveryXcdr2` 2중 분열, ⑤ `PsmDynamicCodec.hpp`의 이중 PSM 동시 include 위반 및 `StaticTypeSupport`/`Primitive*Codec`의 `sequence<octet>`/`boolean` 충돌 |
| **AR-008 게이트 결과** | **008 PARTIAL / 009b HOLD 유지** | **P0 5건** 및 **P1 13건**(Phase 1 즉시 수정 항목 우선 포함)의 구조 정비·결함 수정 완료 전까지 008 종료(`AR-008-EXIT`) 및 009b 전환 불가 |

### 1.2 열람 및 미검증 범위 (투명성 고지)

| 구분 | 수량 / 대상 | 상태 | 비고 |
| :--- | :--- | :---: | :--- |
| **1차 완전 열람** | 제품 소스 144개 + 설계/계약/모듈 문서 다수 | **열람 완료** | `02~06`, `08~09` 전수 및 `01`, `07`, `10` 본문 |
| **1차 보완 감사** | 제품 소스 21개 (`NativeData*`, `NativeSchema`, `TypedBlock`, `ValueLayout`, `Static*`, `*Conversion`, `PsmDynamicCodec`, `TypeDiscoveryXcdr2`, `TypeObjectWire`, `Verified*Import`, `CompleteTypeObjectBinding`) | **열람 완료** | Static Leaf / Wire Leaf 격리 실물 확인 및 신규 P1 4건·P2 4건 확정 |
| **2차 보완 감사 (최종)** | 잔여 제품 소스 3개 (`PrimitiveSequenceXcdr2.hpp`, `PrimitiveArrayXcdr2.hpp`, `FullBindingContext.cpp`) | **열람 완료** | **168/168 (100.0%) 제품 소스 본문 검증 완료**, Static Leaf 격리 100% 최종 확정 |
| **실행·동적 검증** | GCC/Clang/MSVC 빌드, CTest, ASan/UBSan/LSan/TSan, `dds-cdr` 외부 소스, 64 KiB~10 MiB+ 벤치마크, 타 벤더 실물 패킷 상호운용 | **NOT MEASURED** | Phase 3 (WP13/WP14) 실측 게이트에서 별도 검증 필수 |

---

## 2. 통합 지적사항 목록 (P0: 5건 / P1: 13건 / P2: 12건 / P3: 2건)

### 2.1 P0 — 치명적 결함 (5건)

| ID | 대상 파일 및 함수 | 표준 조항 / 근거 | 문제점 및 영향 | 개선 방안 / 대안 | 승인 필요 |
| :--- | :--- | :--- | :--- | :--- | :-: |
| **AR-P0-01** | `design/r2/contracts/{COMMON,WIRE_SCHEMA,DYN,LOOK,MATCH,REGISTRY,TOBJ_PROJECT}.hpp` vs 실제 `detail/`·`adapters/dds_cdr/` | R2.3 승인 기준 `1c9a46fb` | **승인 계약과 제품 코드의 광범위한 괴리:** `ValidatedProfile`/`DecodePolicy`/`WireNode`/`Instruction` Opcode VM/`TypeLookupStore` 조립 세션·리스/`TOBJ_PROJECT`(`project_objects`) 등이 계약에만 존재하고 제품 코드는 다른 구조(`BarePrimitiveProfile`, `WireSchemaNode`, 3중 코덱)로 구현되거나 미구현 | 계약을 코드 현실에 맞게 현실화하거나(`WireSchemaNode`·직접 그래프 코덱 채택), 미구현 필수 계약(`TOBJ_PROJECT`, `ValidatedProfile`, `Lookup` 조립)을 009b 이전 명확히 1:1 동기화 | **예** |
| **AR-P0-02** | `adapters/dds_cdr/DynamicCodec.cpp` (`WirePlan::compile_native`), `DynamicDecode.cpp` (`GraphReader::structure_body`, `union_body`), `DynamicCodec.hpp` (`PrimitiveDynamicSupport::bind_decoder`) | XTypes 1.3 §7.4.3.5.3 Rule (29)–(30), §7.2.2.7, §7.2.2.4.4.4.8, §7.2.2.4.4.5 | **동적 XCDR 직렬화/진화의 핵심 표준 기능 거부:** ① `Bitset` 전면 `Unsupported`, ② `@external` 및 `@try_construct(USE_DEFAULT/TRIM)`가 Struct/Union/Collection 전역에서 `Unsupported`, ③ `APPENDABLE` XCDR2 디코드 시 trailing 바이트를 `Malformed`로 거부해 **APPENDABLE 타입 진화 불가**, ④ `bind_decoder`가 동일 `layout.identity()`만 허용해 이종 스키마 진화 역직렬화 불가 | ① `APPENDABLE` tail-skip 및 `ConversionPlan` 기반 reader←writer 진화 디코딩 경로 통합, ② `@try_construct` 3종(`DISCARD`/`USE_DEFAULT`/`TRIM`)과 `@external` 처리 연결, ③ `Bitset` XCDR1/2 와이어 규격 구현 | 아니오 |
| **AR-P0-03** | `include/dds/xtypes/detail/TypeObjectDto.hpp`, `MinimalTypeObject.hpp`, `adapters/dds_cdr/OrdinaryTypeInformation.*` (미구현: `TOBJ_PROJECT`) | XTypes 1.3 §7.3.4, §7.6.3.2, Annex B | **Native `TypeRef` → `Complete/Minimal TypeObject`·`TypeIdentifier` 생성기 부재:** 로컬 IDL/XML/`DynamicTypeBuilder` 타입에서 네트워크 광고용 `TypeObject`/`TypeInformation`을 생성하는 `project_objects()`가 없음. 수신 디코딩만 있고 송신 프로젝션이 빠져 **타 벤더와의 동적 타입 디스커버리 상호운용 불가** | `TypeRef` → `CompleteTypeObject` / `MinimalTypeObject` + canonical SCC 계산·정렬 + `TypeInformation` 생성 파이프라인 구현 (`MinimalProjection` 및 `TypeGraph::components()` 재사용) | 아니오 |
| **AR-P0-04** | `src/IdlTypeParser.cpp` (`Session::parse_type`, `aggregate_annotations`, `member_annotations`) | IDL 4.2 §7.4.13.4.4, XTypes 1.3 §7.3.1.1, §7.3.1.2.1 | **IDL 4.2 명시 정수 타입 파싱 버그 및 필수 내장 어노테이션 누락:** `ScopeRegistry.hpp`는 `int16`~`uint64`를 키워드로 예약하나 `IdlTypeParser.cpp::parse_type()`은 `int8`/`uint8`만 매핑하고 `int16`~`uint64`를 누락해 `int32 x;` 파싱 실패. `@default`, `@min`, `@max`, `@range`, `@unit`, `@verbatim`, `@topic`, `@data_representation` 파싱 미연결 | `parse_type()`에 `int16`~`uint64` 즉시 추가(P0 버그 수정), XTypes 1.3 내장 어노테이션 8종 파서 하향 연결 | 아니오 |
| **AR-P0-05** | `src/NativeData.cpp` (`retire_record`, `reclaim_descendants`, `replace_root_record`), `src/NativeDataMutation.cpp` (`select_prepared_union_candidate`, `publish_union_local`, `resize_elements`) | C 구현 필수 (장기 실행 메모리 안정성 / RTPS 샘플 재사용) | **Tombstone 영구 누적으로 인한 메모리 누수 및 자원 고갈:** `PayloadState::children`은 append-only이며, `erase_optional_field`, `resize`(축소), `erase_map_candidate`, union 분기 전환, 심지어 전체 교체(`replace_root_record`) 시에도 삭제된 레코드가 tombstone으로 영구 잔류. 장기 실행 구독자 샘플 재사용 시 `max_storage_bytes`·`max_live_instances` 도달 후 영구 실패 | ① `replace_root_record` / `begin_decode` 전체 교체 시 `children`을 0에서 재구축(tombstone 승계 금지), ② generation-tagged freelist 도입으로 ID 오용 방지와 메모리 재사용 동시 달성 | 아니오 |

### 2.2 P1 — 중대 결함 (13건)

| ID | 대상 파일 및 함수 | 표준 조항 / 원칙 | 문제점 및 영향 | 개선 방안 / 대안 | 승인 필요 |
| :--- | :--- | :--- | :--- | :--- | :-: |
| **AR-P1-01** | `include/dds/xtypes/detail/MinimalTypeObject.hpp` (`MinimalAssignability`) vs `WireAssignability.hpp` (`WireAssignability`) | XTypes 1.3 §7.2.4 (Tables 14–19), 단일 권위 원칙 | **Assignability 엔진 2중 중복 구현:** ~450줄과 ~550줄의 호환성 규칙 엔진이 두 파일에 중복 구현되어 규칙 불일치 위험 및 감사 비용 2배 | `MinimalTypeObject` → `WireSchema` 어댑터를 두고 **`WireAssignability` 단일 엔진으로 통합**, `MinimalAssignability` 삭제 | **예** |
| **AR-P1-02** | `adapters/dds_cdr/DynamicCodec.hpp/.cpp`, `DynamicDecode.cpp` (`PrimitiveWirePlan`, `FinalAggregatePlan`, `WirePlan`) | 단일 직렬화 IR/플랜 원칙 | **동적 코덱 3중 구현 중복:** 동일 `DynamicEncoder`/`DynamicDecoder` 내부에 3개의 독립 직렬화 경로가 `options.graph` 플래그로 병존 | 단일 `WirePlan`으로 통합하고 노드 속성 기반 핫패스 분기로 단순화 | **예** |
| **AR-P1-03** | `include/dds/xtypes/detail/NativeData.hpp`, `src/NativeData.cpp`, `src/NativeDataAccess.cpp` (`begin_stage`), `src/NativeDataMutation.cpp` (`select_union_instance`), `StructureTypeSupportConversion.hpp` | 실시간 미들웨어 성능·메모리 요구사항 | **StagedWrite 진입 시 전체 샘플 복제:** 직접 API(`write_union_instance`, `resize_instance`)는 로컬 갱신을 적용했으나, 모든 `StagedWrite` 편집 경로(`begin_write`, `StructureTypeSupportConversion::to_dynamic*`, `clear_dynamic_*`, `compound→compound` union 전환)는 여전히 `prepare_payload_candidate`로 **전체 `PayloadState` 트리를 깊은 복사** | `StagedWrite`를 affected-container journal(영향 컨테이너 단위 Copy-on-Write)로 전환하고 프리리스트 도입 후 `compound→compound` 전환도 로컬화 | 아니오 |
| **AR-P1-04** | `src/BindingModel.cpp` (`DynamicTypeMember::current`, `DynamicTypeBuilder::get_all_members*`), `TypeGraphDraft.hpp` (`State candidate = state_;`) | 성능·유지보수성 | **Builder 읽기마다 전체 Arena Freeze 및 편집당 $O(N^2)$ 상태 복사:** `DynamicTypeMember::current()` 호출마다 `core_->build()`를 실행해 전체 `TypeArena`를 신규 동결; `TypeGraphDraft` 편집 메서드들이 매번 14개 컨테이너가 든 `State` 전체를 복사 | ① `DynamicTypeMember`가 `TypeGraphDraft`의 `DraftMemberHandle`을 직접 조회하도록 변경, ② `TypeGraphDraft` 트랜잭션을 undo log / slot 단위 롤백으로 교체 | 아니오 |
| **AR-P1-05** | `cmake/XTypesModules.cmake` (`foundation`, `dynamic_type`, `psm2012_bridge`, `type_discovery`), `src/NativeSchema.cpp`, `src/ValueLayout.cpp`, `src/FullBindingContext.cpp` | 계층 격리·최소 전이 의존 원칙 | **모듈 경계 오염 3건 (100% 원문 확정):** ① `foundation`에 58 KB `WireSchema`+`WireAssignability` 혼재, ② `FullBindingContext::create()`가 비-널 `TypeParser`를 강제하는데 `dynamic_type`에 묶여 type-only/data-only 소비자에게 14~15개 전이 의존 발생, ③ `NativeSchema.cpp`와 `ValueLayout.cpp`는 `NativeData`를 전혀 쓰지 않는데 `dynamic_data`에 배치되어 `type_discovery`가 DAT 전체에 의존 | ① `WireSchema`·`WireAssignability`·`NativeSchema`를 `compatibility`로, `ValueLayout`을 하위 공용 계층으로 이동, ② `FullBindingContext`를 `binding_full`로 분리해 type-only 경계 복원 | **예** |
| **AR-P1-06** | `include/dds/xtypes/detail/BindingDataReference.hpp`, `traditional/DynamicData.hpp`, `core/xtypes/DynamicData.hpp` | XTypes 1.3 §7.5.2.10, Annex C | **PSM `DynamicData`의 복합 타입 접근 누락:** `NativeData`가 구현한 `Map`, `Union`, `Bitset`, `Bitmask`, `clear`, `equals`, `Float128`을 `BindingDataReference`가 차단. `traditional/DynamicData.hpp`에 `DynamicDataFactory`, `clear_*`, `equals`, `get_type`, `float128`, `Union`/`Map` 연산 전면 누락 | `BindingDataReference`를 전체 복합 타입으로 확장하고 Traditional `DynamicData` + `DynamicDataFactory`의 Annex C 필수 연산 보강 | 아니오 |
| **AR-P1-07** | `include/dds/xtypes/detail/BindingMapping.hpp`, `BindingFacade.hpp` | 중복 제거 (FSR-001/004) | **미사용 중간 바인딩 퍼사드 대규모 잔존:** `BindingMapping.hpp`(23.5 KB)의 `bc::traditional::*Operations` 4개와 `bc::modern::*Reference`/`ReferenceFactory` 및 `bc::traditional::DynamicTypeBuilderFactory`는 실제 공개 PSM 헤더에서 미사용 | 실제 사용 중인 상태 변환 유틸만 경량화(`BindingStatus.hpp`)하고 미사용 중간 래퍼 삭제 | **예** |
| **AR-P1-08** | `adapters/dds_cdr/CanonicalKeyProjection.hpp`, `DynamicCodec.cpp` (`CanonicalKeyProjection::append_structure`) | XTypes 1.3 §7.6.8 | **KeyHash 지원 범위 협소:** 상속 구조체 키는 `Boolean`/`Int32`만 허용, 중첩 구조체 상속·`Enum`·`Bitmask`·`Union`·`Array`·`Sequence` 키 전면 `Unsupported` | `SerializationIR` 기반 일반 `KeyHolder` 순회로 확장하여 표준 허용 전체 키 타입 지원 | 아니오 |
| **AR-P1-09** | `include/dds/xtypes/detail/ExternalTypeSource.hpp`, `core/xtypes/TypeProvider.hpp`, `traditional/DynamicType.hpp`, `FullBindingContext.hpp` | 동시성·C++20 호환성·단일 파서 경계 | **파서 3중 경로 및 deprecated 전역 슬롯:** C++20 deprecated `std::atomic_load/exchange(shared_ptr)` 기반 전역 싱글톤과 `TypeParser` 주입 경로, `FullBindingContext` 공존; `IdlTypeParser`(`src/`)와 `XmlTypeSource`(`frontend/xml/`) 비대칭 배치 | `TypeParser` 단일 진입점으로 통일, 전역 슬롯 제거/격리, `frontend/{idl,xml}/` 대칭 배치 | **예** |
| **AR-P1-10** | `adapters/dds_cdr/PsmDynamicCodec.hpp` (L4–5) | 이중 PSM 상호 배제 원칙 | **이중 PSM 동시 include 위반:** 파일 상단에서 `<dds/xtypes/traditional/DynamicData.hpp>`와 `<dds/core/xtypes/DynamicData.hpp>`를 동시에 include하여 동적 코덱 브리지 사용 시 양 PSM이 상호 강제 유입 | `TraditionalDynamicCodec.hpp`와 `ModernDynamicCodec.hpp` 두 파일로 분리 | **예** |
| **AR-P1-11** | `adapters/dds_cdr/StaticTypeSupport.hpp`, `PrimitiveSequenceXcdr2.hpp`, `PrimitiveArrayXcdr2.hpp`, `StaticFinalStructCodec.hpp`, `StructureTypeSupportConversion.hpp` | IDL-to-C++11/03 매핑, XTypes 1.3 §7.4, §7.5.1 | **정적 리프의 `octet`/`boolean` 충돌 및 극단적 협소 범위 (근본 원인 확정):** ① `PrimitiveSequenceCodec`·`PrimitiveArrayCodec`·`StaticTypeSupport` 전체가 `static_assert`로 원소를 `int32_t`·`uint8_t` 2종에 고정하고 `uint8_t`를 무조건 Boolean(`require_boolean_octets`)으로 강제해 `sequence<octet>`/`octet[N]` 표현 불가, ② `StaticFinalStructCodec`이 `APPENDABLE` tail-skip(`end != input.size` 거부)·`string`·`vector`·`Enum`·`Union`·`MUTABLE` 미지원, ③ `StaticArrayField`가 `StructureTypeSupportConversion::map_field`에서 `Unsupported` | ① `StaticOctetSequence` vs `StaticBooleanSequence` 분리 및 `ReviewedStaticScalar` 전체로 컬렉션 일반화, ② `APPENDABLE` tail-skip 및 `string`/`vector`/`array` 필드 변환 지원 | **예** |
| **AR-P1-12** | `adapters/dds_cdr/TypeObjectWire.cpp` (`verify_closure`, `scc_extents`), `TypeDiscoveryXcdr2.hpp` (`assess_verified_scc_members`, `OrdinaryRemoteSchema::Projection`) | XTypes 1.3 §7.2.4, §7.3.4, §7.6.3.4 / 단일 검증 엔진 원칙 | **TypeObject 검증 2중 분열 및 원격 Discovery 제한:** ① R2.3 `verify_closure`가 `MinimalHash`와 `SCC`(`scc_groups`, `scc_extents`)를 전면 `Unsupported`로 거부 → 그 결과 `TypeDiscoveryXcdr2.hpp`에 90 KB 구형 병행 엔진(11종 `resolve_*`)이 공존하며 동일 바이트를 3~5회 반복 디코드, ② `assess_verified_scc_members`가 `AllowCoercion`에서도 SCC 호환성 비교 없이 `Indeterminate` 반환, ③ `Projection::structure_node`가 `Enum`/`Bitmask`/중첩 `Struct` 키를 `Unsupported` 거부 | `verify_closure` / `VerifiedTypeEvidence`를 `Minimal`+`SCC`까지 완성해 구형 11종 `resolve_*` 통합; 원격 키 타입 제한 해제 및 SCC coercion 연결 | **예** |
| **AR-P1-13** | `src/NativeDataAccess.cpp` (`NativeData::equal_payload`) | XTypes 1.3 §7.5.2.10.2 (`DynamicData::equals`) | **동등성 비교의 스냅샷 포인터 종속 및 저장소 예산 침범:** ① `same_snapshot()` 불일치 시 즉시 `false` 반환 → 독립 빌드·파싱된 동일 스키마 `DynamicData` 비교가 항상 `false`, ② 읽기 전용 `equals()`의 BFS 작업 큐를 샘플 저장소 할당자(`left.account`)에서 할당해 저장소 상한 근접 시 읽기 비교 실패 가능 | ① `same_snapshot` 실패 시 `ResolvedTypeComparison`(구조적 동등성)으로 폴백, ② 임시 작업 큐를 `OperationBudget` 기반 `WorkResource`로 분리 | 아니오 |

### 2.3 P2 — 구조·설계·성능·유지보수성 개선 (12건)

| ID | 대상 파일 및 함수 | 문제점 및 영향 | 개선 방안 | 승인 필요 |
| :--- | :--- | :--- | :--- | :-: |
| **AR-P2-01** | `DescriptorComparison.hpp`, `src/DescriptorModel.cpp`, `AnnotationOrder.hpp`, `BuiltinSiteDetails.hpp` | 비표준 출처 역추적(provenance) 1,000줄+ 과잉 설계 및 표준 `equals()`의 `Unsupported` 예외 남발 | 표준 스키마+어노테이션 기반 결정적 `bool` `equals()`로 단순화, `AnnotationOrder` 제거 검토 | **예** |
| **AR-P2-02** | `include/dds/core/xtypes/UnionType.hpp` (`make`), `MemberType.hpp` (`choose_id`) | Modern `UnionType::make`가 `assign_union_branch_ids` 대신 `choose_id(i)`를 써 비연속 `@id` 뒤 순차 ID 오계산/충돌 | `assign_union_branch_ids()` 적용 및 `choose_id()` 삭제 | 아니오 |
| **AR-P2-03** | `TypeArena.hpp` (`UnionSpec::base`), `AggregateResolver.hpp`, `RelatedKeyView.hpp`, `TypeGraphDraft.hpp` | XTypes 1.3/IDL 4.2/Annex B에 없는 비표준 Union 상속이 내부 모델 전역에 복잡도 유발 | `UnionSpec::base` 및 관련 상속 분기 제거 권장 | **예** |
| **AR-P2-04** | `OrdinaryTypeInformation.cpp`, `OrdinaryWireEvidence.hpp`, `OrdinaryLeafIdentifierMapping.hpp` | 10종 중첩 Evidence/Proof 래퍼 혼재 및 단일 해석 내 동일 바이트 3~5회 중복 디코드/재인코드 | `VerifiedTypeEvidence` 단일 모델로 수렴하고 중복 재인코드 제거 | **예** |
| **AR-P2-05** | 초대형 `.hpp` 10개 (43~104 KB) 및 143 HPP / 25 CPP (85.1% 헤더 편중) | `NativeData.hpp`(104KB), `TypeDiscoveryXcdr2.hpp`(90KB), `TypeGraphDraft.hpp`(80KB) 등 비템플릿 인라인으로 컴파일 시간·바이너리 크기 팽창 | 비템플릿 구현을 대응 `.cpp`로 분리하고 공개 헤더에 `detail/` 노출 차단 | 아니오 |
| **AR-P2-06** | 1-파일 초소형 CMake 모듈 5개 및 100줄 미만 내부 헤더 64개 | `key_layout`(54줄), `Boolean/Int32*Xcdr2.hpp`(7~8줄 4개), `DynamicExecutionTypeSupport.hpp`(3줄) 등 미세 과분할 | 논리 응집 단위로 통합 (7장·9장 참조) | **예** |
| **AR-P2-07** | `frontend/xml/XmlTypeSource.cpp` (`declarations`, `label`) | Annex A `<module>` 내 `<include>`, `<bitset>`, `<annotation>`, Union `char8`/`char16` 레이블, 타입 `<annotate>` 미지원 | Annex A 필수 요소 순차 보강 | 아니오 |
| **AR-P2-08** | `StaticFinalStructCodec.hpp` (`decode_exact`), `StructureTypeSupportConversion.hpp` (`read_and_publish`), `PrimitiveArrayXcdr2.hpp` (`decode_exact_atomic`), `PrimitiveSequenceXcdr2.hpp` (`decode_exact_atomic`) | ① 구조체·고정 배열 역직렬화마다 `std::make_unique<T>` / `std::vector<Element> candidate(count)` **매 샘플 힙 할당 + 0-초기화** 발생, ② `Primitive*Codec`에 `bounded=false` 구형 throwing 경로 및 6중 복제 `overlaps()` 람다 잔존 | ① `if constexpr (sizeof(T) <= 4096)` 및 소형 고정 배열은 스택 후보 사용, ② 구형 미예산 경로 제거 및 `byte_ranges_overlap` 공용화 | 아니오 |
| **AR-P2-09** | `src/TypedBlock.cpp` (`validate_block_domain`) | `Kind::Enum` 블록 검증 시 원소마다 `literals` 선형 탐색($O(N \cdot L)$) 및 과다 step 차감 | `EnumSpec` 동결 시 정렬 인덱스/연속 범위 플래그 보관 → $O(1)$ 또는 $O(\log L)$ 전환 | 아니오 |
| **AR-P2-10** | `StaticScalarCodec.hpp`, `StaticFinalStructCodec.hpp` (`print_data`, `key_field_supported`) | `std::is_integral_v`만 허용해 `float`/`double`의 `data_to_string()` 및 부동소수 키 해시 전면 `Unsupported` | `std::to_chars`(부동소수) 진단 출력 및 IEEE 754 키 직렬화 지원 | 아니오 |
| **AR-P2-11** | `adapters/dds_cdr/TypeDiscoveryXcdr2.hpp`, `src/NativeSchema.cpp` | `TypeDiscoveryXcdr2.hpp`(90KB) 비템플릿 인라인 및 `annotation_sites` 선형 스캔; `NativeSchema.cpp`의 반복 `vector::insert` $O(N^2)$ 정렬 | `TypeDiscoveryXcdr2.cpp` 분리, 해시/정렬 탐색 전환, `push_back` + 일괄 `std::sort` 적용 | 아니오 |
| **AR-P2-12** *(구 P3-01 상향)* | `include/dds/xtypes/detail/BitsetLayout.hpp` vs `src/NativeSchema.cpp` (`project_bitset`) / `MinimalTypeObject.hpp` | `default_bitfield_holder(1)`은 1비트 bitfield에 `Kind::Boolean`을 부여하나 `NativeSchema::project_bitset()`과 `MinimalTypeObject.hpp`가 `Kind::Boolean`을 `Unsupported`로 거부 → 표준 1비트 bitset 전체가 호환성/디스커버리 실패 | Annex B `CommonBitfield.holder_type` 정책 일원화 (`Boolean` 허용 또는 1비트 기본 홀더 `UInt8` 전환) | 아니오 |

### 2.4 P3 — 경미한 정리 (2건)

| ID | 대상 파일 | 문제점 | 개선 방안 |
| :--- | :--- | :--- | :--- |
| **AR-P3-02** | `README.md`, `design/r2/contracts/` | `README.md`가 구 `R0.34`/`T0` 상태로 방치, 미구현 계약 헤더 42개와 실제 소스 간 매핑 부재 | `README.md` 현행화 및 계약-구현 매핑표 정비 |
| **AR-P3-03** | `NameValidation.hpp`, `AnnotationStringDescriptor.hpp`, `CompleteXcdr2Wire.hpp`, `DescriptorProperties.hpp` | `max_name_bytes = 256` 등 매직 넘버가 여러 헤더에 산재 | `common` 단일 상수 헤더로 중앙화 |

---

## 3. OMG DDS-XTypes 1.3 표준 적합성 및 4대 벤더 비교

*(참고: RTI Connext DDS의 비공개 내부 구현은 추정하지 않고 공식 API 문서 기준으로만 비교합니다.)*

| 표준 영역 (DDS-XTypes 1.3 조항) | RTI Connext (7.x) | Fast DDS (3.x) | OpenDDS (3.34) | Cyclone DDS (0.10/11) | SMART DDS R2.3 (코드 기준) | SMART DDS 평가 |
| :--- | :---: | :---: | :---: | :---: | :---: | :--- |
| **Type System 전체** (§7.2.2) | 지원 | 지원 | 지원 | 지원 | **지원 (모델)** / **부분 (와이어)** | `TypeArena` 12종 완전 지원(우월: 순환 누수 불가). `UnionSpec::base`는 비표준 과잉 |
| **XCDR1 / XCDR2 직렬화** (§7.4) | 지원 | 지원 | 지원 | 지원 | **부분 (미검증)** | 단일 `dds-cdr` 위임 우수. 단 동적 `Bitset`/`@external`/`@try_construct`/`APPENDABLE` tail-skip 및 정적 `sequence<octet>` 누락 (**P0/P1**) |
| **TypeAssignability & Evolution** (§7.2.4) | 지원 | 지원 | 지원 | 지원 | **부분 (이중 구현)** | 규칙 깊이 우수하나 2중 엔진 중복 + 동적 디코더 진화 및 SCC coercion 미연결 |
| **TypeObject / TypeIdentifier / SCC** (§7.3.4, Annex B) | 지원 | 지원 | 지원 | 지원 | **부분** | 수신 검증·Wire Leaf 격리 우수. **송신 `TOBJ_PROJECT` 누락(P0)** 및 `verify_closure`의 Minimal/SCC 미지원(**P1**) |
| **TypeInformation & TypeLookup** (§7.6.3.2–3) | 지원 | 지원 | 지원 | 지원 | **부분** | 기초 DTO·Store 존재. 조립 세션·페이지네이션·리스 미완, 90KB 병행 코드 통합 필요 |
| **KeyHash** (§7.6.8) | 지원 | 지원 | 지원 | 지원 | **부분** | 16B/MD5 분기 정확. `CanonicalKeyProjection`의 Enum/Bitmask/Union/Collection/상속 키 누락 (**P1**) |
| **IDL 4.2 파서** (§7.3.1) | 지원 (툴) | 지원 | 지원 (idl) | 지원 (idlc) | **부분 (버그)** | 런타임 내장 파서 차별화 가능. `int16`~`uint64` 누락(**P0**) 및 내장 어노테이션 8종 미연결 |
| **XML Type Representation** (§7.3.2, Annex A) | 지원 | 지원 | 미지원 | 미지원 | **부분** | `libxml2` 선택 격리 적절. `bitset`/모듈 내 `include`/`char` 레이블 보완 필요 |
| **XML / JSON Data Representation** (§7.4.4) | 지원 | 지원 (JSON) | 부분 (JSON) | 미지원 | **미지원** | `ScalarPrint` 진단 출력만 존재(Optional Profile이므로 후순위 타당) |
| **DynamicType / Builder / Descriptor** (§7.5.2) | 지원 | 지원 | 지원 | 부분 | **부분** | `TypeArena`+`TypeGraphDraft` 우수. Builder 읽기당 `build()`(**P1**)·과잉 provenance(**P2**) 수정 필요 |
| **DynamicData & Loan** (§7.5.2.10) | 지원 | 지원 | 지원 | 제한적 | **부분** | `TypedBlock`+`LoanLease` 우수. tombstone 누수(**P0**), `StagedWrite` 전체 복제(**P1**), `equals()` 스냅샷 종속(**P1**), PSM 복합타입 미노출(**P1**) |
| **Traditional + Modern 이중 C++ PSM** | **지원** | Traditional | Traditional | C / Cxx 별도 | **부분 (Preview)** | 오픈소스 3사 대비 핵심 차별화. `PsmDynamicCodec` 동시 include(**P1**) 및 미사용 퍼사드 정리 필요 |
| **Untrusted Input Budget & Allocator Cap** | UNKNOWN | 제한적 | 제한적 | 제한적 | **지원 (강점)** | `OperationBudget`+`SampleStorageAllocator`는 4대 벤더 대비 뚜렷한 보안·안정성 우위 |

---

## 4. 기능별 전수 A–F 판정표

*(A: 표준 필수 / B: 표준 선택 / C: 구현 필수 / D: 가치 있는 차별화 / E: 중복·과잉·불필요 / F: 근거 미확정)*

| 영역 | 기능 | 분류 | 현재 소스 (`path:symbol`) | 결정 | 대안 / 조치 |
| :--- | :--- | :-: | :--- | :---: | :--- |
| TypeModel | 단일 불변 `TypeArena` + `TypeGraph` (Kahn/Kosaraju) | **A/C/D** | `TypeArena.hpp`, `TypeGraph.hpp`, `TypeRef.hpp` | **유지·개선** | 비템플릿 `.cpp` 분리, `UnionSpec::base` 제거 |
| TypeModel | `UnionSpec::base` (Union 상속) | **E** | `TypeArena.hpp`, `AggregateResolver.hpp`, `RelatedKeyView.hpp` | **삭제** | Struct/Bitset만 상속 허용으로 단순화 |
| TypeModel | `Binary128Literal` (이식형 IEEE binary128) | **A/D** | `Binary128Literal.hpp`, `src/AnnotationLiterals.cpp` | **유지** | `AnnotationLiteral.hpp`에 통합 |
| TypeModel | `AnnotationOrder` & 출처 역추적 프로젝션 | **E** | `AnnotationOrder.hpp`, `BuiltinSiteDetails.hpp`, `DescriptorModel.cpp` | **삭제·단순화** | 표준 기반 결정적 `equals()`로 대체 |
| TypeBuilder | `TypeGraphDraft` / `TypeBuilderCore` | **A/C** | `TypeGraphDraft.hpp/.cpp`, `TypeBuilderCore.hpp` | **개선** | undo log 도입, 비템플릿 `.cpp` 이관 |
| DynamicData | `NativeData` + `TypedBlock` + `SampleStorageAllocator` + `LoanLease` | **A/C/D** | `NativeData.{hpp,cpp}`, `NativeDataAccess.cpp`, `NativeDataMutation.cpp`, `TypedBlock.*`, `SampleStorageAllocator.*` | **유지·개선** | **P0 tombstone 회수/프리리스트**, **P1 `StagedWrite` CoW**, **P1 `equals()` 수정**, **P2 `Enum` 이진 탐색** |
| TypeObject | `CompleteObjectImport` / `MinimalProjection` / XCDR2 Wire | **A** | `TypeObjectDto.hpp`, `TypeObjectImport.hpp`, `MinimalTypeObject.hpp`, `Complete/MinimalXcdr2*`, `TypeObjectWire.cpp` | **유지·개선** | Wire Leaf 격리 유지, `verify_closure` Minimal/SCC 확장, `.cpp` 분리 |
| TypeObject | Native → `Complete/Minimal TypeObject` 프로젝션 (`TOBJ_PROJECT`) | **A (누락)** | 미구현 (`design/r2/contracts/TOBJ_PROJECT.hpp`만 존재) | **신규 구현 (P0)** | `TypeArena`+`TypeGraph::components()` 기반 송신 프로젝션 구현 |
| TypeObject | 10종 중첩 Evidence 래퍼 & 90KB 병행 Discovery 증명 | **E** | `Ordinary*Evidence.hpp`, `OrdinaryTypeInformation.*`, `TypeDiscoveryXcdr2.hpp` | **통합** | `VerifiedTypeEvidence` 단일 파이프라인으로 통합·축소 |
| Compatibility | `WireAssignability` vs `MinimalAssignability` | **A (중복: E)** | `WireAssignability.hpp` vs `MinimalTypeObject.hpp` | **통합 (P1)** | `WireAssignability` 단일 엔진 통합 후 `MinimalAssignability` 삭제 |
| Serialization | `DynamicCodec` 3중 엔진 (`Primitive`/`FinalAggregate`/`WirePlan`) | **A (중복: E)** | `DynamicCodec.hpp/.cpp`, `DynamicDecode.cpp` | **통합·개선** | 단일 `WirePlan` 통합 + `APPENDABLE`/`@external`/`@try_construct`/`Bitset` 지원 |
| Serialization | `CanonicalKeyProjection` & `KeyHash` | **A** | `KeyHash.hpp`, `CanonicalKeyProjection.hpp`, `DynamicCodec.cpp` | **개선 (P1)** | Enum/Bitmask/Union/Collection/상속 키 일반화 |
| Serialization | `FixedScalarKeyLayout` & `FixedScalarKeyWriter` | **E** | `FixedScalarKeyLayout.hpp`, `FixedScalarKeyWriter.hpp` | **통합·삭제** | 1-파일 `key_layout` 모듈 제거 |
| Serialization | `Static*Codec` & `Primitive*Codec` & `StaticTypeSupport` (Static Leaf) | **A/C/D** | `StaticScalar/Text/FinalStructCodec.hpp`, `PrimitiveArray/SequenceXcdr2.hpp`, `StaticTypeSupport.hpp` | **유지·개선** | Static Leaf 격리 100% 확인; `octet` vs `boolean` 분리(**P1**), 소형 스택 후보(**P2**), 1-줄 래퍼 4개 삭제 |
| TypeParser | `IdlTypeParser` & `XmlTypeSource` + `TypeParser` SPI | **A/B** | `IdlTypeParser.*`, `IdlLexer.hpp`, `TypeParser.*`, `frontend/xml/*` | **개선 (P0)** | `int16`~`uint64` 추가, 내장 어노테이션 연결, `frontend/{idl,xml}` 대칭 배치 |
| TypeParser | `ExternalTypeLoading` 전역 싱글톤 슬롯 | **E** | `ExternalTypeSource.hpp` | **축소·폐기** | `TypeParser` 명시 주입 일원화 |
| LanguageBinding | Traditional C++ & Modern C++ 이중 PSM + `BindingInterop` | **A/D** | `traditional/*.hpp`, `core/xtypes/*.hpp`, `BindingDataReference.*`, `Psm2012*.hpp`, `PsmDynamicCodec.hpp` | **개선 (P1)** | `PsmDynamicCodec` 분리(**P1**), Traditional `DynamicData` 보강(**P1**), `UnionType` ID 수정(**P2**), 미사용 `BindingMapping` 삭제(**P1**) |
| TypeDiscovery | `TypeLookupStore`, `TypeRegistry`, `EndpointMatch`, `TypeConsistency` | **A** | `TypeLookupStore.hpp`, `TypeRegistry.hpp`, `EndpointMatch.hpp`, `TypeConsistency.hpp` | **개선** | `dynamic_data` 의존 제거, 조립 세션/리스 완성 |
| TypeSupport | `TypeSupport` 계약 + `DynamicTypeSupport` + `Builtin*` | **A/B** | `TypeSupport.hpp`, `DynamicTypeSupport.*`, `DynamicExecutionTypeSupport.hpp` | **개선·정리** | 3줄 포워딩 헤더 삭제, 내장 4종 완성 |
| Optional/Future | `TXT` (XML/JSON 데이터), `GEN` (코드젠) | **B/F** | 미구현 | **후순위 (DEFER)** | `ddsgen` 분리 유지, `TXT`는 XCDR 완료 후 진행 |

---

## 5. 차별화 강점(D) vs 과잉·중복·불필요(E)

### 5.1 반드시 유지·보호할 차별화 강점 (Keep & Protect)
1. **인덱스 기반 불변 `TypeArena` + `TypeGraph`:** 순환 타입의 `shared_ptr` 누수가 구조적으로 불가능하며 동결 스냅샷을 무복사·스레드 안전하게 공유.
2. **Untrusted Input 방어 (`OperationBudget` + `SampleStorageAllocator`):** 4차원 누적 예산과 소유자별 CAS 바이트 상한은 4대 벤더 기본 구현 대비 뚜렷한 보안·안정성 우위.
3. **100% 실물 확인된 Static Leaf & Wire Leaf 격리:** `Static*Codec`/`Primitive*Codec`/`StaticTypeSupport`는 `TypeArena`·`NativeData` 완전 비의존, `TypeObjectWire.cpp`는 DTO+`dds-cdr`만 의존.
4. **연속 원시 저장(`TypedBlock`) + 계층 대여(`LoanLease`) + 이식형 `Binary128Literal`.**
5. **상호 비의존 Traditional + Modern 이중 C++ PSM + Zero-rebuild `BindingInterop`.**

### 5.2 제거·통합할 중복 및 과잉 설계 (Cut & Consolidate)
1. **이중 Assignability (`MinimalAssignability` vs `WireAssignability`)** (~1,000줄 중복).
2. **3중 동적 코덱 (`PrimitiveWirePlan` / `FinalAggregatePlan` / `WirePlan`).**
3. **TypeObject 검증 2중 분열 (`verify_closure` vs `TypeDiscoveryXcdr2.hpp` 90 KB 11종 `resolve_*` + 10종 Evidence 래퍼).**
4. **미사용 바인딩 중간 퍼사드 (`BindingMapping.hpp` 400+줄, `bc::traditional::DynamicTypeBuilderFactory`).**
5. **과잉 Provenance 역추적 (`AnnotationOrder` + `DescriptorComparison` 4종 역증명) 및 비표준 `UnionSpec::base`.**
6. **3중 모듈 체계(42계약 / 22 CMake / 11그룹)와 64개 초소형 헤더.**

---

## 6. 아키텍처·계층·모듈 전수 검토표 (22개 CMake 모듈 + 3개 별도 영역)

| # | 현 모듈 / 범위 | HPP/CPP | 전이 수 | 결합도·문제점 및 중복 | 변경 제안 (목표 모듈) |
| :-: | :--- | :-: | :-: | :--- | :--- |
| 1 | `foundation` | 18/0 | 0 | **God-leaf 오염:** `WireSchema`+`WireAssignability`(58KB) 혼재 | 순수 기초만 `xtypes_common`, `Wire*`는 `xtypes_compatibility`로 이동 |
| 2 | `graph` | 1/0 | 0 | 1파일(195줄) 단독 모듈 | **통합** → `xtypes_type_model` |
| 3 | `scope` | 2/0 | 2 | 파서 전용 스코프가 TypeBuilder 그룹에 혼재 | **이동·통합** → `xtypes_frontend` |
| 4 | `arena` | 3/0 | 2 | `TypeArena.hpp`(43KB) 헤더 비대화 | **통합·CPP분리** → `xtypes_type_model` |
| 5 | `scope_binding` | 3/0 | 4 | `scope`·`declaration_model`과 과분할 | **통합** → `xtypes_frontend` |
| 6 | `annotations` | 15/0 | 3 | 15개 헤더 과분할, `AnnotationOrder` 과잉 | **응집 통합** → `xtypes_type_model` |
| 7 | `model_ref` | 2/0 | 4 | `type_view`와 분리 실익 적음 | **통합** → `xtypes_type_model` |
| 8 | `declaration_model` | 5/0 | 7 | 5개 소형 헤더(505줄), 파서 전용 | **통합** → `xtypes_frontend` |
| 9 | `type_view` | 1/0 | 5 | 1파일 단독 모듈 | **통합** → `xtypes_type_model` |
| 10 | `type_builder` | 3/1 | 6 | `TypeGraphDraft.hpp`(80KB) 비대화, $O(N^2)$ 복사 | **통합·CPP분리** → `xtypes_type_model` |
| 11 | `annotation_literals` | 4/1 | 5 | `IntegerExpression`은 파서 전용 | 리터럴→`xtypes_type_model`, `IntegerExpression`→`xtypes_frontend` |
| 12 | `type_parser` | 4/2 | 9 | 전역 슬롯 병존, `IdlTypeParser` P0 버그 | **통합** → `xtypes_frontend` (`frontend/idl/`) |
| 13 | `binding_model` | 7/2 | 8 | 미사용 퍼사드, 과잉 provenance, 쿼리당 `build()` | **정리·유지** → `xtypes_binding_common` |
| 14 | `key_layout` | 1/0 | 6 | 1파일 54줄 초기 프로토타입 | **삭제** (`CanonicalKeyProjection` 대체) |
| 15 | `dynamic_data` | 10/9 | 6 | `NativeSchema`/`ValueLayout`/`SerializationIR` 혼재로 `type_discovery` 오염; tombstone 누수 | 순수 DAT만 `xtypes_dynamic_data`, `NativeSchema`→`compatibility`, `SerializationIR`→`serialization_dynamic` |
| 16 | `dynamic_type` | 2/2 | **14** | **최대 경계 오염:** `BindingDataReference`+`FullBindingContext`(비-널 `TypeParser` 강제) 결합으로 type-only에 파서·DAT 강제 전이 | `BindingDataReference`→`xtypes_binding_common`, `FullBindingContext`→`xtypes_binding_full` |
| 17 | `psm2012_bridge` | 3/0 | **15** | `dynamic_type` 의존으로 15개 전이 오염 | **통합** → `xtypes_binding_modern` (`dynamic_type` 의존 제거) |
| 18 | `type_object_dto` | 3/0 | 1 | `TypeLookupDto`는 Discovery 소속 | **유지(Wire Leaf)** → `xtypes_type_object_dto` (`TypeLookupDto`→`discovery`) |
| 19 | `type_object` | 3/0 | 6 | 중복 `MinimalAssignability` 혼재, 헤더 인라인 비대 | **통합·CPP분리** → `xtypes_type_object` (`TOBJ_PROJECT` 추가) |
| 20 | `type_lookup` | 1/0 | 2 | 1파일(243줄) 단독 모듈 | **통합** → `xtypes_discovery` |
| 21 | `type_support_contract` | 1/0 | 1 | Static Leaf 격리용 경량 계약 | **유지** → `xtypes_common` (또는 `support_contract`) |
| 22 | `type_discovery` | 3/0 | **11** | `NativeSchema.hpp` 때문에 `dynamic_data` 불필요 의존 | **통합·의존 차단** → `xtypes_discovery` (`dynamic_data` 의존 제거) |
| 23 | `wire_product_scope` (`adapters/dds_cdr/`) | 32/7 | — | 6개 책임이 평면 혼재(11,577줄), `PsmDynamicCodec` 이중 PSM 위반 | **책임별 디렉터리 분리:** `type_object/wire`, `serialization/{static,dynamic}`, `discovery/wire`, `binding/` |
| 24 | `xml_frontend_scope` (`frontend/xml/`) | 1/1 | — | `libxml2` 선택 격리 우수 | **유지(선택 타깃)** → `frontend/xml/` (`dynamic_type` 대신 `xtypes_frontend`만 의존) |
| 25 | `public_or_extension_scope` | 15/0 | — | 교차 include 0건 우수; 설치 시 `detail/` 58개 노출 | **유지·캡슐화 강화:** 구현 `.cpp`화로 내부 헤더 노출 최소화 |

---

## 7. 제품 소스 168개 파일 최종 전수 판정표 (168 / 168 본문 검증 완료)

*(범례: **KEEP** 유지 / **MERGE** 통합 / **SPLIT** 분리 / **MOVE** 이동 / **REMOVE** 삭제)*

### 7.1 공개 및 확장 헤더 (15개)

| # | 파일 경로 | 판정 | 목표 위치 / 핵심 조치 |
| :-: | :--- | :-: | :--- |
| 1 | `include/dds/core/xtypes/Annotations.hpp` | **KEEP** | Modern 2012 표준 경로 유지; `AnnotationAccess` `.cpp`화 권장 |
| 2 | `include/dds/core/xtypes/CollectionTypes.hpp` | **KEEP** | 표준 경로 유지 |
| 3 | `include/dds/core/xtypes/DynamicData.hpp` | **KEEP** | 표준 경로 유지; `Map`/`Union`/`Bitset` 확장 |
| 4 | `include/dds/core/xtypes/DynamicType.hpp` | **KEEP** | 표준 경로 유지 |
| 5 | `include/dds/core/xtypes/MemberType.hpp` | **KEEP** | 표준 경로 유지; `choose_id()` 삭제 |
| 6 | `include/dds/core/xtypes/PrimitiveTypes.hpp` | **KEEP** | 표준 경로 유지 |
| 7 | `include/dds/core/xtypes/StructType.hpp` | **KEEP** | 표준 경로 유지 |
| 8 | `include/dds/core/xtypes/TypeKind.hpp` | **KEEP** | 표준 경로 유지 |
| 9 | `include/dds/core/xtypes/TypeProvider.hpp` | **KEEP** | 표준 경로 유지; 전역 슬롯 의존 축소 |
| 10 | `include/dds/core/xtypes/UnionCase.hpp` | **KEEP** | 표준 경로 유지 |
| 11 | `include/dds/core/xtypes/UnionType.hpp` | **KEEP / FIX** | 표준 경로 유지; **`make()` `choose_id` 버그(AR-P2-02) 수정** |
| 12 | `include/dds/xtypes/traditional/DynamicType.hpp` | **SPLIT** | 공개 `.hpp` + `src/binding/TraditionalDynamicType.cpp` 분리 |
| 13 | `include/dds/xtypes/traditional/DynamicData.hpp` | **SPLIT / FIX** | 공개 `.hpp` + `src/binding/TraditionalDynamicData.cpp` (`DynamicDataFactory`·복합타입 보강) |
| 14 | `include/dds/xtypes/extensions/BindingInterop.hpp` | **KEEP** | opt-in 양 PSM 상호운용 확장 유지 |
| 15 | `include/dds/xtypes/frontend/XmlTypeSource.hpp` | **KEEP** | 선택형 XML 프론트엔드 공개 진입점 유지 |

### 7.2 내부 코어 헤더 (95개 — `include/dds/xtypes/detail/`)

| # | 파일명 (`detail/...`) | 판정 | 목표 위치 / 핵심 조치 |
| :-: | :--- | :-: | :--- |
| 16–18 | `ByteView.hpp`, `ScalarValue.hpp`, `CanonicalBoolean.hpp` | **MERGE** | `common/CommonTypes.hpp` (10~15줄 소형 3건 통합) |
| 19 | `OperationBudget.hpp` | **KEEP / MOVE** | `common/OperationBudget.hpp` (R2.3 프로파일 타입 추가) |
| 20 | `NameValidation.hpp` | **KEEP / MOVE** | `common/NameValidation.hpp` |
| 21 | `TypeMetadata.hpp` | **KEEP / MOVE** | `common/TypeMetadata.hpp` |
| 22–24 | `MemberId.hpp`, `UnionMemberIds.hpp`, `KeyHash.hpp` | **MERGE / MOVE** | `common/MemberId.hpp` (`UnionMemberIds` 흡수), `common/KeyHash.hpp` |
| 25–26 | `Representation.hpp`, `SourceUsage.hpp` | **MERGE / MOVE** | `common/Representation.hpp` (`SourceUsage` 21줄 흡수) |
| 27 | `ScopeDefaults.hpp` | **MOVE** | `frontend/ScopeDefaults.hpp` (`foundation`에서 제거) |
| 28–30 | `AnnotationValue.hpp`, `BitsetLayout.hpp`, `UnionCases.hpp` | **MOVE** | `type_model/` (`BitsetLayout` 1비트 홀더 정책 통일) |
| 31–33 | `WireLeafAssignment.hpp`, `WireSchema.hpp`, `WireAssignability.hpp` | **MOVE / SPLIT** | `compatibility/{WireSchema,WireAssignability}.{hpp,cpp}` (`foundation` 오염 제거, `MinimalAssignability` 흡수) |
| 34 | `TypeGraph.hpp` | **MOVE / SPLIT** | `type_model/TypeGraph.{hpp,cpp}` |
| 35–36 | `TypeArena.hpp`, `TopicPolicy.hpp` | **SPLIT / MERGE** | `type_model/TypeArena.{hpp,cpp}` (`TopicPolicy` 흡수, `UnionSpec::base` 제거) |
| 37–40 | `RelatedKeyView.hpp`, `TypeRef.hpp`, `TypeEquality.hpp`, `TypeView.hpp` | **MOVE / SPLIT** | `type_model/` (비템플릿 구현 `.cpp` 분리) |
| 41 | `Annotation.hpp` | **MOVE / SPLIT** | `type_model/Annotation.{hpp,cpp}` |
| 42, 46, 52–55 | `AnnotationAttachments.hpp`, `BuiltinSiteDetails.hpp`, `TypeUsage.hpp`, `MetadataContracts.hpp`, `DeclarationMetadata.hpp`, `CollectionDeclarationIdentity.hpp` | **MERGE** | `type_model/DeclarationMetadata.hpp` (메타데이터 사이드카 응집 통합) |
| 43 | `AnnotationOrder.hpp` | **REMOVE** | 비표준 연대기 과잉 설계 삭제 검토 (AR-P2-01) |
| 44–45 | `BuiltinCatalog.hpp`, `BuiltinDetails.hpp` | **MERGE / SPLIT** | `type_model/BuiltinAnnotations.{hpp,cpp}` |
| 47–49 | `BuiltinResolver.hpp`, `AggregateResolver.hpp`, `EnumeratedResolver.hpp` | **MERGE** | `type_model/DeclarationResolvers.hpp` |
| 50–51 | `MemberDefaults.hpp`, `NumericRanges.hpp` | **MOVE / SPLIT** | `type_model/{MemberDefaults,NumericRanges}.{hpp,cpp}` |
| 56–58 | `AnnotationMemberInsertion.hpp`, `TypeGraphDraft.hpp`, `TypeBuilderCore.hpp` | **SPLIT / MERGE** | `type_model/{TypeGraphDraft,TypeBuilderCore}.{hpp,cpp}` (undo log 도입) |
| 59–60 | `Binary128Literal.hpp`, `AnnotationLiteral.hpp` | **MERGE / MOVE** | `type_model/AnnotationLiteral.hpp` |
| 61 | `AnnotationStringDescriptor.hpp` | **MOVE** | `binding/AnnotationStringDescriptor.hpp` |
| 62 | `IntegerExpression.hpp` | **MOVE** | `frontend/scope/IntegerExpression.hpp` |
| 63–64 | `ScopeRegistry.hpp`, `ScopeSession.hpp` | **MERGE / SPLIT** | `frontend/scope/ScopeRegistry.{hpp,cpp}` |
| 65–67 | `ScopeArena.hpp`, `SourceCompleteness.hpp`, `SourceNames.hpp` | **MERGE / SPLIT** | `frontend/scope/ScopeArena.{hpp,cpp}` |
| 68–72 | `ScopedAggregateResolver.hpp`, `ScopedAnnotationDeclarations.hpp`, `ScopedDeclarationModel.hpp`, `ScopedModuleAnnotations.hpp`, `ScopedTypeUsage.hpp` | **MERGE** | `frontend/scope/ScopedDeclarationModel.hpp` (5개 505줄 통합) |
| 73–74 | `ExternalTypeSource.hpp`, `TypeParser.hpp` | **MERGE / MOVE** | `frontend/TypeParser.hpp` (전역 슬롯 제거/격리) |
| 75–76 | `IdlLexer.hpp`, `IdlTypeParser.hpp` | **MOVE** | `frontend/idl/{IdlLexer.hpp,IdlTypeParser.hpp}` |
| 77 | `BuiltinApplication.hpp` | **MOVE** | `binding/BuiltinApplication.hpp` |
| 78–81 | `DescriptorProperties.hpp`, `DescriptorContext.hpp`, `DescriptorConstruction.hpp`, `DescriptorComparison.hpp` | **MERGE** | `binding/DescriptorModel.hpp` (과잉 provenance 제거 후 통합) |
| 82–83 | `BindingFacade.hpp`, `BindingMapping.hpp` | **TRIM / MOVE** | `binding/{BindingFacade.hpp,BindingStatus.hpp}` (미사용 퍼사드 삭제) |
| 84 | `FixedScalarKeyLayout.hpp` | **REMOVE** | 54줄 초기 프로토타입 삭제 (`CanonicalKeyProjection` 대체) |
| 85, 88 | `BulkAccess.hpp`, `TypedBlock.hpp` | **MERGE / MOVE** | `dynamic_data/TypedBlock.hpp` |
| 86–87 | `FixedScalarStorage.hpp`, `SampleStorageAllocator.hpp` | **MOVE** | `dynamic_data/` |
| 89 | `ValueLayout.hpp` | **MOVE** | `type_model/ValueLayout.hpp` (`NativeSchema`와 `NativeData` 공용 하위 계층) |
| 90 | `NativeData.hpp` | **SPLIT** | `dynamic_data/{NativeData.hpp,LoanLease.hpp,StagedWrite.hpp}` (104KB 분할·PImpl 은닉) |
| 91–93 | `NativeSchema.hpp`, `NativeConversionPlan.hpp`, `NativeConversion.hpp` | **MOVE / MERGE** | `compatibility/{NativeSchema.hpp,NativeConversion.hpp}` (`dynamic_data` 의존 절단) |
| 94 | `SerializationIR.hpp` | **MOVE** | `serialization/dynamic/SerializationIR.hpp` |
| 95–96 | `BindingDataReference.hpp`, `FullBindingContext.hpp` | **MOVE** | `binding/BindingDataReference.hpp` + `binding_full/FullBindingContext.hpp` (분리) |
| 97–99 | `Psm2012TypeKind.hpp`, `Psm2012Reference.hpp`, `Psm2012UnionAnnotation.hpp` | **MERGE** | `binding/Psm2012Bridge.hpp` |
| 100–101 | `TypeObjectDto.hpp`, `TypeIdentityEvidence.hpp` | **MOVE** | `type_object/` (Wire Leaf 유지) |
| 102 | `TypeLookupDto.hpp` | **MOVE** | `discovery/TypeLookupDto.hpp` |
| 103, 105 | `CompleteAggregateValidation.hpp`, `TypeObjectImport.hpp` | **MERGE / SPLIT** | `type_object/TypeObjectImport.{hpp,cpp}` |
| 104 | `MinimalTypeObject.hpp` | **SPLIT / TRIM** | `type_object/MinimalTypeObject.{hpp,cpp}` (`MinimalAssignability` 삭제) |
| 106 | `TypeLookupStore.hpp` | **MOVE / SPLIT** | `discovery/TypeLookupStore.{hpp,cpp}` |
| 107 | `TypeSupport.hpp` | **MOVE** | `common/TypeSupport.hpp` |
| 108–110 | `TypeConsistency.hpp`, `EndpointMatch.hpp`, `TypeRegistry.hpp` | **MERGE / SPLIT** | `discovery/{EndpointMatch.hpp,TypeRegistry.{hpp,cpp}}` (`dynamic_data` 의존 제거) |

### 7.3 코어 및 XML 구현 소스 (19개 — `src/` 17 + `frontend/xml/` 2)

| # | 파일 경로 | 판정 | 목표 위치 / 핵심 조치 |
| :-: | :--- | :-: | :--- |
| 111 | `src/AnnotationLiterals.cpp` | **MOVE** | `src/type_model/AnnotationLiterals.cpp` |
| 112 | `src/TypeGraphDraft.cpp` | **MOVE / EXPAND** | `src/type_model/TypeGraphDraft.cpp` (헤더 잔여 비템플릿 흡수) |
| 113 | `src/IdlTypeParser.cpp` | **SPLIT / FIX** | `frontend/idl/{IdlTypeParser.cpp,IdlAnnotations.cpp}` (**`int16`~`uint64` P0 수정**) |
| 114 | `src/TypeParser.cpp` | **MOVE** | `frontend/TypeParser.cpp` |
| 115–117 | `src/BindingDataReference.cpp`, `src/BindingModel.cpp`, `src/DescriptorModel.cpp` | **MOVE / FIX** | `src/binding/` (`Builder::current()` `build()` 제거, 과잉 provenance 정리) |
| 118 | `src/FullBindingContext.cpp` | **MOVE** | `src/binding_full/FullBindingContext.cpp` (구현 결함 없음; `dynamic_type`에서 분리) |
| 119 | `src/FixedScalarStorage.cpp` | **MOVE** | `src/dynamic_data/FixedScalarStorage.cpp` |
| 120 | `src/NativeConversion.cpp` | **MOVE** | `src/compatibility/NativeConversion.cpp` |
| 121 | `src/NativeData.cpp` | **SPLIT / FIX** | `src/dynamic_data/{NativeDataCore,NativeDataMapUnion,NativeDataClearCopy}.cpp` (**P0 tombstone 회수**) |
| 122 | `src/NativeDataAccess.cpp` | **MOVE / FIX** | `src/dynamic_data/NativeDataAccess.cpp` (**P1 `equal_payload` 수정**, `begin_stage` CoW 전환) |
| 123 | `src/NativeDataMutation.cpp` | **MOVE / FIX** | `src/dynamic_data/NativeDataMutation.cpp` (프리리스트 도입 후 `compound→compound` 로컬화) |
| 124 | `src/NativeSchema.cpp` | **MOVE / FIX** | `src/compatibility/NativeSchema.cpp` (**P2 `Bitset` `Boolean` 홀더 정책 통일**, `dynamic_data` 분리) |
| 125 | `src/SampleStorageAllocator.cpp` | **MERGE** | `src/dynamic_data/NativeDataCore.cpp`에 병합 (22줄 PMR 구현) |
| 126 | `src/TypedBlock.cpp` | **MOVE / IMPROVE** | `src/dynamic_data/TypedBlock.cpp` (**P2 `Enum` 이진 탐색 최적화**) |
| 127 | `src/ValueLayout.cpp` | **MOVE** | `src/type_model/ValueLayout.cpp` |
| 128–129 | `frontend/xml/{ScopedIntegerConstants.hpp,XmlTypeSource.cpp}` | **KEEP / IMPROVE** | `frontend/xml/` 유지 (Annex A 누락 보강) |

### 7.4 CDR 어댑터·와이어·TypeSupport (39개 — `adapters/dds_cdr/`)

| # | 파일 경로 (`adapters/dds_cdr/...`) | 판정 | 목표 위치 / 핵심 조치 |
| :-: | :--- | :-: | :--- |
| 130–133 | `BooleanArrayXcdr2.hpp`, `BooleanSequenceXcdr2.hpp`, `Int32ArrayXcdr2.hpp`, `Int32SequenceXcdr2.hpp` | **REMOVE** | 7~8줄 1-line `using` 별칭 삭제 |
| 134–135 | `PrimitiveArrayXcdr2.hpp`, `PrimitiveSequenceXcdr2.hpp` | **MERGE / FIX** | `serialization/static/PrimitiveCollectionCodec.hpp` (**P1 `octet`/`boolean` 분리·스칼라 일반화**, **P2 소형 스택 후보·`overlaps` 공용화·구형 미예산 경로 제거**) |
| 136–137 | `StaticScalarCodec.hpp`, `StaticTextCodec.hpp` | **MOVE / MERGE** | `serialization/static/StaticScalarCodec.hpp` (`float`/`double` print 추가) |
| 138 | `StaticFinalStructCodec.hpp` | **MOVE / IMPROVE** | `serialization/static/StaticAggregateCodec.hpp` (소형 스택 후보, `APPENDABLE` tail-skip 확장) |
| 139 | `StaticTypeSupport.hpp` | **MOVE / FIX** | `serialization/static/StaticTypeSupport.hpp` (**P1 `octet` vs `boolean` 분리** 및 스칼라 컬렉션 일반화) |
| 140 | `FixedScalarKeyWriter.hpp` | **MERGE** | `serialization/static/StaticScalarCodec.hpp` |
| 141 | `ScalarPrint.hpp` | **MOVE / IMPROVE** | `common/DiagnosticPrint.hpp` |
| 142–144 | `DynamicCodec.hpp`, `DynamicCodec.cpp`, `DynamicDecode.cpp` | **SPLIT / FIX** | `serialization/dynamic/{DynamicCodec.hpp,DynamicEncode.cpp,DynamicDecode.cpp}` (**P0/P1 단일 `WirePlan` + 진화 디코딩**) |
| 145 | `CanonicalKeyProjection.hpp` | **MOVE / FIX** | `serialization/dynamic/CanonicalKeyProjection.hpp` (**P1 일반 `KeyHash`**) |
| 146–149 | `DynamicTypeSupport.{hpp,cpp}`, `DynamicExecutionTypeSupport.hpp`, `BuiltinExecutionTypeSupport.hpp` | **MOVE / REMOVE / MERGE** | `serialization/dynamic/DynamicTypeSupport.{hpp,cpp}` (`DynamicExecution*` 3줄 삭제, `Builtin*` 10줄 통합) |
| 150 | `PsmDynamicCodec.hpp` | **SPLIT (P1)** | `binding/TraditionalDynamicCodec.hpp` + `binding/ModernDynamicCodec.hpp` (이중 PSM 동시 include 해소) |
| 151–153 | `ScalarTypeSupportConversion.hpp`, `TextTypeSupportConversion.hpp`, `CollectionTypeSupportConversion.hpp` | **MERGE** | `serialization/StaticDynamicConversion.hpp` |
| 154 | `StructureTypeSupportConversion.hpp` | **MOVE / IMPROVE** | `serialization/StructureConversion.hpp` (`StaticArrayField` 지원, 소형 스택 후보) |
| 155–160 | `CompleteXcdr2Wire.hpp`, `CompleteXcdr2.hpp`, `MinimalXcdr2Wire.hpp`, `MinimalXcdr2.hpp`, `TypeIdentifierWireExtent.hpp`, `TypeObjectWire.cpp` | **SPLIT / MERGE / EXPAND** | `type_object/wire/{CompleteXcdr2Wire.hpp,MinimalXcdr2Wire.hpp}` + `src/type_object/TypeObjectWire.cpp` (**P1 `verify_closure` Minimal/SCC 확장**) |
| 161–162 | `OrdinaryWireEvidence.hpp`, `OrdinaryLeafIdentifierMapping.hpp` | **MERGE** | `type_object/TypeIdentityEvidence.hpp` |
| 163–164 | `OrdinaryTypeInformation.{hpp,cpp}` | **MOVE / FIX** | `discovery/TypeInformationWire.{hpp,cpp}` (중복 재인코드 제거) |
| 165 | `TypeDiscoveryXcdr2.hpp` | **SPLIT / TRIM** | `discovery/TypeDiscoveryXcdr2.hpp` + `src/discovery/TypeDiscoveryXcdr2.cpp` (**P1/P2 90KB 병행 엔진 통합·축소**) |
| 166 | `VerifiedTypeImport.cpp` | **MOVE** | `src/type_object/VerifiedTypeImport.cpp` (SCC 지원 보강) |
| 167 | `VerifiedBindingImport.cpp` | **KEEP / MOVE** | `src/binding_full/VerifiedBindingImport.cpp` (아카이브 링크 경계 분리 목적 유지) |
| 168 | `include/dds/xtypes/extensions/CompleteTypeObjectBinding.hpp` | **KEEP** | `include/dds/xtypes/extensions/` opt-in 확장 유지 |

---

## 8. 메모리·성능·유지보수성 및 이중 PSM 요약

1. **메모리·할당 핫스팟 (정적 분석 — 실측 `NOT MEASURED`):**
   - `NativeData` tombstone 영구 누적 (**P0**): 장기 재사용 구독자에서 메모리 무한 증가.
   - `StagedWrite` 전체 페이로드 복제 (**P1**) 및 `StaticFinalStructCodec`/`StructureTypeSupportConversion`/`PrimitiveArrayCodec` 매 호출 힙 할당·0-초기화 (**P2**).
   - `NativeData::equal_payload()`가 읽기 전용 작업 큐를 샘플 저장소 `left.account`에서 할당 (**P1**).
   - `DynamicTypeMember::current()` 쿼리당 전체 `build()` 및 `TypeGraphDraft` 편집당 $O(N^2)$ 복사 (**P1**), `TypedBlock` `Enum` 선형 스캔 (**P2**).
2. **이중 PSM 독립성:**
   - 공개 헤더 간 직접 교차 include는 **0건**으로 우수함.
   - 단, ① `adapters/dds_cdr/PsmDynamicCodec.hpp`가 두 PSM을 동시 include(**P1**), ② `dynamic_type` 오염으로 type-only 소비자에게 파서·DAT 강제 전이(**P1**), ③ 설치 시 내부 `detail/` 46~58개 헤더 대량 노출(**P2**)을 반드시 해소해야 함.

---

## 9. 권장 목표 아키텍처 및 적정 파일 수

### 9.1 권장 12개 빌드 모듈 관계도 (8 코어 + 4 선택 확장, 단일 배포 아카이브 `libdds_xtypes.a`)

```mermaid
graph LR
  CDR["external: pinned dds-cdr"]

  COM["1. xtypes_common<br/>(Budget, Profile, Types, MD5, TypeSupport 계약)"]
  MDL["2. xtypes_type_model<br/>(TypeGraph, TypeArena, Metadata, TypeRef, View, ValueLayout, Builder)"]
  DTO["3a. xtypes_type_object_dto<br/>(Annex B DTO Leaf)"]
  TOW["3b. xtypes_type_object_wire<br/>(Wire Leaf: XCDR2 + Evidence)"]
  TOBJ["3c. xtypes_type_object<br/>(Projection + Import)"]
  COMP["4. xtypes_compatibility<br/>(WireSchema + NativeSchema + 단일 Assignability + Conversion)"]
  DAT["5. xtypes_dynamic_data<br/>(TypedBlock, NativeData, Loan, Stage)"]
  STAT["6. xtypes_serialization_static<br/>(Static Leaf: DAT/Model 완전 비의존)"]
  DYN["7. xtypes_serialization_dynamic<br/>(IR, 단일 WirePlan, KeyHash, DynamicTypeSupport)"]
  DISC["8. xtypes_discovery<br/>(TypeLookupStore, TypeRegistry, EndpointMatch)"]

  FRONT["9. xtypes_frontend (선택)<br/>(Scope, SPI, IDL + 별도 XML/libxml2 타깃)"]
  BCOM["10a. xtypes_binding_common<br/>(Descriptor, Facade, BindingDataReference)"]
  TRAD["10b. xtypes_binding_traditional (선택)<br/>(독립 Annex C API + TraditionalDynamicCodec)"]
  MOD["10c. xtypes_binding_modern (선택)<br/>(독립 PSM 2012 API + ModernDynamicCodec)"]
  INT["11. xtypes_interop (선택)<br/>(BindingInterop + VerifiedCompleteType + FullBindingContext)"]

  MDL --> COM
  DTO --> COM
  TOW --> DTO & CDR
  TOBJ --> TOW & MDL
  COMP --> COM & MDL & TOW
  DAT --> COM & MDL
  STAT --> COM & CDR
  DYN --> COM & COMP & DAT & CDR
  DISC --> COM & TOBJ & COMP & TOW

  FRONT --> MDL
  BCOM --> MDL & DAT
  TRAD --> BCOM
  MOD --> BCOM
  INT --> TRAD & MOD & TOBJ & FRONT
```

### 9.2 적정 파일 수 산출 (Before vs After)

| 지표 | 현행 R2.3 (`0f0ae35a`) | 권장 목표 구조 | 변화 및 효과 |
| :--- | :-: | :-: | :--- |
| **관리 모듈 / 빌드 타깃** | 42 계약 / 22 CMake / 11 그룹 / 3 별도 | **11 관리 그룹 / 12 빌드 타깃** (+외부 `dds-cdr`) | 3중 모듈 분류 해소, 빌드 타깃 약 **48% 축소** |
| **제품 HPP 파일 수** | **143개** (85.1%) | **78 ~ 84개** (~65%) | 초소형 포워딩·중복·미세 분할 헤더 **~60개 감축** |
| **제품 CPP 파일 수** | **25개** (14.9%) | **40 ~ 44개** (~35%) | 10개 초대형 헤더(43~104KB) 비템플릿 `.cpp` 이관 |
| **총 제품 파일 수** | **168개** | **118 ~ 128개** | 총 파일 수 **~25~30% 감소** (Fast DDS XTypes + Modern PSM 규모에 부합) |

---

## 10. 수정 우선순위 및 실행 로드맵

### Phase 1: 008 종료 전 즉시 수정 및 정리 (`AR-008-EXIT` 필수 조건)
1. **[AR-P0-04]** `src/IdlTypeParser.cpp::parse_type()`에 `int16`, `uint16`, `int32`, `uint32`, `int64`, `uint64` 추가.
2. **[AR-P0-05]** `src/NativeData.cpp`의 `replace_root_record` tombstone 승계 제거 및 generation-tagged freelist 도입.
3. **[AR-P1-10]** `adapters/dds_cdr/PsmDynamicCodec.hpp`를 `TraditionalDynamicCodec.hpp`와 `ModernDynamicCodec.hpp`로 분리.
4. **[AR-P1-13]** `src/NativeDataAccess.cpp::equal_payload()`에 구조적 타입 동등성 폴백 추가 및 작업 큐 할당자를 `WorkResource(budget)`로 변경.
5. **[AR-P1-04]** `src/BindingModel.cpp`의 `DynamicTypeMember::current()`에서 `core_->build()` 제거 (`DraftMemberHandle` 직접 조회).
6. **[AR-P1-05]** `cmake/XTypesModules.cmake` 경계 오염 3건 정리 (`WireSchema`/`WireAssignability`/`NativeSchema`→`compatibility`, `ValueLayout`→하위 공용, `FullBindingContext` 분리).
7. **[AR-P1-07, P2-02, P2-12]** `BindingMapping` 미사용 퍼사드·1-줄 래퍼 5개·`key_layout` 삭제, `UnionType::make()` `choose_id` 수정, `Bitset` 1비트 `Kind::Boolean` 홀더 정책 일원화.

### Phase 2: 009b 이후 핵심 표준 기능 완성 (계약-코드 1:1 동기화)
1. **[AR-P0-03]** `TOBJ_PROJECT` (`TypeRef` → `Complete/Minimal TypeObject` + SCC + `TypeInformation`) 구현.
2. **[AR-P0-02, P1-02]** `DynamicCodec` 단일 `WirePlan` 통합 + `APPENDABLE` tail-skip + `ConversionPlan` 이종 스키마 디코딩 + `@try_construct`/`@external`/`Bitset` XCDR 지원.
3. **[AR-P1-11, P2-08]** `StaticTypeSupport`·`Primitive*Codec`의 `sequence<octet>` vs `sequence<boolean>` 분리 및 스칼라 컬렉션 일반화, 소형 스택 후보 적용, `APPENDABLE` tail-skip 지원.
4. **[AR-P1-12, P2-04]** `verify_closure` / `VerifiedTypeEvidence`를 `Minimal`+`SCC`까지 완성하고 `TypeDiscoveryXcdr2.hpp` 90 KB 병행 엔진 통합·`.cpp` 분리.
5. **[AR-P1-01, P1-03, P1-06, P1-08]** `MinimalAssignability` 제거(`WireAssignability` 단일화), `StagedWrite` CoW 전환, Traditional/Modern `DynamicData` 복합타입 완성, `CanonicalKeyProjection` 일반화.
6. **[AR-P0-01, P2-01, P2-03, P2-05]** R2.3 계약-코드 최종 동기화, 과잉 provenance 단순화, `UnionSpec::base` 제거, 초대형 `.hpp` 10개 `.cpp` 분리.

### Phase 3: WP13 / WP14 실행 검증 게이트 (`G1` ~ `G7`)
- **G1 (빌드·격리):** Linux(GCC/Clang) + Windows(MSVC) `-Wall -Wextra -Werror` / `/W4 /WX` 경고 0건, Static Leaf·Wire Leaf·Traditional 단독·Modern 단독·XML OFF 링크 맵 검증.
- **G3/G4 (안전성·성능):** ASan/UBSan/LSan/TSan, 장기 샘플 재사용(10,000회 `deserialize`/`resize`) 메모리 비증가 검증, 64 KiB / 1 MiB / 10 MiB+ 벤치마크 및 OOM 주입 시험.
- **G5/G6 (표준·상호운용):** XCDR1/2 LE/BE 골든 바이트, §7.6.8 KeyHash 골든, Fast DDS 3.x / OpenDDS 3.34 / Cyclone DDS와의 실제 TypeObject/TypeInformation/샘플 교차 직렬화 시험.