## 2026-12-29 · DCR-782 · 캡슐화 식별자 검사 수정

[DCR-781 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52452315841)에서 생성 타입 및 PSM 시험 통과 후 Block 1 MiB XCDR2 헤더 검사 실패, 벤더 생략. set_byte_values 33.7722 µs는 미완료 실행 참고치다. Table 39와 Table 60의 PLAIN XCDR2 LE 식별자를 분리했다. 응용 성공 후 벤더 순차 실행 대기. B28 IN_PROGRESS, B18 유지, B32 HOLD, 제품 NO-GO.

DCR-781에서 후행 패딩 제외를 위해 Table 39를 선택하면서 RTPS 식별자 검사를 유지한 것이 원인이다. [고정 Core 소스](https://github.com/ryudegel/dds-cdr/blob/508825bf92277186a66655f4fc8790d3aca422ed/src/Encapsulation.cpp)에 따라 XTypes는 0x0011과 0인 옵션 두 바이트를, Fast DDS는 0x0007을 검사한다. XCDR1은 양쪽 0x0001이다. 길이 대조 및 각 구현의 역직렬화와 필드 검증을 유지한다. 각 경로의 4바이트 헤더 포함 성능 비교이며 서로 다른 문맥의 헤더를 교환하지 않는다. 제품과 Core 변경 없음.

## DCR-781 · 같은 페이로드 범위와 표준 입력 API

- [DCR-780 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52435776820)에서 1 MiB set_byte_values 평균은 9.213 ms였다. 벤더 실행은 Telemetry XCDR1 직렬화 행까지 기록했다. 기존 오류는 검증 단계가 구분되지 않았다. 마지막 Boolean 뒤 RTPS 패딩 3바이트가 있는 CoreTable60과 Fast DDS의 패딩 전 길이를 비교하던 조건을 수정한다. 양쪽 모두 4바이트 헤더와 본문까지만 측정하며 크기·표현 검사와 수신 값 검증을 유지한다. 실패 시 단계와 길이 차이를 구분한다.
- OMG DDS-XTypes 1.3 Annex C의 long은 set_int32_value, octet 배열은 set_byte_values를 호출한다. 고정 Byte 블록은 모든 8비트 값이 유효하다. 기존 저장소에 복사하기 전에 타입·크기·전체 작업 예산을 확인하고 성공한 경우에만 기존 바인딩이 revision을 갱신한다. Boolean, UInt8, 시퀀스 등 다른 경로는 유지한다. psm_dynamic_codec_test에 경계값·잘못된 길이·타입 불일치·실패 후 보존·재입력을 추가했다.
- Actions 요약과 access-comparison.csv는 한 표에서 XTypes, Fast DDS, Cyclone DDS를 나란히 표시한다. 시간비는 XTypes 시간 ÷ 해당 벤더 시간이다. 필드 입력은 표현 버전과 독립이다. 1 MiB XCDR2는 Fast DDS와 동일한 DynamicData 호출을 비교한다. Cyclone은 같은 표에 별도의 본문 참고 행으로 표시한다. XTypes의 기존 바인딩과 Cyclone idlc 기술자 및 CDR 스트림에서 헤더 없는 동일 본문을 처리하고 모든 바이트를 검사한다. Cyclone 직접 입력을 DynamicData로 간주하지 않는다.

## 2026-12-29 · DCR-780 · IDL 응용 시험

[측정 경로와 제약](../../benchmarks/README.ko.md). 공통 IDL 파일 읽기부터 타입 생성, DynamicData 필드 입력, 직렬화, 역직렬화를 분리한다. 생성 타입 필드 접근은 별도 표로 제공한다. Actions `bindings-then-vendors`에서 응용 검증 성공 후에만 동일 SHA 벤더 비교를 진행한다. 사용자가 결과 확인 예정이며 아직 성능 판정을 내리지 않았다. Core 508825bf, B28 IN_PROGRESS, B18 유지, AR-008 PARTIAL, B32 HOLD, 제품 NO-GO. 아래 기록은 이전 시점이다.

기존 내부 경로만으로는 생성 타입과 DynamicData의 응용 호출 비용을 구분할 수 없다. 시험 전용 정적 코덱을 추가하지 않고 실제 생성기와 Traditional 바인딩을 사용한다. 파일 파싱과 타입 생성은 반복 송수신 비용에서 분리한다. 제품 동작과 Core pin은 유지한다.

# DCR-779 · 공통 IDL 기반 복합형 비교

기존 코드는 XTypes와 Fast DDS 및 Cyclone의 구조 선언을 따로 작성해 멤버 ID와 상한, 키가 달라도 감지하기 어려웠다. [단일 IDL](../../benchmarks/vendors/Telemetry.idl)과 [검증 범위](../../benchmarks/README.ko.md)에 따라 같은 선언을 사용한다. 기존 성능 표본은 유지하고 복합형만 별도 집계한다. 제품 및 Core 소스 변경 없음.

# DCR-778 · 혼합 기본형의 네이티브 바이트 순서 송수신

[직전 소스 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52406333117)에서 Windows와 Linux ON 코덱 3종 및 벤더 측정 성공. 확장 Fast DDS 40/40, Cyclone 런타임 본문 송신 4/10, 수신 8/10 우세. 혼합 3필드 XCDR2는 우리 송신 75.475 ns, 수신 93.793 ns, Cyclone 27.823 ns와 29.929 ns였다. Cyclone은 m_ops와 C 레이아웃을 사용한다. 기존 동적 경로는 Core로 크기를 구한 뒤에도 커서를 만들고 매 필드의 자식 계획을 다시 조회했다. 수신은 ValueInput 후보를 다시 FixedScalarValue로 변환했다. 측정치는 각 단계 전체 시간이다.

- DDS-XTypes 1.3 §7.4의 PLAIN_CDR 및 PLAIN_CDR2에서 optional이 없고 슬롯이 빠짐없이 순서대로 있는 FINAL 루트에 한정한다. WirePlan의 기존 CdrSizeCalculator 결과에서 필드 폭을 뺀 위치를 멤버에 남긴다. 32개 이하, 최대 폭 8바이트라 XCDR1에서도 시작 위치는 최대 248이다. 8개까지는 소형 후보를 쓰며 9~128개 동질 Int32에는 DCR-776 Core 일괄 연산을 유지한다.
- 네이티브 순서의 bare 송신은 0으로 초기화한 새 벡터에 Core write_native_at으로 기록한다. 마지막 예산 차감 후에만 출력과 교환한다. 캡슐화 송신은 기존 Core 원점 및 종료 처리를 유지한다. 수신은 길이와 예산 확인 후 read_native_at으로 후보를 채운다. Boolean은 0/1만 받고 정수는 정확한 폭에서 손실 없이 확장한다. 유효한 layout, 가용 상태, revision과 스칼라 예산 확인 후 한 번만 반영한다. Char16, binary128, enum, bitmask 및 반대 엔디언에 이 단축 경로를 적용하지 않는다.
- 소형은 기존 논리 예산을 보존한다. 새로 허용한 9~32개 혼합형은 전체 StagedWrite 대신 후보와 필드 예산을 차감한다. 실제 할당량과 논리 예산은 다르다. 네트워크 전송과 canonical·키·타입 판정은 변경하지 않았다.
- [Core 후보](https://github.com/ryudegel/dds-cdr/commit/508825bf92277186a66655f4fc8790d3aca422ed)는 기존 read_native_at과 대칭인 범위 검사 쓰기를 제공한다. 기존 NativeLayout은 컴파일 시점에 폭 목록이 필요했다. main은 유지하고 CI 세 곳을 동일 SHA로 고정했다. 원복 시 새 함수 호출부와 세 pin을 함께 15102fd8 기준으로 복구한다.
- 선택 실행에서 Linux 및 Windows의 Core cdr_value 후 코덱 3종을 실행한다. native_dynamic_codec_test는 9/32/33 혼합형과 독립적으로 쓴 Core 커서 바이트를 비교하며 양 엔디언과 XCDR 버전, 잘못된 마지막 Boolean, revision 및 진도 보존, 3필드 예산 경계를 검사한다. 성공 후 벤더 측정을 진행한다. 전체 회귀와 정식 성능 판정은 별도다.

# DCR-776 · DynamicData Int32 연속 필드와 입력

[기준 벤더 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52401257382)의 matrix-1~5.csv에서 XCDR2 bare 수신 평균의 중앙값은 8→9필드에서 247.938→982.950 ns, Cyclone은 96.094→104.592 ns다. vendor-1~5.csv의 혼합 3필드 수신은 151.693 대 38.095 ns다. 단계별 총시간이며 개별 함수의 독립 측정값은 아니다.

- benchmarks/vendors/cyclone.c는 런타임 descriptor의 m_ops로 C 메모리를 새 ostream에 쓰고 검증된 자체 본문을 istream에서 바로 읽는다. 우리 구현은 selector와 선언을 검사하고 revision에 묶인 슬롯을 순회한다. 기존 TX는 크기를 미리 알아도 멤버마다 자식 계획과 Core를 호출했다. RX는 8개까지 ValueInput 및 FixedScalarValue 후보를 거치고 9개부터 전체 StagedWrite를 준비했다. Cyclone의 직접 필드 저장과 왕복은 참고치이며 Fast DDS와는 프레임 포함 조건으로 비교한다.
- XTypes 1.3 §7.4의 PLAIN_CDR 및 PLAIN_CDR2에서 필수 Int32만 있는 조밀한 FINAL 루트는 첫 정렬 후 멤버 간 패딩이나 길이 표지가 없다. WirePlan 컴파일 시 기존 슬롯·타입·크기 증명에 동질성 검사를 합친다. 1~128개는 최대 512 B의 지역 배열과 Core primitive_array 한 번으로 처리한다. 기존 캡슐화 원점과 endian 처리를 공유한다. 혼합형, optional, 불연속 슬롯, 129개 이상은 기존 경로다. Core 15102fd8 고정.
- 수신은 전체 길이와 Core 소비 위치, 대상 상태와 동일 layout, revision 상한, 예산 확인 후에만 int32_t를 손실 없이 확장해 반영한다. 기존 소형 후보의 논리 예산과 필드별 1 step, 1 item, 4 B를 합산한다. 9개 이상은 범용 stage 생성 비용이 사라지며 실제 stage 메모리도 예약하지 않는다. 실패 시 원본과 prefix 진도를 유지한다. 입력은 §7.5.2.11.1의 타입·멤버 검사와 축소 범위를 유지하며 prepare가 성공 시에만 출력을 바꾸므로 존재하는 기본형 저장소를 재사용한다.
- native_dynamic_codec_test에서 8/9 및 128/129, 양 endian과 XCDR1/2, 역순 ID, 잘림·예산·잘못된 축소 및 기존 bound read의 유효성/무효화를 확인한다. 성능은 새 실행에서 별도 판정한다.

# DCR-774 · 배열 송신과 동적 고정 필드 처리

[직전 전체 CI](https://github.com/ryudegel/dds-xtypes/actions/runs/52303192163)는 Linux ON/OFF 각각 161/161 통과, Windows 양쪽은 PrimitiveArrayXcdr2.hpp에서 C4127 경고로 컴파일 실패했다. [직전 벤더 CI](https://github.com/ryudegel/dds-xtypes/actions/runs/52303196304)에서 배열 수신은 15/16 우세였으나 송신은 8/16, 확장 DynamicData 필드 입력은 Fast DDS 대비 2/10 우세였다.

- PrimitiveArrayCodec::direct_copy는 1바이트 원소를 if constexpr로 분리하고 나머지만 실행 중 엔디언을 확인한다. MSVC 경고 수준을 유지한다. encode는 한 바이트 원소의 경우 입력 범위에서 새 벡터를 직접 구성한다. Boolean 값 검증과 성공 후 교환, 다중 바이트 Core 경로는 유지한다.
- ConstBoundAccess::visit_fixed_root의 내부 호출에서 ScalarValue와 ValueInput 임시값을 제거했다. PrimitiveScalarCodec::write_fixed가 기존 스칼라 변환을 공유한다. 텍스트 및 비고정 그래프의 유효성 검사는 유지한다. FixedScalarStorage::prepare는 기본형의 kind를 직접 확인하고 enum과 bitmask는 기존 binding_kind로 판정한다. 필드 입력과 소형 수신이 이 검사를 공유한다.
- binary_lookup_steps는 매번 비트 수만큼 순회하던 계산을 256바이트 상수표와 8비트 단위 이동으로 대체한다. 빈 범위와 SIZE_MAX를 포함해 1+비트 길이의 논리 예산은 동일하다.
- GCC 14.2 Linux에서 배열 집중 시험과 스칼라 범위·예산 집중 시험을 일반 빌드 및 ASan/UBSan으로 실행했다. LSan 제외. 배열 할당 실패와 잘못된 Boolean의 출력 보존, 기본형 불일치 시 예산 보존, 2의 거듭제곱 경계를 포함했다. DynamicCodec.cpp, DynamicDecode.cpp, native_dynamic_codec_test.cpp, primitive_collection_decode_test.cpp는 경고 오류화 구문 검사 통과. 전체 동적 실행과 Windows 복구 및 벤더 판정은 CI 대기다.

## 로컬 배열 송신

[측정 소스](evidence/dcr774/array_tx.cpp) · [원본 CSV](evidence/dcr774/tx.csv). 기준 11d43465와 후보 7486324d의 PrimitiveArrayXcdr2.hpp를 동일한 후보 공통 헤더 및 Core 15102fd8과 조합했다. 기존 측정처럼 GCC 14.2 -O3 -DNDEBUG, taskset -c 2, 준비 4배치 및 측정 101배치, 각 10회 순서를 교차했다. XCDR2 LITTLE 배치 p50 중앙값(ns/sample)은 64 B 29.27 → 12.31, 1 KiB 38.49 → 16.55, 64 KiB 1635.31 → 1615.94, 1 MiB 50787 → 49829였다. 큰 배열의 차이는 작아 반복 우위를 확정하지 않는다. DynamicData 수치는 별도 CI를 사용한다.

# DCR-773 · 고정 배열 수신과 동적 필드 조회

[이전 전체 CI](https://github.com/ryudegel/dds-xtypes/actions/runs/52296994041)는 Linux ON/OFF 각각 161/161 통과, Windows 두 구성은 native_final_aggregate_codec_test.cpp의 std::fill 정수 변환 경고 C4244로 컴파일 실패했다. 경고 정책을 유지하고 값을 std::uint8_t{0xff}로 명시했다. [벤더 CI](https://github.com/ryudegel/dds-xtypes/actions/runs/52296997763)에서 기존 22/28, 확장 44/112 우세였으나 고정 octet 배열 역직렬화는 양사 대비 0/16이었다.

- PrimitiveArrayCodec::decode_exact_atomic은 512바이트 초과 시 임시 벡터를 생성하고 수신 후 다시 복사했다. 이제 입력과 출력의 정확한 크기, 예산, 겹침을 확인하고 canonical_boolean_octets로 Boolean 전체를 사전 검사한다. 예산 차감량은 기존과 동일하다. 원점 0의 1바이트 또는 동일 엔디언 기본형은 memcpy 한 번으로 끝난다. 반대 엔디언은 Core ValueCodec::read_primitive_array → CdrBuffer::read_array_ordered가 전체 검사 후 변환한다. 쓰기 후 실패하는 분기는 없다. 시퀀스와 중첩 가변형에 이 규칙을 확대하지 않았다.
- NativeData::field_spec에서 TypeRef::arena()의 공유 소유권 복사 대신 기존 node_spec과 TypeRef::spec_at을 사용한다. payload가 layout과 arena 수명을 보장한다. 종류 및 값 검사를 유지한다. DynamicData와 Cyclone의 런타임 기술자 차이는 남아 있다.
- [배열 시험](../../adapters/dds_cdr/primitive_collection_decode_test.cpp)의 direct_array_receive를 동일한 할당 실패 fixture로 분리해 GCC 14.2 Linux Release 및 ASan/UBSan에서 확인했다. LSan 제외. XCDR1/2, 양쪽 Endian, 65537 octet 할당 실패 주입, 잘린 입력·겹침·예산 미달, 마지막 Boolean 오류와 513개 비정렬 Int32 복원을 포함한다. Windows 및 동적 경로는 CI 확인 전이다.

## 국소 성능 재현

[측정 소스](evidence/dcr773/array_latency.cpp) · [원본 CSV](evidence/dcr773/array.csv). 기준 75d0c9f0과 후보 153520b8, Core 15102fd8. 각 XTypes 루트에서 CORE에 Core 루트 경로, BENCH에 같은 후보 측정 소스의 절대 경로를 지정하고 아래와 같이 빌드한다.

```bash
g++ -O3 -DNDEBUG -std=c++17 -ffunction-sections -fdata-sections -Iinclude -Iadapters/dds_cdr -I"$CORE/include" "$BENCH" "$CORE"/src/{CdrBuffer,CdrBufferStorage,CdrSizeCalculator,ValueCodec}.cpp -Wl,--gc-sections -o array_latency
taskset -c 2 ./array_latency
```

XCDR2 LITTLE, 4배치 준비 후 101배치, 각 배치 안에서 큰 예산 하나를 공유한다. 전후 순서를 교대로 10회 실행한 배치 p50 중앙값(ns/sample)은 64 B 28.38 → 5.17, 1 KiB 71.41 → 10.30, 64 KiB 4497.81 → 1653.06, 1 MiB 131499 → 35240.5다. 벤더 순위는 동일 러너의 별도 비교를 사용한다.

# DCR-772 · 송수신 레이아웃 공유와 출력 버퍼 재사용

직전 [전체 CI](https://github.com/ryudegel/dds-xtypes/actions/runs/52290521995)는 Linux와 Windows의 archive ON/OFF 각각 161/161 통과. [벤더 CI](https://github.com/ryudegel/dds-xtypes/actions/runs/52290525718)에서 XCDR2 3필드 정적 직렬화는 37.960 ns, 역직렬화는 8.518 ns였다. 직렬화만 측정해도 필드별 커서 계산과 벡터 확장을 거쳤다. 재사용 시에도 25.756 ns였다.

- [Core NativeLayout](https://github.com/ryudegel/dds-cdr/commit/15102fd86e9c7baf4edd62936e40aa9d4d002b79)이 기존 CdrSizeCalculator로 필드 위치와 총 길이를 구한다. scalar_layout은 버전별로 한 번 구성하며 수신과 송신이 이를 공유한다. 본문 전체 길이와 필드 위치를 어댑터에서 따로 계산하지 않는다.
- write_native_root는 write_body와 동일한 깊이와 필드 예산을 차감한다. 네이티브 엔디언, bare FINAL, 필수 비열거 기본형에 한정한다. 중첩, optional, external, 배열, Mutable, Delimited 및 반대 엔디언은 기존 스트림으로 처리한다.
- 기본 encode_atomic은 벤더 기준과 같은 신규 출력 조건을 유지한다. ReusableEncoder는 기존 벡터 용량을 재사용한다. 인자를 먼저 값으로 확보하고 상한을 확인한 뒤 uint8_t 벡터의 크기를 필요할 때 한 번 변경한다. 실패 시 원본이 보존되고 이후에는 예외 없는 기록만 남는다. Boolean은 0/1, 정렬 간격은 0으로 덮는다. 크기가 증가할 때 벡터의 초기화는 남는다.
- [시험](../../adapters/dds_cdr/native_final_aggregate_codec_test.cpp)의 fixed_scalar_wire_equivalence가 양쪽 엔디언, XCDR1·2, 서로 다른 4,096개 값을 조합한다. 각 16,384건에서 별도로 구성한 기대 바이트, 기본 및 재사용 송신, 예산 잔량, 수신 값을 대조했다. 기존 실패 후 보존 시험과 독립 static_evolution_test 통과. Core 기능 36종 및 ASan/UBSan 7종 통과. LSan 제외.

## 로컬 측정

[전후 원본](evidence/dcr772/profile.csv) · [확장 샘플 96행](evidence/dcr772/local-matrix.csv). Linux GCC 14.2 -O3 -DNDEBUG, CPU 2 고정. 기준 82068b11 및 Core 8ebe96b9, 후보 2f470e04 및 Core 15102fd8. 동일한 새 측정 코드를 사용해 변경 전후 헤더와 Core를 교체하고 미변경 객체를 재사용했다. GNU 컴파일러에서는 각 연산 후 메모리 장벽으로 중간 결과의 제거를 방지했다. xtypes_application_latency를 taskset -c 2로 변경 전후 순서를 교대해 각 10회 실행하고 batch_p50_ns 중앙값을 비교한다. 추가 표본은 --matrix로 실행한다.

| 3필드 경로 (ns/sample) | XCDR1 전 → 후 | XCDR2 전 → 후 |
|---|---:|---:|
| 신규 출력 직렬화 | 38.40 → 21.97 | 37.55 → 19.37 |
| 재사용 직렬화 | 26.73 → 6.96 | 26.16 → 5.98 |
| 역직렬화 | 8.74 → 8.65 | 9.07 → 9.03 |
| 신규 출력 왕복 | 45.22 → 30.57 | 45.30 → 28.80 |
| 재사용 왕복 | 34.74 → 17.42 | 34.72 → 17.20 |

재사용 경로는 참고용으로 분리한다. 벤더 순위는 같은 러너에서 신규 출력 기준 5회 평균의 중앙값으로 별도 판정한다. 대형 배열 수신과 DynamicData는 이번 최적화 범위 밖이다.

# DCR-771 · 고정형 수신과 표본 범위

직전 [전체 CI](https://github.com/ryudegel/dds-xtypes/actions/runs/52281743194)는 네 구성에서 각각 161종 통과, [벤더 비교](https://github.com/ryudegel/dds-xtypes/actions/runs/52281746772)는 9/28건 우세였다. 작은 표본 하나만으로 다른 크기의 성능을 판단할 수 없어 기존 기준을 보존하고 별도 시험을 추가했다.

- StaticFinalStructCodec의 scalar_layout은 버전별 CdrSizeCalculator 결과에서 길이와 각 필드 위치를 구한다. read_native_root는 bare FINAL 고정 스칼라 중 비열거·동일 엔디언에 한정한다. [Core](https://github.com/ryudegel/dds-cdr/commit/8ebe96b9aacfc687ea880626dc5c4a283a39dc61)의 ValueCodec::read_native_at이 범위, 비정렬 복사, Boolean을 처리한다. 어댑터의 길이·예산·겹침 검사와 후보 반영은 그대로다. 실패 시 원본 보존은 프로젝트 계약으로 유지한다.
- NativeData의 고정 필드 입력은 write_fixed_field에 모았다. 문자열을 쓰지 않는 입력에서 할당자 소유권을 복사할 이유가 없어 분리했다. 종류와 값 범위 검사는 생략하지 않는다.
- 혼합형 5필드의 양쪽 엔디언, 두 버전, 비정렬 주소, 잘린 본문과 잘못된 마지막 Boolean을 추가했다. Linux GCC 14.2에서 native_final_aggregate_codec_test, native_dynamic_codec_test, native_dynamic_codec_extended_test, native_text_codec_test, primitive_collection_decode_test, 별도 헤더 구성 static_evolution_test 통과. 기존 미변경 객체를 일부 재사용한 국소 확인이다. Core 기능 36종, ASan/UBSan 7종 통과. LSan 제외.

## 로컬 관찰과 재현

[변경 전후 CSV](evidence/dcr771/profile.csv) · [추가 표본 CSV](evidence/dcr771/local-matrix.csv). 기준 e56c2fcd와 Core 214d2103, 후보 96717fa6와 Core 8ebe96b9. Linux GCC 14.2 -O3 -DNDEBUG, CPU 2 고정, 순서를 교대로 바꿔 각 10회 실행했다. 기본 3필드 XCDR2의 회차별 배치 p50 중앙값(ns/sample)은 정적 수신 44.92 → 9.07, 정적 왕복 88.23 → 45.59, 동적 입력 56.92 → 52.66, 정적 송신 36.77 → 37.67이었다. 송신 개선은 확인되지 않았다. 벤더 목표 판정에는 같은 러너에서 별도로 측정한 5회 평균의 중앙값을 쓴다.

Release에서 xtypes_application_latency를 인자 없이 실행하면 기존 측정이다. --matrix로 실행하면 96행을 추가로 얻는다. vendor_latency --matrix는 회차마다 208행을 기록한다. matrix-1.csv부터 matrix-5.csv까지 만든 뒤 python3 benchmarks/vendors/matrix_report.py로 집계한다. 누락·중복·잘못된 크기와 부적절한 시간은 오류다. 합성 입력으로 정상 집계 및 누락 거부를 확인했다.

- Record는 FINAL Int32 1·8·9·32·128개로 구성한다. 필드 입력, 직렬화, 역직렬화, 전체 왕복을 분리한다. Fast DDS DynamicData는 양쪽 모두 Table 60 헤더를 포함한다. Cyclone은 런타임 기술자와 연속 네이티브 저장소를 쓰므로 본문만 비교한다. 직접 저장과 필드 API 호출의 비용 차이를 포함한다.
- Block은 64 B, 1 KiB, 64 KiB, 1 MiB 고정 octet 배열이다. 데이터 준비를 제외하고 Fast CDR와 Cyclone 생성형의 본문 송수신을 비교한다. 로컬 수신은 실패 시 원본을 보존하는 비용을 포함한다.
- 각 단계는 준비 4배치, 측정 101배치다. Record는 32건, Block은 크기 순으로 256·256·8·1건씩이다. 측정 전후 값과 바이트를 확인한다. 기존 28건과 추가 112건을 별도로 보고한다. CI 완료와 성능 목표 달성은 구분한다.

# DCR-770 · 독립 빌드와 샘플 처리 변경 근거

[직전 전체 CI](https://github.com/ryudegel/dds-xtypes/actions/runs/52276765944)의 네 구성은 정적 모듈 컴파일에서 실패했다. [직전 벤더 CI](https://github.com/ryudegel/dds-xtypes/actions/runs/52276768506)는 성공했으며 직접 비교 3/28건이 우세했다. 별도 타깃이므로 벤더 실행 성공이 정적 헤더 독립성을 증명하지 않는다.

| 위치 | 변경 전과 문제 | 선택한 방식과 제약 |
|---|---|---|
| [ByteView](../../include/dds/xtypes/detail/ByteView.hpp), [BulkAccess](../../include/dds/xtypes/detail/BulkAccess.hpp) | 겹침 검사만 필요하지만 StaticFinalStructCodec이 BulkAccess를 포함해 TypeMetadata 의존이 생겼다. | 공통 함수 정의를 기존 허용 목록의 ByteView로 옮겼다. 정적 허용 목록과 DAT의 포함 범위를 확장하지 않는다. |
| StaticUnionCodec, StaticAppendableReader | Pack::overlaps와 Reader::byte_ranges_overlap가 템플릿 인스턴스화 시 존재하지 않았다. | 동일한 네임스페이스 함수를 호출한다. 겹치는 출력·입력·예산 거부는 그대로다. include 시험과 실제 static_evolution_test를 모두 확인한다. |
| NativeData::write, ValueLayout::find_member_slot | 최상위 한 필드에도 부모 경로를 찾고 정렬된 ID를 이진 탐색했다. | 루트 구조체의 단일 멤버는 직접 조회한다. 첫 ID와의 차이로 추정한 인덱스의 실제 키가 맞을 때만 사용하고 나머지는 이진 탐색한다. 권한·깊이·논리 비용·타입 검사와 성공 시 revision 증가를 유지한다. |
| DynamicEncoder::encode_sample, ConstBoundAccess::visit_fixed_root | DCR-768에서 크기 순회는 제거했으나 GraphWriter가 같은 루트와 권한을 각 슬롯에서 다시 조회했다. | 컴파일된 필수 기본형 FINAL 루트만 내부 동기 방문을 허용한다. 쓰기 예산을 먼저 합산 차감하고 현재 revision과 필드 수를 확인한다. 값은 기존 PrimitiveScalarCodec과 Core로 쓴다. 비용 부족 시 부분 출력은 발행하지 않는다. 일반 그래프와 수신 경로는 그대로다. |
| [Core 변경 및 증거](https://github.com/ryudegel/dds-cdr/tree/214d210318012d512c5f1354682434789e82ff2e/evidence/xtypes-r23-scalar/dcr770) | 스칼라별 정렬 및 겹침 확인에서 작은 함수 호출이 반복됐다. | 같은 번역 단위에서 계산을 공유한다. 읽기는 차용 입력과 보유 capacity 모두 검사한다. 쓰기는 차용 모드를 먼저 거부한다. CI 세 곳을 9bf67f57에서 214d210318012d512c5f1354682434789e82ff2e로 함께 변경했다. 회귀 시 세 곳 모두 이전 SHA로 복원한다. |
| [벤치마크](../../benchmarks/application_latency.cpp), [보고서](../../benchmarks/vendors/report.py) | 기존 비교는 매번 새 버퍼를 사용했다. | static_reuse 송신과 왕복을 별도 측정한다. 양 버전의 출력과 왕복 값을 검사한다. 5회 실행마다 60개 행을 검증하고 기존 목표 28건과 참고 4건을 유지한다. 재사용 시간은 양측의 버퍼 수명이 다르므로 별도 참고 표만 제공한다. |

## 로컬 검토

Linux GCC 14.2.0, XCDR2 LE bare 13 B, CPU 2 고정, 10회 순서 교대. 각 실행 256개 배치 평균의 p50을 구하고 실행 간 중앙값을 계산했다. 동일한 기존 측정 프로그램과 나머지 오브젝트를 재사용했다. 아래 값은 ns/sample이다.

| 항목 | DCR-768 | XTypes 변경만 | Core 포함 |
|---|---:|---:|---:|
| 동적 세 필드 입력 | 142.17 | 103.35 | 103.78 |
| 동적 직렬화 | 286.77 | 145.16 | 137.46 |
| 동적 역직렬화 | 206.44 | 194.86 | 195.18 |
| 동적 왕복 | 828.18 | 567.06 | 557.15 |
| 정적 직렬화 | 72.58 | 72.99 | 65.26 |
| 정적 역직렬화 | 81.95 | 81.18 | 74.63 |

별도 새 측정 프로그램에서 정적 송신은 기존 API 63.00 ns, 재사용 44.61 ns였다. 공유 러너의 벤더 성능 판정과 분리한다. 기존 벤더 CSV에 로컬 재사용 행을 넣은 보고서 형식 시험으로 정상 집계와 누락 거부를 확인했다. 이 혼합 입력은 성능 판정에 쓰지 않는다.

# DCR-768 샘플 처리 경로와 실패 시 동작

적용 기준은 9dd9a15f와 Core 9bf67f57이다. Gemini 지침의 과거 대상 버전과 현행 코드를 구분했다. [직전 비교](https://github.com/ryudegel/dds-xtypes/actions/runs/52245026448)는 직접 비교 4/28건 우세, 참고 4건이다.

## 변경 전후와 선택 근거

2026-12-28 · DCR-769 문서 대조 · [기준 트리](https://github.com/ryudegel/dds-xtypes/tree/62bb93421481c60d10acb0fa858958b915ab7070) · [아키텍처](../../ARCHITECTURE.md) · [어댑터 책임](CDR_ADAPTER_DCR673.ko.md) · [설계 변경 원장](DESIGN_CHANGE_REGISTER_R23.tsv)

B22·B24의 샘플 처리에서 반복 작업을 줄였다. 처리 결과와 내부 절차를 나누어 대조했다. 아래 링크는 각 변경 당시의 소스이며, 마지막 열은 최적화가 적용되지 않는 조건과 유지할 동작이다.

| 변경과 구현 | 이전 방식과 비용 | 선택한 방식과 이유 | 유지한 경계 |
|---|---|---|---|
| [765 정적 크기](https://github.com/ryudegel/dds-xtypes/commit/cb4607351f1f4cec3fb00f0df723158431561919) · [StaticFinalStructCodec::scalar_extent](../../adapters/dds_cdr/StaticFinalStructCodec.hpp) | 고정 필드도 호출마다 정렬과 크기를 다시 계산했다. | 필드 구성과 XCDR 버전이 같으면 값으로 길이가 바뀌지 않는다. Core 계산 결과를 두 버전별로 재사용한다. | 호출별 상한·깊이·작업량은 유지한다. optional, external, 중첩, 배열, DHEADER, mutable은 일반 계산을 쓴다. |
| [765 동적 프레임](https://github.com/ryudegel/dds-xtypes/commit/cb4607351f1f4cec3fb00f0df723158431561919) · [DynamicTypeSupport::serialize_framed](../../adapters/dds_cdr/DynamicTypeSupport.cpp) | 본문을 만든 뒤 프레임으로 복사했다. | DynamicEncoder::encode_sample이 같은 Core 버퍼에 헤더와 본문을 쓴다. 전체 본문 복사가 사라진다. | 헤더 뒤 정렬 원점과 RTPS 마무리는 Core가 관리한다. 길이를 확인한 뒤 결과를 교환한다. |
| [766 Core 교체](https://github.com/ryudegel/dds-xtypes/commit/9816a5d60c555820d66357ed217428031dd2472c) · [CdrBuffer, CdrSizeCalculator](https://github.com/ryudegel/dds-cdr/commit/9bf67f579e0abb821f5bec50bad4392ba93e4fac) | 작은 표본에서는 매 필드의 정렬·복사·잔여 길이 계산 비용이 컸다. | 고정 폭 복사, 1바이트 추가, 읽기 잔여량 조회와 정렬 계산을 Core에서 최적화했다. XTypes 안에 바이트 코덱을 복제하지 않는다. | [CI](../../.github/workflows/xtypes-r23-verification.yml)의 세 경로가 같은 SHA를 사용한다. 회귀 시 세 곳 모두 이전 f9363e7a로 복귀한다. |
| [767 필드 입력](https://github.com/ryudegel/dds-xtypes/commit/89c744727de2667f36a94688ebd2914752d1f6dd) · [NativeData::write_field_value](../../src/NativeData.cpp), [FixedScalarStorage::prepare](../../src/FixedScalarStorage.cpp) | 기본형도 선언을 재조회하고 주석 상수로 변환해 검사했다. | 저장형에 맞춰 직접 값을 준비한다. 응용 의미는 응용SW가 판단한다. 로컬 XCDR2 세 필드 입력은 119.99 → 84.68 ns였다. | 타입 불일치와 정수 축소 범위 초과는 거부한다. Char16, enum, bitmask 및 문자열의 별도 규칙은 유지한다. |
| [768 동적 송신](https://github.com/ryudegel/dds-xtypes/commit/f043bda4d297c2896b5ef2fdd860ef866d4fa106) · [WirePlan::compile, DynamicEncoder::measure_bound](../../adapters/dds_cdr/DynamicCodec.cpp) | GraphSizer와 GraphWriter가 같은 기본형 슬롯을 두 번 읽었다. | 선언이 고정한 본문 길이와 스칼라 바이트 비용을 계획에 저장한다. 크기 계산의 작업량을 한 번에 차감하고 실제 값은 쓸 때만 읽는다. | 필수 기본형만 있는 빈틈없는 native FINAL 루트에 한한다. 일반 그래프는 실측한다. 송신에는 8필드 제한이 없다. |
| [768 동적 수신](https://github.com/ryudegel/dds-xtypes/commit/f043bda4d297c2896b5ef2fdd860ef866d4fa106) · [DynamicDecoder::decode_sample](../../adapters/dds_cdr/DynamicDecode.cpp), [NativeData::commit_decoded_scalars](../../src/NativeDataAccess.cpp) | 13 B 표본에서도 기존 경로는 임시 payload 구성에 힙 할당이 필요했다. | 동일 조건에서 최대 8필드까지 지역 후보로 읽고 저장 가능 여부를 모두 확인한 후 반영한다. 8은 스택 사용을 제한하는 구현 선택이며 표준 상한이나 실측 최적점은 아니다. | 9필드 이상은 기존 StagedWrite 경로다. 실패 시 값·revision·prefix 진행량을 유지하고 성공 시 revision을 한 번 올린다. |
| [768 정적 송신](https://github.com/ryudegel/dds-xtypes/commit/f043bda4d297c2896b5ef2fdd860ef866d4fa106) · [StaticFinalStructCodec::ReusableEncoder](../../adapters/dds_cdr/StaticFinalStructCodec.hpp) | 매번 만든 CdrBuffer가 교환 후 이전 벡터 용량을 반납했다. | 호출자가 인코더와 출력 벡터를 함께 유지하면 두 버퍼의 용량을 재사용한다. 기존 송신과 emit_sample을 공유한다. | 평면 고정 스칼라 bare 전용 선택 경로다. 기본 encode_atomic 및 벤더 비교의 API는 그대로다. 동일 인코더의 동시 사용을 전제하지 않는다. |

## 계약과 구현의 대조

| 기준 | 소스 대조 결과 | 판정 |
|---|---|---|
| [SUP_COMMON](../r2/contracts/SUP_COMMON.hpp) serialize_into | [serialize_into_checked](../../include/dds/xtypes/detail/TypeSupport.hpp)는 정상적인 비중첩 인수에서 written을 0으로 설정하고 완성된 후보만 복사한다. 관리 객체와 출력이 겹치면 written을 쓰기 전에 거부한다. | 출력 보호 유지. 중첩 인수는 별도 전제조건이다. |
| [DYN](../r2/contracts/DYN.hpp) encode_direct | 계약에서 실패 시 출력 바이트를 보장하지 않는 직접 쓰기 API와 SUP_COMMON의 출력 보존 API는 다르다. | 직접 쓰기 규칙을 상위 API에 확대하지 않았다. |
| DYN decode_exact 및 decode_bare_prefix, [DAT](../r2/contracts/DAT.hpp) | 기존 설계는 대상 소유 StagedWrite의 begin_decode → fill → seal → commit을 명시한다. 소형 경로는 같은 대상의 레이아웃과 쓰기 권한을 확인하되 스택 후보를 사용하며 StagedWrite를 생성하지 않는다. | 결과 보존은 일치한다. 내부 절차와 예산 산정은 다르므로 R2.3 구현 상세 변경으로 기록하고 독립 검토를 남긴다. |
| [STAT](../r2/contracts/STAT.hpp) | 정적 수신은 작은 타입에 기존 지역 후보를 쓴다. 송신에만 재사용 경로를 추가했다. | 실패 시 대상 값을 미보장하는 기본 디코드는 도입하지 않았다. |

향후 기본 경로를 직접 덮어쓰기 방식으로 바꾸려면 대상의 실패 후 상태, 자원 해제와 재사용, 대여 관계, written·consumed 및 기존 호출자 호환성을 먼저 정해야 한다. 이번 변경으로 canonical 헤더나 기존 실패 보장을 바꾸지 않았다.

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
