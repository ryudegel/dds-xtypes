# Stage 6 — Minimal Annotation 및 순서가 주어진 SCC XCDR2

원격 WIP 9977f25eedea26349c989bcf3f0498d6c41c9a58. 로컬 검증 부모 e1d5338adfe9b2a7d28e22be7d7194e9a323f16a. 동일한 dds-cdr f9363e7 Core 23개 입력 blob을 사용했고 dds-cdr에는 변경이 없다.

OMG DDS-XTypes 1.3 §7.3.4.2 Table 29 (인쇄 108–109쪽), §7.3.4.9.2/3 (117–118쪽), §7.4.2 및 Annex B (270–271, 277–278, 288쪽). AnnotationParameterValue의 Annex B 대안 18개를 같은 Core로 직렬화한다. Float128은 호스트 long double 대신 이미 저장하는 MSB-first binary128을 Core에 넘긴다. 별도 수치/문자 인코딩 엔진은 없다. 새 Mini 동등성/해시 경계는 Table 29 narrow/wide string small/large 범위를 검증한다. 원래 decoded closure API의 width 허용 정책은 유지한다.

순서를 제공받은 multi-member SCC TypeObjectSeq를 직렬화하고, 현재 SCC 내부 참조만 해시를 0으로 바꾼다. length/index 및 다른 SCC 참조의 hash는 그대로 유지한다. 각 SCC 및 도달 가능한 ordinary 객체의 14바이트 해시를 각각 검증한다. Minimal DTO에서 사라진 FQN은 복원하지 않으므로 이름으로 재정렬하거나 검증된 canonical SCC 동등성으로 승격하지 않는다. 기존 singleton 제한, 수신 wire form/순서 문제(DEF-01/02/04/06) 및 XTypes 1.3 모호성도 추정하지 않았다.

GCC 14.2 Debug 및 Clang 19.1.7 Debug ASan/UBSan 집중 CTest 각각 5/5. TypeObject 독립 헤더 검사와 전체 모듈 dependency inventory 통과. 기존 9개 일반 객체 벡터에 Annex B annotation 값 18개와 SCC 112바이트 벡터를 추가했다. 바이트는 별도 Python struct, 해시는 Python hashlib로 비교했다. 잘못된 BOM/문자열 길이, 잘못된 large string bound, SCC hash 범위 초과와 단일 원소 내용 변조도 검증했다. Clang detect_leaks=0 (이 환경 이전 LSan 실행이 ptrace 오류). 독립 설치와 전체 회귀는 별도 근거로 SHA를 구분한다. Windows/벤더/외부 리뷰 미실행. GitHub push 없음.

다음은 검증된 ordinary equivalence를 nested/strong assignability에 연결, actual wire receiver/Complete, SCC FQN/수신 정책 및 남은 PSM 계약이다. Stage 6 OPEN, 직전 보고 70%. Codex 300분 잔여량은 확인할 수 없어서 검증 후 로컬 저장을 우선한다.

검증 로그 SHA256

- local-next-gcc.log 71750e5376067003bc30e81aef134d0000ab1b345a280e83c569f93758667d89
- local-next-clang.log 1eae2557076a2193bd1d91130b0642cf6326b62b20670f18d2f800b6a235b3ad
