## R2 독립 리뷰 제출 자료 (DCR-019 및 최종 도식)
- 계약 기준 50ec0378906a75bc53b4d3284e39fed93d0cc083; 도식 생성 07d4260557d4b6b2755cc2966c429d1a692f1e98. 41 modules/92 edges, no cycle; 41/41 header blob agreement; 59 SVGs; 325 canonical existing records, 104 source paths, 182 Traditional rows/51 flagged choices, 73 Modern documented entries plus source-only; 65 findings = 59 REVIEW + 6 REVIEW_WITH_LIMITATION; all independent disposition OPEN. Product/build/test source 215 paths unchanged.
- 현재 **REVIEW_READY_WITH_LIMITATIONS / D1 NO-GO**. [최신 리뷰 패키지](review_final/README.ko.md), [G1~G7 간소화 점검](review_final/GATE_STATUS.ko.md), [프롬프트](review_final/REVIEW_PROMPT.ko.md). 독립 리뷰에서 설계 적절성 판단, 기존 지적사항 확인, 표준 해석 선택. 실제 SMART DDS Core public PSM ABI headers 미확보, 완전한 source method parity 및 AST 검증 아님; exact ABI freeze 아직 아님. 사용자 D1 Go 전 구현/컴파일 금지. 이전 review_candidate/diagrams/기존 상태 항목은 역사적 자료. A/B/C 원본 지적사항 확인 완료. G1~G7은 제출 전 간소화된 누락·일치 점검이며 별도 컴파일 게이트 없음.

## 2026-12-12 — R2 DCR-013~016 및 독립 리뷰 후보 패키지

- DCR-013 0db74a5dee6a65c41b5d2719d3eb4cd54125a63d (recursive execution/SIZE), DCR-014 e92b62bc4cbdf0693d6e1bbbefadf7d706366b0f (class migration/optional interop), DCR-015 431a406cdcc69ff9104626a1c23ed50789c00fb0 (canonical identity profile/standard decisions), DCR-016 aae04ae61971af7b6644d71cce60bdb85317ce16 (key proof/PSM/built-ins). 41 logical nodes/94 edges; 41 physical target rows; 41/41 exact Git blob agreement, 252 draft declaration/alias records. 382/382 class candidate dispositions (140 records in 14 directly inspected files, 327 product +55 draft); 104/104 source paths, 65/65 finding evidence links (OPEN). Product/build/test comparison 215 paths, 0 changes. 
- 도식 생성 c26f8dd6234cf27fd0c68baf0d4e08524cfa69e3: 53 SVGs (41 module declaration/migration + 2 overview + 6 sequence + 4 state), source DOT/index/HTML and reproducible JS generator. Latest candidate diagrams in design/r2/review_candidate; old diagrams historical. [review packet](design/r2/review_candidate/README.ko.md), [G1–G7](design/r2/review_candidate/GATE_STATUS.ko.md). Independent architecture/gap review candidate only, NOT final closed detailed design. D1 No-Go; exact S05 PSM ABI/API docs, remaining class/method and original A/B report verification, detailed Core/rule contracts remain. Original A/B exact raw files not found via Library search, C found. No implementation/compile/test. Final diagram regeneration and identical final review commit only after remaining full design freeze per owner. 

## 2026-12-12 — 최신 사용자 지시: R2 설계/구현 검증 분리 (D1)

- R2 상세 설계 완료 → G1~G7 설계 관점 검증 → 전체 모듈/클래스/시퀀스/상태 다이어그램 일괄 재생성 → 동일 설계 기준 독립 리뷰 → 리뷰 반영 및 사용자 D1 Go 승인 → 실제 구현 및 컴파일/시험 순서. 이 지시가 기존의 독립 리뷰 전 컴파일/물리 빌드/실행 요구에 우선한다.
- 설계 단계는 계약 선언, 상태/수명/오류/예산/ABI 방침, 논리 DAG, 표준 조항 추적, 클래스별 이관, 검증 시나리오 및 CMake target/include/link/install 경계의 설계 명세를 감사한다. 구현 코드를 만들거나 컴파일/링크/설치/실행/골든 바이트/벤치마크를 수행할 필요 없다. 설계 선언도 컴파일 선행 조건이 아니다. 미실행 시험은 구현 검증 단계로 명시 이관하며 PASS로 기록하지 않는다. 설계 증거와 구현 검증 증거를 분리한다. 기존 G1~G7의 설계 미결 항목은 그대로 해결해야 한다.
- 전체 다이어그램은 상세 설계 완료 후 독립 리뷰 직전에 한 번 일괄 갱신; 제품 소스 및 설계 인터페이스만 포함하고 시험/예제 제외. D1 승인 전 제품 구현 변경 금지. 필요한 원본 표준/자료를 확보할 수 없으면 정확한 파일명/버전/링크/필요 이유를 사용자에게 알려 업로드 요청하고 독립적으로 진행 가능한 설계를 계속한다.
- DDS-XTypes 1.3 formal/2020-02-04 및 Annex B/C normative IDL, DDS-PSM-Cxx 1.0 ptc/12-10-03 sources / ptc/12-10-04 API documentation은 정확한 PSM 검토에 우선 확보. 1.4 beta는 별도 참고. 고정 Core/제품 소스는 우선 GitHub/Space 활용. main/stable/CDR 및 수동 Actions 변경 금지.

## 2026-12-12 — R2 DCR-006 규범 및 게이트 상세 후보

- [DCR-006](DCR_006_NORMATIVE_GATE_DETAIL.ko.md) (commit `34642ba6972075ce93b8084dc5c65d36402a88ff`): XTypes 1.3 TypeLookup 다중 root/opaque continuation/SCC 및 MATCH reader policy, writer offered representation 대조. 인터페이스와 상태/시퀀스 상세 후보, FRONT/GEN/SUP 계약 및 G1~G7 종료 근거 추가. 논리 DAG 39 nodes/84 edges, 선택 헤더 10/10 manifest 본문 일치, Annex C inventory 157 operations+25 properties 확인. 컴파일/런타임 검증 아님.
- D1 No-Go. 다음: DCR-006 선언 동기화 → 정확한 PSM/archive/remaining DAT/Core 설계 → 물리 target/클래스별 이관 및 전체 generator 검증 → 동일 review candidate 동결. 제품 소스 수정 및 독립 리뷰 제출 금지. Codex 사용량 직접 확인 불가.

# DDS XTypes R2 — 상세 설계 후보 (D1 미승인)

기준 제품 소스 `8ba382ce139f1b791b26e330bd7e0680174f4572`; 외부 Core `f9363e7a68124da5746da2ca1a2cc6383116c353`. R1 독립 리뷰 3건, 원본 65건, 통합 D01~D21. **설계만 변경. 구현 재개 금지.** `CONTRACTS.md`가 모듈 DAG, 신규/유지 클래스의 선언 기준이다. `generate.py`로 선언 헤더 및 도식을 재생성한다. 이 후보는 PSM 정확한 매핑, 내부 저장 및 IR 필드, 규범 불일치, 실제 제품 타깃 분리 등이 아직 닫히지 않았으므로 재리뷰 최종 제출본이 아니다.

## 1. 설계/배포 원칙 (D01, D15, D16, D19)

- 39개 논리 모듈/조립 경계. 의존 화살표는 소비자→제공자. COMMON의 값·상태·예산·프로파일은 모델과 분리. FND_GRAPH, MDL, VIEW는 기존 의미 모델 권위. STATIC/OBJECT 기본 후보, 동일 툴체인·CRT 내 통합 shared library 가능. 독립 DLL/CRT 간 STL/메모리 소유권 호환은 약속하지 않는다. C ABI 필요시 별도 변경 요청.
- 정적 런타임은 STAT+COMMON+CDR만, host GEN은 모델과 IR을 사용해 직접 호출 코드와 최대 키 크기 상수를 생성. Native facade 두 종류는 서로 호출하지 않음. full wiring에서 명시 provider 주입. 타입 없는 wire DTO 및 검증 모듈에 Builder 역의존 금지. 현재 preview TypeObject 헤더가 importer를 include하는 현실은 미해결 마이그레이션 게이트.
- 상태 없는 로직은 자유 함수로 작성. immutable handle은 shared_ptr<const State> 한 겹, 빈 핸들 명시적 invalid. 내부 불변 상태는 공유 가능하고 mutable NativeData/LoanLease는 외부 동기화 필요. Registry/Lookup 자체 lock, 조회 결과 owning snapshot으로 반환. 외부 콜백 실행 중 내부 lock 유지 금지. 초기 캐시 없음, 이후 상위 컨텍스트에 bounded cache를 증거 기반으로 도입.
- C++17 함수 선언과 필드가 계약 기준이며 문서/다이어그램 독립 수작업 수정 금지. 내부 private State의 실제 필드 및 상태 전이도 동결 대상. 각 설계 변경은 DCR에 사유/대안/영향/표준/회귀시험 명시.

## 2. DAT: 레이아웃/저장/대여 (D02, D03, D10, D17)

### 책임과 관계
ValueLayout은 immutable 타입 스냅샷과 선언 슬롯·배열 extent·bitfield 위치를 소유. NativeData는 루트 move-only 소유 핸들. SampleStorage::State는 별도 공개 클래스가 아닌 단일 값/존재/세대/대여 레코드 권위(선언의 LoanLease::StorageState). LoanLease는 move-only 접근 권한 및 물리 수명 pin; storage 내부 레코드는 토큰만 보관하여 strong cycle 방지. ConstBoundAccess는 읽기 전용, StagedWrite는 후보 쓰기/커밋을 담당. NativeDataFactory는 독립 인스턴스 정책 필요가 검증되기 전 NativeData::create로 흡수. PSM factory 수명은 facade에서 별도 매핑.

### 식별자 및 수명
- LayoutAddress는 동일 ValueLayout에서만 유효한 선언 위치, ValueAddress는 storage_id + node + slot + epoch가 일치할 때만 유효한 내부 주소. 선언 index, MemberId, 가시 SampleIndex, array flat index, 삽입 intent는 상호 변환 계약을 별도로 갖는다. SelectorStep은 MemberId / Index / typed MapKey. 존재하지 않는 값을 주소로 반환하지 않는다. Sequence append 및 map insert는 별도 intent; 세부 API는 미완.
- storage_id와 serial 재사용 금지; overflow 시 LimitExceeded 및 기존 상태 보존. 각 view당 outstanding direct child 1개, nested child 허용. 반환은 정확한 parent와 serial 일치, 활성 후손이 없어야 성공. 잘못된 반환은 상태 보존. root move는 동일 pin/권한 유지. root 파괴는 전 하위 권한 revoke 후 pin으로 물리 수명 유지. lease destructor는 자기 subtree를 revoke, 명시 반환과 다르며 no-throw. 기존 scalar loan owner 파괴 후 동작과 차이가 있어 명시 DCR 및 PSM 감사 필요.
- 구조 변경은 영향받는 subtree에 활성 lease가 있으면 거부. root replace/clear-all/삭제는 전 활성 lease를 검사. 영향 없는 형제 값 변경은 허용. clone은 독립 storage ID/epoch로 깊은 값 복사, Layout 공유, source const; 활성 loan과 clone 허용 여부는 표준/기존 parity 확인 후 확정.

| 연산 | 영향 및 실패 계약 |
|---|---|
| 같은 scalar 쓰기 | 주소 epoch 유지; 유형/범위 위반 시 불변 |
| optional presence 변경 | 해당 슬롯 및 가시 index epoch 변경; 선언 LayoutAddress 유지 |
| sequence resize/erase | 해당 container 및 그 하위 runtime address 무효화; 형제 subtree 유지 |
| map insert/erase | 해당 container의 structural epoch 갱신; 재삽입 old token 무효; 키 중복/MemberId 규칙 미확정 |
| union branch 전환 | 이전 branch 하위 무효화; discriminator/branch atomic commit |
| clear value/nonkey | 영향 범위에 대해서만 lease 검증; recursive key 보존 계약 별도 |
| replace/deserialize/clear-all | root epoch 및 전 runtime address 무효화; 활성 lease 시 거부 |
| clone | 원본 epoch 유지, 대상 새 ID; 실패 시 양쪽 불변 |

저장 계획: primitive/enum typed scalar; string8/16 길이+owning buffer; bitmask packed holder; bitset offset/width/holder 및 base-first layout; structure dense slots/presence; union discriminator+선택 branch; array fixed flattened extent; sequence bounded growable elements; map typed key/value entries; alias underlying layout 유지 및 declaration identity 보존; annotation은 metadata, sample 가능 여부 감사. 아직 private State 실제 저장 인덱스/할당 전략 및 bitset wire 규범은 미확정.

Unknown default는 임의 값 합성 금지. create_data/clear_value/clear_all/select_union/deserialize 생략값 각각 필요한 초기값이 Unknown이면 InsufficientInformation 및 strong rollback 후보. 명시 입력이나 이미 알려진 TypeDefault로 완성 가능하면 허용. 표준 PSM nil/오류 매핑은 별도 감사. Bulk capacity/needed/actual, typed promotion, descriptor setter semantics는 PSM 계약 확정 시 닫는다.

## 3. TypeObject / Identity / Schema / Compatibility (D04, D05, D12, D14)

ParsedTypeObjectSet은 검증 전 DTO. TOBJ_DTO에 기존 Annex B 레코드를 추출하되 새 복제 의미 모델 금지. TW는 object 및 SCC TypeObjectSeq canonical bytes만 처리. TYPEID는 ordinary hash, fully descriptive ID, SCC 그룹 length/index, 전체 dependency closure, canonical profile 및 충돌 검증을 구분; VerifiedTypeEvidence는 해당 검증 함수만 발급. identity-only evidence는 native import/store full closure 입구에서 거부. hash 일치가 source-derived lexical order의 증명은 아님. `import_complete`는 Complete closure와 표현 가능성 확인 후 동일 builder 발행; 실패 원본 보존. TOBJ_PROJECT는 TypeRef에서 DTO만 생성하고 importer를 호출하지 않음. SCC generation은 zero-hash placeholder→canonical sequence→hash 치환; source name evidence 없으면 정렬 증명을 주장하지 않음. TypeInformation 크기 필드는 canonical object bytes와 대조, reported count와 제공된 subset 분리. complete→minimal 관계는 별도 verified mapping 필요.

WireSchema는 이름 없는 wire view이며 TypeArena의 대체물이 아니다. native TypeRef와 verified evidence에서 adapter로 구성. 이름 필요 정책에 full name/hash 근거가 없으면 Indeterminate; 없는 annotation/default/이름 합성 금지. COMP는 target(reader) ← source(writer) 방향. Status는 실행 오류, Verdict는 정상 판단. ConversionPlan은 writer schema, reader snapshot, 정책과 wire profile에 바인딩되어 nested TryConstruct 처리. Minimal-only reader/writer 경로는 증거 충분한 경우만 허용하며, 부족하면 lookup pending/Complete 해소. `WireSchema` 필드의 enum/union/default 및 recursive reference 완전성은 추가 감사 필요.

Named/nonplain collection은 alias가 아닌 원래 collection kind와 FQN/flags/annotation을 보존해야 함. wire-only 표현 가능과 native publish 가능을 구별. 기존 TypeRef의 bare arena 모드와 provenance 검사 유지 후보. graph+sidecar 하나의 snapshot에서 발행. inline recursion/cycle 거부, indirect recursion은 해당 IDL/표준 유효성 검사 뒤 허용. 이웃 snapshot import/remap과 충돌 규칙은 기존 builder 재사용 후 설계 감사.

## 4. Wire / Core / Key (D06, D08, D09, D10, D11)

- Static: GEN에서 한 번 의미 lowering, typed code가 CDR 직접 호출. 런타임 IR/DAT/TypeRef 및 parser 의존 금지. Dynamic: WireSchema→IR→WirePlan→Encoder(layout) 또는 Decoder(writer plan, reader layout, optional conversion). compiled binding hot path에서 member name lookup/plan rebuild 금지. DYN은 바이트 알고리즘을 복제하지 않고 Core primitive를 조합. Core FINAL framework는 레이아웃과 기능이 맞을 때만 선택.
- SampleProfile validation은 encoding/endian/framing/edition/map/projection/legacy flag를 검증. BarePayload는 명시 encoding/endian, RTPS 수신은 header inspection과 representation 허용 집합 검사. XTypes1.3 표/RTPS edition profile은 동일 수치라고 가정 금지. 자동 재시도 없음. KeyHash canonical은 별도 규칙, TypeObject canonical도 별도 규칙. 비RTPS 자체 프레임은 R2에서 제외. 실제 조합표/헤더 식별자 및 bare decode explicit endian overload 미확정.
- Exact는 프레임 전체 소비 확인; Prefix는 성공한 consumed만 발행. 강한 보장 default 후보: decode는 candidate/staging 재사용 후 no-throw commit, 실패 원본/consumed 불변. Basic은 별도 명시 내부 opt-in(공개 선언 미확정). direct encode는 실패 written=0, caller buffer 부분 쓰기 허용, input alias 금지. atomic Bytes는 원본 보존. staging과 target 동일 ID 거부; 성공 시 swap으로 capacity 재사용, 실패 시 target 불변, staging은 유효한 재사용 상태. 재할당/페이지 비용 실제 시험 필요.
- KeyHolder projection 권위 단일. KeyErased와 sample 구분. 최대 크기는 Core sizing 기반으로 한 번 산출, static host 생성 값과 dynamic runtime 동일. Finite <=16은 canonical BE PLAIN_CDR2 payload zero pad, >16 또는 proven Unbounded는 MD5, Unknown은 실패/보류. 기존 finish_key_hash 및 md5_digest 재사용, 14-byte EquivalenceHash/4-byte name hash/16-byte KeyHash 별도 타입. keyless policy DDS adapter에서 확정.
- 외부 호출당 Limits→OperationBudget 한 번 생성; 내부 SPI는 참조 전달. steps(semantic actions), items(collection/graph count), bytes(processed payload/allocated input scope 정책 구별 필요), depth(active recursion) 단위. depth는 RAII guard로 복구; 실패 작업량도 상위 operation에 차감. Core DecodeBudget은 transaction rollback 시 remaining 복구하므로 상위 attempted budget과 단순 차이 사용 불가. Core public configure_decode_budgets로 잔여 상한 설정 + 상위 작업량 선차감/실패 종료 정책의 정확한 단위 매핑은 게이트. Core API 변경 필요 여부 검증 전 결론 금지.
- Status 반환 SPI noexcept, bad_alloc→NoMemory, 오류 입력/상태/한도 분리, 출력 필드는 별도 예외 명시 없으면 실패 시 보존. Optional ErrorContext는 경로와 offset; 모든 API 부착 정책은 아직 미완. 생성자/예외 facade와 pure accessor 구분.

## 5. FRONT / PSM / LOOK / SUP (D07, D13, D18)

- IDL/XML host frontend, SourceResolver 명시 주입(기본 암묵 I/O 금지), include cycle/bytes 한도 공유, ModelDocument owning TypeRef roots. XSD/JSON 별도 선택 범위로 표기하고 미활성 Unsupported. TXT는 사전 타입 지정 sample만, strong commit. GEN deterministic path/text; output 파일 쓰기는 외부 호출자 책임.
- Annex C Traditional 157 operations +25 attributes는 원본 IDL 인벤토리에서 추적. Modern 2012의 TDynamicData, 템플릿 value, member_type/member_id 및 TypeProvider는 독립 매핑. 공식 PSM 아카이브 원문 전수 대조 필요. Standard / extension / unsupported / discrepancy 분리. nil, ReturnCode, exception, reference lifetime, singleton delete/recreate 및 기존 handle 보존 정책 미승인. 기존 PSM preview의 이름을 최종 규범 선언으로 간주하지 않음.
- TypeLookupStore: verified closure만 owning immutable snapshot 발행. SCC 그룹 원자 insert/erase, pinned registration은 삭제 거부, 동일 hash 다른 bytes는 충돌 거부. continuation token은 snapshot/query/session/cursor/expiry 귀속; bounded sessions와 명시 clock, TTL/LRU, 만료 오류 정책 동결 필요. TypeRegistry는 participant scope + name + owning evidence, 동일 이름/동일 ID 재등록 멱등 후보. complete/minimal 조회, 동일 ID 복수 이름 조회. MATCH는 endpoint reader/writer revision과 request ticket 비교 후 늦은 reply 거부, source/target 검증된 evidence로 판단. 네트워크 transport/retry는 DDS product. DDS_COMPOSE가 DDS::String/KeyedString/Bytes/KeyedBytes 사전 등록 조립 책임.
- SUP_STATIC은 static codec+typed metadata만; 등록 연계는 DDS adapter. SUP_DYNAMIC은 dynamic codec/type identity/registry 조립, SUP_CONVERT만 static↔native bridge. MATCH는 DAT/DYN/STAT 무의존. 정확한 public TypeSupport PSM은 별도 표준 매핑 대상.

## 6. 검증/승인 및 마이그레이션

| 게이트 | 현 단계 및 잔여 |
|---|---|
| G1 DAG/빌드 | 논리 DAG 및 draft static-only 문법 검증. 실제 DTO 분리, CMake/installed consumer/link negative test 미완 |
| G2 DTO/IR | 주요 공개 DTO/핸들 초안 작성. 내부 State, 완전한 wire/IR field, API 빈 영역 미완 |
| G3 DAT | 소유/대여/변경 정책 후보. storage layout, selector insert, promotion/map/default/descriptor 완전 규칙 미완 |
| G4 오류/budget/ABI | 후보 정책 정의. Core budget bridge, RAII guard, MSVC, 오류 전수 매핑 미완 |
| G5 wire/Core | Core symbol 및 기존 시험 후보 조사. 실제 골든/프로파일/키 크기 일반화/성능 미완 |
| G6 표준 PSM | 원본 인벤토리 보존. 정확한 두 PSM 선언 전수 검증 및 표준 불일치 결정 미완 |
| G7 추적/이관 | 기존 소스 후보 매핑, 리뷰 trace와 DCR 규칙. 기존 record별 최종 disposition, 실제 old/new parity 미완 |

모든 G1~G7 승인 전 신규 제품 구현 금지(사용자 지시가 기존 병렬 기능 개발 규칙보다 우선). 다음 작업: 정확한 PSM 원문 확보/감사, DTO/State/selector/IR 완성, 실제 target install graph의 설계 검증, profile/표준 결정, 생성 다이어그램과 추적표 점검, 동결 후보를 3개 리뷰에 동일하게 제공. 리뷰 결과 반영 및 사용자 D1 승인 이후 T0~T5 모듈별 구현. 기존 ScalarSample/StructureScalarSample/FixedScalarKey*/TypeObject codecs 삭제 전 독립 바이트/동작/성능 parity. Windows, vendor, UMAA, full sanitizer, 성능 및 출시 리뷰는 별도.

## 7. DCR-001 상세 후보 연결
[DAT/PSM 상세 설계 DCR-001](DAT_PSM_DETAIL.ko.md)에서 instance/layout identity, selector intent, staging/loan/factory 상태 및 11개 acceptance 조건을 상세화하였다. 기존 manifest의 최종 선언 변경에 앞선 검토 후보로서 충돌 가능성을 명시한다. G2/G3/G4/G6는 계속 OPEN.

## 8. DCR-002 상세 후보
[WIRE_DAT_DETAIL.ko.md](WIRE_DAT_DETAIL.ko.md)와 변경 manifest를 함께 읽는다. DCR-001 DAT 상태/주소/intent 선언, wire/schema/IR/profile/allowance 후보를 반영. 기존 도식과 컴파일 증거는 이전 후보에 한정. D1 No-Go.

## 9. DCR-003 독립 DTO 후보
[TYPEOBJECT_DTO_DETAIL.ko.md](TYPEOBJECT_DTO_DETAIL.ko.md): TOBJ_DTO leaf 설계 선언에서 실제 native include 제거. 선언 격리 확인; production 이관 및 byte/semantic parity 미완. D1 No-Go.
