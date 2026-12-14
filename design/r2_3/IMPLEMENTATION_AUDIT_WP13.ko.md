# 2026-12-14 IMPL-170d — 소스 5배치 후 정적 감사

소스 `e729e414360c793ab6b4938dd03d1faee31ab51e`까지 IMPL-123ag/123ah/157s/123ai/123aj 개별 푸시. 정적 확인: `IdlTypeParser.hpp::custom_metadata`는 optional lexical 재평가에 generic `work`를 넘긴다. `Binary128Literal::parse`의 113비트 significand 계산은 작은 schema의 `work`를 초과할 수 있고 descriptor `std::length_error`가 그대로 전파된다. IMPL-123ag의 `@Quad(1.5)` fixture는 이 경로가 남아 있으며 미실행이다. 다음 첫 배치 IMPL-123ak에서 Float128의 bounded descriptor replay와 typed-only fallback을 분리하고, 양쪽의 진짜 파서/attachment 예산 오류는 보존한다. 실제 컴파일·시험 근거는 없다. WP13/WP14 OPEN.

# 2026-12-14 IMPL-157m — 후속 10개 배치 인계

- 시작 HEAD c21bcd562b5039c0deb95574600de2e1db229467. IMPL-123w 68ef392 / 123x 824221f / 123y af2c711 / 123z bae82a4 / 123aa 528fb1a / 157i e704d28 / 157j ffc8510 / 157k 7ffe3c2 / 157l 39612af / 157m 원격 HEAD 확인. 개별 [skip ci] 비강제 push, DCR-277~286.
- IDL: 단일 literal의 descriptor 재평가 기반 provenance, 기존 builtin occurrence chronology, canonical annotation 재정의, alias/collection/parameter custom site 연결. 복합식 원문, explicit builtin descriptor 값 및 module scope metadata, annotated redefinition 동등성 등 미완.
- 정적: Int32/Boolean bare collection XCDR1/2 explicit version 연결, 80004-byte 정적/동적 교차 fixture, FINAL XCDR2 optional 최소 frame/alias guard, field descriptor 중복 검증, 제한된 진단 formatter. 전체 PSM/ABI/IDL field completeness/실제 allocator peak 및 vendor/performance 증거 미완.
- configure/build/compile/test/CI 미실행. SCC advertised extent 및 Bitset wire 독립 표준 근거 대기. WP13/WP14/G1–G7 OPEN.
- 후속 후보 10개(새 HEAD 및 계약 확인 후 확정): IMPL-123ab explicit builtin descriptor provenance, 123ac module scope builtin metadata, 123ad enum/bitmask extensibility lowering, 123ae Float32/64 annotation parameter, 123af Char/WChar annotation parameter, IMPL-157n static text typed 접근, 157o static text 진단, 157p reviewed FINAL typed get/set, 157q FINAL 최대 wire 크기/optional cap 계약, 157r 제한된 APPENDABLE static compound codec 연결 검토. SCC advertised extent 및 Bitset wire는 독립 표준 근거 전 OPEN.

# 2026-12-14 IMPL-157h — 후속 10개 배치 인계

- 시작 HEAD 9bc20403447c5ff3332b9775c05a7139ffdd318f. IMPL-123q 4e02047 / 123r 9f3c9b8 / 123s 08f24af / 123t c048e2f / 123u d7e80b6 / 123v 5862ba7 / 157e 16f07d5 / 157f 138c8d9 / 157g 32d8b15 / 157h 원격 HEAD 확인. 개별 [skip ci] 비강제 push, DCR-267~276.
- IDL: 공통 omission/spelling subset, bare provenance, custom 상대 순서, Boolean 상수, 단일 String/WString literal, enum identity, discriminator site 연결. explicit 원문과 builtin occurrence, 재정의 및 전체 parameter/site 미완.
- 정적: explicit canonical Boolean octet collection, Int32/Boolean typed sequence 및 array, 명시 검토된 FINAL field pack 공통 TypeSupport 연결. collection XCDR1, full descriptor/ABI, allocator peak, 전체 validation 및 vendor evidence 미완.
- 실제 빌드/시험/CI 미실행, SCC advertised extent 및 Bitset wire 근거 대기, WP13/WP14/G1–G7 OPEN.
- 후속 후보 10개(새 HEAD 및 계약 확인 후 번호 확정): IMPL-123w explicit lexical provenance, 123x builtin occurrence 순서/적용 보존, 123y annotation 재정의 검증, 123z collection/alias base annotation, 123aa parameter annotation site, IMPL-157i 정적 collection XCDR1 연결 가능성, 157j 64KiB 초과 정적/동적 공통 TypeSupport fixture, 157k static FINAL optional/cap fixture, 157l static compound descriptor/필드 중복 검증, 157m static diagnostic format. SCC 광고 크기와 Bitset wire는 독립 표준 근거 전 OPEN.

# 2026-12-14 IMPL-157d — 10개 배치 인계

- 시작 HEAD 7ae4e60960152fc07162ae4f81f5c7b7fe1d10f4. 123i bde0175 / 123j 2cf18f3 / 123k d5b5d90 / 123l feac256 / 123m d1e79f6 / 123n 64a4410 / 123o fbe8951 / 123p 4542fd2 / 157c a2d443a / 157d (원격 HEAD 확인). 각 배치 별도 [skip ci] 커밋. DCR-257~266 독립 검토 대기.
- custom application은 기존 ScopeArena 및 attachment/metadata 경계 재사용. Boolean/정수와 지원된 site 부분 구현. lexical provenance, 다른 parameter kind 및 생략 정책은 미완료.
- 정적 Int32 sequence/array TypeSupport의 bare XCDR2만 연결. 나머지 collection, XCDR1, typed 접근, 실제 메모리 peak 검증 미완료.
- 정적 소스 검토 및 fixture 작성만 수행. configure/build/compile/test/CI 미실행. SCC 광고 크기와 Bitset wire 독립 표준 근거 대기. WP13/WP14 및 G1–G7 OPEN. 87/87은 번호 진행이며 제품 기능 완료가 아님.
- 후속 후보 10개(새 HEAD/계약 재확인 후 확정): IMPL-123q omission/name-case 정책 및 DCR, 123r lexical provenance/occurrence 순서, 123s Boolean scoped constant, 123t string/wstring parameter, 123u enum parameter, 123v union discriminator 적용 위치, IMPL-157e canonical Boolean collection binding, 157f bounded typed sequence get/set, 157g fixed typed array get/set, 157h FINAL struct static TypeSupport 연결 가능성/계약 검토. SCC 광고 크기와 Bitset wire는 별도 독립 표준 근거 확보 전 OPEN.

# 2026-12-14 WP13 종료 인계

- 이번 창 소스 42개 개별 커밋. 아래 IMPL-170b 감사에 추가되는 IMPL-123g `8903987b9ccba6f4ffb1dbc2dcf009e87edf4021`는 builtin 단일 named value 구분을, IMPL-123h `ebee6ce8222d8b2fa20fade7a882b03ad616a50b`는 Boolean·정수 annotation parameter 선언과 명시 default의 scope 결속을 추가했다. 두 push Actions 조회는 각 0건이며 fixture는 미실행이다.
- DCR-255/256 독립 검토 대기. custom application, 재정의, 나머지 kind는 미완료다. WP13/WP14 및 G1–G7 OPEN. 부모 실측 5시간 19%, 주간 18%에서 신규 작업을 중단했다. 미커밋·미푸시 소스 없음.

# 2026-12-14 WP13 후속 소스 감사

- 시작 원격 `9b192137f01eca5370200c3949a4f76a90cb4d37`, 현 소스 `c8594037ff97e625b6aae0d1ad142a7c7781e1b5` 및 tree `ad7f0a2d5d5fe5cc7b17bfbb1a2a34078c7e88e0`. 브랜치 `xtypes-redesign-r2-1-impl-wire`만 사용했다.
- 이번 세션 개별 소스 commit 40건. 모두 `[skip ci]` 비강제 push와 SHA 확인, 해당 push Actions 조회 0건. 실제 소스 외 별도 로컬·미커밋·미푸시 변경 없음.
- 계정 시작 부모 실측 5시간 100%, 주간 30%. 하위 작업은 사용량 직접 조회 불가. 적용되는 창 잔여 15% 기준 전에 정리하는 사용자 정책 유지.
- 원장 기록 40건은 87/87 번호 이후의 후속 배치다. WP13 완성 gate와 WP14, G1–G7은 열려 있다. 컴파일·빌드·시험·CI·vendor/perf/fuzz·렌더 미실행.

| 영역 | 저장된 실행 경로의 범위 | 먼저 이어갈 부분 |
|---|---|---|
| WP05·WP10 SCC/조회 | raw Complete/Minimal·ordinary/SCC 후보 해석과 기존 strict/hash/projection/원본 대조, exact mixed closure의 atomic 저장·조회, request deadline, ordinary root 크기 대조 | SCC advertised extent 해석과 전체 TypeInformation 광고/paired registry pin, peer-bound continuation·RPC correlation·수신 assembly는 미완료. `OrdinaryTypeInformation.hpp`, `TypeDiscoveryXcdr2.hpp`, `TypeLookupStore.hpp` |
| WP06 원격 schema/QoS | one snapshot ordinary projection과 지원 SCC 재귀·외부 edge·ordinary alias, primitive discriminator union, 검증된 verbatim 일부, native/remote 및 같은 SCC identity의 advisory와 enum-domain union KeyHolder | 상속 SCC, 확정할 수 없는 enum source/builtin, 다른 SCC identity coercion 및 실제 endpoint revision/선택 표현 commit. `TypeDiscoveryXcdr2.hpp::Projection`, `WireAssignability.hpp` |
| WP08 IDL | 행 첫 restricted include, 독립 typedef 목록, enum @value/@default_literal 및 bitmask @position/@bit_bound에 bounded lexical 정수식 | 범용 annotation declaration, source occurrence 자체 및 named parameter, 전처리/라인 splice, XML custom/DOM·UMAA. `IdlTypeParser.hpp::aggregate_annotations`와 `frontend/xml/XmlTypeSource.cpp` |
| WP04·WP09 양쪽 PSM | 같은 선언의 complex 값 복사/발행, 활성 source loan의 독립 clone, 반환 실패와 scope 보존 | volatile/readonly·suspended loan, 경로/optional의 독립 검증, 표본 allocator peak 및 최종 공개 ABI. `BindingDataReference.hpp`, `NativeData.hpp` |
| WP07·WP11 · WP12 | 기존 static text codec의 공통 TypeSupport 연결, shared scalar diagnostics, exact-layout native copy, 80,004-byte 입력의 미실행 copy fixture | 일반 static collection/compound, Bitset wire, 최대치/KeyHash 증거, 최종 shared DLL/SO·install 및 Windows/Linux, fixed dds-cdr link-map |

DCR-215–254는 batch별 독립 검토 대기. 새로 확인되지 않은 표준 해석을 채우지 않는다. 다음은 `OrdinaryTypeInformation.hpp`의 SCC dependency advertised extent 기준을 독립 근거에 대조한다. 결과가 미확정이면 `StaticTypeSupport.hpp`의 이미 증명된 primitive collection을 공통 소유 실행에 연결하거나 `IdlTypeParser.hpp`의 확정된 annotation 경계를 진행한다. 현재 승인 범위에서는 configure/build/compile/test/CI를 수행하지 않는다.

### 이번 창 소스 추적

- IMPL-108v `49c09ebf1286dc1bc0bbb8a223fbc8c3ba900f04` · push Actions 0
- IMPL-108w `438c7a9de8af63169cdb09b2b3567f1f727055ab` · push Actions 0
- IMPL-108x `484dd9ab6164fb823c33952dee9b7cc3f369f5c9` · push Actions 0
- IMPL-110o `610152bdc4c998d8ed2ffd33f4910dd15120027a` · push Actions 0
- IMPL-113u `f15f60298db24599d1ebf2959d6bdff34dc814e8` · push Actions 0
- IMPL-113v `d811f535ee6854d85ae3e5cb6c37e06829efe292` · push Actions 0
- IMPL-108y `a1502da0530470b94af963cc665404ceffb0bb52` · push Actions 0
- IMPL-113w `f30421175fd6ba99081ead05bc186583a2e8a60f` · push Actions 0
- IMPL-108z `4878204e1b20fca3f6f7187bb269a3b18607deea` · push Actions 0
- IMPL-108aa `17cec7ab5c216d4527efc6d51aa0077eaccb7738` · push Actions 0
- IMPL-108ab `5167a0e0587d119b913f8e54d19861c5b9b98281` · push Actions 0
- IMPL-110p `d3fdbee83e96f7d7a4251a71b0542eb17ab09f29` · push Actions 0
- IMPL-126b `c0f5db788a8468ea72dd947314e0edb86ed013fd` · push Actions 0
- IMPL-138b `9525ea11e55959bd4dbf9b2f8973a30c34b5c4ca` · push Actions 0
- IMPL-143b `5b9c96d2c98e7085a3d77344540c984e13ca6072` · push Actions 0
- IMPL-145b `11d60adaa0e75cb4596ae5f252931a6d775330c6` · push Actions 0
- IMPL-118b `be3ca7bc636af2fcccc8cd925bda6a35dbf4659a` · push Actions 0
- IMPL-123b `7c7dd8e3b39ce42cf968fb0d5fb8a56e35efa445` · push Actions 0
- IMPL-123c `4a0abe862805da1065e7901783e7751edb688aae` · push Actions 0
- IMPL-123d `85b31d41fdc2b6db477f2080decea9de898e39a0` · push Actions 0
- IMPL-108ac `e7504c575364ac2d7875495a8efe7ddde2d910e2` · push Actions 0
- IMPL-110q `0208265c156f62e0cb88df773921b8a93ad32231` · push Actions 0
- IMPL-110r `26fe82abccb7090c1237f8bcdd56274e3be0c74f` · push Actions 0
- IMPL-110s `048f9b61eb617d0adea881a57e6c0ba6638971b2` · push Actions 0
- IMPL-110t `f30cbede860c0faea446322af75ca7799fbeecdc` · push Actions 0
- IMPL-110u `9ba65e6d153c6cb711a44ab86fb4cfee4dfcf383` · push Actions 0
- IMPL-110v `8cbdf761417c14edf78c387886c9c4d7e1afb3d4` · push Actions 0
- IMPL-113x `025647cd20e279568a47b77bc53b88a80503fe22` · push Actions 0
- IMPL-110w `ea5ee2d897d348203c6667426197abdda224a8e1` · push Actions 0
- IMPL-110x `c7d53a9b868979e7a85a177fa1305d14302f6e73` · push Actions 0
- IMPL-113y `be2c209affac86fe3c5f3a0b66798e8b83b7180f` · push Actions 0
- IMPL-110y `8a23bcb7996ccb265c5b14c39139b1835749de66` · push Actions 0
- IMPL-110z `53966018fdadb69e415b0fa22727a3f2bbb190b2` · push Actions 0
- IMPL-157b `e1dbc53f4dd8e385e106edbbf684928b5e01fa57` · push Actions 0
- IMPL-123e `1e584f12753e395e1d54f55d08145dc9c44d79f3` · push Actions 0
- IMPL-138c `02d91373dbeff4ab3cdb8cfa476ec5fa92d5e3f2` · push Actions 0
- IMPL-100b `601e154c6d9632bf5b4794d36a457083ac67e2f7` · push Actions 0
- IMPL-163b `4155ed974b5cfcb4b3e7632a392fb0400eb9abeb` · push Actions 0
- IMPL-163c `e1a1eeead396f1eb5f15d112f28779470ca00ed1` · push Actions 0
- IMPL-123f `c8594037ff97e625b6aae0d1ad142a7c7781e1b5` · push Actions 0


# R2.3 WP13 소스 감사와 재개 인계

- 저장소 `ryudegel/dds-xtypes`, 유일한 쓰기 브랜치 `xtypes-redesign-r2-1-impl-wire`.
- 시작 원격 `8bad7111ae0ea9ad673722bb6f489d8fbca43c73`. 마지막 소스 `10392eb2d532e3c48c244025cb76aa119cbca27e`, tree `3c2d8866a3046ea5228eef78d31a05b1973b69de`. 이 감사 레코드는 별도 `[skip ci]` 커밋이다.
- 전체 IMPL 번호 084–170 87/87 도달. 이번 창에서 소스 배치 124–169는 각각 정상 push했고 해당 push Actions를 조회했다. 각 조회에서 실행 0건이었다. 번호는 작업 기록 수이며 기능 완료율은 미산정이다.
- 고정 dds-cdr `f9363e7a68124da5746da2ca1a2cc6383116c353`. 이번 창은 Core와 다른 브랜치에 쓰지 않았다. 외부 제품·DDS transport·ddsgen·XTypes 1.4는 기존 제외 범위다.
- 종료 전 부모 확인 5시간 21%, 주간 31%. 잔여 15%에 닿기 전 저장으로 전환. 직접 조회 수치 없음. 작업은 GitHub 객체와 활성 브랜치에 저장했으며 별도 로컬·미커밋·미푸시 소스 없음.

## 정적 근거와 미완료

마지막 소스 트리에서 실제 내부 헤더 108개와 CMake 원장 108개의 목록이 일치했다. 중복 항목은 0개였고 WP01–WP11 선택 정의 11개를 확인했다. 이번 창에 변경된 내부 헤더 18개의 직접 include를 소유/의존성 원장과 대조한 범위에서 불일치를 찾지 못했다. GitHub 소스 트리에 push 워크플로 파일은 없었다. 소스와 Git 메타데이터 점검 범위이며, 생성 이후 include 폐쇄, 컴파일 또는 실행 적합성은 미검증이다.

| 관리 그룹 | 저장된 실제 코드 범위 | 남은 요구·gate |
|---|---|---|
| WP01 Common | `OperationBudget.hpp` 누적 한도, CDR 예약 및 공통 `TypeSupport::serialize_into` | storage·Core 포함 실제 후보 peak 계측, 할당 결함주입, 80,004바이트 fixture와 UMAA 규모 검증 |
| WP02 TypeModel | 한 TypeArena, graph 다중 root와 parser 후보 발행 | 전체 SCC/forward/Unknown·실패 보존의 통합 및 DAG/metadata 검증 |
| WP03 TypeBuilder | `TypeBuilderCore.hpp` 명시·암시 ID와 owner 사이트, scope와 IDL/runtime 경계 | alias·유니온 IDL 변형과 범용 annotation/default/range 계약의 전체 범위 및 독립 검토 |
| WP04 DynamicData | 실제 typed storage, 지원 loan·optional·복합 사본, 공통 실행 wrapper의 live root | 복합 write/clear, 범용 union/map·중첩 collection, allocator peak 및 활성 loan failure matrix |
| WP05 TypeObject | Complete/Minimal canonical body와 ordinary 증거, leaf pair TypeInformation | IMPL-108 비단말/unknown count·짝과 SCC 증거 및 표준 wire TypeInformation. 재구축 import가 원본을 증명하지 못하는 경우 유지 |
| WP06 TypeCompatibility | WireSchema/NativeSchema 일부, 방향성 leaf·지원 FINAL, staged 변환 | IMPL-110 remote evidence, IMPL-113 복합/재귀·mutable·키·정책, conversion 범용성 |
| WP07 Serialization | 지원 최대 계산·공통 IR 및 fixed Core codec, 제한 static text/FINAL·optional, Boolean/정수 진단 | IMPL-091 Bitset sample wire, IMPL-097/098 범용 static collection·union/map, IMPL-100 compound print 및 일반 형상/representation. 정확한 framing까지 증명한 경우에만 Exact |
| WP08 TypeParser | IDL lexical/FQN·reopened module·상수·제한 include·forward, XML resolver/부분 주석, atomic arena | IMPL-123 일반 annotation, IMPL-126 전처리와 include 변형, IMPL-128 DOM/grammar, IMPL-129 custom/XML 완성 범위 |
| WP09 LanguageBinding | Traditional/Modern 각각 preview, 공통 모델·복합 읽기·TypeProvider/interop | S05-A/B/C 실제 normative 시그니처·출력/loan·설치·툴체인 ABI, 내보낸 표면과 양쪽 소비자 검증. IMPL-133 이동 불가 fixture는 IMPL-134에서 정적 교정 |
| WP10 TypeDiscovery | ordinary 검증 store/registry·의존 페이지·동기 시한 및 endpoint advisory | S05-D 전체 pair/SCC, atomic 배치/closure pin, peer-bound continuation·RPC correlation/assembly 및 실제 Core endpoint commit |
| WP11 TypeSupport | 공통 소유권과 static scalar/dynamic 지원 subset, atomic to/from·get/set·native 변환, 검증된 execution pin 및 단건 String 후보 | static↔dynamic 복합/KeyHash/print, Bytes/키형·전체 built-in atomic enable, static 등록 proof, 소유/할당 및 공개 ABI |
| WP12 Physical packaging | C09 generated allowlist, 단일 archive opt-in, 11 그룹 선택·헤더 구성 | 공유 DLL/SO export·link map·설치 결과·Linux/Windows와 기존 Traditional/Modern 설치 소비자. archive 구성만으로 최종 단일 shared 제품을 완료 처리하지 않음 |

DCR-082, 088, 089, 091, 099, 101과 IMPL-113/123 및 이번 창의 DCR-116–161은 독립 검토 대기다. S05-A–E와 G1–G7은 열려 있다. S05-F의 실제 외부 제품 통합은 기존 보류다. 이전 제품 코드·검증 숫자는 원 SHA의 이력으로만 사용한다.

## 새 창의 첫 작업

1. 활성 브랜치의 실제 원격 HEAD와 `AGENTS.md`, `CURRENT_CHECKPOINT.ko.md`, `IMPLEMENTATION_EXECUTION_PLAN_R23.ko.md`, `IMPLEMENTATION_PROGRESS.ko.md`를 읽는다. 기존 코드를 반복하지 않는다.
2. IMPL-108·110의 교차 잔여에서 시작한다. `adapters/dds_cdr/OrdinaryTypeInformation.hpp::describe`의 leaf-only 정책, `OrdinaryWireEvidence.hpp::dependency_page`, `include/dds/xtypes/detail/{TypeLookupStore,WireSchema,NativeSchema}.hpp`를 대조한다. 검증된 paired non-leaf root와 정확한 도달 dependency extent 계약을 먼저 확정해 하나의 실제 경로로 이어간다. unknown/missing total이나 SCC는 추가 근거를 확보하기 전 완료 처리하지 않는다.
3. IMPL-113의 구조체/유니온 정책과 IMPL-123/126/128/129의 grammar·소스 계약, WP04/WP10/WP11 미충족과 WP12 shared 설치를 이어서 추적한다. IMPL-091의 sample wire 규칙은 승인된 해석을 확보한 뒤 진행한다. IMPL-097/098/100은 기존 제한 codec을 확장한다.
4. 한 TypeArena·한 내부 엔진·기존 Core·C++17 Windows/Linux·11 관리 그룹을 유지한다. 작은 검증 가능 배치마다 소스·진행표·DCR·체크포인트를 `[skip ci]` 비강제 push하고 실제 HEAD를 다시 확인한다. 현재 요청으로 configure/build/compile/test/vendor/perf/fuzz/CI·렌더를 시작하지 않는다. 사용자가 정한 순서는 전체 구현 및 WP13 승인 후 컴파일, 모듈 시험, 통합 시험과 나머지 release 검증이다. 새 창의 한도는 그 시점의 사용자 지시와 실제 관측값을 따른다.

이 창에서 수행한 동작은 소스·Git metadata·워크플로 조회와 커밋·push다. 컴파일, 빌드, 시험, golden/vendor/performance/fuzz 실행 및 CI 시작은 없었다.

## 2026-12-14 후속 IMPL-108a

부모 `57a0c237082c16398a98667c448859cb5f1da9a7`. 기존 OrdinaryTypeInformation::describe leaf 경로를 보존하고 describe_closure를 추가했다. Complete/Minimal canonical root 및 ordinary reachable dependencies를 기존 wire 검증기로 재검증하고, 공급된 CompleteToMinimalIds의 모든 도달 mapping을 RequireAgreement projection과 Minimal 정규 본문 exact 비교로 확인한다. 각 domain의 root 크기·known distinct dependency total·dependency serialized body extent를 성공 이후 발행하며 하위 허용량은 OperationBudget에 선차감한다. 지원 non-leaf paired sequence/alias, 매핑 누락 및 예산 실패 fixture 작성·미실행. DCR-162 독립 검토 대기. SCC, unknown/missing total, annotation closure 차이, 표준 TypeInformation wire, IMPL-110 remote schema 및 실제 allocation peak는 미완. 다음: 검증된 ordinary Complete closure의 원격 WireSchema projection을 기존 WireSchema에 연결하되 native import로 원본 증거를 대체하지 않는다. 계정/Codex 잔여량 직접 조회 불가; 작은 배치 저장 후 중단. configure/build/compile/test/vendor/perf/fuzz/CI 미실행. 전체 소스 완료 판정은 변경하지 않는다.

## 2026-12-14 후속 IMPL-110a

부모 `7d626f8532313e8fe812f2125786710fc48e16fb`. TypeDiscoveryXcdr2.hpp의 내부 OrdinaryRemoteSchema::resolve에서 검증된 OrdinaryTypeInformation의 Complete root 및 전체 의존 ID/extent를 기존 TypeLookupStore의 한 조회 시점에서 확보한다. 실제 저장 본문으로 DTO를 decode하고 기존 ordinary canonical/hash closure 검증을 재사용한 뒤 alias/primitive/text/array/sequence/map의 wire 필드를 기존 WireSchema::validate_graph로 직접 투영한다. hash 노드 재사용, bound·dimension·element/key flags 보존, 기존 map key 범위, 누적 작업량·시한 재확인·실패 출력 보존. Native TypeArena import/등록 권한으로 대체하지 않는다. paired non-leaf sequence/alias, 누락 의존성, budget/시한 실패 및 기존 WireAssignability 연결 fixture 작성·미실행. DCR-163 독립 리뷰 대기. SCC, aggregate, annotation, unknown count, Minimal-only evidence, 원격 transport/endpoint 권한 및 실제 peak/검증 미완. 다음 IMPL-110b: Complete FINAL structure projection의 상속·member flags·이름·key 근거를 검토하고 IMPL-113과 연결. IMPL-108의 표준 TypeInformation wire/SCC도 OPEN. 계정 사용량 직접 조회 불가; 작은 배치 체크포인트. configure/build/compile/test/vendor/perf/fuzz/CI 미실행. 전체 소스 완료 판정은 변경하지 않는다.

## 2026-12-14 IMPL-110b

선행 IMPL-110b를 보완한다. 기존 ordinary remote evidence의 검증된 FINAL 비상속 구조체만 기존 WireSchema private aggregate 검증 경계에 직접 연결한다. 선언 순서/ID/name/optional/external/TryConstruct 및 단순 key를 유지하고, 비키 MU/복합 key/상속/annotation/다른 extensibility는 Unsupported. native import를 만들지 않는다. 실제 paired root/store/structure fixture 작성·미실행. DCR-164 독립 검토 대기. 다음 IMPL-110c primitive discriminator FINAL union. WP13/WP14 OPEN, configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-110c

검증된 ordinary Complete FINAL union을 기존 WireSchema에 직접 투영한다. primitive discriminator (alias 해소 포함), discriminator key, case ID/name/flags, Annex B signed long label의 기존 DiscriminatorDomain 정규화 및 전체 명시 case count로 default 도달성을 보존한다. enum discriminator, annotation, APPENDABLE/MUTABLE 및 범용 default/Minimal projection 정책은 미완. 실제 기존 signed union paired lookup fixture 추가·미실행. DCR-165 독립 검토 대기. 다음 IMPL-110d enum/bitmask wire-only evidence. WP13/WP14 OPEN, configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-110d

WireSchema의 기존 graph에 bit_bound 및 정규 enum literal/bitmask position·name·flags를 추가하고, 검증된 Complete DTO의 직접 projection을 연결했다. 선언 순서/implicit default/extensibility를 추정하지 않으며 기존 comparator는 enum/bitmask를 Indeterminate로 유지한다. annotation/Bitset/enum discriminator/Native enum schema 및 동등성 판정은 미완. paired enum/bitmask lookup과 Indeterminate fixture 작성·미실행. DCR-166 독립 검토 대기. 다음 IMPL-113c Native/Remote FINAL structure assignment. WP13/WP14 OPEN, configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-113c

OrdinaryRemoteSchema에 compare_native_reader/writer를 추가해 기존 NativeSchema/ValueLayout과 WireAssignability를 reader←writer 방향 그대로 연결했다. FINAL structure의 서로 다른 key 선정은 양의 증거에서 제외한다. 기존 paired remote structure fixture에서 두 방향·다른 primitive·실패 출력 보존 작성·미실행. QoS/endpoint commit과 일반 상속/재귀/APPENDABLE/MUTABLE/키 투영은 미완. DCR-167 독립 검토 대기. 다음 IMPL-113d union label correspondence. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-113d

WireAssignability의 FINAL union을 동일 member ID와 전체 normalized label set으로 대응시켜 동일 case의 선언 순서 차이를 허용한다. 모든 선형 검색에 누적 budget을 차감하고 서로 다른 default partition·case mapping은 Indeterminate. 기존 remote/native 비교에서 두 branch 순서 교체와 label 변경 fixture 추가·미실행. 범용 nested strong assignability, enum discriminator, extensible union, key/QoS policy와 데이터 변환은 미완. DCR-168 독립 검토 대기. 다음 IMPL-108b Annex B TypeInformation XCDR2 codec. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-108b

OMG DDS-XTypes 1.3 §7.6.3.2.1/Annex B (formal/2020-02-04 및 https://www.omg.org/spec/DDS-XTypes/20190301/dds-xtypes_typeobject.idl) 확인. 기존 MinimalXcdr2Wire와 고정 Core DHEADER/EMHEADER 경계에서 TypeInformation MUTABLE 0x1001/0x1002, APPENDABLE domain/entry와 sequence DHEADER를 구현했다. verified ordinary full count의 encode, 독립 비검증 Advertisement decode, ID/domain/extent/duplicate/length 제한을 적용. leaf 92-byte 예상 framing/왕복/오류 fixture 작성·미실행. SCC, unknown/partial count, 다른 endian/unknown member evolution 및 독립 golden/vendor 검증은 OPEN. DCR-169 독립 검토 대기. 다음 IMPL-108c SCCIdentifier index=0 광고 형태와 검증된 component identity, 1.3 size 해석 보류. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-108c

OMG DDS-XTypes 1.3 §7.3.4.9.3 및 §7.6.3.2.1에 따라 TypeInformationWire 수신에서 SCCIdentifier index=0만 수용한다. 기존 일반 member codec의 1-based 검사를 보존하고 group 전용 read_component_identifier 경계를 추가했다. ordinary/group duplicate key 분리. MinimalSccIdentityEvidence는 기존 strict SCC hash/closure 검증을 재사용해 제공 순서의 group identity만 확인하며 advertised size는 별도 미검증 값이다. OMG DDSXTY14-87은 1.3 SCC serialized size 명시 부족 및 1.4 정정을 확인하므로 1.4 규칙을 자동 채택하지 않는다. group wire/기존 128-byte resolved component/individual 및 wrong length 거부 fixture 작성·미실행. Complete SCC paired identity, FQN canonical order, SCC extent/송신 및 group registry는 OPEN. DCR-170 독립 검토 대기. 다음 IMPL-108d unknown/partial dependency count 및 proof reconciliation. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-108d

DDS-XTypes 1.3 §7.6.3.2.1의 -1 미공개 total 및 known total 이하의 부분 dependency 목록을 TypeInformationWire에서 송수신한다. 송신은 verified ordinary proof의 prefix 및 실제 count 또는 -1만 사용. 광고 DTO는 known_total/advertises_all로 불확실성 보존. check_ordinary_advertisement가 별도 proof의 root/hash/extent/known count/모든 제공 dependency와 비교하고 중복 및 budget 오류를 거부한다. Ok는 일관성일 뿐 신규 closure proof/등록 권한이 아니다. partial/unknown/full/invalid count/extent fixtures 작성·미실행. DCR-171 독립 검토 대기. 요청된 110c/110d/113c/113d/108b/108c/108d 및 선행 110b 각각 소스 후보 반영. 후속: IMPL-108/110/113 재감사, SCC Complete pair와 1.3 extent, remote inheritance/APPENDABLE/MUTABLE/enum/bitset/annotation, general assignability, endian/unknown mutable member, actual transport 및 WP13 잔여. Codex quota 직접 조회 불가. WP13/WP14 OPEN; configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 IMPL-108d-fix

요청 7개 및 선행 110b 후 정적 소스 교차 검토에서 발견한 3개 경계를 수정했다. 원격 enum/bitmask 허용을 별도 private validation flag로 구분해 기존 NativeSchema Unsupported 계약을 유지한다. FINAL 구조체 native/remote MU를 보존하고 차이는 Indeterminate로 둔다. TypeInformation 광고 대조에서 moved-from/불완전 proof 목록은 Precondition으로 거부한다. MU 차이 fixture 작성·미실행. DCR-172 독립 검토 대기. 후속: IMPL-108/110/113 재감사 및 SCC Complete pair/extent, remote inheritance/APPENDABLE/MUTABLE/enum/bitset/annotation, general assignability, endian/unknown member, transport와 나머지 WP13 요구. 계정 사용량 직접 조회 불가. WP13/WP14 OPEN; configure/build/compile/test/vendor/perf/fuzz/CI 미실행.

## 2026-12-14 IMPL-110e

DDS-XTypes 1.3 Table 19의 base member expansion과 기존 TypeArena 상속 검증 계약을 따라 ordinary remote FINAL 구조체의 base hash/alias를 해소한다. 동일 extensibility, base-first 멤버 복사, 상속 ID/name 충돌 및 derived key 거부를 반영했다. 기존 graph/TypeInformation/lookup 재사용, 별도 native import 없음. paired base/derived lookup 및 collision fixture 작성·미실행. DCR-173 독립 리뷰 대기. 다음 110f APPENDABLE/MUTABLE projection. 복합 key, annotation, SCC, 범용 compatibility 미완. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-110f

ordinary remote structure의 Annex B FINAL/APPENDABLE/MUTABLE flags와 비키 MU를 기존 WireSchema에 보존한다. 110e의 base-first, 동일 extensibility 및 ID/name 검증을 공유한다. 양의 assignability는 아직 별도 정책을 요구한다. paired APPENDABLE/MUTABLE non-key MU fixture 작성·미실행. DCR-174 독립 리뷰 대기. 다음 IMPL-113e/f Table 19 structure comparison, 110g enum discriminator 및 나머지 108/110/113 OPEN. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-113e

DDS-XTypes 1.3 §7.2.4.3/Table 19의 APPENDABLE 공통 index/ID/optional, ID/name 일관성, 공통 멤버 존재, 양방향 key/nonoptional MU 존재를 확인한다. 공유 helper에서 검증된 primitive/string 멤버만 양의 강한 호환성으로 판정, writer string key bound를 별도 검증한다. 복합 KeyErased/KeyHolder, external/optional MU 등은 Indeterminate. native source fixture 양방향 tail extension, reorder/name/required MU 거부 작성·미실행. DCR-175 독립 리뷰 대기. 다음 113f MUTABLE ID matching; 이후 110g/108e 및 남은 범위. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-113f

DDS-XTypes 1.3 Table 19의 MUTABLE 비교를 113e 공통 helper에서 index 검사를 제외해 연결했다. ID/name 관계, 최소 공통 멤버, 양쪽 key/nonoptional MU 존재, primitive/string 및 writer string key bound 유지. 재배치/추가/삭제, disjoint, ID-name collision, 필수 MU와 budget failure fixture 및 native/remote APPENDABLE/MUTABLE 비교 fixture 작성·미실행. 복합·optional 차이·external·범용 QoS 및 재귀는 Indeterminate/OPEN. DCR-176 독립 리뷰 대기. 다음 110g enum discriminator, 108e Complete SCC pair 및 113g/h. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-108e

DDS-XTypes 1.3 §7.3.4.9.2의 closed SCC TypeObjectSeq에 기존 Complete/Minimal XCDR2 writer를 재사용한다. group index 0, 내부 resolved member id/length, 외부 hash 거부, zero-local-hash canonical encoding, 실제 resolved bytes exact decode/reencode, Complete EquivalenceHash 검증을 추가했다. ClosedSccPairEvidence가 기존 MinimalXcdr2::verify_closed_component_projection의 strict graph/FQN order/Minimal hash/projection을 연결하며 광고 extent는 미검증으로 보존한다. 기존 owner/sequence SCC witness의 실제 digest, 변조, zero-hash receive 거부 fixture 작성·미실행. DCR-177 독립 리뷰 대기. 외부 SCC/ordinary dependency closure, SCC TypeInformation 송신 extent/transport, 110g/h, 113g/h, 108f/g/h OPEN. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-110g

ordinary Complete union의 FINAL/APPENDABLE/MUTABLE wire flags를 보존하고 기존 enum literal projection을 discriminator membership 검증에 연결한다. signed label, default branch reachability, 실제 enum value만 수용하며 implicit default/enum extensibility를 추정하지 않는다. APPENDABLE/MUTABLE/enum 비교는 기존 Indeterminate 유지. paired enum dependency lookup, valid label/invalid domain fixture 작성·미실행. DCR-178 독립 리뷰 대기. 다음 113g strong nested comparison/108f dependency closure/110h bitset annotation 및 나머지. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-113g

DDS-XTypes 1.3 §7.2.4.2/3에 따라 WireAssignability에 선택적 RepresentationId를 연결한다. keyless nested MUTABLE은 XCDR1/2, APPENDABLE은 명시 XCDR2일 때 기존 구조체 비교로 강한 호환성을 확인한다. FINAL nested, 미선택 APPENDABLE, nested key aggregate, union strong, recursive active pair는 Indeterminate 유지. depth를 실제 재귀에 전달하며 aggregate/collection active-pair 중복과 budget 제한을 공유한다. native/remote 비교에 encoding 전달, nested fixture 작성·미실행. DCR-179 독립 리뷰 대기. 다음 113h QoS/KeyHolder/KeyErased, 108f/g/h, 110h 및 잔여. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-110h

검증된 ordinary Complete Bitset의 Annex B field position/width/holder/name을 기존 BitfieldSpec 및 WireSchema에 보존한다. total extent, trailing reserved bits, source inheritance, sample CDR layout은 추정하지 않는다. NativeSchema 기존 지원 계약 및 bitset comparison Indeterminate 유지. paired lookup 및 unknown extent fixture 작성·미실행. annotation definition/application은 data schema와 별도 metadata evidence/closure 의미 검증이 필요하므로 미완. DCR-180 독립 리뷰 대기. 다음 108g TypeInformation endian/extension, 108h advertisement lookup integration, 113h policy, 108f SCC external closure. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-108g

TypeInformationWire XCDR2 LE/BE를 명시 선택하게 하고 고정 Core의 scalar endian/EMHEADER/DHEADER/read limit를 재사용한다. 기존 canonical TypeObject/EquivalenceHash codec은 LE 기본 유지. unknown MUTABLE member는 non-MU일 때만 checked boundary skip, duplicate known 및 unknown MU 거부. APPENDABLE entry/domain trailing extension만 허용하며 sequence와 known fields는 검증한다. BE, wrong endian, unknown non-MU/MU fixture 작성·미실행. DCR-181 독립 리뷰 대기. transport encapsulation/absent domain/evolution 전체 검증 및 SCC extent OPEN. 다음 108h ordinary lookup admission/113h 정책/108f SCC closure. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-108h

부분/미공개 TypeInformation과 후보 Complete→Minimal 매핑으로 두 도메인의 저장 객체를 조회하고 정규 본문/hash, 실제 closure, projection 및 광고 일치 검사 후 ordinary evidence와 remote schema로 연결한다. Minimal wire-only decode는 등록 증거가 아니다. 누락된 후보와 저장 객체, budget/deadline 실패에서 발행 금지. 외부 discovery transport 및 SCC/annotation closure는 OPEN. 소스 fixture 추가, compile/test/CI 미실행. 다음 IMPL-113h QoS/KeyHolder 및 IMPL-108f 외부 SCC closure.

## 2026-12-14 IMPL-113h

WireAssignability와 TypeConsistency 정책, native endpoint 선택 RepresentationId 및 remote schema advisory를 연결한다. 기본 AllowCoercion과 root/leaf sequence strict bound를 지원하고 일반 name-erasure, prevent_type_widening, strict MINIMAL equivalence, 복합 bound 및 KeyHolder/KeyErased는 Indeterminate로 보류한다. remote advisory는 endpoint commit authority가 아니다. 소스 fixture 추가, compile/test/CI 미실행. 다음 IMPL-108f external SCC closure 및 미완료 110/113 증거 범위.

## 2026-12-14 IMPL-108f

단일 Complete SCC가 참조하는 외부 ordinary DAG의 정확한 도달 폐쇄 및 hash, zero-local-hash 정규 그룹 검증을 기존 codec으로 확장한다. Minimal exact ordinary closure 및 strict importer, 각 ordinary pair projection과 SCC pair projection을 결합하고 누락/과잉 의존성 및 다른 SCC 그룹 참조를 거부한다. 외부 SCC 간 DAG 및 SCC를 참조하는 ordinary root, annotation 도메인 차이, 1.3 extent/transport 미완료. 소스 fixture 추가, compile/test/CI 미실행. 다음 108/110/113 잔여: multi-SCC dependency graph; annotation/semantic enum evidence; extended union/full QoS/KeyHolder/KeyErased/recursive equivalence.

## 2026-12-14 IMPL-108i

부모 `ff2b9e11b4aae8cb7044a92d247150f20f80d33f`. Complete SCC-only 외부 DAG의 정규 root 수신, 각 도달 외부 group의 zero-local-hash, member index/length, exact catalog, active/done 방문 및 공용 bytes/steps 한도를 기존 codec에 연결했다. 외부 DTO의 원본 수신 bytes, 실제 SCC/FQN 의미 검증, Complete/Minimal pair 및 ordinary 혼합 그래프는 증명하지 않는다. 기존 closed/ordinary 경로 유지. 두 SCC 정상/누락/과잉/hash 변경/byte limit 및 기존 경로 거부 fixture 작성·미실행. DCR-185 독립 리뷰 대기. 다음: mixed ordinary/SCC DAG, strict native/import 및 Minimal pair 증거. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행. 계정 사용량 직접 조회 불가.

## 2026-12-14 IMPL-108j

부모 `6b903528ea221227e20b39023b1c5d6479a1cd35`. IMPL-108j: 기존 Complete SCC/ordinary 방문을 상호 연결하여 SCC→ordinary→외부 SCC 및 외부 SCC→ordinary 혼합 폐쇄를 지원한다. 타입별 active/done 장부와 공용 잔여 bytes/steps, root extent 단일 차감, 누락/과잉 검사를 유지한다. 명시적 ordinary SCC-reference 인코딩 후보 추가; 기존 단독 API의 보수적 경계 보존. 정상 혼합·정확 한도·누락 fixture 작성·미실행. Complete root 수신과 재구성 dependency hash 범위이며 raw dependency bytes, strict FQN/SCC semantic, Minimal pair, ordinary root 수신, annotation/extent/transport는 OPEN. DCR-186 독립 리뷰 대기. WP13/WP14 OPEN; compile/test/CI 미실행. 사용자 지정 후속 순서 108k → 108i 재감사 → 110i → 110j → 113i → 113j → 113k → 113l → 108m.

## 2026-12-14 IMPL-108k

부모 `78381780264bb0d5b58c857216db9d38998747ca`. IMPL-108k: 기존 strict Complete importer를 전체 mixed catalog에 적용하여 실제 SCC/FQN 순서를 검사하고, Minimal exact 다중 SCC/ordinary 폐쇄의 canonical hash 및 전체 Complete→Minimal mapping/각 resolved projection bytes를 대조한다. scoped ClosedSccPairEvidence 신규 진입에서 누적 allowance 선예약 및 성공 후만 출력 발행. 2-SCC pair/누락 mapping/기존 proof 보존 fixture 작성·미실행. 외부 및 Minimal 원본 수신 bytes, annotation 비대칭, ordinary root receive, 광고 extent/transport/실제 할당 peak는 OPEN. DCR-187 독립 리뷰 대기. WP13/WP14 OPEN; compile/test/CI 미실행. 다음 사용자 지정 108i 재감사, 이후 110i/110j/113i/113j/113k/113l/108m.

## 2026-12-14 IMPL-108i re-audit

부모 `0221bf0477e020b192eece6f8f10667b991efd81`. 사용자 지정 IMPL-108i 재감사. 108j 공유 visitor와 108k strict pair 연결을 정적 대조했다. SCC-only와 empty-ordinary mixed 경로가 같은 외부 그룹을 한 번만 charge하며 root catalog 삽입을 거부하는 구조를 유지한다. 동일 외부 group의 두 member 참조, exact/one-less byte budget, group index 0/length 불일치, root 재등록, SCC-only/mixed parity fixture 추가. mixed fixture FQN 중복을 분리했다. 제품 코드·설계 변경 없음. 실제 시험·독립 리뷰 미실행. DCR-185/186/187 OPEN 유지. 다음 110i annotation evidence, 110j, 113i/j/k/l, 108m. WP13/WP14 OPEN.

## 2026-12-14 IMPL-110i

부모 `82108d8db0271ddd7d5867c1a6c7debfec6dc634`. IMPL-110i: ordinary TypeInformation의 명시 opt-in annotation 경로를 기존 pair 검증에 연결했다. 실제 도달 Complete 객체를 canonical 재decode 후 기존 strict importer에서 선언/적용 NameHash/값/기본값을 검증하고, direct primitive/string parameter annotation만 Complete-only 생략을 허용한다. mapped count와 양쪽 closure 별도 유지, 기존 일반 경로의 거부 계약 및 실패 출력 보존. 기존 applied fixture의 Complete count 1/Minimal count 0, 잘못된 NameHash, 구 API 거부 fixture 작성·미실행. 일반 annotation 의존 graph, metadata sidecar remote 공개, lookup admission 및 SCC annotation 비대칭은 OPEN. DCR-188 독립 리뷰 대기. 다음 110j,113i/j/k/l,108m. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 IMPL-110j

부모 `d5f54b01ca37730317b54c8ed7b1941f273e592f`. IMPL-110j: OMG DDS-XTypes 1.3 §7.2.4.4.4 Table 15 및 §7.2.4.4.7 Table 18 text(official PDF) 기반으로 검증된 root Bitmask의 동일 bound 및 양방향 unsigned holder bucket assignability를 구현. 원격 schema는 paired MINIMAL wire identity를 별도 보존하며 enum의 source extensibility/implicit default/ignore_literal_names는 추정하지 않는다. 기존 NativeSchema 제한, nested/key/변환 및 일반 enum semantic equivalence는 OPEN. enum Indeterminate/bitmask positive/UInt64 양방향/UInt32 reject 및 paired identity fixture 작성·미실행. 공식 PDF screenshot 시도 실패, text 확인 범위. DCR-189 독립 리뷰 대기. 다음 113i/j/k/l,108m. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 IMPL-113i

부모 `4c59d39a71aa805920d7c9ffa004212945ff1146`. IMPL-113i: Table 19 APPENDABLE/MUTABLE union의 primitive discriminator, 공통 label, 양방향 ID/name 관계, 명시 case와 default 대응을 기존 WireAssignability에 연결했다. child strong 판정 미지원/외부 저장소는 Indeterminate, 기존 FINAL 경로 유지. 양방향 추가 case, default type 불일치, 공통 label 없음 fixture 추가·미실행. 복합 discriminator/key/재귀 및 전체 QoS는 OPEN. DCR-190 독립 리뷰 대기. 다음 113j/k/l,108m. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 IMPL-113j

부모 `5fbed1eb643e65d182d14315f05c6fd8d87b9414`. IMPL-113j: Table 19 KeyErased/KeyHolder의 동일 멤버 배열 flat 구조체 부분집합을 기존 WireAssignability에서 검사. 명시 key 또는 전체 implicit holder 선택과 string bound loss 검사, MU 유지, 별도 graph/identity 생성 금지. outer key의 양방향 string bound fixture 추가·미실행. 복합/재귀 holder, union 및 collection key 전체 규칙은 OPEN. DCR-191 독립 리뷰 대기. 다음 113k/l,108m. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 IMPL-113k

부모 `e05973e78eab452c1d9f2805d4fd53867dfff1e2`. IMPL-113k: nested non-key delimited union의 strong assignability 및 실제 depth 전파. 기존 active pair는 근거 없는 양의 추론을 하지 않는다. ClosedSccPairEvidence가 검증한 양쪽 MINIMAL group/length/member index에 한해서 재귀 member strong equivalence 증거 연결. 서로 다른 identity는 Indeterminate, group index0/foreign member는 거부. XCDR1/2 nested union 및 SCC 실제 member fixture 추가·미실행. 일반 이종 재귀 graph fixpoint와 key/FINAL non-delimited 비교는 OPEN. DCR-192 독립 리뷰 대기. 다음 113l/108m. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 IMPL-113l

부모 `889719183588cfecb0f0472fdf473711bf7bdab3`. IMPL-113l: TypeConsistency의 ALLOW 정책에서 member name 무시, string/sequence bound를 지원 graph의 실제 대응 member/element에 전달. unknown bound는 양의 근거 아님. key loss 검사는 정책과 별개. 원격 paired MINIMAL identity에 한해 strict equivalence를 직접 인정하는 advisory API 추가. 일반 prevent_type_widening, strict 비동일 identity, endpoint force_validation/name fallback 통합은 OPEN. 이름 변경+내부 string bound fixture 추가·미실행. DCR-193 독립 리뷰 대기. 다음 108m. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 IMPL-108m

부모 `2a83c62f4761aa8ca925e1fc689d980d91523450`. IMPL-108m: 110i에서 검증한 Complete-only annotation dependency를 OrdinaryTypeInformation에 보존하고 명시 후보+arena limits로 TypeLookupStore의 실제 양쪽 본문 조회/광고/폐쇄를 연결. 검증된 구조체/멤버 custom annotation만 wire-only projection의 별도 도달 집합으로 계산하며 builtin/기타 사이트 및 SCC lookup은 보수적으로 제외. 누락·중복·기존 결과 보존/strict identity fixture 추가·미실행. 교차 정적 검토에서 113j flat key shortcut의 depth 검사 위치를 scalar와 분리. DCR-194 독립 리뷰 대기. 사용자 지정 10개 순서의 소스 배치/재감사 반영 종료(요구사항 전체 완료 아님). WP13/WP14 OPEN; compile/test/CI 미실행. 다음: ordinary SCC root/annotation 전체 그래프 및 general key/enum/recursion/QoS 잔여 정합성 검토.

## 2026-12-14 IMPL-108n verify Complete ordinary root with mixed SCC closure · PARTIAL/IN_PROGRESS

부모 `fca65486f816b71b76a4a67c60c8fbc80ed7c510`. 기존 Complete mixed visitor를 ordinary root에 연결하고 root 제외/exact closure, root canonical/hash, shared bytes/steps를 적용했다. 기존 단독 API는 SCC 거부 유지. alias→SCC 정상/누락/root 재등록/한도/legacy 거부 fixture 작성·미실행. 다음 108o,108p,110k,110l,113m/n/o/p,108q. DCR-195 독립 리뷰 대기. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-108o

부모 `eebf40aed8d084cf2d66053abba94a4f6df30e7e`. IMPL-108o: Minimal ordinary mixed root의 canonical/hash/exact closure를 기존 Validator 및 SCC 의존 검증 helper에 연결. 기존 MinimalXcdr2 catalog projection을 공통화하고 strict Complete import + 양쪽 root projection을 결합한 scoped OrdinarySccPairEvidence 추가. alias→SCC pair 및 잘못된 mapping/실패 출력 보존 fixture 작성·미실행. 외부 원본 bytes/광고 extent/annotation 비대칭은 OPEN. DCR-196 독립 리뷰 대기. 다음 108p,110k,110l,113m/n/o/p,108q. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 IMPL-108p

부모 `19adc47707ac0ebf5ac27ba596fb524b0ab1b883`. IMPL-108p: OrdinarySccPairEvidence의 원본 의존 bytes opt-in을 추가했다. 양쪽 root 및 exact closure 검증 이후 동일 codec의 resolved canonical bytes를 도메인별 원본 ordinary/SCC 목록과 정확 비교하고 원본 전체 일치만 표시한다. 루트 실제 extent 기록, SCC sequence extent를 광고 individual extent로 승격하지 않는다. 변조/출력보존 fixture 작성·미실행. SCC root raw pair/광고 SCC extent 표준 해석 및 actual allocation peak OPEN. DCR-197 독립 리뷰 대기. 다음 110k,110l,113m/n/o/p,108q. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 IMPL-110k

부모 `4248424f2051a7e3bb2c59ea3bda649c9e8b5ac6`. IMPL-110k: 110i의 정적 결함 수정(재decode annotation은 declaration_order/explicit_default가 없어서 strict importer가 무조건 거부). wire 값 검사에만 임시 canonical 순서/유효 default 표현을 사용하고 native 결과를 폐기해 원본 provenance를 발행하지 않는다. annotation-only plain alias parameter 폐쇄를 추적하고 data 경로의 누락은 projection에서 거부. Remote schema의 custom alias/collection/union 사이트 및 alias 도달 카탈로그를 확장. enum/bitset source witness, builtin의 wire 적용, SCC 비대칭은 OPEN. alias annotation fixture 및 기존 110i fixture 재검토·미실행. DCR-198 독립 리뷰 대기. 다음 110l,113m/n/o/p,108q. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 IMPL-110l

부모 `22797aca698840472bc1e9f07264bdcafaee50e9`. IMPL-110l: NativeSchema의 Enum/Bitmask 실제 arena metadata를 정규 값/위치 배열 및 별도 ext/default 증거로 투영. Native enum 양쪽 ext/동일 bit_bound/이름 충돌 없는 제한 비교를 기존 Minimal 규칙과 대조 적용, nested 동일 Bitmask 허용. 원격 ext/default는 추정하지 않음. 기존 witnessed fixture로 native projection/비교 시험 추가·미실행. 일반 enum 이름 무시·원격 선언 증거·bitmask key cross-kind·enum bound 일반화 OPEN. DCR-199 독립 리뷰 대기. 다음 113m/n/o/p,108q. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 IMPL-113m

부모 `a78fbbd8c5d37cb16175db75dbdfd5fbaa7407de`. IMPL-113m: 기존 MinimalAssignability union_type과 대조하여 FINAL/APPENDABLE/MUTABLE label partition 비교를 공통 경로로 정리. FINAL은 양쪽 명시 label 집합 및 default 존재, extensible은 공통 label, ID/name·대응 branch 검사. native enum discriminator는 ext/bitbound 판정 및 동일 domain에서만 양의 결과 허용. FINAL label 누락 reject/분할 fixture 수정·추가, 미실행. 서로 다른 enum domain/복합 key/재귀 및 conversion OPEN. DCR-200 독립 리뷰 대기. 다음 113n/o/p,108q. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 IMPL-113n

부모 `a7d73c11970ebf2f9e98058d63bfb5b73e725c33`. IMPL-113n: flat key shortcut을 원본 WireSchema의 별도 data(KeyErased)/KeyHolder 순회로 확장. 동일 관련 member 집합의 MUTABLE ID 재배치, 중첩 구조체, primitive/string 및 지원 Collection/Bitmask/Enum의 key bound/값 도메인 검사. 복합 구조체의 원래 data 관계도 별도 확인. 기존 flat fixture와 MUTABLE reorder fixture 작성·미실행. 다른 크기 holder/일반 union branch key coverage/재귀 key 및 remote complex key admission은 OPEN. DCR-201 독립 리뷰 대기. 다음 113o/p,108q. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 IMPL-113o

부모 `85058ecbf5120f106421dc7e20260b6212afe969`. IMPL-113o: native TypeArena 기반 WireSchema에 shape-only와 구분된 graph evidence를 보존. 기존 비교가 Indeterminate일 때만 제한된 pair obligation worklist를 완전 조사한다. 키/외부/union/map/비-delimited nested aggregate 제외, 동일 member 관계 및 sequence/array bound·flags, 모든 leaf 비교 후에만 양의 결과. 서로 다른 native recursive struct 정상/leaf mismatch fixture 추가·미실행. 일반 recursive evolution/remote SCC/key view 및 representation equivalence OPEN. DCR-202 독립 리뷰 대기. 다음 113p,108q. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 IMPL-113p

부모 `54c720ea3cccc8c1894ee1d2286600636e2e103e`. IMPL-113p: prevent_type_widening을 graph member 검사에 전달하고 reader-only nonoptional member를 거부한다. DDS-XTypes 1.3 §7.6.3.4.1의 방향 표현은 RTI reader-wider 사례와 대조하여 reader←writer 방향으로 제한 구현, 독립 리뷰에서 규범 해석 확인 필요. Union partition 차이는 widening 미확정 유지. 검증된 ordinary MINIMAL hash의 strict 비동등, endpoint invalid policy 사전 거부 추가. 방향/optional fixture 작성·미실행. 범용 widening/강한 재귀/key/remote endpoint 연계 OPEN. DCR-203 독립 리뷰 대기. 다음 108q. WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 IMPL-108q

부모 `6b44482b7120f41670036f4e1b6735b81f9ac266`. IMPL-108q: closed SCC pair 양쪽 실제 resolved bytes 검증 후에만 sealed group body 생성. 기존 TypeLookupStore에 ordinary와 분리된 domain/hash/length/index0 저장 키 및 전체 group 단위 조회(동일 lock, deadline, 공유 record/byte 상한, 실패 출력 보존) 추가. TypeInformation known zero-dependency 양쪽 group 조회를 raw pair 재검증에 연결. RTPS TypeObjectReply의 개별 body와 내부 sequence를 구분. 외부 SCC/ordinary 혼합 discovery transport, SCC advertised extent, Remote WireSchema 및 endpoint 연계 OPEN. 누락/정상/잘못된 index·length/unknown count fixture 작성·미실행. DCR-204 독립 리뷰 대기. 사용자 지정 10개 배치 소스 반영 종료(전체 요구사항 완료 아님). WP13/WP14 OPEN; compile/test/CI 미실행.

## 2026-12-14 IMPL-108r verify resolved bytes for mixed SCC root pair · PARTIAL/IN_PROGRESS

부모 `8f5cb8dfd519a1564894e4265191f072e7701660`. SCC root mixed pair의 기존 strict/hash 검증 후 Complete root 제외/Minimal root 포함 실제 resolved 전체 본문을 exact key와 공동 도메인 byte 한도로 비교. 양쪽 원본 완료 표시 및 누락 실패시 이전 증거 유지 fixture 작성·미실행. 다음 108s. DCR-205 독립 리뷰 대기. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-108s

부모 `5e2f2d57ee9a139a4bc62eebaeda7296250ef301`. IMPL-108s: closed pair seal을 검증 후 외부 원본 재복사 대신 소유 bytes 선복사→동일 bytes 검증→성공 발행으로 변경. 최초 borrow 안정성은 caller 계약. closed raw proof도 all_received 일관 표시. 변조/byte cap 실패 출력 보존 fixture 작성·미실행. DCR-206 독립 리뷰 대기. 다음 108t. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-108t

부모 `e09506d8c89f9246d3cf2e56b615d8c997896610`. IMPL-108t: sealed Complete/Minimal SCC 두 항목을 동일 lock, shared capacity/bytes로 사전 검사하고 두 번째 할당 실패 시 첫 신규 node rollback. 기존 항목과 동일 body는 멱등. 쌍의 의미 권한은 부여하지 않고 조회 시 기존 pair 검증 유지. capacity 부족 무변경/역순 거부/한 항목 선등록/멱등 fixture 작성·미실행. DCR-207 독립 리뷰 대기. 다음 108u. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-108u

부모 `1b28d25fbd7adb4fa784cc6c0da45ded133d39b0`. IMPL-108u: mixed ordinary/SCC 원본을 동일 lock과 deadline의 내부 snapshot으로 조회. ordinary와 SCC 기존 경로가 같은 read_records를 재사용하며 DTO 종류는 별도 유지, ObjectRecord 메타데이터 예약 바이트도 선차감. 누락/혼합 정상/실패 출력 보존 fixture 작성·미실행. DCR-208 독립 리뷰 대기. 다음 110m. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-110m

부모 `fe3c854fc361b0cfdabd43767294e09ecb726106`. IMPL-110m: 이전 NativeSchema가 Bitset의 field/extent를 누락하고 빈 DTO로 통과시키던 경계 보완. 기존 TypeArena base chain/absolute position을 재사용해 선언 extent 및 field를 투영; 원격 extent Unknown 유지. Boolean/uint16 position 밖은 Unsupported, sample wire assignability는 아직 Indeterminate. enum default 탐색 work 계상. 상속 bitset fixture 작성·미실행. DCR-209 독립 리뷰 대기. 다음 110n. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-110n

부모 `b15d2967d31c1c0b336691122566da3c425a8be0`. IMPL-110n: 공용 WireSchema publication 시 TryConstruct enum, collection flag 적용 위치, aggregate ext, discriminator key, structure/union member flag 및 default 구조를 검증. Unknown flag는 기존 계약처럼 허용하되 잘못된 알려진 값은 거부. shape graph의 잘못된 enum/위치/출력 보존 fixture 작성·미실행. DCR-210 독립 리뷰 대기. 다음 113q. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-113q

부모 `66834301ec61bfaec8be4cb2ea225a001b2868a2`. IMPL-113q: WireAssignability의 active path를 Normal/Data/Holder 별로 구분하고 RAII scope가 종료 시 slot을 해제한다. 기존 depth/steps 경계 유지, KeyHolder collection/union 재귀도 실제 active-pair 검사. 재방문은 양의 증거가 아님. shape-only 순환 collection Indeterminate fixture 작성·미실행. DCR-211 독립 리뷰 대기. 다음 113r. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-113r

부모 `9b14411b81228180823637af858e08bc8cc8b0d1`. IMPL-113r: 기존 Minimal union_key_coverage의 primitive discriminator 영역 분할을 공용 WireAssignability KeyHolder로 연결. 명시 label 합집합 및 남은 default 영역마다 실제 writer branch의 reader 존재/related key bound 검사, 같은 label lookup을 data 비교에 재사용. enum domain/비-delimited nested union은 보수적으로 미확정. 양방향 string bound 및 reader default 누락 fixture 작성·미실행. DCR-212 독립 리뷰 대기. 다음 113s. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-113s

부모 `0a27a883347bfeb612e023a1b75774c7a6199329`. IMPL-113s: 공용 collection 비교에서 명시 external element/map key storage를 기존 aggregate 제한과 일치시켜 양의 판정을 보류하되 증명된 child/bound 불일치는 유지한다. map key/element의 불확정 결과 결합 및 TypeArena key-shape의 map 제외를 KeyHolder에 맞춤. 외부 storage/leaf 불일치 fixture 작성·미실행. 표준상 external 자체를 비호환으로 단정하지 않는다. DCR-213 독립 리뷰 대기. 다음 113t. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.

## 2026-12-14 IMPL-113t

부모 `5204889cc356ae1f557320de40476f4b60a0cfdb`. IMPL-113t: 기존 Minimal key_bounds의 모든 writer enum literal 요구를 native WireSchema KeyHolder에 적용(동일 holder bound/확정 ext, 일반 관계 및 이름 확인, reader superset 허용, writer literal 누락 거부). Native union projection의 discriminator_key를 local 선언에서 상속 해소된 Arena 값으로 수정. APPENDABLE enum key 방향 fixture 작성·미실행. DCR-214 독립 리뷰 대기. 이번 10개 배치(108r/s/t/u,110m/n,113q/r/s/t) 소스 반영 종료. 다음: 원격 혼합 SCC 전체 raw decode/lookup 연계, remote WireSchema 및 native/remote pair QoS, annotation-only enum/builtin 및 독립 정적 리뷰. WP13/WP14 OPEN; configure/build/compile/test/CI 미실행.
