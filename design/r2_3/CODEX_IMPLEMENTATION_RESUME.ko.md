# Codex 구현 및 세션 인수인계 지침 (사용자 승인, 2026-12-13)

## 개발 재개 기준
- 저장소: ryudegel/dds-xtypes
- 브랜치: xtypes-redesign-r2-1-impl-wire (최신 원격 HEAD 사용; main 변경 금지)
- 최초 전달 기준: 842749874622f0cb1e909598799e277c8869738b
- 정식 설계 기준: 1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4
- 고정 dds-cdr: f9363e7a68124da5746da2ca1a2cc6383116c353
- D1 OWNER_APPROVED / TECHNICAL_CONDITIONAL_GO. 사용자 승인 완료, 기능별 미해결 설계 및 G1–G7 검증은 OPEN.
- 기존 IMPL-001 C09 커밋 8a827aae9b949959735b947c955b2c8443ab99d4은 소스 수정 완료/미컴파일. 최신 진행표가 우선.

## 매 신규 세션 시작
1. git status, branch, local/remote HEAD를 확인하고 최신 원격을 가져온다. 이전 세션 변경 및 다른 작업자의 변경 보존; 충돌 시 자동 덮어쓰기/force push/reset 금지. 작업 브랜치를 확인하고 깨끗한 상태에서 fast-forward 가능할 때만 업데이트.
2. AGENTS.md, CURRENT_CHECKPOINT.ko.md, 이 파일, IMPLEMENTATION_PROGRESS.ko.md, final_review/INTEGRATED_DESIGN_REVIEW_AND_D1.ko.md, final_review/IMPLEMENTATION_WORKLIST_R23.tsv, REVIEW_DISPOSITION_R23.tsv, ../r2/CONTRACTS.md 및 해당 모듈 계약/다이어그램, TYPE_OPERATION_SUPPORT_R23.tsv를 읽는다. 추가로 해당 작업의 표준/API/ABI/안전성 근거를 읽는다. 과거 NO-GO/리뷰 전용 제한은 최신 D1보다 우선하지 않지만 기능별 기술 gate는 유지.
3. 실제 기존 소스와 계약을 대조하여 다음 미완료 구현 항목을 진행한다. 이전 작업을 반복하거나 별도 평행 모델을 만들지 않는다.
4. 최초 재개 항목은 WP01–WP03 및 확인된 C02/C05/C06/C10 등 기존 결함. 최신 체크포인트에 더 진척된 상태가 있으면 그 위치에서 시작. WP01–WP12 완료 감사(WP13)까지 구현만 수행.

## 구현 원칙
- OMG DDS-XTypes 1.3 및 관련 OMG 표준 우선. 1.4 beta 별도. C++17, Windows/Linux, Traditional/Modern 독립 PSM, 하나의 제품 라이브러리와 11개 관리/독립 검증 모듈, 단일 TypeArena 및 기존 고정 dds-cdr 재사용.
- 전체 24개 타입 범주 및 XCDR1/XCDR2 목표 유지. static/dynamic 독립 실행, 중복 codec/DTO/registry 금지. Fast DDS, Cyclone DDS, OpenDDS 비교 및 추후 상호운용 시험. RTI 7.7 문서 참고; 실제 SMART DDS 제품 통합 S05-F 및 ddsgen 후속.
- 설계는 이미 착수 승인되었다. 일반 구현 변경을 위해 매번 사용자 승인을 요구하지 않는다. 다만 지역적 P0 안전성/표준 미확정은 그 기능에 한정하여 계약 해결 후 구현하고, 다른 작업은 계속. 근거 없는 Unsupported 처리로 목표 범위를 축소하거나 placeholder/stub를 완료로 표시하지 않는다.
- 작업 순서: 전체 기능 소스 구현 → WP13 실제 완료 감사 → 최초 configure/compile → 모듈 독립 시험 → 통합 시험 → 벤더 상호운용/성능/ABI → 문서. 현재 단계는 구현만. 구현 완료 전 cmake configure, build, compiler, test, sanitizer, benchmark, CI 실행 금지. 시험 소스 작성은 가능하되 실행하지 않는다. 커밋 메시지에 [skip ci]; 자동 CI 미실행 보장은 워크플로 설정에 따름. 수동 workflow dispatch 금지.

## Codex 사용량 중단 규칙 (매 세션)
- 사용자 의도는 사용률 20%가 아니라 **잔여 20% 이하**. 적용 가능한 5시간/주간 한도 중 어느 하나라도 잔여 <=20%이면 신규 구현 작업을 즉시 중단한다. 표시되는 문맥 잔여량도 별도로 관리하고 <=20%이면 인수인계한다. 문맥과 계정 사용량은 서로 다르다.
- 시작 시, 각 작은 구현 배치 종료 시 및 큰 작업 착수 전 실제 확인 가능한 잔여량을 확인한다. CLI 사용자는 /status, 계정은 설정 > 사용량 등 실제 제공 UI에서 확인. 에이전트가 계정 수치를 직접 읽지 못하면 모르는 값을 추정하거나 확인했다고 기록하지 않는다. 사용자 확인이 없으면 한 번에 작고 커밋 가능한 배치만 수행하고 배치마다 저장 후 중단하여 수치 확인을 요청한다. 임의 우회, 자동 유료 초기화/크레딧 구매 금지.
- 잔여량이 25~30% 구간에 들어오면 큰 신규 작업 금지, 현재 소규모 배치를 정리하여 저장; <=20%에서는 오직 체크포인트/커밋/푸시/최종 보고만. 실제 사용량 관측 간격과 도구 실패로 정확한 20% 중단을 보장할 수 없으므로 여유 확보.
- 세션 중에도 논리적 작업 배치마다 커밋/푸시하고 진행표를 갱신한다. 20%까지 모든 변경을 미커밋 상태로 쌓아두지 않는다. 미완성 변경은 관련 변경만 WIP로 명시하여 저장(실험성/무관 사용자 변경이나 비밀정보 제외), 구현 완료로 기록하지 않는다.

## 중단 및 신규 창 인수인계 체크리스트
1. 신규 기능 작업 중단. 현재 git diff/status 검토, 진행 중 작업의 완료/미완료를 구분. 이미 있는 사용자/타 작업자 변경은 임의 stage하지 않는다.
2. IMPLEMENTATION_PROGRESS.ko.md에 배치 ID, WP/리뷰 ID, 파일/클래스/함수, 실제 구현/미구현, 안전성/표준 근거, 다음 검증, 컴파일/시험 실행 여부를 기록. 구현 배치 상태는 SOURCE_EDITED_NOT_BUILT 등 사실대로 표시. 별도 변경 전/후 커밋 SHA 기록.
3. CURRENT_CHECKPOINT.ko.md 맨 위에 최신 작업 단계, 소스 커밋 SHA, 다음 미완료 WP와 **첫 번째 구체 작업**, 이어갈 파일/함수, 차단 사유, 후속 검증, 관측된 한도 및 관측 여부를 기록. 문서 자신의 커밋 SHA를 미리 예측하지 않는다.
4. 관련 소스와 문서만 commit, [skip ci] 포함. 같은 작업 브랜치에 push 후 원격 HEAD와 로컬 HEAD 일치를 확인. 마지막 git status 확인. 실패 시 실패 사실 및 로컬 커밋 SHA, 미푸시/미커밋 변경을 정확히 보고; 손실을 숨기거나 임의 force push 금지.
5. 사용자에게 최신 원격 커밋, 구현한 사항, 다음 작업, 한도 상태(확인 불가 포함), 미컴파일/미시험 여부를 간단히 알리고 종료한다. 신규 창 자동 생성/재시작 또는 사용량 초기화는 보장하지 않는다. 적용 계정 사용량이 부족하면 사용량 회복 후 재개.

## Codex 잔여 한도 도달 시 현재 ChatGPT 대화로 인수인계

사용자의 추가 결정: Codex 우선 구현, 잔여 한도 20% 이하로 중단한 후에는 DDS 개발 프로젝트의 현재 ChatGPT 대화에서 실제 구현을 이어간다. Codex가 한도 때문에 중단된 경우 새 Codex 창에서 즉시 재시작하지 않는다. 문맥 한도만 도달하고 계정 잔여량이 충분하면 새 Codex 세션도 가능하다. 사용량 회복 후 Codex 재전환은 사용자 지시에 따른다.
- Codex는 위 체크리스트대로 원격에 푸시 및 검증 후 종료한다. 사용자에게 현재 ChatGPT 대화에서 이어갈 수 있도록 최신 원격 SHA와 다음 작업을 제공한다.
- ChatGPT는 사용자의 재개 요청을 받은 후 최신 원격 HEAD, AGENTS.md, CURRENT_CHECKPOINT.ko.md 및 IMPLEMENTATION_PROGRESS.ko.md를 읽고 Codex 변경 내용을 검토한 뒤 같은 브랜치에서 다음 실제 구현을 계속한다. 로컬 작업 트리 접근이 없으면 GitHub 연결 도구로 원격 파일과 커밋을 확인한다. 컴파일/시험 금지 및 [skip ci] 규칙은 동일하다.
- 두 구현 주체가 동일 브랜치를 동시에 수정하지 않는다. Codex 푸시가 확인되지 않으면 미반영 소스의 전달/충돌 해결을 먼저 수행한다. ChatGPT에서 작업한 내용도 논리적 배치별 커밋과 최신 진행표/체크포인트를 남겨 추후 Codex에서 재개할 수 있도록 한다.
- 자동 전환, Codex 원격 실행 또는 계정 사용량 직접 감시를 보장하지 않는다. 사용자가 Codex 세션 종료를 확인하고 이 대화에서 재개 요청을 보낸다.

## 최초 또는 추후 신규 Codex 창에서 복사할 단일 프롬프트
ryudegel/dds-xtypes 저장소의 xtypes-redesign-r2-1-impl-wire 브랜치 최신 HEAD에서 AGENTS.md, CURRENT_CHECKPOINT.ko.md, design/r2_3/CODEX_IMPLEMENTATION_RESUME.ko.md를 읽고 다음 미완료 기능부터 실제 구현을 계속해줘. 전체 구현 완료 전 컴파일 및 시험은 하지 말고, 잔여 사용 한도 20% 이하에서는 작업을 중단하여 소스·진행표·체크포인트를 GitHub에 커밋 및 푸시하고 종료해줘. 계정 한도로 중단하면 현재 DDS 개발 ChatGPT 대화에서 이어갈 수 있도록 최신 원격 SHA와 다음 작업을 보고해줘.
