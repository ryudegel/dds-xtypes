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
#include <memory>
#include <vector>
#include <set>
#include <dds/xtypes/detail/OperationBudget.hpp>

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
        // uint8_t is reserved for canonical Boolean in the primitive codecs.
        if(element==detail::Kind::Byte || element==detail::Kind::UInt8)return "std::byte";
        if(element==detail::Kind::Int8)return "std::int8_t";
        if(element==detail::Kind::Int16)return "std::int16_t";
        if(element==detail::Kind::UInt16)return "std::uint16_t";
        if(element==detail::Kind::Int32)return "std::int32_t";
        if(element==detail::Kind::UInt32)return "std::uint32_t";
        if(element==detail::Kind::Int64)return "std::int64_t";
        if(element==detail::Kind::UInt64)return "std::uint64_t";
        if(element==detail::Kind::Float32)return "float";
        if(element==detail::Kind::Float64)return "double";
        throw std::invalid_argument("unsupported primitive codec element");
    }

    static std::uint64_t element_limit(const detail::TypeRef& type,detail::Kind shape,
            std::uint64_t max_elements,std::size_t type_steps) {
        if (shape==detail::Kind::Array)
            return detail::ArrayIndexLayout(type,max_elements,type_steps).extent();
        const auto count_max=std::uint64_t{(std::numeric_limits<std::uint32_t>::max)()};
        return detail::variable_collection_element_limit(type,
            max_elements<count_max?max_elements:count_max,type_steps);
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

// Codec-only host plan. Freeze the rendered text so emission needs neither
// the caller's graph nor access to the filesystem.
class PrimitiveGenerationPlan final {
    using Status=detail::Status;
    using Files=std::vector<GeneratedPrimitiveHeader>;
    struct State {Files files;std::size_t bytes=0;};
    std::shared_ptr<const State> state_;
public:
    struct Request {detail::SerializationIR ir;std::string stem;std::uint64_t max_elements;};
    struct RootOptions {std::string stem;std::uint64_t max_elements;std::size_t type_steps;};
    struct Limits {std::size_t types,files,output_bytes,identifier_bytes,path_bytes;};
    explicit operator bool() const noexcept {return bool(state_);}

    static Status compile(const std::vector<Request>& requests,Limits limits,
                          detail::OperationBudget& budget,PrimitiveGenerationPlan& out) noexcept {
        return prepare(requests.size(),limits,budget,out,
            [&](std::size_t i)->const Request& {return requests[i];},
            [&](std::size_t i){const auto& r=requests[i];return PrimitiveCodecGenerator::generate(r.ir,r.stem,r.max_elements);});
    }

    // The parser owns roots in document order. Explicit stems keep filesystem
    // names independent from scoped IDL names and avoid index-based renaming.
    static Status generate(const std::vector<detail::TypeRef>& roots,const std::vector<RootOptions>& options,
                           Limits limits,detail::OperationBudget& budget,Files& out) noexcept {
        if(roots.size()!=options.size())return Status::InvalidArgument;
        PrimitiveGenerationPlan plan;
        const auto st=prepare(roots.size(),limits,budget,plan,
            [&](std::size_t i)->const RootOptions& {return options[i];},
            [&](std::size_t i){
                const auto& r=options[i];
                if(!roots[i] || !r.type_steps)throw std::invalid_argument("invalid generator root");
                // Type and element alias walks plus extent resolution.
                for(unsigned walk=0;walk<4;++walk){
                    const auto debit=budget.charge(r.type_steps,0,0);
                    if(debit!=Status::Ok)throw debit;
                }
                return PrimitiveCodecGenerator::generate(roots[i],r.stem,r.max_elements,r.type_steps);
            });
        return st==Status::Ok?plan.emit(budget,out):st;
    }

    static Status generate_type(const detail::TypeRef& root,const RootOptions& options,Limits limits,
                                detail::OperationBudget& budget,Files& out) noexcept {
        if(options.stem.size()>128)return Status::LimitExceeded;
        const auto st=budget.charge(1,2,sizeof(detail::TypeRef)+sizeof(RootOptions)+options.stem.size());
        if(st!=Status::Ok)return st;
        try{return generate({root},{options},limits,budget,out);}
        catch(const std::bad_alloc&){return Status::NoMemory;}
        catch(...){return Status::Error;}
    }
private:
    template<class At,class Render>
    static Status prepare(std::size_t count,Limits limits,detail::OperationBudget& budget,
                          PrimitiveGenerationPlan& out,At at,Render render) noexcept {
        if(!count)return Status::InvalidArgument;
        if(count>limits.types || count>limits.files)return Status::LimitExceeded;
        try{
            auto st=budget.charge(1,1,sizeof(State));if(st!=Status::Ok)return st;
            auto next=std::make_shared<State>();
            if(count>next->files.max_size())return Status::LimitExceeded;
            st=budget.charge(count,1,count*sizeof(GeneratedPrimitiveHeader));
            if(st!=Status::Ok)return st;
            next->files.reserve(count);
            std::set<std::string> paths;
            for(std::size_t i=0;i<count;++i){
                const auto& request=at(i);
                const auto n=request.stem.size();
                if(n>128 || n+5>limits.identifier_bytes || n+9>limits.path_bytes)return Status::LimitExceeded;
                // Fixed template plus a bounded ASCII name and decimal extent.
                std::size_t levels=1;
                for(auto size=paths.size();size;size>>=1)++levels;
                st=budget.charge((n+9)*(2*levels+1),4,1024+2*(n+9)+sizeof(std::string));if(st!=Status::Ok)return st;
                auto file=render(i);
                if(file.text.size()>limits.output_bytes-next->bytes)return Status::LimitExceeded;
                auto key=file.relative_path;
                for(char& ch:key)if(ch>='A' && ch<='Z')ch=static_cast<char>(ch-'A'+'a');
                if(!paths.insert(std::move(key)).second)return Status::InvalidArgument;
                next->bytes+=file.text.size();
                next->files.push_back(std::move(file));
            }
            out.state_=std::move(next);
            return Status::Ok;
        }catch(Status failure){return failure;}
         catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(const std::overflow_error&){return Status::LimitExceeded;}
         catch(const std::invalid_argument&){return Status::InvalidArgument;}
         catch(...){return Status::Error;}
    }

public:
    Status emit(detail::OperationBudget& budget,Files& out) const noexcept {
        if(!state_)return Status::Precondition;
        try{
            const auto n=state_->files.size();
            auto st=budget.charge(n,1,n*sizeof(GeneratedPrimitiveHeader));if(st!=Status::Ok)return st;
            for(const auto& file:state_->files){
                st=budget.charge(1,2,file.relative_path.size()+file.text.size());
                if(st!=Status::Ok)return st;
            }
            Files next=state_->files;
            out.swap(next);
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(...){return Status::Error;}
    }
};

} // namespace dds::xtypes::codegen
