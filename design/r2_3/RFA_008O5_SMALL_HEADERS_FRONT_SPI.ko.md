# RFA-008o5 — 소형 파일별 판단 및 FRONT_SPI 공통 진단 연결

기준 `f99b82e02a82966a857fe28ba4cfe7f50e49fb94`, DCR-483~484 PENDING. 008o4 실제 소스 개선을 보존한다.

## 1. 64개 소형 HPP 실제 원문 감사

기준 SHA의 100줄 미만 HPP 64개를 모두 재조회했다. RFA_008O5_SMALL_HEADER_DISPOSITION.tsv는 각 파일의 기준/current blob과 줄, 모듈/경계, 직접 제품 includer, 유지/최적화/삭제 사유를 기록한다. 분류 KEEP_COMPAT=5, KEEP_ENTRY=8, KEEP_BOUNDARY=34, KEEP_PUBLIC=8, KEEP_TEMPLATE=6, REMOVED_ALIAS=1, OPTIMIZED_KEEP_ENTRY=2. 기존 제품 경로/표준 API/isolated leaf/template 및 소유권 분리 이유를 유지한다. 실제 외부 caller/ABI/컴파일 검증은 OPEN; 직접 include witness만으로 외부 미사용을 단정하지 않는다.

- XML frontend 내부 IntegerExpression.hpp는 공용 detail evaluator의 namespace alias만 제공하며 설치 inventory에 없다. ScopedIntegerConstants.hpp/XmlTypeSource.cpp 및 두 XML fixture를 기존 detail evaluator에 직접 연결하여 삭제. 기존 공용 IntegerExpression.hpp 및 알고리즘 불변.
- Binary128Literal.hpp의 private UInt와 charge/digit/power10을 기존 AnnotationLiterals.cpp의 익명 namespace로 옮김. 이름만 명시적으로 prefix, private helper/parse/format 정규화 본문 대조 동일. 공개 Bits/parse/format signature 및 반올림/step 계약 불변. 84→19줄.
- NativeConversion::trim 전용 문자열 보조 구현은 NativeConversion.cpp 익명 namespace, 호출 이름 변경만. UTF-8 continuation/UTF-16 surrogate 및 기존 stage commit 보존. 17→14줄. 기존 Plan/Execution include 계약 유지.
- 소형 1개 삭제, 2개 헤더 내부 구현 은닉, 나머지 61개는 현재 분리 사유를 기록. 기존 static/wire leaf 및 공개 호환 alias 삭제 금지. 추후 의미 중복·외부 소비자/ABI 검증으로 판정 갱신 가능.

## 2. FRONT_SPI 부분 개선

승인 design/r2/contracts/FRONT_SPI.hpp: bounded ParseFailure/owning diagnostics/explicit source resolver/session limits 및 full PSM composition. 현행 TypeParser/ExternalTypeLoading 및 기존 008b-d/h 기록을 직접 대조. 현행 COMMON ErrorContext/DiagnosticSink는 고정 저장소이며 first final failure만 보존한다. TypeParser::load_document/load_uri 및 parse의 최종 실패를 TU-local parser_failure를 통해 기록. 입력/옵션/provider/backend 실패 Validation, backend 성공 후 root provenance/count/budget failure Publication. offset/path 없음은 미확인 위치를 뜻하며 허위 line/column을 기록하지 않는다. 추가 allocation/debit 없음, 기존 status/control-flow/output swap 비교 동일. 성공, 최초 진단 보존, Publication 및 Validation stage fixture 추가(미실행).

FRONT_SPI 전부 완료는 아님: approved ParseFailure(status/line/column/fixed URI), owning diagnostics and diagnostic caps, exact peak/depth/semantic accounting은 backend/source-provider 계약/기존 ABI와 함께 추가 설계 필요. 현행 AccountedPeakRequired 거부 및 SourceBoundedDom explicit opt-in 유지; 실제 peak bound를 주장하지 않는다. Traditional Factory 및 Modern TypeProvider static API는 legacy global provider 호환 경로 유지. 기존 explicit internal load_*_from/TypeParser injection 보존; full composition은 공개 표준 API/수명/ABI 승인 근거 필요하여 임의 extension 또는 vtable 변경 없음.

## 3. 정적 검사

162 제품(141 HPP/21 CPP), 162/162 blob SHA 및 UTF-8 bytes 일치; 109 manifest owner(93 detail/16 src), 343 project include edges, module reachability/cycle/static+wire leaf/PSM direct cross 0. 현재 63 소형 HPP/16 대형 파일. 외부 dependency dds/cdr/CdrSizeCalculator.h, dds/cdr/ValueCodec.h, dds/cdr/AggregateCodec.h, dds/cdr/CollectionCodec.h, dds/cdr/Xcdr2Codec.h, dds/cdr/Encapsulation.h, libxml/parser.h. AST/외부 source/실제 compiler/link/install/ABI/실측 미검증. configure/build/compile/link/install/test/CI/benchmark 금지 유지 [skip ci]; WP13/WP14/G1~G7 OPEN, independent review PENDING.

## 4. 다음
NativeData core/Access/TypeGraphDraft, DynamicCodec plan/encode/TypeObject/Discovery 대형 파일의 실제 중복과 semantic 책임·hot path 및 전체 FRONT_SPI/PSM 잔여. 기존 FSR 및 009a 기능 보존. 008 전체 PARTIAL; 009b HOLD. 파일 수/줄 수를 성능 또는 완료의 지표로 사용하지 않는다.
