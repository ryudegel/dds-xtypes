# DCR-823 · UMAA 397개 토픽 전용 OMG 1.3 스키마 검증

실행 52529099140에서 117,512건의 상호운용 검사가 통과했으나 XSD 다운로드 HTTP 404로 적합성 검사가 실행되지 않았다. 기존 로그로는 두 URL 중 어느 요청에서 실패했는지 식별할 수 없다. 공식 배포 자료의 실제 의존성을 확인해 필요한 파일만 확보하고 schema_only에서 C++ 빌드 없이 전체 토픽을 재생성해 검증한다.

- 기준 커밋 84cb59164775684c8b1b51e3d0a253f5a78c3ad6. DDS-XTypes 1.3 §7.3.2, Annex A, OMG ptc/19-03-25를 적용한다.
- https://www.omg.org/spec/DDS-XTypes/1.3/ 의 20190301 배포본을 우선 사용한다. 독립 XSD와 ZIP을 구분하고 문서 번호 경로도 확인한다. 포함 파일이 필요할 때만 요청한다. 본문을 확보하지 못하면 동일 버전 공식 PDF Annex A에서 본문을 추출한다. 이름공간 없는 본문만 제공되면 Annex A의 types 진입점을 구성한다. 1.2 대체와 제약 완화는 허용하지 않는다.
- schema-source.txt에 URL, 실패 단계, 출처 및 해시를 기록하고 schema.sha256에 검증 입력 해시를 남긴다. 스키마 컴파일 실패 시 검증을 중단한다.
- 고정된 594개 IDL에서 선택한 397개 토픽 각각에 --flatten과 --preserve-includes를 적용한다. xsd.csv는 문서별, xsd-topics.csv는 토픽별 판정이다. 두 출력의 상수 선언 대조를 별도 집계한다.
- XTypes UMAA model의 schema_only를 선택한다. profiles_xml 전체 시험도 같은 검증기를 사용한다. GitHub Actions 결과 대기. 엔진과 Core는 변경하지 않는다.
