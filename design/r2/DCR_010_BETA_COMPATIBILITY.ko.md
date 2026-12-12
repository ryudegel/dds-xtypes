# DCR-010 — XTypes 1.4 Beta 호환성 설계와 63개 이슈별 추적

기준 83a7a6f4d8161ce8d2ba5176216fad6e1c1c5fdc. 1.3 formal/2020-02-04 정식 기준 유지. Beta clean ptc/26-02-06 SHA256 f7a6e65dd7599d0aa60128e29bd8c792ae60aa985af539f01d92feffad0e585a, changebar ptc-26-02-01 SHA256 80393ac03a2ff65bfb1e3789e6fd7f7b9d17be9797eb2ea27e7f4ff62cbf22c2. 실제 파일에서 pdftotext, DDSXTY14 번호 중복 제거 63개 및 PDF 물리 페이지 위치 재확인. [이슈별 영향/설계 대응 매트릭스](audit/XTYPES_1_4_DELTA.tsv)는 63/63 고유 이슈를 영향 후보 모듈과 대응 방향에 연결한다. 이는 전체 이슈 원문 요구사항 및 실제 호환성 PASS가 아니다. 신규 규범 IDL files 및 각 이슈 상세는 추가 검증 필요.

## 1. 버전 확장 계약 (제안)
- 1.3의 Kind/wire discriminator 값, native TypeRef, CDR profile은 그대로 유지한다. 표준 edition은 wire에서 추정하지 않고 API/config/negotiation에서 명시한다. normative IDL edition별 boundary codec/mapping만 달라질 수 있게 한다. TypeArena는 단일 권위로 유지하고 별도 베타 arena/library 복제 금지. unknown field는 보존 가능 DTO/semantic projection 구분; 해석할 수 없으면 Unsupported 또는 InsufficientInformation, 값 추측 금지.
- 표준 버전, encoding version, map variant, framing header edition, key serialization purpose는 독립 축. 기존 SampleProfile.encoding이 곧 XTypes edition이 아님. compatibility policy에 새 1.4 필드 추가 전 standard profile adapter의 디폴트/누락 semantics를 먼저 확정한다. legacy peer에는 기존 값만 사용.
- Beta1 implementation opt-in은 이번 범위 밖. architecture review에서는 확장 지점과 영향 범위만 평가한다. 1.4를 정식 적합성으로 선언하거나 1.3 wire를 변경하지 않는다.

## 2. 실제 clean Beta 본문 대조 — 중점 변경
1. DDSXTY14-28 fixed decimal: §7.2.3.1.3, §7.4.3.5.3 rules (31), 인쇄 p194–195. 1~31 digits, scale 0..precision, base10. XCDR1 packed decimal nibbles/sign C,D; XCDR2 precision bucket Int8/16/32/64 또는 hi64+lo64 pair. Architecture candidate: Type metadata에 precision/scale, 정확한 signed unscaled integer value representation(C++17 portable pair/decimal coefficient) 사용. binary128 floating-point 대체 금지. DAT tagged scalar, schema/IR Kind 및 TypeObject normative IDL edition-aware. CDR byte algorithm은 dds-cdr의 별도 capability 확장/승인 필요; XTypes에서 독자 구현 금지. 1.3에서 Unsupported.
2. DDSXTY14-38 serialized key: §7.6.8.1–.2 인쇄 p286. 1.4 keyhash는 RTPS2.5 §9.6.4.8로 위임; SerializedPayload용 key는 key-only projection과 원래 sample의 DataRepresentation 사용. 1.3 §7.6.8 hash algorithm의 FINAL/MemberId sort/bare XCDR2 BE/max-size 분기와 동일 operation으로 합치지 않는다. keyhash canonical vs serialized-key payload vs KeyErased 독립 purpose 계약. 1.4 payload의 exact order/framing은 RTPS normative 재대조 후 확정. keyless root의 DDS semantics와 nested key projection 구분.
3. DDSXTY14-80/12/107: §7.2.5.4 및 §7.6.3.4.1–.2 인쇄 p82–85,277–279. ignore_literal_names, ignore_units, ignore_unspecified_units, ignore_ranges, use_xtypes_1_3_union_assignability 추가 옵션. §7.2.5.4.9의 ignore_units TRUE/FALSE 설명과 §7.2.5.4.8 override 설명 간 모호성을 그대로 기록; .4.11 제목/본문 및 cross-ref 불일치 확인 필요. unit name alternatives, wildcard and range intersection은 native metadata + evidence knowledge; missing Minimal metadata는 임의로 unspecified로 변환하지 않는다. 1.3 정책과 새 정책 분리, default의 body/QoS/IDL 불일치 검증 전 동작 확정 금지.
4. DDSXTY14-42/90: clean Beta §7.6.3.1.2 Table57 p262에도 XCDR2 0006/0007,0008/0009,000a/000b와 RTPS2.5 Table10.3의 0010/0011,0014/0015,0012/0013 차이가 남음. 기존 HeaderEdition 분리 유지. 1.4라고 자동 변경하거나 두 값을 자동 수용하지 않는다.
5. DDSXTY14-59/74: §7.5.2.11.9 p256 union discriminator ID0 명시. DAT의 별도 selector는 이 매핑을 지원하지만 1.3 exact public ID 결정은 S08. append index 문구는 clean Beta에도 'one greater' 유지.
6. DDSXTY14-5/187/190: Annex A p287은 DDS-XML1.2 schemas 재사용을 명시; XSD type representation 폐기, 프로파일 재구성. 1.3 XML type/data와 legacy profile 삭제 금지. normative source version과 profile labels를 제품에서 명시한다.
7. Annex B/C/D는 clean Beta에서 machine-readable IDL을 권위로 명시. 특히 1.4 TypeObject와 DynamicData의 신규 discriminators/operations 확정 전에 exact IDL 파일을 직접 확보하고 비교해야 한다. PDF만으로 전체 signature 확인했다고 주장하지 않는다.

## 3. 검증/잔여
매트릭스 63 rows, 63 unique IDs, 영향 모듈명은 manifest 39개 + DOCS 외 없음. 각각 owner 및 proposed response를 포함. 전체 규범 비교 및 compatibility implementation은 미완. S14 fixed-decimal capability, S15 key serialization edition, S16 beta policy/metadata and normative IDL 추가. 1.4 베타는 참조/확장성 검토 항목이며 1.3 D1 설계 검증과 구분한다. No compile/runtime/diagram generation, D1 No-Go.
