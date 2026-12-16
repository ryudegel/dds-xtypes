# RFA-008o4 — NativeData / TypeGraphDraft / Dynamic decoder 구조 재배치

기준 `7107a3387690371fef8bfe6b73fc9c17cdc2384c`, DCR-480~482 PENDING. FSR-001/005/006/008 적용. 기존 DCR-479 wire leaf 격리 수정 보존. 사용자 008 전체 진행 지시로 세 구조 영역을 한 배치에 실제 변경했다.

## 실제 소스
- DAT: NativeData::same_handle~write_handle 13개, equal_atom/equal_scalar_variant/equal_text 3개 template 및 equal_block/equal_payload 2개를 기존 NativeDataAccess.cpp에 이동. 동일 권한/선택자/비교 read 책임, 기존 budget 및 binary128/NaN/signed-zero 처리 그대로. NativeDataMutation.cpp는 union_branch_for~read_discriminator 10개, resize_elements/resize_instance 2개. 구조 변경 및 동일 owner candidate/journal 책임. NativeData.hpp/state 변경 없음. 기존 core의 init_block_value/write_field_text 등 private template를 쓰는 clone/map/clear 경로는 무리하게 분리하지 않았다. 5 source segment byte-identical, remaining core CPP template crossing lexical 0.
- TypeGraphDraft: import_type, import_into, without_aggregate_member, without_aggregate_annotation, build_many, build_many_with_budget, publish, build_many_impl, build_filtered, build_snapshot, copy_metadata 11개 본문 동일. PublicationWork/PublicationFailure private nested definition을 CPP로, independent_sidecar를 anonymous namespace로 이동. template edit paths/state/owner/default args는 HPP 유지. 기존 type_builder 모듈이 cpp owner가 되며 기존 split runtime 생성 loop에 추가. binding_model split runtime은 type_builder를 직접 링크한다. product/preview 기존 xtypes_binding_objects에 포함, 새 설치 archive 없음. type_builder header closure 및 기존 module DAG 불변. 기존 header-only 직접 소비자는 이제 해당 runtime을 링크해야 함; 외부 ABI/link/install 검증 OPEN.
- DYN: GraphReader/DynamicDecoder 21개 정의 연속 segment 그대로 DynamicDecode.cpp. 기존 WirePlan, PrimitiveScalarCodec, NativeData stage/seal 및 rollback, pinned Core 재사용. 기존 xtypes_wire_core에 1회 등록. DynamicCodec.cpp의 plan/size/key/encode 책임 유지, decode CPP는 CanonicalKeyProjection 의존 없음. 별도 엔진/target 없음.
- 세 CPP 추가는 분리 정당성(권한/변경 책임, builder compiled boundary, wire reader/writer)을 위한 것. 기존 template/inline helpers를 무근거로 복제하거나 외부 detail HPP 생성하지 않았다.

| 파일 | 전 | 후 |
|---|---:|---:|
| NativeData.cpp | 4537 | 3740 |
| NativeDataAccess.cpp | 1146 | 1573 |
| NativeDataMutation.cpp | 0 | 378 |
| TypeGraphDraft.hpp | 1845 | 1256 |
| TypeGraphDraft.cpp | 0 | 631 |
| DynamicCodec.cpp | 1471 | 1090 |
| DynamicDecode.cpp | 0 | 387 |

## 정적 확인 및 제한
30 DAT 정의(3 template 포함), 11 draft 비템플릿 정의 및 21 decoder 정의 총 62 이관 항목. 기존 body 비교/segment 비교 통과. 163 제품 SHA/UTF8 bytes 일치, 344 project direct include edges, 109 manifest 단일 owner(93 detail/16 src), module reachability/cycle/static 및 wire staged include closure 이탈 0. 기존 20/21 allowlist 유지. 실제 configure/compile/link/install/test/CI/benchmark 금지 유지; split/product install/link/ABI 및 외부 caller, 독립 리뷰 OPEN. 줄 수는 비용/성능 실측 아님.
008 전체 PARTIAL. 이후 대형 파일·64 소형 HPP 개별 책임, 공통 parser diagnostic, full FRONT_SPI peak/PSM composition 및 외부 caller/표준 의미, NativeData core 3740줄 등 잔여 최적화/감사. 009b HOLD, canonical/pinned Core/main/DynamicType/009a 기능 불변.
