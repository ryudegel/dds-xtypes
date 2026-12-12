# SMART DDS XTypes — 독립 아키텍처 리뷰 통합 판정 및 실행 기준

작성일: 2026-12-12. 검토 기준: `ryudegel/dds-xtypes`, `xtypes-redesign-wip-annotation-type`, HEAD `c0cac45b59aaf0c203820b882162ef7374fd25aa`, tree `bb198da0dd5c96214fb31253739747e97cfee9a4`. CDR 고정 의존성 `f9363e7a68124da5746da2ca1a2cc6383116c353`.

## 1. 판정 및 증거 한계
- Gemini 15건(P0 4, P1 8, P2 3), Claude 18건(P0 1, P1 8, P2 7, P3 2). 중복 관찰이므로 33개 독립 결함으로 집계하지 않는다. 두 리뷰 모두 DynamicData CONDITIONAL GO, 최종 제품 NO-GO. Gemini는 XTypes 1.3 발췌 원문을 확인했으나 소스/실행/ABI/실측은 미확인; Claude는 공통 설계 요약만 검토했다.
- 통합 결론: 기존 구현을 폐기하지 않는다. Model Contract를 먼저 검증하고 나머지 작업을 독립 트랙으로 관리한다. Stage 6의 모든 미진 기능을 DynamicData 착수 선행조건으로 두지 않는다.
- 직접 확인한 저장소 근거: `cmake/XTypesModules.cmake`(11개 INTERFACE 모듈), `design/interfaces/CMakeLists.txt`(19개 선언 초안), `cmake/TraditionalPreview.cmake`, `cmake/Psm2012Preview.cmake`, `adapters/dds_cdr/CMakeLists.txt`, `CompleteTypeObjectBinding.hpp`, `TypeRef.hpp`, `TypeView.hpp`, `DeclarationMetadata.hpp`, `TypeBuilderCore.hpp`, `TypeObjectImport.hpp`의 관련 선언/구조 및 `RESUME.md`. TypeView의 직접 include는 TypeRef/TypeEquality이며 Builder 직접 include는 없다. 따라서 기존 모듈의 분류 문제를 실제 런타임 Builder 호출로 단정하지 않는다. TypeView 헤더에 편집 가능한 AnnotationDescriptorCore도 있어 경계 검토 대상이다. Traditional의 TypeObjectImport 직접 include, Complete binding의 Modern→Traditional 경유는 확인됨. SSOT 위반, 이중 publish 검증, 할당·락 병목, 다중 DLL 결함은 확인되지 않은 가설이다.
- 최신 기록: applied annotation 제한 wire 구현, GCC 및 Clang ASan/UBSan/LSan 집중 CTest 각 6/6, 설치 소비자 각 1/1. 전체 103/103은 과거 f491768. 이번 리뷰에서 새 빌드·벤치마크·소스 수정·원격 커밋 없음.

## 2. 통합 조치 장부
G = Gemini F-xx, C = Claude Fxx. 우선순위는 원 리뷰의 심각도를 그대로 복사하지 않고 차단 대상 기준으로 정한다.

| 조치 | 리뷰 ID | 결정 | 차단 대상 / 완료 기준 |
|---|---|---|---|
| 의미 데이터 단일 권위, 선택적 lexical provenance | G09 C01 C17 | 채택. wire 존재 여부로 의미를 분류하지 않는다. 기존 sidecar 유지 가능, 중복 writable 값 및 불일치만 제거 | 모델 진입. native/import/default/flag 의미 일치, unknown 정보 구별. 문자열 투영은 별도 PSM 트랙 |
| 읽기 TypeView / mutable Builder 분리 | C02 C03 G09 G12 | 채택. 최소 계약부터, 대규모 헤더 이동 금지 | 모델 진입. 데이터 코어가 Builder, Descriptor 편집, parser, wire, PSM을 include/link하지 않는 소비자 시험 |
| Builder/import 공통 검증 및 publish | C06 | 가설 검증 후 수정 | 모델 진입. 동일 불변식, 실패 시 무발행, snapshot 수명. 서로 다른 소스별 검증은 허용 |
| Traditional factory 헤더 경계, full 프로파일 | G01 G04 C04 | 채택. 얇은 선언/정의 분리, 명시적 합성 또는 SPI. 전역 registry 신설은 필수 아님 | PSM 통합. 최소 독립 서브셋을 OMG Minimal이라 부르지 않음; full에서 mandatory factory 작동 |
| Complete wire→TypeRef→각 PSM | G06 C05 | 채택. 양쪽 PSM을 선택적으로 직접 래핑, interop 별도 | wire/PSM 통합. Traditional-only, Modern-only, 양쪽 시험 |
| KeyHolder 및 static/dynamic KeyHash | G02 C07 | 채택. 공통 key 의미 및 hash 규칙, 독립 접근 어댑터 | codec 설계. static 경로에 DynamicData 불필요, 동일 key 16B 대조 |
| lowering IR / runtime plan 분리 | G03 C08 | 채택. static 생성 시 IR 소비, generated direct Core; dynamic만 compiled plan | codec 설계. 동등 바이트/검증 조건, static runtime plan 의존 없음 |
| TypeObject DTO/wire, assignability | G05 C14 C18 | 채택. 기존 무-CDR DTO와 codec 경계 유지, native/Minimal adapter 분리. 구현 통합은 규칙 중복 확인 후 | 타입 표현/호환성 트랙. CDR 없는 판정 소비자, unknown은 내부 상태로 보존 |
| CDR 링크 소유권, CRT/ABI | G08 C09 | 조건부 채택. consumer-internal OBJECT 정책 유지; 별도 공개 CDR ABI를 강제하지 않음 | 제품 통합. 2-DLL 시험, 링크 맵, 생성/해제 주체 및 registry 인스턴스 확인 |
| include/설치 allowlist | G07 C10 | 채택. CMake dependency 검사 유지, 공개/내부 구분; 템플릿 필수 detail은 비지원 구현 의존성으로 취급 가능 | 공개 API 동결. 설치 소비자 및 경계 검사. 모든 detail 제거 목적의 대규모 PIMPL 금지 |
| 표준 범위, 기본 제공 4종, TypeSupport | G10 G11 C16 | 채택. DDS::String/KeyedString/Bytes/KeyedBytes 정의는 모델/생성기, 자동 등록 및 typed endpoints는 DDS 제품. TypeSupport bridge 별도 | 전체 제품. §7.6.5/.6, Annex E 및 정확한 API inventory |
| source 계층 정리 | G12 C03 C13 | 조건부. scope/scope_binding/declaration_model은 문서상 그룹화 우선. TopicPolicy 사용처 검사 | 비차단. frontend 확장 시 실제 결합 근거로 정리 |
| TypeRegistry/LookupStore | G13 C11 C18 | 채택. bounded cache, SCC atomic, continuation, complete/minimal 관계; 전송은 DDS 제품 | discovery 통합. 일반 factory 수명과 원격 registry 혼동 금지 |
| 참조 카운트/복사/락/할당 | G14 C11 C12 C15 | 측정 후 결정. 전역 cache/RCU, COW, pool을 근거 없이 도입하지 않음 | 성능 게이트. cold/warm, 1/2/4/8 스레드, 10/100/1000+ 멤버, allocation/copy/p99 |
| 최신 전체 회귀/Windows/vendor/실측 | G15 C16 | 채택. 기존 테스트 정책 유지, 수동 Actions 금지 | 모델 진입 기준선 및 최종 release 구분. 네이티브 Windows/실벤더 최종 필수 |

## 3. 표준 정책 (권고, 사용자 최종 제품 프로파일 결정 필요)
- DDS-XTypes 1.3 formal/2020-02-04 기준. §2.1 프로그래밍 인터페이스, §2.2.1/.2 네트워크, §2.3/.4 선택 프로파일을 구분한다. 단순 코어 전용 빌드는 OMG Minimal conformance가 아니다. XSD §7.3.3는 §2.1 포함 범위에도 등장하므로 XML Data가 선택이라고 XSD를 자동 제외하지 않는다. Basic + XCDR1 지원과 1.1 전체 interop 적합성은 구별. XTypes 라이브러리만으로 DDS 제품의 network conformance 선언 불가.
- §3 규범 참조 RTPS 2.3, DDS 1.4, IDL 4.2, C++-MAP 1.2, DDS-PSM-Cxx 1.0. 제품 RTPS 2.5와 차이 대조. C++17은 구현 언어. DDS-XML/JSON 별도 규격 및 기존 제품 요구 유지. 1.4 beta를 기본 규범에 혼입하지 않는다.
- printed Annex B pp.261,270 및 Table 29: TK_INT8/TK_UINT8 정의 및 annotation value cases 존재. machine-readable IDL에는 해당 값이 빠져 있음. DDSXTY14-52 불일치. 현재 wire 거부 정책은 제한 프로파일로 기록하고 표준 본문과 상호운용 시험을 통해 보정한다(이번에 변경 안 함). 일반 TK_ANY를 추가하지 않는다. IDL contextual any는 적용 문맥의 typed literal 문제.
- AnnotationDescriptor 문자열 map의 canonical 출력은 원본 lexical 보존과 구별. 수신 typed value를 정규 문자열로 반환할 수 있는 경우 제공하는 방향; 256자 제한, parameter NameHash 해석, float128/escape 등을 별도 검증. 원본 모르는 정보를 꾸며내지 않는다. 원본 보존 여부가 표준 equals/조회 필수인지 별도 대조.
- DDSXTY15-3(owner equality) 및 DDSXTY15-5(bitset) 미결 확인. native 구조 동등, DynamicType 공개 equals, Complete/Minimal equivalence, directional assignability는 각각 의미를 분리. native recursive equality에 wire SCC hash를 강제하지 않음. §7.3.4.9.2 singleton/anonymous/plain collection SCC 모호성, map profile 등 ledger 유지. TypeMapping은 machine-readable Annex B에 미출현; 규범 구조체로 가정하지 않음.
- 공식 근거: https://www.omg.org/spec/DDS-XTypes/1.3/PDF (텍스트 §2, §3, §7.5.2.2, §7.6.5, Table 29, Annex B 확인; PDF 스크린샷 실패), https://www.omg.org/spec/DDS-XTypes/20190301/dds-xtypes_typeobject.idl (텍스트 확인), https://issues.omg.org/issues/task-force/DDSXTY15?view=OPEN , https://issues.omg.org/issues/spec/DDS-XTypes?view=CLOSED . 모든 절/관련 표준 전수 대조는 후속 과제.

## 4. 목표 구조 및 배포
의존 화살표는 소비자 -> 제공자. 논리 그룹 수와 물리 아티팩트 수를 분리한다. 10~14(Gemini), 14~18(Claude)은 범위 제안이지 목표 수치가 아니다. 현재 내부 11 INTERFACE 및 초안 19는 합산하지 않는다.

```mermaid
flowchart TD
 TR[Traditional facade] --> VIEW[Model / read-only TypeView]
 MD[Modern facade] --> VIEW
 TR --> BUILD[Builder and factory composition]
 MD --> BUILD
 BUILD --> VIEW
 DATA[DynamicData storage] --> VIEW
 DTO[TypeObject DTO/import] --> VIEW
 COMP[Assignability] --> VIEW
 COMP --> DTO
 SRC[Optional IDL XML XSD JSON frontend] --> BUILD
 IR[Semantic lowering and KeyHolder] --> VIEW
 GEN[Host codegen] --> IR
 GEN --> SRC
 PLAN[Dynamic compiled plan / codec] --> IR
 PLAN --> DATA
 SC[Generated static direct codec] --> CDR[dds-cdr Core]
 PLAN --> CDR
 TW[TypeObject wire] --> DTO
 TW --> CDR
 KEY[Static / Dynamic key adapters] --> CDR
 KEY --> IR
 DDS[DDS product integration] --> TR
 DDS --> MD
 DDS --> TW
 DDS --> COMP
 DDS --> PLAN
 DDS --> SC
 DDS --> KEY
```
Diagram is a conceptual dependency map; static key adapter must not have runtime IR or DynamicData dependency. TypeSupport bridge connects static and dynamic only when requested. Registry/lookup and endpoint/QoS responsibilities distinct. Model is one semantic system, not one global arena.

Packaging recommendation: core/runtime and wire as logical compiled/export bundles, optional frontend component(s), codegen host tool. Traditional and Modern independently selectable. A single product binary or 2~4 runtime artifacts both possible; decide physical linkage after ABI and performance evidence. No new DLLs solely to represent CMake targets.

## 5. Execution sequence and stop gates
| Track | Scope | Entry/exit |
|---|---|---|
| T0 Model Contract v1 | TypeView, immutable lifetime, kind/flags, typed defaults/ranges, ID→slot mapping, key projection, bounded errors and publish | Verify existing model, fix actual gaps, full current Linux regression. No Builder/CDR/parser dependencies in value consumer. Recursive public equals may finish before its consuming operation, not before all data storage work |
| T0-design | update draft KeyHash/IR/TypeObject/TypeSupport dependencies | compile-only independent DAG and negative dependency contracts; dense slot vs alternatives ADR, loan contract |
| T1 DynamicData | storage, typed scalar/bulk, union/optional/map/sequence, copy/clear/loan | T0 relevant contracts. Per-operation tests, lifetimes and allocation measurements. CDR/parser/wire-independent |
| T2 DynamicType / PSM | remaining stage 3b/4b/5/6, factory, canonical annotation, public API, install | independent of T1 storage implementation; DynamicData facade integration after T1. No full compliance until mandatory APIs work |
| T3 TypeObject / assignability / source | retain current codecs; SCC, named collection, TypeInformation, XSD/IDL/XML/JSON, metadata rules | reuse T0. Separate work packages, no T1 blockage unless shared model defect |
| T4 serialization / key / codegen | shared semantic lowering, dynamic plan, static direct, key adapters, TypeSupport bridge | T0 and relevant T1 layout. static codegen can advance independently. Equal wire + safety conditions |
| T5 DDS integration / release | full-profile wiring, registry/lookup, product adapter, native platforms, vendor & performance | all mandatory contracts, full Linux/Windows, independent review after candidate complete. Actual cross-vendor byte and pub/sub tests, not self-roundtrip only |

Progress method: record requirement inventory, implementation evidence, targeted and whole suite tests, blocked/unsupported and release conditions per track. Do not assign arbitrary percentages or declare a stage complete solely from selected tests. Prior stages retained as historical mapping, no retroactive completion.

## 6. T0 first implementation batch checklist
1. Pin remote HEAD and inspect working tree; no main/stable/CDR changes.
2. Map each consumed semantic property to one authority including defaults/ranges/annotation; audit native and decoded publication for consistency. Preserve source-only data separately without unnecessary storage migration.
3. Define immutable TypeView consumer surface and snapshot pin; distinguish MemberId, member index, storage slot and arena-local node. Add independent CMake target/consumer proof. Existing TypeView code reused.
4. Verify per kind: primitives/string/alias, struct including inheritance, union discriminator/labels/default, enum/bitmask/bitset supported scope, collections/bounds/key/value, flags and typed default/range. No lexical parsing in value hot path. Unknown metadata must not become false/default.
5. Test rollback, failure/retry, lifetime, recursion, bounds and source/import agreement. Mark exact unsupported operations. Establish current baseline regression on pinned dependency; no historical pass substitution.
6. Correct draft DAG and document dense slot/loan ADR. Scope loan semantics to §7.5.2.11; no speculative public API or runtime allocation guarantees. Commit verified batch and docs to active WIP with expected HEAD, confirm remote ref. Continue T1/T2/T3 per actual dependencies; no routine external review before agreed gate.

## 7. Decisions requiring product-level confirmation before release
Final official conformance profile incl XSD/XML data/legacy TypeObjectV1; Modern 2012 vs explicit extensions; RTPS version; static/shared deployment and CRT ABI; hard-real-time/allocator latency and allocation budget; ambiguous equality/SCC/map/bitset policies. Recommended engineering target: existing owner requirements XTypes 1.3, XCDR1/2, both C++ mappings, Windows/Linux and vendor interoperability retained; no feature silently removed. These decisions do not block all T0/T1 work. This document is a proposed integrated disposition, not implementation or certification.


---

# 추가 통합 판정 r2 — 세 번째 아키텍처 리뷰

입력: `Architecture_Review_c0cac45.ko.md`, SHA256 `1805b2960b7c6a007c54762e239bb8aa04247ed3de3a558142fbfa61f192692c`. 기준 WIP `c0cac45b59aaf0c203820b882162ef7374fd25aa` 및 CDR 고정점은 기존 문서와 동일. 보고서 자체는 GPT-6.3 Astra Ultra 두 관점 분석을 명시하며 별도 Codex 앱 실행/사설 소스 독립 확인/실측/빌드/CI를 하지 않았다고 밝힌다. 이 문서도 그 제한을 유지한다. 원문 세 번째 리뷰의 A01~A08을 기존 G/C 장부에 중복 집계하지 않고 다음 조치로 추가한다. 본 추가 판정의 구체화가 앞선 T0~T5 설명에 우선하며 기존 검증 및 제품 요구를 면제하지 않는다.

| ID | 원 리뷰 우선도 | 통합 판단 및 실행 책임 | 차단 범위 |
|---|---|---|---|
| A01 | P0 release | 채택: G0/T0 병행 표준 프로파일/버전/필수 API/네트워크/선택 기능/증거 원장 | 제품 적합성 주장 및 release. native 프로토타입 자체는 비차단 |
| A02 | P1 entry | 채택: T0 semantic property authority, typed/lexical/unknown 분리, snapshot/owner/site remap; 중복 저장 가설은 실제 불일치 증거로 판정 | 값 저장소에 필요한 의미 계약 |
| A03 | P1 public | 채택: T2/T3 표준 factory는 유지, PSM-neutral import 및 직접 래핑, native-only/전체 구성 분리 | 해당 공개 API 및 설치 gate |
| A04 | P1 entry | 채택: T0-design/T1 optional absence, union active branch, loan/return, invalidation, atomic value commit, ID/index/slot | 각 DynamicData 연산의 구현/승인 |
| A05 | P1 wire | 채택: T3/T5 semantic equality, canonical identity, directional assignability 및 endpoint QoS 분리, unknown 보존 | wire/매칭 gate, 전체 native storage 비차단 |
| A06 | P1 integration | 채택: T4/T5 공통 key 의미 + static/dynamic 접근, TypeSupport 변환과 discovery/lookup 분리 | 키/제품 통합 |
| A07 | P2 performance | 채택: T2/T4/T5 include allowlist, 실제 link map 및 runtime/빌드 기준선. 논리 타깃 병합/ABI 추정 금지 | 해당 배포·성능 판정 |
| A08 | P2 stability | 채택: T4 wire plan key와 storage layout/access key 분리, 표현/프레이밍/검증 정책 및 budget, eviction/동시성 시험 | plan/codec 승인 |

## 새로 구체화한 시험 계약
- MemberId는 스키마 ID, 선언 index와 실제 표본 index 및 내부 slot은 별도. 중간 optional 부재, 배열 clear vs sequence 요소 삭제, union discriminator 변경/active branch 및 default/absence를 분리. Loan owner/epoch/parent pin/return·rollback 정책을 §7.5.2.11 및 정확한 PSM과 대조한 상태표로 고정. 모든 구현 선택이 표준 의무는 아니다. 지원 범위별 최소 수직 경로부터 실측한다.
- KeyHash: DDS-XTypes 1.3 §7.6.8 printed pp.237–239의 텍스트를 확인했다. PLAIN_CDR2 BE, 4바이트 최대 정렬, zero padding, 캡슐화/타입/멤버 헤더 없음. 실제 표본 길이가 아닌 KeyHolder **최대** 직렬화 크기를 기준으로 16바이트 이하 direct+zero fill, 초과 MD5. 예시 단일 key `string<11>`/`string<12>`의 ASCII `A`는 실제 bytes `000000024100` 동일, 최대 16/17. Python 독립 계산 기대값 direct `00000002410000000000000000000000`, MD5 `fe3b82419ed0d3550ba7d720c12463b2`. 이는 설계 fixture의 독립 계산이며 XTypes C++ 실행/벤더 결과가 아니다. 최대 크기의 단위/경계와 실제 string encoding은 구현 시험에서 대조한다.
- RTPS 판본 차이: 공식 XTypes 1.3 §7.6.3.1.2 Table 60 printed pp.215–216 (PDF 0-based 230–231), DDSI-RTPS 2.5 §10.5 Table 10.3 printed p.195 (PDF 0-based 200) 페이지 이미지 직접 확인. XCDR2 BE/LE pairs: PLAIN 0006/0007 vs 0010/0011; DELIMITED 0008/0009 vs 0014/0015; PL 000a/000b vs 0012/0013. 실제 표 간 불일치. DDSXTY14-20은 XTypes Table 39/60 내부 불일치에 대한 후속 처리이며 RTPS 2.5와의 충돌을 자동 해소한다고 단정하지 않는다. 기존 dds-cdr framing context 구분을 유지하며 송수신 기본 정책은 버전별 요구 및 실제 vendor evidence로 결정. 현재 Core 수정/재시험 없음. KeyHash 페이지 252 이미지 조회 실패(텍스트 확인은 성공). 공식 PDF https://www.omg.org/spec/DDS-XTypes/1.3/PDF 및 https://www.omg.org/spec/DDSI-RTPS/2.5/PDF, issue https://issues.omg.org/issues/DDSXTY14-20 .
- TypeSupport bridge: §7.6.6.1 Tables 63–65의 plain↔dynamic 변환을 명시적 제품 경계에서 구현하고 static hot path에는 포함하지 않는다. TypeLookupStore와 실제 request/reply는 별도. TypeInformation partial dependencies/count/size/continuation/SCC 단위를 검증한다.
- CDR cache: immutable schema 의미/세대, layout/access identity, representation, endian, framing, validation profile의 변경 시 잘못된 reuse 금지. buffer cursor rollback과 DynamicData 값 commit은 별개의 경계.

## 다음 실제 개발 배치 (추천, 아직 미실행)
1. T0 최소: 기존 TypeRef/TypeView/metadata 검사 및 필요한 계약 보완. 모델 소비자가 Builder·Parser·CDR·PSM을 불러오지 않는 독립 target을 시험. 의미 소유권 및 필요한 종류별 key/default/optional/union 계약, 실패 시 무발행. 전체 Linux baseline의 기존 결과를 최신 실행으로 대체하되 불필요한 routine 전체 재빌드는 피한다.
2. T1: T0에서 검증된 타입 subset으로 native DynamicData의 최소 수직 구현. typed get/set, clear/clone, optional 및 한정된 sequence/union, loan/return; 이 subset의 안전성/수명 확인 후 확대. T0 전체 표준 예외 및 SCC, 두 PSM 완료를 무조건 선행하지 않는다.
3. T2/T3: Traditional/Modern 독립 소비자, 표준 factory와 정확한 PSM; 기존 ordinary wire 및 annotation codec 보존, named collection/Complete SCC/TypeInformation/assignability, frontend 잔여 기능을 책임별 작업 단위로 병행 가능한 상태로 관리. 실제 병렬 에이전트 실행을 의미하지 않는다.
4. T4/T5: static direct / dynamic compiled plan, 공통 key 규칙, 제품 TypeSupport/Lookup, 실제 상호운용/성능/Windows/release gate. P0 release와 P1 module entry를 혼용하지 않는다.

판정: 세 보고서 모두 조건부 GO 방향이며 제품 릴리스는 NO-GO. 세 번째 보고서의 8개 지적은 기존 장부의 구체화가 많고 실제 코드 결함이 8개 확인됐다는 의미가 아니다. 사용자 최종 프로파일/배포 결정을 대신 확정하지 않았으며, 본 r2에서는 소스 변경, C++ 빌드, 벤더 실측, 원격 커밋을 수행하지 않았다.
