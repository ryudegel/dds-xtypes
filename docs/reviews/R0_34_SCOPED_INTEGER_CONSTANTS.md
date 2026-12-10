# Scoped integer constant evaluator foundation

## 2026-12-10 — XML scoped integer constants source-session foundation
- Parent 5f92eefaa04c8e57bf1ee2970da8f369d6ca72bf; XTypes 1.3 §7.3.2.1.3: constants are compile-time evaluated, not Type System nodes. New private ScopedIntegerConstants uses existing ScopeRegistry and bounded IntegerExpression, source-order declarations, qualified lookup, declared integer type validation (8/16/32/64, Byte), rollback of unpublished value on registry failure. Negative bitwise and full IDL promotions/noninteger expressions remain outside supported subset. Whole failed parse must discard session including any introduced-name guards.
- GCC and Clang ASan/UBSan/LSan each direct scoped_integer_constants_test PASS, previous evaluator unchanged and its 1/1 each retained. Tests include nested modules, qualified and inherited lexical lookup, struct scope, range/overflow, duplicate, unresolved and self-references, shared budget and retry. 18 actual combined dependency hashes match candidate inventory; derived 167-path inventory 823958ada10656133a6e66f904e3a96930d90eab, tested manifest afc99b6dd3106504d92be62b37a5ebcf61afd897. No XML loader wiring or CMake target registration yet. Historical whole CTest 95/95 at 8e47683 not rerun. See docs/reviews/R0_34_SCOPED_INTEGER_CONSTANTS.md.
- Next connect actual XML const elements and bound/label values, test XML file/document and register CMake tests. Stage 6 OPEN; no independent review request or Actions/main/CDR modifications.

Actual direct build commands:
```sh
g++ -std=c++17 -O0 -g0 -Wall -Wextra -Wpedantic -Wshadow -Werror -Iinclude -MMD frontend/xml/scoped_integer_constants_test.cpp -o scoped && ./scoped
clang++ -std=c++17 -O0 -g0 -Wall -Wextra -Wpedantic -Wshadow -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude -MMD frontend/xml/scoped_integer_constants_test.cpp -o scoped_san && ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ./scoped_san
```
Both exit zero, stdout scoped integer constants passed, no sanitizer diagnostics. Exact local source from recovered archive limited to needed headers; combined 18 dependency paths match inventory. No full source rebuild, installed, native Windows or vendor validation. This is a frontend helper, not a completed XML constant loader.
