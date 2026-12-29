# DCR-818 · XML 의존 파일 출력

평탄화만으로는 분리된 IDL의 의존 경로를 검증할 수 없다. --xml --flatten을 기본으로 두고 --preserve-includes로 단일 진입 파일의 의존 트리를 생성한다.

활성 전처리 분기 및 원본 행을 추적한다. 출력 디렉터리 아래에 공통 경로 기준으로 의존 파일을 배치한다. 최상위 typeLibrary의 moduleElements에는 Annex A의 include2를 사용한다. RTI 모드는 include를 사용한다. 파일 단위 include가 대상이며 모듈 내부 텍스트 삽입 형태의 임의 전처리는 보장하지 않는다.

기준 커밋은 c5789450b5ba525f671e0607338e5b731e87a475이다. DDS-CDR Core 508825bf 고정. GitHub Actions의 XTypes UMAA model에서 검증하며 결과는 대기 중이다.
