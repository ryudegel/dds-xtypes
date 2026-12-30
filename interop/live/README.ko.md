# B31 · 실제 DDS 피어 간 데이터 확인

이 프로젝트는 릴리스 검증 전용이며 제품 설치와 기존 벤더 성능 비교에 포함되지 않는다. 동일한 [Reading.idl](Reading.idl)에서 양쪽 코드를 독립적으로 생성한다. SMART 쪽은 Fast DDS의 전송과 발견을 이용하고 사용자 데이터의 직렬화 및 역직렬화는 SMART Modern C++ 생성 코드와 고정 Core가 처리한다. 반대쪽은 각 벤더의 기본 IDL 생성 결과를 쓴다. 제품이 DDS 네트워크 스택을 자체 제공한다는 의미는 없다.

## 범위

| 피어 | 프로그램과 생성기 | XCDR1 | XCDR2 |
|---|---|---|---|
| Fast DDS | Fast DDS-Gen, 벤더 전용 프로세스 | 양방향 | 양방향 |
| Cyclone DDS | idlc, C 구현 | 양방향 | 양방향 |
| OpenDDS | v3.34.0 고정 이미지, OpenDDS 타입 지원 | 양방향 | 양방향 |
| RTI Connext | [기존 실행 보류](../../VENDOR_REFERENCES.md) | 미실행 | 미실행 |

키 없는 FINAL 구조체 한 종류와 RELIABLE, VOLATILE을 사용한다. 각 방향은 고유한 도메인과 토픽을 사용하며 두 프로세스가 모두 실제 매칭을 확인한다. 송신자는 메시지 전송 및 확인 응답을 검사한다. 수신자는 유효한 표본에서 음수, 부호 없는 정수 및 길이 제한 문자열을 확인한다. SMART 어댑터에서 실제 캡슐화 식별자와 지정한 표현을 대조한다. 실행에 실패하거나 어느 한쪽의 성공 기록이 빠지면 해당 방향은 통과하지 않는다.

## 실행 및 결과

[검증 워크플로](../../.github/workflows/xtypes-r23-verification.yml)에서 main, suite=live와 해당 HEAD의 전체 source_sha를 사용한다. DCR-905의 최초 자동 실행은 기존 선행 작업의 34회차 성공으로 한정한다. [실행 정의](../../.github/workflows/xtypes-live-job.yml)에 Core, SDK, 생성기 버전과 빌드 절차가 있다. 빌드한 제품은 설치하지 않는다. OpenDDS 컨테이너에는 시험용 디렉터리만 연결하고 실행 시 호스트 네트워크에서 테스트 피어와 통신한다.

- `revisions.txt`에서 실제 소스와 사용한 SDK, 생성기, 이미지, IDL 해시를 확인한다.
- `build-live/provider.xml`은 제공자 교체 중의 수명 시험 결과다.
- `live-results/directions.csv`는 송수신 방향, 요청 표현, QoS, 반환 코드 및 판정을 기록한다. 토픽 이름으로 두 원본 로그를 연결한다. 최대 12개 방향이며 미실행 벤더는 성공에 넣지 않는다.

이 표본은 동일 타입명과 동일 구조에서 데이터의 전달을 확인한다. 원격 SMART TypeObject 광고, 타입 진화 및 비호환 정책, 여러 호스트 간 전송, RTI와의 통신 및 전체 표준 적합성은 별도 근거가 필요하다. [Shapes 625방향](../../tests/interop/README.ko.md)과 [B28~B30 검증 기록](../../design/r2_3/VERIFICATION_904.ko.md)은 각기 다른 범위의 증거다.

## DCR-907 · B31 완료 및 연동 제약

사용자 결정으로 B31을 완료했다. #85·#86에서 정식 12건 중 각각 8건이 통과했고 4건이 실패했다. 두 실행의 실패 판정과 기존 시험 조건을 유지한다. [원인 분석 및 적용 범위](../../design/r2_3/B31_INTEROP_907.ko.md)와 [정식·진단 결과 CSV](../../design/r2_3/B31_EVIDENCE_907.csv)에 초기 표본 유실과 OpenDDS 패딩 누락 근거를 기록했다.

## DCR-906 · #85 원인 분리

[실행 #85](https://github.com/ryudegel/dds-xtypes/actions/runs/52857303102)에서 SMART → Cyclone은 매칭 후 두 버전 모두 표본 수신 시간이 초과됐다. OpenDDS → SMART는 두 버전 모두 수신 코덱 또는 표현 검사에서 실패했다. SEDP의 오류 메시지는 OpenDDS가 성공적으로 수신한 경우에도 관측됐다.

`live-diagnose`는 기존 12건을 실행한 후 36개 진단 대조군을 별도 실행한다. 결과는 각각 `live-results/directions.csv`와 `contrasts/contrasts.csv`에 남긴다. 대조군의 성공은 본 시험 실패를 덮어쓰지 않는다. 수신 측의 보조 역직렬화는 독립 객체에만 실행하며 판정과 반환값에 사용하지 않는다.

- Cyclone 수신은 같은 Fast DDS 전송에서 SMART와 Fast DDS-Gen 송신을 바꾼다. 즉시 송신 두 번, 수신자 매칭 표시를 기다리는 경우, 표시 이후 1.2초를 더 두는 경우를 각각 구분한다. 지연은 진단 전용이다. 최초 DATA, HEARTBEAT, ACKNACK과 실제 애플리케이션 수신 기록을 대조한다.
- OpenDDS 송신은 두 수신 코덱에 문자열 8·9·10·11자를 각각 전송한다. 첫 4바이트와 전체 길이, 원본 본문의 정확 소진 및 재직렬화 일치 여부를 확인한다. OpenDDS → Cyclone과 Cyclone → SMART도 교차 확인한다.
- 임시 Linux 러너에서 시험용 루프백 RTPS 패킷만 관찰한다. 도메인 101~136에서 시험 필드가 일치하는 Reading 표본의 길이와 바이트를 `contrasts/loopback.csv`에 남기고 원본 캡처는 폐기한다.
