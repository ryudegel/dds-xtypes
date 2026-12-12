# T0 설계 DAG의 정적·동적 KeyHash 경계

원격 부모 `39706a782bf8f951a504e0782c16719835ee7ed5`, 로컬 부모 `67cb26f852582d38cf2ec3420dec39e57807990c`, tree `bd13363285a6d48eca6f98de597d219dfcaab6cc`.

DDS-XTypes 1.3 §7.6.8 pp.237–238에 따라 공통 마무리는 헤더 없는 PLAIN_CDR2 BE KeyHolder 바이트와 타입 최대 크기를 사용한다. 최대가 16 이하이면 16바이트 zero padding, 초과 또는 unbounded면 MD5다. 타입의 최대 크기를 모르는 경우는 이 선언에 unbounded로 전달하지 않고 상위 계산이 실패한다. 정적 어댑터는 생성된 typed access 및 고정 Core, 동적 어댑터는 저장 access를 사용한다. 공통 마무리에 DynamicData 및 runtime plan 의존을 두지 않는다. 동일 KeyHolder 의미와 canonical encoding은 T4에서 검증한다.

독립 CMake Ninja와 엄격한 C++17에서 GCC 14.2 Release 및 Clang 19.1.7 Debug 각 22/22 개별 컴파일 (21 standalone header, 1 예제). 임시 데이터에서 공통 KeyHash에 DynamicData 직접 include 및 선언 의존성을 함께 추가했다. StaticKeyHash의 전이 DynamicType 의존을 구성 단계에서 차단했다. 첫 로그 검사에서는 주입 헤더 이름을 기대했으며 실제 진단이 금지된 전이 헤더를 먼저 지목함을 확인했다. [현재 blob 명세](../../design/interfaces/SOURCE_GIT_BLOBS.txt).

이 배치는 선언·구성 계약만 검증했다. 실제 링크, key 바이트, Core 실행, 성능, Windows, 전체 회귀 및 독립 구현 리뷰는 실행하지 않았다. read-only, IR/plan, TypeObject DTO/wire, TypeSupport 경계 및 DynamicData 초기화와 loan 상태가 남았다.
