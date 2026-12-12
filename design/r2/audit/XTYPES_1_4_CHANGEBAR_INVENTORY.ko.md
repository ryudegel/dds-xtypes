# XTypes 1.4 Beta Changebar — 초기 변경 이슈 인벤토리

2026-12-12 사용자 제공 ptc-26-02-01.pdf (446 PDF pages).
SHA-256: 80393ac03a2ff65bfb1e3789e6fd7f7b9d17be9797eb2ea27e7f4ff62cbf22c2.
원본 열기 및 페이지 전체 텍스트 추출 확인. 원본 PDF는 Git에 복제하지 않음.
관련 기준 자료: [REFERENCE_INPUTS_2026-12-12.ko.md](REFERENCE_INPUTS_2026-12-12.ko.md).

## 추출 결과
전체 페이지에서 DDSXTY14 뒤의 하이픈 또는 en dash 및 숫자를 정규식으로 추출, 중복 제거. 63개 고유 번호:
1, 2, 4, 5, 8, 12, 13, 15, 16, 18, 20, 21, 23, 25, 26, 27, 28, 29, 33, 35, 36, 37, 38, 39, 41, 42, 45, 46, 47, 48, 49, 51, 53, 54, 59, 60, 64, 67, 68, 72, 73, 74, 76, 77, 80, 87, 88, 89, 90, 95, 96, 97, 104, 107, 108, 131, 142, 164, 179, 180, 182, 187, 190.

이는 문서 내 이슈 표기 인벤토리이며 전체 변경 요구사항 수 또는 전체 OMG 이슈 해결 건수가 아니다. 삭제/추가 문구 혼재로 인해 changebar 단독 텍스트를 규범으로 해석하지 않는다. clean Beta 본문과 1.3 및 normative IDL 대조 후 판정한다.

## 우선 영향 분석 후보 (모두 OPEN)
페이지는 PDF 1-based 실제 페이지 번호, 표기 이슈 번호 위치이며 해당 이슈의 모든 요구사항 페이지를 뜻하지 않는다.

| DDSXTY14 | PDF 페이지 | 검토 대상 | 후보 모듈 |
|---|---|---|---|
| 2 | 48,49,50,51,61,69,79,84,91 | anonymous/named type 및 namespace 유일성 | MDL/BLD_SCOPE/VIEW/TYPEID |
| 13 | 68,69,70,71,237 | UTF-8 octet bound 및 UTF-16 code unit bound / byte length 구분 | DAT/IR/DYN/STAT/CDR |
| 28 | 61,64,71,72,124,172,180,182,197,237,249 | Fixed-point Decimal 정밀도 1~31, scale 0~precision, native/IDL/wire 영향 | COMMON/MDL/DAT/FRONT/GEN/TW/TYPEID/CDR |
| 38 | 26,346,350 | RTPS serialized key representation | IR/STAT/DYN/SUP |
| 80 | 55,58,59,60,80,81,82,97,98,99,119,120,121,122,123,125,127,128,152,165,337,427 | unit alternative set, range intersection, default, reader policy | MDL/COMP_NATIVE/COMP_EVIDENCE/MATCH/DAT |
| 108 | 47,60,75,76,77,78,79,96,108,143,144,178 | annotation definition/application 구분 | MDL/BLD/TOBJ_DTO/TYPEID/LOOK |
| 142 | 26,51,52,53,159,160,165,190,191,192,213,214,215,373 | documentation/license metadata | MDL/FRONT/GEN/TOBJ_DTO |
| 187 | 21,22,23,24,25,138,140,250,251,252,253,316,445 | profile 분리 및 XSD deprecation | G5/G6/FRONT/SUP |
| 190 | 23 | conformance profiles | G6/API |

## 설계 및 리뷰 정책
1.3 정식 기준 유지. 1.4 변경별 요구사항/영향/호환성/대응/결정 상태를 별도 추적한다. 실제 필요성이 확인된 모듈 경계만 보강한다. fixed decimal 등 신규 요구는 1.3 타입 종류나 wire 규칙을 변경하지 않는다. CDR 엔진 변경은 별도 검토와 승인 대상이다. 독립 리뷰 전에 전체 다이어그램 일괄 재생성. 제품 구현 및 컴파일은 D1 Go 이후. 이번 문서는 초기 인벤토리로 전수 설계 적합성 검증 완료가 아니며 D1 No-Go 유지.
