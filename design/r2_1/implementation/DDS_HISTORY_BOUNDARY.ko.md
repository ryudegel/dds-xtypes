# R2.1 XTypes / DDS Core 표본 소유권 경계

기준 76c5b43005c62eec6b6fa27840028c1e6d52a93c. 2026-12-13 사용자 지시 반영. 설계 명시이며 제품 구현이나 ABI 승인, 표준 적합성 검증이 아니다. 기존 [복합 DAT](COMPOSITE_DATA_DETAIL.ko.md), [TypeSupport 경계](TYPE_SUPPORT_BOUNDARIES.ko.md), [Wire Plan](WIRE_PLAN_BOUNDARIES.ko.md)에 우선 적용한다. DDS-XTypes 1.3 기준 유지. DDSI-RTPS 2.5 §8.2.1 및 DDS 1.4 §2.2.3.18–19, §2.2.5.3 참조.

## 책임과 소유권

| 책임 | XTypes | DDS Core |
|---|---|---|
| TypeArena, TypeRef, DynamicType, TypeObject, 타입 lookup/evidence | 타입 메타데이터 | participant/endpoint lifecycle 및 실제 통신 |
| DynamicData | 단일 객체의 값 표현, 기본값, 멤버/복합 값 접근 | 필요시 객체/버퍼 풀과 표본 소유권 통합 |
| CDR, size, key, conversion | 타입 기반 연산, 기존 dds-cdr 호출 | 전송/수신 버퍼 할당과 캐시 admission |
| DAT StorageState, typed block, allocator, staging | 한 객체 값 및 임시 작업 예산, 중첩 멤버 loan, rollback | DDS history/instance/loan QoS 및 자원 정책 |
| HistoryCache, CacheChange, SampleInfo, instance state, read/take | 없음 | 단일 소유 권위 |
| KEEP_LAST/KEEP_ALL, RESOURCE_LIMITS, reliable retransmission, durability | 없음 | 단일 소유 권위 |

XTypes에 topic/instance별 표본 저장소, 송수신 큐, 독립 HistoryCache, DSS 공유메모리 저장소, 중복 payload 보관을 추가하지 않는다. DAT 내부 record/slot은 하나의 값 객체의 구조이며 DDS InstanceHandle/CacheChange가 아니다. DAT의 local byte/work/depth/loan quota는 단일 연산/객체 안전을 위한 것으로 DDS RESOURCE_LIMITS QoS의 재구현이 아니다. Core가 제공하는 allocator/buffer/pin 연결은 추후 실제 ABI 계약에 따라 확정하며, 별도 전체 표본 복제를 기본 동작으로 강제하지 않는다.

```mermaid
sequenceDiagram
    participant A as Application DynamicData
    participant W as DDS DataWriter
    participant X as XTypes / dds-cdr
    participant H as DDS Writer HistoryCache
    participant T as RTPS
    A->>W: write(sample)
    W->>H: reserve candidate / buffer under DDS QoS
    W->>X: size / serialize / key (caller buffer)
    X-->>W: result and length
    alt success and DDS admission
        W->>H: publish CacheChange
        H->>T: send / retransmit
    else failure
        W->>H: abort candidate; no history publication
    end
```

```mermaid
sequenceDiagram
    participant T as RTPS
    participant H as DDS Reader HistoryCache
    participant R as DDS DataReader
    participant X as XTypes / dds-cdr
    participant A as Application
    T->>H: receive CacheChange / DDS admission
    A->>R: read / take
    R->>H: select and pin sample
    R->>X: deserialize / convert if required
    X-->>R: decoded object or error
    R-->>A: sample and SampleInfo / reader loan
    A->>R: return_loan (if applicable)
    R->>H: release according to DDS ownership
```

위 수신은 serialized-cache/lazy decode 후보를 설명한 것이다. 표준은 이 특정 내부 표현이나 decode 시점을 강제하지 않는다. 실제 Core는 eager decode, native object 또는 serialized payload 저장 등 선택할 수 있다. 오류 시 admission/read 상태 변경 정책, buffer alignment/extent, caller-provided memory, pin lifetime, thread-safety, CRT allocator ABI, sample/info loan 및 zero-copy 조건은 S05 제품 통합 계약에서 확정한다. XTypes는 오류를 반환하고 자신이 소유한 후보를 정리하며 DDS history 상태를 직접 변경하지 않는다.

## Loan 구분

DynamicData의 loan_value/return_loaned_value(공개 매핑은 S05 검토 대상)는 한 객체 내부 복합 멤버의 접근 수명이다. DDS DataReader의 return_loan은 reader가 대여한 표본과 SampleInfo의 수명이다. 서로 대체하거나 하나의 global loan manager를 만들지 않는다. Reader가 loan한 데이터의 내부 뷰가 외부 소유 메모리를 참조하는 경우 Core pin/소유권 계약이 필요하다. 해당 계약이 없는 경우 zero-copy 또는 독립 생존을 약속하지 않는다.

## 설계 추적 및 검증 계획

- 기존 DAT typed slices, allocator, stage, bound access 재사용. 별도 데이터베이스 및 history 모듈 생성 금지.
- SUP_STATIC/SUP_DYNAMIC은 caller-owned buffer 및 필요한 개별 객체를 대상으로 size/serialize/deserialize/key 연산을 제공한다. DDS_COMPOSE가 등록 및 Core 호출 경계와 오류 매핑을 담당한다. 실제 public signature는 기존 PSM/ABI 검토 후 확정한다.
- 추후 독립 DAT 검증과 별개로 DDS integration에서 송수신 history 단일 소유권, QoS admission, serialization failure rollback, read/take/return_loan lifetime, 대용량 복사/할당 횟수를 검증한다. 본 커밋에서는 컴파일/시험/CI 실행하지 않는다.
