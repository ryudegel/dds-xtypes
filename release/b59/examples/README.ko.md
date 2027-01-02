# DDS XTypes C++17 예제

SDK의 `include`와 `lib`를 그대로 사용하는 두 프로그램이다. 네트워크와 외부 XML 라이브러리가 필요 없다. 압축을 푼 **SDK 최상위 디렉터리**에서 아래 명령을 실행한다.

| 프로그램 | 원본 입력 | 확인할 동작 |
|---|---|---|
| [traditional_idl](traditional_idl.cpp) | [Reading.idl](Reading.idl) | Traditional API로 `Demo::Reading`을 만들고 XCDR1과 XCDR2로 각각 직렬화한다. 새 수신 샘플로 역직렬화해 `rpm`이 1500인지 확인한다. |
| [modern_xml](modern_xml.cpp) | [Reading.xml](Reading.xml) | Modern API로 같은 타입을 읽고 `clone()`으로 이전 샘플을 보관한다. 현재 값을 1800으로 바꾼 뒤 이전 값이 1500인지 확인한다. |

## 빠른 실행

- Linux에서는 `sh examples/run-linux.sh`로 동봉한 프로그램을 실행합니다. 실행 권한을 보존하지 않는 압축 도구를 사용했다면 먼저 `chmod +x bin/traditional_idl bin/modern_xml`을 실행하세요. `sh examples/run-linux.sh --build`는 GCC로 다시 빌드해 실행합니다.
- Windows PowerShell에서는 `.\examples\run-windows.cmd`가 MSVC x64 환경을 찾아 두 프로그램을 빌드하고 실행합니다. Visual Studio 2022 C++ 빌드 도구와 Windows SDK가 필요합니다. 빌드된 프로그램은 `build-msvc`에 있습니다.

## CMake 3.21 이상

Linux에서는 GCC와 C++17 표준 라이브러리, Windows에서는 Visual Studio 2022의 x64 C++ 빌드 도구를 사용한다. Windows는 x64 Native Tools 명령 프롬프트에서 첫 명령 끝에 `-G "Visual Studio 17 2022" -A x64`를 추가한다.

```sh
cmake -S examples -B build-examples -DCMAKE_BUILD_TYPE=Release
cmake --build build-examples --config Release
ctest --test-dir build-examples -C Release --output-on-failure
```

두 시험이 통과하면 `100% tests passed`가 표시된다. 예제를 별도 위치로 복사했다면 첫 명령의 소스 경로를 변경하고 `-DDDS_XTYPES_ROOT="/path/to/sdk"`를 추가한다. 컴파일러 또는 SDK를 변경하면 새 빌드 디렉터리를 사용한다.

### Linux에서 직접 실행

```sh
./build-examples/traditional_idl examples/Reading.idl
./build-examples/modern_xml examples/Reading.xml
```

### Windows에서 직접 실행

```powershell
.\build-examples\Release\traditional_idl.exe examples\Reading.idl
.\build-examples\Release\modern_xml.exe examples\Reading.xml
```

CMake가 실행 파일 옆에 `dds_xtypes.dll`을 복사한다. MSVC 런타임은 Release 기본값인 `/MD`를 사용한다.

## CMake 없이 Linux에서 빌드

```sh
mkdir -p build-examples
g++ -std=c++17 -O3 -DNDEBUG -Iinclude examples/traditional_idl.cpp -Llib -ldds_xtypes -Wl,-rpath,'$ORIGIN/../lib' -o build-examples/traditional_idl
g++ -std=c++17 -O3 -DNDEBUG -Iinclude examples/modern_xml.cpp -Llib -ldds_xtypes -Wl,-rpath,'$ORIGIN/../lib' -o build-examples/modern_xml
```

위의 Linux 실행 명령으로 결과를 확인한다. 실행 시 `lib/libdds_xtypes.so.2`가 필요하다.

## 예상 출력

```text
XCDR1 rpm=1500 PASS
XCDR2 rpm=1500 PASS
XML rpm=1500 -> 1800 PASS
```

`DynamicCodec`은 SDK 확장이다. 예제는 리틀 엔디언으로 캡슐화 헤더 없이 XCDR 본문만 처리한다. 생성한 데이터는 프로세스 안에서 검증한다. XML 예제는 내장 타입 리더를 사용하며 XSD 검증은 수행하지 않는다.

입력 파일을 바꿔 보려면 `Demo::Reading` 타입과 32비트 부호 있는 정수 멤버 `rpm`을 유지한다. 프로그램은 입력 인수가 없을 때 2, 로딩 또는 값 검증이 실패하면 1, 성공하면 0을 반환한다.
