# DDS XTypes R2.4

**v2.4.0** · [배포 구성과 체크섬](design/r2_4/B60.ko.md) · [릴리스 노트](release/b60/RELEASE-NOTES.ko.md) · [개발 현황](DEVELOPMENT_STATUS.md)

OMG DDS XTypes 1.3을 기준으로 Traditional 및 Modern C++17 API를 제공한다. DynamicType·DynamicData, 원본 IDL과 내장 XML 리더, XCDR1·XCDR2의 지원 범위는 아래 문서에서 확인할 수 있다.

- [사용자 매뉴얼](docs/manual/XTypes-User-R2.4.ko.html) · [개발자 매뉴얼](docs/manual/XTypes-Developer-R2.4.ko.html) · [공개 API](docs/manual/API.ko.html) · [실행 예제](release/b59/examples/README.ko.md) · [IDL 생성기](tools/codegen/README.ko.md)
- Windows DLL·LIB 및 Linux SO와 [공개 헤더 21개](product/public-headers.txt)를 사용한다. SDK는 순수 C++17 DDS CDR을 사용하며 외부 XML 라이브러리를 요구하지 않는다.
- [B58 시험 베이스라인](design/r2_4/B58.ko.md) · B56 전체 회귀, B57 벤더 비교, [B59 Windows·Linux 예제 검증](design/r2_4/B59.ko.md) 통과. Bitset 샘플 와이어 전송은 지원하지 않는다.

## SDK 빌드

저장소 루트에서 별도로 준비한 DDS CDR 소스 디렉터리 `_core`의 커밋이 `cc73df350accb257f7ae67bb81c49b812f474cde`인지 확인한다. CMake와 Python 3, C++17 컴파일러가 필요하다.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_STANDARD=17 -DDDS_CDR_PORTABLE_ONLY=ON -DXTYPES_DDS_CDR_SOURCE_DIR=_core -DXTYPES_BUILD_SINGLE_PRODUCT_ARCHIVE=ON -DXTYPES_SHARED=ON -DXTYPES_BUILD_SDK=ON -DXTYPES_ENABLE_XML_FRONTEND=ON -DXTYPES_ENABLE_TRADITIONAL_PREVIEW=ON -DXTYPES_ENABLE_PSM2012_PREVIEW=ON
cmake --build build --config Release --target xtypes_sdk --parallel 2
cmake --install build --config Release --prefix stage --component shared_sdk
```

설치된 헤더와 라이브러리를 함께 사용한다. 배포용 ZIP의 검사 절차는 [패키지 검사](release/package.py)에 있다. SDK에는 두 구성요소의 고지 8개가 포함된다.

## License / 이용 조건

Copyright (c) 2026-2027 ryudegel. **ryudegel Proprietary License 1.0**.
Personal noncommercial study is permitted. Product integration, commercial
use and redistribution require separate written permission, subject to
the exceptions in [LICENSE](LICENSE). Prior grants remain intact.

개인 비상업 학습을 허용합니다. 제품 편입, 상업적 이용 및 재배포는
라이선스상 예외를 제외하고 사전 서면 허가가 필요합니다.
[한국어](LICENSE.ko.md) · [NOTICE](NOTICE) · [제3자 고지](THIRD_PARTY_NOTICES.md)

The [UMAA test archive](tests/umaa/fixtures/6.0-exp/) and its contents are excluded from the repository license. Its [separate terms](tests/umaa/fixtures/6.0-exp/LICENSE) accompany the original archive and must follow it to recipients.

## 개발 참고 자료

[아키텍처](ARCHITECTURE.md) · [R2.3 범위](design/r2_3/B27_DCR749.ko.md) · [기존 모듈 구성](cmake/XTypesModules.cmake) · [상호운용 제약](design/r2_3/B31_INTEROP_907.ko.md) · [현재 인계 기록](HANDOFF.md)
