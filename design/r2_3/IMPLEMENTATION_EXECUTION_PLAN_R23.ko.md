# DDS-XTypes R2.3 구현 실행계획 IMPL-084–170

기준 `aa94e8adc445c9a2aed654435b31dd35d79d4574`의 IMPL-083 원장부터 이어간다. [작업 목록](final_review/IMPLEMENTATION_WORKLIST_R23.tsv), [통합 검토](final_review/INTEGRATED_DESIGN_REVIEW_AND_D1.ko.md), [타입별 지원표](TYPE_OPERATION_SUPPORT_R23.tsv), [DCR](DESIGN_CHANGE_REGISTER_R23.tsv), [구현 진행표](IMPLEMENTATION_PROGRESS.ko.md)를 함께 읽는다. D1 OWNER_APPROVED, 기능별 TECHNICAL_CONDITIONAL_GO를 따른다. 기준 소스의 부분 구현을 재사용한다. 모든 행은 예정 작업과 확인 기준이며 시작점의 미완료 기능 목록을 덮어쓰지 않는다.

- 배치 진척 분모는 87이다. 번호 도달과 기능 완성은 각각 기록한다. 기능 결과는 실제로 다루는 종류·wire profile·진입점과 남은 경계를 적는다. 구현 증거 없는 전체 기능률은 미산정으로 남긴다.
- OMG DDS-XTypes 1.3, C++17 Windows/Linux, 단일 TypeArena·배포 라이브러리, 11 내부 검증 그룹, 고정 `dds-cdr f9363e7a68124da5746da2ca1a2cc6383116c353`를 따른다. 표준 API와 RTI 확장, 선언 최대와 실행 자원 제한을 구분한다. 64 KiB 이상 및 UMAA 규모의 예산·소유권·원자성은 해당 경계에 기록한다. 제품 Core 통합, ddsgen 본체, XTypes 1.4는 제외한다.
- 기본 순서는 번호순이다. 기존 동작에 독립인 부분을 먼저 구현할 수 있다. 의존성 때문에 앞당길 세부 작업은 해당 번호·DCR 근거·나중의 통합 시작점을 원장에 명시한다. 특히 089/090은 기존 arena 정의에서 성립하는 IR까지 먼저 진행하고, 110의 새 evidence contract가 필요한 연결은 110에서 추적한다. 084–088의 Exact에는 실제 도달 가능한 값과 정렬·프레이밍의 증거가 필요하다.
- 각 배치는 소스의 한국어 설명, 필요한 미실행 fixture, 정적 검토 및 DCR, 체크포인트/진행표, 해당 번호의 `[skip ci]` fast-forward 커밋, 원격 HEAD 및 push Actions 조회를 남긴다. 이 요청에서는 WP13 이후에도 configure/build/compile/test/vendor/perf/fuzz/CI 실행을 보류한다. 검토 전 상태는 `SOURCE_EDITED_NOT_BUILT` 또는 `PARTIAL/IN_PROGRESS`로 보존한다.

| IMPL | Worklist | 기능 | 기존 증거 및 시작 조건 |
| --- | --- | --- | --- |
| 084 | WP07 | 복합 bounded sequence 최대 | GraphMaximum와 Core collection framing, 달성 가능성 |
| 085 | WP07 | optional 최대 | GraphSizer optional과 member header, present/absence |
| 086 | WP07 | union 최대 | GraphWriter union과 UnionCases, reachable branch 및 no-active |
| 087 | WP07 | map 최대 | Core map profile와 key domain cardinality |
| 088 | WP07 | 재귀 및 Unbounded | ValueLayout 그래프와 SIZE Knowledge, 반복 가능한 경로 |
| 089 | WP07 | 범용 Serialization IR | IR.hpp와 ValueLayout의 immutable local lowering |
| 090 | WP07 | WirePlan/IR 통합 | WirePlan 및 기존 GraphSizer/Writer/Reader 단일 해석 |
| 091 | WP07 | Bitset wire | BitFieldLayout와 Core scalar, 초과 비트와 profile |
| 092 | WP07 | nested key | CanonicalKeyProjection과 동일 layout provenance |
| 093 | WP07 | variable key | CanonicalKeyProjection과 표준 key 선택·길이 |
| 094 | WP07 | KeyHash/max key | BoundKeyHash, Core canonical BE 및 padding/MD5 |
| 095 | WP07 | framing/representation | DynamicTypeSupport 및 실제 encapsulation/profile |
| 096 | WP07 | static primitive | StaticScalarCodec checked trait 및 대상 목록 |
| 097 | WP07 | static string/collection | pinned Core sequence/text 및 선언 한도 |
| 098 | WP07 | static struct/union/map | 공통 IR과 명시 traits, one-engine parity |
| 099 | WP07 | static optional/원자 발행 | 실제 storage ownership, stage와 실패 불변 |
| 100 | WP07 | static/dynamic sizing·직렬화·print_data | SIZE/DYN/STAT/TXT의 공용 관찰과 exact proof |
| 101 | WP05 | TypeIdentifier | TypeIdentifierWireExtent와 기존 DTO, discriminator 정상화 |
| 102 | WP05 | Minimal | 기존 Minimal wire DTO와 projection, member hash |
| 103 | WP05 | Complete | 기존 Complete wire DTO와 metadata provenance |
| 104 | WP05 | canonical serialization | 기존 Minimal/Complete Core wire leaf, canonical bytes |
| 105 | WP05 | EquivalenceHash | 기존 canonical hash 도우미, 정확한 profile 입력 |
| 106 | WP05 | SCC graph | TypeGraph 및 기존 closure, 정규 순서와 budget |
| 107 | WP05 | SCC identifier/hash | SCC 규약과 TypeIdentifier/EquivalenceHash, 동일 component |
| 108 | WP05 | TypeInformation | TypeIdentifier 및 dependency evidence, 제한과 순서 |
| 109 | WP05 | import | TypeObjectImport와 TypeGraphDraft, 단일 arena 발행 |
| 110 | WP06 | WireSchema/NativeSchema | WIRE_SCHEMA/SCHEMA_NATIVE와 기존 immutable view; 충족 시 089/090 연결 |
| 111 | WP06 | primitive/string assignability | 기존 assignability와 원본·대상 방향 |
| 112 | WP06 | collection assignability | view/assignability를 연속 재사용, bound/key |
| 113 | WP06 | struct/union assignability | member ID·label·key와 실제 분기 |
| 114 | WP06 | TryConstruct/ConversionPlan | COMP_NATIVE/COMP_EVIDENCE 및 plan과 status |
| 115 | WP06 | 진화·변환 실행 | NativeData stage, rollback과 candidate publication |
| 116 | WP08 | parser interface | FRONT_SPI, frontend source와 resolver/allocator |
| 117 | WP08 | lexer | 기존 frontend/파일과 token limits 및 위치 |
| 118 | WP08 | primitive/alias | TypeGraphDraft와 scoped type resolver |
| 119 | WP08 | collections | 기존 builder와 bound·차원 |
| 120 | WP08 | struct | aggregate resolver, 선언 ID와 owner/atomicity |
| 121 | WP08 | union | UnionCases와 declaration label/default |
| 122 | WP08 | enum/bitmask/bitset | 기존 graph metadata 및 범위 검사 |
| 123 | WP08 | annotations | scope 선언과 site owner |
| 124 | WP08 | scope | ScopeSession/ScopeArena, 이름 조회 경계 |
| 125 | WP08 | constants | 기존 scope constants와 검사된 식·형 변환 |
| 126 | WP08 | include/preprocessor | 명시 provider와 path/byte/work caps |
| 127 | WP08 | forward/recursive | resolver·graph 연결 및 cycle policy |
| 128 | WP08 | XML parser/resources | XmlTypeSource의 외부 자원·크기 경계 |
| 129 | WP08 | XML type/annotation/module | 공통 builder와 owner site |
| 130 | WP08 | arena integration | TypeGraphDraft commit과 실패 시 기존 state 보존 |
| 131 | WP09 | common API/status | BindingMapping과 API_COMMON per-method |
| 132 | WP09 | Traditional factory | API_TRAD 계약과 공용 builder/storage |
| 133 | WP09 | Traditional builder | TypeGraphDraft, Default/ID 정책 |
| 134 | WP09 | Traditional type | TypeRef provenance 및 수명 |
| 135 | WP09 | Traditional descriptors | API_TRAD owner와 사용자 소유/복사 |
| 136 | WP09 | Traditional data factory | NativeData store 및 갱신 실패 원자성 |
| 137 | WP09 | Traditional data | BindingDataReference와 주소별 매핑 |
| 138 | WP09 | Traditional loan·collections·complex | NativeData와 안정적인 권한/수명 |
| 139 | WP09 | Modern type | API_MODERN과 TypeRef |
| 140 | WP09 | Modern struct·union | TypeGraphDraft/UnionCases |
| 141 | WP09 | Modern collections·primitive | 공용 layout·kind와 wrapper 타입 |
| 142 | WP09 | Modern annotations·members | graph owner/status와 copy/lifetime |
| 143 | WP09 | Modern data | BindingDataReference와 정확한 status/exception |
| 144 | WP09 | Modern provider·interop | BindingInterop, provider lifetime |
| 145 | WP09 | 양쪽 mapping·lifetime audit | API_INTEROP_FULL 등 per-method, RTI 분리 |
| 146 | WP10 | registry | REGISTRY와 immutable support identity |
| 147 | WP10 | TypeObject | WP05 verify evidence와 publication gate |
| 148 | WP10 | dependencies | bounded TypeInformation와 immutable dependency graph |
| 149 | WP10 | TypeLookup DTO | LOOK/R23-07의 실제 요청 응답 필드 |
| 150 | WP10 | TypeLookup service | registry, correlation, 미확인 evidence 차단 |
| 151 | WP10 | TypeLookup timeout | 주입 clock/limit 및 race 처리 |
| 152 | WP10 | type consistency | WP06 방향성과 적용 가능한 정책 |
| 153 | WP10 | representation QoS | WP07의 admission matrix와 표준 mapping |
| 154 | WP10 | endpoint matching | MATCH와 type/representation 결과 일관성 |
| 155 | WP10 | discovery integration | 목업 transport 경계, 실제 neutral DTO/registry 연결 |
| 156 | WP11 | TypeSupport contract | SUP_COMMON와 DDS_COMPOSE, 정확한 타입/owner |
| 157 | WP11 | static TypeSupport | SUP_STATIC 및 검토된 trait |
| 158 | WP11 | dynamic TypeSupport | DynamicTypeSupport와 one-engine |
| 159 | WP11 | conversion | ConversionPlan과 atomic publication |
| 160 | WP11 | registration | registry immutable support와 identity |
| 161 | WP11 | built-ins | 실제 executable 등록/해제 경로 |
| 162 | WP11 | to/from | 형 매핑과 유효한 candidate |
| 163 | WP11 | get/set | 공통 engine, 소유권과 실패 시 무변경 |
| 164 | WP11 | ownership | allocator·loan 및 Core references lifetime |
| 165 | WP09/WP11 | public ABI | 표준 API/RTI 확장 분리, 정확한 lifetime/status |
| 166 | WP01/WP11 | common limits | OperationBudget, >=64 KiB 및 UMAA 입력 적용 |
| 167 | WP04/WP11 | DynamicData | 지원 type-operation과 storage/accounting/loan 통합 |
| 168 | WP12 | single-library CMake | 기존 배포와 fixed Core reuse, C09 보존 |
| 169 | WP12 | 11-group isolation configuration | 검증 그룹과 실제 의존성 구성, 실행 보류 |
| 170 | WP13 | 전체 소스 감사 | WP01–WP12 항목별 소스·제외·독립 검토, WP14 금지 |
