# DCR-812 · XML 입력으로 독립 DynamicType 생성

기존 시험에는 XML 파서가 링크되지 않았다. UMAA XML 모드에서 LibXml2와 XmlParserBackend를 사용한다.

Python이 내보낸 문서를 읽고 create_type_w_document_from에 전체 타입명을 전달한다. include가 전개된 단독 문서에 추가 외부 참조를 허용하지 않는다. 기존 XML 파서의 유효성 검사와 비활성 빌드 옵션을 유지한다.
