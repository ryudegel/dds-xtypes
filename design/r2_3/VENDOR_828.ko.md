# DCR-828 · Python 생성기와 union 초기 상태

초기 판별자가 선택한 분기와 variant가 달라 기본 생성 직후 직렬화에 실패할 수 있었다.

enum 별칭과 첫 리터럴, 0과 default, 활성 분기가 없는 수신을 처리한다. 정수 상수 범위와 sequence<boolean> 특수화를 수정한다.

두 C++ 매핑에서 양 엔디언과 XCDR1·2의 기본값과 비활성 분기, 잘린 입력을 검사한다. Python CLI에서 별칭을 포함한 상수의 경계와 실패 시 이전 출력 보존을 확인한다.

[직전 실패](https://github.com/ryudegel/dds-xtypes/actions/runs/52533774151) 이후 검증은 GitHub Actions의 idlgen 성공 후 umaa-vendors 순서로 진행한다. XSD 보류, 전체 CI 제외. 결과는 사용자 확인 예정.
