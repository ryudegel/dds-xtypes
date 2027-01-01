// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/AnnotationLiteral.hpp>
#include <dds/xtypes/detail/Binary128Literal.hpp>
#include <algorithm>
#include <stdexcept>
#include <vector>

namespace dds::xtypes::detail {

// 평가된 annotation literal과 IEEE binary128 변환의 기존 정확도 및 작업량 계약을 유지한다.
AnnotationValue AnnotationLiteral::parse_integer(std::string_view text,bool signed_value,std::size_t& steps) {
        if (text.size()>steps) throw std::length_error("annotation literal byte-work budget");
        steps-=text.size();return integer(text,signed_value);
    }

AnnotationValue AnnotationLiteral::parse_floating(Kind kind,std::string_view text,std::size_t& steps) {
        if(kind==Kind::Float128)return Binary128Literal::parse(text,steps);
        if(text.size()>steps)throw std::length_error("annotation floating literal byte-work budget");
        steps-=text.size();
        if(kind==Kind::Float32)return floating<float>(text);
        if(kind==Kind::Float64)return floating<double>(text);
        throw UnsupportedAnnotationLiteral();
    }

AnnotationValue AnnotationLiteral::parse_representation_mask(std::string_view text,std::size_t& steps) {
        if (text=="XCDR1" || text=="XML" || text=="XCDR2") {
            if (text.size()>steps) throw std::length_error("representation mask literal budget");
            steps-=text.size();return std::uint64_t{text=="XCDR1"?1u:text=="XML"?2u:4u};
        }
        auto value=parse_integer(text,false,steps);
        if (std::get<std::uint64_t>(value)>(std::numeric_limits<std::uint32_t>::max)())
            throw std::invalid_argument("representation mask literal");
        return value;
    }

AnnotationValue AnnotationLiteral::parse_parameter(const AnnotationDeclaration& declaration,std::size_t index,
            std::string_view text,std::size_t& steps) {
        if (declaration.is_representation_mask(index)) return parse_representation_mask(text,steps);
        return parse(*declaration.arena(),declaration.parameters().at(index).type,text,steps);
    }

AnnotationValue AnnotationLiteral::parse_string_content(Kind kind,std::string_view text,std::size_t& steps) {
        if(kind!=Kind::String8 && kind!=Kind::String16)throw std::invalid_argument("annotation string kind");
        if(!valid_utf8_no_nul(text))throw std::invalid_argument("annotation literal UTF-8");
        const bool wide=kind==Kind::String16;std::size_t pos=0;
        std::string narrow;std::u16string utf16;
        while (pos<text.size()) {
            const auto cp=scalar(text,pos,wide,'"',steps);
            if (!cp) throw std::invalid_argument("annotation string NUL");
            if (wide) {
                if (cp<=0xffff) utf16.push_back(static_cast<char16_t>(cp));
                else {const auto n=cp-0x10000;utf16.push_back(static_cast<char16_t>(0xd800+(n>>10)));
                    utf16.push_back(static_cast<char16_t>(0xdc00+(n&0x3ff)));}
            } else append_utf8(narrow,cp);
        }
        if (wide) return utf16;
        return narrow;
    }

AnnotationValue AnnotationLiteral::parse_character_content(Kind kind,std::string_view text,std::size_t& steps) {
        if(kind!=Kind::Char8 && kind!=Kind::Char16)throw std::invalid_argument("annotation character kind");
        if(text.size()>steps)throw std::length_error("annotation character literal byte-work budget");
        steps-=text.size();
        if(!valid_utf8_no_nul(text))throw std::invalid_argument("annotation literal UTF-8");
        return character(text,kind==Kind::Char16,steps);
    }

AnnotationValue AnnotationLiteral::parse(const TypeArena& arena,NodeId id,std::string_view text,std::size_t& steps) {
        if (text.size()>steps) throw std::length_error("annotation literal byte-work budget");
        steps-=text.size();
        if (!valid_utf8_no_nul(text)) throw std::invalid_argument("annotation literal UTF-8");
        for (;;) {
            debit(steps);const auto& spec=arena.at(id);
            if (const auto* alias=std::get_if<AliasSpec>(&spec)) {id=alias->base;continue;}
            if (const auto* primitive=std::get_if<PrimitiveSpec>(&spec)) {
                switch (primitive->kind) {
                case Kind::Boolean:
                    if (text=="TRUE") return true;
                    if (text=="FALSE") return false;
                    throw std::invalid_argument("annotation Boolean literal");
                case Kind::Int8:case Kind::Int16:case Kind::Int32:case Kind::Int64:return integer(text,true);
                case Kind::Byte:case Kind::UInt8:case Kind::UInt16:case Kind::UInt32:case Kind::UInt64:return integer(text,false);
                case Kind::Float32:return floating<float>(text);
                case Kind::Float64:return floating<double>(text);
                case Kind::Float128:return Binary128Literal::parse(text,steps);
                case Kind::Char8:case Kind::Char16:return character(text,primitive->kind==Kind::Char16,steps);
                default:throw UnsupportedAnnotationLiteral();
                }
            }
            if (const auto* s=std::get_if<StringSpec>(&spec))
                return parse_string_content(s->kind,text,steps);
            if (const auto* e=std::get_if<EnumSpec>(&spec)) {
                // IDL enumerators belong to the enclosing scope, not the enum name.
                const auto sep=e->name.rfind("::");
                const auto scope=sep==std::string::npos?std::string_view{}:std::string_view(e->name).substr(0,sep);
                const auto split=text.rfind("::");
                auto literal=text;
                if (split!=std::string_view::npos) {
                    auto prefix=text.substr(0,split);
                    if (prefix.substr(0,2)=="::") prefix.remove_prefix(2);
                    auto expected=scope;if (expected.substr(0,2)=="::") expected.remove_prefix(2);
                    if (prefix!=expected) throw UnsupportedAnnotationLiteral();
                    literal=text.substr(split+2);
                }
                for (const auto& item:e->literals) {
                    debit(steps);if (item.name==literal) return std::int64_t(item.value);
                }
                throw std::invalid_argument("annotation enum literal");
            }
            throw UnsupportedAnnotationLiteral();
        }
    }

std::string AnnotationLiteral::format(const TypeArena& arena,NodeId id,const AnnotationValue& value,std::size_t& steps) {
        std::size_t bytes=1024*1024;
        AnnotationDeclaration::validate_constant(arena,id,value,bytes,steps);
        for (;;) {
            debit(steps);const auto& spec=arena.at(id);
            if (const auto* alias=std::get_if<AliasSpec>(&spec)) {id=alias->base;continue;}
            if (const auto* p=std::get_if<PrimitiveSpec>(&spec)) {
                switch (p->kind) {
                case Kind::Boolean:return std::get<bool>(value)?"TRUE":"FALSE";
                case Kind::Int8:case Kind::Int16:case Kind::Int32:case Kind::Int64:return std::to_string(std::get<std::int64_t>(value));
                case Kind::Byte:case Kind::UInt8:case Kind::UInt16:case Kind::UInt32:case Kind::UInt64:return std::to_string(std::get<std::uint64_t>(value));
                case Kind::Float32:return format_float(std::get<float>(value));
                case Kind::Float64:return format_float(std::get<double>(value));
                case Kind::Float128:return Binary128Literal::format(std::get<Binary128Literal::Bits>(value),steps);
                case Kind::Char8:case Kind::Char16: {
                    const auto cp=static_cast<std::uint32_t>(std::get<std::uint64_t>(value));
                    if (cp>=0xd800 && cp<=0xdfff) throw std::invalid_argument("annotation Unicode scalar");
                    std::string out;append_literal(out,cp,'\'');return out;
                }
                default:throw UnsupportedAnnotationLiteral();
                }
            }
            if (const auto* str=std::get_if<StringSpec>(&spec)) {
                std::string out;
                if (str->kind==Kind::String8) {
                    const auto& text=std::get<std::string>(value);
                    for (unsigned char c:text) {debit(steps);if (c>=0x80) out.push_back(static_cast<char>(c));else append_literal(out,c,'"');}
                } else {
                    const auto& text=std::get<std::u16string>(value);
                    for (std::size_t i=0;i<text.size();++i) {
                        debit(steps);std::uint32_t cp=text[i];
                        if (cp>=0xd800 && cp<=0xdbff) {debit(steps);cp=0x10000+((cp-0xd800)<<10)+(text[++i]-0xdc00);}
                        append_literal(out,cp,'"');
                    }
                }
                return out;
            }
            if (const auto* e=std::get_if<EnumSpec>(&spec)) {
                for (const auto& literal:e->literals) {
                    debit(steps);if (literal.value==std::get<std::int64_t>(value)) return literal.name;
                }
            }
            throw UnsupportedAnnotationLiteral();
        }
    }

namespace {
    static void binary128_charge(std::size_t& steps,std::size_t count) {
        if (count>steps) throw std::length_error("binary128 work budget");
        steps-=count;
    }
    class Binary128UInt {
    public:
        explicit Binary128UInt(std::uint32_t value=0) {if (value) words_.push_back(value);}
        bool zero() const noexcept {return words_.empty();}
        std::size_t bits() const noexcept {
            if (zero()) return 0;
            auto top=words_.back();std::size_t n=32*(words_.size()-1);
            while (top) {++n;top>>=1;}return n;
        }
        void mul_add(std::uint32_t factor,std::uint32_t add,std::size_t& steps) {
            binary128_charge(steps,words_.size()+1);std::uint64_t carry=add;
            for (auto& word:words_) {
                carry+=std::uint64_t(word)*factor;word=static_cast<std::uint32_t>(carry);carry>>=32;
            }
            if (carry) words_.push_back(static_cast<std::uint32_t>(carry));
        }
        Binary128UInt shifted(unsigned shift,std::size_t& steps) const {
            Binary128UInt result;if (zero()) return result;
            const auto whole=shift/32,part=shift%32;
            binary128_charge(steps,words_.size()+whole+1);result.words_.resize(whole,0);
            std::uint64_t carry=0;
            for (auto word:words_) {
                carry|=std::uint64_t(word)<<part;result.words_.push_back(static_cast<std::uint32_t>(carry));carry>>=32;
            }
            if (carry) result.words_.push_back(static_cast<std::uint32_t>(carry));
            return result;
        }
        int compare(const Binary128UInt& other,std::size_t& steps) const {
            binary128_charge(steps,1);if (words_.size()!=other.words_.size()) return words_.size()<other.words_.size()?-1:1;
            for (std::size_t i=words_.size();i>0;--i) {
                binary128_charge(steps,1);if (words_[i-1]!=other.words_[i-1]) return words_[i-1]<other.words_[i-1]?-1:1;
            }
            return 0;
        }
        void subtract(const Binary128UInt& other,std::size_t& steps) {
            binary128_charge(steps,words_.size());std::uint64_t borrow=0;
            for (std::size_t i=0;i<words_.size();++i) {
                const auto rhs=(i<other.words_.size()?std::uint64_t(other.words_[i]):0)+borrow;
                const auto lhs=std::uint64_t(words_[i]);words_[i]=static_cast<std::uint32_t>(lhs-rhs);borrow=lhs<rhs?1u:0u;
            }
            while (!words_.empty() && !words_.back()) words_.pop_back();
        }
        std::uint32_t divide(std::uint32_t divisor,std::size_t& steps) {
            binary128_charge(steps,words_.size());std::uint64_t remainder=0;
            for (std::size_t i=words_.size();i>0;--i) {
                const auto n=(remainder<<32)|words_[i-1];words_[i-1]=static_cast<std::uint32_t>(n/divisor);remainder=n%divisor;
            }
            while (!words_.empty() && !words_.back()) words_.pop_back();
            return static_cast<std::uint32_t>(remainder);
        }
    private:
        std::vector<std::uint32_t> words_;
    };
    static bool binary128_digit(char c) noexcept {return c>='0' && c<='9';}
    static void binary128_power10(Binary128UInt& n,unsigned power,std::size_t& steps) {
        while (power>=9) {n.mul_add(1000000000u,0,steps);power-=9;}
        std::uint32_t factor=1;while (power--) factor*=10;
        n.mul_add(factor,0,steps);
    }
} // namespace

std::string Binary128Literal::format(const Bits& bits,std::size_t& steps) {
        const unsigned encoded=(unsigned(bits[0]&0x7f)<<8)|bits[1];
        if (encoded==0x7fff) throw std::invalid_argument("nonfinite binary128 literal");
        const bool negative=(bits[0]&0x80)!=0;
        Binary128UInt n(encoded?1u:0u);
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
            binary128_charge(steps,digits.size());exponent=static_cast<int>(digits.size())-static_cast<int>(scale)-1;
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
            Binary128UInt den(1);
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
            auto lower=den.shifted(0,steps);binary128_power10(lower,35,steps);
            while (n.compare(lower,steps)<0) {n.mul_add(10,0,steps);--exponent;}
            auto upper=lower.shifted(0,steps);upper.mul_add(10,0,steps);
            while (n.compare(upper,steps)>=0) {
                den.mul_add(10,0,steps);upper.mul_add(10,0,steps);++exponent;
            }
            Binary128UInt quotient;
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
            binary128_charge(steps,digits.size());
            if (digits.size()>36) {digits.resize(36);++exponent;}
        }
        while (digits.size()>1 && digits.back()=='0') digits.pop_back();
        std::string result=negative?"-":"";result+=digits[0];result+='.';
        result+=digits.size()==1?"0":digits.substr(1);result+='e';result+=std::to_string(exponent);return result;
    }

Binary128Literal::Bits Binary128Literal::parse(std::string_view text,std::size_t& steps) {
        if (text.size()>256) throw std::length_error("binary128 literal length");
        binary128_charge(steps,text.size()+1);
        std::size_t pos=0;bool negative=false;
        if (!text.empty() && (text.front()=='+' || text.front()=='-')) {negative=text.front()=='-';++pos;}
        Binary128UInt num;int fraction=0,significant=0;bool seen=false,point=false;
        for (;pos<text.size();++pos) {
            const auto c=text[pos];
            if (c=='.' && !point) {point=true;continue;}
            if (!binary128_digit(c)) break;
            seen=true;if (point) ++fraction;
            if (significant || c!='0') ++significant;
            num.mul_add(10,static_cast<std::uint32_t>(c-'0'),steps);
        }
        bool exponent=false;int exp=0;
        if (pos<text.size() && (text[pos]=='e' || text[pos]=='E')) {
            exponent=true;++pos;bool neg_exp=false;
            if (pos<text.size() && (text[pos]=='+' || text[pos]=='-')) {neg_exp=text[pos]=='-';++pos;}
            const auto start=pos;
            while (pos<text.size() && binary128_digit(text[pos])) {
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
        Binary128UInt den(1);
        if (power>=0) binary128_power10(num,static_cast<unsigned>(power),steps);
        else binary128_power10(den,static_cast<unsigned>(-power),steps);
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

} // namespace dds::xtypes::detail
