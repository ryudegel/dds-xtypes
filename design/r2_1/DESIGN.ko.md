# DDS XTypes R2.1 통합 설계 및 구현 전환안

- **기준:** [dds-xtypes 98edc57](https://github.com/ryudegel/dds-xtypes/tree/98edc572ca58788be9ca34fec10f1329fbaf7574), 제품 비교 기준 `8ba382ce139f1b791b26e330bd7e0680174f4572`, [고정 dds-cdr f9363e7](https://github.com/ryudegel/dds-cdr/tree/f9363e7a68124da5746da2ca1a2cc6383116c353).
- **브랜치:** `xtypes-redesign-r2-1-design`은 문서 전용. 기존 `xtypes-redesign-wip-annotation-type`은 41개 계약과 원본 리뷰의 재현 기준으로 보존. 이 문서가 R2를 승인하거나 구현을 시작시키는 것은 아니다.
- **판정:** 구조 제안 **Conditional Go**, 제품 구현 D1 **No-Go 유지**. 이 문서와 독립 리뷰의 결정 차이를 보정하고 사용자가 범위별로 승인한 뒤만 구현한다. 이번에는 제품·CMake·테스트·설계 헤더 변경, 컴파일·실행·수동 Actions 실행을 하지 않는다.
- **입력:** 기존 R1/R2 보고서, 새로 첨부된 R2 독립 보고서의 R2-F01~F18, GitHub의 CONTRACTS와 소스 분류표. 아래는 두 보고서를 합치는 **구현 방향**이며 외부 리뷰어의 문장을 그대로 채택하지 않는다.

## 1. 선택한 방향: 재개발이 아니라 점진 이관

**기존 알고리즘은 그대로, 경계가 겹친 파일만 최소 분리, 없던 기능만 신규 구현**한다.

| 표시 | 적용 규칙 |
|---|---|
| **유지** | 구현과 파일을 우선 그대로 쓴다. 테스트·include 계약을 재사용한다. |
| **이동** | 기존 소스/알고리즘의 소유자·대상만 바꾼다. 큰 파일 전체 이동보다 CMake source set으로 먼저 경계를 만든다. 별도 커밋에서 동작·서명은 바꾸지 않는다. |
| **수정** | 수명·증거·바이트 계약 변경이 필요한 함수만 고친다. 구 소비자가 있으면 임시 forwarding/delegation으로 경계를 전환한다. |
| **신규** | 기존 제품 코드에 없거나, 일반화된 안전 계약 없이는 기존 구현을 재사용할 수 없는 기능. draft 선언이 존재한다는 이유로 구현 완료로 보지 않는다. |
| **제거** | 처음에는 제품 0건. 비승격 R2 wrapper는 목표에서 제외할 수 있다. 기존 코드 제거는 동작·설치 소비자·바이트·성능 대조와 별도 승인 후. |

**모듈 수:** 12개 관리 그룹을 사용하되, 41개 ID는 설계 추적용이다. 기본 런타임 CMake **9개 출발안**, 기존 외부 Core 별도, host·옵션·배포 묶음 별도. 9개 DLL을 의미하지 않는다. 새 첨부가 제안한 16개 기본 타깃의 장점인 독립성은 허용 include/링크와 선택 소비자 시험에서 유지하되, 단일 함수 래퍼와 내부 source set은 기본 설치 타깃으로 승격하지 않는다.

## 2. 모듈별 기능 통합과 코드 처분

경로 약어: `detail/` = `include/dds/xtypes/detail/`, `wire-adapter/` = `adapters/dds_cdr/`, `modern/` = `include/dds/core/xtypes/`. 모든 새 파일/클래스 명칭은 R2.1 후보이며 실제 기존 경로와 구별한다.

| 관리 그룹·흡수할 R2 책임 | 통합할 기능/코드 **유지·이동** | **수정·신규·제거 후보**, 왜 필요한가 |
|---|---|---|
| **Common**: COMMON | `MemberId.hpp`의 범위 검사, `KeyHash.hpp`의 결과 타입과 기존 finalize 로직 재사용. 메서드별 오류/범위 공통값을 소유. | **수정:** leaf 셀렉터로 ID 상수/invalid sentinel을 확정. KeyHash의 타입/완결 단계가 native MemberId helper를 통해 모델 의존을 끌면 필요한 선언만 추출. **신규:** private OperationBudget/DepthGuard와 무할당 최초 오류, profile 값. 거대한 common umbrella/public ABI 금지. |
| **TypeModel**: FND_GRAPH·MDL·VIEW | `TypeGraph.hpp`, `TypeArena.hpp`의 읽기/불변 부분, `DeclarationMetadata.hpp`, `TypeRef.hpp`, `TypeView.hpp`, `TypeEquality.hpp`, `MemberDefaults.hpp`, `NumericRanges.hpp`, union/bitset·annotation metadata 유지. | **수정:** Native named collection identity sidecar와 publish 시 graph–metadata owner 검증만 추가. `TypeView.hpp`의 선언 layout helper는 유지. 런타임 index를 모델로 끌어올리지 않고 DAT에서 조합. 별도 모델 Graph/DTO 복사본으로 의미 중복 금지. |
| **TypeBuilder**: BLD_CORE·BLD_SCOPE | `TypeArena.hpp`의 기존 builder, `TypeGraphDraft.hpp`, `TypeBuilderCore.hpp`, `ScopeArena/ScopeRegistry/ScopeSession.hpp` 계열, descriptor/annotation/default resolution 유지. scope와 builder를 같은 타깃의 private 파일 그룹으로. | **수정:** collection identity를 owner-bound `TypeGraphDraft::Id`로 주고 기존 `local_id()` 검사를 통과. raw NodeId만 받는 public bridge는 추가하지 않는다. 기존 common publish hook에 metadata 검증 추가, 실패 시 snapshot 불변. 별도 draft graph/publish 엔진 **신규 금지**. |
| **DynamicData**: DAT | `ScalarSample.hpp`, `StructureScalarSample.hpp` 및 `TypeView.hpp`의 StructureSlotLayout/ArrayIndexLayout/VariableCollectionIndexLayout, union selector, 기존 구조 loan epoch를 기준으로 유지. 먼저 재사용 가능한 작은 helper만 공유. | **수정:** 기존 scalar/struct에서 layout 검증, optional/Unknown, epoch를 단계별 이관. **신규:** typed dense block/복합 node, `LoanLease`, 쓰기 journal/candidate, 스코프 바인딩. primitive마다 InstanceRecord나 variant를 만드는 안 제외. read lookup 토큰 테이블, 별도 LoanState/NativeDataFactory 래퍼는 기본 설계에서 제거. 필요성 입증 전 전역 layout cache 없음. |
| **TypeObject**: TOBJ_DTO·TW·TYPEID / TOBJ_PROJECT·TOBJ_IMPORT | `MinimalTypeObject.hpp`, `TypeObjectImport.hpp`의 검증/identity 알고리즘 보존. `CompleteXcdr2.hpp`, `MinimalXcdr2.hpp` 및 이미 있는 identifier encode/decode, TypeObject/SCC body 구현 재사용. `CompleteObjectImport`로 native publish. | **이동:** DTO 정의·순수 field 검사만 wire leaf로, TypeRef/import/project 부분은 native adapter. `CompleteXcdr2`의 `decode_type_ref/decode_verified`처럼 native가 섞인 편의 함수는 호환 forwarding 후 native 쪽으로. **신규/보강:** TW의 public-to-internal identifier exact/prefix, TypeInformation encode/decode 및 SCC 증명 연결. 없는 인터페이스를 보강하되 실제 있는 primitive/ID codec을 재작성하지 않는다. Native→DTO projector는 순수 의미 변환; identity/bytes 완성은 상위 조립이 호출. |
| **TypeCompatibility**: WIRE_SCHEMA·SCHEMA_NATIVE/EVIDENCE·COMP_NATIVE/EVIDENCE | `TypeEquality.hpp` 의미 동등성, `MinimalTypeObject.hpp`의 검증된 Minimal assignability/evidence, `RelatedKeyView.hpp` 및 기존 종류별 비교를 보존. | **이동:** DTO/evidence 판정 helper와 native wrapper의 의존을 단계적으로 갈라 둔다. **수정:** 방향을 `target ← source`로 고정, schema/ID/metadata가 모자라면 Indeterminate. **신규:** evidence→wire 의미 projection, 구조적 conversion plan/별도의 실행 bridge. 강 assignability와 일반 판단, 샘플 실패와 DDS match를 혼동하지 않는다. 이 그룹의 다섯 책임을 독립 라이브러리로 만들지 않는다. |
| **Serialization**: IR·SIZE·DYN·STAT, 선택 TXT | 고정 Core의 XCDR1/2, frame, alignment, aggregate/collection, size/transaction, 지원되는 FINAL 경로 재사용. 기존 `FixedScalarKeyLayout.hpp`와 `wire-adapter/FixedScalarKeyHash.hpp`는 검증된 대조군으로 유지. | **신규:** semantic IR/KeyProjection, Core 기반 size graph, 동적 compiled plan과 bound sample access, **생성된** static typed direct calls. IR/SIZE는 내부 의미 계약이며 byte 엔진 아님. projection과 검증 profile을 묶어 재사용. **선택:** TXT는 별도 sample 데이터 전환, 기존 XML *type* parser를 이름만 바꿔 쓰지 않음. |
| **TypeDiscovery**: LOOK·REGISTRY·MATCH | 검증된 TypeIdentifier/Closure 비교와 기존 타입 계약 재사용. `design/interfaces/`의 논의는 참고 자료이며 제품 Registry 구현으로 계수하지 않는다. | **신규:** immutable evidence store, registry의 이름↔등록 토큰과 pin, bounded pagination/assembly, endpoint matcher. 관리 그룹 안에서 별도 역할을 두되 처음부터 각각 DLL/전역 캐시/별도 lock 계층을 만들지 않는다. registration과 lookup cache의 소유/TTL을 섞지 않는다. |
| **TypeSupport**: SUP_STATIC·SUP_DYNAMIC·SUP_CONVERT·DDS_COMPOSE | 기존 codec/key와 `CompleteTypeObjectBinding.hpp`의 native–PSM 확장 경험 재사용. DSS adapter 또는 제품 엔티티를 라이브러리 안으로 옮기지 않는다. | **신규:** 정적 thin typed helper는 static leaf 안에, 동적 helper는 validated profile/initial values를 받는 native facade, static↔dynamic 변환은 명시 옵션. 등록/정책·4 builtin 연결은 Core ABI와 DDS 쪽 승인 이후 adapter. static 경로는 registry·DAT를 강제 링크하지 않는다. |
| **TypeParser**: FRONT_SPI·FRONT_IDL·FRONT_XML | `XmlTypeSource.cpp/.hpp`, `IntegerExpression.hpp`, `ScopedIntegerConstants.hpp`, `ExternalTypeSource.hpp` 보존. resolver injection과 공통 Builder 이용. | **신규:** 미지원 IDL grammar 필요한 부분만 단계 구현, 기존 XML 재작성 금지. JSON/XSD는 선택 범위. host parser가 없는 native PSM 구성은 계속 동작. Runtime Full은 abstract provider를 받을 뿐 host backend를 링크하지 않음. |
| **CodeGenerator**: GEN | 기존 parser·model·IR/SIZE·검증 TypeObject 출력 재사용. | **신규:** host tool의 정적 traits/codec/type-info 출력, profile 집합과 proof 명세. target executable을 host에서 실행하지 않도록 cross-build 설계. 동일 schema/options에서 파일·심볼·encoding의 결정성 확인. |
| **LanguageBinding**: API_COMMON·API_TRAD·API_MODERN·API_INTEROP·API_INTEROP_FULL·API_TRAD_FULL·API_MODERN_FULL | `traditional/DynamicType.hpp`, `modern/*`, `BindingFacade.hpp`, `BindingMapping.hpp`, 기존 `BindingInterop.hpp` 및 verified Complete 직접 투영 유지. 서로 독립 설치. | **수정:** mapping/descriptor/nil/오류를 private common helper로만 모은다. Full wiring의 중복 코드는 내부 함수 하나로 합치고 각 공개 signature와 링크 선택은 유지. **신규:** 실제 Core 계약 확정 후 DynamicData Public/ABI와 등록·loan/복제 adapter. cross-PSM은 explicit 옵션. 명목상 `*Full` 클래스를 따로 늘리지 않는다. |
| **외부 dds-cdr**: CDR | `f9363e7`의 API·구현 그대로. | **변경 금지:** 없는 `borrow_output()`을 호출하지 않는다. 필요하면 별도 CDR 변경안이고 이번 범위 아님. |

세부 104개 파일은 [SOURCE_DISPOSITION.tsv](SOURCE_DISPOSITION.tsv). 후보 소유자가 여러 개인 파일은 ‘최소 추출’이지 전량 재작성이나 즉시 이동 승인이 아니다.

## 3. 권장 빌드 경계와 의존 방향

```text
기본 runtime CMake 출발안 (이름 후보, export 여부는 별도)
  model                 ← common/private FND
  builder               ← model
  native_data           ← model
  typeobject_wire       ← neutral DTO, common, pinned CDR
  typeobject_native     ← typeobject_wire, model, builder (import만 builder)
  static_runtime        ← wire/status common, pinned CDR (static support 포함)
  dynamic_wire          ← native_data, semantic IR/SIZE, native COMP, pinned CDR
  traditional_native    ← private common mapping, model, builder, native_data
  modern_native         ← private common mapping, model, builder, native_data
host/옵션: frontend_idl / frontend_xml / codegen / text_data / discovery&DDS compose
          PSM full·interop / static↔dynamic bridge
```

- 화살표 왼쪽이 소비자. Common/IR/SIZE/neutral schema/compat 등은 내부 코드·헤더 묶음으로 관리하고 실제 독립 소비자가 있으면 작은 private target에만 배치한다. host GEN이 의미 코드를 재사용할 때 host용으로 컴파일할 수 있으나 **GEN→dynamic runtime**, **target runtime→GEN/parser backend** 의존 둘 다 만들지 않는다.
- `typeobject_wire`는 TypeRef, Builder, NativeData, parser, public PSM 없음. `dynamic_wire`는 native schema/projector와 기존 model 가능, TypeObject/TW/import/lookup/두 PSM/host parser 금지. 원격 evidence를 DYN에 넘길 때 상위 adapter가 **중립 WireSchema 값**으로 내린다. public 헤더 closure와 재사용 source set을 구분한다.
- 정적 runtime에 IR/TypeArena/DAT/PSM/파서/lookup/SUP bridge 금지. `static_runtime`은 생성 typed codec·immutable metadata views·최대 크기 증명 상수뿐. Native Traditional/Modern 서로 참조 금지. 확장 타입 지원 파일이 상대 PSM을 끌면 interop target으로 이동한다.
- 12개 관리 그룹은 소스 소유권과 개발 협업 단위다. 9개 후보를 각각 DLL로 배포하지 않는다. 동일 CRT/toolchain 또는 명시한 할당/소멸 경계. 테스트는 `CheckModuleDependencies.cmake`의 현재 관용구를 보존하고 실제 소비자 단독 링크/설치와 헤더 접근 불가를 증명한다. 숫자 변경이 필요하면 독립 소비자/선택 의존/ABI/측정된 검증 비용으로 근거를 남긴다.

## 4. 구현자가 선택을 다시 하지 않도록 고정할 계약

### DAT: 대용량, 안정 주소, loan 및 peak 예산

1. **layout은 type 당 하나, 값은 sample 당 하나.** 고정 구조는 dense slot/presence, primitive 배열·sequence는 타입별 연속 block/string buffer, 복합 child만 노드 ID를 갖는다. Boolean은 `vector<bool>`의 proxy를 ABI로 노출하지 않고, 명시한 bool 변환 또는 내부 byte 저장을 쓴다. Enum/bitmask/Float128은 semantic 검증과 명시 canonical representation을 분리. typed bulk는 C++17 internal span(포인터+count)으로 직접 복사/변환하고 generic variant는 boundary fallback. 64KiB+/고용량 데이터에서 원소마다 모델 조회·박싱·할당 금지.
2. 스키마 선언 ID, 현재 표본 index, 숫자 member ID, 내부 주소, append/map insert intent는 별개다. **기존 요소 조회는 토큰을 만들지 않는다.** 정책상 map에 필요한 public ID mapping은 실제 entry 소유와 연결하고 삭제/재삽입 시 old ID가 새 값에 연결되지 않아야 한다. 신규 키/append는 쓰기 의도만 사용: 취소/실패/clear 시 반드시 회수, quota와 owner/scope/epoch 검사. index move/erase·optional clear·union branch 변경의 주소 무효화 표를 먼저 고정. 예약 값을 무한히 쌓지 않는다.
3. Root `NativeData`는 값 owner, `LoanLease`는 move-only pin/address. 내부 view는 별도 heap/default cache를 만들지 않는다. 부모 먼저 반환(자식 active)·wrong parent·double return·stale address는 precondition. root 파괴는 호출 권한을 폐기하되 살아 있는 pin이 실제 메모리를 안전하게 보유한다. 복제는 독립 owner, public handle copy의 alias semantics는 PSM별 별도 확정.
4. **한 operation budget + 한 owner-level peak reservation.** 기존 storage, 아직 pin된 옛 storage, 수정 candidate를 같은 사용량으로 본다. 실패/abort/실제 deallocation까지 peak 반납 시점 명시. non-throw commit은 revision/loan/byte cap을 먼저 검증하고 publish만 수행. 동일 owner/alias staging 거부 또는 명시된 safe snapshot 경로. `replace_from_staging` 같은 우회 진입점은 하나의 승인된 commit 절차를 사용. retain memory와 시도 작업량의 refund 규칙은 다르다.
5. S08 unresolved public mapping과 독립적으로 native의 three-state(없음/값/Unknown에서 값 제공 필요)를 고정. `DynamicTypeSupport::create_sample`은 필수 Unknown 초기값 전달 또는 명시 Unsupported. public descriptor setter로 불변 TypeArena를 수정하지 않는다.

### TypeObject/identity 및 COMP

- decode → `ParsedTypeObjectSet` → structural/size/profile/hash/closure 검증 → `VerifiedTypeEvidence` → verified Complete만 publish. identity profile을 evidence에 포함. Minimal에서 default branch ‘없음/있음/모름’이 손실되면 writer schema는 Indeterminate/Complete 필요. **정규 해시 일치 ≠ source ordering 증명 ≠ 포괄적 native 모델**.
- 제출 `TW.hpp`에는 TypeIdentifier/TypeInformation codec 계약이 없으나 제품 `CompleteXcdr2::encode_identifier/decode_identifier`, `MinimalXcdr2::decode_identifier`는 존재한다. 이 경로를 **재사용/정리**하고 TypeInformation 및 받는 쪽 exact/prefix/한도 계약 부족분만 신규. `ExtendedType`은 1.3 Annex B의 inner future arm으로서 reject/지원범위만 표에 넣고 top-level TypeObject에 임의 arm 추가 금지. `TOBJ_PROJECT`는 TypeRef→중립 DTO만 생성; canonical finalize 및 hash는 별도 orchestration. source witness가 없으면 공급된 SCC group 검증과 이름 정렬 검증을 구별. SCC member index 1..N / group query index 0 분리.
- COMP 함수 전부 target first/source second(혹은 강한 타입 `TargetSchema/SourceSchema`). `CompatibilityResult`의 NotAssignable/Indeterminate와 Status 오류를 분리. `ConversionPlan`은 writer schema/root, target snapshot/shape, 정책, 받을 profile에 바인딩. TryConstruct 실행은 staged decode/bridge. `MATCH`는 reader 정책/representation, timeout·revision·요청/participant scope를 합성, 없는 증거를 구형 이름 규칙으로 위조하지 않는다. Registry는 등록과 advertised group pin을 한 success/rollback 절차로 묶는다.

### Wire/Key와 Compile/Runtime 분리

- 정책 키는 encoding/endian/format/framing/edition/map profile/projection + schema identity. **단일 endian/profile을 sample 타입에 강제하지 않는다.** REP 후보는 생성/가용 profile 집합에 명시. 정적 출력은 typed codec와 immutable proof를 갖고 runtime IR 없이 실행, 동적은 bind 때 profile/mapping 검증 후 per-profile compiled handle을 호출자가 보관. 첫 byte를 보고 자동 fallback하지 않는다. 허용 header IDs는 typed ID 목록/검증된 범위이며 안전하지 않은 임의 shift를 사용하지 않는다. plain XCDR2 canonical key, sample RTPS, bare payload, Non-RTPS가 필요한 사용 사례는 별도로 고정.
- Core pin에서 없는 borrowed-output API에 의존하지 않는다. 첫 제출은 Core가 지원하는 **owned staging / bounded copy** 경로를 명시하고, 외부 buffer direct write를 지원할 수 있는 범위만 별도 노출한다. 실패 시 raw out bytes 미약속과 owning out/target unchanged를 다른 함수명으로. framed prefix는 transport의 명시 길이, exact는 trailing을 거부. core cursor rollback과 candidate sample rollback은 별도. callbacks는 OperationBudget에서 횟수/bytes/depth를 승인받고 실제 publish 금지.
- Key projection과 size proof는 하나의 의미 구현을 통해 생성. 동적 key 실행 계획을 미리 layout–profile에 bind하고 static은 생성된 재현 가능한 proof로 동일 bytes 생성. hash는 **schema maximum** 기준(16/17)으로 선택, Unknown의 자동 MD5 전환 금지. `KeyHolder`/KeyErased/SerializedKey/KeyHash 및 TypeObject EquivalenceHash를 각각 구분. 코어가 허용하는 max align/headers 및 union/array/map/optional bounds의 golden을 공급.
- IR과 wire transition에는 nested member/slot, discriminator/case, optional presence, alignment/framing, source/target data shape, return/loop progress, sized frame 및 TryConstruct를 **필드와 불변식으로** 기록한다. COMP type graph와 wire plan opcode 및 DAT layout address는 각각 다른 의미이므로 숫자 cast로 연결하지 않는다.

### PSM하고 제품의 승인 경계

- [XTypes 1.3](https://www.omg.org/spec/DDS-XTypes/1.3/PDF#page=221), [1.3 기계 Annex B](https://www.omg.org/spec/DDS-XTypes/20190301/dds-xtypes_typeobject.idl), [Modern PSM 1.0](https://www.omg.org/spec/DDS-PSM-Cxx/1.0/)을 기준으로 표준·후속 정정·제품 편의 API를 구별. Boolean/loan/nil, factory sign/ABI는 독립 표. `to_cdr_buffer` 같은 제품 편의 함수는 확장으로만 표시.
- 실제 DDS public ref/allocator/exception/valuetype/TypeSupport·CRT 자료(S05) 없이는 exact ABI 및 product adapter를 승인하지 않는다. 이 문서는 사내 자료 또는 실제 제품 헤더의 반출을 전제로 하지 않는다. 내부에서 확인 가능한 계약 요약과 소비자 검증으로 대체 가능. [1.4 Beta](https://www.omg.org/spec/DDS-XTypes/1.4/Beta1) 도입은 옵션 프로파일/IDL 차이 문서로 남기고 기본 1.3 wire identity는 불변.
- 확정할 충돌은 S01 Minimal ordering/SCC, S02 map, S03 RTPS 판본, S04 mask+unknown, S05 PSM, S06 primitive kind, S07 key proof, S08 native/public 운영, S09 SCC TypeInformation, S10 XCDR1, S11 builtin, S12 LOOK, S13 match. 각각 **허용/명시 unsupported/추가 증거 필요** 중 하나로 결정서를 만들되 아직 모두 닫았다고 표시하지 않는다.

## 5. 새 창에서 구현을 재개하는 순서

| 배치 | 승인 뒤 할 일 | 정지/승인 기준 |
|---|---|---|
| **D0: 문서 합의 (지금)** | 본 문서, 이관표, 첨부 R2 독립 리뷰와 R1/R2 원본을 고정. public export와 9타깃 시작안, 성능 기준선/1.3 지원표를 확정할 범위 지정. | 코드/빌드 없음. 타깃 기본안과 P0 계약 교차 검토. |
| **D1 설계 델타** | DAT typed bulk/peak·loan, TW identifier/info 및 canonical semantics, profile-aware DYN/STAT/key; 기존 파일에서 유지할 함수와 최소 추출 선언을 정확히 지정. G1~G7 판정/미결 표 갱신. | 사용자의 **내부 Phase A 또는 전체 D1 Go** 필요. S05 없으면 제품 공개 Phase B 제외. 독립 설계 재리뷰에서 P0를 해당 배치별로 닫은 뒤만 시작. |
| **A0: 기준선과 무동작 이동** | 승인 후 제품 기준 후보와 기존 preview/검증 코드를 재현. source set/include 규칙을 먼저 정하고 동작을 바꾸지 않는 이동을 작은 커밋. | 소스 해시·원격 SHA/캐시 입력 기록, Static/TW/두 PSM preview/host negative deps 및 baseline regression. 이동 실패 시 해당 단계만 되돌림. |
| **A1: T0/T1 model+storage** | owner-safe builder·named metadata와 native scalar/struct 보호. 기존 helper에서 typed block/optional/loan staging을 하나씩 도입. | model publish/loan/epoch/rollback/peak quota/Unknown init parity. 기존 ScalarSample/StructureScalarSample 삭제 금지. |
| **A2: T3 wire+evidence/compat** | DTO leaf 최소 추출, 기존 ID/Object codec을 먼저 옮김. TypeInformation과 증명 단계를 보강. SCC/Minimal unknown 및 named collection은 independent fixtures. | canonical bytes, 별도 compile/link isolation, projection/순서·group-size evidence, no Complete→native publish on incomplete evidence. A1과 독립인 부분 병행. |
| **A3: T4 정적·동적 코덱** | 소형 FINAL slice는 고정 Core/기존 key를 대조해 static/direct와 dynamic/bound 경로를 따로 검증. appendable/mutable/union/map/key/64KiB+ 순차 확장. | Core capability/byte·size equality와 failure budget 확인. static leaf의 직접 실행 입증. host generator는 별도. T4 완료를 미리 주장하지 않는다. |
| **B: T2 공개 PSM/T5 DDS 통합** | 정확한 Core ABI를 확보한 뒤 preview 유지하면서 실제 facade/등록/LOOK+MATCH/공개 lifetime·제품 TypeSupport 확장. | 두 PSM 단독 install, Windows/MSVC·Linux, vendor 실 DDS 송수신, UMAA/성능, 독립 검증. native 구현 승인과 제품 출시 승인 별개. |

**G1~G7 종료 산출물:** G1 target allowlist/export·negative deps, G2 source/class owner와 exact signature, G3 DAT 상태표/typed bulk/atomic peak, G4 예산·first diagnostic·no-throw commit, G5 pinned Core capability 및 sample/key/frame matrix, G6 표준 S01–13 및 S05 ABI 판정, G7 104파일·65+18 지적 trace와 parity 결과. 컴파일/시험은 D1 이후에만 실행. build 전 기존 문서의 과거 110/110·116/116을 새 설계의 결과로 사용하지 않는다.

**중단 기준:** 신규 기능은 승인받은 배치만. 한도 확인 가능한 Codex 창 중 하나라도 잔여 20%면 신규 구현 중단, 검증된 커밋과 원격을 확인하고 미반영 변경·복구 ZIP·새창 인계를 준비한다(향후 구현 지시에 한함). 지금은 이 문서 커밋만 허용한다.

## 2026-12-13 추가 설계 후보

- [빌드와 배포 경계 분리](implementation/BUILD_DEPLOYMENT_BOUNDARIES.ko.md): 41 책임과 12 그룹 유지, 9개 타깃 개수 강제 없음. 통합 배포 후보와 static-only/neutral wire/PSM/host 격리 검증을 구분한다.
- [DAT 복합 저장 상세 설계](implementation/COMPOSITE_DATA_DETAIL.ko.md): 기존 typed 구현 재사용, 단일 owner 계정 및 중첩 lease/단계 발행 정책. 기존 R2 private 선언과의 델타는 구현 전 동기화한다.

## 2026-12-13 사용자 범위 조정: GEN 후속 개발

[CodeGenerator 범위 결정](implementation/CODEGEN_PHASE_BOUNDARY.ko.md)이 이전 순서/리뷰 범위에 우선한다. M11 GEN은 독립 host 도구이며 1차 runtime 완료 및 독립 리뷰의 선행 조건이 아니다. GEN 전용 gate는 DEFERRED_GEN으로 보존, shared IR/SIZE/STAT/SUP_STATIC와 runtime 정적 타입 검증은 유지. 12 관리 모듈/41 책임 변경 없음. 생성기 자체 검증은 별도 출시 전에 수행한다. 기존 D1 NO-GO와 승인/컴파일/시험 순서 유지.

## 2026-12-13 최신 사용자 지시: GEN 상세 설계도 포함

[GEN 상세](implementation/CODE_GENERATOR_DETAIL.ko.md) 및 [전체 자체 감사](implementation/INTEGRATED_DESIGN_AUDIT.ko.md)를 추가. 12개 관리 모듈 모두 설계/정합성 검토 대상. GEN 자체 구현·1차 독립 리뷰는 기존대로 후속. 현재 41-node/89-edge 선언 DAG 및 10 boundary assertions, A01–A15 발견. G1–G7 OPEN, D1 NO-GO. 기존 physical target/diagram/class index는 최신 감사 전 재사용 금지.

## 최신 ddsgen 결정

[ddsgen 명칭 및 경계](implementation/DDSGEN_DECISION.ko.md)가 이전 GEN 설계를 보완/대체한다. runtime 11개 모듈과 독립 Python host 도구 방향. 기존 관리 번호/계약은 추적용 보존.

## 최신 공통 TypeSupport 및 명칭 지침

[공통 TypeSupport](implementation/TYPE_SUPPORT_COMMON.ko.md) 우선. 11 관리 모듈, M09 내부 SUP_COMMON, 활성 41/87 incl CDR. 신규 개발은 DDS/DDS Core/dds-xtypes 등 중립 명칭. 이전 제품 심볼/이력 임의 변경 금지.
