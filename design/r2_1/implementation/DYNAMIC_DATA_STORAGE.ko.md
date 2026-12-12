# Native DynamicData 저장·대여·staging 설계

R2.1 DAT 그룹의 R2-03, F01/F09를 다룬다. [이력](../IMPLEMENTATION_HISTORY.ko.md)의 ScalarSample·StructureScalarSample과 기존 TypeView를 보존한다. S05 공개 ABI 및 S08 공개 매핑은 보류한다.

| 경계 | 기존 제품 | 새 구현 경계 |
| --- | --- | --- |
| 스키마 | StructureSlotLayout, 배열/가변 index, union selector | 같은 TypeRef snapshot에 바인딩한다. DAT가 표본 값과 실제 주소를 소유한다. |
| 값 | Boolean/Int32 structure 필드 및 optional·Unknown | primitive collection은 형식별 연속 block, compound value만 instance ID를 가진다. |
| 대여 | StructureScalarSample::Loan의 epoch와 storage 수명 | 새 owner에 move-only LoanLease. 기존 preview 호환 수명은 보존한다. |
| staging | 기존 단순 field 변경 | 같은 owner account의 allocator와 StagedWrite. old/pin/candidate allocation을 모두 청구한다. |

```mermaid
classDiagram
    class NativeData
    class ValueLayout
    class ValueStorage
    class LoanLease
    class StagedWrite
    class StorageByteBudget
    NativeData *-- ValueStorage : current
    NativeData --> ValueLayout : immutable TypeRef and slots
    LoanLease --> ValueStorage : pin and owner epoch
    StagedWrite *-- ValueStorage : candidate at revision
    ValueStorage --> StorageByteBudget : same owner account
```

```mermaid
sequenceDiagram
    participant R as Root owner
    participant S as StagedWrite
    participant B as Shared storage byte budget
    R->>S: prepare with owner and expected revision
    S->>B: reserve payload bytes before allocation
    alt cap or allocation failure or abort
        S-->>B: refund after failure or actual deallocation
        R->>R: retain old state and leases
    else candidate complete
        S->>R: check revision and lease conflicts
        alt stale or conflicting loan
            R->>S: discard candidate
        else commit
            R->>R: no-throw swap and advance revision
            Note over R,B: Old pins keep old bytes charged
        end
    end
```

- 실제 allocator payload 청구는 capacity를 포함한다. snapshot metadata와 플랫폼 allocator overhead는 값 상한과 별도다. 예산은 RSS 보장과 구분한다.
- 예약 성공 후 실제 allocate가 실패하면 반환한다. 성공한 allocation은 release·deallocate가 끝난 후 반환한다. 변경 후보가 독립 cap을 만들지 않는다. account 변경은 동기화한다. 표본 mutation 호출은 호출자가 직렬화한다.
- loan 상태 idle → active → returned/revoked. wrong owner, stale revision, double return, parent의 이른 반환은 precondition이다. root 폐기는 접근 권한의 폐기이며 pin은 실제 메모리 수명을 책임진다. old pin이 교체된 저장을 보유하면 청구가 유지된다.
- read lookup은 allocator나 새 토큰을 요구하지 않는다. append/map insert intent는 staging에서 검증하고 실패·취소·clear에 회수한다. Boolean은 형식별 저장과 명시 변환, Float128은 canonical 비트와 저장 표현을 분리한다.
- 구현 순서는 공유 byte 상한 및 bounded storage 소비자, typed block, 새 owner/lease와 stage다. 컴파일·모듈별 시험·통합시험은 승인 범위 전체 구현 뒤 진행한다.
