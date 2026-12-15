# RFA-004-3 DAT layout / typed block / scalar 배치 및 최적화 (2026-12-15)

## 결과 및 범위
기준 `414087bdf7a3d434f62cd6e8ac0e891605fec882`, 004-3a `9d5bd607212fe44f867c977db5888f277abd6476` DCR-409. 004-3b DCR-410.
- ValueLayout: non-template 9 및 private template 2, 기존 nested WorkResource 정의 1개를 CPP로 이관. snapshot small accessors, provenance, immutable State 및 single layout identity 유지.
- TypedBlock: non-template 17 및 CPP 내부 template 2를 이관. element_kind/size/width와 friend/template closure(visit_values/stored/replace/initialize_indexed) HPP 유지. existing exact typed vector, Boolean canonical octets, owner ledger, rollback 유지.
- FixedScalarStorage: non-template 6 이관, width HPP 유지. AnnotationConstant 및 MemberDefaults 기존 재사용. 총 함수 36개 및 기존 nested class 정의 1개 이관. 004-3a 원격 소스를 기준 원문과 재조회하여 37/37 body/qualified name 문자열 일치 확인(semantic/AST 검증 아님).
- 004-3b의 동일 Bitmask domain predicate만 공통화: 기존 FixedScalarStorage의 private constexpr helper를 scalar와 TypedBlock에서 재사용. bound 0/>64 거부, 64-bit shift 금지, 미명명 bit 허용 유지. 기존 budget과 validation ordering, native range/holder 및 write publication 변경 없음. 기존 9-bit 실패 원자성 및 scalar 64-bit test 유지, bulk 64-bit 최고 bit 및 all-bits fixture 보강(미실행).
- Enum/Char16/Boolean은 기존 scalar AnnotationConstant/DiscriminatorDomain 및 typed memcpy/canonical byte 검증 경로를 유지. 동일 domain 여부가 있어도 bulk의 per-element budget/copy/exception 및 variant overhead가 다르므로 임의 일반화하지 않는다. BulkAccess::validate_bulk_request와 binary_lookup_steps는 이미 공유; 중복 클래스 추가하지 않음. WorkResource의 누적 작업량과 SampleStorageAllocator의 live owner bytes 구분 유지.
- CMake 기존 xtypes_dat_objects에 3개 CPP 추가, 새 라이브러리/클래스/별도 CDR 엔진 없음. static leaf allowlist 유지. no-CDR/단일 제품/설치 preview 실제 configure 및 link는 후속 gate.
- 대상 HPP 이전 61646 bytes → 24325 bytes (60.54% 감소). 제품 파일 +3. 헤더 감소는 compile time/runtime speed의 실측치가 아님.

## 실제 모듈 파일 집계
현재 CMake XTypesModules.cmake의 16개 내부 관리 모듈(승인 11 WP와 구분), 소스/헤더 manifest와 recursive tree를 대조한 집계. 테스트는 별도이며 manifest 등록 tests만 센다.

| 모듈 | HPP | CPP | 제품 합계 | 등록 tests |
|---|---:|---:|---:|---:|
| foundation | 18 | 0 | 18 | 8 |
| graph | 1 | 0 | 1 | 1 |
| scope | 2 | 0 | 2 | 5 |
| arena | 3 | 0 | 3 | 8 |
| scope_binding | 3 | 0 | 3 | 5 |
| annotations | 15 | 0 | 15 | 16 |
| model_ref | 2 | 0 | 2 | 1 |
| declaration_model | 5 | 0 | 5 | 10 |
| type_view | 1 | 0 | 1 | 1 |
| key_layout | 1 | 0 | 1 | 1 |
| dynamic_data | 10 | 4 | 14 | 17 |
| dynamic_type | 19 | 0 | 19 | 23 |
| psm2012_bridge | 3 | 0 | 3 | 3 |
| type_object | 5 | 0 | 5 | 2 |
| type_support_contract | 1 | 0 | 1 | 0 |
| type_discovery | 4 | 0 | 4 | 0 |
| 합계 | 93 | 4 | 97 | 101 |

내부 모듈 외 제품: Modern 공개 11 HPP, Traditional 공개 2 HPP, BindingInterop 1 HPP, XML frontend 3 HPP + 1 CPP, CDR adapter/wire 32 HPP(CompleteTypeObjectBinding 포함). 제품 전체 142 HPP + 5 CPP = 147, 004-2 완료 144에서 +3. docs, CMake, fixture, 테스트 및 고정 외부 dds-cdr 제외. 위 수치는 실제 물리 파일 count이며 승인 11 WP의 완성도나 목표 파일 수가 아니다.

## 남은 검증
configure/build/compile/link/test/install/CI/benchmark 미실행(기존 승인 게이트). 독립 리뷰 및 DCR-409/410 PENDING, WP13/WP14/G1~G7 OPEN. 계정 사용량 직접 조회 불가. canonical/main/DynamicType/pinned dds-cdr 불변. 다음 004-4: SampleStorageAllocator/Resource의 책임 및 사용처 audit, 템플릿/장부 유지, 불필요 helper의 실제 caller 검토. 
