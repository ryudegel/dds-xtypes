# DynamicData 값·초기화·loan 계약

이 문서는 T0 계약이다. T1은 단일 TypeArena의 TypeRef·TypeView에서 읽은 schema를 다른 소유자의 mutable 표본 저장소에 바인딩한다. PSM 매핑은 T2, CDR 연결은 T4에서 각각 검증한다.

## 표본 주소와 저장

구조 필드의 MemberId는 StructureSlotLayout을 통해 declaring member와 dense slot에 연결한다. StructureSampleIndexView에는 실제로 가시적인 순서를 제공한다. 선언 순서, 슬롯 번호, 표본 순서, NodeId는 서로 다른 주소다. 상속 필드는 선언한 타입의 메타데이터를 사용한다. 가변 컬렉션은 길이와 선언·로컬 한도를 검사하고 map은 실제 저장소가 키를 식별한다. ID와 순서 주소의 변환이 실패하면 쓰기 전 오류를 반환한다.

고정 스키마의 첫 수직 구현은 primitive 값과 구조 필드의 dense slot, optional presence 및 append/clear 이전의 고정 주소만 검증한다. 구조가 바뀌는 종류의 값은 T1의 다음 단위에서 구현한다. 일반 Scalar는 전달 값이다. 개별 비트·배열·컬렉션이 같은 저장 표현을 공유할지는 실제 접근, 공간, 할당 시험으로 결정한다.

## 초기화와 clear

DDS-XTypes 1.3 §7.2.2.4.4.7 Table 9 및 §7.2.2.4.4.9에 따라 선택은 MemberView::default_selection의 선언 site를 사용한다. import로 소실된 기본값 provenance는 Unknown이다. §7.5.2.11.3의 clear 계열에서 동일한 선택을 다시 사용한다.

| 선택 | 값이 입력된 경우 | 값이 생략된 경우 | 해당 값을 clear할 때 |
| --- | --- | --- | --- |
| Absent | 값을 검증하여 present로 설정 | optional absent | absent |
| Explicit, AliasDefault | 명시 입력을 검증 | 스키마가 선택한 typed 값으로 초기화 | 같은 typed 값 |
| TypeDefault | 명시 입력을 검증 | 지원하는 종류의 규범 type default | 같은 type default |
| Unknown | 명시 입력을 검증 | 내부 Unsupported, 이전 발행 상태 유지 | 내부 Unsupported, 이전 값 유지 |

정상 표본에는 각 필수 필드의 값이 있다. 모든 필수 입력을 받는 경로는 Unknown 기본값이 있는 선언도 취급할 수 있다. 생략을 허용하는 경로는 실제 초기화가 필요한 필수 필드에서만 Unsupported를 반환한다. Unknown을 표시하는 임의 값이나 숨은 type default를 표본에 넣지 않는다. 미지원 종류, 예산 초과와 allocation 실패는 내부 오류 정책에 따라 build 전 단계에서 보고한다. range 진단이나 wire의 TryConstruct 정책은 별도의 소비자다.

create, resize, clear_all, clear_nonkey와 decode는 연산이 영향을 주는 전체 범위의 주소, 초기값, loan 및 예산을 확인한 뒤 발행한다. Undo 저장이 필요하면 쓰기 전에 준비하거나 별도 후보에서 작업한다. clone은 독립 값 스냅샷과 소유자 identity를 가진다. 명시 쓰기, 실패, 동등성·직렬화 결과의 범위는 구현마다 실제 시험한다.

## Loan 상태와 소유권

DDS-XTypes 1.3 §7.5.2.11.7 pp.207–208이 기준이다. 한 표본 객체는 한 번에 하나를 빌려준다. 반환은 그 표본과 대여 객체가 일치해야 한다. 내부에는 소유자 identity, 주소와 발행 generation이 있는 이동 전용 핸들을 사용한다. 소유자 이동은 동일 identity를 이어받고 clone은 다른 identity를 가진다. generation이 재사용되기 전에 새 identity를 마련하거나 예산 오류를 반환한다. 빌린 값의 접근이 가능한 동안 저장 수명을 유지하고 반환이 끝나면 핸들을 무효화한다.

| 현재 상태와 요청 | 결과 | 상태 |
| --- | --- | --- |
| 대여 없음, 존재하는 값 loan | 값 view 반환 | 현재 owner·generation의 대여 하나 |
| 대여 없음, 없는 값 loan | nil | 대여 없음 |
| 대여 중, 두 번째 loan | nil | 현재 대여 유지 |
| 대여 중, 동일 owner·generation 반환 | 성공 | 대여 없음, 반환 핸들 무효 |
| 다른 owner, 이미 반환 또는 stale generation 반환 | PSM PRECONDITION_NOT_MET | 기존 대여 유지 |
| 대여 중, 해당 주소 또는 저장을 무효화하는 편집 | 내부 Precondition | 기존 저장과 대여 유지 |
| 대여 중, 독립 주소의 안전한 편집 | 구현별 독립성 증명 후 허용 | 현재 대여 유지 |

선택적 C++ 내부 RAII 핸들은 정상 반환을 위임할 수 있다. PSM에서는 표준 loan 객체와 명시적 반환을 매핑한다. 정확한 오류 반환과 nil 표현은 각 PSM 구현 시 대조한다. 동기화는 mutable 표본 호출자가 책임진다. 대여 내부 변경은 같은 값을 통과하므로 복사 기반 get/set과 별도 검증한다. §7.5.2.11.5 표본 비교와 §7.5.2.11.6 item count는 가시 상태와 실제 값을 사용한다. 스키마 조회만으로 가시 순서를 구성하지 않는다.

## 검증 순서

T1 첫 수직 시험은 type default, 명시값, optional absent, Unknown 생략 거부와 명시값을 넣은 성공, 조회 또는 clear 실패 시 기존 표본 보존을 다룬다. 이후 대여 상태표의 모든 전이, 깊은 복제와 후속 원본 변경, 잘못된 owner·stale·중복 반환, 원본 이동, 재할당 및 allocation 실패 후 재시도를 실측과 함께 검증한다. 이 문서는 실행 증거로 산입하지 않는다.
