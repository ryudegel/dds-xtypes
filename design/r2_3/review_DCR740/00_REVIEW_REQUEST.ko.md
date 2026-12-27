# SMART DDS XTypes R2.3 · B27 독립 소스 검토 요청

## 1. 검토 요청

당신은 기존 코드 작성 과정에 참여하지 않은 독립 DDS/XTypes 소스 검토자다. 이전 작성자의 완료 판단을 전제로 하지 말고, 실제 함수와 OMG 규범 조항을 근거로 AR-008 전체 32건을 독립 평가하라. 신규 결함도 찾아라. 코드를 수정하거나 GitHub에 게시하지 말고 검토 결과만 반환하라.

- 저장소 https://github.com/ryudegel/dds-xtypes
- 브랜치 `xtypes-redesign-r2-1-impl-wire`
- 대상 스냅샷 `c43088155fedc8f6f2e2a7d4ae07e89d07d97110` (DCR-739)
- 마지막 제품 소스 변경 `2e407abcd0fec6b1e47675dbb292b823d0a6ec35` (DCR-738)
- 고정 Core https://github.com/ryudegel/dds-cdr/tree/f9363e7a68124da5746da2ca1a2cc6383116c353
- 기준 C++17, OMG DDS-XTypes 1.3. DDS 1.4, DDSI-RTPS 2.5, IDL 4.2, 적용하는 C++ PSM은 관련 항목에서 대조한다. XTypes 1.4 beta는 참고만 한다.
- 기준 소스나 표준이 없는 항목은 NEED_EVIDENCE로 표시한다. 이름 일치나 작성자 보고만으로 판정하지 않는다.

## 2. 범위와 순서

1. `repo/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md`의 원 지적을 먼저 읽는다.
2. P0 5건 → P1 13건 → P2 12건 → P3 2건 순서로 실제 소스를 확인한다. P3-01은 P2-12로 합쳐 한 번만 센다. 아래 결과 양식의 issue를 누락하지 않는다.
3. 원 규범과 42개 설계 계약을 비교하고 실제 성공·실패·경계 경로, 호출자, 의존 모듈, 시험 소스의 검증 의도를 대조한다. 설계 변경이 실제 코드에 반영되었는지 확인한다.
4. 제품 파일과 모듈 경계를 전수 확인한다. 헤더와 그 cpp 구현은 한 기능 단위로 집계하며 호환 헤더, 공개 PSM, GEN 호스트 도구 및 Core 경계를 구분한다.
5. 마지막에 작성자 자료와 판정을 비교한다. 기존 작성자 분류는 SOURCE 9, PARTIAL 20, DECISION 3이다. 독립 판정에는 직접 근거를 남긴다. NAME 371, RELATED 162, OPEN 6, 별도 BOUNDARY 4는 계약 대응 수치다. GEN OPEN 6과 HOST 6은 같은 항목이다. 124건의 SOURCE 44 / DELETE 20 / ALT 54 / HOST 6과 삭제/대체 이유도 검토한다.
6. 32건 이외 발견 사항은 신규 결함 양식에 기록한다. 심각도 P0~P3, 실제 영향, 최소 반례, 수정 권고, 관련 DCR를 명시한다.

## 3. 중점 확인 사항

- P0: XCDR1/XCDR2 표현·framing·Map 판본, writer/reader 타입 진화와 TryConstruct, assignability, TypeObject 및 SCC identity, 등록·Discovery·조회 수명, 파서 및 DynamicData 회수.
- P1: 실행 계획 중복과 pinned Core 재사용, journal 및 strong guarantee, TypeBuilder/DynamicType 보호, 전통/현대 PSM 분리, canonical KeyHash 및 KeyProjection, 생성기와 정적 코덱, closure 검증.
- P2/P3: descriptor 및 Union ID, 파일 구조와 ABI, XML/IDL 범위, 부동소수·텍스트·enum·Bitset, 예산과 메모리, 계약 추적 및 이름 제한.
- DDS-CDR Adapter: 헤더 개수를 모듈 수로 간주하지 말고 최신 제품 원장에서 기능 단위와 의존성으로 평가한다. Core가 제공하는 실행 로직 중복, 순환 의존, 불필요한 공개 표면, 정적/동적 공통 책임을 확인한다.
- 설계보다 구현이 타당한 경우 해당 함수, 규범 조항, 호환성, 실패 보장, 대안의 근거를 제시한다.
- 컴파일 가능성은 소스에서 추론하고 실제 빌드나 시험 결과로 표현하지 않는다.

## 4. 유지할 사용자 결정과 검증 제한

B18은 현재 PARTIAL 유지. B06 XTypes 1.3 Bitset 샘플 전송 미지원, H13-1 단일 노드 직접 자기참조 SCC, H13-2 선언 근거 불충분 익명 컬렉션, H13-3 다중 SCC 의존 그래프 자동 송신, H15-1 SCC 광고 크기 및 벤더별 RPC 매핑, H18-1 XML bitset 규범 문법 미확정은 재개 조건과 함께 기록한다. 이 범위 외 신규 결함은 그대로 보고한다. main, DynamicType, canonical 계약, pinned Core를 변경하지 않는다.

B27 구현 완료 판정 전 configure, build, compile, link, install, 시험 실행, CI, benchmark 금지. 시험 소스만 대조한다. B28~B33 HOLD, AR-008 PARTIAL, 009b HOLD, 제품 NO-GO. 이후 시험은 사용자가 승인한 GitHub Actions에서 수행한다.

## 5. 제공 자료

압축을 풀면 repo/는 대상 SHA의 검토용 파일 집합, core/는 고정 Core의 제품 컴파일 단위 10개와 직접/재귀 include 헤더 및 CMake 목록이다. 전체 Git history 또는 저장소 전체 clone은 아니다. 제품 원장 185개 물리 파일(154개 기능 단위), 계약 42개, 시험 소스 및 증거 문서가 포함된다. REPO_BLOBS.tsv와 CORE_BLOBS.tsv로 파일별 원래 Git blob ID를 확인할 수 있다. 별도 표준 PDF는 03_STANDARD_REFERENCES.md를 참고한다.

먼저 `design/r2_3/B27_AR008.tsv`, `B27_METHOD_TRACE.tsv`, `B27_PRODUCT_INVENTORY.tsv`, `B27_DCR685_OPEN124.tsv`, `B27_GEN_HOST.tsv`, `B27_INDEPENDENT_REVIEW_DCR739.ko.md`, `DESIGN_CHANGE_REGISTER_R23.tsv`를 `repo/` 안에서 참조한다. GitHub 접근이 허용되면 위 대상 SHA로 추가 파일을 열 수 있다. 필요한 원본이 누락되면 경로를 적고 해당 결론을 보류한다. 저장소 접근 권한이나 공개 설정을 변경하지 않는다.

## 6. 결과 제출

01_REVIEW_RESULTS.tsv에 32개 issue별 한 행을 작성한다.
- RESOLVED_SOURCE: 원 지적의 구현 대조가 충분함. 실행 검증은 별도.
- PARTIAL: 일부 구현 또는 조건 미충족.
- DEFECT: 결함 또는 명백한 계약 위반.
- ACCEPTED_HOLD: 기존 승인 보류의 범위와 일치함.
- NEED_EVIDENCE: 소스·표준·근거 부족으로 판정 불가.

각 행에 검토자/모델, 대상 SHA, 판정, OMG 버전·조항, 파일:함수:행, 반례 또는 잔여 조건, 심각도, 권고 조치, 필요한 후속 검증을 기록한다. 실행 상태는 모두 NOT RUN이다. 새 결함은 02_NEW_FINDINGS.tsv에 작성한다.

마지막 요약에는 판정별 수량(합계 32), 신규 P0~P3 건수, 승인된 보류 목록, B27 구현 완료 판정 가능 여부 및 이유, B28 이후에 반드시 실행할 시험, 제품 NO-GO 유지 여부를 적는다. 근거를 확보하지 못한 항목은 임의로 종결하지 않는다.
