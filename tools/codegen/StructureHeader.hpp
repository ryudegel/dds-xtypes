#pragma once
#include <dds/xtypes/detail/TypeParser.hpp>
#include "PrimitiveCodecGenerator.hpp"
#include <set>
#include <stdexcept>
#include <string>

namespace dds::xtypes::codegen {

// Declaration-only output. Keep the public value layout separate from
// registration and from the reviewed set of wire-capable field packs.
class StructureHeader {
    using Ref=detail::TypeRef;
    using Struct=detail::StructSpec;
    bool modern_;
    std::set<std::string> emitted_;
    std::set<std::string> visiting_;
    std::string text_;

    static void check_name(const std::string& name){
        static const std::string reserved=
            " alignas alignof and and_eq asm auto bitand bitor bool break case catch char char16_t char32_t "
            "class compl const constexpr const_cast continue decltype default delete do double dynamic_cast "
            "else enum explicit export extern false float for friend goto if inline int long mutable namespace "
            "new noexcept not not_eq nullptr operator or or_eq private protected public register reinterpret_cast "
            "restrict return short signed sizeof static static_assert static_cast struct switch template this "
            "thread_local throw true try typedef typeid typename union unsigned using virtual void volatile "
            "wchar_t while xor xor_eq std ";
        if(name.empty() || name.front()=='_' || name.find("__")!=std::string::npos ||
           name.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_")!=std::string::npos ||
           (name.front()>='0' && name.front()<='9') || reserved.find(" "+name+" ")!=std::string::npos)
            throw std::invalid_argument("unsupported C++ name: "+name);
    }
    std::string primitive(detail::Kind k) const {
        using K=detail::Kind;
        const std::string ns="std::";
        switch(k){
        case K::Byte:case K::UInt8:return ns+"uint8_t";
        case K::Int8:return ns+"int8_t";
        case K::Int16:return ns+"int16_t";
        case K::UInt16:return ns+"uint16_t";
        case K::Int32:return ns+"int32_t";
        case K::UInt32:return ns+"uint32_t";
        case K::Int64:return ns+"int64_t";
        case K::UInt64:return ns+"uint64_t";
        case K::Boolean:return "bool";
        case K::Char8:return "char";
        case K::Float32:return "float";
        case K::Float64:return "double";
        default:throw std::invalid_argument("unsupported primitive");
        }
    }
    std::string field(const Ref& source,unsigned depth){
        if(depth>64)throw std::length_error("nested type depth");
        const auto type=source.resolve_alias(4096);
        const auto& spec=type.spec();
        if(const auto* p=std::get_if<detail::PrimitiveSpec>(&spec))return primitive(p->kind);
        if(const auto* s=std::get_if<Struct>(&spec))return record(type,*s,depth);
        if(const auto* str=std::get_if<detail::StringSpec>(&spec)){
            if(str->kind==detail::Kind::String8)return "std::string";
            if(str->kind==detail::Kind::String16)return "std::u16string";
        }
        if(const auto* a=std::get_if<detail::ArraySpec>(&spec)){
            if(a->element_flags.external)throw std::invalid_argument("external array element");
            auto value=field(type.related(a->element),depth+1);
            for(auto i=a->dimensions.rbegin();i!=a->dimensions.rend();++i)
                value="std::array<"+value+", "+std::to_string(*i)+">";
            return value;
        }
        if(const auto* seq=std::get_if<detail::SequenceSpec>(&spec)){
            if(seq->element_flags.external)throw std::invalid_argument("external sequence element");
            return "std::vector<"+field(type.related(seq->element),depth+1)+">";
        }
        throw std::invalid_argument("unsupported field type");
    }
    std::string record(const Ref& type,const Struct& s,unsigned depth){
        if(s.base || s.members.empty())throw std::invalid_argument("unsupported structure: "+s.name);
        const auto ref="::"+s.name;
        if(emitted_.count(s.name))return ref;
        if(!visiting_.insert(s.name).second)throw std::invalid_argument("recursive structure: "+s.name);
        std::string scope,local;
        for(std::size_t pos=0;;){
            const auto end=s.name.find("::",pos);
            local=s.name.substr(pos,end-pos);
            check_name(local);
            if(end==std::string::npos)break;
            if(!scope.empty())scope+="::";
            scope+=local;
            pos=end+2;
        }
        std::string body,methods;
        for(const auto& m:s.members){
            check_name(m.name);
            if(m.external || m.non_serialized || m.name==local)
                throw std::invalid_argument("unsupported member: "+s.name+"::"+m.name);
            const auto member=type.related(m.type);
            auto cpp=field(member,depth+1);
            if(m.optional)cpp="std::optional<"+cpp+">";
            const auto& name=m.name;
            if(!modern_){
                body+="    "+cpp+" "+name+"{};\n";
                continue;
            }
            const auto storage=name+"_";
            if(name.back()=='_' || storage==local)
                throw std::invalid_argument("reserved generated member: "+name);
            body+="    "+cpp+" "+storage+"{};\n";
            const bool scalar=!m.optional && std::holds_alternative<detail::PrimitiveSpec>(member.spec());
            const auto read=scalar?cpp:"const "+cpp+"&";
            methods+="    "+read+" "+name+"() const noexcept { return "+storage+"; }\n";
            methods+="    "+cpp+"& "+name+"() noexcept { return "+storage+"; }\n";
            methods+="    void "+name+"("+read+" value) { "+storage+" = value; }\n";
            if(!scalar)methods+="    void "+name+"("+cpp+"&& value) { "+storage+" = std::move(value); }\n";
        }
        visiting_.erase(s.name);
        emitted_.insert(s.name);
        if(!scope.empty())text_+="namespace "+scope+" {\n";
        text_+=modern_?"class "+local+" {\npublic:\n"+methods+"private:\n":"struct "+local+" {\n";
        text_+=body+"};\n";
        if(!scope.empty())text_+="}\n";
        return ref;
    }
public:
    explicit StructureHeader(CppMapping mapping):modern_(mapping==CppMapping::Modern){}
    std::string render(const detail::ParsedTypeDocument& doc){
        text_="#pragma once\n#include <array>\n#include <cstdint>\n#include <optional>\n"
              "#include <string>\n#include <utility>\n#include <vector>\n";
        for(const auto& root:doc.roots){
            const auto* s=std::get_if<Struct>(&root.spec());
            if(!s)throw std::invalid_argument("expected struct declarations only");
            record(root,*s,0);
        }
        if(emitted_.empty())throw std::invalid_argument("no structures");
        return text_;
    }
};
}
