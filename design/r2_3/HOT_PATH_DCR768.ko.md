# DCR-768 샘플 처리 경로와 실패 시 동작

적용 기준은 9dd9a15f와 Core 9bf67f57이다. Gemini 지침의 과거 대상 버전과 현행 코드를 구분했다. [직전 비교](https://github.com/ryudegel/dds-xtypes/actions/runs/52245026448)는 직접 비교 4/28건 우세, 참고 4건이다.

## 원본 보존과 표준

[OMG DDS-XTypes 1.3](https://www.omg.org/spec/DDS-XTypes/1.3/PDF) §7.2.2.7의 DISCARD, USE_DEFAULT, TRIM은 타입 간 객체 구성 실패 처리다. 내부 디코더가 모든 오류에서 기존 목적지의 이전 값을 복원해야 한다는 일반 조항은 확인하지 못했다. 손상된 입력을 유효한 샘플로 발행하지 않는다. [DDS 1.4](https://www.omg.org/spec/DDS/1.4/PDF) §2.2.2.5.3.20의 대여 중 불변성은 별도로 유지한다.

- [Fast-CDR 정수 읽기](https://github.com/eProsima/Fast-CDR/blob/f55d548e04739c9e0cf332d72de1d440b14af797/src/cpp/Cdr.cpp#L1416-L1449)는 필드에 직접 기록한다. [Fast DDS](https://github.com/eProsima/Fast-DDS/blob/22e61ddbf1877e213e5f5facb4fb0a9580b7ba91/src/cpp/fastdds/xtypes/dynamic_types/DynamicPubSubType.cpp#L100-L122)는 예외에서 false를 반환하고 [구조체 멤버](https://github.com/eProsima/Fast-DDS/blob/22e61ddbf1877e213e5f5facb4fb0a9580b7ba91/src/cpp/fastdds/xtypes/dynamic_types/DynamicDataImpl.cpp#L6384-L6429)를 개별적으로 읽는다.
- [Cyclone 스트림](https://github.com/eclipse-cyclonedds/cyclonedds/blob/e54e991f75a3e67f8e628da3171122e36ea5b872/src/core/cdr/src/dds_cdrstream.c#L3057-L3067)은 주소에 직접 쓴다. [정규화](https://github.com/eclipse-cyclonedds/cyclonedds/blob/e54e991f75a3e67f8e628da3171122e36ea5b872/src/core/cdr/src/dds_cdrstream.c#L4907)는 별도 경로다. 우리 비교도 정상 입력에 대한 stream_read 시간만 잰다. 이 관찰은 각 벤더의 모든 API에 대한 실패 보증이 아니다.
- 기존 SUP_COMMON, DYN, STAT, DAT의 실패 동작을 암묵적으로 완화하지 않는다. 명시적 in-place API는 손상 시 부분 갱신 범위, 재사용과 수명, written/consumed 및 오류 계약 합의 후 별도 검토한다. 작은 고정형은 전체 복제 없이 원자적 반영이 가능하다.

## Gemini 제안 검토

| 항목 | 결정과 근거 |
|---|---|
| 샘플 경로의 중복 순회 | WirePlan::compile에서 native FINAL의 모든 슬롯이 선언 순서 필수 기본형인지 확인하고 Core로 크기를 계산한다. DynamicEncoder::measure_bound에서 기존 논리 비용을 한 번에 차감한다. 표본별 실제 읽기는 GraphWriter가 담당한다. |
| Dynamic 수신 | 최대 8필드는 DynamicDecoder::decode_sample에서 Core로 읽고 NativeData::commit_decoded_scalars에서 타입과 저장 가능 여부를 확인한 뒤 한 번에 반영한다. 고정 크기의 스택 후보로 힙 임시 저장소를 없앴다. 더 큰 구조, 선택·비전송·중첩 멤버, 가변형 및 다른 확장성은 기존 경로다. |
| Static | 작은 후보는 이미 스택을 사용한다. 기존 encode_atomic과 별도로 평면 고정 스칼라 bare 송신에 호출자별 ReusableEncoder를 제공한다. 동일 벡터로 성공 2회 후 양쪽 용량을 재사용한다. 공통 byte_ranges_overlap으로 통일했다. 기존 벤더 비교는 동일 API로 유지한다. |
| 표준·수명·예산 | 네트워크 입력 경계, Boolean, 문자 도메인, loan, 세대, 콜백 및 깊이 보호를 유지한다. 전체 단계 과금 삭제와 weak_ptr 일괄 제거는 수명·자원 계약을 약화하므로 채택하지 않는다. |
| 저장·대량 처리 | TypedBlock은 이미 정렬 enum 인덱스와 일괄 과금을 사용한다. 일반 편집은 슬롯 변경 기록이 있다. 대형 배열·문자열의 직접 쓰기, 컨테이너 복사와 세대 재사용, Core 문자열·반대 엔디안·mutable 최적화는 해당 데이터별 측정 후 판단한다. 단일 WirePlan으로의 강제 통합은 기존 primitive/flat 호환 경로를 보존하기 위해 제외했다. |
| 제어 경로 | Builder, Draft, TypeObject 근거 재사용은 이번 측정 범위 밖이다. 별도 비용 측정 전 변경하지 않는다. 파서, 최초 수신·해시·닫힘, 타입 일치 및 등록, freeze, 대여 권한 검증은 그대로 둔다. |

## 측정과 한계

Linux GCC 14, 변경 대상 -O3, 같은 Core 및 나머지 로컬 오브젝트 재사용. 3필드 int32/int64/bool, XCDR2 LE bare 13 B. CPU 2 고정, 10회 순서 교대, 각 256개 샘플 배치 p50의 중앙값(ns/sample). 공유 CI의 평균 기반 결과와 직접 비교하지 않는다.

| 항목 | 기존 | 변경 |
|---|---:|---:|
| 동적 입력 | 85.81 | 88.61 |
| 동적 송신 | 300.98 | 158.73 |
| 동적 수신 | 404.07 | 111.79 |
| 동적 왕복 | 987.35 | 423.13 |

benchmarks/application_latency.cpp를 XTYPES_HOT_PATH_PROBE 정의로 빌드하면 별도 probe 행을 출력한다. 벤더 모드에서는 제외한다. 정적 송신 전체 43.03, 버퍼 준비·교환만 18.72, 준비 포함 Core 직접 쓰기 40.82, 재사용 경로 32.25였다. 수신 전체 51.07, 준비만 12.95, 준비 포함 Core 읽기 45.70이었다. 별도 루프 측정이므로 합산하거나 벤더와의 차이로 해석하지 않는다.

native_dynamic_codec_test, native_dynamic_codec_extended_test, native_final_aggregate_codec_test, native_text_codec_test, primitive_collection_decode_test, static_evolution_test 통과. XCDR1/2 × LE/BE 각각 1만 회 동일 표본 수신에서 owner 현재·최고 사용량 유지. 손상된 마지막 Boolean, 짧은 입력, 초과 입력, prefix 및 실패 보존 확인. 변경한 동적 codec, decode, NativeDataAccess와 Core에 ASan/UBSan을 적용한 집중 시험 통과. LSan은 ptrace 오류로 미확인. 전체 악성 입력 행렬과 64 B~10 MiB 크기별 비용 분해 및 편집 반복은 미검증이다.
