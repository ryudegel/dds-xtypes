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
    static std::string format(const Bits& bits,std::size_t& steps) {
        const unsigned encoded=(unsigned(bits[0]&0x7f)<<8)|bits[1];
        if (encoded==0x7fff) throw std::invalid_argument("nonfinite binary128 literal");
        const bool negative=(bits[0]&0x80)!=0;
        UInt n(encoded?1u:0u);
        for (std::size_t i=2;i<bits.size();++i) n.mul_add(256,bits[i],steps);
        if (n.zero()) return negative?"-0.0":"0.0";
        const int shift=(encoded?static_cast<int>(encoded)-16383:-16382)-112;
        std::string digits;
        int exponent=0;
        // Small binary shifts have a short exact expansion; retain the
        // original faster path for these common values.
        if (shift>=-512 && shift<=512) {
            unsigned scale=0;
            if (shift>=0) n=n.shifted(static_cast<unsigned>(shift),steps);
            else {
                scale=static_cast<unsigned>(-shift);auto power=scale;
                while (power>=13) {n.mul_add(1220703125u,0,steps);power-=13;}
                std::uint32_t factor=1;while (power--) factor*=5;n.mul_add(factor,0,steps);
            }
            std::vector<std::uint32_t> groups;
            while (!n.zero()) groups.push_back(n.divide(1000000000u,steps));
            digits=std::to_string(groups.back());
            for (std::size_t i=groups.size()-1;i>0;--i) {
                const auto part=std::to_string(groups[i-1]);digits.append(9-part.size(),'0');digits+=part;
            }
            charge(steps,digits.size());exponent=static_cast<int>(digits.size())-static_cast<int>(scale)-1;
            if (digits.size()>36) {
                const bool up=digits[36]>'5' || (digits[36]=='5' && ((digits[35]-'0')%2!=0 ||
                    digits.find_first_not_of('0',37)!=std::string::npos));
                digits.resize(36);
                if (up) {
                    auto i=digits.size();while (i && digits[i-1]=='9') {digits[i-1]='0';--i;}
                    if (i) ++digits[i-1];else {digits[0]='1';++exponent;}
                }
            }
        } else {
            // The fixed-point estimate is only a starting point. Exact integer
            // comparisons correct it, including at powers of ten.
            const int binary_exponent=static_cast<int>(n.bits())-1+shift;
            const std::int64_t estimate=std::int64_t(binary_exponent)*78913;
            exponent=static_cast<int>(estimate/262144);
            if (estimate<0 && estimate%262144) --exponent;
            const int decimal_scale=35-exponent;
            UInt den(1);
            auto power=static_cast<unsigned>(decimal_scale<0?-decimal_scale:decimal_scale);
            auto& factor_target=decimal_scale<0?den:n;
            while (power>=13) {factor_target.mul_add(1220703125u,0,steps);power-=13;}
            std::uint32_t factor=1;while (power--) factor*=5;
            factor_target.mul_add(factor,0,steps);
            const int binary_scale=shift+decimal_scale;
            if (binary_scale>=0) n=n.shifted(static_cast<unsigned>(binary_scale),steps);
            else den=den.shifted(static_cast<unsigned>(-binary_scale),steps);
            // n/den must be in [10^35,10^36) before rounding. Cancel
            // the large powers of two and avoid the full decimal expansion.
            auto lower=den.shifted(0,steps);power10(lower,35,steps);
            while (n.compare(lower,steps)<0) {n.mul_add(10,0,steps);--exponent;}
            auto upper=lower.shifted(0,steps);upper.mul_add(10,0,steps);
            while (n.compare(upper,steps)>=0) {
                den.mul_add(10,0,steps);upper.mul_add(10,0,steps);++exponent;
            }
            UInt quotient;
            const auto top=static_cast<int>(n.bits())-static_cast<int>(den.bits());
            for (int bit=top;bit>=0;--bit) {
                const auto divisor=den.shifted(static_cast<unsigned>(bit),steps);
                const bool set=n.compare(divisor,steps)>=0;
                if (set) n.subtract(divisor,steps);
                quotient.mul_add(2,set?1u:0u,steps);
            }
            const int half=n.shifted(1,steps).compare(den,steps);
            // Quotient parity is preserved by division into even-base groups.
            std::vector<std::uint32_t> groups;
            while (!quotient.zero()) groups.push_back(quotient.divide(1000000000u,steps));
            if (half>0 || (half==0 && (groups.front()&1u))) {
                std::size_t i=0;
                for (;i<groups.size();++i) {
                    if (++groups[i]!=1000000000u) break;
                    groups[i]=0;
                }
                if (i==groups.size()) groups.push_back(1);
            }
            digits=std::to_string(groups.back());
            for (std::size_t i=groups.size()-1;i>0;--i) {
                const auto part=std::to_string(groups[i-1]);digits.append(9-part.size(),'0');digits+=part;
            }
            charge(steps,digits.size());
            if (digits.size()>36) {digits.resize(36);++exponent;}
        }
        while (digits.size()>1 && digits.back()=='0') digits.pop_back();
        std::string result=negative?"-":"";result+=digits[0];result+='.';
        result+=digits.size()==1?"0":digits.substr(1);result+='e';result+=std::to_string(exponent);return result;
    }
    static Bits parse(std::string_view text,std::size_t& steps) {
        if (text.size()>256) throw std::length_error("binary128 literal length");
        charge(steps,text.size()+1);
        std::size_t pos=0;bool negative=false;
        if (!text.empty() && (text.front()=='+' || text.front()=='-')) {negative=text.front()=='-';++pos;}
        UInt num;int fraction=0,significant=0;bool seen=false,point=false;
        for (;pos<text.size();++pos) {
            const auto c=text[pos];
            if (c=='.' && !point) {point=true;continue;}
            if (!digit(c)) break;
            seen=true;if (point) ++fraction;
            if (significant || c!='0') ++significant;
            num.mul_add(10,static_cast<std::uint32_t>(c-'0'),steps);
        }
        bool exponent=false;int exp=0;
        if (pos<text.size() && (text[pos]=='e' || text[pos]=='E')) {
            exponent=true;++pos;bool neg_exp=false;
            if (pos<text.size() && (text[pos]=='+' || text[pos]=='-')) {neg_exp=text[pos]=='-';++pos;}
            const auto start=pos;
            while (pos<text.size() && digit(text[pos])) {
                if (exp<100000) exp=exp*10+(text[pos]-'0');
                ++pos;
            }
            if (pos==start) throw std::invalid_argument("binary128 exponent");
            if (neg_exp) exp=-exp;
        }
        if (!seen || (!point && !exponent) || pos!=text.size()) throw std::invalid_argument("binary128 decimal grammar");
        Bits result{};if (negative) result[0]=0x80;
        if (num.zero()) return result;
        const int power=exp-fraction,order=power+significant-1;
        if (order>4932 || order< -4966) throw std::invalid_argument("binary128 range");
        UInt den(1);
        if (power>=0) power10(num,static_cast<unsigned>(power),steps);
        else power10(den,static_cast<unsigned>(-power),steps);
        int e=static_cast<int>(num.bits())-static_cast<int>(den.bits());
        const int cmp=e>=0?num.compare(den.shifted(static_cast<unsigned>(e),steps),steps):
            num.shifted(static_cast<unsigned>(-e),steps).compare(den,steps);
        if (cmp<0) --e;
        if (e>16383 || e< -16495) throw std::invalid_argument("binary128 range");
        const int scale=112-(std::max)(e,-16382);
        if (scale>=0) num=num.shifted(static_cast<unsigned>(scale),steps);
        else den=den.shifted(static_cast<unsigned>(-scale),steps);
        Bits q{};
        for (int bit=112;bit>=0;--bit) {
            const auto divisor=den.shifted(static_cast<unsigned>(bit),steps);
            if (num.compare(divisor,steps)>=0) {
                num.subtract(divisor,steps);q[15-static_cast<unsigned>(bit)/8]|=static_cast<std::uint8_t>(1u<<(static_cast<unsigned>(bit)%8));
            }
        }
        const int half=num.shifted(1,steps).compare(den,steps);
        if (half>0 || (half==0 && (q[15]&1))) {
            for (std::size_t i=q.size();i>0;--i) {++q[i-1];if (q[i-1]) break;}
        }
        if (e>=-16382 && (q[1]&2)) {++e;q={};q[1]=1;}
        if (e>16383) throw std::invalid_argument("binary128 overflow");
        unsigned encoded=0;
        if (e>=-16382) encoded=static_cast<unsigned>(e+16383);
        else if (q[1]&1) encoded=1;
        else if (std::all_of(q.begin(),q.end(),[](auto v){return v==0;})) throw std::invalid_argument("binary128 underflow");
        q[0]=static_cast<std::uint8_t>((negative?0x80u:0u)|(encoded>>8));q[1]=static_cast<std::uint8_t>(encoded);
        return q;
    }
};
} // namespace dds::xtypes::detail
