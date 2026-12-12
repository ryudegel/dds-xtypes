#pragma once

#include <dds/xtypes/detail/TypeView.hpp>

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
        const auto codec=codec_name(shape,element.kind());
        return emit(name,codec,element_limit(type,shape,max_elements,type_steps));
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

    static const char* codec_name(detail::Kind shape,detail::Kind element) {
        const bool array=shape==detail::Kind::Array;
        if (element==detail::Kind::Boolean)
            return array?"BooleanArrayXcdr2":"BooleanSequenceXcdr2";
        if (element==detail::Kind::Int32)
            return array?"Int32ArrayXcdr2":"Int32SequenceXcdr2";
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

    static GeneratedPrimitiveHeader emit(const std::string& name,const char* codec,
            std::uint64_t element_limit) {
        std::string text="#pragma once\n\n#include <dds/xtypes/wire/";
        text+=codec;
        text+=".hpp>\n#include <cstddef>\n#include <limits>\n\nnamespace dds::xtypes::generated {\n\n";
        text+="struct "+name+" final {\n    using Codec=dds::xtypes::detail::";
        text+=codec;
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
