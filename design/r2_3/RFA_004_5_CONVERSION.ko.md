# RFA-004-5 NativeSchema / NativeConversionPlan / NativeConversion (2026-12-15)

기준 004-4 `423a5a3d2a61bf5493753bdc249ee7116746e84d`, 004-5a `129908d7d0a614713c389960772297f8157dcd29` DCR-412, 004-5b DCR-413.

## 물리 배치
- NativeSchema (5): 검증된 TypeRef/ValueLayout → WireSchema projection. NativeSchema::from_layout는 layout node 번호를 보존. 선언의 non_serialized 멤버 제외, 원본 metadata/flags/key/default evidence 유지.
- NativeConversionPlan (3): WireAssignability의 target<-source relation을 재사용, 정확한 layout snapshot과 immutable flat plan 저장.
- NativeConversion (2): 기존 source ConstBoundAccess, target StagedWrite 및 commit_checked 재사용. UTF trim 및 try_construct 처리, 오류 시 abort/기존 값 유지.
- 10 비템플릿 함수 본문 및 qualified signature를 004-5a 원격에서 원문과 문자열 재대조 완료. 004-5b는 별도 plan 수정. 기존 plan handle의 작은 accessors와 State는 HPP 유지.
- 기존 xtypes_dat_objects에 3 CPP 추가. 승인 COMP_NATIVE의 장기 ConversionPlan과 현재 제한된 NativeConversionPlan을 동일 완성 범위로 간주하지 않는다.

## 실제 발견한 결함 및 수정
WireAssignability::extensible_structure는 APPENDABLE 공통 prefix와 MUTABLE ID 대응을 처리하며, 공통 멤버가 있고 금지되는 key/MU 손실 등이 없다면 개수/순서 차이에도 Assignable일 수 있다. 이전 NativeConversionPlan::make는 reader.members.size()만큼 writer.members[i]를 접근하여 reader가 더 크면 범위 초과, source가 더 크면 미지원 skip을 암묵 허용, 같은 개수라도 MUTABLE 순서가 다르면 잘못된 값/종류 매핑이 가능했다.
- 기존 flat Copy/CheckStringLength 실행 범위의 count 차이 및 missing serialized ID를 Unsupported로 명시. MissingTarget/SkipSource/Promote/Recurse 등 새 기능을 임의 구현하지 않음.
- ValueLayout::resolve_structure_member의 기존 budget-aware MemberId 역색인, structure_member_declaration의 원본 선언과 layout slot.child를 사용. NativeSchema가 보존한 node 번호에서 양쪽 leaf alias를 해소하고 wire_leaf_assignment의 exact kind 조건 확인. 별도 member map/선형 검색/저장 클래스 없음.
- source의 non_serialized/optional/external 멤버를 실행 계획으로 승인하지 않음. target의 non_serialized local 값은 기존 staged copy에 남음. 같은 ID 집합의 MUTABLE reorder를 올바르게 연결, 기존 plan은 성공 시에만 발행.
- 원격 native_data_test에 양의 wire relation fixture, MUTABLE reorder + nonserialized target, APPENDABLE 양방향 unequal count, equal-count different ID, failed plan retention, foreign snapshot 및 기존 bound 보존 fixture 추가. 기존 String8 discard/default/trim 및 실패 원자성 시험 유지. 미실행.
- WireAssignability 자체의 판정, DYN/GEN/IR, Core, public PSM API 변경 없음. Enum/Bitmask/Union/collection/recursive/default missing/skip 등의 일반 변환, policy/context/encoding/strong relation 및 표준 검증은 WP06의 별도 미완료 범위. Wire assignability positive와 실행 가능성은 다르다.

## 최종 상태
제품 151개 예정(142 HPP+9 CPP), 내부 16 모듈 93 HPP+8 CPP=101, dynamic_data 10 HPP+8 CPP=18. 최종 원격 tree 재확인. WP06 책임 3개가 현재 physical dynamic_data manifest에 포함되는 상태는 유지, 최종 WP/packaging 재정렬은 004-6/후속 승인 범위.
configure/build/compile/link/test/install/CI/benchmark 미실행, 독립 리뷰 PENDING, WP13/WP14/G1~G7 OPEN. 계정 사용량 직접 조회 불가. canonical/main/DynamicType/pinned Core 불변. 다음 004-6 단일 제품 라이브러리 link/install/update 및 static isolation, 004-7 전체 DAT 감사.
