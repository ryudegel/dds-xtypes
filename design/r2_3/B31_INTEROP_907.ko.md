# B31 상호운용 검증 종료 기록 · DCR-907

2026-12-31 사용자 결정으로 B31을 **완료(IMPLEMENTED)** 처리했다. 정식 시험에서 실패한 4건은 초기 통신 동기화와 상대 벤더의 프레임 패딩 문제로 확인됐다. 시험한 범위에서 SMART XTypes 본문 직렬화·역직렬화 결함은 확인되지 않았다. **두 실행은 각각 8건 통과, 4건 실패이며 Actions의 실패 판정도 유지한다.** 외부 연동 제약은 남아 있다.

## 시험 범위 및 결과

| 실행 | 시험 커밋 | 정식 12건 | 별도 진단 |
|---|---|---|---|
| [#85](https://github.com/ryudegel/dds-xtypes/actions/runs/52857303102) | [2973005a](https://github.com/ryudegel/dds-xtypes/commit/2973005a46d389a6dfb7b26b369f4452d8f5d131) | 8 통과, 4 실패 | 미실행 |
| [#86](https://github.com/ryudegel/dds-xtypes/actions/runs/52860491931/job/163640540889) | [fcf4a74e](https://github.com/ryudegel/dds-xtypes/commit/fcf4a74e83bcd0088c95b3c7ba64a07dd95cabb4) | 8 통과, 4 실패 | 대조 36건 중 20 통과, 16 실패 |

두 실행의 `live-results/directions.csv`가 바이트 단위로 일치했다. 아래 도메인 번호는 XCDR1, XCDR2 순서다. [전체 결과 CSV](B31_EVIDENCE_907.csv)에서 실행 번호와 도메인으로 각 행을 찾을 수 있다.

| 송신 → 수신 | XCDR1 | XCDR2 | 관측 결과 |
|---|---|---|---|
| SMART → Fast DDS | 81 통과 | 83 통과 | 수신값 일치 |
| Fast DDS → SMART | 82 통과 | 84 통과 | 수신값 일치 |
| SMART → Cyclone DDS | 85 실패 | 87 실패 | 송신 성공, 수신 표본 10초 시간 초과 |
| Cyclone DDS → SMART | 86 통과 | 88 통과 | 수신값 일치 |
| SMART → OpenDDS | 89 통과 | 91 통과 | 수신값 일치 |
| OpenDDS → SMART | 90 실패 | 92 실패 | 수신 캡슐화 검사에서 거부 |

[Reading.idl](../../interop/live/Reading.idl)의 키 없는 FINAL 구조체 한 종류를 RELIABLE·VOLATILE로 시험했다. SMART 측은 Fast DDS로 발견과 전송을 수행하고 SMART Modern C++ 생성 코드와 Core로 사용자 데이터를 처리한다. 두 실행의 IDL, Core, 벤더 소스 버전, OpenDDS 이미지는 동일하다. 러너의 Vendor ABI 캐시 키는 달라 원인 분리는 #86 실행 내부의 대조군으로 했다.

## 1. SMART → Cyclone DDS 두 건 · 원격 Writer 등록 전 첫 표본 유실

**현상** — 송신자의 매칭 확인과 `wait_for_acknowledgments`가 성공해도 수신자의 `dds_takecdr`는 표본을 반환하지 않았다.

| #86 송신 조건 | SMART 코덱 | Fast DDS-Gen 기본 코덱 |
|---|---|---|
| 송신자 매칭 직후, 버전별 두 번 | 0/4 통과 | 0/4 통과 |
| 수신자도 매칭을 확인한 뒤 | 2/2 통과 | 2/2 통과 |
| 수신자 매칭 확인 후 1.2초 추가 대기 | 2/2 통과 | 2/2 통과 |

**직접 원인** — 도메인 101·102·107·108·119·120·125·126의 수신 추적에서 DATA #1이 Cyclone의 원격 Writer 연결 등록보다 80.271~80.748ms 먼저 도착했다. Cyclone은 Writer를 찾지 못해 이 DATA를 폐기했다. 약 3초 뒤 첫 유효 HEARTBEAT의 범위는 1..1이었고 ACKNACK의 기준 번호는 2였다. 표본 1에 대한 재전송 요청과 애플리케이션 전달은 없었다. 예를 들어 도메인 101에서는 DATA 수신 후 80.505ms에 연결이 등록됐고 3,000.361ms에 유효 HEARTBEAT를 수신했다.

**해석** — [Cyclone의 미등록 Writer 처리](https://github.com/eclipse-cyclonedds/cyclonedds/blob/e54e991f75a3e67f8e628da3171122e36ea5b872/src/core/ddsi/src/ddsi_receive.c#L2339-L2346), [VOLATILE 매칭](https://github.com/eclipse-cyclonedds/cyclonedds/blob/e54e991f75a3e67f8e628da3171122e36ea5b872/src/core/ddsi/src/ddsi_endpoint_match.c#L1084-L1111), [첫 HEARTBEAT 처리](https://github.com/eclipse-cyclonedds/cyclonedds/blob/e54e991f75a3e67f8e628da3171122e36ea5b872/src/core/ddsi/src/ddsi_receive.c#L1313-L1329)와 [Fast DDS의 ACK 처리](https://github.com/eProsima/Fast-DDS/blob/22e61ddbf1877e213e5f5facb4fb0a9580b7ba91/src/cpp/rtps/writer/StatefulWriter.cpp#L1943-L1955)가 관측 순서를 설명한다. 동일 전송에서 기본 코덱도 재현했고 매칭 확인 후에는 두 코덱 모두 성공했다. Fast DDS 단독 결함으로 단정할 근거는 없다.

**향후 적용** — 최초 표본 보장이 필요한 통신에서는 양측 준비 완료를 확인하는 절차를 검토한다. 1.2초 대기는 진단 전용이며 정식 시험, QoS, 제품 동작에 반영하지 않았다.

## 2. OpenDDS → SMART 두 건 · 선언한 패딩 바이트 누락

**현상** — 수신 측은 `reader codec or representation`으로 실패했다. 송신 측 종료값 143은 [시험 드라이버](../../interop/live/matrix.py)가 실패 후 남은 프로세스를 종료한 결과다.

**직접 원인** — OpenDDS 3.34.0이 원본 문자열 `DDS-XTypes`에 대해 헤더 4바이트와 본문 23바이트만 보냈다. 헤더는 XCDR1에서 `00 01 00 01`, XCDR2에서 `00 07 00 01`로 패딩 1바이트를 선언했다. #86 도메인 109·127에서 수신한 27바이트는 식별자 검사에 통과했으나 [Core의 RTPS 정렬 검사](https://github.com/ryudegel/dds-cdr/blob/508825bf92277186a66655f4fc8790d3aca422ed/src/Encapsulation.cpp#L27-L36)에서 거부됐다.

| 문자열 길이 | 수신 길이 | 선언 패딩 | 실제 패딩 | SMART 통과 | Fast DDS 기본 코덱 통과 |
|---|---:|---:|---:|---:|---:|
| 8자 | 25 B | 3 B | 0 B | 0/2 | 2/2 |
| 9자 | 26 B | 2 B | 0 B | 0/2 | 2/2 |
| 10자 | 27 B | 1 B | 0 B | 0/2 | 2/2 |
| 11자 | 28 B | 0 B | 0 B | 2/2 | 2/2 |

도메인 109~116·127~134의 OpenDDS 송신 16건 모두 RTPS DATA의 실제 페이로드와 Fast DDS 수신 콜백 바이트가 일치했다. SMART 수신 8건은 별도 객체로 본문 전체를 복원하고 다시 직렬화했을 때 원본과 일치했다. 이 보조 검사는 정식 수신 판정에 사용하지 않았다.

[구버전 OpenDDS](https://github.com/OpenDDS/OpenDDS/blob/1a9f3ccca65c8933f2698a7cd45a1cef54c64780/dds/DCPS/EncapsulationHeader.cpp#L62-L78)는 옵션만 설정했다. [상위 프로젝트 수정 #5306](https://github.com/OpenDDS/OpenDDS/pull/5306)에서 [실제 패딩 기록](https://github.com/OpenDDS/OpenDDS/blob/431634e385fd2478bdcf1590298a606948d96c73/dds/DCPS/EncapsulationHeader.cpp#L82-L101)을 추가했다. [Fast-CDR](https://github.com/eProsima/Fast-CDR/blob/f55d548e04739c9e0cf332d72de1d440b14af797/src/cpp/Cdr.cpp#L273-L290)은 전체 길이가 4바이트 정렬됐을 때만 선언된 패딩을 제외한다. [DDS-XTypes 1.3](https://www.omg.org/spec/DDS-XTypes/1.3/PDF) §7.6.3.1.2의 옵션 규칙을 참조한다.

**향후 적용** — 수정이 포함된 OpenDDS와 동일 표본을 재검증할 수 있다. 해당 버전은 이번에 실행하지 않았다. SMART Core의 검사를 완화하거나 구버전 호환 동작을 추가하지 않았다.

## 3. 별도 관찰 및 완료 범위

- SMART와 Fast DDS를 모두 제외한 OpenDDS → Cyclone DDS 대조 2건(117·135)은 Cyclone이 발견 중 `TYPE_INFORMATION`을 거부해 매칭 시간이 초과됐다. 어느 구현이 원인인지는 미확정이다. 사용자 데이터 패딩 시험이나 정식 실패 4건에 포함하지 않았다.
- OpenDDS의 SEDP `expected mutable` 로그는 정식 시험의 성공·실패 방향 양쪽에서 관측됐다. 내장 엔드포인트의 발견 정보 처리 메시지이며 원본 사용자 데이터 오류의 증거로 사용하지 않았다. Cyclone DDS → SMART 역방향 대조 2건(118·136)은 통과했다.
- 이번 결정은 B31의 개발 상태에 적용한다. 전체 OMG 적합성, 원격 SMART TypeObject 광고, 타입 진화, 다중 호스트 호환성, 독립 검토 및 출시 승인까지 의미하지 않는다. [기존 Shapes REVIEW 2건](VERIFICATION_904.ko.md)은 유지한다. RTI는 사용자 결정으로 미실행했다. B32·B33은 HOLD, 제품 출시는 NO-GO다.

## 기록 대조 방법

[시험 정의와 의존성 고정값](https://github.com/ryudegel/dds-xtypes/blob/fcf4a74e83bcd0088c95b3c7ba64a07dd95cabb4/.github/workflows/xtypes-live-job.yml), [진단 조건](../../interop/live/diagnose.py), [실행 안내](../../interop/live/README.ko.md)를 함께 참조한다. DCR-907이 DCR-905·906의 실행 대기 기록에 대한 최종 결과다.

[결과 CSV](B31_EVIDENCE_907.csv)의 `official` 24행은 #85·#86 각 12건이고 나머지 36행은 #86 진단이다. `result`와 양측 종료값은 원래 판정을 보존한다. 빈칸은 해당 관찰이 없거나 적용되지 않는 경우다.

- 시간은 `contrasts/cyclone-<domain>.trace`에서 같은 Writer를 추적했다. `data_minus_proxy_us`는 DATA 도착 시각에서 원격 Writer 연결 등록 시각을 뺀 마이크로초 값이며 음수는 조기 도착이다. `heartbeat_minus_data_us`는 실패한 표본 도착부터 첫 유효 HEARTBEAT까지의 시간이다.
- 패딩은 OpenDDS가 Fast DDS 기반 수신자에게 보낸 16건에 대해 `contrasts/loopback.csv`와 `<topic>_reader.log`를 대조했다. `rx_equals_wire`는 수신 바이트 일치, `header_ok`는 SMART 헤더 검사, `body_roundtrip`은 독립적인 본문 재직렬화 일치를 뜻한다. 1은 성공, 0은 실패다.
