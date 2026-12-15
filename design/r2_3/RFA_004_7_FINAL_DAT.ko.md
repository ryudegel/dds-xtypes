# RFA-004-7 DAT 최종 소스 감사 및 RFA-004 종료 인계 (2026-12-15)

기준 2f0c073470b6159842746c401640cce56e2d6b36, DCR-416 PENDING. 004-1~7 요청된 소스 구조 정리 범위 종료. 검증 완료가 아니다.

- RFA_004_7_FINAL_DAT_AUDIT.tsv: 10 HPP + 8 CPP 전부 실제 원격 원문 재조회 및 tree blob/byte/line/직접 include/책임 기록. 직접 project include 33개 모두 dynamic_data/foundation/model_ref/type_view manifest 경계 안. lexical audit only; 전체 473 historical method 후보의 AST/외부 caller/표준 의미 증명은 OPEN.
- NativeData: 단일 root/storage ID/revision/owner, LoanLease와 StagedWrite의 독립 권한/transaction. 공통 underlying helpers 재사용, 다른 authority 검증을 무근거 통합하지 않음. 외부 template closure/state HPP 유지.
- ValueLayout: immutable snapshot와 MemberId/node reverse index. layout ID와 storage ID는 별개 의미. WorkResource 누적 budget과 allocator live bytes도 분리 유지.
- TypedBlock/FixedScalarStorage: exact holder vector와 단일 scalar/default. 기존 bitmask predicate 공유, enum/char/Boolean bulk별 charge/copy 유지. BulkAccess의 작은 공통 range/overlap/callback HPP 유지.
- SampleStorageAllocator: 같은 owner/rebind/atomic ledger, PMR adapter. prepare_sample_storage 기존 fixture 유지, 전체 생산/외부 caller 미증명으로 삭제 보류.
- NativeSchema/NativeConversionPlan/NativeConversion: projection/plan/staged execution 구분. 이번 실제 개선은 동일 immutable ValueLayout nodes pointer인 경우만 생성한 WireSchema snapshot 재사용(2→1 projection); 별도 layout/ID-only shortcut 없음, WireAssignability/plan admission/commit 유지. 성공 차감 환불 없음. native_data_test same vs distinct budget, failed plan preservation, actual staged copy fixture 추가(미실행).
- SerializationIR native lowering preview 유지; WireSchema 기반 IR 및 SIZE/DYN/GEN 정렬은 승인 WP07 및 RFA-005 범위. DAT에 임의 병합하지 않음.
- 기존 18개 파일 유지, 신규 제품 파일/클래스/owner 없음. 004-1 143→151(142 HPP+9 CPP), DAT 18, 내부 16 physical modules 101. 외부 pinned Core 10 CPP 별도. 승인 11 WP는 별도 관리 단위.
- 004-6 source-consumer static archive와 설치 fixture는 미실행, shared DLL/SO ABI/update WP12/S05-B OPEN. configure/build/compile/link/install/test/CI/benchmark NOT RUN. DCR-406~416 및 independent review PENDING, WP13/WP14/G1~G7 OPEN. canonical/main/DynamicType/pinned Core 불변. 계정 사용량 직접 조회 불가.
- 다음 RFA-005: 교차 책임 감사 및 IR/Schema/SIZE/DYN/GEN 계약부터 확인. WP04/06/07/12 완료나 release 승인으로 오인하지 않는다.
