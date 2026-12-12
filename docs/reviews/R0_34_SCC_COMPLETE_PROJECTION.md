# Stage 6 — Complete decoded SCC / Minimal wire projection 연계

부모 `1f4a0fa8529ea1482f0fd35c39fd8ef9e1a34519`. DDS-XTypes 1.3 §7.3.4.9.2 step 4(b), §7.3.4.5 및 기존 R0_34_SCC_DIRECT_ORDER.md / R0_34_SCC_INPUT_POLICY.md의 제한 정책을 적용한다. 기존 표준 감사 결과를 재사용했으며 1.4 변경은 채택하지 않았다.

## 구현 및 범위
- `MinimalProjection::project_ordered_component`: 단일 작업량 예산, 기존 object projection 재사용, 슬롯 순서 유지.
- `MinimalXcdr2::verify_closed_component_projection`: 외부 TypeObject 의존성이 없는 단일 resolved SCC에 한해 길이/인덱스/비영 해시/카탈로그 경계를 검사하고 기존 Complete importer의 known-order 및 canonical string 정책을 사용한다. 기존 TypeArena가 inline/aggregate 재귀를 검사한다. Complete→Minimal identity 매핑을 해당 SCC로 제한하고, Minimal hash 및 실제 resolved 정규 바이트를 대조한다. 입력 카탈로그는 불변이다. 기존 dds-cdr Core 이외의 byte engine 또는 새 semantic model 없음.
- Complete의 출처와 hash는 호출자가 별도 확인해야 한다. Minimal은 원래 FQN/external 정보를 복구할 수 없으며 1.3 flag-mask 불일치에 대한 RequireAgreement 제한을 유지한다. ambiguous anonymous 이름, singleton, 다른 SCC/ordinary TypeObject 의존성, Complete wire/hash 및 SCC equivalence 승격은 이번 범위 밖이다. 단계별 work/byte 상한은 각각 적용되며 전체 누적 메모리 상한이 아니다. 성능 미측정.

## 실제 집중 검증
GCC 14.2 Debug 및 Clang 17 Debug ASan/UBSan/LSan, type_object CTest 각각 4/4. 독립 header target 및 module contract 포함. 초기 GCC 시험 코드의 동일 스코프 변수명 충돌을 수정 후 성공. 독립 Python MD5: items NameHash `691d502c`, 128-byte zero-hash fixture `6abbe34341f8a7ab2ce9244be50e`. resolved sequence 수신 후 Complete projection 대조, 양쪽 root index, 누락 group, 잘못된 index, byte/work 제한, 이름/경계 불일치, zero reference, 역순 슬롯, inline cycle, Minimal hash 불일치 및 재검증을 확인. Complete hash는 decoded-only 시험용 가짜 값이며 실제 Complete hash 검증 결과가 아니다.

명령: `cmake --build ../build-gcc -j2`; `ctest --test-dir ../build-gcc --output-on-failure`; `cmake --build ../build-clang -j2`; `ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir ../build-clang --output-on-failure`. Clang CXX flags `-fsanitize=address,undefined -fno-omit-frame-pointer -g0`. 기존 type_object build caches 재사용.

- `projection-gcc-build-final.log` SHA256 `1a9aa02c0cf0eff57fb9e2338cc87314e152ca89480a60c4029472dc27303a43`
- `projection-gcc-test.log` SHA256 `ff160f393cba176bc0f72d27ae99ea8002620c3831e9b5679afb5f63e35fe777`
- `projection-clang-build.log` SHA256 `c2bcb1fb4b59dac2bb64f3d3b76a2dfba41fd23b320300b7264e1d3a8f856e59`
- `projection-clang-test.log` SHA256 `13ef1b73a11983706718c10e6320a1c9087618791befe7b879124166231d9e1d`

Stage 6 OPEN 70%. 전체 CTest/설치 소비자 최신 트리 미실행, Windows/벤더/최종 독립 리뷰 미검증. 다음: Complete wire TypeIdentifier 및 TypeObject codec/해시, 실제 Complete evidence 연계와 남은 SCC 정책, TypeRef와 Traditional/Modern API. 원격 push/Actions 없음, main/stable/CDR 변경 없음.
