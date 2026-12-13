# I05-A — 현행 소유권 및 물리 경계 설계 감사

기준 `13ed036ab99325769f9ee0b260989461180f6469`. 기존 139 path inventory 전수 blob 대조; 117 runtime/optional + 21 historical draft + 1 deferred host. 실제 CMake 선언과 목표 책임을 분리하여 [파일별 소유권 장부](PHYSICAL_SOURCE_ROUTES.tsv)에 반영. 81 detail 헤더의 실제 명시 ownership은 14 INTERFACE module lists에 81/81 unique match. 그 밖의 include-root route는 명시 CMake source list가 아님을 표시. 현재 승인 전 설계, 파일 이동/삭제 없음.

## 실제 CMake와 목표 구조의 차이

- [현행 타깃 선언](CURRENT_CMAKE_TARGETS.tsv) 26 rows (14 core INTERFACE + root aggregate/headers + conditional previews/adapter declarations). 테스트용/ALIAS/draft/external target 제외. 실제 빌드된 수가 아님. root `xtypes_headers`는 전체 include root 공유. 현재 dependency check는 detail 헤더의 direct module deps 검사 및 tests transitive allowance; 실제 configure/run 안 함.
- XML provider는 선택 STATIC target의 XmlTypeSource.cpp, LibXml2/Threads. 별도 runtime parser를 의무 링크하지 않음. private XML headers의 target route는 소스 경로 기반 후보. GEN historical host는 root runtime CMake owner 없음. 21 historical draft headers는 별도 design/interfaces CMake, 제품 설치로 승격 금지.
- `xtypes_wire_core`는 external dds_cdr OBJECT를 STATIC archive로 묶음. 별도 CDR 구현 아님; 최종 aggregate와 leaf에 같은 non-inline object를 중복 포함하지 않는지 링크 검증 필요.
- [selected include graph](PHYSICAL_INCLUDE_EDGES.tsv) 33 source files/60 project/external literal edges; standard library headers 제외, macro/generated/conditional compiler resolution 아님. [existing leaf closure](LEAF_ALLOWLIST_R21.tsv) wire 14, static 13 XTypes source paths 직접 include text 일치, pinned Core include 별도. 실제 independent consumer/installation 미검증. Staging copy rule에 기존 allowlist 제외 파일 삭제가 명시되지 않으므로 clean isolated tree 및 stale-header negative test 필요.

## 유지 및 최소 분리 결정 후보

| 경계 | 기존 구현 | 다음 설계/구현 |
|---|---|---|
| TypeModel / TypeBuilder | TypeArena와 builder 동일 헤더, TypeView→TypeRef/TypeEquality | single publication engine 유지. read-only include isolation에 필요한 최소 선언/정의 분리만; ABI와 회귀 전 기존 경로 삭제 금지 |
| DAT | typed sample/layout/allocator | 기존 typed layout/lease 재사용, generic storage 추가; VIEW에 있는 runtime index만 DAT로 귀속 |
| TypeObject | DTO header already split; CompleteXcdr2Wire/MinimalXcdr2Wire; native wrappers | DTO 재추출 금지. CompleteXcdr2/MinimalXcdr2 wrappers는 native import를 transitively 포함; TW wire leaf에 전체 wrapper 배치 금지. MinimalTypeObject의 semantic helper 의존은 실제 필요한 최소 분리 검토 |
| Serialization | static primitive and fixed key writer; dynamic bindings | static leaf 독립 유지. FixedScalarKeyWriter 재사용; NativeData fixed key wrapper는 dynamic side. DYN general plan 신규, Core unchanged |
| LanguageBinding | Traditional 직접 TypeObjectImport include, Modern provider explicit | Traditional basic/full 분리 후보, 기존 공개 동작/호환 forwarding 유지. Complete binding extension은 양쪽 사용 옵션, 한쪽 PSM만의 배포 강제 금지 |
| TypeDiscovery/Support | 실제 등록/lookup target 없음, draft historical | 신규 책임은 내부 source set 우선; Core history/discovery/QoS/ABI 중복 구현 금지 |

현재 logical 41 active incl CDR/87 edges and 11 management groups unchanged. STAT/SUP_STATIC/TW closure text 재대조. 11개 관리 그룹을 11개 DLL이나 강제 export target으로 해석 금지. 기존 9 runtime target 출발안은 후보, aggregate library + opt-in static/wire/facade leaves의 실제 물리 증거 확보 후 결정. [파일 장부](PHYSICAL_SOURCE_ROUTES.tsv)의 기존 owner candidate를 보존하고 별도 revised route 표시. A14/G1/G2/G7 still OPEN.

## 승인 이후 검증 계획 (미실행)
독립 소비자 static-only, wire-only, DynamicData/model-only, Traditional-only, Modern-only, optional dual PSM/full/provider, XML, aggregate, external CDR ODR/CRT. CMake configure → full compilation → module tests → integration tests 순서. 실제 public install/export whitelist 및 ABI S05 필요, 새 DLL/target 확정 없음. 70 prior-only paths 및 per-method failure/authority evidence 후속 I05-B. No product source/build/test/CI change. D1 NO-GO.
