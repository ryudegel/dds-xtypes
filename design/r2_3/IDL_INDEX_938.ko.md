# DCR-938 · IDL 파일 경로 인덱스

UMAA 6.0 EXP의 한 파일에 여러 선언이 있어 타입명으로 파일명을 추정할 수 없다. 헤더 `dds/xtypes/frontend/IdlTypeIndex.hpp`의 인덱스가 전체 한정 타입명에서 절대 경로를 찾는다. 타입 생성과 include 해석은 기존 API가 담당한다. 토픽 별칭이나 단축 이름으로 검색하지 않는다.

```cpp
namespace f = dds::xtypes::frontend;
namespace t = dds::xtypes::traditional;
f::IdlTypeIndex index;
if (!index.set_root_directory(root)) throw std::runtime_error("index");
const std::string name = "UMAA::MM::BaseType::MissionPlanTypeTaskPlansSetElement";
auto path = index.find_file(name);
if (!path) throw std::runtime_error("unknown type");
f::ScopedIdlImport source(root);
auto builder = t::DynamicTypeBuilderFactory::create_type_w_uri(
    f::file_url(*path), name, {f::file_url(root)});
if (!builder || !builder->build()) throw std::runtime_error("import");
```

- 최초 등록 시 일반 .idl 파일을 순회한다. 심볼릭 링크는 건너뛴다. 기존 Files, Guards 및 IdlLexer를 사용한다. 파일마다 독립적으로 가드를 처리하며 include를 따라가지 않는다.
- 이름별로 파일 번호를 저장한다. 경로는 파일당 한 번만 보관한다. 조회는 평균 O(1) 해시 검색과 문자열 및 경로 복사로 구성된다. 조회 중 파일 접근은 없다.
- 중복 전체 이름, 읽기 실패, 잘못된 가드 등으로 등록에 실패하면 이전 결과를 유지한다. 파일 변경 후 재등록해야 한다. 등록 중에는 외부 동기화가 필요하다.
- 모듈 범위의 명명된 선언과 typedef가 대상이다. 일반 전처리, 다른 파일에서 열린 모듈 문맥, 인라인 typedef 정의 및 전체 문법 검증은 지원 범위 밖이다. 전방 선언은 제외한다. 경로 조회 성공만으로 유효한 타입임을 보장하지 않는다.

## DCR-939 추가 계약

기존 IdlLexer에서 모듈 또는 전역 범위의 `@` 다음 토큰이 `annotation`인 선언도 수집한다.
두 토큰 사이의 주석과 공백은 허용한다. 적용식 `@Note(...)`와 선언 본문의 매개변수는 독립 타입으로 등록하지 않는다.
다른 타입과 같은 중복 이름 검사와 실패 시 이전 인덱스 보존 규칙을 적용한다.
`umaa_index_edges`는 `M::Note`의 파일을 조회한 뒤 그 경로를 공개 URI API에 전달하여 선언 이름과 TK_ANNOTATION을 확인한다.
[검증 기록과 범위](DYNAMIC_DATA_939.ko.md)를 참고한다.

## 로컬 검증

2026-12-31 기준 XTypes ebda5b8f + 이번 변경, dds-cdr b683fa33, Linux x86-64 Xeon Platinum 8573C, GCC 14.2 C++17, DDS_CDR_PORTABLE_ONLY=1. 로컬에서 g++로 직접 빌드했다. 측정 실행 파일은 -O2 -DNDEBUG, 기존 라이브러리 객체는 -O1이다. CMake 대상 및 설치 경로는 이 환경에서 실행하지 않았다.

원본 ZIP SHA-256 15e71e24df4663e8b4891c461f0e37823bce5087f0b5d5a52667f3c25cb56d08. 파이썬으로 별도 추출한 594개 파일의 선언과 경로를 비교한 뒤 반환된 파일마다 create_type_w_uri 및 build를 호출했다. 구조체 605, 열거형 97, 유니온 17, 별칭 139 모두 경로·타입명·종류 일치. 중복, 재등록 실패 시 이전 상태 보존, 주석, 문자열, 배열 별칭, 전방 선언, 모듈별 동명 및 미등록 이름 시험 통과.

| 항목 | 결과 |
|---|---:|
| 첫 생성 (OS 파일 캐시 유지) | 24.274 ms |
| 이후 30회 생성 중앙값 / p95 | 21.270 / 25.799 ms |
| 새 인덱스 힙 유지 / 생성 중 최대 증가 | 490614 / 508367 bytes |
| 858개 타입 조회 중앙값 / p95 | 163.522 / 208.647 ns |

생성은 매회 빈 객체를 사용한다. 메모리는 별도 실행 파일에서 일반 C++ new/new[] 요청량의 순증가를 계측했다. 할당자 오버헤드, 정렬 전용 할당, 스택, OS 파일 캐시 및 RSS는 포함하지 않는다. 조회는 타입당 1,000회씩 11묶음의 회당 평균 중 중앙값을 구하고, 그 858개 값의 분포를 집계했다. 경로 값 반환과 길이 확인을 포함하며 파싱·타입 생성은 제외했다.

## 재현

기존 XTYPES_TEST_UMAA 구성에서 아래 대상을 명시적으로 빌드한다. ROOT는 압축 해제한 UMAA 폴더의 상위 디렉터리다. 원본과 상세 CSV는 저장소에 배포하지 않는다.

```sh
cmake --build "$BUILD" --target umaa_index umaa_index_edges umaa_index_build umaa_index_heap
python3 tests/umaa/idl_index_manifest.py "$ROOT" > expected.txt
"$BUILD/umaa_index" "$ROOT" < expected.txt > results.csv
"$BUILD/umaa_index_edges" "$BUILD/new-index-fixture"
"$BUILD/umaa_index_build" "$ROOT"
"$BUILD/umaa_index_heap" "$ROOT"
```
