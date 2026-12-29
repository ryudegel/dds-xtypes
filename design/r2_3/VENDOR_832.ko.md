# DCR-832 · UMAA 벤더 미지원 경로 분리

[52538163692](https://github.com/ryudegel/dds-xtypes/actions/runs/52538163692) 성공. 생성기·기존 바인딩·코덱 9/9, 정적 84행씩 5회, 동적·P99·할당·Block64 검사 통과. DCR-832 후속 결과는 별도 확인한다.

표현이나 API 하나의 제약이 다른 벤더와 토픽의 시험을 막지 않아야 한다. Cyclone 중첩 APPENDABLE 정적 XCDR1 및 대응 DynamicData 경로를 지원 안 됨으로 명시한다. 외부 벤더 동적 API가 명시적으로 UNSUPPORTED를 반환하면 해당 UMAA 표본의 의존 단계만 제외한다.

## 판정 범위

UMAA 4종에 대해 XTypes 두 매핑과 Fast DDS의 정적·동적 시험은 XCDR1·2 모두 성공했다. 고정 Cyclone의 정적 XCDR2, 동적 타입 생성 및 기술자 등록도 성공했다. 전체 397종에 대한 벤더별 지원 판정으로 확대하지 않는다.

Cyclone DDS_RETCODE_UNSUPPORTED가 타입 구성에서 발생하면 그 타입과 등록만, 기술자 단계에서 발생하면 등록만 제외한다. Fast DDS RETCODE_UNSUPPORTED가 타입 구성에서 발생하면 그 벤더의 해당 표본과 종속 측정을 제외한다. 필드 접근에서 발생하면 타입과 객체 생성 측정은 남긴다. 해당 단계의 표본 수는 0이고 시간 열은 비운다. 요약에서는 지원 안 됨을 표시하고 비교 배율에서 제외한다.

이 처리는 비교용 UMAA 표본에만 적용한다. 다른 예외와 일반 오류 코드, 코덱의 false 반환, 표본 불일치, 행 중복·누락, 반복 간 미지원 상태 변동은 계속 실패한다. XTypes와 DDS-CDR Core의 동작 및 표준 API는 변경하지 않는다. GitHub Actions umaa-vendors에서 검증한다.
