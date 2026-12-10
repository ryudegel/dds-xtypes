#include <dds/xtypes/frontend/XmlTypeSource.hpp>
#include <dds/xtypes/detail/AggregateResolver.hpp>
#include <dds/xtypes/detail/EnumeratedResolver.hpp>
#include <dds/xtypes/detail/ScopeRegistry.hpp>
#include <libxml/parser.h>
#include <algorithm>
#include <array>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <map>
#include <set>

namespace dds::xtypes::frontend {
namespace {
using namespace detail;
namespace fs=std::filesystem;
using Node=const xmlNode*;
using Doc=std::unique_ptr<xmlDoc,decltype(&xmlFreeDoc)>;
struct XmlStringDeleter { void operator()(xmlChar* p) const noexcept {xmlFree(p);} };
using XmlString=std::unique_ptr<xmlChar,XmlStringDeleter>;
constexpr std::string_view dds_ns="http://www.omg.org/dds";
[[noreturn]] void invalid(const char* reason) {throw std::invalid_argument(reason);}
std::string_view view(const xmlChar* p) {return p?reinterpret_cast<const char*>(p):"";}
std::string_view tag(Node n) {return view(n->name);}
std::string_view ns(Node n) {return n->ns?view(n->ns->href):std::string_view{};}
std::string_view trim(std::string_view s) {
    constexpr std::string_view space=" \t\r\n";
    const auto first=s.find_first_not_of(space);
    if (first==std::string_view::npos) return {};
    return s.substr(first,s.find_last_not_of(space)-first+1);
}
std::optional<std::string> attr(Node n,const char* key) {
    if (!xmlHasNsProp(n,BAD_CAST key,nullptr)) return {};
    XmlString p(xmlGetNoNsProp(n,BAD_CAST key));
    if (!p) throw std::bad_alloc();
    return std::string(view(p.get()));
}
std::string required(Node n,const char* key) {
    const auto a=attr(n,key);if(!a||a->empty()) invalid("missing XML attribute");return *a;
}
void attrs(Node n,std::initializer_list<std::string_view> allowed) {
    for (auto* a=n->properties;a;a=a->next) {
        const auto name=view(a->name);
        // Schema hints are inert. Never resolve them or run XSD validation
        // that could fetch an external schema. Only root hints are accepted.
        if (a->ns && tag(n)=="types" && view(a->ns->href)=="http://www.w3.org/2001/XMLSchema-instance" &&
            (name=="schemaLocation" || name=="noNamespaceSchemaLocation")) continue;
        if (a->ns || std::find(allowed.begin(),allowed.end(),name)==allowed.end()) invalid("unsupported XML attribute");
    }
}
template<class F> void elements(Node n,F&& f) {
    for(auto* child=n->children;child;child=child->next) {
        if(child->type==XML_ELEMENT_NODE) {if(ns(child)!=ns(n))invalid("XML namespace mismatch");f(child);}
        else if(child->type!=XML_COMMENT_NODE && !(child->type==XML_TEXT_NODE && xmlIsBlankNode(child))) invalid("unsupported XML content");
    }
}
void leaf(Node n) {elements(n,[](Node){invalid("unexpected XML child");});}
template<class T> T number(std::string_view text) {
    text=trim(text);T value{};if(text.empty())invalid("empty numeric literal");
    const auto parsed=std::from_chars(text.data(),text.data()+text.size(),value,10);
    if(parsed.ec!=std::errc{} || parsed.ptr!=text.data()+text.size())invalid("unsupported or out-of-range decimal literal");
    return value;
}
std::uint32_t bound(std::string_view text) {
    if(trim(text)=="-1") return 0;
    const auto n=number<std::uint32_t>(text);if(!n)invalid("zero XML bound");return n;
}
AnnotationSetting<bool> boolean(Node n,const char* key) {
    const auto a=attr(n,key);if(!a)return {};
    const auto v=trim(*a);if(v=="true"||v=="1")return AnnotationSetting<bool>::explicit_value(true);
    if(v=="false"||v=="0")return AnnotationSetting<bool>::explicit_value(false);
    invalid("invalid XML boolean");
}
AnnotationSetting<AutoId> autoid(Node n) {
    const auto a=attr(n,"autoid");if(!a)return {};
    if(*a=="hash")return AnnotationSetting<AutoId>::explicit_value(AutoId::Hash);
    // Annex A spelling is sequencial; accept the corrected spelling too.
    if(*a=="sequencial"||*a=="sequential")return AnnotationSetting<AutoId>::explicit_value(AutoId::Sequential);
    invalid("invalid XML autoid");
}
AggregateExt extensibility(std::string_view a) {
    if(a=="final")return AggregateExt::Final;
    if(a=="appendable")return AggregateExt::Appendable;
    if(a=="mutable")return AggregateExt::Mutable;
    invalid("invalid XML extensibility");
}
TryConstruct try_construct(std::string_view a) {
    if(a=="discard")return TryConstruct::Discard;
    if(a=="use_default")return TryConstruct::UseDefault;
    if(a=="trim")return TryConstruct::Trim;
    invalid("invalid XML tryConstruct");
}
int hex(char c) {
    if(c>='0'&&c<='9')return c-'0';
    if(c>='a'&&c<='f')return c-'a'+10;
    if(c>='A'&&c<='F')return c-'A'+10;
    invalid("invalid URI escape");
}
// Local absolute file:// URLs only; remote authorities, query and fragment
// syntax and embedded NUL are not allowed. UTF-8 percent escapes are decoded.
fs::path file_uri(std::string_view uri,const ExternalTypeLimits& limits) {
    if(uri.size()>limits.path_bytes)throw std::length_error("file URI limit");
    if(uri.substr(0,8)!="file:///" || uri.find_first_of("?#\\")!=std::string_view::npos)invalid("only local file:/// URIs supported");
    uri.remove_prefix(7);std::string path;path.reserve(uri.size());
    for(std::size_t i=0;i<uri.size();++i) {
        if(uri[i]=='%') {if(uri.size()-i<3)invalid("short URI escape");
            path+=static_cast<char>(16*hex(uri[i+1])+hex(uri[i+2]));i+=2;}
        else path+=uri[i];
    }
    if(!valid_utf8_no_nul(path)||path.find('\\')!=std::string::npos||path.substr(0,2)=="//")invalid("invalid decoded URI path");
#ifdef _WIN32
    if(path.size()<4||path[0]!='/'||path[2]!=':'||path[3]!='/')invalid("expected local drive URI");
    path.erase(0,1);
#endif
    auto result=fs::u8path(path);if(!result.is_absolute())invalid("relative file URI");return result;
}
class Session {
    ExternalTypeLimits limits_;
    AggregateExt fallback_;
    std::size_t bytes_, elements_=65536, include_calls_=0;
    TypeArenaBuilder arena_{{{65536,262144},4000000}};
    ScopeRegistry scope_{{65536,16u*1024u*1024u,4096,4096}};
    std::vector<NodeId> declarations_;
    std::vector<fs::path> include_dirs_;
    std::set<fs::path> active_,loaded_;
    std::map<Kind,NodeId> primitives_;
    void debit_element() {if(!elements_)throw std::length_error("XML element limit");--elements_;}
    NodeId add(TypeSpec spec) {const auto id=arena_.reserve_node();arena_.define_node(id,std::move(spec));return id;}
    void publish(NodeId id) {
        if(declarations_.size()>=limits_.type_count)throw std::length_error("XML type count");
        declarations_.push_back(id);
    }
    NodeId lookup(ScopeSymbolId owner,std::string_view name) {
        const auto id=scope_.resolve(owner,name);const auto node=scope_.at(id).node;
        if(!node)invalid("XML reference does not identify type");
        return *node;
    }
    // Reuse the source registry's forward/open/complete state. A forward
    // declaration never creates an output type before its definition.
    std::pair<NodeId,ScopeSymbolId> aggregate(ScopeSymbolId parent,const std::string& token,ScopeSymbolKind kind,bool forward=false) {
        std::optional<NodeId> existing;
        try {
            const auto& symbol=scope_.at(scope_.lookup(parent,token));
            if(symbol.parent==parent) {
                if(symbol.kind!=kind||symbol.state!=DeclarationState::Forward||!symbol.node)invalid("duplicate aggregate declaration");
                existing=symbol.node;
            }
        } catch(const std::out_of_range&) {} // no prior visible declaration
        const auto id=existing?*existing:arena_.reserve_node();
        return {id,scope_.declare(parent,token,kind,id,forward)};
    }
    NodeId simple(Node n,ScopeSymbolId owner,const char* type_key,const char* name_key,const char* string_key) {
        const auto t=required(n,type_key);const auto name=attr(n,name_key);const auto length=attr(n,string_key);
        if(t=="nonBasic") {
            if(!name||length)invalid("unsupported nonBasic type attributes");
            return lookup(owner,*name);
        }
        if(name)invalid("unexpected nonBasic name");
        if(t=="string"||t=="wstring")return add(StringSpec{t=="string"?Kind::String8:Kind::String16,length?bound(*length):0u});
        if(length)invalid("string bound on non-string");
        constexpr std::pair<std::string_view,Kind> kinds[]={{"boolean",Kind::Boolean},{"byte",Kind::Byte},
            {"char8",Kind::Char8},{"char16",Kind::Char16},{"int8",Kind::Int8},{"uint8",Kind::UInt8},
            {"int16",Kind::Int16},{"uint16",Kind::UInt16},{"int32",Kind::Int32},{"uint32",Kind::UInt32},
            {"int64",Kind::Int64},{"uint64",Kind::UInt64},{"float32",Kind::Float32},{"float64",Kind::Float64},{"float128",Kind::Float128}};
        for(const auto& k:kinds) if(t==k.first) {
            const auto it=primitives_.find(k.second);if(it!=primitives_.end())return it->second;
            const auto id=add(PrimitiveSpec{k.second});primitives_.emplace(k.second,id);return id;
        }
        invalid("unknown XML type");
    }
    NodeId member_type(Node n,ScopeSymbolId owner) {
        auto id=simple(n,owner,"type","nonBasicTypeName","stringMaxLength");
        if(const auto a=attr(n,"sequenceMaxLength"))id=add(SequenceSpec{id,bound(*a)});
        if(const auto a=attr(n,"arrayDimensions")) {
            std::vector<std::uint32_t> dims;std::string_view rest=*a;
            for(;;) {const auto sep=rest.find(',');const auto v=number<std::uint32_t>(rest.substr(0,sep));
                if(!v||dims.size()>=32)invalid("invalid XML array dimensions");
                dims.push_back(v);
                if(sep==std::string_view::npos)break;
                rest.remove_prefix(sep+1);}
            id=add(ArraySpec{id,std::move(dims)});
        }
        if(const auto a=attr(n,"mapMaxLength")) {
            const auto key=simple(n,owner,"mapKeyType","mapKeyNonBasicTypeName","mapKeyStringMaxLength");
            id=add(MapSpec{key,id,bound(*a)});
        } else if(attr(n,"mapKeyType")||attr(n,"mapKeyNonBasicTypeName")||attr(n,"mapKeyStringMaxLength"))invalid("map key without map bound");
        return id;
    }
    void structure(Node n,ScopeSymbolId parent) {
        attrs(n,{"name","baseType","extensibility","nested","autoid"});
        const auto token=required(n,"name");std::optional<NodeId> base;
        if(const auto a=attr(n,"baseType"))base=lookup(parent,*a);
        const auto declared=aggregate(parent,token,ScopeSymbolKind::Structure);
        const auto id=declared.first;const auto owner=declared.second;
        AggregateAnnotations annotations;annotations.autoid=autoid(n);annotations.nested=boolean(n,"nested");
        if(const auto a=attr(n,"extensibility"))annotations.extensibility=extensibility(*a);
        std::vector<StructMemberDeclaration> members;std::vector<std::string> tokens;
        elements(n,[&](Node m){debit_element();if(tag(m)!="member")invalid("unsupported struct child");
            attrs(m,{"name","type","nonBasicTypeName","stringMaxLength","sequenceMaxLength","arrayDimensions","mapMaxLength",
                "mapKeyType","mapKeyNonBasicTypeName","mapKeyStringMaxLength","id","key","optional","mustUnderstand","nonSerialized","external","tryConstruct"});
            leaf(m);auto mt=required(m,"name");const auto type=member_type(m,owner);
            StructMemberDeclaration d{idl_identifier(mt),type,{},{},{},{},{},{},{},{}};
            if(const auto a=attr(m,"id"))d.id=number<std::uint32_t>(*a);
            d.key=boolean(m,"key");d.optional=boolean(m,"optional");d.must_understand=boolean(m,"mustUnderstand");
            d.non_serialized=boolean(m,"nonSerialized");d.external=boolean(m,"external");
            if(const auto a=attr(m,"tryConstruct"))d.try_construct=AnnotationSetting<TryConstruct>::explicit_value(try_construct(*a));
            // Collection external/tryConstruct scope is ambiguous in this XML
            // profile; reject rather than apply a member flag to the element.
            if((attr(m,"sequenceMaxLength")||attr(m,"arrayDimensions")||attr(m,"mapMaxLength")) &&
                (d.external.present()||d.try_construct.present()))invalid("unsupported collection flag scope");
            scope_.declare_member(owner,mt);tokens.push_back(std::move(mt));members.push_back(std::move(d));});
        std::vector<std::string_view> names;for(const auto& t:tokens)names.push_back(t);
        auto name=scope_.qualified_name(owner);name.erase(0,2);
        scope_.declare_members(owner,names,[&]{arena_.define_node(id,resolve_struct(arena_,name,base,members,annotations,scope_.enclosing_defaults(parent),fallback_));});
        scope_.finish(owner);publish(id);
    }
    DiscriminatorValue label(NodeId disc,ScopeSymbolId owner,std::string_view text) {
        std::size_t budget=4096;
        const auto resolved=resolve_alias_node(disc,[&](NodeId id)->const TypeSpec& {return arena_.defined_at(id);},budget);
        const auto& spec=arena_.defined_at(resolved);
        if(const auto* en=std::get_if<EnumSpec>(&spec)) {
            const auto& literal=scope_.at(scope_.resolve(owner,trim(text)));
            if(!literal.enumerator || scope_.at(literal.enumerator->enumeration).node!=resolved)invalid("wrong enum discriminator literal");
            return std::int64_t(en->literals.at(literal.enumerator->index).value);
        }
        const auto* p=std::get_if<PrimitiveSpec>(&spec);
        if(!p)invalid("invalid XML discriminator type");
        // The shared frozen arena checks width, Unicode scalar domain,
        // duplicates and enum labels. The literal subset deliberately does
        // not evaluate arbitrary IDL source expressions.
        switch(p->kind) {
        case Kind::Boolean:
            if(trim(text)=="TRUE")return std::uint64_t{1};
            if(trim(text)=="FALSE")return std::uint64_t{0};
            invalid("invalid Boolean discriminator label");
        case Kind::Int8:case Kind::Int16:case Kind::Int32:case Kind::Int64:return number<std::int64_t>(text);
        case Kind::Byte:case Kind::UInt8:case Kind::UInt16:case Kind::UInt32:case Kind::UInt64:return number<std::uint64_t>(text);
        default:invalid("unsupported XML discriminator literal domain");
        }
    }
    void union_type(Node n,ScopeSymbolId parent) {
        attrs(n,{"name","extensibility","nested","autoid"});
        const auto declared=aggregate(parent,required(n,"name"),ScopeSymbolKind::Union);
        const auto id=declared.first;const auto owner=declared.second;
        AggregateAnnotations annotations;annotations.autoid=autoid(n);annotations.nested=boolean(n,"nested");
        if(const auto a=attr(n,"extensibility"))annotations.extensibility=extensibility(*a);
        std::optional<NodeId> disc;DiscriminatorAnnotations da;
        std::vector<UnionBranchDeclaration> branches;std::vector<std::string> tokens;
        elements(n,[&](Node child){debit_element();const auto t=tag(child);
            if(t=="discriminator") {
                if(disc||!branches.empty())invalid("misplaced union discriminator");
                attrs(child,{"type","nonBasicTypeName","key"});leaf(child);
                disc=simple(child,owner,"type","nonBasicTypeName","stringMaxLength");da.key=boolean(child,"key");
            } else if(t=="case") {
                if(!disc)invalid("missing union discriminator");
                attrs(child,{});UnionCaseLabels cases;std::optional<UnionBranchDeclaration> branch;
                elements(child,[&](Node c){debit_element();
                    if(branch)invalid("union member must be last in case");
                    if(tag(c)=="caseDiscriminator") {attrs(c,{"value"});leaf(c);const auto value=required(c,"value");
                        if(trim(value)=="default") {if(cases.is_default)invalid("duplicate default label");cases.is_default=true;}
                        else cases.labels.push_back(label(*disc,owner,value));
                    } else if(tag(c)=="member") {
                        attrs(c,{"name","type","nonBasicTypeName","stringMaxLength","sequenceMaxLength","arrayDimensions","mapMaxLength",
                            "mapKeyType","mapKeyNonBasicTypeName","mapKeyStringMaxLength","external","tryConstruct"});leaf(c);
                        auto token=required(c,"name");const auto type=member_type(c,owner);
                        UnionBranchDeclaration d{idl_identifier(token),type,std::move(cases)};
                        d.external=boolean(c,"external");if(const auto a=attr(c,"tryConstruct"))d.try_construct=AnnotationSetting<TryConstruct>::explicit_value(try_construct(*a));
                        if((attr(c,"sequenceMaxLength")||attr(c,"arrayDimensions")||attr(c,"mapMaxLength"))&&
                            (d.external.present()||d.try_construct.present()))invalid("unsupported collection flag scope");
                        scope_.declare_member(owner,token);tokens.push_back(std::move(token));branch=std::move(d);
                    } else invalid("unsupported union case child");});
                if(!branch)invalid("missing union member");
                branches.push_back(std::move(*branch));
            } else invalid("unsupported union child");});
        if(!disc)invalid("missing union discriminator");
        std::vector<std::string_view> names;for(const auto& t:tokens)names.push_back(t);
        auto name=scope_.qualified_name(owner);name.erase(0,2);
        scope_.declare_members(owner,names,[&]{arena_.define_node(id,resolve_union(arena_,UnionIdPolicy::SeparateDiscriminator,
            name,*disc,{},branches,annotations,da,scope_.enclosing_defaults(parent),fallback_));});
        scope_.finish(owner);publish(id);
    }
    void alias(Node n,ScopeSymbolId parent) {
        attrs(n,{"name","type","nonBasicTypeName","stringMaxLength","sequenceMaxLength","arrayDimensions","mapMaxLength","mapKeyType","mapKeyNonBasicTypeName","mapKeyStringMaxLength"});leaf(n);
        const auto type=member_type(n,parent);const auto id=arena_.reserve_node();
        const auto owner=scope_.declare(parent,required(n,"name"),ScopeSymbolKind::Alias,id);
        auto name=scope_.qualified_name(owner);name.erase(0,2);arena_.define_node(id,AliasSpec{std::move(name),type});publish(id);
    }
    void enumeration(Node n,ScopeSymbolId parent) {
        attrs(n,{"name","bitBound"});const auto token=required(n,"name");
        const auto bitbound=attr(n,"bitBound");const auto bits=bitbound?number<std::uint32_t>(*bitbound):32u;
        std::vector<std::string> tokens;std::vector<EnumLiteralDeclaration> values;
        elements(n,[&](Node m){debit_element();if(tag(m)!="enumerator")invalid("unsupported enum child");
            attrs(m,{"name","value","defaultLiteral"});leaf(m);auto name=required(m,"name");
            const auto v=attr(m,"value");values.push_back({idl_identifier(name),v?std::optional<std::int64_t>{number<std::int64_t>(*v)}:std::nullopt,boolean(m,"defaultLiteral").resolve(false,true)});tokens.push_back(std::move(name));});
        const auto id=arena_.reserve_node();std::vector<std::string_view> names;for(const auto& t:tokens)names.push_back(t);
        scope_.declare_enumeration(parent,token,id,names,[&](const ScopeRegistry& registry,ScopeSymbolId owner){
            auto name=registry.qualified_name(owner);name.erase(0,2);arena_.define_node(id,resolve_enum(std::move(name),values,bits));});publish(id);
    }
    void bitmask(Node n,ScopeSymbolId parent) {
        attrs(n,{"name","bitBound"});const auto bitbound=attr(n,"bitBound");const auto bits=bitbound?number<std::uint32_t>(*bitbound):32u;
        const auto id=arena_.reserve_node();const auto owner=scope_.declare(parent,required(n,"name"),ScopeSymbolKind::Bitmask,id);
        std::vector<BitFlagDeclaration> flags;std::set<std::string> names;
        elements(n,[&](Node m){debit_element();if(tag(m)!="flag")invalid("unsupported bitmask child");attrs(m,{"name","position"});leaf(m);
            auto name=idl_identifier(required(m,"name"));if(!names.insert(idl_fold(name)).second)invalid("duplicate flag name");
            flags.push_back({std::move(name),number<std::uint64_t>(required(m,"position"))});});
        auto name=scope_.qualified_name(owner);name.erase(0,2);arena_.define_node(id,resolve_bitmask(std::move(name),flags,bits));publish(id);
    }
    fs::path find_include(std::string_view name,const fs::path& directory) const {
        if(name.empty()||name.size()>limits_.path_bytes||!valid_utf8_no_nul(name))invalid("invalid XML include path");
        if(name.substr(0,8)=="file:///")return file_uri(name,limits_);
        if(name.find_first_of(":\\?#")!=std::string_view::npos)invalid("unsupported include URI");
        const auto p=fs::u8path(std::string(name));if(p.is_absolute())invalid("absolute include requires file URI");
        if(!directory.empty()&&fs::is_regular_file(directory/p))return directory/p;
        for(const auto& d:include_dirs_)if(fs::is_regular_file(d/p))return d/p;
        invalid("XML include not found");
    }
    void declarations(Node n,ScopeSymbolId owner,const fs::path& directory,std::size_t depth) {
        if(depth>64)throw std::length_error("XML nesting limit");
        elements(n,[&](Node child){debit_element();const auto t=tag(child);
            if(t=="module") {attrs(child,{"name","autoid"});ModuleDefaultSettings defaults;defaults.autoid=autoid(child);
                const auto module=scope_.declare_module(owner,required(child,"name"),defaults);declarations(child,module,directory,depth+1);}
            else if(t=="include"||t=="include2") {attrs(child,{"file"});leaf(child);
                if(++include_calls_>limits_.include_count)throw std::length_error("XML include count");
                // Includes are supported only at document scope; including a
                // whole types library inside a module needs source-scope semantics.
                if(owner)invalid("module-scoped include unsupported");
                file(find_include(required(child,"file"),directory),depth+1);}
            else if(t=="struct")structure(child,owner);
            else if(t=="union")union_type(child,owner);
            else if(t=="forward_dcl") {attrs(child,{"name","kind"});leaf(child);const auto kind=required(child,"kind");
                if(kind!="struct"&&kind!="union")invalid("unsupported forward declaration kind");
                (void)aggregate(owner,required(child,"name"),kind=="struct"?ScopeSymbolKind::Structure:ScopeSymbolKind::Union,true);}
            else if(t=="typedef")alias(child,owner);
            else if(t=="enum")enumeration(child,owner);
            else if(t=="bitmask")bitmask(child,owner);
            else invalid("unsupported XML declaration");});
    }
    void parse(std::string_view text,const fs::path& directory,std::size_t depth) {
        if(depth>64)throw std::length_error("XML include depth");
        if(text.empty()||!valid_utf8_no_nul(text)||text.find("<!DOCTYPE")!=std::string_view::npos)invalid("invalid UTF-8 or prohibited XML DTD");
        if(text.size()>static_cast<std::size_t>((std::numeric_limits<int>::max)()))throw std::length_error("XML document size");
        // No NOENT, DTDLOAD, DTDATTR, HUGE, RECOVER or XInclude processing.
        Doc doc(xmlReadMemory(text.data(),static_cast<int>(text.size()),nullptr,"UTF-8",XML_PARSE_NONET|XML_PARSE_NOERROR|XML_PARSE_NOWARNING),xmlFreeDoc);
        if(!doc||doc->intSubset||doc->extSubset)invalid("malformed XML or prohibited DTD");
        const auto root=xmlDocGetRootElement(doc.get());if(!root||tag(root)!="types"||(ns(root)!=dds_ns&&!ns(root).empty()))invalid("expected DDS types root");
        attrs(root,{});declarations(root,0,directory,depth);
    }
public:
    Session(const ExternalTypeLimits& limits,AggregateExt fallback,const std::vector<std::string>& includes)
        :limits_(limits),fallback_(fallback),bytes_(limits.source_bytes) {
        if(includes.size()>limits_.include_count)throw std::length_error("XML include path count");
        for(const auto& p:includes){auto d=fs::canonical(file_uri(p,limits_));if(!fs::is_directory(d))invalid("include path is not directory");include_dirs_.push_back(std::move(d));}
    }
    void file(const fs::path& path,std::size_t depth=0) {
        if(depth>64)throw std::length_error("XML include depth");
        const auto p=fs::canonical(path);if(!fs::is_regular_file(p))invalid("XML source is not regular file");
        if(active_.count(p))invalid("cyclic XML include");
        if(loaded_.count(p))return;
        if(!depth)include_dirs_.insert(include_dirs_.begin(),p.parent_path());
        active_.insert(p);
        std::ifstream stream(p,std::ios::binary);if(!stream)invalid("cannot open XML source");
        std::string text;std::array<char,8192> chunk{};
        while(stream) {stream.read(chunk.data(),static_cast<std::streamsize>(chunk.size()));const auto count=static_cast<std::size_t>(stream.gcount());
            if(count>bytes_)throw std::length_error("XML cumulative source byte limit");
            bytes_-=count;text.append(chunk.data(),count);}
        if(!stream.eof()||stream.bad())invalid("XML source read failure");
        parse(text,p.parent_path(),depth);active_.erase(p);loaded_.insert(p);
    }
    void document(std::string_view text) {if(text.size()>bytes_)throw std::length_error("XML source byte limit");bytes_-=text.size();parse(text,{},0);}
    std::vector<TypeRef> finish() {
        scope_.validate_complete();if(declarations_.empty())return {};
        const auto frozen=arena_.freeze();scope_.validate_complete(frozen->graph());
        std::vector<TypeRef> result;result.reserve(declarations_.size());for(auto id:declarations_)result.emplace_back(frozen,id);return result;
    }
};
} // namespace
XmlTypeSource::XmlTypeSource(detail::AggregateExt default_ext):default_ext_(default_ext) {
    if(default_ext!=detail::AggregateExt::Final&&default_ext!=detail::AggregateExt::Appendable&&default_ext!=detail::AggregateExt::Mutable)invalid("invalid XML default extensibility");
}
std::vector<detail::TypeRef> XmlTypeSource::load_uri(std::string_view uri,const std::vector<std::string>& includes,const detail::ExternalTypeLimits& limits) const {
    Session session(limits,default_ext_,includes);session.file(file_uri(uri,limits));return session.finish();
}
std::vector<detail::TypeRef> XmlTypeSource::load_document(std::string_view document,const std::vector<std::string>& includes,const detail::ExternalTypeLimits& limits) const {
    Session session(limits,default_ext_,includes);session.document(document);return session.finish();
}
} // namespace dds::xtypes::frontend
