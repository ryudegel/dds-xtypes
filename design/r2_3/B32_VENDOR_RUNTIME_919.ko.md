# B32 · 한 번 빌드한 벤더 시험 실행 파일로 조건 바꾸기

2026-12-31 · DCR-918, DCR-919

## GitHub Actions

XTypes R2.3 verification의 `suite`에서 실행 범위를 선택한다.

| suite | 작업 |
|---|---|
| vendor-builds | Linux와 Windows의 빌드, 파일 확인, 캐시와 아티팩트 저장만 수행 |
| umaa-vendors | Linux 비교 |
| windows-vendors | Windows 비교 |
| both-vendors | 두 운영체제에서 각각 비교 |
| release-vendors | 두 운영체제의 전체 80쌍 비교 및 기존 릴리스 메모리 검증 |

개발 비교는 `bench_profile`에서 quick 8쌍, standard 16쌍, extended 40쌍, release 80쌍을 선택한다. `bench_trials`가 비어 있으면 선택한 프로필의 기본값을 쓴다. 직접 입력한 값은 프로필보다 우선한다. 한 쌍은 동일 러너에서 기준본과 후보를 각각 한 번 측정하는 단위다. 기본은 기존 release다.

예를 들어 `both-vendors`, `quick`, `bench_trials` 3으로 지정하고 `bench_args`에 다음 한 줄을 넣는다.

```text
--type Record128,Block64 --mode both --input 2000 --get 500 --serialize 4000 --deserialize 3000 --create 600 --size 512:serialize=2500
```

두 OS에서 3쌍씩 실행한다. Record128은 512바이트이므로 직렬화 2,500회, Block64는 직렬화 4,000회다. 나머지 요청 횟수는 해당 연산을 지원하는 각 구현에 똑같이 적용한다. `bench_args`에 `--trials 3`을 넣을 때는 `bench_trials`를 비운다. 중복, 음수, 미등록 타입, 지원하지 않는 옵션은 빌드 전에 거부한다. UI 값은 셸 코드로 실행하지 않는다.

## 이미 빌드한 프로그램 실행

해당 커밋의 저장소 루트에서 아래 명령을 실행한다. Python은 반복 순서와 입력을 관리하고 시간은 각 C++ 시험 코드가 측정한다. 벤더별 생성 코드의 동일한 타입 이름과 서로 다른 매핑을 격리하기 위해 실행 파일은 분리했다. 빌드된 실행 파일은 모든 프로필이 공유한다.

```bash
python tools/verification/vendor_bench.py --list-types
python tools/verification/vendor_bench.py --profile standard --type Telemetry --size 13:serialize=7000 --size 17:serialize=5000 --dry-run
python tools/verification/vendor_bench.py --profile quick --trials 3 --mode dynamic --type TrackData37 --calls 500 --create 25 --size 824:deserialize=200
python tools/verification/vendor_bench.py --mode static --type Record128,Block64 --input 1000 --serialize 4000 --deserialize 2000 --trials 8
python tools/verification/vendor_bench.py --profile release
```

- `--mode static|dynamic|both` 기본은 both다. dynamic에는 기존 생성 필드 및 본문 시험의 해당 경로도 포함된다. 동적 단독에서는 바이트 대조와 크기 확인에 필요한 본문만 미리 만들고 정적 시간을 재지 않는다.
- `--type` 또는 `--types`로 쉼표 목록이나 반복 옵션을 쓴다. 생략하면 해당 모드의 전체 타입이다. PositionData는 정적 전용이다. TrackData는 이력 0·1·10·37·100 전체, TrackData37 또는 TrackData-37은 이력 37만 선택한다. 객체 생성은 이력을 채우기 전이므로 84바이트의 빈 이력을 기준으로 한다.
- `--trials`는 1~1,000쌍이다. 정적 8회 순환과 동적 4회 순서를 유지한다. 8의 배수가 아니면 측정 순서가 완전히 균형을 이루지 않을 수 있다.
- `--calls`는 공통 호출 수다. `--input` 또는 `--set`은 필드 입력, `--get`은 생성 필드 조회, `--serialize`는 직렬화, `--deserialize`는 역직렬화, `--create`는 동적 객체 생성 횟수다. 필드 조회는 기존 Record 계열, GnssFix, Imu6, Battery12에 적용한다. 연산별 범위는 1~100,000,000회다. 너무 작은 값에서 시계 분해능 때문에 측정값이 0이면 오류로 처리한다.
- `--size 1-512=1000`은 양 끝을 포함한 본문 바이트 구간이다. `--size 512:serialize=400`은 그중 한 연산에만 적용한다. 연산 이름은 set, get, serialize, deserialize, create다. 동일 연산끼리 겹치는 규칙은 거부한다. 우선순위는 크기별 연산, 크기별 공통, 연산별, 공통 호출 수, 기존 크기 공식 순이다.
- 크기는 캡슐화 헤더를 제외한 XCDR 본문이다. 버전별 크기를 따로 확인한다. 버전 구분이 없는 연산은 두 버전의 해당 호출 횟수 중 큰 값을 쓴다. 타입 생성 11회, 기술자 등록 1회, 예열, P50·P99 201회, Linux 할당 진단과 별도 Block64 접근 검사는 기존 조건을 유지한다. GitHub Linux에서 정적 Block64를 선택한 경우에만 별도 접근 검사를 실행한다.
- 로컬 실행마다 새 `benchmark-results` 하위 폴더를 만든다. `--output`으로 새 폴더를 지정할 수 있다. `vendor-plan.txt` 열 순서는 타입, XCDR, 본문 바이트, 입력, 조회, 직렬화, 역직렬화, 객체 생성이다. 적용 가능한 연산의 실측 횟수는 CSV에서 대조한다.

## 결과와 검증 범위

기본 release 80쌍, 전체 타입과 두 경로, 원래의 호출 수 공식이 모두 유지된 경우에만 기존 404건 채점과 정밀도 검증을 수행한다. 공식 릴리스 판단에는 GitHub의 release-vendors 결과를 사용한다. 사용자 지정 시험은 개발용으로 분리한다. 정적 원본 CSV 뒤에 입력·직렬화·역직렬화 호출 수를 각각 기록한다. 양쪽의 행 누락, 허용된 미지원 범위, 실제 횟수, 본문 일치, 진단 수를 검사한다. OS별 CSV에 기준본과 후보의 중앙값, 중앙절대편차, 벤더별 차이와 10% 또는 10ns 이내 유사 판정을 남긴다. 회차 수가 다른 결과를 합산하지 않는다.

## 산출물과 재사용

두 OS마다 외부 SDK, 생성기, 외부 정적 실행 파일 2개와 SMART 기준본·후보 실행 파일 6개를 검증해 별도로 캐시한다. Linux 할당 계측 모듈과 Windows의 실행에 필요한 DLL도 포함한다. SMART 캐시는 동일 커밋, 기준본, Core, 환경과 SDK·생성기 파일 목록, 통합 IDL이 일치할 때 사용한다. 프로필, 타입, 횟수는 빌드 키에 포함하지 않는다. 파일이 누락되거나 검증에 실패하면 다시 빌드한다. 측정값은 재사용하지 않는다.

`vendor-builds`는 저장소 Actions의 `vendor-build-Linux`, `vendor-build-Windows` 아티팩트에 압축 파일과 SHA-256, 빌드 기록을 남긴다. 보존 요청은 90일이며 캐시와 별개다. 빌드가 성공한 동일 커밋의 깨끗한 작업 사본에서 해시를 확인하고 OS에 맞는 tar.gz를 루트에 푼다. 통합 Telemetry.idl이 작업 사본의 원본을 대체하므로 개발 중인 체크아웃과 분리한다. Linux는 vendor-install/lib와 lib64를 LD_LIBRARY_PATH에, Windows는 vendor-install/bin과 vcpkg/bin을 PATH에 추가한다. 같은 아키텍처와 호환 실행 환경이 필요하다. 설치 경로가 달라진 SDK를 새 빌드에 사용할 때는 별도 검증이 필요하다.

#91에는 실행 파일을 업로드하거나 캐시에 넣는 단계가 없다. 이번 시험 도구는 호출 계획을 읽도록 변경하므로 최초 빌드가 필요하다. 제품 API와 벤더 버전은 유지한다.
