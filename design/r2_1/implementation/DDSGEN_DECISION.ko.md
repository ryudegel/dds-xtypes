# ddsgen — 독립 코드 생성 도구 설계 결정 (2026-12-13)

사용자 확정 명칭: **ddsgen**. smartddsgen, dds-idlgen은 이전 후보 명칭이며 신규 설계에서 사용하지 않는다. RTI rtiddsgen과 유사한 host 개발 도구 역할. 앞선 논의의 Python 기반 독립 도구 방향을 설계 후보로 채택한다. Python 실행 환경은 필요하지만 도구 자체의 C++ 컴파일이나 dds-xtypes 빌드/동적 링크를 전제하지 않는다. 정확한 Python 버전, 외부 패키지, CLI 옵션, 별도 저장소 생성은 미확정.

- XTypes runtime 관리 범위는 기존 M11 GEN을 제외한 11개 모듈. 기존 M01~M12 번호와 41개 계약 인벤토리는 이력 추적을 위해 유지한다. 41개 기존 계약은 최신 Python 설계의 실제 의존성 증거가 아니다. GEN C++ draft와 기존 PrimitiveCodecGenerator 소스는 역사 및 회귀 자료로 보존하고 확장하지 않는다.
- ddsgen은 개발 PC에서 IDL/XML을 분석하고 Traditional/Modern C++17 소스, 타입별 codec/traits 및 선택 TypeObject/registration metadata를 생성한다. Python 자체 parser/model/emitter가 가능하며 C++ runtime TypeParser/TypeArena/IR/SIZE/WirePlan의 재사용을 강제하지 않는다. 기존 공용 C++ wire rule helper를 GEN 때문에 추가하지 않는다.
- 생성 결과는 승인된 static runtime/dds-cdr API 및 DDS 등록 adapter 계약을 소비한다. 동적 코덱은 기존 runtime 설계대로 dds-cdr 호출. 동일 OMG 표준, IDL/XML fixture, 독립 canonical bytes/size/key 및 metadata parity로 정합성을 확인한다. 생성기와 동적 엔진의 내부 알고리즘 동일성은 요구하지 않는다.
- A04의 GEN→공통 IR 강제 의존 위험은 설계 방향 변경으로 해소 대상으로 전환. static/dynamic wire parity 및 공통 dds-cdr 소비 계약 검증은 여전히 OPEN. A05/A07/A08/A09/A10/A11/A12/A13/A14 및 S01–S16/G1–G7 상태 변경 없음. A15의 이전 C++ generator 상세 계약은 Python 상세 설계에 재매핑 필요. 이번 변경만으로 D1 통과 또는 표준 적합성을 주장하지 않는다.
- ddsgen 상세 설계·전체 아키텍처 정합성 검토는 유지, 구현 우선순위 최하위, 1차 runtime 독립 리뷰에서 도구 자체 제외, 별도 출시 전 리뷰/시험. 1차 runtime은 기존 또는 수작업 static fixture로 검증하며 Python/GEN 실행을 build/test 선행 조건으로 두지 않는다.
- 폐쇄망 배포를 고려해 표준 라이브러리 우선, 필요한 외부 패키지 오프라인 설치 가능성 검토. Python 프로젝트 신규 생성/구현 및 기존 소스 이동·삭제는 이번 범위 아님.

예시 CLI(미확정): `python -m ddsgen -language C++ -d output Sensor.idl`, `python -m ddsgen -language C++11 -d output Sensor.idl`.

다음 배치: 기존 GEN C++ 선언과 최신 Python 계획의 경계/인벤토리/다이어그램 갱신, runtime 11개 모듈 정합성 후속 감사. 현재 설계 문서만 변경, 컴파일/시험/CI 없음.
