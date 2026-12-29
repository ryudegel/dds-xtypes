# DCR-805 · UMAA 6.0 EXP 원본 IDL 파일 기반 동적 토픽 생성

## 입력과 배포

사용자가 제공한 [AUVSI IDL with EXP 6.0](https://www.auvsi.org/advocacy/advocacy-initiatives/unmanned-maritime-autonomy-architecture/) 원본을 tests/umaa/fixtures/6.0-exp/umaa-6.0-idl-with-exp-services.zip에 보관한다. ZIP SHA-256은 15e71e24df4663e8b4891c461f0e37823bce5087f0b5d5a52667f3c25cb56d08이다. 동봉 LICENSE 원문을 인접 경로에 두며 MIT 적용 대상과 분리한다. CI는 해시와 동봉 약관 일치를 확인한다. 산출물에 원본·생성 코드·바이너리를 싣지 않는다.

## 기준 변경

DCR-804의 622개는 구조체와 유니온을 합친 수치다. 이번 판정 분모는 594개 IDL 가운데 381개 파일의 const string ...Topic 값 397개다. 복수 토픽 파일은 각각의 전체 경로 이름으로 조회한다. 나머지는 의존 선언으로만 읽는다. RTI 저장소, 도메인 예제, XML 및 토픽 상수를 지운 진단 입력은 사용하지 않는다.

- 표준 Traditional 바인딩의 create_type_w_uri_from 확장에 루트 파일과 전체 타입명을 준다. 파일 소스는 한 번의 로드에만 유효하며 상대경로와 IDL 루트에서 include를 찾는다. 원본의 독립적인 ifndef/define/endif 가드 블록만 처리하며 일반 매크로 전처리기는 아니다. include별 URI, 행과 열을 보존한다.
- 동적 파서는 스코프에 문자열·실수 상수 이름을 등록하고 기존 literal 변환기로 값을 검사한다. 해당 상수를 다른 식에서 참조하는 기능은 범위 밖이다. Python 생성기에서도 리터럴, 이스케이프 식별자를 처리한다.
- 기본 Actions는 IDL 동적 생성, 직접 선언한 key·optional 대조, 최소·전체 입력과 XCDR1/2 LE/BE 왕복을 집계한다. 미진입은 BLOCKED다. 테스트 입력기의 유니온 판별자 지원 등 남은 결함은 성공으로 처리하지 않는다. inventory.json, results.csv, topics.csv를 보존한다.
- XTypes UMAA model 수동 실행에서 static_cpp를 선택하면 Python 생성기 두 매핑의 빌드·왕복과 동적 표본 8개 대조를 추가한다. 최초 동적 실행은 기존 52498597060의 집계 작업 6차 완료에 한해 연결한다.
