# DCR-012 — WireSchema, conversion graph 및 DAT 실행 경계 보강

기준 e67b0ea33ea4c9463081bb83bca361364d53d902. 설계 후보만 변경. D1 No-Go. G2/G3/G4/G5 대응.

## 상세 계약
- WireSchema::State: root와 노드 배열을 immutable snapshot으로 소유. validate_graph는 모든 참조의 범위, kind별 필수/금지 참조, root reachable closure, 중복 MemberId 및 case label, union default 최대 하나, bounds 및 bitfield 범위, alias-only cycle 금지를 검증한다. 허용 재귀는 유한 값 표현이 가능한 collection/optional 경로에 한정하고 표준 제약 추가 감사 필요. FullName/HashOnly/Absent 및 DefaultKnowledge를 합성하지 않는다. Unknown을 기본값 0으로 치환하지 않는다.
- ConversionPlan: source schema + target TypeRef + 정책 + root + ConversionNode graph를 immutable 소유. source/target 방향 불변. node pair 단위 예약 후 하위 참조를 연결하여 재귀 표현. 모든 nested_plan 참조의 범위 및 대상 pair 일치 검증 후 한 번 발행한다. Default는 source 부재, Discard는 target 부재로 표현(숫자 sentinel 금지). 필수 reader field의 Unknown default는 InsufficientInformation. 정책/타입 불일치 시 계획을 재사용하지 않는다.
- DAT: ValueLayout identity는 생성 snapshot마다 고유하며 공유 복사에서 동일. layout node/slot은 선언 주소, instance ID는 sample/transaction 소속이다. ConstBoundAccess의 root/child/collection/map/discriminator 경계는 DYN이 StorageState나 vector를 직접 접근하지 않도록 하는 읽기 계약. optional/활성 union branch 부재는 성공+nullopt, 잘못된 node/slot/owner는 Precondition. 읽기 revision이 바뀌면 접근 종료. 외부 동기화 요구.
- StagedWrite: root/prepare_child/clear_optional/prepare_collection/collection_child/prepare_map_entry/select_union은 candidate 내부에서만 유효. map 중복 key 처리 정책은 wire 검증 단계에서 확정, DAT public insert와 혼동 금지. transaction의 instance ID를 외부 NativeData 주소로 노출 금지. candidate의 전체 구성, quotas, bounds, required fields, 활성 loan, target revision을 검사 후 commit. commit에 실패하면 원래 target 유지. 실패한 staging은 abort하고 수명/예산을 새로 시작하지 않는다. 기존 target에 loan이 있으면 replace 금지. 별도 staging overload는 동일 owner/alias 금지 및 해당 staging의 변경 허용 범위를 명시해야 한다.
- WirePlan: branch_table은 BranchTable 배열 인덱스. labels/default/no_match_exit 모두 명시; default 최대 1. child_entry/next/failure_exit는 instruction graph의 유효 인덱스 또는 별도 종료 규약이 필요한 값(종료 opcode 추가 및 실행 규칙은 다음 결정). length_code는 LC 적용 opcode에서만 해석. 최대 wire size와 key maximum은 profile 및 projection별 계산; 유한/무한/정보 부족을 분리. CDR byte 알고리즘을 다시 구현하지 않는다.
- DynamicEncoder/Decoder: plan/layout/slot binding immutable. Decoder만 source(writer) plan→target(reader) layout conversion graph 허용. bind에서 모든 접근 위치를 검증하며 샘플별 mutable state는 각 operation의 local cursor/transaction에 보관. SlotBinding의 address는 선언 주소이지 instance handle이 아니다. 동일 IR node가 여러 member 경로에 등장하는 경우 instruction별 layout mapping 충돌 검증; 재귀 shared entry는 호출 frame별 binding context를 추가해야 하므로 아직 완결 아님. 실행 중 단일 OperationBudget과 depth guard 유지.
- DynamicTypeSupport: TypeRef와 layout/codec/key/type-information snapshot을 같은 타입 증거로 조립. create_sample에 DataAccessLimits를 명시 전달. create 실패 시 partial support 발행 금지. TypeInformation closure와 profile별 support factory 검증은 잔여.

## Annex B 기계 판독 IDL 직접 대조
- 공식 1.3 IDL의 MemberFlagMinimalMask=0x003f. bit 2 IS_EXTERNAL 포함, bit 6 IS_DEFAULT 제외; 주석은 T1/T2/O/M/K/D 선택으로 서술해 충돌. TypeFlagMinimalMask=0x0007. S04는 numeric IDL vs 주석/본문을 구분하여 양쪽 canonical fixture로 검증하기 전 채택 확정 금지. 기존 1.3 wire 동작 임의 변경 금지.
- AnnotationParameterValue switch의 명시 Int8/UInt8 case 없음 및 extension default; known primitive ID를 unknown extension으로 처리하지 않도록 discriminator별 payload legality 필요. AppliedBuiltinMemberAnnotations 순서 unit/min/max/hash_id, optional fields, annotation sequence ordering 규칙 확인. TypeInformation mutable member IDs 0x1001/0x1002. Complete/Minimal union extension 처리와 top-level TypeObject union의 허용 discriminator 구별. S06/S09 잔여.
- 원문: https://www.omg.org/spec/DDS-XTypes/1.3/ (normative machine-readable files). 정확한 canonical bytes 및 profile 선택은 구현 전 설계 리뷰에서 판단.

## 검증 범위
manifest 및 5개 설계 헤더 동기화, DAG/closure 재검사. 제품 소스/컴파일/실행 없음. 모든 G1~G7 미결 유지. 전체 다이어그램은 사용자 지시대로 상세 설계 완료 뒤 한 번 재생성. 특히 exact PSM/ABI, per-class migration, original review disposition, wire instruction termination/recursive binding 및 표준 결정 등록부 미결은 D1 blocker.
