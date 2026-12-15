# RFA-004-4 Allocator / Resource 책임 및 물리 배치 (2026-12-15)

기준 `21cfbcf251683550d0b4871c153b398c1fde134a`, DCR-411.

- SampleStorageByteBudget의 live allocated requested bytes(실제 할당 실패 때 환불), ValueLayout::WorkResource의 누적 OperationBudget(해제 때 환불 금지)은 독립 책임. 하나로 병합하지 않는다.
- NativeData.cpp/hpp의 control/payload, children, field/string, map index, loan/reservation, stage scratch, TypedBlock의 typed vector는 기존 동일 owner allocator/rebind 경로를 사용한다. owner 장부 자체 생성 비용, 외부 output/immutable layout 및 RSS는 cap 보장 범위 밖이다.
- allocator template 및 hot atomic reserve/release는 HPP 유지. 0-byte reserve/release의 CAS/fetch_sub만 생략한다. 실제 upstream allocate/deallocate 호출, 예외와 정렬, nonzero cap 및 환불 의미 유지. 새 owner, 새 장부, 새 heap 할당 없음.
- SampleStorageMemoryResource는 기존 owner를 공유하는 PMR adapter. scalar_sample_test의 StructureSlotLayout/weak_ptr/over-alignment/cap 검증에서 실제 사용. 3 virtual method를 src/SampleStorageAllocator.cpp로 이관(원래 본문 유지), template constructor는 HPP 유지. ValueLayout::WorkResource와 혼합하지 않는다.
- prepare_sample_storage의 실제 확인 caller는 scalar_sample_test의 candidate 준비/reader throw/cap 거부 시험이다. 004-1 10 DAT 헤더 감사와 이번 NativeData/TypedBlock/TypeView/ValueLayout/테스트 원문 조회 범위에서 생산 caller를 추가 확인하지 못했다. active branch 전체 caller/외부 소비자 증명 없이 삭제하지 않는다. 기존 template 1개 유지, 신규 wrapper 없음.
- loan_clone_allocation_test에 exact-cap, same-account rebind, 0-byte at cap, injected std::allocator failure refund, count multiplication overflow fixture 추가. 기존 PMR 및 root/loan/rollback fixture 유지. 시험 미실행.
- 기존 xtypes_dat_objects manifest에 CPP 1개 추가. 제품 148개(142 HPP+6 CPP), dynamic_data 10 HPP+5 CPP=15. 실제 파일 개수 최종 원격 tree에서 확인 예정.
- configure/build/compile/link/test/install/CI/benchmark 금지 유지, [skip ci], independent review PENDING. 새 성능 수치 주장 없음. 계정 사용량 직접 조회 불가. canonical/main/DynamicType/pinned Core 불변.
