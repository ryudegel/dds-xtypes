# RFA-007 최종 소스 범위 및 잔여 근거 (007h9 / A12·A13)

기준: `960e7c7d29a261bd35b3f424dd4b8d715af0809f` (007h8). 이 배치는 A01–A13 모두의 소스 변경 또는 유지 결정을 기록한다. RFA-007 전체 적합성 및 검증은 PARTIAL/OPEN이다. 후속 기능 개발이나 검증 승인으로 해석하지 않는다.

## 최종 소스 재감사 수정 (DCR-455)

- TypeGraphDraft의 공통 retain_lexical은 custom annotation의 shared_ptr뿐 아니라 builtin occurrence의 optional<AnnotationLexicalValues>도 받도록 동일 연산을 generic lambda로 수정. 이전 signature의 타입 불일치 확인. ABI나 의미 변경 의도 없음.
- PublicationWork의 steps 부족 분류는 min(local,caller) 기준으로 통일. 양쪽 부족이면 더 엄격한 cap, 동률 caller. 동일 local/shared 참조는 중복 차감하지 않는다. 해당 회귀 시험을 추가했으나 실행하지 않았다.
- 최초 h5~h8 계상은 논리 단위/선택된 payload이며 allocator overhead, 모든 lookup, 암시 default, 임시 semantic storage, active semantic depth를 모두 제한하는 완전 계측으로 보지 않는다.

## A12 물리 책임 결정 (DCR-456)

CMakeLists.txt, adapters/dds_cdr/CMakeLists.txt, cmake/XTypesModules.cmake, cmake/TraditionalPreview.cmake, cmake/Psm2012Preview.cmake 및 RFA_007H2_BUILDER_BOUNDARY.ko.md의 현재 소스를 확인했다. 하위 model/graph/scope/arena/annotation/view/builder는 INTERFACE이며 builder-only closure는 DAT/parser/CDR 없음. DAT 7개 CPP의 실제 object owner는 xtypes_dat_objects이며 기존 split runtime과 single-product wire archive가 재사용한다. isolated view 소비자는 staging한 6 module headers만 직접 compile하도록 선언되어 있다. static/wire leaf는 제한된 header allowlist와 LINK_ONLY 의존을 유지한다. lower symbols를 DAT/wire archive로 단순 이동하면 하위 no-CDR 소비자의 link contract가 달라진다. 독립 object owner는 실제 링크/설치·ABI 검증과 이점의 근거가 필요하다. 따라서 이번 소스 범위에서는 header-only lower model 유지; 강제 CPP 이동, 신규 라이브러리, 임의 파일 개수 목표 없음. 실제 configure/link/install과 성능은 OPEN.

## A13 증거 범위 (DCR-457)

007a 역사 후보 41 HPP, 선정 downstream/test 15개, lexical symbol 후보 1427개; 007h8의 283개 비-design C++ 소스 blob SHA 대조는 세 sample-index 토큰에 한정한다. 현재 기준 Git tree와 XTypesModules.cmake를 텍스트로 대조: 17 module, detail HPP 93/93 unique, test CPP 102/102 unique, DAT CPP 7/7 존재, 미소유/누락 header/test 0, module DAG 순서 역방향 의존 0. view closure 6, builder closure 7, DAT closure 7. 실제 CMake 실행이 아니다. 제품 집계 152(142 HPP/10 CPP) 유지. 이 최종 수정은 기존 2 HPP/2 시험에 한정하여 소유 manifest 변화 없음.

[최종 A01–A13 disposition 원장](RFA_007_FINAL_DISPOSITION.tsv). 기존 RFA_007A_FINDINGS.tsv 및 각 소스 배치 증거 유지. 모든 DCR-438~457 독립 검토 PENDING. 실제 전체 caller/AST/API/ABI/표준, Windows/Linux, 벤더 및 성능 검증 OPEN. 복합 edit 전체 State copy는 강한 rollback 의미 보존을 위해 유지하고 계상/추가 journal 가능성은 독립 감사에 명시. RFA-008 미착수; 다음 작업은 활성 계획에서 008 범위를 확인하고 진행하되 위 OPEN 항목을 010/011/012 및 승인된 검증 gate까지 추적한다. WP13/WP14/G1–G7 OPEN. configure/build/compile/link/test/install/CI/benchmark 미실행 [skip ci]. canonical/main/DynamicType/pinned dds-cdr 불변.
