# R2.2 독립 리뷰 전달 자료 — Gemini + Codex

사용자 2026-12-13 지시: Claude 한도 도달로 이번 리뷰 대상에서 제외. Gemini와 Codex 두 독립 리뷰만 수신한다.

- 리뷰 원본: af906f4e1af743730748e4c47c31e7b5a62f954d
- R2.2 계약 기준: c0b4d1ac88dbc5a455a992d9f733b1f4ea2ef3d2
- 이전 리뷰: fbb717b409a18e82e2a1084d59729aac79108b22
- 고정 dds-cdr: f9363e7a68124da5746da2ca1a2cc6383116c353
- 전달 자료는 원본 설계와 기존 소스의 스냅샷에 대한 별도 패키지이며 설계 변경을 의미하지 않는다.

## 전달 방법
Gemini: 01~11 TXT 업로드. 01의 요청서가 시작점이다. 이전 R2.1의 16 TXT와 독립 리뷰 원본은 이미 보유하면 재사용. 신규 요구가 있을 때 필요한 파일만 추가 제공한다.
Codex: 12 요청서를 입력하고 GitHub 원본 SHA에 고정해 직접 읽기 전용으로 리뷰. 01의 공통 요청도 준수한다. 저장소 접근 불가 시 01~11 TXT를 사용한다.
Claude: 신규 요청하지 않는다. 11에 포함된 과거 Claude 자료는 이력 증거만을 위한 것이다.

| 파일 | 내용 | 원본 구획 |
|---|---|---:|
| 01_GEMINI_REQUEST_AND_GATE.ko.txt | Gemini 요청/범위/게이트/위험 | 8 |
| 02_R22_DESIGN_CORRECTIONS.ko.txt | 변경 설계와 49 관찰 대응 | 8 |
| 03_CONTRACTS_MANIFEST.txt | 전체 계약 manifest | 1 |
| 04_CONTRACT_HEADERS_A.txt | 계약 헤더 A | 14 |
| 05_CONTRACT_HEADERS_B.txt | 계약 헤더 B | 14 |
| 06_CONTRACT_HEADERS_C.txt | 계약 헤더 C | 14 |
| 07_MODULE_DESIGN.txt | 11 관리 모듈 상세 선언 | 11 |
| 08_CLASS_DEPENDENCY_DIAGRAMS.txt | 클래스/의존성 DOT 원본 | 12 |
| 09_FLOWS_AND_FAILURE_CONTRACTS.txt | 시퀀스/상태/API/실패 계약 | 7 |
| 10_DECLARATION_DEPENDENCY_INDEX.txt | 선언/관계/의존성/일치 검증표 | 10 |
| 11_HISTORICAL_DELTA_TRACE.txt | 83 역사 관찰 추적/변경/이전 Claude 자료 | 7 |
| 12_CODEX_REQUEST.ko.txt | Codex 전용 독립 검토 요청 | 별도 작성 |

01~11 원본 구획 106개. GitHub에서 다시 읽어 각 BEGIN/END 수와 생성 시 문자열 길이 일치 확인. 42 헤더 원본 blob 식별자는 기존 HEADER_AGREEMENT 01~03과 일치. 이 검사는 자료 포장 확인이며 독립 설계 검증/바이트 해시 재계산/컴파일/런타임 시험이 아니다.

## 추가 자료와 제약
- OMG DDS-XTypes 1.3 formal/2020-02-04 및 normative Annex B/C IDL, DDS 1.4, DDSI-RTPS 2.5, IDL 4.2, DDS-PSM-Cxx 1.0 원본/소스/API 문서를 사용한다. 1.4 Beta는 별도 참고. 표준 PDF 및 외부 원본 보고서/이전 16 TXT는 이번 패키지에 복제하지 않았다. 원본 보고서 해시는 01 provenance에 있다.
- 기존 제품 소스는 변경하지 않았고 이번 패키지에는 전체 제품 소스나 dds-cdr 소스를 복제하지 않았다. 접근 불가 시 파일 경로와 버전/필요 이유를 정확히 요청한다.
- private repository이므로 GitHub 로그인 권한이 필요할 수 있다. TXT는 각 파일을 Raw 또는 다운로드 기능으로 개별 저장한다. ZIP/TAR 의존 없음.
- 41 활성 책임/86 논리 간선, 11 관리 모듈, 제품 라이브러리 1개. G1~G7 OPEN, S05 ABI blocked, D1 NO-GO. 실제 독립 리뷰 결과 미수신.
- 다음 단계: Gemini/Codex 보고서를 수신하고 중복/충돌을 독립 분석한 뒤 설계 수정 및 승인 조건을 정리한다. 사용자 D1 승인 전 구현/컴파일/시험/CI 금지.
