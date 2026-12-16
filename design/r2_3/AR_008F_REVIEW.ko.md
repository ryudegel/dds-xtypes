# AR-008F 표준·계약·벤더 자체 검토 | DCR-544

2026-12-17 KST · 기준 955465701218fa6fe6b24c6a0576b101e66e81a1 · 설계 CONDITIONAL / 제품 NO-GO

## F01 계약 추적

[42행 근거표](AR_008F_CONTRACT_EVIDENCE.tsv)는 1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4 기준 계약과 [C 원장](AR_008C_CONTRACT_MAP.tsv)을 canonical 이름으로 연결한다. 03 번들의 개별 헤더 바이트에 Git blob 프레임을 붙여 계산한 SHA-1이 C 원장 42/42와 일치한다. 선언·경계 토큰 행은 헤더 안에서 1부터 계산했다. C의 경로는 후보이며 제품의 동일 메서드 존재 증거로 쓰지 않는다. 32개 이슈의 연계는 검토할 책임을 뜻한다. 특히 P2-05·11의 물리 분리와 P3-02의 README는 E 및 문서 후속으로 남긴다.

분류 단위는 계약의 대표 책임이다. A는 해당 기능을 제공할 때 지켜야 할 표준 동작, B는 선택한 언어·프런트엔드 범위, C는 구현 정책, D는 제품 확장이다. A도 동명 클래스나 모듈을 요구하지 않는다. E 삭제 근거는 확보하지 못했고 정확한 메서드 적합성은 전 행 미확정이다. '-'는 직접 비교 근거 미수집이다. 벤더 코드는 인접 기능의 비교점이며 해당 계약 전체 지원 표기가 아니다.

## F02 표준 적용 및 반례

기준은 [DDS-XTypes 1.3](https://www.omg.org/spec/DDS-XTypes/1.3/PDF)이다. 아래 경로는 기준 커밋 기준이다.

|쟁점|근거와 자체 판정|거부할 단축 경로 및 검증 조건|
|---|---|---|
|P0-01 profile과 실행|§7.6.3.1, §7.4.1–3. include/dds/xtypes/detail/SerializationIR.hpp:38,97은 key 범위를 유보하고 opcode 실패를 구분한다.|IR 존재만으로 수용하지 않는다. 허용 representation과 실제 header, writer schema 및 policy를 함께 검증하고 미지원 profile은 쓰기 전 거부한다.|
|P0-02 진화|§7.2.4, §7.4.3.5. adapters/dds_cdr/DynamicDecode.cpp:215–226은 stage에 collection을 채우고 count 불일치와 미지원 경로를 나눈다.|정확 일치 decode로 진화 지원을 대체할 수 없다. writer bound 8, reader bound 4, 길이 6에서 DISCARD·USE_DEFAULT·TRIM의 출력과 실패 시 외부 표본 보존을 별도 확인한다.|
|P0-03 식별자|§7.3.4.2–9, Annex B, §7.6.3.2–3. include/dds/xtypes/detail/TypeLookupStore.hpp:22–29는 TTL overflow를 검사한다. 이 검사는 identity 증명이 아니다.|native→객체→정규 바이트→ID→광고를 순차 검증한다. 수신은 ID와 dependency closure를 확인하고 상호 재귀 그룹 일부만 공개하지 않는다. Minimal에 없는 원래 이름을 추측하지 않는다.|
|P0-04 IDL|[IDL 4.2](https://www.omg.org/spec/IDL/4.2/PDF) §7.4.13.4.4는 int8/uint8, .5는 명시적 폭 이름, .6은 범위다. XTypes §7.3.1 적용 프로파일과 구분한다.|.4 하나로 모든 폭을 판정하지 않는다. -129/-128/127/128, 255/256과 int32/long 동치 및 annotation 대상·중복 검사를 분리한다.|
|P0-05 자원|§7.5.2.11.7과 Annex C는 loan/반환 API의 근거다. tombstone 관리 전략은 C다.|재사용 시 세대 검증 없이 주소만 재활용하지 않는다. 활성 loan·반환 후 stale handle·세대 소진·실패 rollback을 확인하고 live 수 고정 반복 시 메모리 상한을 측정한다.|
|P1-08 key|§7.6.8 단계 4–5, [RTPS 2.5](https://www.omg.org/spec/DDSI-RTPS/2.5/PDF) KeyHash. adapters/dds_cdr/CanonicalKeyProjection.hpp:41–50에서 layout identity 및 maximum_size 분기를 확인했다.|PLAIN_CDR2 big-endian 키의 최대 길이 ≤16이면 0으로 확장한다. 최대 21이고 실제 13이면 실제 직렬화 바이트의 MD5를 사용한다. 최대 크기 증명 실패를 작은 키로 간주하지 않는다.|
|PSM과 등록|[DDS 1.4](https://www.omg.org/spec/DDS/1.4/PDF) TypeSupport.register_type, [C++ PSM 1.0](https://www.omg.org/spec/DDS-PSM-Cxx/1.0/PDF) Reference/DELEGATE, XTypes Annex C. include/dds/core/xtypes/DynamicData.hpp:30은 budget을 넘겨 타입을 투영한다.|동일 arena 보존, reference 복사, 오류 코드와 예외, allocator와 ABI를 별도 판정한다. 공통 엔진 재사용은 양 PSM 간 직접 include 근거가 아니다.|

## F03 [1.4 Beta1](https://www.omg.org/spec/DDS-XTypes/1.4/Beta1/PDF) 차이

|1.3|Beta1|결정|
|---|---|---|
|§7.2.2 모델, .3 확장성, .4 호환성|§7.2.2 속성, .3 범주, .4 확장성, .5 호환성|MDL은 두 절을 함께 참조한다. 번호 변화만으로 규칙 변경을 추정하지 않는다.|
|§7.3.3 XSD, .4 TypeObject|§7.3.3 TypeObject|XSD와 객체 근거를 분리한다. XML 타입과 XML 표본도 구별한다.|
|§7.3.4.3–5 Complete·Minimal·직렬화|§7.3.3.3–6 중 .4에서 TRY_CONSTRUCT1/2, IS_OPTIONAL, IS_EXTERNAL 등 명시|필드별 비교 벡터를 별도 관리한다. 1.3에 해당 flag가 없었다는 의미로 해석하지 않는다.|
|§7.3.4.8–9 순환 참조|§7.3.3.9–10, .11 라이선스 정보 별도 절|1.3 ID·wire 기준을 고정하고 라이선스 확장은 도입하지 않는다.|

초안 비교는 위 쟁점 중심이다. 전체 redline 및 버전 간 바이트 호환성은 미확정이다.

## F04 벤더별 확인 범위

|코드|버전·경로·함수|확인한 동작과 적용 한계|
|---|---|---|
|RT|[Connext 7.3.0 Traditional C++ DDS_DynamicData](https://community.rti.com/static/documentation/connext-dds/7.3.0/doc/api/connext_dds/api_cpp/structDDS__DynamicData.html)|bind_complex_member / unbind_complex_member 반환 코드 쌍. 내부 저장 방식 미확인.|
|RM|[Connext 7.3.0 Modern C++ DynamicData](https://community.rti.com/static/documentation/connext-dds/7.3.0/doc/api/connext_dds/api_cpp2/classdds_1_1core_1_1xtypes_1_1DynamicData.html)|이름·인덱스 loan_value가 LoanedDynamicData를 반환한다. SMART 예외·수명 호환 증명은 별도다.|
|FT|[Fast DDS v3.2.1 DynamicDataImpl.cpp:939,1046](https://github.com/eProsima/Fast-DDS/blob/v3.2.1/src/cpp/fastdds/xtypes/dynamic_types/DynamicDataImpl.cpp#L939)|loan_value에서 ID와 대여 목록 검사, return_loaned_value 경로 존재. 컨테이너 선택은 이식하지 않는다.|
|FR|[Fast DDS v3.2.1 TypeObjectRegistry.cpp:58](https://github.com/eProsima/Fast-DDS/blob/v3.2.1/src/cpp/fastdds/xtypes/type_representation/TypeObjectRegistry.cpp#L58)|register_type_object가 이름과 Complete를 받는다. 일부 consistency 검사는 NDEBUG 조건이 있어 수신 신뢰 경계로 모방하지 않는다.|
|OD|[OpenDDS DDS-3.30 DynamicDataImpl.cpp:3106](https://github.com/OpenDDS/OpenDDS/blob/DDS-3.30/dds/DCPS/XTypes/DynamicDataImpl.cpp#L3106)|get_int32_value가 get_single_value<TK_INT32>로 위임한다. 스칼라 공통화 근거에 한정한다.|
|OA|[OpenDDS DDS-3.30 TypeAssignability.cpp:19](https://github.com/OpenDDS/OpenDDS/blob/DDS-3.30/dds/DCPS/XTypes/TypeAssignability.cpp#L19)|assignable에서 Minimal 쌍과 alias를 분기한다. 매칭과 실제 변환 성공을 구분한다.|
|OL|[OpenDDS DDS-3.30 TypeLookupService.cpp:57,129](https://github.com/OpenDDS/OpenDDS/blob/DDS-3.30/dds/DCPS/XTypes/TypeLookupService.cpp#L57)|get_type_objects와 add_type_objects_to_cache가 분리된다. TTL·SCC 원자성 증거는 아니다.|
|CY|[Cyclone DDS 0.10.5 C ddsi_typelib.c:392](https://github.com/eclipse-cyclonedds/cyclonedds/blob/0.10.5/src/core/ddsi/src/ddsi_typelib.c#L392)|ddsi_type_add_typeobj가 hash ID를 비교한 후 객체를 추가한다. C++ facade나 모든 SCC 지원을 추론하지 않는다.|

## F05 판정 및 인계

D01–D10은 조건부 유지한다. 1순위는 profile과 객체 바이트·식별자 증명, 2순위는 matching과 변환의 경계, 3순위는 PSM별 독립 수명·오류 검증이다. P0-04/05는 각각 parser와 저장소의 독립 차단 항목이다. 물리 분리는 E의 링크·설치 근거 확보 전 승인하지 않는다.

EXIT 재검토에서 확인할 질문은 세 가지다. 최대 크기 미증명과 무한 상한의 구분이 모든 경로에 유지되는가? 원격 증거를 실제 reader 변환 권한으로 오인하는 호출자가 있는가? 대여 중 삭제와 세대 소진 시 이전 핸들의 접근을 확실히 차단하는가?

R1–R5 유지. 42/42 매핑과 32/32 이슈 연결은 최종 승인 수가 아니다. 최종 0/168 · 0/32 · 0/25. 제품·계약 변경 없음. 독립 재검토와 사용자 승인 OPEN. RFA-008 PARTIAL, 009b HOLD, WP13/14 및 G1–G7 OPEN. configure/build/compile/link/install/test/CI/benchmark NOT RUN, 성능 NOT MEASURED.

## 부록 — 추가 09·10 번들 대조 (변경 전 기준)

10개 번들에서 경로·배정·길이 253개(3,577,902 bytes) 대조. AR_008_FILE_REVIEW.tsv baseline_blob_sha 168/168 일치. 09·10은 각각 11·39개 제품 파일이다. 다음은 개별 파일 행 번호다.

- EndpointMatch.hpp:46–79는 incompatible과 unsupported, missing evidence를 구별한다. TypeLookupDto.hpp:91–100의 ordinary root 제한을 전체 SCC 미지원으로 확대하지 않는다.
- TypeDiscoveryXcdr2.hpp:653–673 project_mixed_components는 ClosedSccPairEvidence 검증을 거친다. TypeObjectWire.cpp:608–617의 scc_extents와 verify_closure는 같은 지원 범위가 아니다. 일반 경로에는 SCC 그룹을 넣어 성공을 기대하지 않는다. 전용 경로에서 dependency 누락·member index 초과를 별도 검증한다.
- DynamicCodec.cpp:90–99는 직렬화 대상 external 또는 비-DISCARD branch/member를 거부한다. compile_schema:130–153의 구조체 경로는 native evidence가 없으면 InsufficientInformation, 비-Final이면 Unsupported다. 이 조건을 전체 native 경로에 적용하지 않는다.
- DynamicCodec.cpp:569–610 append_structure는 중첩 상속을 제한하고 inherited root의 키 종류를 Boolean/Int32로 제한한다. 최대 크기 기반 해시 분기와 projection 허용 범위를 독립 검증한다.
