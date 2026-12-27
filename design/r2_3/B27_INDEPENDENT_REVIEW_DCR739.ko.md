# B27 독립 검토 자료 · DCR-739

2026-12-27 · [대상 소스 2e407abcd0fec6b1e47675dbb292b823d0a6ec35](https://github.com/ryudegel/dds-xtypes/tree/2e407abcd0fec6b1e47675dbb292b823d0a6ec35)

## 검토 범위

AR-008의 P0 5건, P1 13건, P2 12건, P3 2건이다. 구 P3-01은 P2-12에서만 다룬다. 58개 파일의 소스 참조 178개를 대상 커밋에 고정했다. 아래 분류는 작성자 판단이다. SOURCE 9건은 구현 근거, PARTIAL 20건은 잔여 확인 또는 차이, DECISION 3건은 정책 경계다. 독립 판정은 전부 대기 중이다.

[판정 원장](B27_AR008.tsv) · [계약별 위치](B27_METHOD_TRACE.tsv) · [기존 미결 124건](B27_DCR685_OPEN124.tsv) · [호스트 6건](B27_GEN_HOST.tsv) · [제품 목록](B27_PRODUCT_INVENTORY.tsv)

검토자는 각 원 지적과 실제 함수의 성공·실패 경로를 비교하고 대상 SHA, 항목 ID, 판정, 소스 근거, 반례나 남은 조건을 남긴다. 검토 대상이 바뀌면 해당 항목의 근거를 새 SHA에서 재확인한다. 제품 연결표의 HOST 6건은 제품 OPEN 6건과 같은 항목이다. B18과 B06, H13-1~3, H15-1, H18-1은 기존 결정을 유지한다.

## DCR-738 · AR-P0-01

[ReceivePlan::bind](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicTypeSupport.cpp#L42)와 [DynamicTypeSupport::prepare](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicTypeSupport.cpp#L839)는 CoreTable60과 CoreTable39FourOctet의 4바이트 헤더가 들어갈 수 없는 유효한 본문 설정을 LimitExceeded로 거부한다. 기존에는 바인딩 후 프레임 검사나 송신 단계까지 진행할 수 있었다. bare 경로에는 헤더 하한을 적용하지 않는다. 4바이트 이상이라는 조건만으로 실제 표본 수용을 보장하지 않는다.

[시험 소스](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/native_dynamic_codec_test.cpp#L377)는 송신·수신 각각의 3바이트 한도, 실패 후 기존 지원 객체와 수신 정책 재사용, 동일 한도의 bare 표본 수신을 다룬다. 실행하지 않았다.

B27 PARTIAL · B28~33 HOLD · AR-008 PARTIAL · 009b HOLD · 독립 판정 0/32 · 제품 NO-GO. 구현 완료 판정 전 configure/build/compile/link/install/시험/CI/benchmark 금지. [이후 GitHub Actions 조건](B27_DCR681.ko.md)을 유지한다.

## 항목별 대조

### AR-P0-01 · PARTIAL

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L37) · DCR 629,630,669,670,674,675,677,679,680,682,683,686,688,689,694,732,738

동일 writer라도 RX 권한과 표현이 다르면 거부하는가? 3바이트 한도를 쓰는 TX·RX와 bare 입력을 구분하고 등록·조회 lease가 유지되는 동안 삭제를 막는가?

- 작성자 근거 — 송수신 bound profile, 그래프 최대 증명, 조회 사용량·역조회·삭제, 일괄 등록 및 출력 한도 구현, 복수 동적 RX 및 광고 본문 보호 · 미결 원장 20건 대조 · 4바이트 미만 프레임 한도 바인딩 거부
- 남은 확인 — 공통·정적 profile 및 다중 graph 정책 실패 시 출력과 lease 수명 대조 · XCDR1 순서 및 XCDR2 Map 판본 불일치 · TX/RX별 3바이트 거부 및 bare 허용
- 소스 — [TypeLookupService.cpp L279](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/discovery/TypeLookupService.cpp#L279) · [TypeRegistry.hpp L207](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/TypeRegistry.hpp#L207) · [TypeLookupStore.hpp L351](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/TypeLookupStore.hpp#L351) · [TypeSupport.hpp L92](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/TypeSupport.hpp#L92) · [DynamicTypeSupport.cpp L668](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicTypeSupport.cpp#L668) · [DynamicTypeSupport.cpp L769](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicTypeSupport.cpp#L769) · [TypeDiscoveryXcdr2.hpp L480](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/TypeDiscoveryXcdr2.hpp#L480) · [TypeSupport.hpp L102](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/TypeSupport.hpp#L102) · [DynamicTypeSupport.cpp L90](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicTypeSupport.cpp#L90) · [TypeLookupService.cpp L110](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/discovery/TypeLookupService.cpp#L110) · [TypeLookupStore.hpp L95](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/TypeLookupStore.hpp#L95) · [SampleProfile.hpp L63](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/SampleProfile.hpp#L63) · [KeyHash.hpp L15](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/KeyHash.hpp#L15) · [TypeDiscoveryXcdr2.hpp L804](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/TypeDiscoveryXcdr2.hpp#L804) · [SampleProfile.hpp L67](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/SampleProfile.hpp#L67) · [TypeRegistry.hpp L180](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/TypeRegistry.hpp#L180) · [TypeLookupStore.hpp L58](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/TypeLookupStore.hpp#L58) · [TypeLookupStore.hpp L68](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/TypeLookupStore.hpp#L68) · [TypeLookupStore.hpp L128](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/TypeLookupStore.hpp#L128) · [TypeSupport.hpp L80](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/TypeSupport.hpp#L80) · [DynamicTypeSupport.cpp L132](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicTypeSupport.cpp#L132) · [DynamicTypeSupport.cpp L149](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicTypeSupport.cpp#L149) · [DynamicTypeSupport.cpp L162](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicTypeSupport.cpp#L162) · [DynamicTypeSupport.cpp L33](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicTypeSupport.cpp#L33) · [DynamicTypeSupport.cpp L42](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicTypeSupport.cpp#L42) · [DynamicTypeSupport.cpp L645](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicTypeSupport.cpp#L645) · [DynamicTypeSupport.cpp L664](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicTypeSupport.cpp#L664) · [DynamicTypeSupport.cpp L839](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicTypeSupport.cpp#L839) · [StaticTypeSupport.hpp L154](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/StaticTypeSupport.hpp#L154) · [StaticTypeSupport.hpp L439](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/StaticTypeSupport.hpp#L439)

### AR-P0-02 · PARTIAL

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L38) · DCR 609,622,623,682,686,688,690,691,692

writer에서 읽은 뒤 reader에 변환할 때 중첩 TRIM·USE_DEFAULT·must-understand 실패가 원래 표본과 external 소유권을 보존하는가?

- 작성자 근거 — writer schema 기반 변환과 exact 수신 분리 · 미결 원장 14건 대조
- 남은 확인 — B06 유지. 다단계 TRIM·USE_DEFAULT·MU 조합과 external 수명 재검토
- 소스 — [NativeConversion.cpp L34](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeConversion.cpp#L34) · [DynamicDecode.cpp L76](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicDecode.cpp#L76) · [DynamicTypeSupport.cpp L162](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicTypeSupport.cpp#L162) · [WireAssignability.hpp L31](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/WireAssignability.hpp#L31) · [NativeConversion.cpp L290](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeConversion.cpp#L290) · [DynamicDecode.cpp L229](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicDecode.cpp#L229) · [DynamicDecode.cpp L247](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicDecode.cpp#L247) · [DynamicTypeSupport.cpp L33](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicTypeSupport.cpp#L33) · [DynamicTypeSupport.cpp L78](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicTypeSupport.cpp#L78) · [DynamicTypeSupport.hpp L50](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicTypeSupport.hpp#L50) · [NativeConversionPlan.hpp L47](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/NativeConversionPlan.hpp#L47) · [WireAssignability.hpp L52](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/WireAssignability.hpp#L52)

### AR-P0-03 · PARTIAL

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L39) · DCR 628,635,638,687,689,690,692,693,697,698,701

Complete·Minimal 쌍과 정적 등록이 동일 snapshot에 묶이는가? H13-1~3 및 H15-1에서 추측한 광고나 송신이 없는가?

- 작성자 근거 — project_objects 송신 경로 존재 · 미결 원장 44건 대조
- 남은 확인 — H13-1~3 및 H15-1의 자기참조·선언 근거·SCC 의존·광고 크기. 정적 복합 등록·변환 및 identity 계획 · FINAL 대응과 ordinary 두 도메인 확인. 기존 SCC·광고 HOLD 유지
- 소스 — [OrdinaryTypeInformation.cpp L515](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/OrdinaryTypeInformation.cpp#L515) · [SampleProfile.hpp L155](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/SampleProfile.hpp#L155) · [TypeDiscoveryXcdr2.hpp L587](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/TypeDiscoveryXcdr2.hpp#L587) · [ScalarTypeSupportConversion.hpp L124](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/ScalarTypeSupportConversion.hpp#L124) · [DynamicTypeSupport.cpp L943](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicTypeSupport.cpp#L943) · [TypeObjectWire.cpp L871](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/TypeObjectWire.cpp#L871) · [CollectionTypeSupportConversion.hpp L77](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/CollectionTypeSupportConversion.hpp#L77) · [StructureTypeSupportConversion.hpp L22](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/StructureTypeSupportConversion.hpp#L22)

### AR-P0-04 · SOURCE

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L40) · DCR 639,647

명시적 정수 8종과 주석의 허용 위치·음수 경계·중복 적용에서 인식과 오류 처리가 일치하는가?

- 작성자 근거 — 명시 정수 8종과 내장 주석 site 처리
- 남은 확인 — 적용 위치별 중복·범위·음수 경계 대조
- 소스 — [IdlTypeParser.cpp L1846](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/IdlTypeParser.cpp#L1846) · [IdlTypeParser.cpp L1182](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/IdlTypeParser.cpp#L1182) · [IdlTypeParser.cpp L1234](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/IdlTypeParser.cpp#L1234)

### AR-P0-05 · SOURCE

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L41) · DCR 621,625,693

중간 레코드 회수와 꼬리 압축에서 활성 loan과 논리 ID를 보존하는가? 장기 메모리 증거는 후속 측정으로 분리했는가?

- 작성자 근거 — 삭제 꼬리 제거와 append 전 중간 구멍 압축. 논리 ID 유지 · 미결 원장 1건 대조
- 남은 확인 — 장기 반복·활성 loan·allocator 최대치 측정 필요
- 소스 — [NativeData.cpp L2276](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeData.cpp#L2276) · [NativeData.cpp L2575](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeData.cpp#L2575) · [NativeDataMutation.cpp L70](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeDataMutation.cpp#L70)

### AR-P1-01 · SOURCE

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L47) · DCR 634,638,688,691

동일 정책의 로컬·원격 Minimal 비교가 동일 verdict와 실패 경로를 반환하는가?

- 작성자 근거 — Minimal 경로에 공통 비교 엔진 사용 · 미결 원장 12건 대조
- 남은 확인 — native와 원격 동일 정책에서 verdict 및 path 대조
- 소스 — [MinimalTypeObject.hpp L792](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/MinimalTypeObject.hpp#L792) · [WireAssignability.hpp L37](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/WireAssignability.hpp#L37) · [TypeIdentityEvidence.hpp L94](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/TypeIdentityEvidence.hpp#L94) · [WireAssignability.hpp L52](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/WireAssignability.hpp#L52) · [NativeConversionPlan.hpp L47](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/NativeConversionPlan.hpp#L47)

### AR-P1-02 · PARTIAL

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L48) · DCR 584,585,688,692

세 실행 계획의 중복 저장을 막고 경로별 정렬·한도·실패 처리가 일치하는가?

- 작성자 근거 — 단일 variant 보유. 세 계획의 전문 실행 경로 유지 · 미결 원장 5건 대조
- 남은 확인 — 동일 schema에서 세 경로의 실패·정렬·예산 일치 확인
- 소스 — [DynamicCodec.hpp L680](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicCodec.hpp#L680) · [DynamicTypeSupport.cpp L855](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicTypeSupport.cpp#L855) · [DynamicCodec.hpp L729](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicCodec.hpp#L729) · [DynamicTypeSupport.cpp L10](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicTypeSupport.cpp#L10) · [DynamicTypeSupport.cpp L839](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicTypeSupport.cpp#L839)

### AR-P1-03 · PARTIAL

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L49) · DCR 597,604,621,625,693

격리한 컨테이너만 기록하는 경로와 전체 복제 경로의 진입 조건이 구분되며 실패 시 원본을 보존하는가?

- 작성자 근거 — 편집 journal 및 변경 컨테이너 격리 · 미결 원장 1건 대조
- 남은 확인 — 전체 복제 fallback의 진입 조건과 할당량 측정
- 소스 — [NativeDataMutation.cpp L70](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeDataMutation.cpp#L70) · [NativeData.cpp L2575](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeData.cpp#L2575) · [NativeDataAccess.cpp L1215](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeDataAccess.cpp#L1215) · [NativeDataAccess.cpp L1259](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeDataAccess.cpp#L1259) · [NativeDataAccess.cpp L1315](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeDataAccess.cpp#L1315)

### AR-P1-04 · PARTIAL

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L50) · DCR 641,654,661

멤버 편집 도중 callback이 실패해도 기존 멤버와 읽기 뷰가 유효한가?

- 작성자 근거 — MemberEdit 복구와 읽기 뷰 재사용
- 남은 확인 — 임의 callback의 전체 복구 사본 유지 비용 확인
- 소스 — [TypeGraphDraft.hpp L964](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/TypeGraphDraft.hpp#L964) · [TypeGraphDraft.cpp L24](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/TypeGraphDraft.cpp#L24)

### AR-P1-05 · SOURCE

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L51) · DCR 664,666,669

최소 schema 소비자가 full 모델 없이 구성되고 설치 목록에 lookup service 의존성이 포함되는가?

- 작성자 근거 — schema·full 의존 분리. 누락된 lookup service 설치 목록 보완
- 남은 확인 — 설치 소비자와 최소 모듈 조합 검증
- 소스 — [XTypesModules.cmake L3](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/cmake/XTypesModules.cmake#L3) · [CMakeLists.txt L377](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/CMakeLists.txt#L377)

### AR-P1-06 · PARTIAL

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L52) · DCR 592,601,624,642,643,688

양 PSM에서 Union 판별자·대여·Map·bit·clear의 반환 상태와 복사 범위가 일치하는가?

- 작성자 근거 — 판별자·loan·복합 복사 경로 · 미결 원장 2건 대조
- 남은 확인 — 양 PSM union 선택과 map·bit·clear 오류 코드 대조
- 소스 — [BindingDataReference.hpp L90](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/BindingDataReference.hpp#L90) · [BindingDataReference.hpp L346](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/BindingDataReference.hpp#L346) · [ModernDynamicCodec.hpp L11](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/ModernDynamicCodec.hpp#L11) · [BindingDataReference.hpp L134](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/BindingDataReference.hpp#L134) · [BindingDataReference.hpp L354](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/BindingDataReference.hpp#L354) · [BindingDataReference.hpp L355](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/BindingDataReference.hpp#L355)

### AR-P1-07 · PARTIAL

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L53) · DCR 649,656,693

legacy wrapper 제거 여부를 실제 소비자 의존성으로 판단했는가? 단순 이름 일치만으로 제거하지 않았는가?

- 작성자 근거 — 내부 호출 경계 분리. 후보 wrapper 시험 참조 존재 · 미결 원장 1건 대조
- 남은 확인 — 외부 소비자 확인 후 legacy wrapper 축소 판정
- 소스 — [BindingMapping.hpp L7](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/BindingMapping.hpp#L7) · [binding_mapping_test.cpp L10](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/tests/binding_mapping_test.cpp#L10) · [BindingDataReference.hpp L134](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/BindingDataReference.hpp#L134)

### AR-P1-08 · PARTIAL

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L54) · DCR 659,663,669,678,686,726

중첩 키와 루트 키를 구분하며 상속·Union·배열 및 무제한 키의 정적·동적 projection이 일치하는가?

- 작성자 근거 — 선언 key와 중첩 기여 분리. graph projection 사용 · 미결 원장 1건 대조
- 남은 확인 — 배열·상속·union·무제한과 정적/동적 결과 대조 · 명시적 public 상속 체인과 미지정 base 거부
- 소스 — [CanonicalKeyProjection.cpp L15](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/CanonicalKeyProjection.cpp#L15) · [StaticFinalStructCodec.hpp L303](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/StaticFinalStructCodec.hpp#L303) · [DynamicTypeSupport.cpp L698](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/DynamicTypeSupport.cpp#L698) · [CanonicalKeyProjection.cpp L50](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/CanonicalKeyProjection.cpp#L50) · [CanonicalKeyProjection.cpp L137](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/CanonicalKeyProjection.cpp#L137) · [CanonicalKeyProjection.cpp L252](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/CanonicalKeyProjection.cpp#L252)

### AR-P1-09 · PARTIAL

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L55) · DCR 656,688

명시 parser와 호환 슬롯 교체 중 provider가 살아 있고 실패 시 이전 문서가 유지되는가?

- 작성자 근거 — mutex 기반 호환 슬롯과 명시 parser 병존 · 미결 원장 8건 대조
- 남은 확인 — 동시 교체·provider 수명과 호환 슬롯 폐기 조건
- 소스 — [ExternalTypeSource.hpp L90](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/ExternalTypeSource.hpp#L90) · [TypeParser.cpp L65](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/TypeParser.cpp#L65) · [TypeParser.hpp L106](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/TypeParser.hpp#L106) · [TypeParser.hpp L177](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/TypeParser.hpp#L177)

### AR-P1-10 · SOURCE

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L56) · DCR 643,656

각 매핑 단독 소비 시 상대 매핑 헤더가 유입되지 않고 명시적 교차 어댑터만 두 매핑에 의존하는가?

- 작성자 근거 — 명시적 교차 어댑터에서만 두 codec 결합
- 남은 확인 — 두 단독 구성과 동시 구성 include 검사
- 소스 — [PsmDynamicCodec.hpp L3](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/PsmDynamicCodec.hpp#L3) · [CMakeLists.txt L383](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/CMakeLists.txt#L383)

### AR-P1-11 · PARTIAL

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L57) · DCR 644,658,662,667,684,686,687,690,691,692,694,699,704,705,710,712,717,718,723,725,726,728,731,733,735,736

octet 0xff와 Boolean을 구분하는가? 생성기 반복 ID·깊이 제한·필드 완전성 및 APPENDABLE의 지원 범위를 각각 확인했는가?

- 작성자 근거 — std::byte와 Boolean 호환 도메인 분리. framing 제한. 호스트 원시 배열과 시퀀스 헤더 생성 확장 · 미결 원장 19건 대조 · 반복 ID의 중첩 타입명과 깊이 오류 처리
- 남은 확인 — 생성 field pack 완전성 및 octet 0xff 왕복. host 전체 모델 생성 대조 · FINAL 필드·PSM별 표면과 생성 결과의 실제 소비 확인 · 중첩 필드 포인터, manifest 용량 경계 · 상속 순서와 namespace 경계 · 선언 scope와 union 라벨·default 도달성 · 등록 증거와 바인딩 불일치, 상속 및 생성물 소비 · 분리 등록 헤더와 프로파일 지정 단건·문서 생성 · generated_static_consumer 두 매핑 및 XCDR 왕복
- 소스 — [StaticTypeSupport.hpp L39](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/StaticTypeSupport.hpp#L39) · [StaticScalarCodec.hpp L45](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/StaticScalarCodec.hpp#L45) · [StaticTypeSupport.hpp L136](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/StaticTypeSupport.hpp#L136) · [StaticTypeSupport.hpp L479](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/StaticTypeSupport.hpp#L479) · [StaticTypeSupport.hpp L138](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/StaticTypeSupport.hpp#L138) · [StaticTypeSupport.hpp L364](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/StaticTypeSupport.hpp#L364) · [StaticTypeSupport.hpp L444](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/StaticTypeSupport.hpp#L444) · [PrimitiveCodecGenerator.hpp L146](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/tools/codegen/PrimitiveCodecGenerator.hpp#L146) · [PrimitiveCodecGenerator.hpp L175](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/tools/codegen/PrimitiveCodecGenerator.hpp#L175) · [PrimitiveCodecGenerator.hpp L207](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/tools/codegen/PrimitiveCodecGenerator.hpp#L207) · [PrimitiveCodecGenerator.hpp L338](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/tools/codegen/PrimitiveCodecGenerator.hpp#L338) · [PrimitiveCodecGenerator.hpp L410](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/tools/codegen/PrimitiveCodecGenerator.hpp#L410) · [PrimitiveCodecGenerator.hpp L473](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/tools/codegen/PrimitiveCodecGenerator.hpp#L473) · [PrimitiveCodecGenerator.hpp L648](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/tools/codegen/PrimitiveCodecGenerator.hpp#L648) · [PrimitiveCodecGenerator.hpp L676](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/tools/codegen/PrimitiveCodecGenerator.hpp#L676) · [PrimitiveCodecGenerator.hpp L697](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/tools/codegen/PrimitiveCodecGenerator.hpp#L697) · [PrimitiveCodecGenerator.hpp L701](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/tools/codegen/PrimitiveCodecGenerator.hpp#L701) · [StaticFinalStructCodec.hpp L269](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/StaticFinalStructCodec.hpp#L269) · [PrimitiveCodecGenerator.hpp L152](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/tools/codegen/PrimitiveCodecGenerator.hpp#L152) · [PrimitiveCodecGenerator.hpp L234](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/tools/codegen/PrimitiveCodecGenerator.hpp#L234) · [PrimitiveCodecGenerator.hpp L306](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/tools/codegen/PrimitiveCodecGenerator.hpp#L306) · [PrimitiveCodecGenerator.hpp L709](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/tools/codegen/PrimitiveCodecGenerator.hpp#L709) · [PrimitiveCodecGenerator.hpp L717](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/tools/codegen/PrimitiveCodecGenerator.hpp#L717) · [PrimitiveCodecGenerator.hpp L451](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/tools/codegen/PrimitiveCodecGenerator.hpp#L451) · [PrimitiveCodecGenerator.hpp L543](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/tools/codegen/PrimitiveCodecGenerator.hpp#L543) · [StaticTypeSupport.hpp L439](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/StaticTypeSupport.hpp#L439)

### AR-P1-12 · PARTIAL

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L58) · DCR 632,636,637,638,679,688,689,693,701

ordinary와 SCC 모두 의존성·identity 검증 이전의 게시를 차단하는가? 검증 실패가 이전 게시물을 훼손하지 않는가?

- 작성자 근거 — SCC와 ordinary 검증 후 게시 · 미결 원장 15건 대조
- 남은 확인 — 미해결 SCC 및 비검증 증거 차단 재검토 · Minimal 의존 검증과 DTO 복원 확인
- 소스 — [OrdinaryTypeInformation.cpp L1046](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/OrdinaryTypeInformation.cpp#L1046) · [TypeLookupService.cpp L357](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/discovery/TypeLookupService.cpp#L357) · [TypeDiscoveryXcdr2.hpp L480](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/TypeDiscoveryXcdr2.hpp#L480) · [TypeLookupService.hpp L39](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/TypeLookupService.hpp#L39) · [TypeDiscoveryXcdr2.hpp L514](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/TypeDiscoveryXcdr2.hpp#L514) · [TypeObjectWire.cpp L871](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/TypeObjectWire.cpp#L871) · [TypeLookupService.hpp L159](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/TypeLookupService.hpp#L159)

### AR-P1-13 · SOURCE

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L59) · DCR 591,599,627

서로 다른 arena에서 구조적으로 같은 표본과 다른 표본을 구분하고 예산 실패 시 출력이 보존되는가?

- 작성자 근거 — 다른 snapshot은 ResolvedTypeComparison을 거친다
- 남은 확인 — 교차 arena 동등·비동등과 예산 실패 출력 확인
- 소스 — [NativeDataAccess.cpp L1998](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeDataAccess.cpp#L1998) · [NativeDataAccess.cpp L1991](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeDataAccess.cpp#L1991)

### AR-P2-01 · PARTIAL

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L65) · DCR 655,661

표준 동등성에서 출처가 배제되며 비교 불가와 실제 불일치가 구분되는가?

- 작성자 근거 — 표준 비교와 출처 진단 분리
- 남은 확인 — 비교 불가 경로에서 Unsupported 전파 범위
- 소스 — [DescriptorComparison.hpp L15](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/DescriptorComparison.hpp#L15) · [DescriptorModel.cpp L470](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/DescriptorModel.cpp#L470) · [DescriptorModel.cpp L474](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/DescriptorModel.cpp#L474) · [DescriptorModel.cpp L478](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/DescriptorModel.cpp#L478)

### AR-P2-02 · SOURCE

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L66) · DCR 655

비연속 명시 ID와 자동 ID 충돌 시 Union 분기에 동일한 배정 규칙을 적용하는가?

- 작성자 근거 — assign_union_branch_ids 호출 확인
- 남은 확인 — 비연속 명시 ID와 자동 배정 충돌 사례
- 소스 — [UnionType.hpp L109](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/core/xtypes/UnionType.hpp#L109)

### AR-P2-03 · DECISION

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L67) · DCR 657

조건부 Union 상속이 사용자 결정에 맞고 확장 경계가 구분되는가?

- 작성자 근거 — 조건부 union 상속 유지 결정 보존
- 남은 확인 — 표준 공개 범위와 확장 경계 독립 검토
- 소스 — [TypeArena.hpp L666](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/TypeArena.hpp#L666)

### AR-P2-04 · PARTIAL

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L68) · DCR 628,637

검증된 동일 객체의 snapshot 재사용 범위가 명확하며 다른 버전의 증거를 재사용하지 않는가?

- 작성자 근거 — 검증 snapshot 재사용
- 남은 확인 — 동일 객체 중복 해석 횟수 계측
- 소스 — [OrdinaryTypeInformation.cpp L1046](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/OrdinaryTypeInformation.cpp#L1046) · [TypeLookupService.cpp L371](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/discovery/TypeLookupService.cpp#L371)

### AR-P2-05 · PARTIAL

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L69) · DCR 665,693

헤더에서 분리한 구현이 소비자 링크 의존성과 ABI에 미치는 영향을 명시했는가?

- 작성자 근거 — 구현 일부 분리. 대형 비템플릿 본문 잔존 · 미결 원장 1건 대조
- 남은 확인 — ABI와 독립 소비자 확인 후 추가 이동 판정
- 소스 — [NativeData.hpp L75](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/NativeData.hpp#L75) · [TypeGraphDraft.hpp L964](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/TypeGraphDraft.hpp#L964) · [TypeDiscoveryXcdr2.cpp L153](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/TypeDiscoveryXcdr2.cpp#L153)

### AR-P2-06 · DECISION

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L70) · DCR 665,668,669

호환 헤더 유지 근거가 독립 소비자와 공개 include 경로에 연결되는가?

- 작성자 근거 — 호환 헤더와 독립 소비 경계 유지
- 남은 확인 — 단순 파일 길이 외 외부 사용 근거 확인
- 소스 — [FixedScalarKeyLayout.hpp L14](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/FixedScalarKeyLayout.hpp#L14) · [BindingMapping.hpp L7](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/BindingMapping.hpp#L7)

### AR-P2-07 · PARTIAL

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L71) · DCR 640,653,660,720

B18 현 상태 유지 결정과 H18-1 진단 범위만 대조한다. 이번 검토 준비에서 구현 변경은 제외한다.

- 작성자 근거 — 주석 선언·적용 및 문자 label 처리 · Annex A에 없는 bitset 선언의 위치와 Unsupported 상태 보존
- 남은 확인 — H18-1 기존 재개 조건 유지
- 소스 — [XmlTypeSource.cpp L296](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/frontend/xml/XmlTypeSource.cpp#L296) · [XmlTypeSource.cpp L614](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/frontend/xml/XmlTypeSource.cpp#L614) · [XmlTypeSource.cpp L617](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/frontend/xml/XmlTypeSource.cpp#L617)

### AR-P2-08 · PARTIAL

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L72) · DCR 646,651,687,688,692

작은 배열과 큰 배열의 후보 저장소 선택 및 할당 실패 시 기존 표본 보존을 확인했는가?

- 작성자 근거 — 작은 배열은 local. 큰 배열은 vector 유지 · 미결 원장 6건 대조
- 남은 확인 — 크기별 stack·heap·실패 원자성 측정
- 소스 — [PrimitiveArrayXcdr2.hpp L97](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/PrimitiveArrayXcdr2.hpp#L97) · [StructureTypeSupportConversion.hpp L49](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/StructureTypeSupportConversion.hpp#L49) · [StaticTypeSupport.hpp L479](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/StaticTypeSupport.hpp#L479)

### AR-P2-09 · SOURCE

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L73) · DCR 602,693

enum 정렬 인덱스가 도메인 경계와 예산 소진을 처리하고 잘못된 값을 거부하는가?

- 작성자 근거 — enum 정렬 인덱스와 이진 탐색 비용 사용 · 미결 원장 1건 대조
- 남은 확인 — 도메인 경계와 예산 소진 대조
- 소스 — [TypedBlock.cpp L19](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/TypedBlock.cpp#L19) · [TypedBlock.cpp L29](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/TypedBlock.cpp#L29)

### AR-P2-10 · PARTIAL

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L74) · DCR 644,645,663,691,700,702,706,707,708,711,714,715,716,721,722,724,727,729

부동소수 키와 진단 출력에서 음의 영·비유한 값 정책을 분리하고 JSON·XML의 표현 범위를 명시했는가?

- 작성자 근거 — IEEE float·double 및 key field 조건 · 미결 원장 2건 대조
- 남은 확인 — NaN·음의 0·무한대 출력 및 key 정책 확인. JSON 숫자 문법, XML 단순 값, 복합 문서 범위 · 문자열 escape 및 구조체 staged write 실패 보존 확인 · 중첩 실패 보존, 배열 길이, CDATA 및 문자 참조 · 다차원 배열과 구조체 시퀀스 실패 보존 · XML 닫힘·중복 map key·union 분기 변경 실패 보존 · binary128 경계 및 XML namespace·선택 분기·배열
- 소스 — [StaticScalarCodec.hpp L45](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/StaticScalarCodec.hpp#L45) · [StaticFinalStructCodec.hpp L222](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/StaticFinalStructCodec.hpp#L222) · [NativeDataText.cpp L1312](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeDataText.cpp#L1312) · [NativeDataText.cpp L1327](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeDataText.cpp#L1327) · [NativeDataText.cpp L89](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeDataText.cpp#L89) · [NativeDataText.cpp L219](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeDataText.cpp#L219) · [NativeDataText.cpp L451](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeDataText.cpp#L451) · [NativeDataText.cpp L504](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeDataText.cpp#L504) · [NativeDataText.cpp L548](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeDataText.cpp#L548) · [NativeDataText.cpp L584](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeDataText.cpp#L584) · [NativeDataText.cpp L716](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeDataText.cpp#L716) · [NativeDataText.cpp L834](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeDataText.cpp#L834) · [NativeDataText.cpp L920](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeDataText.cpp#L920) · [NativeDataText.cpp L941](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeDataText.cpp#L941) · [NativeDataText.cpp L1008](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeDataText.cpp#L1008) · [NativeDataText.cpp L1106](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeDataText.cpp#L1106) · [NativeDataText.cpp L1140](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeDataText.cpp#L1140) · [NativeDataText.cpp L280](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeDataText.cpp#L280) · [NativeDataText.cpp L320](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeDataText.cpp#L320)

### AR-P2-11 · PARTIAL

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L75) · DCR 652,665,688

주석 검색의 정렬 조건과 비정렬 fallback이 일치하고 schema 조립이 반복 삽입을 피하는가?

- 작성자 근거 — annotation 검색과 구현 분리 · 미결 원장 6건 대조
- 남은 확인 — 비정렬 입력 fallback 및 schema 반복 비용 측정
- 소스 — [TypeDiscoveryXcdr2.cpp L153](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/adapters/dds_cdr/TypeDiscoveryXcdr2.cpp#L153) · [NativeSchema.cpp L134](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeSchema.cpp#L134)

### AR-P2-12 · DECISION

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L76) · DCR 598,609

native Boolean의 1비트 표현과 wire holder가 분리되며 B06 미지원 결정을 유지하는가?

- 작성자 근거 — native Boolean 1비트와 wire holder 구분
- 남은 확인 — 사용자 B06 유지. 비표준 치환 금지
- 소스 — [BitsetLayout.hpp L32](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/BitsetLayout.hpp#L32) · [NativeSchema.cpp L143](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/NativeSchema.cpp#L143)

### AR-P3-02 · SOURCE

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L82) · DCR 668,669,671,686,688,694

README와 계약 대응표에서 HOST·RELATED·OPEN 및 별도 경계를 구분하고 후보를 승인으로 집계하지 않는가?

- 작성자 근거 — 계약 추적 갱신 및 누락 헤더 교정 · 미결 원장 7건 대조
- 남은 확인 — OPEN 및 후보 의미의 독립 대조
- 소스 — [README.md L4](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/README.md#L4)

### AR-P3-03 · PARTIAL

[원 지적](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/design/r2_3/AR_008_GEMINI_FINAL_168.ko.md#L83) · DCR 666,686,688,694

이름·주석·경로·wire 문자열의 바이트 한도 및 종단 문자 계산을 개별 도메인에 맞게 적용하는가?

- 작성자 근거 — 이름 길이 한도 공통화 · 미결 원장 7건 대조
- 남은 확인 — 서로 다른 도메인의 한도 및 경계값 검토
- 소스 — [NameValidation.hpp L77](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/include/dds/xtypes/detail/NameValidation.hpp#L77) · [DescriptorModel.cpp L26](https://github.com/ryudegel/dds-xtypes/blob/2e407abcd0fec6b1e47675dbb292b823d0a6ec35/src/DescriptorModel.cpp#L26)
