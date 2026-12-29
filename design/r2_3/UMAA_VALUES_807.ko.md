# DCR-807 · 선언 타입을 유지한 DynamicData 입력과 값 검증

DCR-805에서 source.id 등 복합 대입이 실패했다. 런타임의 동일 모델 검사와 공개 API를 유지한다. 실제 IDL의 자료형별 setter와 getter로 두 표본을 비교한다. GUID는 경로와 인덱스에 따라 octet 값을 바꾸고 문자열 초과 입력 후 원래 값을 검사한다. 최소 표본은 빈 시퀀스와 optional 부재, 전체 표본은 시퀀스 한 원소와 optional 존재를 사용한다.
