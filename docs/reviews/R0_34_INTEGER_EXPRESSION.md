# Recovered bounded integer evaluator checkpoint

## 2026-12-10 — XML integer expression recovery verified (private evaluator only)
- Parent e677506f4323dd7676cb89609fdd77db453f485b. Recovered exact header 11ff06b45d8a172d219c7b255fdf41165302f48a; added standalone frontend/xml/integer_expression_test.cpp, blob 3703136463cda1d40abcb7f4e5e15c4faf8d1aa1. GCC and Clang ASan/UBSan/LSan each 1/1 direct executable passed, 52 positive/rejection checks; exact 15 dependency paths verified against candidate inventory. See docs/reviews/R0_34_INTEGER_EXPRESSION.md. No CMake wiring or XML integration yet.
- Candidate inventory 165 paths eec0611626ee53dc4de289affec289ad46b033bd; tested dependency manifest 64eb7b305299a153735988a511e0f04e994545ca. Historical whole regression 95/95 each at 8e47683, not rerun. Restored only required dependencies from earlier archive; lost interrupted workspace not claimed verified. Next: use scope registry for typed integer constants and XML bounds/labels; test actual URI/document integration and CMake targets. Stage 6 OPEN; independent review not requested.

The evaluator implements a bounded sign/magnitude integer subset, decimal/octal/hex literals via AnnotationLiteral, qualified-name lookup callback, arithmetic and nonnegative bitwise/shift operands, precedence, 32/64-bit width, checked narrowing. It does not claim full IDL constant expression semantics (negative bitwise, chained unary, noninteger types, typed constant promotions, XML scope integration remain outside this checkpoint).

Actual direct test commands from recovered candidate root:

```sh
g++ -std=c++17 -O0 -g0 -Wall -Wextra -Wpedantic -Wshadow -Werror -Iinclude -MMD frontend/xml/integer_expression_test.cpp -o integer_test && ./integer_test
clang++ -std=c++17 -O0 -g0 -Wall -Wextra -Wpedantic -Wshadow -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude -MMD frontend/xml/integer_expression_test.cpp -o integer_san && ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ./integer_san
```

Both exit zero, stdout bounded integer expressions passed; no sanitizer diagnostics. All 15 paths in union of compiler .d files have exact hashes matching candidate inventory. No whole build, installed package, Windows/vendor or independent review. This is not a completed XML feature. No main/stable/CDR changes or Actions.
