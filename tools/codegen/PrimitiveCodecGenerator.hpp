#pragma once

#include <dds/xtypes/detail/TypeView.hpp>
#include <dds/xtypes/detail/SerializationIR.hpp>
#include <dds/xtypes/detail/TypeParser.hpp>
#include <dds/xtypes/detail/TypeRegistry.hpp>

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
#include <type_traits>
#include <dds/xtypes/detail/OperationBudget.hpp>

namespace dds::xtypes::detail {class ValidatedProfile;struct SampleProfile;}
namespace dds::xtypes::codegen {

enum class GeneratedFileKind {Codec,Manifest,RegistrationMetadata};
struct GeneratedPrimitiveHeader {
    std::string relative_path;
    std::string text;
    GeneratedFileKind kind=GeneratedFileKind::Codec;
};

enum class CppMapping {Traditional,Modern};
enum class GenerationMode {CodecOnly,WithTypeMetadata};

class PrimitiveCodecGenerator final {
    friend class PrimitiveGenerationPlan;
    struct Wire {
        bool xcdr2=false,little=false;
        std::size_t bytes=0; // zero only for unrestricted generation
        std::string endian() const {return little?"dds::cdr::Endianness::LITTLE":"dds::cdr::Endianness::BIG";}
        std::string policy() const {
            return std::string("dds::xtypes::detail::GeneratedWire<dds::cdr::CdrVersion::")+
                (xcdr2?"XCDR2":"XCDR1")+","+endian()+","+std::to_string(bytes)+"ull>";
        }
    };
public:
    static GeneratedPrimitiveHeader generate(const detail::TypeRef& type,std::string_view stem,
            std::uint64_t max_elements=1000000,std::size_t type_steps=1000000) {
        const auto name=identifier(stem);
        return generate_collection(type,name,max_elements,type_steps,"dds::xtypes::generated",{});
    }

private:
    static GeneratedPrimitiveHeader generate_collection(const detail::TypeRef& type,const std::string& name,
            std::uint64_t max_elements,std::size_t type_steps,const std::string& scope,Wire wire) {
        const detail::TypeDescriptorView view(type.resolve_alias(type_steps));
        const auto shape=view.kind();
        if (shape!=detail::Kind::Array && shape!=detail::Kind::Sequence)
            throw std::invalid_argument("primitive codec requires array or sequence");
        const detail::TypeDescriptorView element(view.element_type().resolve_alias(type_steps));
        const auto flags=shape==detail::Kind::Array?std::get<detail::ArraySpec>(view.spec()).element_flags:
            std::get<detail::SequenceSpec>(view.spec()).element_flags;
        if(flags.external || flags.try_construct!=detail::TryConstruct::Discard)
            throw std::invalid_argument("unsupported primitive collection flags");
        return emit(name,shape,element.kind(),element_limit(type,shape,max_elements,type_steps),scope,wire);
    }

public:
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
            std::uint64_t element_limit,const std::string& scope="dds::xtypes::generated",Wire wire={false,false,0}) {
        const auto* codec=shape==detail::Kind::Array?"PrimitiveArrayXcdr2":"PrimitiveSequenceXcdr2";
        const auto* element_type=element_name(element);
        std::string text="#pragma once\n\n#include <dds/xtypes/wire/";
        text+=codec;
        text+=".hpp>\n#include <cstddef>\n#include <cstdint>\n#include <limits>\n\nnamespace "+scope+" {\n\n";
        if(wire.bytes)text.insert(text.find("#include"),"#include <stdexcept>\n");
        text+="struct "+name+" final {\n";
        if(wire.bytes)text+="private:\n";
        text+="    using Codec=dds::xtypes::detail::";
        text+=codec;text+="<";text+=element_type;text+=">";
        text+=wire.bytes?";\npublic:\n":";\n";
        text+="    static_assert("+std::to_string(element_limit)+
            "ull<=(std::numeric_limits<std::size_t>::max)(), \"primitive codec size_t limit\");\n";
        text+="    static constexpr std::size_t element_limit="+std::to_string(element_limit)+
            "ull;\n    static Codec codec(dds::cdr::Endianness endian,std::size_t max_bytes) {\n";
        if(wire.bytes)text+="        if(endian!="+wire.endian()+" || max_bytes!="+std::to_string(wire.bytes)+
            "ull)throw std::invalid_argument(\"generated profile mismatch\");\n";
        text+="        return Codec(endian,element_limit,max_bytes);\n    }\n};\n\n"
            "} // namespace "+scope+"\n";
        return {name+".hpp",std::move(text)};
    }
};

// Freeze generated source and its local field descriptors so emission needs neither
// the caller's graph nor access to the filesystem.
class PrimitiveGenerationPlan final {
    using Status=detail::Status;
    using Files=std::vector<GeneratedPrimitiveHeader>;
    struct State {Files files;std::size_t bytes=0;};
    std::shared_ptr<const State> state_;
public:
    PrimitiveGenerationPlan() noexcept=default;
    struct Request {detail::SerializationIR ir;std::string stem;std::uint64_t max_elements;};
    struct RootOptions {
        std::string stem;
        std::uint64_t max_elements;
        std::size_t type_steps;
        CppMapping mapping=CppMapping::Traditional;
        std::string namespace_prefix{};
        bool use_declared_scope=false;
        std::optional<detail::OrdinaryRegistrationEvidence> registration{};
    };
    struct Limits {
        std::size_t types,files,output_bytes,identifier_bytes,path_bytes;
        bool emit_manifest=false;
        bool public_inheritance=false;
        bool separate_registration=false;
    };
    struct GeneratorOptions {
        std::vector<RootOptions> roots;
        Limits limits;
        GenerationMode mode=GenerationMode::CodecOnly;
    };

    static Status compile(const detail::ParsedTypeDocument& document,const GeneratorOptions& options,
                          detail::OperationBudget& budget,PrimitiveGenerationPlan& out) noexcept {
        const auto st=validate_document(document,options,budget);
        return st==Status::Ok?compile(document.roots,options.roots,options.limits,budget,out):st;
    }
private:
    using Wire=PrimitiveCodecGenerator::Wire;
    static Status validate_document(const detail::ParsedTypeDocument& document,const GeneratorOptions& options,
                                    detail::OperationBudget& budget) noexcept {
        if(document.roots.size()!=options.roots.size() ||
           (options.mode!=GenerationMode::CodecOnly && options.mode!=GenerationMode::WithTypeMetadata))
            return Status::InvalidArgument;
        if(document.roots.size()>options.limits.types)return Status::LimitExceeded;
        const auto st=budget.charge(document.roots.size(),0,0);if(st!=Status::Ok)return st;
        for(const auto& request:options.roots)
            if(bool(request.registration)!=(options.mode==GenerationMode::WithTypeMetadata))
                return Status::Precondition;
        return Status::Ok;
    }
public:

    static Status generate(const detail::ParsedTypeDocument& document,const GeneratorOptions& options,
                           detail::OperationBudget& budget,Files& out) noexcept {
        PrimitiveGenerationPlan plan;
        const auto st=compile(document,options,budget,plan);
        return st==Status::Ok?plan.emit(budget,out):st;
    }

    static Status generate_type(const detail::TypeRef& root,const GeneratorOptions& options,
                                detail::OperationBudget& budget,Files& out) noexcept {
        if(options.roots.size()!=1)return Status::InvalidArgument;
        const auto st=budget.charge(1,1,sizeof(detail::TypeRef));if(st!=Status::Ok)return st;
        try{return generate(detail::ParsedTypeDocument{{root},{}},options,budget,out);}
        catch(const std::bad_alloc&){return Status::NoMemory;}
        catch(...){return Status::Error;}
    }

    // Bind bare wire restrictions to the generated entry points. They do not
    // confer registration authority or authorize a separate RX profile.
    template<class RequestProfile,class Bound>
    static Status compile(const detail::ParsedTypeDocument& document,const GeneratorOptions& options,
                          const std::vector<RequestProfile>& profiles,const std::vector<Bound>& bindings,
                          detail::OperationBudget& budget,PrimitiveGenerationPlan& out) noexcept {
        static_assert(std::is_same_v<RequestProfile,detail::SampleProfile> &&
                      std::is_same_v<Bound,detail::ValidatedProfile>);
        const auto count=document.roots.size();
        if(count!=options.roots.size() || count!=profiles.size() || count!=bindings.size())
            return Status::InvalidArgument;
        if(count>options.limits.types)return Status::LimitExceeded;
        const auto charged=budget.charge(count,0,0);if(charged!=Status::Ok)return charged;
        for(std::size_t i=0;i<count;++i){
            Bound checked;
            auto st=Bound::validate(profiles[i],bindings[i],checked);if(st!=Status::Ok)return st;
            const auto layout=checked.layout();
            if(!layout || !document.roots[i].same_snapshot(layout.model_type()))return Status::Precondition;
            const auto& body=profiles[i].body;
            if(body.max_elements!=options.roots[i].max_elements)return Status::InvalidArgument;
            if(checked.framing())return Status::Unsupported;
            auto node=layout.root();
            st=layout.resolve_alias(node,budget);if(st!=Status::Ok)return st;
            const auto kind=(*layout.nodes())[node].kind;
            if((kind==detail::Kind::Sequence || kind==detail::Kind::Array) &&
               body.version!=decltype(body.version)::XCDR2)return Status::Unsupported;
        }
        const auto st=validate_document(document,options,budget);
        if(st!=Status::Ok)return st;
        return compile_roots(document.roots,options.roots,options.limits,budget,out,[&](std::size_t i){
            const auto& p=profiles[i].body;
            return Wire{p.version==decltype(p.version)::XCDR2,p.endian==decltype(p.endian)::LITTLE,p.max_bytes};
        });
    }

    explicit operator bool() const noexcept {return bool(state_);}

    static Status compile(const std::vector<Request>& requests,Limits limits,
                          detail::OperationBudget& budget,PrimitiveGenerationPlan& out) noexcept {
        return prepare(requests.size(),0,limits,budget,out,
            [&](std::size_t i)->const Request& {return requests[i];},
            [&](std::size_t i,const auto& add){const auto& r=requests[i];add(PrimitiveCodecGenerator::generate(r.ir,r.stem,r.max_elements));});
    }

    // The parser owns roots in document order. Explicit stems keep filesystem
    // names independent from scoped IDL names and avoid index-based renaming.
    static Status compile(const std::vector<detail::TypeRef>& roots,const std::vector<RootOptions>& options,
                          Limits limits,detail::OperationBudget& budget,PrimitiveGenerationPlan& out) noexcept {
        return compile_roots(roots,options,limits,budget,out,[](std::size_t){return Wire{};});
    }
private:
    template<class WireAt>
    static Status compile_roots(const std::vector<detail::TypeRef>& roots,const std::vector<RootOptions>& options,
            Limits limits,detail::OperationBudget& budget,PrimitiveGenerationPlan& out,WireAt wire_at) noexcept {
        if(roots.size()!=options.size())return Status::InvalidArgument;
        if(roots.size()>limits.types)return Status::LimitExceeded;
        auto remaining=limits.types-roots.size();
        std::size_t extra=0;
        if(limits.separate_registration){
            const auto st=budget.charge(options.size(),0,0);if(st!=Status::Ok)return st;
            for(const auto& option:options)if(option.registration)++extra;
        }
        return prepare(roots.size(),extra,limits,budget,out,
            [&](std::size_t i)->const RootOptions& {return options[i];},
            [&](std::size_t i,const auto& add){
                const auto& r=options[i];
                if(!roots[i] || !r.type_steps || (r.mapping!=CppMapping::Traditional && r.mapping!=CppMapping::Modern))
                    throw Status::InvalidArgument;
                auto scope=validated_scope(r.namespace_prefix,limits,budget);
                if(r.use_declared_scope){
                    // Use the declaration visible to the caller, before resolving aliases.
                    const auto& spec=roots[i].spec();
                    if(const auto* alias=std::get_if<detail::AliasSpec>(&spec))
                        append_declared_scope(scope,alias->name,limits,budget);
                    else if(const auto* record=std::get_if<detail::StructSpec>(&spec))
                        append_declared_scope(scope,record->name,limits,budget);
                    else if(const auto* choice=std::get_if<detail::UnionSpec>(&spec))
                        append_declared_scope(scope,choice->name,limits,budget);
                    else throw Status::Unsupported;
                }
                debit_walk(r.type_steps,budget);
                const auto type=roots[i].resolve_alias(r.type_steps);
                GeneratedPrimitiveHeader file;
                const auto wire=wire_at(i);
                if(wire.bytes){
                    const auto cost=budget.charge(1,12,2048);
                    if(cost!=Status::Ok)throw cost;
                }
                if(const auto* def=std::get_if<detail::StructSpec>(&type.spec())){
                    std::string base_header,base_name;
                    if(limits.public_inheritance && def->base){
                        debit_walk(r.type_steps,budget);
                        const auto base=type.related(*def->base).resolve_alias(r.type_steps);
                        for(std::size_t j=0;j<roots.size();++j){
                            const auto& candidate=options[j];
                            const auto charged=budget.charge(1,0,0);if(charged!=Status::Ok)throw charged;
                            if(!base.same_snapshot(roots[j]) || candidate.mapping!=r.mapping)continue;
                            if(!base_header.empty())throw Status::InvalidArgument;
                            const auto& parent=std::get<detail::StructSpec>(base.spec());
                            auto ns=validated_scope(candidate.namespace_prefix,limits,budget);
                            if(candidate.use_declared_scope)append_declared_scope(ns,parent.name,limits,budget);
                            const auto id=PrimitiveCodecGenerator::identifier(candidate.stem);
                            base_header=id+".hpp";
                            base_name="::"+ns+(r.mapping==CppMapping::Modern?"::modern::":"::traditional::")+id;
                        }
                        if(base_header.empty())throw Status::Precondition;
                    }
                    file=render_structure(type,*def,r,limits,budget,remaining,scope,base_header,base_name,wire);
                }
                else if(const auto* choice=std::get_if<detail::UnionSpec>(&type.spec()))
                    file=render_union(type,*choice,r,limits,budget,scope,remaining,wire);
                else{
                    if(!std::holds_alternative<detail::ArraySpec>(type.spec()) &&
                       !std::holds_alternative<detail::SequenceSpec>(type.spec()))throw Status::Unsupported;
                    for(unsigned walk=0;walk<4;++walk)debit_walk(r.type_steps,budget);
                    file=PrimitiveCodecGenerator::generate_collection(roots[i],
                        PrimitiveCodecGenerator::identifier(r.stem),r.max_elements,r.type_steps,scope,wire);
                }
                if(r.registration && limits.separate_registration){
                    add(std::move(file));
                    GeneratedPrimitiveHeader metadata{"Registration_"+r.stem+".hpp",
                        "#pragma once\n#include <cstdint>\n",GeneratedFileKind::RegistrationMetadata};
                    append_registration(metadata,roots[i],r,scope,limits,budget);
                    add(std::move(metadata));
                }else{
                    if(r.registration)append_registration(file,roots[i],r,scope,limits,budget);
                    add(std::move(file));
                }
            });
    }

public:
    static Status generate(const std::vector<detail::TypeRef>& roots,const std::vector<RootOptions>& options,
                           Limits limits,detail::OperationBudget& budget,Files& out) noexcept {
        PrimitiveGenerationPlan plan;
        const auto st=compile(roots,options,limits,budget,plan);
        return st==Status::Ok?plan.emit(budget,out):st;
    }

    static Status generate_type(const detail::TypeRef& root,const RootOptions& options,Limits limits,
                                detail::OperationBudget& budget,Files& out) noexcept {
        if(options.stem.size()>128 || options.namespace_prefix.size()>512)return Status::LimitExceeded;
        const auto st=budget.charge(1,3,sizeof(detail::TypeRef)+sizeof(RootOptions)+options.stem.size()+
            options.namespace_prefix.size());
        if(st!=Status::Ok)return st;
        try{return generate({root},{options},limits,budget,out);}
        catch(const std::bad_alloc&){return Status::NoMemory;}
        catch(...){return Status::Error;}
    }
private:
    // Metadata is an immutable copy of the two verified IDs, never registration authority.
    static void append_registration(GeneratedPrimitiveHeader& file,const detail::TypeRef& root,
            const RootOptions& request,const std::string& scope,Limits limits,detail::OperationBudget& budget) {
        const auto& proof=*request.registration;
        const auto minimal=proof.paired_minimal();
        if(!minimal || !proof.native().same_snapshot(root))throw Status::Precondition;
        if(request.stem.size()+13>limits.identifier_bytes)throw Status::LimitExceeded;
        const auto st=budget.charge(28+scope.size(),4,1024+scope.size()+request.stem.size());
        if(st!=Status::Ok)throw st;
        auto& text=file.text;
        text+="\nnamespace "+scope+" {\nstruct Registration_"+request.stem+" final {\n";
        auto emit_hash=[&](const char* name,const auto& bytes){
            constexpr char digits[]="0123456789abcdef";
            text+="    inline static constexpr std::uint8_t ";
            text+=name;
            text+="[14]={";
            for(const auto byte:bytes){
                text+="0x";text+=digits[byte>>4];text+=digits[byte&15];text+=',';
            }
            text+="};\n";
        };
        emit_hash("complete",proof.root().bytes);
        emit_hash("minimal",minimal->bytes);
        text+="};\n}\n";
    }

    static void debit_walk(std::size_t steps,detail::OperationBudget& budget) {
        const auto st=budget.charge(steps,0,0);
        if(st!=Status::Ok)throw st;
    }

    static std::string validated_scope(const std::string& prefix,Limits limits,detail::OperationBudget& budget) {
        if(prefix.empty())return "dds::xtypes::generated";
        if(prefix.size()>512)throw Status::LimitExceeded;
        const auto st=budget.charge(prefix.size(),3*prefix.size(),12*prefix.size());
        if(st!=Status::Ok)throw st;
        constexpr std::string_view reserved=
            " std dds alignas alignof and and_eq asm auto bitand bitor bool break case catch char char8_t "
            "char16_t char32_t class compl concept const consteval constexpr constinit const_cast continue "
            "co_await co_return co_yield decltype default delete do double dynamic_cast else enum explicit "
            "export extern false float for friend goto if inline int long mutable namespace new noexcept "
            "not not_eq nullptr operator or or_eq private protected public register reinterpret_cast "
            "requires return short signed sizeof static static_assert static_cast struct switch template "
            "this thread_local throw true try typedef typeid typename union unsigned using virtual void "
            "volatile wchar_t while xor xor_eq ";
        std::string_view rest=prefix;
        for(;;){
            const auto end=rest.find("::");
            const auto part=rest.substr(0,end);
            if(part.size()>limits.identifier_bytes || part.size()>128)throw Status::LimitExceeded;
            (void)PrimitiveCodecGenerator::identifier(part);
            if(reserved.find(" "+std::string(part)+" ")!=std::string_view::npos ||
               part.substr(0,5)=="Type_" || part.substr(0,13)=="Registration_")throw Status::InvalidArgument;
            if(end==std::string_view::npos)break;
            rest.remove_prefix(end+2);
        }
        return prefix;
    }

    static void append_declared_scope(std::string& scope,std::string_view name,Limits limits,
                                      detail::OperationBudget& budget) {
        const auto st=budget.charge(name.size(),0,0);if(st!=Status::Ok)throw st;
        if(name.substr(0,2)=="::")name.remove_prefix(2);
        const auto last=name.rfind("::");
        if(last==std::string_view::npos)return;
        if(!last || last+2==name.size())throw Status::InvalidArgument;
        if(last>510 || scope.size()>510-last)throw Status::LimitExceeded;
        const auto cost=budget.charge(last,2,scope.size()+2+2*last);
        if(cost!=Status::Ok)throw cost;
        scope+="::";
        scope+=validated_scope(std::string(name.substr(0,last)),limits,budget);
    }

    static GeneratedPrimitiveHeader render_structure(const detail::TypeRef& type,const detail::StructSpec& def,
            const RootOptions& options,Limits limits,detail::OperationBudget& budget,std::size_t& remaining,
            const std::string& scope,const std::string& base_header,const std::string& base_name,Wire wire) {
        const auto name=PrimitiveCodecGenerator::identifier(options.stem);
        const bool modern=options.mapping==CppMapping::Modern;
        std::string source="#pragma once\n#include <dds/xtypes/wire/StaticTypeSupport.hpp>\n"
            "#include <array>\n#include <cstdint>\n#include <optional>\n\nnamespace "+scope+"::";
        source+=modern?"modern":"traditional";
        source+=" {\n";
        if(!base_header.empty())source.insert(source.find("#include"),"#include \""+base_header+"\"\n");
        render_record(type,def,options,limits,budget,remaining,name,name,source,0,base_name,wire);
        source+="}\n";
        return {name+".hpp",std::move(source)};
    }

    static std::string scalar_name(const detail::TypeRef& type) {
        using Kind=detail::Kind;
        const auto* scalar=std::get_if<detail::PrimitiveSpec>(&type.spec());
        if(!scalar)throw Status::Unsupported;
        // In a struct the Boolean holder is bool. uint8_t therefore keeps
        // the full octet domain, including 0x80..0xff. Standalone collection
        // codecs have their own std::byte mapping in element_name().
        if(scalar->kind==Kind::Byte)return "std::uint8_t";
        return scalar->kind==Kind::Boolean?"bool":scalar->kind==Kind::UInt8?"std::uint8_t":
            PrimitiveCodecGenerator::element_name(scalar->kind);
    }

    struct FieldCode {
        std::string cpp,children;
        const char* descriptor;
    };
    static FieldCode render_field(const detail::StructMember& member,const detail::TypeRef& resolved,
            const RootOptions& options,Limits limits,detail::OperationBudget& budget,std::size_t& remaining,
            const std::string& name,std::string& source,unsigned level) {
        const auto id=std::to_string(member.id);
        std::string cpp,children;
        const char* descriptor=member.key?"StaticKeyField":member.must_understand?
            "StaticMustUnderstandField":"StaticField";
        if(const auto* record=std::get_if<detail::StructSpec>(&resolved.spec())){
            if(member.optional || (member.must_understand && !member.key))throw Status::Unsupported;
            if(!remaining)throw Status::LimitExceeded;
            --remaining;
            cpp="Child_"+id;
            // Member IDs are local to each record. A nested class cannot reuse
            // its enclosing class name when adjacent records use the same ID.
            if(level)cpp+="_"+std::to_string(level);
            if(cpp.size()>limits.identifier_bytes)throw Status::LimitExceeded;
            children=render_record(resolved,*record,options,limits,budget,remaining,cpp,
                name+"::"+cpp,source,level+1);
            descriptor=member.key?"StaticKeyStructField":"StaticStructField";
        }else if(const auto* array=std::get_if<detail::ArraySpec>(&resolved.spec())){
            if(member.optional || (member.must_understand && !member.key) || array->dimensions.size()!=1 ||
               array->element_flags.external || array->element_flags.try_construct!=detail::TryConstruct::Discard)
                throw Status::Unsupported;
            const auto count=array->dimensions.front();
            if(!count || count>options.max_elements)throw Status::LimitExceeded;
            debit_walk(options.type_steps,budget);
            cpp="std::array<"+scalar_name(resolved.related(array->element).resolve_alias(options.type_steps))+
                ","+std::to_string(count)+">";
            descriptor=member.key?"StaticKeyArrayField":"StaticArrayField";
        }else{
            cpp=scalar_name(resolved);
            if(member.optional)cpp="std::optional<"+cpp+">";
        }
        return {std::move(cpp),std::move(children),descriptor};
    }

    static GeneratedPrimitiveHeader render_union(const detail::TypeRef& type,const detail::UnionSpec& def,
            const RootOptions& options,Limits limits,detail::OperationBudget& budget,const std::string& scope,
            std::size_t& remaining,Wire wire) {
        if(def.ext!=detail::AggregateExt::Final ||
           def.discriminator_try_construct!=detail::TryConstruct::Discard)throw Status::Unsupported;
        const auto arena=type.arena();
        const auto total=arena->union_branch_count(type.node());
        if(total>options.max_elements)throw Status::LimitExceeded;
        detail::DepthGuard depth(budget);if(depth.status()!=Status::Ok)throw depth.status();
        debit_walk(options.type_steps,budget);
        const auto disc=type.related(def.discriminator).resolve_alias(options.type_steps);
        // Keep the existing discriminator domain independent of field support.
        if(const auto* primitive=std::get_if<detail::PrimitiveSpec>(&disc.spec());
           primitive && primitive->kind==detail::Kind::Byte)throw Status::Unsupported;
        const auto cpp=scalar_name(disc);
        const auto domain=detail::DiscriminatorDomain::primitive(std::get<detail::PrimitiveSpec>(disc.spec()).kind);
        const auto name=PrimitiveCodecGenerator::identifier(options.stem);
        const bool modern=options.mapping==CppMapping::Modern;
        std::string source="#pragma once\n#include <dds/xtypes/wire/StaticTypeSupport.hpp>\n"
            "#include <array>\n#include <cstdint>\n#include <optional>\n\nnamespace "+scope+"::";
        source+=modern?"modern":"traditional";
        source+=" {\nstruct "+name+" final {\n    "+cpp+" discriminator{};\n";
        std::string fields,cases,ids;
        std::string fallback="std::nullopt";
        std::size_t labels=0;
        bool default_only=false;
        for(std::size_t i=0;i<total;++i){
            const auto& branch=arena->union_branch_at(type.node(),i);
            if(branch.external || branch.must_understand || branch.try_construct!=detail::TryConstruct::Discard)
                throw Status::Unsupported;
            if(branch.name.size()>128 || branch.name.size()+6>limits.identifier_bytes)
                throw Status::LimitExceeded;
            auto st=budget.charge(branch.name.size()+1,10,1024+branch.name.size()*8+name.size());
            if(st!=Status::Ok)throw st;
            (void)PrimitiveCodecGenerator::identifier(branch.name);
            debit_walk(options.type_steps,budget);
            const auto resolved=type.related(branch.type).resolve_alias(options.type_steps);
            const detail::StructMember member{branch.id,branch.name,branch.type};
            auto [value,children,descriptor]=render_field(member,resolved,options,limits,budget,remaining,name,source,0);
            const auto id=std::to_string(branch.id)+"u";
            const auto field="field_"+branch.name;
            source+="    "+value+" "+field+"{};\n";
            if(modern)source+="    const "+value+"& get_"+branch.name+"() const noexcept {return "+field+";}\n";
            fields+=",\n        dds::xtypes::detail::"+std::string(descriptor)+"<"+id+",&"+name+"::"+field+children+">";
            if(branch.cases.is_default){
                fallback=id;
                default_only=branch.cases.labels.empty();
            }
            for(const auto& label:branch.cases.labels){
                if(labels>=options.max_elements)throw Status::LimitExceeded;
                ++labels;
                st=budget.charge(1,3,128);if(st!=Status::Ok)throw st;
                cases+="            case "+std::to_string(domain.normalize(label))+"ull: return "+id+";\n";
                if(cases.size()>limits.output_bytes)throw Status::LimitExceeded;
            }
            if(!branch.cases.labels.empty())ids+="            case "+id+": return true;\n";
            if(source.size()>limits.output_bytes || fields.size()>limits.output_bytes ||
               ids.size()>limits.output_bytes)throw Status::LimitExceeded;
        }
        if(default_only && arena->union_default_reachable(type.node()))ids+="            case "+fallback+": return true;\n";
        source+="    struct Selector {\n        static constexpr bool discriminator_key=";
        source+=arena->union_discriminator_is_key(type.node())?"true;\n":"false;\n";
        source+="        static constexpr std::optional<std::uint32_t> select("+cpp+" d) noexcept {\n"
            "            switch(static_cast<std::uint64_t>(d)){\n"+cases+
            "            default: return "+fallback+";\n            }\n        }\n"
            "        static constexpr bool reachable(std::uint32_t id) noexcept {\n"
            "            switch(id){\n"+ids+"            default: return false;\n            }\n        }\n    };\n";
        const auto codec="dds::xtypes::detail::StaticUnionCodec<"+name+",&"+name+
            "::discriminator,Selector"+fields+">";
        source+="    using Codec="+(wire.bytes?"dds::xtypes::detail::GeneratedUnion<"+name+","+codec+","+
            wire.policy()+">":codec)+";\n};\n}\n";
        if(source.size()>limits.output_bytes)throw Status::LimitExceeded;
        return {name+".hpp",std::move(source)};
    }

    static std::string render_record(const detail::TypeRef& type,const detail::StructSpec& def,
            const RootOptions& options,Limits limits,detail::OperationBudget& budget,std::size_t& remaining,
            const std::string& local,const std::string& name,std::string& source,unsigned level,
            const std::string& base_name={},Wire wire={}) {
        if(level>=64)throw Status::LimitExceeded;
        // The frozen arena has checked inherited name/id collisions. Preserve base-first
        // wire order independently of whether the C++ aggregate uses a base subobject.
        const detail::StructSpec* chain[64];
        std::size_t layers=0,member_count=0;
        for(const auto* part=&def;;){
            if(part->ext!=detail::AggregateExt::Final)throw Status::Unsupported;
            if(layers>=64-level || part->members.size()>options.max_elements-member_count ||
               part->members.size()>(std::numeric_limits<std::size_t>::max)()-member_count)
                throw Status::LimitExceeded;
            chain[layers++]=part;
            member_count+=part->members.size();
            if(!part->base)break;
            debit_walk(options.type_steps,budget);
            const auto base=type.related(*part->base).resolve_alias(options.type_steps);
            part=std::get_if<detail::StructSpec>(&base.spec());
            if(!part)throw Status::InvalidArgument;
        }
        if(!member_count)throw Status::Unsupported;
        detail::DepthGuard depth(budget);if(depth.status()!=Status::Ok)throw depth.status();
        const bool modern=options.mapping==CppMapping::Modern;
        source+="struct "+local;
        if(!base_name.empty())source+=" : public "+base_name+" {\n    using XTypesDirectBase="+base_name+";\n";
        else source+=(limits.public_inheritance && !level)?" {\n":" final {\n";
        std::string fields;
        std::string manifest;
        while(layers)for(const auto& member:chain[--layers]->members){
            if(member.non_serialized || member.external || member.try_construct!=detail::TryConstruct::Discard ||
               (member.key && member.optional))throw Status::Unsupported;
            if(member.name.size()>128 || member.name.size()+6>limits.identifier_bytes)throw Status::LimitExceeded;
            const auto work=budget.charge(member.name.size()+1,1,768+member.name.size()*6+name.size());
            if(work!=Status::Ok)throw work;
            // Validate the original spelling before emitting it in identifiers and string literals.
            (void)PrimitiveCodecGenerator::identifier(member.name);
            debit_walk(options.type_steps,budget);
            const auto resolved=type.related(member.type).resolve_alias(options.type_steps);
            const auto id=std::to_string(member.id);
            const bool inherited=!base_name.empty() && layers!=0;
            std::string discarded;
            auto local_limit=limits.types;
            auto [cpp,children,descriptor]=render_field(member,resolved,options,limits,budget,
                inherited?local_limit:remaining,name,inherited?discarded:source,level);
            const auto field="field_"+member.name;
            if(!inherited)source+="    "+cpp+" "+field+"{};\n";
            if(modern && !inherited){
                source+="    const "+cpp+"& get_"+member.name+"() const noexcept {return "+field+";}\n";
                source+="    void set_"+member.name+"("+cpp+" v) noexcept {"+field+"=v;}\n";
            }
            fields+=",\n        dds::xtypes::detail::"+std::string(descriptor)+"<"+id+",&"+name+"::"+field+children+">";
            manifest+="        {"+id+",\""+member.name+"\","+(member.key?"true":"false")+","+
                      (member.optional?"true":"false")+"},\n";
            if(source.size()>limits.output_bytes || fields.size()>limits.output_bytes-source.size() ||
               manifest.size()>limits.output_bytes-source.size()-fields.size())throw Status::LimitExceeded;
        }
        if(!level){
            const auto support="dds::xtypes::detail::StaticTypeSupport<"+name+fields+">";
            source+="    using Support="+(wire.bytes?"dds::xtypes::detail::GeneratedSupport<"+support+","+
                wire.policy()+">":support)+";\n";
        }
        source+="    struct Member {std::uint32_t id;const char* name;bool key;bool optional;};\n"
            "    inline static constexpr std::array<Member,"+std::to_string(member_count)+"> members{{\n"+
            manifest+"    }};\n};\n";
        if(source.size()>limits.output_bytes)throw Status::LimitExceeded;
        return fields;
    }

    template<class At,class Render>
    static Status prepare(std::size_t count,std::size_t extra,Limits limits,detail::OperationBudget& budget,
                          PrimitiveGenerationPlan& out,At at,Render render) noexcept {
        if(!count)return Status::InvalidArgument;
        if(count>limits.types || count>limits.files || extra>limits.files-count)return Status::LimitExceeded;
        const auto headers=count+extra;
        constexpr std::string_view inventory="manifest.tsv";
        if(limits.emit_manifest && (headers==limits.files || inventory.size()>limits.path_bytes))
            return Status::LimitExceeded;
        const auto total=headers+std::size_t(limits.emit_manifest);
        try{
            auto st=budget.charge(1,1,sizeof(State));if(st!=Status::Ok)return st;
            auto next=std::make_shared<State>();
            if(total>next->files.max_size())return Status::LimitExceeded;
            st=budget.charge(total,1,total*sizeof(GeneratedPrimitiveHeader));
            if(st!=Status::Ok)return st;
            next->files.reserve(total);
            std::set<std::string> paths;
            const auto add=[&](GeneratedPrimitiveHeader file){
                if(file.relative_path.size()>limits.path_bytes || file.text.size()>limits.output_bytes-next->bytes)
                    throw Status::LimitExceeded;
                const auto n=file.relative_path.size();
                std::size_t levels=1;
                for(auto size=paths.size();size;size>>=1)++levels;
                const auto work=budget.charge(n*(2*levels+1),3,2*n+sizeof(std::string));
                if(work!=Status::Ok)throw work;
                auto key=file.relative_path;
                for(char& ch:key)if(ch>='A' && ch<='Z')ch=static_cast<char>(ch-'A'+'a');
                if(!paths.insert(std::move(key)).second)throw Status::InvalidArgument;
                next->bytes+=file.text.size();
                next->files.push_back(std::move(file));
            };
            for(std::size_t i=0;i<count;++i){
                const auto n=at(i).stem.size();
                if(n>128 || n+5>limits.identifier_bytes || n+9>limits.path_bytes)return Status::LimitExceeded;
                st=budget.charge(1,1,1024);if(st!=Status::Ok)return st;
                render(i,add);
            }
            if(next->files.size()!=headers)return Status::Error;
            if(limits.emit_manifest){
                // Paths are controlled ASCII stems. Inventory covers headers only, in root order.
                constexpr std::string_view heading="path\tbytes\n";
                st=budget.charge(1,2,inventory.size()+heading.size());if(st!=Status::Ok)return st;
                std::string body(heading);
                for(const auto& file:next->files){
                    st=budget.charge(file.relative_path.size()+1,2,file.relative_path.size()+48);
                    if(st!=Status::Ok)return st;
                    body+=file.relative_path;
                    body+='\t';
                    body+=std::to_string(file.text.size());
                    body+='\n';
                    if(body.size()>limits.output_bytes-next->bytes)return Status::LimitExceeded;
                }
                next->bytes+=body.size();
                next->files.push_back({std::string(inventory),std::move(body),GeneratedFileKind::Manifest});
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

using GenerationPlan=PrimitiveGenerationPlan;
using GeneratorOptions=GenerationPlan::GeneratorOptions;
using GeneratedFile=GeneratedPrimitiveHeader;

inline detail::Status generate_type(const detail::TypeRef& root,const GeneratorOptions& options,
        detail::OperationBudget& budget,std::vector<GeneratedFile>& out) noexcept {
    return GenerationPlan::generate_type(root,options,budget,out);
}
inline detail::Status generate(const detail::ParsedTypeDocument& document,const GeneratorOptions& options,
        detail::OperationBudget& budget,std::vector<GeneratedFile>& out) noexcept {
    return GenerationPlan::generate(document,options,budget,out);
}

// Profile-aware one-shot entry points share the same checks as a reusable plan.
// Neither successful generation nor the emitted text conveys wire authority.
template<class RequestProfile,class Bound>
inline detail::Status generate(const detail::ParsedTypeDocument& document,const GeneratorOptions& options,
        const std::vector<RequestProfile>& profiles,const std::vector<Bound>& bindings,
        detail::OperationBudget& budget,std::vector<GeneratedFile>& out) noexcept {
    GenerationPlan plan;
    const auto st=GenerationPlan::compile(document,options,profiles,bindings,budget,plan);
    return st==detail::Status::Ok?plan.emit(budget,out):st;
}
template<class RequestProfile,class Bound>
inline detail::Status generate_type(const detail::TypeRef& root,const GeneratorOptions& options,
        const std::vector<RequestProfile>& profiles,const std::vector<Bound>& bindings,
        detail::OperationBudget& budget,std::vector<GeneratedFile>& out) noexcept {
    using detail::Status;
    if(options.roots.size()!=1 || profiles.size()!=1 || bindings.size()!=1)return Status::InvalidArgument;
    const auto st=budget.charge(1,1,sizeof(detail::TypeRef));if(st!=Status::Ok)return st;
    try{return generate(detail::ParsedTypeDocument{{root},{}},options,profiles,bindings,budget,out);}
    catch(const std::bad_alloc&){return Status::NoMemory;}
    catch(...){return Status::Error;}
}
} // namespace dds::xtypes::codegen
