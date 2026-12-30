# DCR-895 · 동적 객체 생성 시 임시 할당과 그래프 중복 탐색 감소

2026-12-30 · [Actions #80](https://github.com/ryudegel/dds-xtypes/actions/runs/52741675396) · B28 진행 중 · 제품 NO-GO

임시 저장 공간과 삽입 위치 재사용을 하나의 ValueLayout 작업 공간 변경으로 채택한다. 평균·P50·P99 각 392개에서 48쌍 통합 경고는 0개다. 16쌍 기준 두 회차에서 경고가 발생한 Modern Block64 필드 설정은 다음 벤더 비교에서 별도로 확인해야 한다.

기준은 782f5cce7fa92f61894b8ae9547ab2b690fb51f1이며 원본 ValueLayout.cpp, value_layout_test.cpp, ValueLayout.hpp, TypeView.hpp, OperationBudget.hpp, NativeData.cpp, BindingDataReference.cpp, TypedBlock.cpp와 benchmarks/binding_access.cpp를 GitHub의 각 blob SHA와 대조했다. 기존 오브젝트에 기준 ValueLayout.cpp를 재빌드해 연결한 벤치마크는 종전 tune/direct/dyn과 SHA-256이 일치한다.

## 확인한 원인과 범위

- benchmarks/binding_access.cpp의 object_time은 4회 예열 후 101회 생성 시간을 측정한다. 시간 구간에 생성 호출을 넣고 유효성 확인과 소멸은 측정 밖에서 한다. 각 인스턴스는 독립 소유다.
- src/BindingDataReference.cpp의 create는 매번 ValueLayout::compile → NativeData::create → make_root를 수행한다. ValueLayout은 그래프 임시 검색 트리와 상속 경로를 위한 PMR 작업 공간에서 요청마다 heap을 사용했다. 새 노드는 검색과 삽입으로 같은 트리를 두 번 탐색했다.
- src/ValueLayout.cpp에서 각 컴파일의 작업 공간에 384바이트 정렬 버퍼를 두고 요청별 사전 예산 차감 뒤 정렬과 남은 공간이 맞을 때만 사용한다. 부족분은 기존 new_delete_resource 경로를 따른다. 지역 공간을 반복 재사용하지 않아 PMR 노드나 상속 경로가 살아 있는 동안 덮어쓰지 않는다. 모든 컨테이너가 지역 공간보다 먼저 파괴되며 영속 State에는 기존 소유 벡터만 들어간다. 같은 노드 여부 및 새 노드 삽입 위치를 lower_bound로 한 번 구해 emplace_hint에 넘긴다. 키 비교를 생략하지 않는다. 동일 노드의 번호와 발견 순서를 유지한다.
- 공개 API, 레이아웃 식별자 발급, 샘플 소유자 및 예산, 자료 표현, 기본값과 유효성 검사, 정적 생성 코드, 벤치마크는 그대로다. 공유 상태와 캐시를 추가하지 않았다. -fstack-usage로 관찰한 GCC C++17 O3의 compile 단일 프레임은 864 → 1264바이트다. 컴파일은 반복 순회이며 최대 스택 보장은 별도로 필요하다.
- Block 계열의 고정 octet[N]은 TypedBlock::initialize → resize_impl에서 기본값 검증·청구 후 전체 크기만큼 값을 설정한다. #80 SMART의 Block1024와 Block1048576 생성시간 차이를 384바이트 임시 공간으로 모두 해소할 근거는 없다. 배열 초기화나 유효성 검사를 건너뛰지 않았다.
- #80 Fast DDS와의 격차 전체를 SMART의 임시 할당 탓으로 단정할 수 없다. 벤더 SDK까지 연결한 동일 실행에서만 후보의 실제 우열과 유사 여부를 판단할 수 있다. 로컬 수치와 #80 수치를 결합해 승패를 계산하지 않는다.

## 검증 자료

아래 base, proposal 및 a06 경로는 로컬 진단 경로다. 저장소에는 PERF_895로 시작하는 결과표 4개와 회귀 방지 시험을 포함한다.

- base/diag.csv 및 proposal/diag.csv는 결합 IDL을 기존 파서로 읽어 ValueLayout과 NativeData 단계별 C++ 할당 호출과 요청 바이트를 센 별도 진단이다. 이 계측은 시간 시험에 사용하지 않는다.
- base/limits 및 proposal/limits는 구조체 상속·별칭·시퀀스·공용체 등 13,905 예산 경계의 상태와 잔여량, 결과 식별자다. 두 파일은 동일하다. base/alloc.log 및 proposal/alloc.log는 1, 2, 4, 5, 6, 7, 8, 32, 128개 멤버에 대한 할당 실패 주입과 예산 비교 결과다.
- 기존 a06/run의 순서와 시료를 유지하고 OS 설정이나 CPU 고정을 적용하지 않았다. 평균 392개와 P50·P99 각 392개다. create_data 자체에는 평균만 있다. 별도 지연 프로브를 생성 시간의 P50·P99로 해석하지 않는다.
- PERF_895_LOCAL.csv에서 reduction_pct는 전후 중앙값 비의 단축률이고 paired_pct는 각 쌍의 단축률 중앙값이다. 양수가 빠르다. warning은 중앙값이 5% 이상 증가하고 전체의 80% 이상에서 느린 경우이고 blocks_flagged는 각 16쌍에서 해당 조건에 든 횟수다. 기존 회귀 판정과 타 벤더 비교 시 10% 또는 10ns 이내 유사 규칙은 구분한다.
- PERF_895_targets.csv에는 #80에서 Fast DDS 대비 열세였던 8개 생성 항목의 두 매핑, PERF_895_ops.csv에는 매핑별 연산과 지표별 쌍 단축률 중앙값이 있다. 이 중 xtypes_generated는 기존 동적 벤치마크에 포함된 접근 시험이다.

## 확인 결과

- 기존 단위·통합 실행 파일 17개 통과. 신규 24단계 상속과 섞인 자식 순서, 예산 부족 뒤 기존 결과 보존 시험은 전후 모두 통과했다.
- PERF_895_allocations.csv에서 레이아웃의 C++ 할당은 Record1 15→12회, Telemetry 24→19회, 각 Block 20→16회, Power 47→35회, DateTime 41→30회다. NativeData의 할당 횟수 및 요청 바이트와 최종 steps, items, bytes는 모두 일치했다. 같은 3노드의 Block64와 Block1048576은 NativeData 단계의 요청 바이트가 2,000→1,050,512로 증가하며 차이는 두 배열 크기 차이 1,048,512바이트와 같다.
- 16쌍씩 3회. 대상 8종 16항목은 paired_pct 및 reduction_pct 모두 양수이며, paired_pct를 매핑별 8종에 동일 가중해 중앙값을 내면 Traditional 8.98%, Modern 10.86%다. 전체 24종에서 각각 23종 단축, 중앙값은 8.63%와 9.26%다.
- Record128은 쌍별 단축률 중앙값이 Traditional −1.10%, Modern −3.09%다. 반면 전후 시간 중앙값은 각각 5.02%, 2.26% 단축되어 일관된 방향이 없다. 다른 경로 전체의 속도 개선이 이 변경에 따른 것이라고 보지 않는다.
- 평균 경고 2·5·0, P50 0·1·0, P99 2·1·0이며 48쌍 통합 경고는 각 0건이다. 두 번 경고된 Modern Block64 set_fields 평균은 27.6548→29.8141ns(+7.81%, 32/48쌍 증가), P50 53→53ns, P99 58→57ns다. 해당 액세스 중 다시 컴파일하지 않으며 설정 코드는 바꾸지 않았다. 기존 #80의 SMART 31.8046, Fast DDS 110.389ns는 참고치이며 실행 환경이 다른 후보와 직접 비교할 수 없다. 생성 후 힙 배치 변화나 실행 편차로 인한 것인지는 미확정이다.
- 변경 ValueLayout 번역 단위와 별도 진단에 적용한 ASan 및 UBSan에서 2,539개 생성 예산 경계, 8스레드 동시 생성 및 스냅샷 회수, 9개 크기의 할당 실패 주입을 통과했다. 라이브러리 전체 계측·누수 검사·TSan은 수행하지 않았다.
