# R2.1 독립 리뷰 델타 및 새 창 인계

설계 원본: [통합 설계](DESIGN.ko.md) / [104개 파일 처분](SOURCE_DISPOSITION.tsv).  
`xtypes-redesign-r2-1-design`은 `98edc572ca58788be9ca34fec10f1329fbaf7574`를 부모로 하는 **설계 전용 브랜치**다. 기존 `xtypes-redesign-wip-annotation-type`은 리뷰 재현용으로 유지한다. **새 창을 연 것, 이 문서를 읽었다는 것, 설계 커밋이 올라갔다는 것은 구현 승인이 아니다.**

## 최신 작업 순서 — 사용자 결정 (2026-12-12 KST)

이 절은 이전 문서의 배치별 조기 빌드·시험 문구보다 우선한다.

1. **전체 구현 완료 전:** 승인된 범위의 구현·코드 이관·이력과 정적 diff만 정리한다. **컴파일·빌드·CTest·모듈 시험·통합시험을 시작하지 않는다.** 첫 TypeObject wire 배치 완료만으로 전체 구현이 끝난 것이 아니다. 과거 시험은 그때의 SHA에만 귀속한다. 새 구현은 미검증으로 표시한다.
2. **전체 구현 완료 후:** 승인 범위와 미구현 항목을 대조한 뒤 **① 컴파일·빌드 → ② 영향 모듈 각각의 독립 시험 → ③ 같은 소스 후보에서 모듈 간 통합시험** 순으로 수행한다. 앞 단계가 실패하면 결함을 고쳐 해당 단계부터 재검증하고, 성공 증거 없이 다음 단계로 넘어가지 않는다.
3. **승인 범위는 별도:** 현재 승인은 첫 TypeObject wire 분리와 이력 정리뿐이다. 전체 구현을 승인하거나 시작하라는 뜻이 아니다. 이전 A0~B 표, 모듈별 시험·격리·parity 기준은 **후속 검증의 내용**으로 유지한다. 실제 제품 PSM/ABI·TypeInformation 등 미승인 범위는 그대로 보류한다.
4. 파일·기능 상태는 **기존 구현(붙은 커밋/시험 범위) / 이관 구현(미검증) / 이관 검증 완료 / 신규 미구현 / 보류**를 구분한다. 새 창에서 이전 구현과 설계를 다시 만들지 않도록 source SHA·결정 이유·변경 파일을 이력에 남긴다.

## 1. 첨부 리뷰 R2-F01~F18 처분

아래 ‘채택’은 설계 방안의 선택이며 시험 통과/지적 종료가 아니다. 정확한 수정 위치와 기준은 DESIGN을 따른다.

| 첨부 항목 | 처분 및 책임 | 승인 확인 |
|---|---|---|
| F01 DAT 박싱/토큰 | 채택. DAT typed blocks, 복합만 node, 조회 무할당/무토큰, bounded write intent와 peak ledger. | 64KiB+ typed array/seq, 반복 조회, token full/expiry, old pin + candidate. |
| F02 TW ID/Info | 부분 채택. **R2 계약**에는 둘 다 누락. 제품 기존 Complete/Minimal ID codec은 확인했으므로 **재사용**. TypeInformation 및 필요한 exact/prefix/context만 보강. | canonical bytes, missing dependency·wrong extent, SCC group/member, Size/Count 표. |
| F03 DYN/SUP profile/key | 채택. immutable per-profile bind, key plan은 hot path 전에 준비. | 하나의 schema에서 LE/BE, XCDR1/2 허용 조합과 key 출력 분리; 같은 바이트는 독립 golden. |
| F04 Core borrowed output | 채택. 없는 API 호출 금지. owned staging/bounded copy부터, 검증한 direct만 옵션. | 실패 보존 계약, 복사 비용 측정, Core pin 불변. |
| F05 COMP 인자 역전 | 채택. 모든 판정/계획은 target/source 명시. | 비대칭 변경 fixture, profile/layout/target revision 매칭. |
| F06 Draft owner | 채택. 기존 TypeGraphDraft::Id/local_id 재사용. | 두 draft가 같은 slot을 가져도 cross-owner 거부. |
| F07 Registry/LOOK | 채택. 등록/광고 pin을 lifetime token으로 연결, TTL과 erase 구분. | pending·dup·cancel·late reply·erase-while-pinned. 제품 쪽 승인 별도. |
| F08 projector→CDR | 채택. 의미 projection은 neutral, bytes/hash orchestration만 CDR. | 둘의 include closure와 old exact wire bytes 동등성. |
| F09 핵심 필드 | 채택. DAT/WireSchema/IR/Plan에 필요한 값·presence·discriminator/return/loop·budget을 계약으로 추가. | 주소/IR PC/entry 같은 숫자를 서로 캐스팅하지 않고 progress/out-of-range 검증. |
| F10 header IDs/ExtendedType/char | 채택. validated header ID 집합, typed future-arm 처리, Char8 signedness 명시. | Annex B PDF/기계 IDL 범위, unknown discriminator, signed/unsigned-char 컴파일러 설정들. |
| F11 과분할 | 취지 채택. 41 책임은 ID로 보존, **12 관리/9 런타임 출발안**. 첨부의 16 기본은 필요 입증된 내부 source set 또는 후속 옵션으로만. | static, TW, DYN, 두 PSM, host의 금지 의존을 실제 proof로. 숫자는 절대 기준 아님. |
| F12 STAT/GEN/SUP | 채택. 생성 metadata/proof, profile 집합 및 typed sample 지원. 등록은 static leaf 밖. | idempotent codegen, canonical bytes, 선택 runtime 및 DDS adapter 검증 분리. |
| F13 Full PSM 중복 | 채택. internal composition 함수 공유; PSM 공개 표면과 ABI를 합치지 않음. | verified Complete input, provider 누락, 상대 PSM 미설치 build. |
| F14 미사용 include | 채택. **실제 필요한 include에서만** 제거 대상으로 판정. | 단독 헤더·CMake 및 컴파일러 간 warning과 전이 의존 검사. |
| F15 예외/clock/TXT | 채택. 상태 생성/등록 예외를 status 경계에서 처리, TTL clock monotonic, TXT diagnostics. | clock rollback/expiry, allocation failure, error owner 검증. |
| F16 문서 drift | 채택. R2 역사와 R2.1 최신 표를 분리. | 명세/도식/이관표의 parent commit+single manifest. |
| F17 builtin 불변식 | 채택. 네 builtin type은 제품 enable transaction에서 한번 등록. | partial fail rollback·idempotence·공식 Annex E. |
| F18 MemberId | 채택. strict 1.3 application range와 invalid sentinel·extension 정책 표시. | 상·하한·sentinel·wire bit mask/ID collision. |

추가 공통 D1 조건: **S05 제품 ABI 미확보**, Minimal default branch tri-state, DAT old/pin/candidate 공통 peak 회계, 실제 최소 export 경계. 이전 65건의 처분은 기존 trace 및 R2 독립 리뷰를 이어받고, 이번 델타 계획을 이유로 OPEN 항목을 CLOSED로 바꾸지 않는다.

## 2. 새 창용 복붙 프롬프트

```text
SMART DDS XTypes R2.1 통합 설계를 이어가. 저장소 ryudegel/dds-xtypes. 문서 전용 브랜치 xtypes-redesign-r2-1-design, 정확한 설계 부모 98edc572ca58788be9ca34fec10f1329fbaf7574. 기존 WIP xtypes-redesign-wip-annotation-type, main/stable, dds-cdr는 수정하지 마. 고정 CDR f9363e7a68124da5746da2ca1a2cc6383116c353.

먼저 새 설계 브랜치와 부모 SHA를 확인하고 design/r2_1/DESIGN.ko.md, IMPLEMENTATION_HANDOFF.ko.md, SOURCE_DISPOSITION.tsv를 읽어. 이어서 AGENTS.md/RESUME.md/HANDOFF.md/DEVELOPMENT_STATUS.md와 design/r2/review_final/의 원본 게이트, 설계 manifest, R1/R2 리뷰를 읽어. 41개는 책임 ID, 12개는 관리 그룹, 기본 9개는 런타임 CMake 출발안이다. 모든 그룹을 DLL이나 export target으로 만들지 마.

사용자가 아직 내부 Phase A 또는 전체 D1을 명시 승인하지 않았으면 설계 델타/승인 질문/미결 표만 작성하고 종료해. 제품 코드·구현·컴파일·테스트, CMake, 수동 Actions 금지. 승인된 경우에만 새 구현 브랜치를 설계 HEAD에서 분기하고, A0 기존 경로 재현·동작 없는 최소 이동, A1 model/DAT, A2 TypeObject/compat, A3 T4 codec을 해당 계약 순서로 진행해. 독립 A1/A2는 소스 단위로 진행하되 시험은 아래 전체 구현 완료 후 검증 순서까지 보류해. 설계 브랜치 및 기존 WIP의 원본 기준점을 바꾸지 마. 실제 DDS Core 공개 ABI(S05) 없는 경우 제품 Phase B/T2 공개 PSM/T5 등록 연동은 보류.

TypeGraph/TypeArena/TypeRef/Builder/ScalarSample/StructureScalarSample/TypeView/Minimal·CompleteXcdr2/기존 ID codec/XML·PSM preview/FixedScalarKey 경로는 재사용하고, 금지 전이를 만드는 구현만 최소 추출해. DAT typed blocks·loan/staging·공통 peak ledger, TypeInformation/증거 부족분, profile-aware IR/DYN/STAT/key 등 검증상 없는 기능만 추가해. 기존 코드 삭제는 차등 시험·설치·바이트/성능 parity 이후 별도 승인. C++17, 단일 TypeArena, 고정 CDR, Traditional/Modern 서로 비의존, 정적 direct, dynamic compiled, TW wire-only, host/target 분리. 표준 충돌 S01~S13을 추정하지 마.

임의 진행률이나 실행하지 않은 테스트 결과를 만들지 마. 전체 구현 완료 전에는 컴파일·빌드·시험을 시작하지 마. 전체 구현이 완료된 뒤 컴파일·빌드 → 모듈별 시험 → 같은 후보 통합시험 순으로 해. 첫 승인 배치 완료가 전체 구현 완료는 아니야. 각 단계가 실패하면 먼저 수정하고 재검증해. 배치별 격리·parity는 이 순서 이후에 확인할 기준이야. 검증된 변경만 승인된 구현 브랜치에 정상 push하고 실제 SHA를 확인해. Codex의 관측 가능한 한도 중 어느 것이든 잔여 20%면 신규 구현을 멈추고 검증분 저장, 미반영 소스 백업 및 복구 검증 ZIP, 실제 SHA/시험/다음 순서와 새창 문구만 정리해.
```

공식 자료: [XTypes 1.3](https://www.omg.org/spec/DDS-XTypes/1.3/), [DDSI-RTPS 2.5](https://www.omg.org/spec/DDSI-RTPS/2.5/), [Modern PSM](https://www.omg.org/spec/DDS-PSM-Cxx/1.0/). 제품 소스는 사용자 이미 제공한 `98edc572…` ZIP과 고정 CDR `f9363e7…` ZIP 또는 승인된 원격 checkout을 우선 사용. 표준/PSM archives는 이미 보관되어 있으므로 다시 요청하지 말고, 실제 제품 ABI 계약만 필요 자료로 분리.
