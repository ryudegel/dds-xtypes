# T0 가변 컬렉션 표본 주소 계약

원격 부모 f081588bf61af94b4f7b594f312bbce0415bbda9, tree 6fd6d83865cdeabdbb355f56e215d6fc623fd9aa. 35d80d3 전체 archive와 최신 22개 Git blob으로 원격 tree를 정확히 복원했다. dds-cdr 고정 f9363e7a68124da5746da2ca1a2cc6383116c353, tree 028ae8708ec419a7d86abb8ddbf868245cb9cb1e 전체 원본을 확인했다.

TypeView의 VariableCollectionIndexLayout은 기존 TypeRef의 alias와 불변 snapshot을 사용한다. 저장소가 제공한 현재 표본 길이와 선언 bound, 호출자 cap을 대조한다. SampleIndex는 선언 MemberId/MemberIndex 및 SlotIndex와 고정 배열 FlatIndex와 다른 타입이다. 문자열은 모델의 Char8/Char16 단위, sequence와 map은 원소/엔트리 수를 사용한다. sequence/string에는 성장 가능한 내부 0-based 위치를 제공한다. map의 순회 순서와 신규 키 선택은 값 저장소 계약이다. 원소 수에 비례하는 할당이 없으며 잘못된 종류, 한도 및 alias 순회 실패는 객체를 발행하지 않는다. 축소·성장 시 새 크기 또는 epoch 반영, map key identity, public MemberId, loan 및 실제 값/PSM 오류 매핑은 후속 계약이다.

근거는 DDS-XTypes 1.3 formal/2020-02-04 §7.5.2.11.1 및 .13의 표본 주소와 쓰기, 인쇄 205–206 및 208–209쪽이다. PSM에서 MemberId를 만드는 방식이나 map 순회 순서를 정하지 않았다. 최신 사용자 제공 Codex 리뷰 c0cac45는 설계 근거이며 본 배치의 실행 증거는 아래 로그다.

Linux GCC 14.2 Release 및 Clang 19.1.7 Debug ASan/UBSan (detect_leaks=0), CMake 3.31.6/Ninja 1.11.1, C++17 extensions OFF. 각 빌드에서 TypeView 독립 헤더를 컴파일한 뒤 type_view_test, type_view_isolated_consumer, module_type_view_dependencies 3/3을 통과했다. 전체 내부 의존성 inventory 스크립트가 통과했다. 같은 후보에서 Complete Sequence import → TypeGraphDraft → TypeView 표본 주소 연결 CTest 1/1을 각 도구 체인에서 실행했다. 한도·최대 인덱스·alias/metadata/foreign snapshot·map 위치 대체 방지 및 실패 후 재시도를 검증했다. 환경별 기존 OBJ는 소스 위치/구성이 달라 재사용하지 않았다.

현재 107개 전체 회귀, 별도 설치, CDR wire, LeakSanitizer, Windows, vendor, UMAA, 성능, 독립 구현 리뷰는 이번 배치에서 실행하지 않았다. T0 OPEN, T1 미착수. 다음은 저장소 의존 sample-index/value/loan, Unknown 기본값 초기화 및 native/import publication failure, 실제 draft DAG다. 이후 확보된 T0 계약으로 T1 scalar/struct를 시작하고 T2/T3/T4의 독립 안정 계약을 계속 검증한다. 로컬에서 계정 한도 수치를 조회할 수 없었다.

검증 로그 SHA256

fe1cb03cc419f910eb599cb84029a0a92bf4d74d084d1460c979e4fe7a8459d4  ../evidence/t0-address-gcc.log
2884aba5636a94b6829cc007c8f1e98d9b3d47f360bde89c36bde9061fa72ed3  ../evidence/t0-address-clang.log
