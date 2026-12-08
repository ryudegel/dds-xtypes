# R0.34-Binary128Literal — portable decimal conversion and native literal formatting

Parent 421b9c45a05f32557d0512aa3e2211da7c048351, tree 4ec9869754296406d6a0ce496f1936c8cf5204d2. Actual HEAD matched; staged local partial mirror checkpoint updated against parent source manifest 2bd710e901851b98946abe0b6a33eddba5795b41. Current actual-file 109-entry Git blob manifest independently calculated locally and matched remote candidate. Local Git checkpoint is not upstream history.

## Normative scope and limits
OMG DDS-XTypes 1.3 formal/2020-02-04 §7.5.2.3.5 (printed p186), §7.5.2.7.3 (printed p192) evaluated IDL literals and omission of enclosing quotation marks, text inspected from https://www.omg.org/spec/DDS-XTypes/1.3/PDF#page=201 ; screenshot PDF index200 attempted but unavailable. Existing canonical MSB-first 16-byte Float128 model unchanged. Native conversion supports finite evaluated decimal grammar, not arbitrary source expressions or every IDL lexical dialect. Round-to-nearest ties-to-even explicitly chosen for exact rational conversion; nonzero inputs rounding to zero and overflow are rejected, consistent with the prior finite Float32/64 conversion profile. No NaN/Inf string syntax, no preservation of nonfinite typed values by formatting, no platform long-double approximation. Input cap 256 bytes for binary128 matches native annotation descriptor cap; direct MemberDescriptor future users may require a different cap. Native explicit work budget bounds arithmetic operations logically, not exact elapsed time or process RSS. Formatter uses bounded exact expansion up to binary128 exponent domain; extreme values can require a larger work budget than parsing (tests use 3 million). Full scope and grammar conformance and runtime ABI/Windows validation remain open.

## Implementation
- Binary128Literal.hpp uses private unsigned multiword integer with 32-bit limbs and 64-bit intermediate arithmetic. Parse decimal coefficient and exponent, build exact integer ratio, find binary exponent, extract 113-bit significand, round with remainder and tie parity, handle subnormal rounding/normal carry/overflow, return canonical sign/exponent/fraction bytes. No dependency on Boost, libquadmath, native long double or compiler-specific __int128. Binary128 formatting reconstructs exact decimal expansion using power-of-five multiplication and decimal group division; rounds to at most 36 significant digits and emits scientific decimal representation. Signed zero retained. Conversion is for descriptor metadata, not CDR wire hot path.
- AnnotationLiteral::format validates declared type and value first, traverses aliases and formats Boolean, signed/unsigned integers, Char8/16, UTF-8/UTF-16 strings, finite Float32/64/128 and enum names; controls, delimiters and escapes use prior decoder profile. Floating to_chars result always contains decimal point or exponent. Simple enum name emitted, not full scoped name binding. No exact spelling or presence reconstruction, no immutable attachment persistence. Native string output may exceed 256-byte descriptor bounds; future caller must enforce its own descriptor string cap rather than truncate. Same model and validation engine reused.
- Existing descriptor parse supports Float128 via shared parser; previous unsupported checks updated. Added portable fixtures for signed zero, 1/2, ties at 1+2^-113 and 1+3*2^-113, min subnormal, min normal, max finite; exact bit round-trip, malformed/overflow/underflow/length/work limit rejection and scalar formatting/UTF-16/escape round-trip. No exhaustive all-pattern proof, fault injection, fuzz, performance or cross-platform result.

## Actual verification and development efficiency
GCC14.2 Release, Clang17 Debug ASan/UBSan/LSan dynamic_type 10/10 CTest each (9 executables plus dependency check), GCC elapsed 0.13 s and Clang 1.24 s (test execution time only). Both retained Ninja build trees initially no work. CMake configuration re-run for one added standalone header; three existing objects rebuilt (AnnotationLiteral header, AnnotationStringDescriptor header, descriptor test), one new Binary128Literal header object, one link, 12 existing objects reused per compiler. Final Ninja both no work. Git staged diff --check passed. Four actual changed source blobs matched uploaded blobs. 109 actual local source bytes hashed into candidate manifest. Last full repository regression c-20 historical.
CTest LastTest.log SHA256 GCC 67bddd008889c062875b742c64cb85356b0cc3aa9aac411ff56c242ef1fa65f6; Clang d667314ee6696c2112a364ea1b5d52c2b494d24f41541dc34da0286399047894.
Reproduce normal tests:
    cmake -S . -B build-gcc -G Ninja -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=dynamic_type -DCMAKE_BUILD_TYPE=Release
    cmake --build build-gcc -j2
    ctest --test-dir build-gcc --output-on-failure
Clang separate directory -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS="-g0 -fsanitize=address,undefined -fno-omit-frame-pointer". ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1.

## Independent numeric oracle (not an independent AI review)
GCC14.2 on Linux x86_64, system libquadmath strtoflt128 as separate implementation, test-only; no network, package install or project dependency. First ad hoc 3000-case generator matched 2998 finite nonzero inputs. Final deterministic explicit draw-order harness below checked 2992 finite nonzero decimal inputs (8 zero/overflow skipped) and 1000 finite raw-bit inputs, comparing all 16 canonical bytes and format/parse round-trip. All matched. Native byte reversal in oracle assumes little-endian x86_64; this is not a portable product test. No claim of exhaustive validation. Save source below to /tmp/xt-binary128-oracle.cpp (SHA256 fea0137046f16198b378a910f3c82c76479a01fabacab4978ff10874daef0e4b), then:
    g++ -std=c++17 -O2 -Iinclude /tmp/xt-binary128-oracle.cpp -lquadmath -o /tmp/xt-binary128-oracle
    /tmp/xt-binary128-oracle
Observed: 2992 decimal inputs; 1000 finite raw-bit inputs matched.

```cpp
#include <dds/xtypes/detail/Binary128Literal.hpp>
#include <quadmath.h>
#include <cstring>
#include <iostream>
#include <random>
using namespace dds::xtypes::detail;
int main() {
    std::mt19937_64 r(4829);
    unsigned decimal_count=0,bit_count=0;
    for (int i=0;i<3000;++i) {
        const auto first=r(),second=r();const auto exponent=int(r()%9900)-4970;
        const auto s=std::to_string(first)+"."+std::to_string(second)+"e"+std::to_string(exponent);
        const auto v=strtoflt128(s.c_str(),nullptr);
        if (isinfq(v)||v==0) continue;
        unsigned char bytes[16];std::memcpy(bytes,&v,16);
        std::size_t budget=1000000;const auto a=Binary128Literal::parse(s,budget);
        for (unsigned j=0;j<16;++j) if (a[j]!=bytes[15-j]) return 1;
        budget=3000000;const auto formatted=Binary128Literal::format(a,budget);
        budget=1000000;if (Binary128Literal::parse(formatted,budget)!=a) return 2;
        ++decimal_count;
    }
    for (int i=0;i<1000;++i) {
        Binary128Literal::Bits a{};for (auto& b:a) b=static_cast<std::uint8_t>(r());
        if ((a[0]&0x7f)==0x7f && a[1]==0xff) continue;
        std::size_t budget=3000000;const auto text=Binary128Literal::format(a,budget);
        const auto v=strtoflt128(text.c_str(),nullptr);unsigned char bytes[16];std::memcpy(bytes,&v,16);
        for (unsigned j=0;j<16;++j) if (a[j]!=bytes[15-j]) return 3;
        budget=1000000;if (Binary128Literal::parse(text,budget)!=a) return 4;
        ++bit_count;
    }
    std::cout<<decimal_count<<" decimal inputs; "<<bit_count<<" finite raw-bit inputs matched\n";
}
```

## Next
R0.34-Binary128Literal: portable C++17 exact finite decimal -> canonical MSB-first IEEE binary128 bits, integer rational quotient and round-to-nearest ties-to-even, reverse 36-significant-digit decimal formatting with exact expansion/decimal rounding; no long double, compiler-specific 128-bit integer or production third-party dependency. AnnotationLiteral now parses Float128 and formats supported scalar/string/enum/alias values via existing constant validation; preserves value, not original lexical spelling. Work budget, 256-byte binary128 input cap, finite-only grammar and rejected nonzero underflow-to-zero. Independent Linux x86_64 libquadmath oracle (test only) matched 2992 finite nonzero decimal inputs and 1000 finite raw-bit cases in deterministic run, including reverse round-trip; portable boundary/midpoint fixtures included. Four changed/new source/build/test files; 109-entry docs/reviews/R0_34_BINARY128_LITERAL_SOURCE_GIT_BLOBS.txt (ffd3b5f51652180d951823106d7e4ec46149613d), locally calculated actual-byte manifest matches remote candidate. GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan dynamic_type 10/10 CTest each; three old affected objects rebuilt, one new header object, 12 old objects reused, one link each, final Ninja no work. Last whole repository regression c-20 historical. See docs/reviews/R0_34_BINARY128_LITERAL.md. NEXT lexical annotation attachment persistence and reconstruction, full scoped enum/IDL lexical audit, normative TypeDescriptor/MemberDescriptor/DynamicType equality/consistency and Traditional/Modern facade/factory; full module gate then DynamicData. No complete public PSM, Windows/vendor/independent/fuzz/performance approval. No Actions, paid resources, external submissions, Windows package, main or dds-cdr changes.
