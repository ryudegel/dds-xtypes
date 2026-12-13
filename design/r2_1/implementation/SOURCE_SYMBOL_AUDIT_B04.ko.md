# A14-B04 — TypeObject wire / identity / fixed KeyHash 소스 감사

부모 `d9412b247501359d04cb7034fe8ec1324127fd5b`. 9/9 current body 및 blob 일치 (신규 인벤토리 6, 변경 3). [심볼 장부](SOURCE_SYMBOL_AUDIT_B04.tsv) 187 수동 declaration records (CLASS 7, FIELD 20, METHOD 146, CLASS_TEMPLATE 1, STRUCT 3, ALIAS 9, FREE_FUNCTION 1). 명시 overload 및 삭제 선언 포함; forward/friend/lambda/implicit special member 제외. 클래스 3개 historical record 현재 body와 대조; historical MinimalXcdr2::DecodedIdentifier는 MinimalXcdr2Wire::DecodedIdentifier로 이동된 증거 별도 추적. 전체 AST/ABI/실행 검증 아님.

## 실제 코드 경계와 재사용
- CompleteXcdr2Wire -> MinimalXcdr2Wire (private friend access): 공유 Core scalar, DHEADER, identifier, sequence framing, annotation primitive codec. Canonical XCDR2 LE body (encapsulation 없음). Complete standalone identifier는 SCC 참조 허용, ordinary object encode는 SCC identifier 거절. CompleteXcdr2 native wrapper는 동일 byte/hash 확인 후 CompleteObjectImport로 TypeRef 발행; named collection opt-in, witnessed DTO wire 대조는 source authenticity 증명이 아님.
- MinimalXcdr2Wire: ordinary hash closure 및 canonical byte 검증, SCC ordered group hash 계산(자기 참조 hash zero substitution)과 resolved receive(삽입 후 검증/예외 rollback). FQN 정규 순서를 Minimal만으로 보장하지 않음. check_equivalence는 SCC에서 Indeterminate; nested assignability는 ordinary closure verified 조건에 의존. MinimalXcdr2 native wrapper의 closed projection도 Complete hash provenance를 보증하지 않음.
- OrdinaryWireEvidence: immutable-interface root DTO/hash 및 reachable dependency body extents; source witness/semantic native proof 아님. OrdinaryLeafIdentifierMapping은 두 closure-free roots의 projection canonical bytes 일치에서만 mapping 발급. Full graph/recursive closure mapping 신규 계약 필요.
- TypeIdentifierWireExtent: 호출자가 넘긴 nonzero extent를 검사하고 exact decoder 사용. 자체 prefix extent 발견, stream framing 또는 automatic consumed 계산 아님.
- FixedScalarKeyHash -> FixedScalarKeyWriter -> Core: Boolean/Int32 fixed layout의 exact size를 계산, exact snapshot dense slot read, PLAIN_CDR2 BE canonical values, finish_key_hash. Writer 자체는 순서/shape proof를 검증하지 않으며 호출자 계약. Static runtime이 DynamicData adapter에 의존하지 않도록 existing writer 유지. General projected KeyHolder bound, nested/collection and variable sized keys는 별도.

## 추가 설계/검증 대상
| ID | 현 구현의 범위/제약 | 후속 처리 |
|---|---|---|
| B04-01 | wire/native 분리 이미 존재하나 wire leaf가 MinimalTypeObject.hpp의 validator/projection/compatibility에 의존 | DTO/검사/compatibility 역할 분리 시 기존 알고리즘 보존, 순환 의존성 금지; 실제 source boundary audit |
| B04-02 | canonical decode 재인코딩, phase마다 복사된 steps 및 양쪽 independent bytes, Core local budget | 기존 ResourceFailureContract의 shared OperationBudget reservation 적용, aggregate peak/typed status/edition guard; 현 코드에서 전수 제한 보장 주장 금지 |
| B04-03 | SCC 부분 경로 및 leaf-only mapping | S09 미해결 유지; ordered group vs member measured extent, actual source provenance/closure and canonical order, general SCC advertisement 미지원 |
| B04-04 | fixed key path는 정확한 고정 size 및 caller canonical order 전제 | S07 proof 및 maximum projected size, generic shared plan, direct/MD5 branch fixture 및 static/dynamic parity; 기존 oracle 삭제 금지 |
| B04-05 | Complete annotation tag guard는 Int8/UInt8 reject; shared Minimal annotation reader/writer 내부에는 해당 arm 존재 | Minimal validator의 실제 admission 규칙 후속 확인, edition profile/fixture로 판정. 내부 arm 존재만으로 표준 위반 또는 공개 지원 결론 금지 |
| B04-06 | prefix extent는 외부에서 지정; exact decoding은 frame 끝 검사 | exact/prefix semantics 유지, transport extent/body extent 구별 및 status/consumed failure contract |
| B04-07 | Complete verify_dependencies는 supplied catalog 전부 hash; ordinary evidence는 reachable only; native root 의미 검증 별도 | evidence scope 명시, unrelated catalog policy 및 root semantic publication 분리 |

S01–S16 기존 판정 변경 없음. 표준 적합성 확정 또는 신규 wire representation 승인 아님. 제품/Core/CMake 변경/컴파일/시험/CI 없음. D1 NO-GO 유지. A14 36/47, 잔여 신규 3 + 변경 8 = 11. 다음 AnnotationValue, CollectionDeclarationIdentity, DeclarationMetadata, TypeArena/TypeGraphDraft, TypeRef/View/Equality, TypeObjectDto/MinimalTypeObject/TypeObjectImport. 이후 active diagrams/trace/gates.
