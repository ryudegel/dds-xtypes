# R0.34 XML 정수 상수 연결 및 설치 경계

## 2026-12-10 — XML 정수 상수 연결 및 설치 경계 체크포인트
- WIP 기준 `4b55f050aa5a94462bfe3f603b0077f63c5a7e8e`. DDS-XTypes 1.3 §7.3.2.1.3, §7.3.2.3–.4, §7.3.2.7.1 및 Annex A에 따라 전역·모듈·구조체 정수 상수를 소스 순서대로 평가한다. 문자열·시퀀스·배열·맵 경계, enum 값 및 정수 union 레이블에 같은 평가기를 사용한다. 정수 별칭 상수는 허용하고 상수마다 타입 노드를 만들지 않는다. 유한 경계는 양의 uint32 범위를 검사하며 컬렉션의 리터럴 `-1`은 무한 경계를 표현한다.
- XML 정적 라이브러리 설치 export와 LibXml2 의존성 검색을 추가했다. Traditional·Modern 설치 소비자에 공개 헤더별 독립 번역 단위와 결합 XML 소비자 검사를 추가했다. 실제 설치 및 전체 회귀의 결과는 별도 검증 체크포인트에 기록한다.
- 컴파일 입력 168개와 실제 변경된 6개 Git blob은 `docs/reviews/R0_34_XML_CONSTANTS_INSTALL_SOURCE_GIT_BLOBS.txt`에서 확인할 수 있다. 기존 캐시는 없었으며, 초기 집중 컴파일에서 테스트 코드가 임시 TypeRef에서 spec을 조회하던 오류를 수정했다. GCC 14.2 Release 집중 CTest 3/3 PASS. Clang 19.1.7 Debug ASan/UBSan 집중 CTest 3/3 PASS. LSan은 스레드 attach errno 1로 시작할 수 없어 누수 검사 결과는 얻지 못했다. `docs/reviews/R0_34_XML_CONSTANTS_INSTALL.md` 참조.
- Stage 6 OPEN. 아직 정확한 DDS Core Traditional/Modern ABI, TypeObject 팩터리, generic ANY 및 일부 가져온 타입의 원본 메타데이터와 XML 규격 전체 범위를 닫지 않았다. Windows·벤더·독립 리뷰 증거는 대기 중이다.

## 계약과 현재 범위

- 문서, 파일 및 포함 파일이 하나의 ScopeRegistry와 정수 평가 작업 한도를 공유한다. 상수는 참조 시점 전에 선언되어야 하며 구조체 내부의 상수는 레코드 멤버로 노출되지 않는다. 구문 오류, 타입 충돌, 범위 초과 또는 잘못된 경계가 있으면 해당 로드 결과를 게시하지 않는다.
- 지원되는 XML 정수 표현식으로 primitive 정수 상수와 해당 타입의 별칭, 산술·시프트·양의 비트 연산, 한정 이름을 처리한다. 부동소수점·문자·문자열·Boolean 상수, 일반 IDL 승격, 음수 비트 연산, 모든 enum 피연산자, 문자 union 레이블 및 전체 XML 스키마 검증은 남아 있다. Boolean 및 enum union 선택자는 기존 처리 경로를 유지한다.
- XML 패키지는 명시적인 프런트엔드 opt-in이다. 바인딩을 사용하려면 기존 설치 패키지도 명시적으로 선택한다. 공통 TypeArena 및 LibXml2 프런트엔드 경계를 사용한다. 설치 헤더 확인은 preview의 경로 및 실제 사용을 확인하며, 2012 ISO PSM의 모든 템플릿·위임자 선언 또는 DDS IDL ABI 일치를 입증하지 않는다.

## 집중 검증

CMake 3.31.6, Ninja 1.12.1, LibXml2 2.9.14. 두 빌드 모두 `XTYPES_BUILD_TESTS=ON`, `XTYPES_TEST_MODULES=all`, `XTYPES_ENABLE_XML_FRONTEND=ON`, `XTYPES_ENABLE_TRADITIONAL_PREVIEW=ON`, `XTYPES_ENABLE_PSM2012_PREVIEW=ON`으로 구성했다. `cmake --build <build> --target xml_type_source_test integer_expression_test scoped_integer_constants_test -j2` 및 `ctest --test-dir <build> -L xml_frontend --output-on-failure`를 실행했다. Clang에는 `-g0 -fsanitize=address,undefined -fno-omit-frame-pointer` 및 `ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1`을 적용했다.

| 로그 | SHA256 |
|---|---|
| GCC 집중 CTest | a6adc8d82ce24cebdaacd9e49775322cb02f3ab824ac184d045780abc464bc3d |
| Clang 집중 CTest, ASan/UBSan | 1880fbfc4362689b09866f6ea1efa367cc6f7f09548ea3e1b9fbebfaa01cde53 |
| Clang LSan, 실행 환경 진단 | 1a782e8650f969098fe0b19276c181ddb8a1f6995df369ebbd92413ec2997fd2 |

규범 근거는 [DDS-XTypes 1.3](https://www.omg.org/spec/DDS-XTypes/1.3/PDF), ISO 공개 경로 기준은 [DDS-PSM-Cxx 1.0 §2.2](https://www.omg.org/spec/DDS-PSM-Cxx/1.0/PDF)와 [기존 아카이브 감사](R0_34_PSM2012_REFERENCE.md)에 기록했다.
