# A14-B05 — annotation/metadata, TypeRef, equality and view/layout audit

부모 `516f56d497507585b12ec4ce7fc883dfb03a5b0b`. 6/6 current body/blob match (신규 2, 변경 4). [심볼 장부](SOURCE_SYMBOL_AUDIT_B05.tsv) 250 manual declaration records (ALIAS 8, FREE_FUNCTION 7, STRUCT 10, METHOD 160, CLASS 12, FIELD 53), prior class 20 rows current body match. 명시 overload/deleted 포함, forward/friend/lambda/implicit special members 제외. 전체 AST/ABI/실행 검증 아님.

## 기존 구현 및 보존 경계
- AnnotationValue는 resolved constant variant이며 IDL 표현식/Annex B wire tag가 아니다. binary128은 canonical bits. clone_annotation_value는 held alternative 직접 구성, 기존 bad_alloc 대응 보존. AnnotationScalarConstant의 scalar/domain/UTF validation 재사용; Int8/UInt8 native support와 1.3 wire annotation admission 분리. validate_string의 non-String8 분기는 String16 caller contract에 의존, unsupported kind 명시 거절 여부 후속 audit. work charge는 local logical allowance.
- CollectionDeclarationIdentity는 동일 arena의 collection node 이름만 별도 sparse map으로 보존. DeclarationMetadata는 custom/default/range/usage/builtin/collections의 immutable composition root, arena provenance와 annotation order 및 default/range consistency 검증. 별도 모델/sidecar duplication 금지.
- TypeRef는 same_node(arena+node), same_snapshot(+metadata), ResolvedTypeComparison의 deep declaration equality와 별개. borrowed spec/name/annotation views는 rvalue 삭제, related()는 snapshot 보존. TypeIdentifier hash equivalence 또는 assignability와 혼용 금지. ResolvedTypeComparison은 pair worklist로 recursive graph를 비교하고 retained annotation origin/order/lexical/policy까지 포함; floating point bitwise 비교. compare 재호출은 seen/work clear만 하고 steps는 초기화하지 않음.
- AnnotationDescriptorCore는 shared immutable application, edit 후 swap. Attachment는 aliasing shared_ptr로 sidecar를 pin. set_parameter는 새 application을 만들며 기존 lexical/order/decoded origin을 그대로 보존한다고 주장할 수 없음; edit semantics를 공용 PSM 계약과 대조.
- TypeView/MemberView는 base-first 선언 순서, local declaring annotation site, optional member ID, 별도 union discriminator, immutable TypeRef. TypeDescriptorView implicit element kind는 public handle materialization과 구분. StructureSlotLayout은 optional도 dense slot 예약. MemberId, MemberIndex, SlotIndex, SampleIndex, FlatIndex 구분 유지.
- ArrayIndexLayout의 fixed flatten/coordinates와 VariableCollectionIndexLayout의 size/bound 재사용. StructureSampleIndexView는 caller가 준 visible slots 복사, sample authority/epoch가 아니다. 동일 schema 여부만 판정하므로 live stale detection은 DAT root revision/lease로 처리. Map append_index 금지.

## 추가 설계/검증
| ID | 남은 계약 | 처리 |
|---|---|---|
| B05-01 | TypeArena/metadata/header boundary | 다음 source audit에서 arena/builder 실제 선언 대조, 단일 immutable authority 유지 |
| B05-02 | PSM equality/identity mapping | snapshot/declaration/wire/assignability 네 계약을 분리한 상태에서 public mapping per-method 검증 |
| B05-03 | Attachment edit semantics 및 constant kind admission | retained metadata와 edit-derived value 구분, typed errors, edition-specific wire validation |
| B05-04 | layout의 slot/index와 live address | declaration layout VIEW, sample lifetime/epoch/address DAT; 공통 helper 재사용, owner 중복 금지 |
| B05-05 | local work 및 temporary allocation | shared OperationBudget and owner quota; current steps/count limits 및 exception behavior 보존, runtime parity 필요 |

제품/Core/CMake 불변; compile/test/CI 없음. D1 NO-GO. A14 42/47, 신규 1 + 변경 4 = 5. 다음 TypeArena, TypeGraphDraft, TypeObjectDto, MinimalTypeObject, TypeObjectImport. G1–G7, ABI, original review trace and active diagram synthesis pending.
