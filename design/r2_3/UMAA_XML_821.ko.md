# DCR-821 · 공식 XML 스키마 판정

자체 파서로 읽어 들이는 시험만으로 스키마 적합성을 확인할 수 없다. Actions에서 OMG 20190301 XSD 두 파일로 OMG 단일·분리 출력을 검사한다.

https://www.omg.org/spec/DDS-XTypes/1.3/ 에 명시된 정의 스키마와 nonamespace 의존성을 사용한다. XSD는 검증 작업에서만 내려받고 해시를 기록한다. 로컬 의존성으로 검증하며 스키마 수정 없이 실패를 보고한다. xsd.csv와 상수 목록 대조는 송수신 결과와 분리한다.

기준 커밋은 c5789450b5ba525f671e0607338e5b731e87a475이다. DDS-CDR Core 508825bf 고정. GitHub Actions의 XTypes UMAA model에서 검증하며 결과는 대기 중이다.
