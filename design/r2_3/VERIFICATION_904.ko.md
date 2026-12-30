# B28~B30 실행 기록 · DCR-904

[GitHub Actions #84](https://github.com/ryudegel/dds-xtypes/actions/runs/52850562311)의 대상은 XTypes `4c7cbcdd70e5deedae3a2fc4b2abb7fdebd88e3b`, Core `508825bf92277186a66655f4fc8790d3aca422ed`다. 2026-12-31에 각 작업의 결과와 산출물을 대조했다. [#83의 원인과 재검증 기준](RELEASE_CHECKS_903.ko.md)을 유지했다.

## B28 빌드 및 설치

| OS | 단일 아카이브 | 본체 시험 | 이동한 설치본의 외부 프로그램 | 설치 목록 | 작업 |
|---|---|---:|---:|---:|---|
| Ubuntu 24.04 | ON | 168/168 | 2/2 | 184개 | [로그](https://github.com/ryudegel/dds-xtypes/actions/runs/52850562311/job/163606974714) |
| Ubuntu 24.04 | OFF | 168/168 | 2/2 | 150개 | [로그](https://github.com/ryudegel/dds-xtypes/actions/runs/52850562311/job/163606974681) |
| Windows 2022 | ON | 168/168 | 2/2 | 184개 | [로그](https://github.com/ryudegel/dds-xtypes/actions/runs/52850562311/job/163606974830) |
| Windows 2022 | OFF | 168/168 | 2/2 | 150개 | [로그](https://github.com/ryudegel/dds-xtypes/actions/runs/52850562311/job/163606974728) |

네 구성의 `revisions.txt`, `installed.sha256`과 CTest JUnit을 확인했다. C++17 Release 구성·컴파일·링크·설치 후 공백 경로로 이동한 SDK를 별도 CMake 프로젝트에서 사용할 수 있었다. ON의 헤더·생성기 172개, OFF의 135개는 양 OS에서 경로가 같았다. 각 파일에 대해 원본의 LF와 CRLF 바이트열로 계산한 SHA-256이 각각 Linux와 Windows 목록의 값과 일치했다. OS별 라이브러리와 CMake 설정 파일은 이 동일성 판단에서 제외했다.

## B29 단위 시험과 독립성

네 구성의 고유 본체 시험 이름은 동일한 168개이며 각 구성의 실패와 건너뜀은 0이다. 각 구성에는 모듈 계약 29개가 포함된다. #83의 `module_inventory`와 `native_final_aggregate_codec_test`가 모두 통과했다. OFF의 단일 매핑 전용 설치에서 Traditional 2개, Modern 3개 공개 API 프로그램이 각 OS에서 통과했다. 타입 생성의 두 매핑 시험은 본체에 포함됐다. 별도 idlgen 작업은 선택되지 않았다.

## B30 통합과 메모리

- 본체에서 구성별 통합 라벨 10개를 확인했다. [독립 Linux 메모리 검사](https://github.com/ryudegel/dds-xtypes/actions/runs/52850562311/job/163620013400)에서 대여 수명, 단계적 쓰기, optional 복합형, 고정 스칼라, FINAL 수신, 대용량 octet, 매칭 수신이 7/7 통과했다. ASan과 UBSan을 사용했으며 누수 검사도 켰다.
- 네 구성과 별도 메모리 실행의 로그에서 각각 대용량 24조합을 확인했다. 최대 저장소 과금은 10,487,640바이트다. 프로세스 전체 메모리나 모든 타입의 상한으로 해석하지 않는다.
- 추가로 [P1-09 동시 조회 시험](../../binding_internal_tests/provider_lifetime.cpp)을 작성했다. 기존 공급자의 호출을 멈춘 채 새 공급자로 교체하고, 새 문서·URI 조회가 새 스냅샷을 참조하는지 확인한다. 기존 공급자가 진행 중인 조회를 마치고 해제되는지도 확인한다. GCC 14.2 최적화 및 ASan·UBSan 빌드에서 각 64회 통과했다. 이 추가 시험은 #84 집계에 포함되지 않으며 로컬 누수 검사는 제외했다.

## 이후 단계

B28~B30은 위 실행 범위에서 IMPLEMENTED로 기록한다. 독립 리뷰 승인과 제품 출시는 별도 판정이다. [Shapes](https://github.com/ryudegel/dds-xtypes/actions/runs/52850562311/job/163621451462)의 625방향은 MATCH 323, UNMARKED 300, REVIEW 2, ERROR 0이다. 기존 REVIEW 두 방향을 유지한다. [응용 지연](https://github.com/ryudegel/dds-xtypes/actions/runs/52850562311/job/163622111429)은 프로세스 내 시험이다. #84에 벤더 속도 비교와 네트워크 피어 검증은 포함되지 않았다.

B31에서 실제 매칭과 양방향 수신값을 확인한다. B32 후보 실측 및 B33 독립 검토 전까지 제품 출시는 보류한다. B06, B18, AR-008 및 009b의 범위는 유지한다.
