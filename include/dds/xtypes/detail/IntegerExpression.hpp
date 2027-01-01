// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <dds/xtypes/detail/AnnotationLiteral.hpp>
#include <dds/xtypes/detail/OperationBudget.hpp>
#include <algorithm>
#include <optional>
#include <limits>

namespace dds::xtypes::detail {
// Bounded IDL integer expression subset. Sign/magnitude avoids signed
// overflow and preserves the complete UInt64 literal domain on MSVC too.
// Negative bitwise operands are deliberately unsupported.
struct IntegerValue {
    std::uint64_t magnitude=0;
    bool negative=false;
};
class IntegerExpression {
    std::string_view rest_;
    std::size_t& steps_;
    unsigned width_;
    std::uint64_t max_;
    unsigned depth_=0;
    OperationBudget* nesting_budget_=nullptr;
    std::size_t nesting_limit_=64;
    static bool digit(char c) noexcept {return c>='0' && c<='9';}
    static bool letter(char c) noexcept {return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_';}
    [[noreturn]] static void bad() {throw std::invalid_argument("unsupported or invalid integer expression");}
    void space() {while(!rest_.empty() && (rest_.front()==' '||rest_.front()=='\t'||rest_.front()=='\r'||rest_.front()=='\n'))rest_.remove_prefix(1);}
    bool take(std::string_view s) {
        space();if(rest_.substr(0,s.size())!=s)return false;
        debit_validation_steps(steps_,1,"integer expression work limit");
        rest_.remove_prefix(s.size());return true;
    }
    IntegerValue checked(IntegerValue v) const {
        if(!v.magnitude)v.negative=false;
        if(v.magnitude>max_ || (v.negative && v.magnitude>(std::uint64_t{1}<<(width_-1))))bad();
        return v;
    }
    static IntegerValue neg(IntegerValue v) {if(v.magnitude)v.negative=!v.negative;return v;}
    IntegerValue add(IntegerValue a,IntegerValue b) const {
        if(a.negative==b.negative) {
            if(b.magnitude>max_-a.magnitude)bad();
            return checked({a.magnitude+b.magnitude,a.negative});
        }
        return checked(a.magnitude>=b.magnitude?IntegerValue{a.magnitude-b.magnitude,a.negative}:IntegerValue{b.magnitude-a.magnitude,b.negative});
    }
    template<class Lookup> IntegerValue primary(Lookup& lookup) {
        if(take("(")) {
            if(depth_>=nesting_limit_)throw std::length_error("integer expression nesting limit");
            std::optional<DepthGuard> guard;
            if(nesting_budget_){
                guard.emplace(*nesting_budget_);
                if(guard->status()!=Status::Ok)throw ValidationStepsExceeded("integer expression caller depth");
            }
            ++depth_;
            struct Restore {unsigned& value;~Restore(){--value;}} restore{depth_};
            const auto value=expression(lookup,0);if(!take(")"))bad();return value;
        }
        space();if(rest_.empty())bad();std::size_t n=0;
        if(digit(rest_.front())) {
            while(n<rest_.size()&&(digit(rest_[n])||letter(rest_[n])))++n;
            const auto token=rest_.substr(0,n);rest_.remove_prefix(n);
            if(token.size()>steps_)throw ValidationStepsExceeded("integer literal work limit");
            return checked({std::get<std::uint64_t>(AnnotationLiteral::parse_integer(token,false,steps_)),false});
        }
        if(rest_.substr(0,2)=="::")n=2;
        for(;;) {
            if(n>=rest_.size()||!letter(rest_[n]))bad();
            ++n;while(n<rest_.size()&&(letter(rest_[n])||digit(rest_[n])))++n;
            if(rest_.substr(n,2)!="::")break;
            n+=2;
        }
        const auto name=rest_.substr(0,n);rest_.remove_prefix(n);return checked(lookup(name));
    }
    template<class Lookup> IntegerValue unary(Lookup& lookup) {
        if(take("-"))return checked(neg(primary(lookup)));
        if(take("+"))return primary(lookup);
        if(take("~")) {const auto v=primary(lookup);if(v.negative)bad();return {max_^v.magnitude,false};}
        return primary(lookup);
    }
    static unsigned precedence(std::string_view op) {
        if(op=="|")return 1;
        if(op=="^")return 2;
        if(op=="&")return 3;
        if(op=="<<"||op==">>")return 4;
        if(op=="+"||op=="-")return 5;
        if(op=="*"||op=="/"||op=="%")return 6;
        return 0;
    }
    IntegerValue binary(IntegerValue a,std::string_view op,IntegerValue b) const {
        if(op=="+")return add(a,b);
        if(op=="-")return add(a,neg(b));
        if(op=="*") {
            if(b.magnitude && a.magnitude>max_/b.magnitude)bad();
            return checked({a.magnitude*b.magnitude,a.negative!=b.negative});
        }
        if(op=="/"||op=="%") {
            if(!b.magnitude)bad();
            return checked(op=="/"?IntegerValue{a.magnitude/b.magnitude,a.negative!=b.negative}:IntegerValue{a.magnitude%b.magnitude,a.negative});
        }
        if(a.negative||b.negative)bad();
        if(op=="|")return {a.magnitude|b.magnitude,false};
        if(op=="^")return {a.magnitude^b.magnitude,false};
        if(op=="&")return {a.magnitude&b.magnitude,false};
        if(b.magnitude>=width_)bad();
        if(op==">>")return {a.magnitude>>b.magnitude,false};
        if(op!="<<"||a.magnitude>(max_>>b.magnitude))bad();
        return {a.magnitude<<b.magnitude,false};
    }
    template<class Lookup> IntegerValue expression(Lookup& lookup,unsigned minimum) {
        auto lhs=unary(lookup);
        for(;;) {
            space();const auto two=rest_.substr(0,2);const auto op=(two=="<<"||two==">>")?two:rest_.substr(0,1);
            const auto p=precedence(op);if(!p||p<minimum)return lhs;
            (void)take(op);const auto rhs=expression(lookup,p+1);lhs=binary(lhs,op,rhs);
        }
    }
public:
    IntegerExpression(std::string_view text,unsigned width,std::size_t& steps)
        :IntegerExpression(text,width,steps,nullptr,64) {}
    IntegerExpression(std::string_view text,unsigned width,std::size_t& steps,
                      OperationBudget* nesting_budget,std::size_t syntax_depth)
        :rest_(text),steps_(steps),width_(width),max_(0),nesting_budget_(nesting_budget),
         nesting_limit_((std::min)(std::size_t{64},syntax_depth)) {
        if(width!=32&&width!=64)bad();
        max_=width==64?(std::numeric_limits<std::uint64_t>::max)():(std::uint64_t{1}<<width)-1;
        if(text.size()>4096)throw std::length_error("integer expression input limit");
        debit_validation_steps(steps_,text.size(),"integer expression input work");
    }
    template<class Lookup> IntegerValue evaluate(Lookup lookup) {
        const auto value=expression(lookup,0);space();if(!rest_.empty())bad();return value;
    }
    template<class T> static T narrow(IntegerValue value) {
        static_assert(std::is_integral_v<T> && !std::is_same_v<T,bool>);
        constexpr auto max=static_cast<std::uint64_t>((std::numeric_limits<T>::max)());
        if(value.negative) {
            if constexpr(!std::is_signed_v<T>) {
                bad();
            } else {
                if(value.magnitude>max+1)bad();
                if(value.magnitude==max+1)return (std::numeric_limits<T>::min)();
                return static_cast<T>(-static_cast<std::int64_t>(value.magnitude));
            }
        }
        if(value.magnitude>max)bad();
        return static_cast<T>(value.magnitude);
    }
};
// IDL과 XML이 같은 declared integer domain과 좁힘 검사를 사용한다.
inline unsigned integer_expression_width(Kind kind) {
        using K=Kind;
        switch(kind) {
        case K::Int8:case K::UInt8:case K::Byte:case K::Int16:case K::UInt16:case K::Int32:case K::UInt32:return 32;
        case K::Int64:case K::UInt64:return 64;
        default:throw std::invalid_argument("unsupported integer constant type");
        }
    }
inline void validate_integer_constant(Kind kind,IntegerValue value) {
        using K=Kind;using E=IntegerExpression;
        switch(kind) {
        case K::Int8:(void)E::narrow<std::int8_t>(value);break;
        case K::Byte:case K::UInt8:(void)E::narrow<std::uint8_t>(value);break;
        case K::Int16:(void)E::narrow<std::int16_t>(value);break;
        case K::UInt16:(void)E::narrow<std::uint16_t>(value);break;
        case K::Int32:(void)E::narrow<std::int32_t>(value);break;
        case K::UInt32:(void)E::narrow<std::uint32_t>(value);break;
        case K::Int64:(void)E::narrow<std::int64_t>(value);break;
        case K::UInt64:(void)E::narrow<std::uint64_t>(value);break;
        default:throw std::invalid_argument("unsupported integer constant type");
        }
    }
} // namespace dds::xtypes::detail
