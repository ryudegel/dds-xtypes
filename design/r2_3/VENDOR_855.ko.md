# DCR-855 · 정적 APPENDABLE 고정 본문 읽기

UMAA 대표 4종의 정적 수신 시간이 경쟁 벤더보다 길었다.

Python 생성기는 256바이트 이하의 적격 XCDR2 고정 본문을 Core의 DHEADER 범위 안에서 필드별 오프셋으로 읽는다.

네이티브 바이트 순서에서 필수 스칼라와 1차원 octet 배열만 지원한다. Core의 깊이 제한과 미지의 꼬리 건너뛰기, 고정 배열 예산을 유지한다. 추가 시험용 IDL은 벤더 공통 IDL과 분리한다. 잘못된 Boolean, 짧은 본문, 확장 본문, 실패 후 기존 값 보존을 검증한다.

기준 [DCR-850 실행](https://github.com/ryudegel/dds-xtypes/actions/runs/52635965457) 성공. 표준 API와 Core 508825bf 유지. GitHub Actions 결과 확인 전 성능 판정 보류.
