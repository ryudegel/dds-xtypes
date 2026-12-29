# DCR-816 · UMAA XML 표준 대조

같은 IDL에서 만든 XML도 문서 루트, 파일 분할, 이름 표기와 선언 누락을 구별해야 한다. OMG DDS-XTypes 1.3 §7.3.2와 Annex A를 기본으로 고정하고 RTI 자료와 별도로 검사한다.

AUVSI 6.0 실험 서비스 포함 594개 IDL의 토픽 문자열 397개를 기준으로 한다. 이전 생성기는 상수 선언을 생략했다. RTI 자료의 dds 루트, 스키마 힌트, copyC 지시문, 괄호가 있는 union 레이블은 독립적으로 처리한다. XML 파일의 텍스트 일치는 판정 기준에 넣지 않는다.

기준 커밋은 c5789450b5ba525f671e0607338e5b731e87a475이다. DDS-CDR Core 508825bf 고정. GitHub Actions의 XTypes UMAA model에서 검증하며 결과는 대기 중이다.
