# DCR-820 · RTI XML 선택 프로필

벤더별 문서 외피를 기본 파서에서 암묵적으로 수용하면 오류 구분이 어렵다. --profile rti 및 XmlProfile::Rti에서만 dds 문서와 copyC를 허용한다.

기존 생성자와 --xml 기본값은 OMG를 유지한다. dds 안의 단일 types만 읽는다. xsi 힌트는 역참조하지 않고 copyC는 실행하지 않는다. DTD와 네트워크 로딩 금지를 유지한다. DDS 엔티티 설정과 QoS는 범위 밖이다.

기준 커밋은 c5789450b5ba525f671e0607338e5b731e87a475이다. DDS-CDR Core 508825bf 고정. GitHub Actions의 XTypes UMAA model에서 검증하며 결과는 대기 중이다.
