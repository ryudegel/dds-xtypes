# RFA-006d — SUP_CONVERT 변환 경계 (2026-12-16)

부모 `25b782de03e31f5c926d328e50bed513919d3f5f`, DCR-429 PENDING. PARTIAL / SOURCE_IMPLEMENTED_TESTS_NOT_RUN.

## 확인한 계약 및 구현
승인 SUP_CONVERT는 reviewed typed metadata, same semantic type bridge, private candidate/StaticPublishTraits 및 evolution 분리를 요구한다. Scalar/Collection/Text/Structure 실제 변환, NativeConversionPlan/NativeConversion, ValueLayout의 MemberId 역색인, TypeSupport owner 및 기존 시험을 대조했다. 기존 static support는 DAT 없이 격리하고 bridge만 NativeData에 의존한다.

## 반영
- ValueLayout::resolve_alias: Scalar check_root, Collection shape/element resolve, ValueLayout::resolve_structure_member 세 경로의 alias loop를 기존 ValueLayout.cpp에 통합. 정상 edge당 기존 debit 유지; empty Precondition, 범위 밖 InvalidArgument, 손상/순환 edge Error, 실패 index 미발행. 원본 선언까지 검증하는 Structure resolve_declared_node는 약화하거나 교체하지 않음.
- Structure select_child/map_field의 실제 MemberId lookup, LayoutMemberDeclaration, StructSpec 및 declaration index/id 검사를 공통 resolve_member에 이관. owner는 declaration.owner가 pin. 기존 select_child NotFound, map_field InvalidArgument 매핑, ext/key/optional/external/non_serialized 정책 유지. 기존 StagedWrite, ConstBoundAccess, typed 후보 publish 유지.
- Text는 get_text/set_text 및 static validate_text_profile/set_text_candidate 재사용, Collection은 기존 DAT block/sequence staging, Dynamic-Dynamic은 NativeConversionPlan/NativeConversion 재사용. 별도 schema/cache/codec/registry 없음. 변환 대상의 의미나 지원 범위 확대 없음. Scalar empty handle은 이전 null deref 대신 Precondition.
- value_layout_test에 alias 성공/예산 실패 index 보존/invalid/empty/resolved no-debit, native_dynamic_codec_test에 empty dynamic scalar 양방향 거부 fixture 추가. 기존 alias/rank/bounds/key/optional/path/rollback 시험 유지(미실행).

## 남은 범위
전체 SUP_CONVERT contract(StaticPublishTraits 전면 일치, 일반 생성 타입, evolution/try_construct/recursive collection 등), mapping cache 비용 검토, 전수 caller/AST/ABI 및 실측 OPEN. 단순 함수 공통화로 runtime 개선을 주장하지 않음. 제품 153(142 HPP/11 CPP) 유지. canonical/main/DynamicType/pinned Core 불변. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]; WP13/WP14/G1~G7 OPEN. 다음 RFA-006e registry.
