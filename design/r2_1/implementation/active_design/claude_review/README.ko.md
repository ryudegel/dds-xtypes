# Claude 제한형 리뷰 제출 안내

기준 소스 commit `fbb717b409a18e82e2a1084d59729aac79108b22`, pinned dds-cdr `f9363e7a68124da5746da2ca1a2cc6383116c353`. 아래 3개는 각각 독립 평문 Markdown. 선정된 설계 계약과 실제 source 원문 발췌를 한 파일에 담아 ZIP이나 전체 코드 업로드가 필요 없다. **A 먼저 하나만 제출, 결과가 나온 후 한도에 따라 B, C를 별도 대화에서 제출.** 각 파일에 요청문 포함.

| 우선 | 자료 | 문자 수 | 범위 |
|---|---|---:|---|
| 1 | [A](CLAUDE_A_DAT_LOAN.ko.md) | 28395 | DAT, Loan, allocator, exception |
| 2 | [B](CLAUDE_B_CODEC_KEY.ko.md) | 17378 | static/dynamic codec, KeyHash, output |
| 3 | [C](CLAUDE_C_MODEL_EVIDENCE.ko.md) | 22200 | TypeArena, draft, TypeObject evidence |

문자 수는 모델 토큰이나 남은 Claude 사용량이 아님. 전체 설계 적합성, 83건 전체 재검토, 실제 DDS public ABI, parser, discovery, SCC 상세, 전체 CDR source, 모든 PSM 및 원문 표준은 이 제한 패키지 범위 밖. Gemini 전체 설계/표준 리뷰 또는 별도 추가 검토 대상으로 유지. 원문 출처와 blob/line 범위를 표시, excerpt 생략은 명시. 설계 선언은 구현 아님. 전체 원본 design/r2/CONTRACTS.md 및 source tree는 기준 commit에서 참조. 실제 리뷰 미실행; D1 NO-GO. 소스/빌드/시험 변경 없음.
