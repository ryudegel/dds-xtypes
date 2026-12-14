#pragma once
#include "Annotation.hpp"
#include "Binary128Literal.hpp"
#include <charconv>
#include <cmath>

namespace dds::xtypes::detail {
class UnsupportedAnnotationLiteral : public std::logic_error {
public:
    UnsupportedAnnotationLiteral():std::logic_error("annotation literal form not implemented") {}
};
// Evaluated, unquoted descriptor literals. Not a source expression parser.
// UTF-8 input is the existing native text profile; output uses the model's
// UTF-8/UTF-16 storage. Scope-dependent enum lookup is deliberately limited.
class AnnotationLiteral final {
public:
    // Native evaluated integer literal, independent of a fabricated type node.
    static AnnotationValue parse_integer(std::string_view text,bool signed_value,std::size_t& steps) {
        if (text.size()>steps) throw std::length_error("annotation literal byte-work budget");
        steps-=text.size();return integer(text,signed_value);
    }
    // 기존 descriptor의 십진 숫자 변환을 IDL source token에도 적용한다.
    // Float128 converter는 자체 token/가변 precision work 한도를 사용한다.
    static AnnotationValue parse_floating(Kind kind,std::string_view text,std::size_t& steps) {
        if(kind==Kind::Float128)return Binary128Literal::parse(text,steps);
        if(text.size()>steps)throw std::length_error("annotation floating literal byte-work budget");
        steps-=text.size();
        if(kind==Kind::Float32)return floating<float>(text);
        if(kind==Kind::Float64)return floating<double>(text);
        throw UnsupportedAnnotationLiteral();
    }
    // Evaluated mask literal for the exact data_representation signature.
    // Unknown future bits are preserved; source bitwise expressions are not parsed.
    static AnnotationValue parse_representation_mask(std::string_view text,std::size_t& steps) {
        if (text=="XCDR1" || text=="XML" || text=="XCDR2") {
            if (text.size()>steps) throw std::length_error("representation mask literal budget");
            steps-=text.size();return std::uint64_t{text=="XCDR1"?1u:text=="XML"?2u:4u};
        }
        auto value=parse_integer(text,false,steps);
        if (std::get<std::uint64_t>(value)>(std::numeric_limits<std::uint32_t>::max)())
            throw std::invalid_argument("representation mask literal");
        return value;
    }
    static AnnotationValue parse_parameter(const AnnotationDeclaration& declaration,std::size_t index,
            std::string_view text,std::size_t& steps) {
        if (declaration.is_representation_mask(index)) return parse_representation_mask(text,steps);
        return parse(*declaration.arena(),declaration.parameters().at(index).type,text,steps);
    }
    // IDL lexer에서 따옴표를 제거한 단일 literal과 descriptor가 같은 escape/Unicode 처리를 사용한다.
    static AnnotationValue parse_string_content(Kind kind,std::string_view text,std::size_t& steps) {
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
    // IDL quote와 wide prefix를 제거한 뒤 descriptor와 같은 escape/Unicode decoder를 사용한다.
    static AnnotationValue parse_character_content(Kind kind,std::string_view text,std::size_t& steps) {
        if(kind!=Kind::Char8 && kind!=Kind::Char16)throw std::invalid_argument("annotation character kind");
        if(text.size()>steps)throw std::length_error("annotation character literal byte-work budget");
        steps-=text.size();
        if(!valid_utf8_no_nul(text))throw std::invalid_argument("annotation literal UTF-8");
        return character(text,kind==Kind::Char16,steps);
    }
    static AnnotationValue parse(const TypeArena& arena,NodeId id,std::string_view text,std::size_t& steps) {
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
    // Deterministic evaluated representation; original spelling is not recovered.
    static std::string format(const TypeArena& arena,NodeId id,const AnnotationValue& value,std::size_t& steps) {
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
private:
    template<class T> static std::string format_float(T value) {
        if (!std::isfinite(value)) throw std::invalid_argument("nonfinite annotation literal");
        char buffer[64];const auto r=std::to_chars(buffer,buffer+sizeof(buffer),value,std::chars_format::general);
        if (r.ec!=std::errc{}) throw std::logic_error("annotation float formatting");
        std::string out(buffer,r.ptr);if (out.find_first_of(".eE")==std::string::npos) out+=".0";return out;
    }
    static void append_literal(std::string& out,std::uint32_t cp,char delimiter) {
        if (cp==static_cast<unsigned char>(delimiter) || cp=='\\') {out+='\\';out+=static_cast<char>(cp);}
        else if (cp<32 || cp==127) {
            constexpr char digits[]="0123456789ABCDEF";out+="\\x";out+=digits[cp>>4];out+=digits[cp&15];
        } else append_utf8(out,cp);
    }
    static void debit(std::size_t& steps) {
        if (!steps) throw std::length_error("annotation literal work budget");
        --steps;
    }
    static AnnotationValue integer(std::string_view text,bool signed_value) {
        bool negative=false;
        if (!text.empty() && (text.front()=='-' || text.front()=='+')) {negative=text.front()=='-';text.remove_prefix(1);}
        if (text.empty() || (negative && !signed_value)) throw std::invalid_argument("annotation integer sign");
        int base=10;
        if (text.size()>1 && text.front()=='0') {
            if (text[1]=='x' || text[1]=='X') {base=16;text.remove_prefix(2);} else base=8;
        }
        if (text.empty()) throw std::invalid_argument("annotation integer digits");
        std::uint64_t magnitude=0;
        const auto converted=std::from_chars(text.data(),text.data()+text.size(),magnitude,base);
        if (converted.ec!=std::errc{} || converted.ptr!=text.data()+text.size()) throw std::invalid_argument("annotation integer literal");
        if (!signed_value) return magnitude;
        constexpr auto max=static_cast<std::uint64_t>((std::numeric_limits<std::int64_t>::max)());
        if (magnitude>max+std::uint64_t(negative)) throw std::invalid_argument("annotation signed integer overflow");
        if (negative && magnitude==max+1) return (std::numeric_limits<std::int64_t>::min)();
        const auto value=static_cast<std::int64_t>(magnitude);return negative?-value:value;
    }
    static bool digit(char c) noexcept {return c>='0' && c<='9';}
    template<class T> static T floating(std::string_view text) {
        if (text.empty()) throw std::invalid_argument("annotation floating literal");
        std::size_t i=(text.front()=='+' || text.front()=='-')?1:0;
        const auto before=i;while (i<text.size() && digit(text[i])) ++i;
        bool digits=i!=before,point=false,exponent=false;
        if (i<text.size() && text[i]=='.') {
            point=true;++i;const auto start=i;while (i<text.size() && digit(text[i])) ++i;digits=digits || i!=start;
        }
        if (i<text.size() && (text[i]=='e' || text[i]=='E')) {
            exponent=true;++i;if (i<text.size() && (text[i]=='+' || text[i]=='-')) ++i;
            const auto start=i;while (i<text.size() && digit(text[i])) ++i;
            if (i==start) throw std::invalid_argument("annotation floating exponent");
        }
        if (!digits || (!point && !exponent) || i!=text.size()) throw std::invalid_argument("annotation floating grammar");
        if (text.front()=='+') text.remove_prefix(1);
        T value{};const auto r=std::from_chars(text.data(),text.data()+text.size(),value,std::chars_format::general);
        if (r.ec!=std::errc{} || r.ptr!=text.data()+text.size() || !std::isfinite(value))
            throw std::invalid_argument("annotation floating range");
        return value;
    }
    static std::uint64_t character(std::string_view text,bool wide,std::size_t& steps) {
        std::size_t pos=0;
        const auto cp=scalar(text,pos,wide,'\'',steps);
        if(pos!=text.size() || cp>(wide?0xffffu:0xffu))throw std::invalid_argument("annotation character range/count");
        return cp;
    }
    static unsigned hex(char c) noexcept {
        if (digit(c)) return static_cast<unsigned>(c-'0');
        const auto lower=ascii_lower(c);return lower>='a' && lower<='f'?static_cast<unsigned>(lower-'a'+10):16u;
    }
    static std::uint32_t scalar(std::string_view text,std::size_t& pos,bool wide,char delimiter,std::size_t& steps) {
        debit(steps);if (pos>=text.size()) throw std::invalid_argument("empty annotation character");
        auto c=static_cast<unsigned char>(text[pos++]);std::uint32_t cp=c;
        if (c=='\\') {
            if (pos==text.size()) throw std::invalid_argument("annotation escape");
            const char e=text[pos++];
            switch (e) {
            case 'n':cp=10;break;case 't':cp=9;break;case 'v':cp=11;break;case 'b':cp=8;break;
            case 'r':cp=13;break;case 'f':cp=12;break;case 'a':cp=7;break;
            case '\\':case '\'':case '"':case '?':cp=static_cast<unsigned char>(e);break;
            default: {
                unsigned base=8,max_digits=3;cp=0;
                if (e=='x' || e=='u') {
                    if (e=='u' && !wide) throw std::invalid_argument("narrow Unicode escape");
                    base=16;max_digits=e=='u'?4u:2u;
                } else --pos;
                unsigned n=0;
                while (pos<text.size() && n<max_digits && hex(text[pos])<base) {
                    cp=cp*base+hex(text[pos++]);++n;
                }
                if (!n || (e!='u' && cp>255)) throw std::invalid_argument("annotation numeric escape");
                break;
            }
            }
        } else {
            if (c==static_cast<unsigned char>(delimiter) || c<32 || c==127) throw std::invalid_argument("annotation unescaped character");
            // UTF-8 was validated before decoding.
            if (c>=0x80) {
                unsigned n=c<0xe0?1u:c<0xf0?2u:3u;cp=c & (0x7fu>>(n+1));
                while (n--) cp=(cp<<6)|(static_cast<unsigned char>(text[pos++])&0x3fu);
            }
        }
        if (cp>0x10ffff || (cp>=0xd800 && cp<=0xdfff)) throw std::invalid_argument("annotation Unicode scalar");
        return cp;
    }
    static void append_utf8(std::string& out,std::uint32_t cp) {
        if (cp<0x80) out.push_back(static_cast<char>(cp));
        else if (cp<0x800) {out.push_back(static_cast<char>(0xc0|(cp>>6)));out.push_back(static_cast<char>(0x80|(cp&0x3f)));}
        else if (cp<0x10000) {out.push_back(static_cast<char>(0xe0|(cp>>12)));out.push_back(static_cast<char>(0x80|((cp>>6)&0x3f)));out.push_back(static_cast<char>(0x80|(cp&0x3f)));}
        else {out.push_back(static_cast<char>(0xf0|(cp>>18)));out.push_back(static_cast<char>(0x80|((cp>>12)&0x3f)));
            out.push_back(static_cast<char>(0x80|((cp>>6)&0x3f)));out.push_back(static_cast<char>(0x80|(cp&0x3f)));}
    }
};
} // namespace dds::xtypes::detail
