# DCR-801 · DynamicData 입력과 고정 구조체 시퀀스 수신

## 기준 측정

[DCR-800 두 번째 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52498597060/job/162419417717)에서 TrackData100 동적 입력은 Traditional 34.230 µs, Modern 31.001 µs, Fast DDS 17.759 µs였다. XCDR2 동적 역직렬화는 각각 39.756, 39.262, 22.657 µs였다. 정적 시험 결과는 이 기준에 섞지 않는다. 캐시 적중은 빌드 시간에 관한 정보이며 실행 성능의 근거가 아니다.

## 구현

- Traditional set_int32_value 등과 Modern value<T>의 공통 구조체 입력에서 소유자와 활성 loan 확인 결과, 멤버 위치, 선언을 한 호출 안에서만 재사용한다. 선언과 요청이 같은 기본형에는 기존 고정 값 저장 함수를 바로 사용한다. 변환, 범위와 깊이 검사, 읽기 전용 대여, 작업량 차감, 성공 시점의 revision 변경을 유지한다. Union·Map·컬렉션은 기존 경로를 사용한다.
- 새 수신 후보는 이전 next_child를 이어받으므로 child ID가 항상 2에서 시작하지 않는다. 현재 첫 ID와의 차이로 위치를 예측하고 실제 ID와 생존 여부를 확인한다. 압축으로 빈 ID가 생긴 경우 기존 이진 탐색을 유지한다.
- DCR-796의 불변 WirePlan이 이미 확인한 네이티브 엔디언 FINAL 구조체에 한해 필수 기본형 슬롯 전체를 순서대로 채운다. PositionData의 각 좌표마다 stage와 레코드를 다시 찾는 대신 한 레코드에서 한 번 확인한다. 다른 엔디언과 가변·선택·제약 필드는 일반 경로를 유지한다.
- CollectionCodec과 AggregateCodec은 여전히 길이, DHEADER, 깊이 및 콜백을 관리한다. ReviewedStaticScalar가 정렬과 Boolean 검사를 담당한다. 원래 슬롯과 고정 값의 작업량·바이트 예산을 같은 순서로 차감한다. 미발행 후보에만 기록하고 전체 입력의 검증과 commit이 성공해야 교체한다. DDS-CDR Core와 공개 API에는 변경이 없다.

## 검증 및 보고

GitHub Actions의 XTypes R2.3 verification에서 main과 generated-bindings를 선택한다. 최초 1회는 52498597060의 두 번째 시도에서 compare 작업을 재확인한 후 자동 연결한다. DCR-800의 이전 실행 연결은 제거했다.

- Python 생성 코드와 동적 수신의 교차 시험에서 XCDR1·2, 양쪽 엔디언, 이력 0·1·10·42·43·51·52·100개를 확인한다. 같은 대상에 다른 이력을 반복 수신하고 잘린 입력 및 후행 바이트 오류 시 원본 보존을 확인한다.
- C++ 바인딩에서 비연속 ID, 잘못된 입력, 재입력, 중첩 쓰기와 읽기 전용 loan을 확인한다. 이후 벤더 비교를 수행한다.
- 정적 생성 코드와 동적 API를 별도 표로 출력하고 기존 CSV 열 및 측정 루프를 유지한다. 같은 실행의 벤더 대비 시간과 두 C++ 매핑을 비교한다. Actions 확인 전 개선 폭은 미정이다.
