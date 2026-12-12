# R2.1 구현 체크포인트 인계

2026-12-12/13 KST 작업. 5시간 잔여량 5%가 부모 작업에서 관측되어 20% 중단 조건을 적용했다. 이 환경에는 계정 한도 조회 도구가 없다. 로컬 기준 부모는 `1e6f196597b302ab97cc63497c6a3914b030da0d`, 마지막 소스 커밋은 `fdc5242569fc866e779623b5c6ca5ad69530866a`다. 최신 설계 branch 읽기 기준은 `6008d1a89e148a60ec54e3b0ebe74e19bd3145db`다. `xtypes-redesign-r2-1-impl-wire`는 이 체크포인트에서 로컬 전용이며 GitHub에서 미생성으로 확인했다. 고정 Core는 `f9363e7a68124da5746da2ca1a2cc6383116c353`다.

[구현 이력](../IMPLEMENTATION_HISTORY.ko.md)이 기존 구현, 과거 검증 SHA, 새 변경과 남은 기능의 기준이다. wire DTO 분리, ordinary Minimal/Complete root·크기 증거와 leaf 매핑 및 named collection opt-in을 이어 쓴다. DAT는 allocator/typed storage와 Int32·Boolean sequence read lease까지, T4는 fixed scalar key, Int32·Boolean exact array/sequence의 static/dynamic 경계와 첫 host header 생성까지 저장했다. 실제 컴파일·빌드·시험·CI를 시작하지 않았다. 이번 변경의 행동은 모두 미검증이며 diff와 literal include/Git inventory만 확인했다. 디자인 다이어그램은 구현 이력에서 연결한다.

다음 창에서는 새 한도와 승인 범위를 확인하고, 이 체크포인트를 새로운 경로에 복원한다. T0/T1의 배열·복합 대여, 재귀값 및 일반 staging 계약과 T3 TypeInformation pair/표준 판정, T4 일반 profile-aware IR/key/codegen의 남은 항목을 확인한다. 확정된 내부 계약부터 이어가고 완료된 slice를 반복하지 않는다. S05 공개 DDS ABI와 S09 등 미결 표준, D1 제품 승인은 각각 보류다. 승인된 전체 구현을 마친 뒤 컴파일·빌드, 모듈별 시험, 통합시험 순서로 진행한다. main/stable, 기존 WIP, 설계 브랜치와 고정 Core를 수정하지 않는다. 수동 Actions, force push와 미검증 소스 push를 금지한다.
