# DCR-815 · Minimal·Complete 식별자와 TypeObject 및 KeyHash 대조

표본 바이트 일치로는 타입 검색과 키 계산의 일치를 확인할 수 없다. IDL과 생성된 XML을 독립 저장소에 투영해 식별자와 실제 객체 본문을 비교한다.

생성기 지원 범위의 비주석 인라인 컬렉션에만 동일한 generated projection을 사용한다. 루트와 종속 TypeObject 본문을 양쪽 저장소에서 같은 식별자로 조회한다. 키는 두 표본 각각 IDL·XML DynamicTypeSupport와 두 C++ TypeSupport의 16바이트 결과를 대조한다. 유니온 타입에 단일 @nested가 있으면 이미 CompleteUnionType 플래그에 기록되는 해당 속성을 허용한다. 그 밖의 미지원 어노테이션은 계속 거부한다. 실패나 누락을 별도 판정하며 기존 표준 API와 Core는 변경하지 않는다.
