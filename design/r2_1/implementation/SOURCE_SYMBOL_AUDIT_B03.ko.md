# A14-B03 — string/map/union/scalar/structure 소스 이관 감사

부모 `b09e0f27714d2a69796b52a749ef5dd915672058`. 7/7 실제 GitHub source body 및 current blob 대조(신규 인벤토리 5, 변경 2). [심볼 장부](SOURCE_SYMBOL_AUDIT_B03.tsv) 160 수동 declaration records (STRUCT 11, FIELD 53, CLASS_TEMPLATE 1, METHOD 80, ALIAS 9, CLASS 6); 전방 선언/친구/람다/암시적 특수 멤버 제외. 명시 삭제/overload 포함. 변경 2파일의 기존 carry-forward 7 class records는 현재 body의 qualified name과 대조하여 B03 link 상태로 변경, prior parity pending 유지. 전체 AST/ABI/표준 또는 실행 검증 아님.

| 기존 slice | 재사용 근거 | 추가 구현/검증 |
|---|---|---|
| BasicStringSample + 2 aliases | UTF8/16 no-NUL, units bound, pinned alias default/Unknown, same allocator candidate+swap | root allocator, compound slot, staged decode; string SSO/control blocks 및 owned output account scope 구분 |
| Int32MapSample | ordered Int32 key/value, weak owner + key + serial; duplicate/cap/overflow precheck, serial publish after insertion; stale after erase/reinsert | 일반 key/value domain, explicit insert/lookup intent, root/entry generation, loan/staging; std::map 고정 여부 성능 검증 |
| Int32DiscriminatedUnionSample | Int32 selector, active scalar branch/none, same branch 유지, supplied/default 검증, explicit branch ID | 다른 허용 discriminator, compound branch, stable selector/address generation and invalidation, staged authority |
| ScalarSample | Boolean/Int32 variant; alias/default selection, validation, unknown default 거절 | 전체 scalar domain, typed width 및 bounded shared OperationBudget |
| StructureScalarSample | dense slot, optional/default presence, exact schema read_slot, clone independent account, equal-allocator replacement | 일반 nested structure/optional/union/map, root-wide authority, affected-slot journal, bound access, memory cap for additional records |

## 이관에서 특히 보존/구분할 의미
- **Loan semantics 차이:** 기존 StructureScalarSample::Loan은 epoch/slot만 검사하며 shared State로 root 파괴 또는 root move-overwrite 후에도 active일 수 있다. 독립 fixed slot의 root write는 허용된다. B02 collection preview는 root_alive 검증 및 전체 mutation 금지. 기존 preview의 의도된 동작 차이를 무단 변경하지 않는다. R2.1 범용 NativeData/LoanRecord에서는 설계대로 root death revoke, single active chain 및 scoped authority; legacy preview parity와 새 generic API 정책을 분리하여 시험한다.
- **메모리 범위:** 문자열 allocator는 heap allocation을 charge하되 SSO, owned read 결과, TypeRef/layout 및 control block 전체를 제한하지 않는다. StructureScalarSample은 field vector cap만; layout/shared state와 sample_indices 임시 vector 별도. Map allocator rebind는 node allocation을 공유 account에 charge하지만 Owner/control block 별도. 기존 resource contract에 맞춰 finite root owner와 separate work quota 사용. 숫자만으로 RSS 제한을 주장하지 않는다.
- **공개 기능 범위:** 현재 scalar는 Boolean/Int32, union은 Int32 discriminator + scalar, map은 Int32→Int32. 다른 타입 지원/완전한 DynamicData API 또는 일반 재귀 storage를 주장하지 않는다. Alias 2개는 독립 클래스 아님. Unknown default를 임의 zero/empty로 대체하지 않으며 source metadata 의존 검증을 후속 model audit에 연결한다.
- **원자성:** string assign / structure replace는 candidate swap; union select는 값/기본값 validation 후 branch 변경; map serial은 emplace 성공 후 변경. 이 source reasoning은 caller synchronization과 내부 입력 계약 한정. 범용 operation revision/journal/authority, alloc failure tests 및 ABI 확인 필요. 사용자 지시대로 compile/test 없음.

A14 B01 11 + B02 9 + B03 7 = 27/47; 신규 잔여 9 + 변경 잔여 11 =20. 다음 TypeObject wire/identity 및 key source batch (Complete/Minimal wire, Ordinary evidence/leaf, extent, FixedScalarKeyWriter/Hash), 이후 model/DTO/import. 제품/Core/CMake 불변, D1 NO-GO, G1–G7/ABI/원본 리뷰/최신 diagrams 미결.
