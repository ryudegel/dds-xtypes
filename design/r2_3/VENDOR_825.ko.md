# DCR-825 · 벤더 측정 경로 감사

동적 타입 구성과 생성 구조체 접근, 런타임 CDR 비용을 혼합하면 비교 대상이 달라진다. 표준 매핑의 값 입력과 구현별 코덱 측정을 구분하고 동적 객체 생성 시간을 독립 측정한다.

정적 입력은 Traditional 공개 멤버, Modern 및 Fast DDS-Gen 접근자, Cyclone idlc C 구조체로 작성한다. 동적 입력은 Traditional과 Fast DDS의 set_int32_value, set_int64_value, set_float64_value, set_byte_values 및 Modern value를 쓴다. 중첩 구조는 loan_value와 return_loaned_value로 접근한다. 생성 비용은 팩토리 준비와 객체 소멸을 제외한다.

IDL 파일 열기부터 공통 XTypes 파서와 각 빌더를 포함한다. 벤더 자체 IDL 파서 속도로 해석할 수 없다. 직렬화 호출은 구현별 코덱이다. 정적은 LE 본문, 동적은 헤더 포함이다. Cyclone의 동적 타입 생성과 등록을 분리하고 대응하는 DynamicData 값 입력은 공란으로 둔다. 기존 Block 1 MiB 런타임 기술자 본문은 별도 표시한다. 전송 계층과 전체 DDS write/take는 제외한다.

기준 커밋 58aa081e74bc440a67becda410f0c641b599ad12. DDS-CDR Core 508825bf 고정. GitHub Actions 전용.
