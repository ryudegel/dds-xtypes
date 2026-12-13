# A14-B01 — 기존 primitive collection codec 및 바인딩 이관 감사

기준 `66d88e3ab0becce44432d5a0fa79f444ff0e3699` (2026-12-13 KST). 활성 브랜치 xtypes-redesign-r2-1-impl-wire. [심볼별 기록](SOURCE_SYMBOL_AUDIT_B01.tsv), [최신 소스 인벤토리](SOURCE_INVENTORY_R21.tsv).

## 실제 본문 확인 범위
11/11 경로의 전체 GitHub 파일 본문 및 반환 blob을 기존 인벤토리와 대조했다. 2 class templates + 4 concrete classes, 4 aliases(클래스 아님), 14 명시 필드, 27 명시 멤버 함수(생성자/private helper 포함), 1 자유 함수. 합계 52 기록; 암시적 특수 멤버, 람다, 인스턴스화는 별도 선언으로 세지 않음. 이 집계는 해당 11파일의 수동 source declaration 감사이며 전체 repository AST/ABI/표준 적합성 및 실행 검증이 아니다.

| 책임 | 기존 실제 구현 | 승인 후 필요한 보강 |
|---|---|---|
| STAT | PrimitiveArrayXcdr2, PrimitiveSequenceXcdr2; 4 aliases | 일반 IR/profile/size/primitive 종류; 현재 direct Core codec 보존 |
| DYN | 4 typed bindings | immutable plan/slot binding, typed owner, 공통 staging 및 quota |
| DAT | require_boolean_octets | canonical Boolean octet invariant 보존; valid span/authority는 caller 계약 |

- Array는 fixed count, sequence는 count prefix와 exact extent를 검사하며 Core CdrSizeCalculator/ValueCodec/CdrBuffer를 사용한다. 별도 byte engine 개발 불필요. 헤더 없는 XCDR2 sample 범위만 실제 구현으로 분류.
- 네 binding 모두 same_snapshot 요구; 구조적 등가성이나 호환 변환으로 자동 대체하지 않는다. 실제 DAT replace call site는 확인했으나 owner 구현은 이번 범위 밖. Boolean은 host bool bit가 아니라 uint8_t canonical 0/1.
- decode_to는 callable에 지역 buffer를 참조하는 reader를 전달한다. 현재 내부 호출 계약을 유지하되 일반화 시 동기 exactly-once 호출, escape 금지, 실패 시 publish 금지 및 resource admission을 checked owner로 제한한다. arbitrary callable의 이 계약 강제 여부는 확인되지 않았으며 공개 API로 확대 금지. 실제 DAT owner 구현을 다음 배치에서 확인한다.
- 4 alias를 별도 클래스/재개발 대상으로 세지 않음. 이 배치에서 기존 구현의 완성/시험 통과나 신규 제품 구현은 주장하지 않는다.

## 잔여
초기 34 신규 인벤토리 runtime source 중 11 본문 감사 완료, 23 미완. 변경 13 파일 미완, 합계 36 경로. 역사 GEN 1 별도 보류. 기존 382 carry-forward 기록은 변경 없이 보존하며 신규 심볼 장부와 합산해 전수 클래스 수로 주장하지 않는다. 다음은 DAT typed sample/layout/read storage/allocator와 binding의 replace 소유권 검증, 이후 나머지 TypeObject 및 모델 변경 파일. S05/ABI, G1–G7, 원본 review trace 및 활성 diagram/index 미결. D1 NO-GO. 제품/Core/CMake/compile/test/CI 변경 없음.
