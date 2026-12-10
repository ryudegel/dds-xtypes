# R0.34 Complete TypeObject 가져오기 프리뷰

## 계약

[공식 DDS-XTypes 1.3](https://www.omg.org/spec/DDS-XTypes/1.3/PDF)의 §7.5.2.2.8 (인쇄 p181), §§7.3.4.1, 7.3.4.6.1–.3 및 [Annex B IDL](https://www.omg.org/spec/DDS-XTypes/20190301/dds-xtypes_typeobject.idl)을 대조했다. Conventional C++ preview의 팩터리는 디코딩된 Complete 별칭, 구조체, 기본형 판별자 공용체를 받아 기존 빌더를 생성한다. 원시형, 짧거나 긴 좁은·넓은 문자열, 일반 시퀀스·배열·맵, 직접 Complete 해시 참조를 한 TypeArena에서 검증한다. 입력 도중 오류가 발생하면 결과를 게시하지 않는다. 호출자 입력과 이미 게시된 스냅샷은 빌더 편집의 영향을 받지 않는다.

워크 예산, 중첩 깊이, 범위, 예약 비트, 이름 문법, 구조체 상속 충돌, 키·선택성, 지원하는 TryConstruct 조합과 공용체 레이블을 검사한다. 공용체의 IDL long 레이블은 도메인에 직접 표현 가능한 범위만 받아들이며, 부호 없는 도메인에 음수의 비트 패턴을 재해석하지 않는다. 해시 의존성은 호출자가 일치 여부를 확인한 디코딩 저장소를 사용한다. 미해결 의존성과 직접 순환 참조는 거부한다. 입력 별칭·구조체·공용체에 원본 주석 데이터가 있는 경우, 현재 표현 범위 밖인 주석을 생략하는 대신 가져오기를 거부한다.

DDS Core 생성 IDL 타입/ABI, 완전한 Annex B DTO, 열거 및 비트 자료형, 모든 적용 주석·기본값, 완전한 컬렉션 TypeObject, SCC, Minimal, CDR 인코딩·디코딩, 해시 및 TypeLookup은 남아 있다. 원본 IDL 선언의 provenance를 합성하지 않는다. CDR 코드나 종속성을 새로 추가하지 않았다. 기존 MIT 라이선스 브랜치 `465a1db1800869249ad7a7a0b8fae80d394e8c0a`의 `include/smartdds/xtypes/TypeObject.hpp`와 `tests/test_golden_typeobject.cpp`도 확인했다. 레거시 자체 XCDR2 계층이나 코드는 가져오지 않았다.

## 실행한 검증

- `XTYPES_TEST_MODULES=type_object`, `XTYPES_BUILD_TESTS=ON`, `XTYPES_ENABLE_TRADITIONAL_PREVIEW=ON`. GCC 14.2 Release 및 Clang 19.1.7 Debug의 독립 CMake/Ninja 구성에서 `type_object_import_test`, `traditional_public_consumer`와 두 헤더 검증 타깃을 빌드했다.
- `ctest --test-dir <build> -R 'type_object|traditional_public_consumer' --output-on-failure`는 GCC와 Clang 각각 3/3 통과했다. Clang은 `-fsanitize=address,undefined -fno-omit-frame-pointer`, `ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1`로 실행했다. LSan은 이전 및 이번 환경 재시도에서 스레드 attach 권한 오류를 확인했다.
- 테스트는 동일 해시 의존성의 노드 재사용, 상속, 플래그, 문자열·시퀀스·배열·맵 경계, 레이블 정렬·중복·도메인, 설정 누락·직접 순환·예산 초과 및 이후 정상 호출, 공개 팩터리 복사와 nil 반환을 확인한다. 초기 테스트 데이터에서 키의 필수 MU 비트를 바로잡았다.
- GCC CTest 로그 SHA256 `ed0d8b6915c0908f27b8270ebf0171854e1235f3ad63b3d6890bb1cfa51ef6bd`, Clang CTest 로그 SHA256 `4ea92813c24123cd0d0283945fe90024d427f294f1ba5422de256453b49ac4bc`. [빌드 입력 170개](R0_34_TYPE_OBJECT_IMPORT_SOURCE_GIT_BLOBS.txt). 이전 XML 체크포인트의 전체 또는 설치 결과를 이 변경에 적용하지 않는다.
