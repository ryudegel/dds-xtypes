# R2 기준 자료 재확보 및 XTypes 1.4 Beta 추적 — 2026-12-12

## 원본 확인
사용자 제공 파일의 SHA-256을 현재 대화 실행 환경에서 직접 확인했다. 기존 기준 해시와 요청한 3개 파일 모두 일치한다. 두 tar.gz는 파일명 인벤토리 196/3354개를 확인했다.

| 파일 | SHA-256 | 역할 |
|---|---|---|
| formal-20-02-04.pdf | 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae | XTypes 1.3 정식 적합성 기준 |
| ptc-12-10-03.tar.gz | 274393470373c19257bf1f281616a6027dceeffa3ea07dc0ab429f28090ac44c | DDS-PSM-Cxx 1.0 원본 소스 |
| ptc-12-10-04.tar.gz | d197670bf3818fa4aac515ffdda16d0db78b33f711bb056dfed72b3a4bae8d01 | DDS-PSM-Cxx 1.0 API 문서 |
| ptc-26-02-06.pdf | f7a6e65dd7599d0aa60128e29bd8c792ae60aa985af539f01d92feffad0e585a | XTypes 1.4 Beta1 변경 추적 |

## 기준 버전과 전방 호환 설계
2026-12-12 OMG 공식 목록 확인: 1.3은 2020년 2월 정식, 1.4 Beta1은 2026년 8월 채택된 진행 중 버전. 1.4로 정식 적합성 기준을 변경하지 않는다. 1.4 변경 추적은 설계 제안이며 사용자 승인 없이 기존 wire/API 동작을 변경하지 않는다.
- 1.3 clause 및 Annex B/C/D, Traditional/Modern PSM의 원문 시그니처와 의미를 대조한다.
- 1.4 차이는 별도 표로 식별자/조항/1.3 요구/1.4 요구/영향 모듈/호환성/설계 대응/결정 상태를 기록한다. 변경 없음과 미검토를 구분한다.
- 우선 대상: type model/annotation, TypeObject 및 TypeIdentifier, TypeLookup, DynamicType/DynamicData, assignability/QoS, XCDR와 key 처리. 기존 모듈 계약과 version-independent TypeArena, pinned dds-cdr 재사용을 유지하고 실제 변경이 필요한 경계만 설계한다. 불필요한 version layer, API 중복, 임의의 wire-version 필드 추가는 금지한다.
- 1.4의 정정 사항은 1.3 해석 근거와 구분한다. 양립 가능한 정정이라도 원문과 판단 근거를 기록하고, 상충하는 동작은 명시적 검토/승인 없이 1.3 기준을 덮어쓰지 않는다.
- 공식 참조: https://www.omg.org/spec/DDS-XTypes/1.3/ , https://www.omg.org/spec/DDS-PSM-Cxx/1.0/ , https://www.omg.org/spec/DDS-XTypes/1.4/Beta1 . 추가 공개 자료: https://www.omg.org/spec/DDS-XTypes/1.4/Beta1/PDF/changebar (ptc/26-02-01); 1.4 normative IDL ptc/26-02-03, ptc/26-02-04, ptc/26-02-07. 공개 자료는 필요시 직접 확보하며 실패 시 사용자에게 요청한다.
- 원본 바이너리는 Git에 복제하지 않았다. 새 작업 환경은 해당 첨부에 접근 가능한지 확인한다. 자료 확보는 완료했으나 1.3/1.4 전수 비교 및 PSM 매핑은 아직 미완료. G1~G7 설계 검증/D1 No-Go 유지. 전체 다이어그램은 독립 리뷰 직전 일괄 갱신, 실제 컴파일/시험은 사용자 D1 Go 승인 후 수행.
