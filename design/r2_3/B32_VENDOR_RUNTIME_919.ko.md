# B32 · 한 번 빌드한 벤더 시험 실행 파일로 조건 바꾸기

2026-12-31 · DCR-918~920

## GitHub Actions

XTypes R2.3 verification의 `suite`에서 실행 범위를 선택한다.

| suite | 작업 |
|---|---|
| vendor-builds | Linux와 Windows의 빌드, 파일 확인, 캐시와 아티팩트 저장만 수행 |
| umaa-vendors | Linux 비교 |
| windows-vendors | Windows 비교 |
| both-vendors | 두 운영체제에서 각각 비교 |
| release-vendors | 두 운영체제의 전체 80쌍 비교 및 기존 릴리스 메모리 검증 |

개발 비교는 `bench_profile`에서 quick 8쌍, standard 16쌍, extended 40쌍, release 80쌍을 선택한다. `bench_trials`가 비어 있으면 선택한 프로필의 기본값을 쓴다. 직접 입력한 값은 프로필보다 우선한다. `--repeat`는 `--trials`와 같은 뜻이다. 한 쌍은 동일 러너에서 기준본과 후보를 각각 한 번 측정하는 단위다. 기본은 기존 release다.

예를 들어 `both-vendors`, `quick`, `bench_trials` 3으로 지정하고 `bench_args`에 다음 한 줄을 넣는다.

```text
--type Record128,Block64 --mode both --input 2000 --get 500 --serialize 4000 --deserialize 3000 --create 600 --size 512:serialize=2500
```

두 OS에서 3쌍씩 실행한다. Record128은 512바이트이므로 직렬화 2,500회, Block64는 직렬화 4,000회다. 나머지 요청 횟수는 해당 연산을 지원하는 각 구현에 똑같이 적용한다. `bench_args`에 `--trials 3`을 넣을 때는 `bench_trials`를 비운다. 중복, 음수, 미등록 타입, 지원하지 않는 옵션은 빌드 전에 거부한다. UI 값은 셸 코드로 실행하지 않는다.

## 저장한 빌드로 바로 실행

신뢰할 수 있는 저장소에서 받은 운영체제별 빌드 ZIP을 `--bundle`로 지정한다. 같은 ZIP을 다른 인자로 다시 쓸 수 있다. GitHub Actions의 `bench_args`에는 로컬 경로를 넣지 않는다. Actions는 저장소 캐시 검증을 거친다.

```bash
python tools/verification/vendor_bench.py --bundle vendor-build-Linux.zip --profile quick --mode both --type Imu6,Shape2Final --repeat 3 --size 24=1000 --type-calls Imu6:deserialize=500
python tools/verification/vendor_bench.py --bundle vendor-build-Windows.zip --mode dynamic --type Record128 --repeat 2 --create 300 --input 1000 --serialize 2000 --deserialize 1500
```

첫 명령은 같은 24바이트 타입 두 개를 3쌍 측정한다. Imu6의 역직렬화에는 회차당 500회를 적용하고 Shape2Final에는 1,000회를 적용한다. `--dry-run`을 추가하면 파일을 실행하지 않고 지원 경로별 계획을 출력한다. `per_trial`은 한 회차의 각 구현, `per_side`는 기준본 또는 후보 한쪽의 합계, `both_sides`는 두 쪽의 합계다. 예열·진단은 별도로 수행한다. 미지원 구현은 결과에서 구분한다.

`--bundle`은 GitHub ZIP, 압축 파일과 같은 위치의 `.sha256`을 갖춘 `vendor-build-Linux.tar.gz` 또는 `vendor-build-Windows.tar.gz`, 이 파일들이 있는 폴더, 압축을 풀어 해시 목록을 보관한 폴더를 받는다. 임시 위치에서 목록과 실행 파일, 통합 IDL, 리비전을 대조한다. 원본 소스와 ZIP은 변경하지 않는다. 벤더 라이브러리 경로는 시험 자식 프로세스에만 적용한다. 실제 빌드 정보는 산출물의 `vendor-build-revisions.txt`에 남는다. 체크섬만으로 배포자 신원은 확인할 수 없으므로 출처가 확인된 빌드를 사용한다. OS·x64 아키텍처·시스템 런타임의 호환은 필요하다.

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
- `--size 1-512=1000`은 양 끝을 포함한 본문 바이트 구간이다. `--size 512:serialize=400`은 그중 한 연산에만 적용한다. 연산 이름은 set, get, serialize, deserialize, create다. 동일 연산끼리 겹치는 규칙은 거부한다. 같은 크기의 서로 다른 타입은 `--type-calls Imu6:serialize=500` 또는 `--type-calls Record128=2000`처럼 명시한다. 우선순위는 타입별 연산, 타입별 공통, 크기별 연산, 크기별 공통, 연산별, 공통 호출 수, 기존 크기 공식 순이다. TrackData의 공통 객체 생성 수는 `--type-calls TrackData:create=300`으로 지정한다. 이력 길이가 0보다 큰 개별 표본에는 생성 횟수를 직접 설정할 수 없다.
- 크기는 캡슐화 헤더를 제외한 XCDR 본문이다. 버전별 크기를 따로 확인한다. 버전 구분이 없는 연산은 두 버전의 해당 호출 횟수 중 큰 값을 쓴다. 타입 생성 11회, 기술자 등록 1회, 예열, P50·P99 201회, Linux 할당 진단과 별도 Block64 접근 검사는 기존 조건을 유지한다. GitHub Linux에서 정적 Block64를 선택한 경우에만 별도 접근 검사를 실행한다.
- 로컬 실행마다 새 `benchmark-results` 하위 폴더를 만든다. `--output`으로 새 폴더를 지정할 수 있다. `vendor-plan.txt` 열 순서는 타입, XCDR, 본문 바이트, 입력, 조회, 직렬화, 역직렬화, 객체 생성이다. 적용 가능한 연산의 실측 횟수는 CSV에서 대조한다.

## 결과와 검증 범위

기본 release 80쌍, 전체 타입과 두 경로, 원래의 호출 수 공식이 모두 유지된 경우에만 기존 404건 채점과 정밀도 검증을 수행한다. 공식 릴리스 판단에는 GitHub의 release-vendors 결과를 사용한다. 사용자 지정 시험은 개발용으로 분리한다. 정적 원본 CSV 뒤에 입력·직렬화·역직렬화 호출 수를 각각 기록한다. 양쪽의 행 누락, 허용된 미지원 범위, 실제 횟수, 본문 일치, 진단 수를 검사한다. OS별 CSV에 기준본과 후보의 중앙값, 중앙절대편차, 벤더별 차이와 10% 또는 10ns 이내 유사 판정을 남긴다. 회차 수가 다른 결과를 합산하지 않는다.

## 산출물과 재사용

두 OS마다 외부 SDK, 생성기, 외부 정적 실행 파일 2개와 SMART 기준본·후보 실행 파일 6개를 검증해 별도로 캐시한다. Linux 할당 계측 모듈과 Windows의 실행에 필요한 DLL도 포함한다. SMART 캐시는 네이티브 빌드 입력, 기준본, Core, 환경과 SDK·생성기 파일 목록, 통합 IDL이 일치할 때 사용한다. 실행기·보고 도구의 명시한 파일, Markdown, 진행·변경대장만 달라졌다면 네이티브 입력은 같다. C++·생성기·빌드 구성·워크플로 변경은 반영한다. e2164a62에서 빌드한 산출물은 해당 리비전의 네이티브 입력과 일치할 때만 기존 키를 조회한다. 재사용 시 빌드 리비전과 실행 리비전을 구분한다. 프로필, 타입, 횟수는 빌드 키에 포함하지 않는다. 파일이 누락되거나 검증에 실패하면 다시 빌드한다. 측정값은 재사용하지 않는다.

`vendor-builds`는 저장소 Actions의 `vendor-build-Linux`, `vendor-build-Windows` 아티팩트에 압축 파일과 SHA-256, 빌드 기록을 남긴다. 보존 요청은 90일이며 캐시와 별개다. 내려받은 파일은 위의 `--bundle` 예제로 사용한다.

#91에는 실행 파일을 업로드하거나 캐시에 넣는 단계가 없다. DCR-918은 호출 계획을 읽도록 네이티브 시험 코드를 한 번 변경했다. DCR-920은 그 빌드의 형식을 유지한다. 제품 API와 벤더 버전은 유지한다.


## DCR-920 확인 범위

Linux에서 기존 SMART 실행 파일로 7가지 로컬 조합을 확인했다. 29종 전체와 TrackData 이력 일부, 크기가 24바이트로 같은 두 타입, 한글·공백 경로, 할당 진단을 포함한다. 외부 벤더 실행 파일은 대역으로 처리하고 해당 벤더의 수치는 검증 대상에서 제외했다. 저장 형식은 기존 내보내기 도구로 만든 시험용 ZIP을 사용했다. 기존 80쌍 합성 자료의 Release 보고서를 다시 생성해 404개 판정과 정밀도 결과를 대조했다. 이 검증은 실제 Windows·외부 벤더 성능 측정을 대신하지 않는다.
