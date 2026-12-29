# DCR-827 · 동일 러너 정적·동적 벤더 성능 기준선

과거 실행과 러너 CPU가 달라 절대 시간 비교에 제약이 있었다. umaa-vendors 전용 범위에서 같은 IDL 해시와 CPU를 확인하고 정적 시험 후 동적 시험을 순차 실행한다.

XTypes R2.3 verification의 umaa-vendors 범위를 사용한다. Release와 C++17로 빌드하고 같은 Ubuntu 24.04 작업의 고정 CPU에서 5회 측정한다. static.md와 access.md는 프로세스별 평균의 중앙값을 제공한다. 정적 11표본, 동적 20표본, XCDR1과 XCDR2를 구분한다. 기존 SDK, 생성기, 정적 바이너리, ccache 키를 유지하되 공통 입력 파일이 변경되면 바이너리를 재생성한다. 이전 커밋과의 paired 비교는 generated-bindings 범위에 남긴다.

DCR-823의 공식 XSD 검증은 사용자 결정으로 보류한다. DCR-824는 미착수이다. 검증용 브랜치를 생성하지 않는다. DCR-827 결과는 사용자가 확인하며 성능 우위는 미정이다.

기준 커밋 58aa081e74bc440a67becda410f0c641b599ad12. DDS-CDR Core 508825bf 고정. GitHub Actions 전용.
