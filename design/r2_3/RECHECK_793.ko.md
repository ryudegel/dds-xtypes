# DCR-793 구현 재감사

기준 7ba44db3867ac8d79fe0e58fcced01227749451b. [파일 조사](RECHECK_793_FILES.tsv)는 기존 제품 목록 185경로와 생성기 관련 7경로의 미지원 표시를 수집했다. [추적표](RECHECK_793_TRACE.tsv)는 계약 42개, 추적 항목 544건을 대상으로 심벌 후보 540건과 경계 4건을 구분한다. 이름 또는 관련 구현의 존재만으로 동작과 표준 적합성이 입증되지는 않는다. 특히 GEN 6건은 기존 C++ 호스트 위치로 연결되므로 Python 구현 여부는 별도 검토했다.

## 남은 범위

- Python 생성기의 전처리, 전방 선언·재귀 참조, external, 사용자 주석, 복합 키, mutable union, C++ 예약어 처리를 보완해야 한다. 메타데이터는 내장 IDL의 등록 시점 변환으로 사전 생성 및 진화 호환성 검증이 남는다.
- src/DescriptorModel.cpp의 MemberDescriptorProperties::from에서 discriminator와 bitfield 변환이 거부된다. include/dds/xtypes/detail/AnnotationLiteral.hpp의 리터럴 지원 범위도 제한된다. 해당 입력이 지원 계약에 포함되는지 각각 확인해야 한다.
- B06 bitset wire 보류, B18 XML 부분 지원은 기존 결정이다. [B27 종료 근거](B27_DCR749.ko.md)의 후속 조치와 [독립 판정](B27_AR008.tsv)을 구별한다. 부분 20건은 현재 결함 수가 아니다.
- B28 진행 중이다. DCR-791에서 대형 블록 동적 복원과 TrackData 입력·코덱의 격차가 남았다. DCR-792 검증 결과는 사용자 확인 대상이다. B29~33 보류 및 제품 NO-GO를 유지한다.

## 독립 검토별 재확인 지점

|항목|기존 판정|후속 확인|
|---|---|---|
|AR-P0-01|PARTIAL|공통·정적 profile 및 다중 graph 정책 실패 시 출력과 lease 수명 대조 · XCDR1 순서 및 XCDR2 Map 판본 불일치 · TX/RX별 3바이트 거부 및 bare 허용|
|AR-P0-02|PARTIAL|B06 유지. 다단계 TRIM·USE_DEFAULT·MU 조합과 external 수명 재검토|
|AR-P0-03|PARTIAL|H13-1~3 및 H15-1의 자기참조·선언 근거·SCC 의존·광고 크기. 정적 복합 등록·변환 및 identity 계획 · FINAL 대응과 ordinary 두 도메인 확인. 기존 SCC·광고 HOLD 유지|
|AR-P0-04|RESOLVED_SOURCE|적용 위치별 중복·범위·음수 경계 대조|
|AR-P0-05|RESOLVED_SOURCE|장기 반복·활성 loan·allocator 최대치 측정 필요|
|AR-P1-01|RESOLVED_SOURCE|native와 원격 동일 정책에서 verdict 및 path 대조|
|AR-P1-02|PARTIAL|동일 schema에서 세 경로의 실패·정렬·예산 일치 확인|
|AR-P1-03|PARTIAL|전체 복제 fallback의 진입 조건과 할당량 측정|
|AR-P1-04|PARTIAL|NEW-05 PARTIAL. 별칭 이중 동결 제거. Slot 복구 유지. B28+ 반복·교차 조회 성능 및 할당 실패 복구 확인 후 비용 근거가 있을 때만 재개|
|AR-P1-05|RESOLVED_SOURCE|설치 소비자와 최소 모듈 조합 검증|
|AR-P1-06|PARTIAL|양 PSM union 선택과 map·bit·clear 오류 코드 대조|
|AR-P1-07|PARTIAL|외부 소비자 확인 후 legacy wrapper 축소 판정|
|AR-P1-08|PARTIAL|배열·상속·union·무제한과 정적/동적 결과 대조 · 명시적 public 상속 체인과 미지정 base 거부|
|AR-P1-09|PARTIAL|동시 교체·provider 수명과 호환 슬롯 폐기 조건|
|AR-P1-10|RESOLVED_SOURCE|두 단독 구성과 동시 구성 include 검사|
|AR-P1-11|PARTIAL|생성 field pack 완전성 및 octet 0xff 왕복. host 전체 모델 생성 대조 · FINAL 필드·PSM별 표면과 생성 결과의 실제 소비 확인 · 중첩 필드 포인터, manifest 용량 경계 · 상속 순서와 namespace 경계 · 선언 scope와 union 라벨·default 도달성 · 등록 증거와 바인딩 불일치, 상속 및 생성물 소비 · 분리 등록 헤더와 프로파일 지정 단건·문서 생성 · generated_static_consumer 두 매핑 및 XCDR 왕복 · NEW-04 RESOLVED_SOURCE. B28+ non-FINAL 거부와 octet 0xff 왕복 실행. 생성기 지원 범위 확대는 별도 설계 대상|
|AR-P1-12|PARTIAL|미해결 SCC 및 비검증 증거 차단 재검토 · Minimal 의존 검증과 DTO 복원 확인|
|AR-P1-13|RESOLVED_SOURCE|교차 arena 동등·비동등과 예산 실패 출력 확인|
|AR-P2-01|PARTIAL|비교 불가 경로에서 Unsupported 전파 범위|
|AR-P2-02|RESOLVED_SOURCE|비연속 명시 ID와 자동 배정 충돌 사례|
|AR-P2-03|PARTIAL|표준 공개 범위와 확장 경계 독립 검토|
|AR-P2-04|PARTIAL|동일 객체 중복 해석 횟수 계측|
|AR-P2-05|PARTIAL|ABI와 독립 소비자 확인 후 추가 이동 판정|
|AR-P2-06|PARTIAL|단순 파일 길이 외 외부 사용 근거 확인|
|AR-P2-07|ACCEPTED_HOLD|H18-1 기존 재개 조건 유지|
|AR-P2-08|PARTIAL|크기별 stack·heap·실패 원자성 측정|
|AR-P2-09|RESOLVED_SOURCE|도메인 경계와 예산 소진 대조|
|AR-P2-10|PARTIAL|NaN·음의 0·무한대 출력 및 key 정책 확인. JSON 숫자 문법, XML 단순 값, 복합 문서 범위 · 문자열 escape 및 구조체 staged write 실패 보존 확인 · 중첩 실패 보존, 배열 길이, CDATA 및 문자 참조 · 다차원 배열과 구조체 시퀀스 실패 보존 · XML 닫힘·중복 map key·union 분기 변경 실패 보존 · binary128 경계 및 XML namespace·선택 분기·배열|
|AR-P2-11|PARTIAL|비정렬 입력 fallback 및 schema 반복 비용 측정|
|AR-P2-12|ACCEPTED_HOLD|사용자 B06 유지. 비표준 치환 금지|
|AR-P3-02|RESOLVED_SOURCE|제품 원장 변경 시 README 수치 재대조|
|AR-P3-03|RESOLVED_SOURCE|서로 다른 도메인의 한도 및 경계값 검토|
