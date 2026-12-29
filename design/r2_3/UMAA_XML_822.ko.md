# DCR-822 · 397개 토픽 원본 RTI XML 상호운용

자체 생성기와 파서가 동일하게 잘못 구현된 경우를 검출해야 한다. 기본 16방향에 분리 OMG, 생성 RTI, 원본 RTI 각각의 XML 관련 7방향을 추가한다.

RTI 공개 저장소 rticommunity/rticonnextdds-usecases-umaa ecb923646e7f3fe569b773c3946444e793d8a8be의 datamodel/umaa/xml_flat을 CI에서만 읽는다. 원본 파일을 변환하지 않는다. 각 입력에 최소·전체 표본, XCDR1·2 및 LE·BE, IDL과 두 정적 매핑 간 교차 복원, 재직렬화, 키와 타입 메타데이터를 검사한다. profiles_xml로 실행한다. matrix.csv와 xml-profiles.csv를 구별한다. 실제 Connext 실행 및 네트워크 통신 시험은 별도이다.

기준 커밋은 c5789450b5ba525f671e0607338e5b731e87a475이다. DDS-CDR Core 508825bf 고정. GitHub Actions의 XTypes UMAA model에서 검증하며 결과는 대기 중이다.
