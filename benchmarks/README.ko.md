# 응용 프로그램의 XTypes 호출 시간

GitHub Actions의 네 가지 빌드·CTest 구성과 Shapes가 모두 통과하면 Ubuntu Release에서 별도 실행한다. 실행 요약과 application-latency-linux 아티팩트의 CSV에 결과가 남는다. revisions.txt에 프로젝트와 Core 커밋, CPU, 컴파일러 정보를 기록한다.

FINAL Telemetry의 int32 id, int64 ticks, boolean active를 순서대로 사용한다. XCDR1과 XCDR2 little endian bare payload를 정적 구조체와 DynamicTypeSupport로 처리한다. 측정 전후에 두 경로의 바이트 일치와 복원된 세 값을 확인한다.

| phase | 1회 작업 |
|---|---|
| set_3_fields | 구조체 대입 또는 미리 만든 selector로 NativeData::write 3회. 세 필드 합계 |
| serialize | 준비한 샘플을 벡터에 직렬화 |
| deserialize | 준비한 바이트를 기존 수신 샘플에 정확히 역직렬화 |
| round_trip | 필드 입력부터 역직렬화까지 한 루프에서 측정 |

예열과 본 측정 모두 256개 샘플에 각각 독립적인 OperationBudget을 준비한다. 한 샘플의 round_trip에서는 입력부터 역직렬화까지 같은 예산을 사용한다. 실패하면 버전, API, 측정 단계, 묶음 번호, 샘플 번호와 남은 steps, items, depth, bytes를 로그에 기록하고 종료한다.

타입 생성, 샘플 준비와 작업 예산 초기화 시간은 제외한다. 내부 복사, 예산 차감, API 내부 할당은 포함한다. 256회씩 4묶음을 예열한 후 101묶음을 steady_clock으로 측정한다. mean_ns는 샘플당 평균 나노초, batch_p50_ns 등은 각 묶음의 샘플당 평균 분포다. 개별 요청의 최악 지연은 알 수 없다. samples_per_s는 초당 처리 건수다.

공유 러너의 작은 고정형 샘플 기준이다. 네트워크 전송과 DDS 미들웨어 큐는 제외한다. 가변 길이·대용량 데이터 및 실제 배포 장비의 B32 성능 판정은 별도로 진행한다.
