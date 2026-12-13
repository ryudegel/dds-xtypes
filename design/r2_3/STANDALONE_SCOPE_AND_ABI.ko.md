# 독립 라이브러리 완료 범위 및 S05 재분류

사용자 결정: 독립 DDS-XTypes를 개발하고 실제 특정 제품 통합 수정은 별도 요청 시 한다. S05를 삭제하거나 승인 완료로 표시하지 않는다. 공개 API는 OMG normative PSM 및 버전별 지원 범위, 자체 ABI는 플랫폼/툴체인 별 계약, wire interop은 별도 증거다. 벤더 C++ ABI 호환 또는 RTI DLL 직접 교체는 요구하지 않는다.

| 하위 ID | 범위 | 완료 증거 | 현재 |
|---|---|---|---|
| S05-A | 1.3 Annex C Traditional API, DDS-PSM-Cxx 1.0 Modern API 및 버전 차이 | per-method signature/namespace/return/error/ownership matrix, source consumer | OPEN |
| S05-B | 자체 XTypes shared library ABI | export/visibility, compiler+STL+CRT profile, create/release owner, exception boundary, source-less consumer 및 version baseline | OPEN |
| S05-C | 공통 native authority와 두 독립 PSM | 같은 semantics, 오류/loan/default/수명 매핑, cross-PSM parity | OPEN |
| S05-D | Core seam 및 TypeSupport registration/lookup correlation | 독립 시험용 participant/registry 및 endpoint pin fixture; production registry 중복 금지 | OPEN |
| S05-E | 외부 vendor API/behavior/wire 비교 | Fast DDS, Cyclone DDS, OpenDDS version-pinned fixtures 양방향. RTI 7.7 문서 비교; 실물 RTI 후속 | OPEN |
| S05-F | 실제 제품 Core 및 기존 binary 연동 | 실제 제품 헤더/export/registry/allocator/endpoint 자료 | DEFERRED_EXTERNAL (현재 완료 범위 제외) |

## 독립 실행 경계
Traditional/Modern facade -> 공통 내부 TypeSupport/DAT/model -> pinned dds-cdr. DDS_COMPOSE의 등록/광고와 LOOK/MATCH의 service state는 좁은 Core seam을 통해 시험한다. 외부 DDS는 test-only adapter 또는 wire peer로 사용하며 타 벤더 공개 헤더를 자체 공개 API 정의의 대체 표준으로 삼지 않는다. 독립 테스트 fixture가 실제 DDS participant/RTPS 구현을 대신했다는 이유로 wire discovery interoperability를 인증하지 않는다. 구현 시 실제 vendor 지원 기능/판본별 미지원 명시. DDS transport/HistoryCache/participant 자체를 복제하지 않는다.

## 승인 범위
Phase A: 내부 11 모듈 기능 (지원 표준/제외 명시; hand-authored static fixture). Phase B-standalone: 두 PSM, 자체 ABI, Core seam, builtin registration 및 discovery 검증. Phase C-external: 실제 제품 통합 요청 시. 기존 Phase B NO-GO의 외부 원인은 Phase C에만 남긴다. A/B 자체 승인·검증 조건은 그대로 OPEN이며 D1 NO-GO. S01–S04/S06–S13 및 beta S14–S16 기존 ledger 유지; 실제 runtime 적합성/전체 OMG profile 인증은 아님.

공개 ABI에 STL 타입을 포함할 경우 지원 compiler/standard-library/CRT/configuration 조합을 명시한다. DLL 간 할당/해제는 생성자 측 deleter 또는 동일 계약으로 보장; 공개 경계에서 내부 예외를 표준 오류로 변환. PIMPL은 필요한 공개 클래스에 한정하며 hot-path에 강제하지 않는다. static archive를 여러 DSO에 넣는 경우 process-global identity를 주장하지 않는다.
