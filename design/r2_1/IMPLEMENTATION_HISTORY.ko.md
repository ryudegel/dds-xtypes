# R2.1 구현 이력

## 2026-12-12 KST · 첫 TypeObject wire 배치 승인

사용자는 기존 TypeIdentifier·TypeObject XCDR2 구현을 보존하는 최소 wire 분리와 이력 정리를 승인했다. 이후 구현을 먼저 하고 비교 빌드와 시험은 추후에 하도록 요청했다. 이 배치의 원격 기준은 설계 전용 브랜치의 `1e6f196597b302ab97cc63497c6a3914b030da0d` (tree `9188354c2e68665e9ee12515497f720c2ad12771`)이며, 변경용 브랜치는 `xtypes-redesign-r2-1-impl-wire`다. 전체 D1 판정은 **NO-GO**다.

## 모듈 수를 다시 정한 이유

| 시점과 기준 | 숫자가 뜻하는 것 | 근거 |
| --- | --- | --- |
| R1 제품 `8ba382ce139f1b791b26e330bd7e0680174f4572` | 기존 내부 CMake INTERFACE 모듈 14개 | `cmake/XTypesModules.cmake`의 `xtypes_modules`, [R1 원본 확인](../r2/audit/R1_ORIGINAL_INPUTS.ko.md) |
| R2 계약 `50ec0378906a75bc53b4d3284e39fed93d0cc083`, 독립 리뷰 입력 `98edc572ca58788be9ca34fec10f1329fbaf7574` | 41개 논리 책임과 92개 간선. 제품/빌드/시험 215개 경로의 제품 기준 비교가 동일하다고 당시 기록됨 | [R2 리뷰 패키지](../r2/review_final/README.ko.md), [DCR-020](../r2/DCR_020_SIMPLIFICATION_REVIEW.ko.md) |
| R2.1 `1e6f196597b302ab97cc63497c6a3914b030da0d` | 12개 관리 그룹, 런타임 CMake 타깃 9개 출발안, 고정 외부 dds-cdr 별도 | [통합 설계](DESIGN.ko.md), [리뷰 F11](IMPLEMENTATION_HANDOFF.ko.md#1-첨부-리뷰-r2-f01f18-처분), [104개 파일 처분](SOURCE_DISPOSITION.tsv) |

41개 책임은 설계 추적, 검증과 담당자 지정을 위해 보존한다. 12개 그룹은 연관 코드의 소유권을 묶고 9개 출발안은 독립 소비자가 요구하는 물리 경계를 표현한다. 함수 단위 타깃과 빈 파일은 만들 필요가 없다. 정적 직접 codec, 동적 plan, wire leaf, 두 PSM의 독립 설치, host 도구의 격리는 실제 include·링크·설치 근거로 확인한다. 이 배치에서 9개 타깃 전체를 만들거나 배포 방식을 변경하지 않는다.

## 기능별 재사용 장부

상태는 **기존 검증 완료(한정)**, **기존 부분 구현**, **이관 검증**, **신규 개발**, **미검증**, **보류**로 기록한다. `이관 검증`에는 실제 시험 결과 또는 대기 상태를 붙인다. 아래 파일 소유 후보는 R2.1 관리 그룹이며 승인 전에는 현재 소스 자리를 유지한다. 과거 설계 변경 문서와 시험 로그를 삭제하거나 현재 결과로 승계하지 않는다.

- **A · 과거 직접 회귀 증거** — 원격 `4001290652c41bc18b4fd16c15fc89652226e346`, tree `06489c7eacb507ca8940717cf0c4637492ae9559`. GCC 14.2 Release 및 Clang 19.1.7 ASan/UBSan 각 110/110. 전체 설치와 LSan·Windows·vendor·UMAA·성능 미검증. [시험 기록](../../docs/reviews/R0_35_20_PERCENT_CHECKPOINT.md)
- **B · 제품 기준 과거 집계** — 제품 기준 `8ba382ce139f1b791b26e330bd7e0680174f4572`. [당시 인계](../../RESUME.md)의 T1/T3 복구 및 제한 T4 절이 최종 GCC 116/116, Clang 집중 10/10 및 마지막 수명 수정 2/2를 보고한다. 그 절이 명시한 KeyHash 소스 커밋은 `b171b0121230fe8440d51b39482f2cc30c68cf0c`, 앞선 복구 후보는 `2c4d1481fefedbafbd10289b551fac510e7de2d4`(GCC 전체 110/110)이다. 이 표는 리뷰 스냅샷의 제품 비교와 당시 보고를 연결하며 원본 116개 실행 로그 재현을 주장하지 않는다. [제품 기준 비교](../r2/review_final/README.ko.md)

| 관리 그룹 | 기존 기능, 파일과 근거 | 남은 기능과 처리 |
| --- | --- | --- |
| Common | **기존 검증 완료(한정)** — `MemberId.hpp` ID 범위와 hash, `KeyHash.hpp`의 16바이트 마무리. foundation→Common, A/B 중 해당 시험. | **신규 개발** — 공용 내부 operation/depth budget, 첫 실패 진단 및 profile 값. |
| TypeModel | **기존 검증 완료(한정)** — `TypeGraph.hpp`, `TypeArena.hpp`, `TypeRef.hpp`, `TypeView.hpp`, 기본값/range·layout. arena/model_ref/type_view→TypeModel, A. | **신규 개발** — named collection 의미와 metadata owner 검증 보강. |
| TypeBuilder | **기존 검증 완료(한정)** — `TypeGraphDraft.hpp`의 owner-bound ID, `TypeBuilderCore.hpp`, `ScopeArena.hpp`, 발행/재시도. dynamic_type/scope→TypeBuilder, A의 이번 발행 fixture. | **신규 개발** — 같은 owner 계약에 named metadata 연결. |
| DynamicData | **기존 부분 구현** — `ScalarSample.hpp`, `StructureScalarSample.hpp`의 Boolean/Int32·optional·Unknown과 한정 loan. dynamic_data→DynamicData, A/B의 해당 기능. | **신규 개발** — typed bulk/복합 storage, 공통 peak 회계, 일반 LoanLease·staging. |
| TypeObject | **기존 검증 완료(한정)** — `CompleteXcdr2.hpp`, `MinimalXcdr2.hpp` ID/Object, 카탈로그 검증, 기존 SCC 제한 경로 및 B의 named wire-only. **기존 부분 구현** — `TypeObjectImport.hpp` native projection 범위. type_object와 dds_cdr adapter→TypeObject wire/native. A/B 및 [Minimal 증거](../../docs/reviews/R0_34_MINIMAL_XCDR2_EQUIVALENCE.md), [SCC 수신](../../docs/reviews/R0_34_SCC_RECEIVER.md). | **이관 검증 대기** — 첫 배치의 DTO/byte leaf와 native bridge. **신규 개발** — TypeInformation, 부족한 수신/closure evidence 및 named native. |
| TypeCompatibility | **기존 부분 구현** — `TypeEquality.hpp`, `MinimalTypeObject.hpp` 기존 assignability 및 `RelatedKeyView.hpp`. model_ref/type_object→TypeCompatibility, A 및 [Minimal nested 증거](../../docs/reviews/R0_34_MINIMAL_ASSIGNABILITY_NESTED.md). | **신규 개발** — evidence→wire schema, 방향 고정 conversion plan과 적용 bridge. |
| Serialization | **기존 검증 완료(한정)** — `FixedScalarKeyLayout.hpp`·`FixedScalarKeyHash.hpp` 및 공통 KeyHash, B의 한정 fixture. key_layout/adapter→Serialization. | **신규 개발** — 범용 IR/SIZE, 정적 생성·직접 경로와 동적 compiled/bound codec, 일반 key lowering. TXT는 선택 항목. |
| TypeDiscovery | **기존 부분 구현** — TypeObject에서 identity와 closure 비교를 재사용할 수 있음(A). LOOK/REGISTRY/MATCH 설계 있음. | **신규 개발** — evidence store, 등록 pin, bounded lookup 및 matcher. 제품 연동 **보류**. |
| TypeSupport | **기존 부분 구현** — 한정 key/codec와 `CompleteTypeObjectBinding.hpp` preview 조합을 재사용(A/B). | **신규 개발** — 정적/동적 support 및 명시 변환. 제품 ABI·등록·네 builtin 연동 **보류**. |
| TypeParser | **기존 검증 완료(한정)** — `frontend/xml/XmlTypeSource.cpp`, 정수식·scope, 외부 provider 경계. XML frontend→TypeParser, A 및 [XML 설치 근거](../../docs/reviews/R0_34_XML_CONSTANTS_INSTALL.md). | **신규 개발** — 미지원 IDL, 선택 JSON/XSD. 기존 XML 재사용. |
| CodeGenerator | **기존 부분 구현** — 설계와 재사용할 model/parser가 있음. 실제 generator는 **미검증**에 해당하며 완료 근거 없음. | **신규 개발** — host generator, typed traits/codec/type-info 출력과 결정성. |
| LanguageBinding | **기존 검증 완료(한정)** — `traditional/DynamicType.hpp`, `include/dds/core/xtypes/`, `BindingInterop.hpp` 및 Complete preview. 두 preview→LanguageBinding, A 및 [Complete 별도 설치](../../docs/reviews/R0_34_COMPLETE_BINDING_INSTALL.md). | **신규 개발 / 보류** — 실제 Core ABI(S05) 후 공개 DAT/loan과 제품 연결. |
| 외부 dds-cdr | 고정 `f9363e7a68124da5746da2ca1a2cc6383116c353` Core를 기존 byte engine으로 재사용. A/B는 통합 사용 증거. | 이번 배치에서 Core 변경 제외. |

## 다음 배치와 기록 방식

T0 schema 및 발행 불변식, T1 저장/loan 계약, T2 공개 ABI·독립 설치, T3 TypeInformation·evidence·named native, T4 정적/동적 codec·key, T5 제품 등록/LOOK·Windows/vendor 및 출시 순서는 [설계](DESIGN.ko.md#5-새-창에서-구현을-재개하는-순서)를 따른다. 대응되는 과거 소스와 검증이 있으면 먼저 인용하고 변경한 경계만 검증한다. 후속 항목은 날짜·기반 SHA·파일·기존/새 소유권·실제 시험 범위·미검증 항목을 이 문서에 덧붙인다. 첫 배치의 컴파일, CTest, 독립 소비자, 기존 golden 비교와 전체 회귀는 연기됐다.

## 첫 배치 · wire 이관 구현, 검증 대기

- `TypeObjectImport.hpp`와 `MinimalTypeObject.hpp`의 Annex B 레코드·ID·catalog DTO를 `TypeObjectDto.hpp`에서 공유한다. `TypeArena.hpp`에서 primitive/string 상수 검사와 값 표현을 `AnnotationValue.hpp`로 추출했다. 원래 예산, 범위, 문자열 검사와 반환/예외 종류를 재사용한다. enum 및 native type 발행은 기존 arena가 소유한다.
- `CompleteXcdr2Wire.hpp`와 `MinimalXcdr2Wire.hpp`가 기존 identifier 및 body codec·hash를 소유한다. 기존 `CompleteXcdr2.hpp`와 `MinimalXcdr2.hpp`는 이전 진입점을 제공하며 Complete 의미 발행 및 Minimal closed-component 원본 검증에만 `CompleteObjectImport`를 호출한다. 기존 Minimal closure/compatibility 판정은 `MinimalTypeObject.hpp`에서 DTO만 사용한다.
- `dds::xtypes_type_object_wire`는 고정 Core와 12개 XTypes 헤더의 빌드용 allowlist를 물리적으로 분리한다. 기존 `dds::xtypes_type_object_xcdr2`와 설치 preview는 기존 경로와 새 wire 헤더를 제공한다. 이 CMake 경로는 작성 및 정적 대조만 했다.
- 상태 **이관 구현 미검증**. 정적 include 재귀 목록과 CMake allowlist 일치, wire leaf에서 model/import/Builder/PSM include가 없는 것을 소스로 확인했다. 컴파일, 링크, 별도 설치, 기존 golden 및 CTest는 이번 작업에서 미실행이다.

## 23:51 KST · 내부 설계 및 구현 계속 승인

최신 설계 안내 `6008d1a89e148a60ec54e3b0ebe74e19bd3145db`의 START_HERE와 이관 문서를 읽고 기존 작업 부모 `1e6f196…`을 유지했다. 최신 사용자 지시대로 클래스·시퀀스 계약을 먼저 정리하고 설계가 닫힌 내부 범위를 구현한다. 전체 승인 범위 구현 → 컴파일 → 모듈별 시험 → 통합시험 순이다. 미검증 구현과 설계 문서도 Git에 저장한다. 계정 잔여 20% 신호에서는 즉시 저장 및 인계로 전환한다.

- [TypeObject 증거 클래스·시퀀스](implementation/TYPEOBJECT_EVIDENCE.ko.md) — codec/DTO/import 재사용과 TypeObject 증거 범위. S01·S04·S09 미결.
- [DAT 저장·대여·staging 클래스·시퀀스](implementation/DYNAMIC_DATA_STORAGE.ko.md) — Boolean/Int32 preview와 새 공유 byte allocation 경계. S05/S08 제품 연동 보류.

## DAT 첫 저장 budget · 구현, 검증 대기

- `SampleStorageAllocator.hpp`의 계정은 vector payload 예약분을 allocate 전에 청구하고 실패 또는 실제 deallocate 후 반환한다. 같은 owner의 allocator 복사본은 account를 공유한다.
- 기존 `StructureScalarSample` 생성에 선택적 `field_storage_bytes`를 연결했다. 동일 state를 유지하는 내부 loan에 capacity 청구가 따라가고, clone은 같은 cap의 독립 account를 만든다. 기본 경로는 선택 예산 없이 기존 allocator를 사용한다. 현재 cap 범위는 field allocation이다.
- 상태 **신규 구현 미검증**. 적용한 상태 규칙은 [DAT 설계](implementation/DYNAMIC_DATA_STORAGE.ko.md)에 있다. 일반 StagedWrite, typed blocks와 새 LoanLease의 구현으로 계수하지 않는다. 새 컴파일·시험은 실행하지 않았다.

## DAT 첫 typed sequence · 구현, 검증 대기

- `Int32SequenceSample.hpp`의 동일 TypeRef, 선언/local bound와 payload capacity 상한. 기존 variable collection layout/descriptor와 shared allocator를 사용하며 bulk read/write/append는 연속 Int32 block에 연결했다.
- 상태 **신규 구현 미검증**. 배열, 다른 타입, type default growth, loan, Decoder/PSM 및 staged replacement는 후속 범위다. [연산과 상태 설계](implementation/DYNAMIC_DATA_STORAGE.ko.md#첫-typed-block--명시-int32-시퀀스).

## DAT 첫 staging 교체 · 구현, 검증 대기

- `StructureScalarSample::replace_values_from`은 동일 snapshot, 독립 source와 target의 활성 loan을 검사한다. 기존 값과 후보가 동일 target account를 사용하며 후보 복사가 성공한 뒤 swap한다.
- 상태 **신규 구현 미검증**. 범용 StagedWrite, epoch/alias registry, Decoder, 대형 recursive storage는 후속 범위다. 이전 fixed scalar helper는 재사용한다.

## T4 fixed scalar key writer · 이관 구현, 검증 대기

- 기존 `FixedScalarKeyLayout`과 Core size 계산, 동일 snapshot slot 읽기는 유지한다. 기존 BE PLAIN_CDR2 bool/Int32 및 최종 크기 검사·KeyHash 마무리를 `FixedScalarKeyWriter.hpp`로 옮겨 기존 경로가 호출한다.
- [정적·동적 key 클래스·시퀀스](implementation/SERIALIZATION_KEY.ko.md). writer 헤더가 model/DAT를 직접 포함하지 않는 범위를 정적으로 확인했다. static generated codec, 완전한 lowering, 바이트 parity 및 CTest는 남아 있다.

## T3 ordinary Complete wire evidence · 구현, 검증 대기

- `CompleteXcdr2Wire::decode_ordinary_evidence`가 바이트에서 확인한 root 및 실제로 도달하고 각각 canonical hash가 맞는 dependency ID의 값을 소유한다. 기존 identifier 쓰기 경로에서 의존 참조를 수집한다.
- 상태 **신규 구현 미검증**. exact root/정규 bytes 및 직접 hash 그래프만 대상이다. SCC/TypeInformation과 native semantic 승인, 현재 PSM 진입점은 포함하지 않는다. [증거 설계](implementation/TYPEOBJECT_EVIDENCE.ko.md#첫-내부-증거--ordinary-complete).

## T4 정적 Int32 sequence payload · 구현, 검증 대기

- `adapters/dds_cdr/Int32SequenceXcdr2.hpp`는 명시 endian·원소·바이트 상한의 헤더 없는 static sample encode를 제공한다. TypeRef/DAT 및 runtime IR 없이 고정 Core size·typed bulk·output exchange를 호출한다.
- 상태 **신규 구현 미검증**. 독립 consumer·LE/BE golden, decode, 동적 bind와 범용 generated codec 및 framing은 남아 있다. [설계](implementation/SERIALIZATION_KEY.ko.md#첫-고정-profile-표본-경로--int32-sequence-인코딩).

## T4 정적 Int32 sequence exact decode · 구현, 검증 대기

- 같은 고정 profile의 Core read primitive sequence를 호출한다. 전체 payload를 소비한 뒤 독립 Int32 결과를 반환한다. Core host-order staging과 typed output은 변환 시 따로 존재한다.
- 상태 **신규 구현 미검증**. static LINK/LE·BE byte parity 및 실제 모듈 시험, DAT 바인딩과 Core staging 비용 검증은 이후에 수행한다.

## T4 동적 Int32 sequence encode 바인딩 · 구현, 검증 대기

- `Int32SequenceXcdr2Binding.hpp`는 정확한 TypeRef snapshot과 고정 제한 profile을 보관한다. `Int32SequenceReadAccess`가 실제 연속 값 범위를 동기 호출 안에서 공유해 static Core 경로 재사용과 복사 없는 입력을 의도한다.
- 상태 **신규 구현 미검증**. generic IR/plan, 동적 decode의 peak 회계, 별도 consumer와 byte parity가 남아 있다.

## T0/T3 ordinary named collection native 정체성 · 구현, 검증 대기

- `CollectionDeclarationIdentity.hpp`는 frozen arena와 이름을 소유한다. `DeclarationMetadata`가 owner를 검사하고 `TypeRef/TypeView`가 보존 이름을 읽는다. exact 비교와 `TypeGraphDraft`의 source→target NodeId remap에 연결했다.
- `CompleteObjectImport`에 명시 `accept_named_collections` 내부 옵션을 추가했다. annotation-free ordinary named sequence/array/map을 검증하고, 기존 기본 policy 및 기존 public Complete wire/native 호출 방식은 유지한다.
- 상태 **신규 구현 미검증**. [이름·형식 소유 설계](implementation/NAMED_COLLECTION_MODEL.ko.md). anonymous nonplain/복잡한 named metadata, SCC, native→TypeObject 및 Public PSM 연결과 후속 시험은 남아 있다.

- ordinary named collection의 내부 wire→native 입구 `CompleteXcdr2::decode_type_ref_with_named_collections`를 연결했다. 기존 canonical bytes·hash·supplied catalog 검증을 재사용하며, 별도 TypeRef 결과를 반환하는 native 경계에서만 opt-in을 전달한다. 기본 Complete preview 및 wire leaf는 기존 정책을 제공한다. 이 입구의 시험도 보류다.

- Complete ordinary 증거가 각 검증 ID와 canonical body 크기를 함께 보관하도록 확장했다. 동일 ID를 두 번 청구하지 않으며 dependency writer buffer는 재귀 전에 해제한다. TypeInformation과 SCC 크기 정책은 구현 범위 밖이며 새 크기 증거는 미검증이다.

## DAT 고정 Int32 array · 구현, 검증 대기

- `Int32ArraySample.hpp`가 기존 ArrayIndexLayout과 payload allocator를 재사용한다. 전체 명시 초기화, IDL 좌표에서 flat 변환, 값 읽기·쓰기 및 bulk 복사를 제공한다.
- 상태 **신규 구현 미검증**. 암묵적 default/Unknown 물질화, loan, 배열 CDR 연결은 이후 범위다.

## T3 ordinary Minimal evidence · 구현, 검증 대기

- `OrdinaryWireEvidence.hpp`가 도메인별 root/ID/크기 소유권 표현을 공유한다. `MinimalXcdr2Wire::decode_ordinary_evidence`는 기존 Minimal dependency/bytes/hash 검증에서 실제 canonical 크기를 수집한다. SCC와 Minimal flag/order 정책은 기존 범위를 유지한다.
- 상태 **신규 구현 미검증**. 두 도메인의 mapping·TypeInformation wire·광고는 별도이며 결과를 native 승인으로 사용하지 않는다.

- [TypeInformation evidence·광고 클래스/시퀀스](implementation/TYPE_INFORMATION.ko.md)를 추가했다. paired advertisement의 동일 타입 검증 및 S09 SCC size가 선행한다. codec과 Discovery 연결은 미구현이다.

## T3 closure-free ordinary leaf의 동일 타입 증거 · 구현, 검증 대기

- 상위 adapter `OrdinaryLeafIdentifierMapping.hpp`에서 두 exact wire evidence를 받는다. 도달 dependency가 없는 경우 기존 RequireAgreement Minimal projection과 canonical bytes가 일치하면 두 hash의 범위 한정 mapping을 만든다. 논리 판정·SCC 및 비어 있지 않은 closure는 이후 계약이다.
- 상태 **신규 구현 미검증**. [TypeInformation 설계](implementation/TYPE_INFORMATION.ko.md), paired 광고 codec 및 Lookup은 보류한다.

## DAT Int32 collection의 선언 기본값 · 구현, 검증 대기

- fixed array의 implicit 생성과 sequence의 grow는 기존 ScalarSample에서 원소 TypeRef의 type/alias default를 받는다. Unknown 오류는 새로운 값 allocation·발행 전 반환한다. shrink와 명시 값 경로는 기본값이 필요 없다.
- 상태 **신규 구현 미검증**. 일반 구조·map·union 기본값, 외부 공용 PSM과 loan은 다음 범위다.

## T4 동적 Int32 exact decode · 구현, 검증 대기

- 기존 static/dynamic profile에서 Core count/primitive array 읽기를 공유한다. 동적 경로는 대상 snapshot을 비교한 뒤 old/candidate를 같은 값 계정에 넣고 exact read 성공 후 교체한다. 정적 경로도 이 한정 profile에서 typed candidate 한 개를 사용한다.
- 상태 **신규 구현 미검증**. C++ 컴파일, 독립 static/DAT, corrupt-count·trailing·allocation rollback 및 LE/BE byte parity는 나중에 검증한다. 일반 plan, streaming prefix 및 loan은 이번 경로의 범위 밖이다.

## DAT Boolean sequence · 구현, 검증 대기

- `TypedSequenceLayout.hpp`는 이미 있는 sequence schema·alias·bounds 경로를 Int32와 Boolean이 공유하게 한다. `BooleanSequenceSample.hpp`는 0/1 byte block, 명시 bool bulk read/write/append, type/alias default와 byte cap을 제공한다.
- 상태 **신규 구현 미검증**. Boolean wire, 배열, generic layout, loan 및 성능은 후속 검증/구현 범위다.

## T3 TypeIdentifier의 명시 transport prefix · 구현, 검증 대기

- `TypeIdentifierWireExtent.hpp`와 두 기존 codec의 `decode_identifier_prefix`는 호출자가 지정한 extent에 동일 exact parser를 적용한다. 선택한 영역 밖은 transport에 남으며 반환 결과가 소비 길이를 함께 담는다.
- 상태 **신규 구현 미검증**. TypeObject/TypeInformation prefix 및 컴파일·바이트 parity는 후속이다.

## DAT Int32 sequence 읽기 lease · 구현, 검증 대기

- `Int32SequenceSample::ReadLease`가 owner state와 범위·serial을 보유한다. root 파괴 후 권한을 revoke하지만 pin을 내릴 때까지 실제 할당을 유지한다. 직접 쓰기와 decoded stage 교체에서 공통 mutation gate를 적용한다.
- 상태 **신규 구현 미검증**. wrong owner·재반환·root revoke·예산 수명, Boolean/array 및 generic/nested loan과 PSM은 이후 검증 또는 구현이다.

## T4 정적 고정 Int32 array payload · 구현, 검증 대기

- `Int32ArrayXcdr2.hpp`는 고정 extent와 endian을 받아 Core primitive array sizing/read/write를 호출한다. 표본 값, TypeArena 및 동적 plan의 include 없이 flat 순서를 처리한다.
- 상태 **신규 구현 미검증**. array dynamic 바인딩, 일반 generator, 설치·부정 의존·exact byte 시험은 후속이다.

## T4 동적 고정 Int32 array 바인딩 · 구현, 검증 대기

- `Int32ArrayXcdr2Binding.hpp`는 동일 TypeRef·flat extent에서 static direct Core를 재사용한다. array와 sequence의 decoded candidate는 같은 bounded storage 교체 helper를 사용한다. 예산·형식 오류에서 기존 값 보존을 의도한다. sequence의 size 계산도 고정 Core의 sequence 경계를 직접 사용한다.
- 상태 **신규 구현 미검증**. array loan, 다차원 실제 바이트, 독립 소비자 및 기존 array/sequence 영향 시험은 이후다.

- [T4 전체 profile·static/dynamic plan 클래스 및 시퀀스](implementation/WIRE_PLAN_BOUNDARIES.ko.md)에서 기존 fixed proof와 새 IR/plan·generator 책임을 연결했다. S02/S03/S04/S10 및 canonical fixture가 관련 기능의 남은 gate다.

## T4 정적 Boolean sequence · 구현, 검증 대기

- `PrimitiveSequenceXcdr2.hpp`에서 Int32/Boolean exact profile의 count, size, endian, Core bulk 경로를 공유한다. `BooleanSequenceXcdr2.hpp`는 strict 0/1 octet만 허용한다. 기존 이름의 Int32 static/dynamic 진입은 유지한다.
- 상태 **신규 구현 미검증**. Boolean DAT 실연결·부정 값/정규 parity 시험은 후속이다.

## T4 동적 Boolean sequence 바인딩 · 구현, 검증 대기

- `BooleanSequenceXcdr2Binding.hpp`가 동일 native snapshot에서 typed byte block과 static Core 코덱을 연결한다. 예산 안에서 strict 후보를 검증한 뒤 교체한다.
- 상태 **신규 구현 미검증**. 바이트·예산·snapshot mismatch 및 두 검증 scan의 비용은 후속 확인 대상이다.

## DAT Int32→Int32 Map typed entry · 구현, 검증 대기

- `Int32MapSample.hpp`는 기존 declared/local cap과 owner allocator를 재사용한다. 삽입·검색·수정·삭제에서 weak owner와 실제 key/serial을 검증하며 같은 key의 삭제·재삽입을 분리한다. 별도 read token 저장소는 없다.
- 상태 **신규 구현 미검증**. 일반 map key, 실제 loan·public ID 및 map serialization은 후속 범위다.

## DAT scalar union branch · 구현, 검증 대기

- `Int32DiscriminatedUnionSample.hpp`는 기존 TypeView selector와 선언 기본값 권위를 사용한다. Int32 discriminator 및 Boolean/Int32 branch 선택, 동일 branch 값 보존, no-active와 Unknown 실패를 분리한다.
- 상태 **신규 구현 미검증**. 다른 discriminator, 일반 branch storage·loan·public PSM·CDR은 후속이다.

## DAT Boolean 고정 배열 · 구현, 검증 대기

- `TypedArrayLayout.hpp`가 Int32·Boolean의 기존 ArrayIndexLayout 및 element 검사를 공유한다. `BooleanArraySample.hpp`는 명시·기본 초기화, typed flat 및 bulk를 0/1 byte storage에서 제공한다.
- 상태 **신규 구현 미검증**. Boolean array wire와 loan, 배열 불변식·여러 차원·`Unknown` 시험은 후속이다.

## T4 strict Boolean 고정 배열 · 구현, 검증 대기

- `PrimitiveArrayXcdr2.hpp`에서 기존 Int32 고정 array와 Boolean의 exact Core read/write를 공유한다. `CanonicalBoolean.hpp`가 array/sequence의 wire 및 storage 검사 권위를 공유한다. `BooleanArrayXcdr2Binding.hpp`는 동일 native snapshot을 확인하고 동일 예산에서 새 값을 단계 발행한다.
- 상태 **신규 구현 미검증**. static isolation, strict 값·다차원 flat 순서·LE/BE 바이트 및 예산 실패 검증, 일반 plan은 남아 있다.

## T4 primitive standalone 구성의 소스 경계 · 구현, 검증 대기

- `dds::xtypes_static_primitive_xcdr2`는 allowlist가 있는 별도 include root와 고정 Core만 보도록 작성했다. `dds::xtypes_dynamic_primitive_xcdr2`는 원본 adapter, DAT 및 같은 Core를 선택한다. 기존 TypeObject 빌드 격리 경로와 staging 규칙을 재사용한다.
- 상태 **이관 구현 미검증**. 새 후보들은 build-only이며 기존 설치/공개 PSM과 독립이다. CMake 생성·standalone compile/link/negative include와 실제 packaging 검증은 전체 승인 범위 이후다.

- [TypeSupport·Discovery·DDS 조합 클래스 및 등록 시퀀스](implementation/TYPE_SUPPORT_BOUNDARIES.ko.md)를 기록했다. 생성 static/snapshot-bound dynamic, 명시 변환, lookup과 실제 제품 등록의 의존 방향을 구분한다. S05, S09/S12 및 독립 검증은 후속이다.

## DAT native String8 값 · 구현, 검증 대기

- `String8Sample.hpp`는 기존 native UTF-8·octet bound·alias default를 재사용한다. 명시값과 Unknown을 구분하고 새 payload를 같은 예산에 보관한 뒤 swap한다. raw 문자 index/borrow 및 String16·물리 wire는 별도다.
- 상태 **신규 구현 미검증**. UTF-8/경계·allocator·alias provenance 및 공용 PSM 적용은 이후다.

## DAT native String16와 공용 문자열 저장 · 구현, 검증 대기

- `BasicStringSample.hpp`에 기존 String8 storage/Unknown 처리와 String16 UTF-16 code unit 검사·typed allocation을 공용으로 두었다. 두 타입의 진입점과 한도 단위는 구분한다.
- 상태 **신규 구현 미검증**. surrogate 경계, UTF 변경의 native byte/storage cap, 기존 String8 parity 및 wire/public 적용은 후속이다.

## T4 host primitive codec header 생성 · 구현, 검증 대기

- [host generator 책임 및 시퀀스](implementation/HOST_CODEGEN.ko.md)를 따라 `tools/codegen/PrimitiveCodecGenerator.hpp`가 기존 TypeView와 array/variable layout을 사용한다. Boolean·Int32의 array extent 또는 bounded sequence cap을 C++17 정적 codec 진입으로 산출한다.
- generator는 host-only이며 헤더 이름과 owned text만 반환한다. 출력은 별도 Core-backed static include root를 사용한다. topic/representation·명명 정책, 파일 발행, 설치 target, 일반 IR·generator 및 생성 헤더 컴파일은 후속이다.
- 상태 **신규 구현 미검증**. 지원 타입, alias, 한도, 이름 및 반복 출력의 실제 컴파일·시험은 전체 승인 범위 구현 후다.

## DAT 공용 sequence loan과 Boolean 읽기 대여 · 구현, 검증 대기

- 기존 Int32 sequence의 serial, 범위, revoke 및 allocation pin을 `TypedSequenceReadStorage.hpp`로 이관했다. Int32 API 이름을 유지하고 Boolean sequence도 bool 복사 읽기 및 동일한 owner 경계를 제공한다.
- 두 타입의 직접 변경과 wire에서 가져오는 staged 교체를 같은 활성 lease guard로 검사한다. 배열·map·중첩 대여와 공개 PSM의 범위는 별도다.
- 상태 **기존 경로 이관 및 Boolean 신규 구현 미검증**. wrong owner, 반환/폐기, 상한, candidate 보존과 기존 Int32 동작의 컴파일·시험은 후속이다.

## 2026-12-13 KST · 복원 후 고정 배열 읽기 대여

- 입력 복구 HEAD `aa48bb6041dc3e26ccaa8d040c501d5e00a33b85` / tree `058deba6afb359588ab8914ba87d63a8a75b0324`. SHA256SUMS 11/11, bundle/branch/commit/tree 일치. 원격에서 새 checkout 하지 않았다.
- 설계 `668f0dc`의 [공용 typed collection owner](implementation/DYNAMIC_DATA_STORAGE.ko.md#고정-배열-읽기-대여--공용-typed-collection-owner-2026-12-13)를 먼저 기록했다. 소스 `a69455cbad6607f8d43513128730c6c32a0aae93`: 기존 시퀀스 storage를 `TypedCollectionReadStorage.hpp`로 이관하고 기존 이름을 alias로 유지. Int32/Boolean 배열에 동일 read lease, root revoke, allocator pin 및 mutation gate 연결. CMake 헤더 소유권에 추가했다. FlatIndex와 SampleIndex는 분리한다.
- 상태 **이관 및 신규 구현 미검증**. Git diff --check 및 소스 검토만 수행. 컴파일·CMake 실행·시험·CI·push 없음. 배열당 shared state 할당 추가 및 기존 내부 오류 메시지 변경은 이후 회귀/성능 확인 사항이다. 복합/nested/map/write loan, 일반 staging 및 T3/T4 잔여 범위는 미완료다. 전체 D1 NO-GO, 고정 Core 변경 없음.

## 2026-12-13 · DAT 상세 설계 및 빌드/배포 경계

입력 HEAD `9ba7762b768d39f037b4ff436d9b5d3dcb449aa0` / tree `01785e243ce574e012646f5459933a9a68208ff9`; ZIP SHA256 11/11, RESTORE.sh와 Git tree 확인. [복합 값/loan/staging 설계](implementation/COMPOSITE_DATA_DETAIL.ko.md), [빌드·배포 후보](implementation/BUILD_DEPLOYMENT_BOUNDARIES.ko.md). 기존 DAT 계약 및 실제 allocator/typed/map 소스를 대조했다. primitive per-element record 금지, one active loan chain, RAII ancestor revoke, affected-container journal 선택은 내부 상세 후보; DAT.hpp/manifest 동기화와 독립 리뷰 미완. 기존 소스, CMake, 시험, 고정 CDR 미변경. 다음: 선언 델타 정합성, TypeInformation ordinary closure, COMP→IR/DYN/GEN 상세 설계. D1 NO-GO, 컴파일·시험·CI·push 없음.

## 2026-12-13 · 원격 기준 전환 및 DDS 표본 소유권 명시

원격 HEAD `76c5b43005c62eec6b6fa27840028c1e6d52a93c` (기준 1e6f1965 대비 73 ahead, 0 behind)를 확인했다. [DDS HistoryCache 경계](implementation/DDS_HISTORY_BOUNDARY.ko.md)를 추가하고 AGENTS/RESUME/RESTART 및 DAT 상세 설계의 책임을 명확히 했다. 기존 DAT 내부 값 표현·loan·staging 설계는 유지하며 DDS history/instance/QoS/재전송/reader loan의 중복 구현 금지. 제품 소스/빌드 변경 없음, 시험 미실행, S05 ABI 및 D1 보류. 이후 GitHub 원격 HEAD 기준으로 설계 재개.

## 2026-12-13 · DAT 및 ordinary closure 상세 설계

원격 부모 `e67d3f0c99eac85d650526773a604eebd42cb8d7`. DAT.hpp/CONTRACTS.md 본문 동일 확인; [DAT §7](implementation/COMPOSITE_DATA_DETAIL.ko.md)의 내부 주소/typed block/loan/stage 계약, [TypeInformation](implementation/TYPE_INFORMATION.ko.md)의 non-empty ordinary closure class/sequence/budget/acceptance 설계 추가. 기존 SampleStorageAllocator, OrdinaryWireEvidence, OrdinaryLeafIdentifierMapping 및 MinimalProjection 실제 소스 대조. 제품 소스/빌드/고정 Core 불변, 컴파일·시험 미실행. DYN 및 TYPEID/TW/DTO 선언 후속 동기화, 독립 리뷰, 공개 ABI/표준 미결 유지. D1 NO-GO.

## 2026-12-13 · DAT–DYN/TypeInformation 선언 및 원격 인계

부모 `a0fa96283030ca2c7e831ede80f3b31bc5813c0d`. DAT/DYN/TOBJ_DTO/TW/TYPEID 설계 헤더와 CONTRACTS.md 본문 동기화. 기존 VerifiedTypeEvidence에 ordinary graph scope를 보강해 중복 catalog 제거; paired proof와 TW codec 경계를 명시. [WirePlan](implementation/WIRE_PLAN_BOUNDARIES.ko.md) scalar/compound access matrix 및 stage sequence, [TypeInformation](implementation/TYPE_INFORMATION.ko.md) evidence scope 정리. root CURRENT_CHECKPOINT.ko.md 추가. 제품 소스/빌드/고정 Core 불변, compile/test 없음. 다음 COMP/WIRE_SCHEMA, 이후 IR/SIZE/DYN. 독립 리뷰 및 D1 NO-GO 유지.

## 2026-12-13 · TypeCompatibility 설계

부모 `3bf0a756e0c74cbb9077c5c4527f06ad98fca697`. 실제 MinimalTypeObject.hpp, TypeEquality.hpp, RelatedKeyView.hpp 및 기존 R0.34 aggregate/nested review를 대조. [상세](implementation/TYPE_COMPATIBILITY_DETAIL.ko.md): graph knowledge, base/strong verdict와 writer encoding, pair memo conservative recursion, ConversionPlan action/try_construct 분리 및 sequence/state. WIRE_SCHEMA/COMP_NATIVE/COMP_EVIDENCE와 manifest 동기화. SCHEMA adapters의 실제 producer 및 DYN/GEN 소비자 구현 미완. 제품 소스/고정 Core 불변, compile/test 없음. 다음 IR/SIZE/DYN, D1 NO-GO.

## 2026-12-13 · Serialization 상세 설계

부모 bc5405337baeb13467860c104ab74c2bfecd41b6. 고정 dds-cdr 헤더 CdrSizeCalculator/AggregateCodec/CollectionCodec/Encapsulation/CdrBuffer 및 기존 FixedScalarKeyWriter/KeyHash/PrimitiveSequenceXcdr2 직접 대조. [상세](implementation/SERIALIZATION_DETAIL.ko.md): IR knowledge/profile, exact size alternatives, KeyHash threshold witness, opcode mapping, COMP-DAT stage, caller buffer ownership. COMMON/IR/SIZE/DYN과 manifest 동기화. 외부 writable view 미확인 및 S02/S03/S04/S05/S07/S10 유지. 제품 소스/고정 Core 불변, compile/test 없음. 다음 TypeParser/GEN, D1 NO-GO.

## 2026-12-13 · CodeGenerator 독립 후속 범위 결정

부모 b32f7bf1b367941b68a3c313c8d36b927192f861. 사용자 요청에 따라 GEN 자체의 상세 설계/구현/독립 리뷰를 1차 runtime 이후로 이관. [범위 결정](implementation/CODEGEN_PHASE_BOUNDARY.ko.md), 통합 설계 및 배포 경계, 인계 문서 갱신. 기존 primitive generator 보존. STAT/SUP_STATIC 및 공유 계약/fixture 검증은 runtime scope. GEN 전용 지적·gate 추적 유지, 별도 출시 리뷰. 제품/CMake/고정 Core 변경 없음, compile/test 없음, D1 NO-GO.

## 2026-12-13 · TypeParser runtime 설계

부모 99242f09e8dc9f4c159b917036fa550ab4139a8a. 실제 XmlTypeSource.cpp/.hpp, ExternalTypeSource.hpp, IntegerExpression.hpp, ScopedIntegerConstants.hpp, ScopeRegistry.hpp, TypeBuilderCore.hpp 및 이전 XML 리뷰 대조. [상세](implementation/TYPE_PARSER_DETAIL.ko.md): injected provider/bounded resolver, IDL grammar subset, source scope/metadata 및 atomic output, class/sequence/state. FRONT_SPI/FRONT_IDL/FRONT_XML와 manifest 동기화. 기존 XML 및 GEN 소스 보존, GEN DEFERRED_GEN. 제품/CMake/고정 Core 변경 없음, compile/test 미실행. 다음 TypeDiscovery/Support/LanguageBinding, D1 NO-GO.

## 2026-12-13 · TypeDiscovery 상세 설계

부모 f68e04deb443dd2dd02f129fdb2cc85465b32e5d. DCR-007/LOOK_REGISTRY_MATCH_DETAIL, TYPEID/COMP_EVIDENCE 및 실제 OrdinaryWireEvidence/OrdinaryLeafIdentifierMapping 대조. [상세](implementation/TYPE_DISCOVERY_DETAIL.ko.md): Core discovery/RPC 단일 책임, verified metadata store/assembly/pagination, injected registry and pins, endpoint type decision/revision. LOOK/REGISTRY/MATCH 및 manifest 동기화. 기존 제품/고정 Core/CMake 불변, GEN 후속. 실제 Core adapter와 S05/S09/S12/S13/독립 리뷰 미완, compile/test 없음, D1 NO-GO. 다음 TypeSupport/LanguageBinding.

## 2026-12-13 · TypeSupport 상세 설계

부모 a3f1b7a56c734e7dc4f6d60b41d53d7d1c162e90. 실제 PrimitiveSequenceXcdr2/Int32SequenceXcdr2Binding/CompleteTypeObjectBinding 및 DCR-016, DAT/DYN/REGISTRY 대조. [상세](implementation/TYPE_SUPPORT_DETAIL.ko.md): native facade와 DDS metadata composition 분리, static isolation, explicit sample init/profile/reader plan and typed bridge, dual-root advertisement pins, builtin/extension boundary. 4개 설계 계약과 manifest 동기화. manifest DAG/closure text 검증, 실제 컴파일/링크 아님. 제품 소스/CMake/고정 Core 불변. S05/S11/독립 리뷰 미결, compile/test 없음, D1 NO-GO. 다음 LanguageBinding.

## 2026-12-13 · LanguageBinding 상세 설계

부모 1a7735a85b3c8298c8b31346d89f0ef5648bf41b. DCR-011/019, 182-row Traditional inventory, Modern source/doc review, actual traditional/DynamicType.hpp, dds/core/xtypes/DynamicType.hpp/StructType.hpp, BindingMapping/Interop, DAT/FRONT_SPI 대조. [상세](implementation/LANGUAGE_BINDING_DETAIL.ko.md), DAT/7 API 선언 및 manifest 동기화. Existing public DynamicData header absent, actual Core ABI 미제공. 제품/CMake/고정 Core 불변, compile/test 없음. 11 runtime 설계 후보 확보, 다음 전체 정합성/파생 diagram/index/G1–G7 감사; GEN DEFERRED_GEN, D1 NO-GO.

## 2026-12-13 · GEN 상세 설계 및 전체 정합성 자체 감사 1차

부모 81252ac68cac31fd2e18cfb25f8760cc16f3e174. 사용자 최신 지시로 GEN 상세 설계/전체 감사 포함, 구현 우선순위 및 1차 독립 리뷰 제외 유지. [GEN](implementation/CODE_GENERATOR_DETAIL.ko.md), [감사](implementation/INTEGRATED_DESIGN_AUDIT.ko.md), [현재 DAG](implementation/CURRENT_DEPENDENCY_GRAPH.ko.md). 기존 primitive generator 소스 직접 대조. 41 header baseline exact blob 40/41, role 수정, 41/89 DAG/10 boundary assertions, updated closure. TW identifier, WireSchema snapshot, TYPEID evidence access, REGISTRY pair pin 및 GEN 계약 보강. A01–A15 잔여 기록. 전체 derived artifacts 및 source/class/trace audit 미완. 제품/CMake/고정 Core 불변, compile/test 없음, D1 NO-GO.

## ddsgen 명칭 결정

[최신 결정](implementation/DDSGEN_DECISION.ko.md), Python 독립 도구 방향 및 runtime 11개 모듈 경계 기록. 기존 소스/계약 보존, compile/test 없음.

## 교차 계약 후속

[상세](implementation/CROSS_CONTRACT_REFINEMENT.ko.md), ddsgen active graph 분리, paired native registration/static metadata/key binding 설계. 제품 소스/compile/test 없음.

## A08/A13 공통 계약 보강

[상세](implementation/RESOURCE_FAILURE_CONTRACT.ko.md), 실제 Core budget/allocator source 대조 및 5개 선언 동기화. 부분 설계, 실제 구현 및 검증 미완. 제품/CMake/Core 불변, compile/test 없음.

## 공통 TypeSupport 및 개발 명칭 지침

[상세](implementation/TYPE_SUPPORT_COMMON.ko.md), SUP_COMMON and derived support, public vs internal, verified static type projection, idempotent registration. 기존 11 관리 모듈 유지. actual ABI/검증 미완. 제품/CMake/Core 불변, compile/test 없음.

## 공개 TypeSupport/print/CDR 후속

[상세](implementation/TYPE_SUPPORT_PUBLIC_PRINT_CDR.ko.md), 4 headers synchronized, A09 partial, no product/compile/test.

## A11 wire 표준 감사

[상세](implementation/STANDARD_REVIEW_WIRE.ko.md), S03/S04/S10 fresh; 16 decision status, COMMON sync, A11 partial. No implementation or compile/test.

## S03 승인 / Map·identity 감사

[상세](implementation/STANDARD_REVIEW_IDENTITY_MAP.ko.md). User-approved header default only, S01/S02/S06 partial, no product implementation or tests.

## S07/S09 표준 감사

[상세](implementation/STANDARD_REVIEW_KEY_SCC.ko.md), 3 contract headers sync; partial standard evidence; no product implementation/compile/test.

## A14 최신 인벤토리 및 인계

[상세](implementation/SOURCE_INVENTORY_AUDIT.ko.md). 기존 이력 보존, 파일 범위/Blob 대조, 클래스 carry-forward와 역할별 구현 작업표; 실제 class/function audit 미완. No implementation/compile/test.

## 2026-12-13 — A14-B01 primitive collection source audit

부모 `66d88e3ab0becce44432d5a0fa79f444ff0e3699`; [감사](implementation/SOURCE_SYMBOL_AUDIT_B01.ko.md). 11 actual source bodies/blobs, 52 symbol records; 23 신규 runtime 및 13 변경 경로 미완. 기존 typed Core codec/binding 유지, no duplicate implementation. D1 NO-GO; 제품/빌드/시험 변경 없음. 다음 작업은 CURRENT_CHECKPOINT.ko.md 기준.

## 2026-12-13 — A14-B02 collection owner/allocator/Loan audit

부모 `bd047fd44d15ca543fb953f0c2e2d8a7df0f2c19`; [감사](implementation/SOURCE_SYMBOL_AUDIT_B02.ko.md). 9 source bodies/blob match, 172 symbol rows. A14 20/47, 27 remain. Existing same-account replacement and shared preview storage/loan retained. No product/build/test/CI change; D1 NO-GO. Next CURRENT_CHECKPOINT.ko.md.

## 2026-12-13 — A14-B03 native sample source audit

부모 `b09e0f27714d2a69796b52a749ef5dd915672058`; [감사](implementation/SOURCE_SYMBOL_AUDIT_B03.ko.md). 7 current source bodies/blob match, 160 symbol rows, 7 prior class records reconciled. A14 27/47, 20 remain. Structure and collection loan differences retained as preview behavior; generic root authority separate. No product/build/test/CI change; D1 NO-GO. Next CURRENT_CHECKPOINT.ko.md.

## 2026-12-13 — A14-B04 TypeObject wire / identity / key source audit

부모 `d9412b247501359d04cb7034fe8ec1324127fd5b`; [감사](implementation/SOURCE_SYMBOL_AUDIT_B04.ko.md). 9 body/blob match, 187 symbol rows, 3 carry rows matched and 1 historical moved declaration linked. A14 36/47, 11 remain. Shared Core wire and fixed key retained. No product/build/test/CI change; D1 NO-GO. Next CURRENT_CHECKPOINT.ko.md.

## 2026-12-13 — A14-B05 immutable metadata / TypeRef / equality / layout audit

부모 `516f56d497507585b12ec4ce7fc883dfb03a5b0b`; [감사](implementation/SOURCE_SYMBOL_AUDIT_B05.ko.md). 6 body/blob match, 250 symbol records, 20 prior class rows matched. A14 42/47, 5 remain. Existing immutable identity, metadata and declaration layout retained; generic DAT owner separate. No product/build/test/CI change; D1 NO-GO. Next CURRENT_CHECKPOINT.ko.md.

## 2026-12-13 — A14-B06 TypeArena publication and DTO audit

부모 `bd350558d1f599fda7ff22ece514487c9a569630`; [감사](implementation/SOURCE_SYMBOL_AUDIT_B06.ko.md). 2 body/blob match, 451 symbols, 21 prior class matches, 47 DTO moves linked. A14 44/47, 3 remain. Sole semantic publication engine retained, DTO separate. No product/build/test/CI change; D1 NO-GO. Next CURRENT_CHECKPOINT.ko.md.

## 2026-12-13 — A14-B07 native Complete import audit

부모 `af1b20b97d48d0f8417763f1d63238baa1686fcc`; [감사](implementation/SOURCE_SYMBOL_AUDIT_B07.ko.md). 1 body/blob match, 76 symbol records, 3 carry matches, 31 prior DTO moves preserved. A14 45/47, 2 remain. No product/build/test/CI change; D1 NO-GO.

## 2026-12-13 — A14-B08 Minimal projection/compatibility audit

부모 `d07c6c59be400010d979e1e2bae815b7a539ee44`; [감사](implementation/SOURCE_SYMBOL_AUDIT_B08.ko.md). 1 body/blob match, 155 symbol records, 12 carry matches, 16 prior DTO moves preserved. A14 46/47, TypeGraphDraft only remains. S01/S06/S09 and annotation admission discrepancy tracked. No product/build/test/CI change; D1 NO-GO.

## 2026-12-13 — A14-B09 TypeGraphDraft source audit / detailed queue close

부모 `406f7116b15d049fc542027a8c85bdb6ae1e6480`; [감사](implementation/SOURCE_SYMBOL_AUDIT_B09.ko.md). 1 body/blob match, 137 symbol records, 6 carry matches. A14 detailed queue 47/47, not full design/implementation. Existing draft/arena ownership and staged vs validated edits retained. Next active index/diagrams and residual gates. No product/build/test/CI change; D1 NO-GO.

## 2026-12-13 — I01 active source index integration

부모 `e5e104ca2c52579f7c6d36299cafc50c7a23751e`; [index](implementation/active_design/README.ko.md). 1847 unique ledger records, 1640 direct + 207 prior-only; all 382 historical reconciled; 11 group views, 70 prior-only gaps explicit. I02 design declarations/relationships next. D1 NO-GO, no product/build/test/CI.

## 2026-12-13 — I02 current design class and interface diagrams

부모 `1eaf3d2a62c90a266e13f57cf403e81594e6b32e`; [design](implementation/active_design/DESIGN_CLASSES.ko.md). 42 header bodies matched, 41 active/87 edges closure checked; 313 declaration/retained references; 11 module docs and DOT; lexical ambiguity explicit. I03 sequence/state next. D1 NO-GO; no product/build/test/CI or rendered diagram validation.

## 2026-12-13 — I03 integrated sequence and state design

부모 `e0281e782812e144d10ac538217b3286f022ab43`; [flows](implementation/active_design/DESIGN_FLOWS.ko.md). 14 sequence/13 state diagrams, 166 message and 127 transition rows; 145 name-level API links and 44 source blob links. 11 groups covered. I04 review/gates next. D1 NO-GO; no product/build/test/CI or Mermaid render.

## 2026-12-13 — I04 review/gate reconciliation

부모 `d6fe7a2745dec9305923392891874abdf93f0f7a`; [review](implementation/active_design/REVIEW_RECONCILIATION.ko.md). 83 existing review rows, 238 evidence links, all OPEN. 7 gates open, 16 standard rows preserved, 17 State scope refs resolved (3 forward-only). Raw original reports not newly reread. I05 remaining contract and physical/method audit. No product/build/test/CI; D1 NO-GO.

## 2026-12-13 — I05-A actual CMake ownership / physical boundary

부모 `13ed036ab99325769f9ee0b260989461180f6469`; [physical audit](implementation/active_design/PHYSICAL_OWNERSHIP.ko.md). 139 paths/81 detail manifest headers/14 old INTERFACE modules; selected 33 source files/60 literal edges; wire 14/static 13 allowlist closure matched. No physical freeze, no product/CMake/Core changes, no configure/compile/test/CI. I05-B method/remaining contract audit next. D1 NO-GO.

## 2026-12-13 — I05-B / I06 integrated self-review

부모 `48cfe9cf4cebe50a919e50a37f60f30466160b26`; [integrated](implementation/active_design/INTEGRATED_REVIEW_R21.ko.md), [request](implementation/active_design/INDEPENDENT_REVIEW_REQUEST_R21.ko.md). 334 active Status declaration candidate mappings, Q06 consumed discrepancy corrected; 7 open risks, 15 residual items. Independent review candidate with limitations; independent review not executed, D1 NO-GO; no product/build/test/CI.

## 2026-12-13 — Limited Claude review submissions

기준 `fbb717b409a18e82e2a1084d59729aac79108b22`; [Claude limited review](implementation/active_design/claude_review/README.ko.md), 3 independent text packets A/B/C with selected design and actual source excerpts. No independent review yet, D1 NO-GO; no product/build/test/CI change.

## 2026-12-13 — R2.2 독립 리뷰 반영 (current authority)

[현재 R2.2 계획 및 추적](design/r2_2/README.ko.md), [계약 보정 01](design/r2_2/CONTRACT_CORRECTIONS_01.ko.md), [49 관찰 추적](design/r2_2/REVIEW_DISPOSITION.tsv). Reviewer reports received; previous R2.1 "not executed" is historical. D1 NO-GO. 41 active / 86 logical edges. Product one library, 11 groups. Design-only. Read CURRENT_CHECKPOINT.ko.md first. R2.1 generated indices/diagrams are historical until regenerated. Next 02 DAT and typed block/lifetime then 03 static/dynamic serialization.


## 2026-12-13 — R2.2-02 DAT contract update (current)

[DAT authority/typed bulk](design/r2_2/DAT_AUTHORITY_AND_BULK.ko.md). DAT/API_COMMON/DYN contract declarations synchronized; root control vs scoped payload pin, phase/operation matrix, typed bulk Loan/Binding and trusted direct fill/read, arbitrary independent staging removed, make_root success-only consume. Product preview unchanged, no ABI/compile/test. 41/86 logical graph unchanged. Next 03 static publish/receive/attachment/plan disposition, then 04–06 in [R2.2 queue](design/r2_2/README.ko.md). Historical R2.1 indices/diagrams not current; D1 NO-GO.


## 2026-12-13 — R2.2-03 serialization/attachment contract update (current)

[Serialization and attachment](design/r2_2/SERIALIZATION_AND_ATTACHMENT.ko.md). COMMON/STAT/SUP_STATIC/SUP_CONVERT/SUP_DYNAMIC/DDS_COMPOSE contract bodies synchronized. StaticPublishTraits reviewed opt-in, RX policy separate TX, explicit uint16 header set, immutable lease bytes/profile/quota pair, direct written failure corrected, pinned FINAL plan preserved outside XTypes runtime. No second CDR provider; actual link/allocator/trait proof pending. 41/86 unchanged. Next 04 TypeObject/identity/standard/source dispositions, 05 parser/lookup/PSM/physical, 06 regeneration and review. All G1–G7 OPEN, D1 NO-GO; no production change, compile/test.


## 2026-12-13 — R2.2-04 TypeObject/standard/source dispositions (current)

[TypeObject/standard/reuse](design/r2_2/TYPEOBJECT_STANDARD_AND_REUSE.ko.md). COMMON/TOBJ_DTO/TYPEID/TW synchronized; existing DTO alias reuse, no duplicate decoded graph, explicit edition admission and shared budget, C01 numeric sentinel review claim not verified in 1.3 Annex C; C03 local Boolean vs strict wire distinction, C04 IDL predecessor vs descriptor max, C02/C05–C07/C10 product fixes planned. PDF text verified, screenshot failed. 41/86 unchanged. Next 05 parser/lookup/PSM/physical and 06 regenerate current indices/diagrams, then focused Delta Review before D1 approval. All G1–G7 OPEN; no product changes or build/test.


## 2026-12-13 — R2.2-05A/B provider/discovery/binding/physical boundary (current)

[Parser/discovery](design/r2_2/PARSER_DISCOVERY_BOUNDARY.ko.md), [binding/physical](design/r2_2/BINDING_PHYSICAL_BOUNDARY.ko.md). 14 affected contract bodies synchronized across 05A/B. Explicit bounded resolver, strict DOM capability/explicit opt-in, status factories, lifecycle/pin/quota, common private full composition, protected/noncopy bases, null-safe immutable borrows. C09 and other production fixes planned. 41/86 unchanged. Next 06 regenerate current class/method/flow/trace indices/diagrams and cross-check contracts, prepare focused independent delta review. Actual ABI S05, resource proof, standards and G1–G7 open, D1 NO-GO. No product/build/test/CI/Core changes.


## 2026-12-13 — R2.2-06 synchronized design / independent delta review candidate (CURRENT)

[Current R2.2 design](design/r2_2/current_design/README.ko.md), [integrated review](design/r2_2/current_design/INTEGRATED_DELTA_REVIEW.ko.md), [Gemini request](design/r2_2/INDEPENDENT_DELTA_REVIEW_REQUEST_R22.ko.md). Canonical basis c0b4d1ac88dbc5a455a992d9f733b1f4ea2ef3d2; 42/42 body agreements, 41/86 acyclic, 11 module docs/DOT, 365 lexical rows, 337 active nonfriend Status rows, 14 sequences/14 state sources, 108 name links, 83 historical and 49 current observations tracked. 23 historical blob changes explicitly separated; 12 ambiguous text candidates, 159 non-Status candidate lines and 70 prior-only paths not fully verified. S01–S16 candidate admission/exclusion; 8 residual risks. All G1–G7 open; S05 ABI blocked. D1 NO-GO. **STOP at independent review submission; next receive reviewer findings and owner approval, not implementation.** User requested OMG standards and RTI/Fast DDS/Cyclone/OpenDDS comparison plus precise missing file/URL requests. No actual independent R2.2 review, render/compile/test/CI or product/Core changes. R2.1 derived artifacts historical; current_design authoritative derived set. Actual external plaintext package download not yet generated; request/source delta index ready. 

