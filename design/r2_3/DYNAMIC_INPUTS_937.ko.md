# DCR-937 동적 타입 생성 경로 조사

비교 기준은 [#102](https://github.com/ryudegel/dds-xtypes/actions/runs/52927729536) 0f646127과 DCR-936 66a0d90a이다. #102 양쪽 benchmark 로그의 드라이버 키는 miss, compiled SHA는 0f646127이었다.

| 대상 | 입력과 실제 생성 경로 |
| --- | --- |
| #102 benchmarks/vendors/umaa_profile.py | Python으로 원본 include를 해석하고 선택한 4개 보고서의 선언을 다시 출력해 Telemetry.idl에 합쳤다. 원본 파일 트리를 벤더마다 직접 읽지 않았다. |
| #102 benchmarks/binding_access.cpp | 공통 파일을 읽어 ClosedSource와 내부 TypeParser를 주입했다. Traditional은 create_type_w_document_from, Modern은 load_type_from_document, 외부 구현은 load_named_document 후 변환했다. 같은 결과 타입을 데이터 연산에도 썼다. |
| DCR-936 SMART 데이터 연산 | load_public은 BENCH_UMAA에서 roots.tsv가 지정한 원본과 include를 다시 연다. Traditional은 create_type_w_uri → build, Modern은 TypeProvider::load_type을 사용한다. 원본 실패 시 중단한다. 일반 샘플은 Telemetry.idl, Shape 및 별도 컬렉션은 Extra.idl을 사용한다. |
| DCR-936 idl_to_type | 공통 결합 IDL로 준비 1회와 측정 11회를 수행한다. 원본 재로딩은 시간 밖이다. Fast DDS와 Cyclone DDS의 load_peer는 SMART Traditional로 공통 입력을 읽고 모델을 make_type 또는 cyclone_build에 넘긴다. 변환 시간도 포함하므로 외부 제품의 독립 IDL 파서 순위로 쓰지 않는다. |
| benchmarks/application_latency.cpp, schema.hpp | 내장 Telemetry IDL을 준비 시 한 번 해석한다. 이전 내부 load_document에서 공개 create_type_w_document와 build로 변경했다. 이후 네이티브 모델을 조회한다. |
| tests/umaa/dynamic.cpp, matrix.hpp, original_wire.py | 원본 IDL URI 및 RTI XML 문서로 타입을 별도 생성한다. #48은 397개에 대해 양방향 XCDR1·2, 바이트 순서, 키, 기술자를 확인했다. 생성한 OMG XML의 flat/split XSD 단계는 생략됐다. |
| tests/umaa/perf.cpp (A09) | 내부 TypeParser의 일괄 load_document와 개별 load_uri, ExternalTypeLoading::named를 계측한다. 공개 API 전체 호출 비용으로 해석하지 않는다. |
| tests/interop/omg_shapes_test.cpp 및 설치본 소비자 | Shapes는 URI 목록 조회와 이름 지정 빌더를 사용한다. 설치본 XML 소비자는 URI와 문서, 이름 선택과 오류를 검사한다. public import #2에서 두 OS의 IDL·XML 각 397건 성공. |
| 단위·바인딩·CDR·발견 시험 | 직접 구성한 모델, 빌더, TypeObject 또는 외부에서 받은 타입으로 데이터와 코덱 동작을 검증하는 시험이 있다. 파서 경유 증거 없이 원본 입력 검증으로 집계하지 않는다. 정적 코드 생성과 오프라인 바이너리 재실행도 별도다. |

## 재현 및 판독

Standard request 로그의 PATH 행은 두 리비전의 파일별 직접 참조와 줄 번호다. tools/verification/audit_dynamic_sources.py는 Git 트리에서 시험·벤치·어댑터·생성 도구 등을 경로로 선별한다. TOTAL은 중복 가능한 표식별 파일 수다. 간접 호출과 직접 표식 없음도 명시한다. 정적 검색만으로 분기 실행이나 파싱 성공을 판정할 수 없다.

신규 감사 스크립트는 driver_cache.native_inputs의 제외 목록에 없으므로 이전 드라이버 키와 달라진다. OS별 Standard 16쌍, 최대 10,000회 설정이다. 각 benchmark 로그에서 compiled SHA와 실행 커밋을 대조한다. SDK와 생성기 등은 기존 검증 캐시를 허용한다. #102와 측정 횟수 및 생성 경로가 달라 절대 시간 변화 전체를 제품 개선으로 해석하지 않는다.
