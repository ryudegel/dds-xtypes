#pragma once
#include <array>
#include <cstdint>
#include <stdexcept>
#include <string_view>
#include <string>
#include <vector>
#include <algorithm>

namespace dds::xtypes::detail {
// Exact finite decimal -> IEEE 754 binary128 (MSB first), round-to-nearest
// ties-to-even. No host floating-point type or platform extension required.
class Binary128Literal final {
    static void charge(std::size_t& steps,std::size_t count) {
        if (count>steps) throw std::length_error("binary128 work budget");
        steps-=count;
    }
    class UInt {
    public:
        explicit UInt(std::uint32_t value=0) {if (value) words_.push_back(value);}
        bool zero() const noexcept {return words_.empty();}
        std::size_t bits() const noexcept {
            if (zero()) return 0;
            auto top=words_.back();std::size_t n=32*(words_.size()-1);
            while (top) {++n;top>>=1;}return n;
        }
        void mul_add(std::uint32_t factor,std::uint32_t add,std::size_t& steps) {
            charge(steps,words_.size()+1);std::uint64_t carry=add;
            for (auto& word:words_) {
                carry+=std::uint64_t(word)*factor;word=static_cast<std::uint32_t>(carry);carry>>=32;
            }
            if (carry) words_.push_back(static_cast<std::uint32_t>(carry));
        }
        UInt shifted(unsigned shift,std::size_t& steps) const {
            UInt result;if (zero()) return result;
            const auto whole=shift/32,part=shift%32;
            charge(steps,words_.size()+whole+1);result.words_.resize(whole,0);
            std::uint64_t carry=0;
            for (auto word:words_) {
                carry|=std::uint64_t(word)<<part;result.words_.push_back(static_cast<std::uint32_t>(carry));carry>>=32;
            }
            if (carry) result.words_.push_back(static_cast<std::uint32_t>(carry));
            return result;
        }
        int compare(const UInt& other,std::size_t& steps) const {
            charge(steps,1);if (words_.size()!=other.words_.size()) return words_.size()<other.words_.size()?-1:1;
            for (std::size_t i=words_.size();i>0;--i) {
                charge(steps,1);if (words_[i-1]!=other.words_[i-1]) return words_[i-1]<other.words_[i-1]?-1:1;
            }
            return 0;
        }
        void subtract(const UInt& other,std::size_t& steps) {
            charge(steps,words_.size());std::uint64_t borrow=0;
            for (std::size_t i=0;i<words_.size();++i) {
                const auto rhs=(i<other.words_.size()?std::uint64_t(other.words_[i]):0)+borrow;
                const auto lhs=std::uint64_t(words_[i]);words_[i]=static_cast<std::uint32_t>(lhs-rhs);borrow=lhs<rhs?1u:0u;
            }
            while (!words_.empty() && !words_.back()) words_.pop_back();
        }
        std::uint32_t divide(std::uint32_t divisor,std::size_t& steps) {
            charge(steps,words_.size());std::uint64_t remainder=0;
            for (std::size_t i=words_.size();i>0;--i) {
                const auto n=(remainder<<32)|words_[i-1];words_[i-1]=static_cast<std::uint32_t>(n/divisor);remainder=n%divisor;
            }
            while (!words_.empty() && !words_.back()) words_.pop_back();
            return static_cast<std::uint32_t>(remainder);
        }
    private:
        std::vector<std::uint32_t> words_;
    };
    static bool digit(char c) noexcept {return c>='0' && c<='9';}
    static void power10(UInt& n,unsigned power,std::size_t& steps) {
        while (power>=9) {n.mul_add(1000000000u,0,steps);power-=9;}
        std::uint32_t factor=1;while (power--) factor*=10;
        n.mul_add(factor,0,steps);
    }
public:
    using Bits=std::array<std::uint8_t,16>;
    // 36 significant decimal digits suffice for round-trip of 113-bit binary
    // precision. Round an exact scaled rational, not a host approximation.
    static std::string format(const Bits& bits,std::size_t& steps);
    static Bits parse(std::string_view text,std::size_t& steps);
};
} // namespace dds::xtypes::detail
