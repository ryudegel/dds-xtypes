# DCR-804 · UMAA 전체 모델 호환성 시험과 독립 CI

## 입력과 분리

[UMAA 모델 고정본](https://github.com/rticommunity/rticonnextdds-usecases-umaa/tree/ecb923646e7f3fe569b773c3946444e793d8a8be/datamodel/umaa)을 CI에서만 읽는다. 외부 소스와 생성 코드, 실행파일, 전송 바이트를 저장소나 결과물에 포함하지 않는다. 도메인 예제는 토픽 및 등록 타입 목록 조회에만 사용한다. 엔드포인트나 QoS를 생성하지 않는다.

GitHub Actions → XTypes UMAA model → Run workflow → main으로 독립 실행한다. 컴파일 수정본 c8c3d8aa의 검증은 52498597060의 결과 집계 작업 5차 성공 이벤트에 한 번만 연결한다. 기존 성능 시험 자동 연결은 종료했다. 이 워크플로가 등록되기 전에 발생한 이벤트는 재생되지 않는다. 일반 빌드에서 XTYPES_TEST_UMAA는 OFF다. DCR-803의 성능 비교 커밋이나 벤더 시험 입력은 바꾸지 않는다.

## 시험과 판정

- XML include 595항목과 도메인 397개 토픽을 확인하고 IDL과 xml_flat의 구조체·유니온, 토픽 문자열 및 등록 타입의 합집합을 대상으로 한다. typedef와 enum 등은 참조된 문서의 의존 타입으로 처리한다. 중복·누락은 실패다.
- raw는 Python 전처리로 IDL include와 가드를 해소하고 XML은 dds 래퍼 안의 types와 로컬 include를 펼친 입력이다. 선언과 토픽 상수는 유지한다. 문자열 상수 미지원으로 본체 검사가 막힐 수 있어 별도 projected 진단은 이름이 Topic으로 끝나는 토픽 경로 상수만 분리한다. 원본 실패를 성공으로 바꾸지 않는다.
- Traditional DynamicTypeBuilderFactory와 DynamicData를 사용한다. 양쪽 타입 동등성 및 XML 멤버별 key·optional 플래그, 키 보존, 선택 필드 생략·입력·제거, 작은 유한 문자열의 상한 및 초과 거부, 빈 시퀀스 및 원소 1개를 검사한다. 값 입력은 표준 setter를 쓰며 시퀀스 크기, 선택값 제거 및 열거 리터럴 조회는 현재 preview 확장을 쓴다. 이 시험은 모든 어노테이션의 표준 적합성 인증을 의미하지 않는다. 유니온 분기 등 채우지 못하는 종류도 실패로 표시한다.
- XCDR1과 XCDR2 각각 LE/BE bare 송수신 후 값·바이트를 대조한다. Python --wire로 Traditional 및 Modern 코드를 별도 생성해 C++17 소비자가 기본 표본 왕복과 동적 표본 16개 재직렬화를 검사한다. 실패하는 생성 그룹은 나눠 검사하며 컴파일 실패 뒤에도 다른 대상은 계속한다.
- umaa-results의 inventory.json과 results.csv에 입력 목록, 타입별 단계와 오류가 남는다. 누락, 실행 실패 또는 불일치가 있으면 전체 판정은 실패다. 첫 실행은 미구현 항목을 찾기 위한 감사이며 호환 완료 선언이 아니다.

## 시험 프로그램 컴파일 수정

[첫 수동 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52513701474)에서 열거 리터럴과 구조체 멤버를 조회하는 두 호출의 인자 순서가 뒤바뀌어 모델 시험 전에 컴파일이 중단됐다. Traditional 헤더 선언에 맞춰 get_member_by_index에 출력 참조를 먼저, 인덱스를 두 번째로 전달한다. 공개 API와 시험 판정 기준은 유지한다.
