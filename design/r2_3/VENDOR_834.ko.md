# DCR-834 · 중첩 데이터와 동일 길이 컬렉션 처리

필수 필드만 있는 구조체의 값 교체마다 하위 객체를 재구축할 필요가 없다.

Core의 기존 프레이밍과 검증을 거쳐 같은 길이의 구조체 배열·시퀀스와 작은 octet·float 배열을 갱신한다.

384개 스칼라, 문자열 2개, 8개 배열의 합계 256바이트 이내만 지역 후보를 쓴다. 긴 문자열은 할당될 수 있다. 크기 변경·공간 초과와 optional, mutable, union 등은 기존 경로를 쓴다. 실패를 성공으로 바꾸지 않는다.

기준 [DCR-832 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52541647832) 성공. GitHub Actions idlgen과 바인딩 시험 성공 후 umaa-vendors 비교. 결과 확인 전 성능 판정 보류.
