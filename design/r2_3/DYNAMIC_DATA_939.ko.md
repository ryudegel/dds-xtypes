# DCR-939 · Traditional DynamicData와 IDL 선언 검색

2026-12-31 · 기준 `779311feeffb99061c3452c2494a78f4ff2e68aa` · [OMG DDS-XTypes 1.3](https://www.omg.org/spec/DDS-XTypes/1.3/PDF)

## 대여 계약

§7.5.2.11.7에 따라 Traditional `loan_value(id)`는 없는 ID, 범위 밖 원소, 값 없는 optional 및 동일 부모의 미반환 대여가 있는 경우 빈 DynamicDataRef를 반환한다. 기존 구현은 누락과 중복을 각각 11과 4의 StatusError로 변환했다. 변경은 Traditional 경계에서만 적용한다. 내부 NotFound, InvalidArgument, Precondition을 nil로 처리하며 자원 부족과 내부 오류는 기존 진단을 유지한다. Modern 매핑과 읽기 전용 확장 함수의 예외 정책은 변경하지 않는다.

대여 실패는 값 생성이나 기존 대여 취소를 유발하지 않는다. 정상 반납은 OK, 잘못된 부모와 중복 반납은 PRECONDITION_NOT_MET이다. 반납한 참조는 이후 새 대여가 생겨도 다시 사용할 수 없다.

## 기술자 계약과 한계

Table 58, §7.5.2.11.2 및 Annex C에 따라 MemberId가 첫 인자인 `set_descriptor`를 제공한다. 참조로 입력하며 기존 Traditional 기술자 포인터 호출도 지원한다. 표준은 값별 기술자와 연산 서명을 정의한다. 아래의 동결 선언 제약과 세부 오류 매핑은 현재 제품 설계의 선택이다.

| 조건 | 동작 |
|---|---|
| nil 입력, 타입 누락, 선언 ID 불일치 | BAD_PARAMETER |
| 대여 중인 부모, 읽기 전용 또는 회수된 참조 | PRECONDITION_NOT_MET |
| 유효하지 않은 선택자 또는 조회 실패 | get_descriptor의 상태 전파 |
| 유효한 선언 또는 원소와 동등한 입력 | OK. 기존 표현을 유지 |
| 이름, 타입, 인덱스, label, 기본값 또는 플래그가 다른 입력 | 비교 결과가 다르면 PRECONDITION_NOT_MET. 비교 불가 또는 자원 오류는 그대로 전파 |

쓰기 권한은 BindingDataReference의 기존 writable_state를 사용한다. 로컬 union 판별자 선택자와 선언 ID가 다를 수 있어 입력 ID는 조회한 기술자에 맞춘다. 공유 타입, 직렬화 레이아웃, 키 정의 및 표본 값은 변하지 않는다. 미설정 optional에 기술자를 재적용해도 값은 생기지 않는다.

현재 표본별 기술자 덮어쓰기는 지원하지 않는다. 이를 허용하려면 clone, 대여, 표본 대입, 역직렬화 및 타입 투영의 일관성 계약을 먼저 확정해야 한다. 새 선언은 Builder에서 정의한다. 동등한 기술자 재적용의 성공을 임의 변경 지원으로 해석하지 않는다.

## IDL 인덱스

[인덱스 계약](IDL_INDEX_938.ko.md)의 범위에 annotation 선언을 추가했다. 이름 중복으로 재등록에 실패하면 기존 인덱스를 보존한다. 실제 경로와 이름이 다른 파일의 M::Note를 공개 create_type_w_uri 및 build로 확인했다. 등록 확장 기능은 OMG 필수 API와 구분한다.

## 로컬 검증

Linux x86_64, GCC 14.2, C++17, DDS_CDR_PORTABLE_ONLY=1, CDR b683fa33. CMake 설치본과 외부 벤더, Windows, XML은 이번 실행 범위에서 제외했다. 원본 UMAA 6.0 EXP 594개 IDL을 사용했다.

- 모델·어댑터·CDR 등 40개 번역 단위를 다시 컴파일했다. 기존 회귀시험 121개와 Traditional 공개 소비자 3개가 모두 통과했다. ASan+UBSan은 data_consumer, idl_index_edges, 추가 대여 재현 시험 3개에서 진단이 없었다. 누수 검사는 제외했다.
- traditional_data_consumer에서 누락, 중복 대여, 반납 후 재대여, 읽기 전용·회수된 참조, 선택자 오류, 선언 재적용·변경 거부와 표본 보존을 검사했다. umaa_index_edges에서 주석과 적용식 구분, 중복 선언, 실패 복구와 URI 생성을 검사했다.
- 독립 선언 목록의 전체 한정 이름으로 파일을 찾고 URI에서 타입을 생성했다. 858개 경로, 이름, kind 일치. 구조체 605, 공용체 17, 열거형 97, 별칭 139개.
- 로컬 추가 시험은 공개 URI에서 생성한 타입과 원본 선언에서 별도로 구성한 Builder 타입을 대조했다. 명시적 annotation과 플래그 전용 두 방식, 최소·확장 값, XCDR1·2, LE·BE, 양방향을 조합했다. 구조체를 채울 때 멤버별 기술자를 조회하고 재적용했다. 송신 바이트 일치, 교차 역직렬화, 값·재직렬화, Minimal/Complete TypeObject와 의존성 비교를 검사했다.
- 전체 858 × 2 × 2 × 2 × 2 × 2 = 27,456건 통과. 이 중 397개 토픽의 12,704건을 별도 실행에서도 확인했다. 양쪽 모두 토픽 397개는 KeyHash 일치, 비키 타입 461개는 root_keyed가 거짓이고 KeyHash 요청은 Precondition임을 확인했다.
- DynamicType.equals는 명시 방식 858개 모두 참, 플래그 전용 237개 참과 621개 거짓이다. 397개 토픽은 플래그만 지정하면 모두 거짓이다. 직렬화 호환성과 선언 비교를 따로 판정했다.

## AR-008

[AR-P1-06](B27_AR008.tsv)의 Traditional 대여 결함 재현 건은 로컬 수정 확인. 두 PSM의 union 선택, map·bit·clear 오류 대조 및 표본별 기술자 변경 검토가 남아 PARTIAL을 유지한다. 인덱스 수정은 별도 확장 기능으로 기록한다. 독립 판정 32건의 분류, 보류 AR-P2-07·AR-P2-12, B32 HOLD, B33 HOLD 및 출시 NO-GO를 유지한다. 이전 감사의 AR-P3-02 재개 권고는 별도 추적한다.
