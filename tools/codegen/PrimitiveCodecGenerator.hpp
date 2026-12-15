#pragma once

#include <dds/xtypes/detail/TypeView.hpp>
#include <dds/xtypes/detail/SerializationIR.hpp>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace dds::xtypes::codegen {

struct GeneratedPrimitiveHeader {
    std::string relative_path;
    std::string text;
};

class PrimitiveCodecGenerator final {
public:
    static GeneratedPrimitiveHeader generate(const detail::TypeRef& type,std::string_view stem,
            std::uint64_t max_elements=1000000,std::size_t type_steps=1000000) {
        const auto name=identifier(stem);
        const detail::TypeDescriptorView view(type.resolve_alias(type_steps));
        const auto shape=view.kind();
        if (shape!=detail::Kind::Array && shape!=detail::Kind::Sequence)
            throw std::invalid_argument("primitive codec requires array or sequence");
        const detail::TypeDescriptorView element(view.element_type().resolve_alias(type_steps));
        const auto flags=shape==detail::Kind::Array?std::get<detail::ArraySpec>(view.spec()).element_flags:
            std::get<detail::SequenceSpec>(view.spec()).element_flags;
        if(flags.external || flags.try_construct!=detail::TryConstruct::Discard)
            throw std::invalid_argument("unsupported primitive collection flags");
        return emit(name,shape,element.kind(),element_limit(type,shape,max_elements,type_steps));
    }

    // Host-only semantic input. Generated code never includes IR, DAT or TypeRef.
    static GeneratedPrimitiveHeader generate(const detail::SerializationIR& ir,std::string_view stem,
            std::uint64_t max_elements=1000000) {
        const auto name=identifier(stem);
        const auto schema=ir.schema();
        if(!schema)throw std::invalid_argument("schema IR required");
        const auto& nodes=*schema.nodes();
        const auto& node=nodes.at(ir.root());
        if((node.kind!=detail::Kind::Array && node.kind!=detail::Kind::Sequence) || !node.element ||
           node.element_flags.external!=false || node.element_flags.try_construct!=detail::TryConstruct::Discard)
            throw std::invalid_argument("unsupported or unknown primitive collection shape/flags");
        const auto element=ir.entry(*node.element);
        if(!element)throw std::invalid_argument("invalid primitive element");
        std::uint64_t limit=0;
        if(node.kind==detail::Kind::Array){
            limit=detail::checked_array_extent(node.dimensions);
            if(limit>max_elements)throw std::length_error("array element limit");
        }else{
            if(!node.bound)throw std::invalid_argument("unknown sequence bound");
            const auto count_max=std::uint64_t{(std::numeric_limits<std::uint32_t>::max)()};
            limit=detail::bounded_collection_limit(*node.bound,max_elements<count_max?max_elements:count_max);
        }
        return emit(name,node.kind,nodes.at(element->resolved).kind,limit);
    }

private:
    static bool letter(char c) noexcept {
        return (c>='A' && c<='Z') || (c>='a' && c<='z');
    }

    static std::string identifier(std::string_view stem) {
        if (stem.empty() || stem.size()>128 || !letter(stem.front()) ||
            stem.find("__")!=std::string_view::npos)
            throw std::invalid_argument("invalid primitive codec stem");
        for (const char c:stem) {
            if (!letter(c) && !(c>='0' && c<='9') && c!='_')
                throw std::invalid_argument("invalid primitive codec stem");
        }
        return "Type_"+std::string(stem);
    }

    static const char* element_name(detail::Kind element) {
        if(element==detail::Kind::Boolean)return "std::uint8_t";
        if(element==detail::Kind::Int32)return "std::int32_t";
        throw std::invalid_argument("unsupported primitive codec element");
    }

    static std::uint64_t element_limit(const detail::TypeRef& type,detail::Kind shape,
            std::uint64_t max_elements,std::size_t type_steps) {
        if (shape==detail::Kind::Array)
            return detail::ArrayIndexLayout(type,max_elements,type_steps).extent();
        const auto count_max=std::uint64_t{(std::numeric_limits<std::uint32_t>::max)()};
        return detail::VariableCollectionIndexLayout(type,0,
            max_elements<count_max?max_elements:count_max,type_steps).element_limit();
    }

    static GeneratedPrimitiveHeader emit(const std::string& name,detail::Kind shape,detail::Kind element,
            std::uint64_t element_limit) {
        const auto* codec=shape==detail::Kind::Array?"PrimitiveArrayXcdr2":"PrimitiveSequenceXcdr2";
        const auto* element_type=element_name(element);
        std::string text="#pragma once\n\n#include <dds/xtypes/wire/";
        text+=codec;
        text+=".hpp>\n#include <cstddef>\n#include <cstdint>\n#include <limits>\n\nnamespace dds::xtypes::generated {\n\n";
        text+="struct "+name+" final {\n    using Codec=dds::xtypes::detail::";
        text+=codec;text+="<";text+=element_type;text+=">";
        text+=";\n    static_assert("+std::to_string(element_limit)+
            "ull<=(std::numeric_limits<std::size_t>::max)(), \"primitive codec size_t limit\");\n";
        text+="    static constexpr std::size_t element_limit="+std::to_string(element_limit)+
            "ull;\n    static Codec codec(dds::cdr::Endianness endian,std::size_t max_bytes) {\n"
            "        return Codec(endian,element_limit,max_bytes);\n    }\n};\n\n"
            "} // namespace dds::xtypes::generated\n";
        return {name+".hpp",std::move(text)};
    }
};

} // namespace dds::xtypes::codegen
