# AR-008 후속 설계 및 구현 순서 · DCR-578

2026-12-17. XTypes 93c86a387a9c8336e37573f717e5d744a5fbd16f, CDR main ca72e43a1d5086970b1f3336dcf70099e3afd8bd, 제품 pin f9363e7a68124da5746da2ca1a2cc6383116c353. 008 PARTIAL / 009b HOLD / 제품 NO-GO.

## 적용 범위

[통합 설계](final_review/INTEGRATED_DESIGN_REVIEW_AND_D1.ko.md), [모듈 및 실행](AR_008CD_MODULE_ENGINE_DESIGN.ko.md), [물리 배치](AR_008E_PHYSICAL_DESIGN.ko.md), [표준 검토](AR_008F_REVIEW.ko.md)를 보완한다. 1c9a46fb 원본은 추적 기준으로 보존한다. 구현 형태가 충돌하면 아래 DYN·SIZE·WIRE_SCHEMA·COMP_NATIVE 결정을 우선한다. 기존 기능 요건과 11개 관리 그룹, 검증 gate는 유지한다.

[42개 계약 대조표](AR_008_CDR_TRACE.tsv)는 F 원장의 계약별 대표 책임을 현행 include/src/frontend/adapters 아래 test·consumer 제외 169개 hpp/cpp에 대조한 정적 색인이다. 위치는 검색어가 처음 나타난 곳을 파일별 최대 세 파일까지 기록했다. include·호출도 포함하며 - 는 해당 검색어 미검출이다. 메서드 전수 동등성, ABI, 실행 적합성 증명이 아니다. 기존 이슈는 독립 검토 전 PENDING.

## 인터페이스 결정

* dds-cdr의 src 및 include/dds/cdr가 바이트, 정렬, 길이 코드, rollback, 구간 제한을 소유한다. adapters/dds_cdr/CMakeLists.txt:1–15의 단일 OBJECT 편입 유지. 로컬 경로는 SHA 검증 장치가 아니므로 향후 배포 검증에서 pin을 대조한다. 프레임은 DynamicTypeSupport.cpp:426–445의 write_encapsulation 경유다.
* CDR serialization/SerializationPlan.h의 Member는 평면 필드·기본형 collection 중심이다. 별도 SlotSerializationPlan을 graph 위에 중첩하지 않는다. 중첩·union·mutable·예산·stage 계약이 일치할 때만 공용 실행 후보로 재평가한다. Core에 NativeData, TypeObject 또는 XTypes 헤더를 추가하지 않는다.
* DYN.hpp:9–41의 별도 Instruction 배열과 PC VM 대신 SerializationIR의 불변 snapshot과 WirePlan::Entry 및 child 인덱스를 실행 표현으로 채택한다. 동일 타입을 다시 컴파일할 비용과 이중 분기표 유지 부담을 줄인다. alias 해소, branch 도달성, 재귀 한도, 비용 차감, skip/default와 오류 경로는 유지할 의무가 있다. WireSchemaNode 명칭을 채택하고 layout 주소와 원격 의미 노드를 구별한다. DynamicCodec.cpp:135–186의 native 근거 없는 schema 제한은 유지한다.
* DynamicCodec.cpp 내부의 값 기반 함수로 시작한다. mutable_member_form(fixed_scalar, force_sized)는 Compact 또는 Sized를 반환한다. mutable_header_size(calculator, version, id, width, form)는 Core의 parameter_header/compact_emheader/sized_member_header에 위임한다. writer도 같은 form으로 Core 함수를 고른다. discriminator는 id 0 고정 폭, union branch는 고정 폭이라도 Sized다. XCDR1 독립 원점과 sentinel은 유지한다.
* collection_form(version, kind, primitive, map_profile)은 delimited와 counted를 반환한다. XCDR2 비기본형만 구획화한다. array 및 구획화한 printed map만 count가 없다. primitive sequence의 count는 Core sequence에 포함한다. 실측과 최대 증명은 같은 정책을 참조한다. 실제 IO는 CollectionCodec 및 ValueCodec이 수행한다. 읽기 사전 검사에서 할당 전에 범위와 count를 검증한다. Core의 검증된 구간 재사용 API가 생기기 전 비기본형 probe 제거 금지.
* 위 함수는 동적 TU 내부, 무할당, 무상태이며 공개 ABI에 추가하지 않는다. static과 두 번째 실제 공유 지점이 생기면 DAT가 없는 내부 header로 추출하고 staged allowlist와 설치 구성을 함께 변경한다. static의 객체 접근과 dynamic의 loan/slot 접근은 별도로 유지한다. TypeObject DTO codec은 모델에 의존하지 않는다.
* SIZE의 실측은 실제 presence·활성 branch·길이를 읽고 최대 증명은 선언 bound와 도달 가능한 모든 branch를 사용한다. Unknown, Unbounded, Exact 및 산술 실패를 분리한다. key의 16바이트 분기 증명을 일반 샘플 상한과 혼용하지 않는다.
* DYN.hpp:66의 변환 결합은 ReceivePlan::bind/decode_exact가 소유해도 된다. DynamicTypeSupport.cpp:27–79처럼 writer 전체를 먼저 검증하고 reader stage에 한 번 발행한다. 임시 저장소와 누적 예산은 호출자가 제한한다. 동일 schema의 exact tail 거부를 보존한다. 진화는 writer 표현 근거와 방향성 호환 판정 후 허용한다. malformed writer를 reader 정책으로 복구하지 않는다. 직접 변환은 오류와 예산 동등성이 확인된 뒤 검토한다.

## 재배치한 구현 순서

기존 WP 번호는 책임 추적용이다. 아래 순서는 잔여 작업에 적용한다.

1. WP07 DYN/SIZE · P0-01, P1-02. mutable header와 collection 구성을 공유한다. Writer, 실측, 최대 증명의 header 선택을 대조한다.
2. WP01/06/07/11 · P0-01. TX/RX별 검증 profile, map, framing, representation, exact/prefix 정책을 통합한다. Primitive/FinalAggregate 경로는 동등한 graph 노드 최적화가 확보된 범위부터 전환한다. 지원 실패 시 다른 표현으로 재시도하지 않는다.
3. WP02/04/06/07 · P0-02/05. DAT 회수와 stage 원자성, external 접근, Bitset 표현 근거, reader TryConstruct 및 다단계 구조체·union·collection 변환을 순차 연결한다. DynamicCodec.cpp:80–125의 거부를 근거 없이 풀지 않는다.
4. WP05/06/10/11 · P0-03, P1-01/12. native projection과 ordinary 광고를 재사용하고 Minimal/Complete 및 혼합 SCC 검증, 단일 assignability, lookup 조립·lease와 등록 해제 후 수명을 연결한다.
5. WP03/08/09 · P0-04. IDL/XML 주석 site·기본값·표현 전달 및 PSM별 독립 사용을 확인한다. WP07/11의 static octet/boolean, key, conversion 범위를 동기화한다.
6. WP12/13. 잔여 32건과 42계약의 메서드별 결과, 미지원 사유와 설치 의존성을 대조한다. GEN과 외부 제품 통합은 기존 유보 유지. 구현 완료 뒤 WP14에서만 빌드·시험·상호운용·성능 및 독립 검토를 진행한다.

향후 회귀 조건은 양 endian과 XCDR1/2, PID 경계, optional 부재, mutable 고정/가변 및 union, printed/counted map, 빈 sequence, 잘린 입력, budget 부족을 포함한다. 성공 시 실제 길이와 실측이 같고 유한 최대 이하이며 실패 시 출력이 보존되어야 한다. 이번 검토에서 실행하지 않았다.
