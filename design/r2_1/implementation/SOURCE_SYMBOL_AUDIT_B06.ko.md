# A14-B06 — TypeArena / TypeArenaBuilder / TypeObject DTO audit

부모 `bd350558d1f599fda7ff22ece514487c9a569630`. 2/2 current body/blob match (신규 1, 변경 1). [심볼 장부](SOURCE_SYMBOL_AUDIT_B06.tsv) 451 manual declaration records (ENUM 2, STRUCT 66, FIELD 303, METHOD 63, ALIAS 10, FREE_FUNCTION 2, FREE_FUNCTION_TEMPLATE 1, CLASS 2, LOCAL_STRUCT 2). 명시 overload/특수 멤버/enum 포함; forward/friend/lambda/implicit special members 제외. local DFS Frame은 LOCAL_STRUCT로 별도 표시. prior class 21 current match, DTO 이동 47 historical rows ([이동 근거](SOURCE_DTO_MOVES_B06.tsv)); 기존 위치 헤더의 DTO include와 중복 선언 부재를 확인했으나 해당 헤더의 전체 함수 감사는 아직 미완료.

## 기존 발행 엔진 유지
- TypeArena immutable TypeSpec + TypeGraph + effective Union/Bitset/key caches. TypeArenaBuilder reserve는 graph 실패 시 payload pop; define_node_impl은 로컬 descriptor/metadata budget/ordered dependency witness 검증 후 graph define + nothrow TypeSpec move, counters commit. freeze는 graph inline cycle 및 induced nonaggregate cycle 거절, inheritance/key/default/map/union/annotation/bitset 검증, descriptor clone 후 immutable arena 발행. 별도 TypeArena 또는 별도 publish engine 생성 금지.
- TypeSpec 12 native descriptor kinds, AnnotationSpec metadata root. AnnotationParameter는 copy candidate/clone path, representation_mask_parameter는 지정된 builtin signature 예외. AnnotationConstant의 domain/default 검증 재사용.
- Map key는 현재 alias-resolved StringSpec 또는 integer primitive만 허용. key shape는 Map/Bitset 및 selected optional 거절. 이는 현 구현의 지원 범위이며 전체 OMG 지원 판정 아님. S07/S08 및 profile review 전 확대 금지.
- key_projection_status는 structural diagnostic이지 canonical KeyHolder maximum size proof가 아님. union effective base-first order/branch IDs와 default selection 보존. ArraySpec::array_extent overflow는 storage planning 한계, metadata representability와 분리.
- local validation_steps, graph limit, logical metadata item/name bytes의 scope가 다르며 aggregate OperationBudget/RSS bound 주장 금지. Builder graph/model header 분리 필요성은 actual include dependency에서 확인 후 최소 변경.

## DTO 분리 이미 존재
- TypeObjectDto.hpp는 Complete/Minimal hash domains, SCC member identifiers, plain collections, applied annotations 및 10+10 DTO variants의 선언 위치. TypeArena/TypeRef include 없이 AnnotationValue/MemberId에 의존. DTO를 native authority로 취급하지 않음.
- CompleteToMinimal projection/import/compatibility는 별도 기존 헤더. 기존 source witness (EnumeratedProjection, unbased_extent, explicit_default, declaration_order)는 wire에 없는 의미이므로 hash로 진위를 인증한다고 주장 금지. TypeIdentifier plain Map children element/key order와 native MapSpec dependency key/element 순서를 혼동하지 않음.
- EquivalenceHash helper는 caller-supplied byte range의 MD5 first 14 bytes만 계산. Complete/Minimal domain, canonical body validation, dependency reachability, SCC group/member proof는 별도 유지.
- 기존 Complete/Minimal DTO 47 historical rows는 TypeObjectDto로 이동되었으며 재구현하거나 중복 클래스 수로 합산 금지. DTO optional presence/edition discriminants, source witness scope 및 compatibility evidence는 B04 잔여와 연결.

## 잔여
A14 44/47; 신규 0 + 변경 3 (TypeGraphDraft, MinimalTypeObject, TypeObjectImport). 다음 3개 대형 헤더의 실제 method/body audit; 이후 active diagram/index와 original review trace/G1–G7. 제품/Core/CMake 불변, compile/test/CI 없음. D1 NO-GO; public ABI 및 표준 미결 유지.
