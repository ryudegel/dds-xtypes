// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/AnnotationStringDescriptor.hpp>
#include <dds/xtypes/detail/AnnotationLiteral.hpp>
#include <dds/xtypes/frontend/XmlTypeSource.hpp>
#include <dds/xtypes/detail/AggregateResolver.hpp>
#include <dds/xtypes/detail/EnumeratedResolver.hpp>
#include "ScopedIntegerConstants.hpp"
#include <libxml/parser.h>
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <utility>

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
        if (a->ns && (tag(n)=="types" || tag(n)=="dds") && view(a->ns->href)=="http://www.w3.org/2001/XMLSchema-instance" &&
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
Kind primitive_kind(std::string_view text) {
    constexpr std::pair<std::string_view,Kind> kinds[]={{"boolean",Kind::Boolean},{"byte",Kind::Byte},
        {"char8",Kind::Char8},{"char16",Kind::Char16},{"int8",Kind::Int8},{"uint8",Kind::UInt8},
        {"int16",Kind::Int16},{"uint16",Kind::UInt16},{"int32",Kind::Int32},{"uint32",Kind::UInt32},
        {"int64",Kind::Int64},{"uint64",Kind::UInt64},{"float32",Kind::Float32},{"float64",Kind::Float64},{"float128",Kind::Float128}};
    for(const auto& entry:kinds) if(text==entry.first)return entry.second;
    invalid("unknown XML primitive type");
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
struct XmlParseFailure {Status status;};
void require_ok(Status status){if(status!=Status::Ok)throw XmlParseFailure{status};}
void initialize_xml() {
    static std::once_flag initialized;
    std::call_once(initialized,[] {xmlInitParser();});
}

class Session {
    ExternalTypeLimits limits_;
    XmlProfile profile_=XmlProfile::Omg;
    AggregateExt fallback_;
    std::size_t bytes_, elements_=65536, include_calls_=0;
    TypeArenaBuilder arena_{{{65536,262144},4000000}};
    ScopeRegistry scope_{{65536,16u*1024u*1024u,4096,4096}};
    xml_detail::ScopedIntegerConstants constants_{scope_};
    std::vector<NodeId> declarations_;
    struct Application {
        AnnotationSite site;
        NodeId schema;
        AnnotationLexicalValues values;
    };
    std::map<ScopeSymbolId,NodeId> schemas_;
    std::vector<Application> applications_;
    std::vector<fs::path> include_dirs_;
    std::set<fs::path> active_;
    std::set<std::pair<ScopeSymbolId,fs::path>> loaded_;
    std::set<std::string> active_sources_;
    std::set<std::pair<ScopeSymbolId,std::string>> loaded_sources_;
    const TypeParseOptions* options_=nullptr;
    TypeSourceResolver* resolver_=nullptr;
    OperationBudget* budget_=nullptr;
    detail::ParseFailure* failure_=nullptr;
    std::map<Kind,NodeId> primitives_;
    // Preserve the first source witness while DOM/source ownership is live.
    // XML line is the declaration context, not a fabricated exact column.
    template<class F> void with_source_diagnostic(std::string_view uri,Node node,F&& fn) {
        if(!failure_){std::forward<F>(fn)();return;}
        const auto record=[&](Status st) noexcept {
            if(failure_->status!=Status::Ok)return;
            const auto line=node?xmlGetLineNo(node):0L;
            record_parse_failure(*failure_,st,uri,line>0?static_cast<std::size_t>(line):0,0);
        };
        try {std::forward<F>(fn)();}
        catch(const XmlParseFailure& e){record(e.status);throw;}
        catch(const std::bad_alloc&){record(Status::NoMemory);throw;}
        catch(const ValidationStepsExceeded&){record(Status::BudgetExceeded);throw;}
        catch(const std::length_error&){record(Status::LimitExceeded);throw;}
        catch(const std::logic_error&){record(Status::Malformed);throw;}
        catch(...){record(Status::Error);throw;}
    }
    void debit_element() {
        if(!elements_)throw std::length_error("XML element limit");
        if(budget_)require_ok(budget_->charge(1,1,0));
        --elements_;
    }
    NodeId add(TypeSpec spec) {const auto id=arena_.reserve_node();arena_.define_node(id,std::move(spec));return id;}
    void publish(NodeId id) {
        if(declarations_.size()>=limits_.type_count)throw std::length_error("XML type count");
        declarations_.push_back(id);
    }
    ScopeSymbolId resolve_symbol(ScopeSymbolId owner,std::string_view name) {
        if(!budget_)return scope_.resolve(owner,name);
        ParserSemanticWork work(*budget_);
        return scope_.resolve(owner,name,work.remaining());
    }
    ScopeSymbolId lookup_symbol(ScopeSymbolId owner,std::string_view name) {
        if(!budget_)return scope_.lookup(owner,name);
        ParserSemanticWork work(*budget_);
        return scope_.lookup(owner,name,work.remaining());
    }
    NodeId lookup(ScopeSymbolId owner,std::string_view name) {
        const auto id=resolve_symbol(owner,name);
        const auto node=scope_.at(id).node;
        if(!node)invalid("XML reference does not identify type");
        return *node;
    }
    // Reuse the source registry's forward/open/complete state. A forward
    // declaration never creates an output type before its definition.
    std::pair<NodeId,ScopeSymbolId> aggregate(ScopeSymbolId parent,const std::string& token,ScopeSymbolKind kind,bool forward=false) {
        std::optional<NodeId> existing;
        try {
            const auto& symbol=scope_.at(lookup_symbol(parent,token));
            if(symbol.parent==parent) {
                if(symbol.kind!=kind||symbol.state!=DeclarationState::Forward||!symbol.node)invalid("duplicate aggregate declaration");
                existing=symbol.node;
            }
        } catch(const std::out_of_range&) {} // no prior visible declaration
        const auto id=existing?*existing:arena_.reserve_node();
        return {id,scope_.declare(parent,token,kind,id,forward)};
    }
    template<class T> T integer(ScopeSymbolId owner,std::string_view text,unsigned width=64) {
        return detail::IntegerExpression::narrow<T>(constants_.evaluate(owner,text,width));
    }
    std::uint32_t bound(ScopeSymbolId owner,std::string_view text,bool allow_unbounded) {
        // 문자열, 시퀀스, 맵에서 리터럴 -1은 길이 제한이 없음을 뜻한다.
        if(allow_unbounded&&trim(text)=="-1")return 0;
        const auto value=integer<std::uint32_t>(owner,text);
        if(!value)invalid("zero XML bound");
        return value;
    }
    NodeId resolve_alias(NodeId node) const {
        std::size_t budget=4096;
        return resolve_alias_node(node,[&](NodeId id)->const TypeSpec& {return arena_.defined_at(id);},budget);
    }
    std::map<ScopeSymbolId,double> reals_;
    double real_expression(ScopeSymbolId owner,std::string_view& text,unsigned minimum=0,unsigned depth=0){
        if(depth>=64 || (options_ && depth>=options_->limits.syntax_depth))
            throw std::length_error("floating expression depth");
        text=trim(text);
        if(text.empty())invalid("missing floating operand");
        double result=0;
        const auto first=text.front();
        if(first=='+' || first=='-' || first=='('){
            text.remove_prefix(1);
            result=real_expression(owner,text,first=='('?0:3,depth+1);
            if(first=='-')result=-result;
            if(first=='('){
                if(text.empty() || text.front()!=')')invalid("unclosed floating expression");
                text.remove_prefix(1);
            }
        }else if(idl_alpha(first) || first=='_' || first==':'){
            std::size_t count=0;
            for(const auto c:text){
                if(!idl_alpha(c) && !(c>='0' && c<='9') && c!='_' && c!=':')break;
                ++count;
            }
            const auto it=reals_.find(resolve_symbol(owner,text.substr(0,count)));
            if(it==reals_.end())invalid("expected earlier floating constant");
            result=it->second;
            text.remove_prefix(count);
        }else{
            const auto parsed=std::from_chars(text.data(),text.data()+text.size(),result,std::chars_format::general);
            if(parsed.ec!=std::errc{} || !std::isfinite(result))invalid("invalid floating operand");
            text.remove_prefix(static_cast<std::size_t>(parsed.ptr-text.data()));
        }
        for(;;){
            text=trim(text);
            if(text.empty() || text.front()==')')return result;
            const auto op=text.front();
            const unsigned priority=(op=='+' || op=='-')?1:(op=='*' || op=='/')?2:0;
            if(!priority)invalid("unknown floating operator");
            if(priority<minimum)return result;
            text.remove_prefix(1);
            const auto rhs=real_expression(owner,text,priority+1,depth+1);
            if(op=='/' && rhs==0)invalid("floating division by zero");
            result=op=='+'?result+rhs:op=='-'?result-rhs:op=='*'?result*rhs:result/rhs;
            if(!std::isfinite(result))invalid("floating overflow");
        }
    }
    void constant(Node n,ScopeSymbolId owner) {
        attrs(n,{"name","type","nonBasicTypeName","value"});
        leaf(n);
        const auto type=required(n,"type");
        const auto alias_name=attr(n,"nonBasicTypeName");
        Kind kind;
        std::uint32_t bound_value=0;
        if(type=="nonBasic") {
            if(!alias_name)invalid("missing XML constant type name");
            const auto& spec=arena_.defined_at(resolve_alias(lookup(owner,*alias_name)));
            if(const auto* primitive=std::get_if<PrimitiveSpec>(&spec))kind=primitive->kind;
            else if(const auto* str=std::get_if<StringSpec>(&spec)){
                kind=str->kind;bound_value=str->bound;
            }else invalid("unsupported XML constant alias");
        } else {
            if(alias_name)invalid("unexpected XML constant type name");
            kind=type=="string"?Kind::String8:primitive_kind(type);
        }
        const auto name=xml_token(n),raw=required(n,"value");
        auto value=trim(raw);
        if(kind==Kind::String8 || kind==Kind::Boolean || kind==Kind::Float32 || kind==Kind::Float64){
            if(budget_)require_ok(budget_->charge(value.size()+1,1,value.size()*8));
            if(kind==Kind::String8){
                if(value.size()<2 || value.front()!='"' || value.back()!='"')invalid("expected quoted string");
                value.remove_prefix(1);value.remove_suffix(1);
                for(std::size_t i=0;i<value.size();++i){
                    if(value[i]=='"')invalid("unescaped string quote");
                    if(value[i]=='\\' && ++i==value.size())invalid("incomplete escape");
                }
                auto decode=[&](std::size_t& steps){
                    const auto decoded=AnnotationLiteral::parse_string_content(kind,value,steps);
                    if(bound_value && std::get<std::string>(decoded).size()>bound_value)invalid("string bound");
                };
                if(budget_){ParserSemanticWork work(*budget_);decode(work.remaining());}
                else {std::size_t steps=4000000;decode(steps);}
            }else if(kind==Kind::Boolean){
                if(value!="TRUE" && value!="FALSE" && value!="true" && value!="false")invalid("invalid boolean literal");
            }else{
                auto number_value=real_expression(owner,value);
                if(!value.empty())invalid("unexpected floating suffix");
                if(kind==Kind::Float32){
                    if(std::abs(number_value)>(std::numeric_limits<float>::max)())invalid("float32 overflow");
                    const auto rounded=static_cast<float>(number_value);
                    if(number_value!=0 && rounded==0)invalid("float32 underflow");
                    number_value=rounded;
                }
                reals_.emplace(scope_.declare(owner,name,ScopeSymbolKind::Constant),number_value);
                return;
            }
            (void)scope_.declare(owner,name,ScopeSymbolKind::Constant);
        }else constants_.declare(owner,name,kind,raw);
    }
    NodeId simple(Node n,ScopeSymbolId owner,const char* type_key,const char* name_key,const char* string_key) {
        const auto t=required(n,type_key);const auto name=attr(n,name_key);const auto length=attr(n,string_key);
        if(t=="nonBasic") {
            if(!name||length)invalid("unsupported nonBasic type attributes");
            return lookup(owner,*name);
        }
        if(name)invalid("unexpected nonBasic name");
        if(t=="string"||t=="wstring")return add(StringSpec{t=="string"?Kind::String8:Kind::String16,length?bound(owner,*length,true):0u});
        if(length)invalid("string bound on non-string");
        const auto kind=primitive_kind(t);
        const auto existing=primitives_.find(kind);
        if(existing!=primitives_.end())return existing->second;
        const auto id=add(PrimitiveSpec{kind});
        primitives_.emplace(kind,id);
        return id;
    }
    NodeId member_type(Node n,ScopeSymbolId owner) {
        auto id=simple(n,owner,"type","nonBasicTypeName","stringMaxLength");
        if(const auto a=attr(n,"sequenceMaxLength"))id=add(SequenceSpec{id,bound(owner,*a,true)});
        if(const auto a=attr(n,"arrayDimensions")) {
            std::vector<std::uint32_t> dims;std::string_view rest=*a;
            for(;;) {
                if(dims.size()>=32)invalid("invalid XML array dimensions");
                const auto sep=rest.find(',');
                dims.push_back(bound(owner,rest.substr(0,sep),false));
                if(sep==std::string_view::npos)break;
                rest.remove_prefix(sep+1);}
            id=add(ArraySpec{id,std::move(dims)});
        }
        if(const auto a=attr(n,"mapMaxLength")) {
            const auto key=simple(n,owner,"mapKeyType","mapKeyNonBasicTypeName","mapKeyStringMaxLength");
            id=add(MapSpec{key,id,bound(owner,*a,true)});
        } else if(attr(n,"mapKeyType")||attr(n,"mapKeyNonBasicTypeName")||attr(n,"mapKeyStringMaxLength"))invalid("map key without map bound");
        return id;
    }
    NodeId annotation_schema(ScopeSymbolId parent,const std::string& name) {
        const auto symbol=[&]() -> ScopeSymbolId {
            try {
            if(!budget_)return scope_.lookup_annotation(parent,name,AnnotationNameCase::Exact);
            ParserSemanticWork work(*budget_);
            return scope_.lookup_annotation(parent,name,AnnotationNameCase::Exact,work.remaining());
            }catch(const std::out_of_range&){invalid("unknown XML annotation");}
        }();
        const auto found=schemas_.find(symbol);
        if(found==schemas_.end())invalid("unknown XML annotation");
        return found->second;
    }
    void annotation_type(Node n,ScopeSymbolId parent) {
        attrs(n,{"name","baseType"});
        std::vector<AnnotationParameter> parameters;
        if(const auto base=attr(n,"baseType")){
            const auto& inherited=std::get<AnnotationSpec>(arena_.defined_at(annotation_schema(parent,*base))).parameters;
            if(budget_)require_ok(budget_->charge(inherited.size(),inherited.size(),inherited.size()*sizeof(AnnotationParameter)));
            parameters=inherited;
        }
        elements(n,[&](Node m){
            debit_element();
            if(tag(m)!="member")invalid("invalid XML annotation parameter");
            attrs(m,{"name","type","nonBasicTypeName"});leaf(m);
            parameters.emplace_back(idl_identifier(required(m,"name")),
                simple(m,parent,"type","nonBasicTypeName","stringMaxLength"));
        });
        const auto symbol=scope_.declare_annotation(parent,required(n,"name"));
        auto name=scope_.qualified_name(symbol);name.erase(0,2);
        const auto id=add(AnnotationSpec{std::move(name),std::move(parameters)});
        schemas_.emplace(symbol,id);publish(id);
    }
    void custom(Node n,ScopeSymbolId parent,AnnotationSite site) {
        if(tag(n)!="annotate")invalid("expected XML annotation");
        attrs(n,{"name"});
        Application app{site,annotation_schema(parent,required(n,"name")),{}};
        elements(n,[&](Node m){
            debit_element();
            if(tag(m)!="member")invalid("invalid annotation argument");
            attrs(m,{"name","value"});leaf(m);
            auto name=idl_identifier(required(m,"name"));
            auto value=attr(m,"value");
            if(!value || !app.values.emplace(name,std::move(*value)).second)
                invalid("missing or duplicate XML annotation value");
        });
        if(budget_)require_ok(budget_->charge(1,1,sizeof(Application)));
        applications_.push_back(std::move(app));
    }
    DeclarationMetadata::Ref metadata(const TypeArena::Ref& frozen) {
        if(applications_.empty())return {};
        AnnotationAttachmentBuilder attachments(frozen);
        std::map<NodeId,std::shared_ptr<const AnnotationDeclaration>> cache;
        std::size_t order=0;
        for(const auto& app:applications_){
            auto& schema=cache[app.schema];
            if(!schema){
                if(budget_){
                    ParserSemanticWork work(*budget_);
                    schema=std::make_shared<const AnnotationDeclaration>(frozen,app.schema,AnnotationLimits{},work.remaining());
                }else schema=std::make_shared<const AnnotationDeclaration>(frozen,app.schema);
            }
            AnnotationStringDescriptor descriptor(schema);
            std::size_t steps=64+schema->parameters().size()*16;
            for(const auto& arg:app.values){
                steps+=arg.first.size()+arg.second.size()*8+schema->parameters().size();
                descriptor.set_value(arg.first,arg.second);
            }
            if(budget_)require_ok(budget_->charge(steps,app.values.size(),steps));
            attachments.add_lexical(app.site,descriptor.resolve_application(steps),++order);
        }
        DeclarationMetadataParts parts{};parts.custom=attachments.freeze();
        if(!budget_)return std::make_shared<const DeclarationMetadata>(frozen,std::move(parts));
        ParserSemanticWork work(*budget_);
        return std::make_shared<const DeclarationMetadata>(frozen,std::move(parts),work.remaining(),
            DeclarationMetadata::CumulativeBudgetTag{});
    }
    std::optional<std::string> builtin_argument(Node annotation) {
        std::optional<std::string> argument;
        bool seen=false;
        elements(annotation,[&](Node parameter){
            debit_element();
            if(seen || tag(parameter)!="member")invalid("invalid builtin annotation argument list");
            seen=true;
            attrs(parameter,{"name","value"});leaf(parameter);
            if(required(parameter,"name")!="value")invalid("unknown builtin annotation argument");
            argument=attr(parameter,"value");
        });
        return argument;
    }
    void aggregate_annotation(Node annotation,AggregateAnnotations& settings,ScopeSymbolId parent,NodeId id) {
        attrs(annotation,{"name"});
        const auto kind=required(annotation,"name");
        if(kind!="nested" && kind!="autoid" && kind!="extensibility" && kind!="final" && kind!="appendable" && kind!="mutable"){
            custom(annotation,parent,{id,AnnotationSiteKind::Type,0});return;
        }
        const auto argument=builtin_argument(annotation);
        const auto value=argument?trim(*argument):std::string_view{};
        if(kind=="nested"){
            if(settings.nested.present())invalid("duplicate nested");
            if(!argument)settings.nested=AnnotationSetting<bool>::bare();
            else if(value=="TRUE" || value=="true" || value=="1")settings.nested=AnnotationSetting<bool>::explicit_value(true);
            else if(value=="FALSE" || value=="false" || value=="0")settings.nested=AnnotationSetting<bool>::explicit_value(false);
            else invalid("invalid nested");
        }else if(kind=="autoid"){
            if(settings.autoid.present())invalid("duplicate autoid");
            if(!argument)settings.autoid=AnnotationSetting<AutoId>::bare();
            else if(value=="HASH" || value=="hash")settings.autoid=AnnotationSetting<AutoId>::explicit_value(AutoId::Hash);
            else if(value=="SEQUENTIAL" || value=="sequential")settings.autoid=AnnotationSetting<AutoId>::explicit_value(AutoId::Sequential);
            else invalid("invalid autoid");
        }else{
            if(settings.extensibility)invalid("duplicate extensibility");
            if(kind=="extensibility" && argument){
                settings.extensibility=value=="FINAL"?AggregateExt::Final:value=="APPENDABLE"?AggregateExt::Appendable:
                    value=="MUTABLE"?AggregateExt::Mutable:extensibility(value);
            }else if(!argument && (kind=="final" || kind=="appendable" || kind=="mutable"))
                settings.extensibility=extensibility(kind);
            else invalid("unsupported aggregate annotation");
        }
    }
    void member_annotation(Node annotation,StructMemberDeclaration& declaration,ScopeSymbolId parent,AnnotationSite site) {
        if(tag(annotation)!="annotate")invalid("unsupported XML member child");
        attrs(annotation,{"name"});
        const auto kind=required(annotation,"name");
        if(kind!="id" && kind!="hashid" && kind!="try_construct" && kind!="key" && kind!="optional" &&
           kind!="external" && kind!="must_understand" && kind!="non_serialized"){
            custom(annotation,parent,site);return;
        }
        auto argument=builtin_argument(annotation);
        // Annex A의 <annotate> 표기와 기존 attribute는 같은 source owner에
        // 적용된다. 양쪽에 같은 annotation이 있으면 조용히 덮지 않는다.
        if(kind=="id"){
            if(declaration.id || !argument)invalid("invalid or duplicate member id");
            declaration.id=number<std::uint32_t>(*argument);
        }else if(kind=="hashid"){
            if(declaration.hashid.present())invalid("duplicate member hashid");
            declaration.hashid=argument?AnnotationSetting<std::string>::explicit_value(std::move(*argument)):
                AnnotationSetting<std::string>::bare();
        }else if(kind=="try_construct"){
            if(declaration.try_construct.present())invalid("duplicate try_construct");
            if(!argument){declaration.try_construct=AnnotationSetting<TryConstruct>::bare();return;}
            const auto value=trim(*argument);
            const auto policy=value=="DISCARD"?TryConstruct::Discard:
                value=="USE_DEFAULT"?TryConstruct::UseDefault:value=="TRIM"?TryConstruct::Trim:try_construct(value);
            declaration.try_construct=AnnotationSetting<TryConstruct>::explicit_value(policy);
        }else{
            auto* setting=kind=="key"?&declaration.key:kind=="optional"?&declaration.optional:
                kind=="must_understand"?&declaration.must_understand:kind=="external"?&declaration.external:
                kind=="non_serialized"?&declaration.non_serialized:nullptr;
            if(!setting || setting->present())invalid("unsupported or duplicate member annotation");
            if(!argument){*setting=AnnotationSetting<bool>::bare();return;}
            const auto value=trim(*argument);
            const auto yes=value=="true" || value=="TRUE" || value=="1";
            if(!yes && value!="false" && value!="FALSE" && value!="0")invalid("invalid boolean annotation");
            *setting=AnnotationSetting<bool>::explicit_value(yes);
        }
    }

    // XML 의미 이름이 IDL 키워드인 경우 공통 스코프에 전달할 때만 이스케이프한다.
    static std::string xml_token(Node n){
        auto value=required(n,"name");
        if(idl_keyword(value))value.insert(value.begin(),'_');
        return value;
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
        elements(n,[&](Node m){
            debit_element();
            if(tag(m)=="annotate" && members.empty()){aggregate_annotation(m,annotations,parent,id);return;}
            if(tag(m)=="const") {constant(m,owner);return;}
            if(tag(m)!="member")invalid("unsupported struct child");
            attrs(m,{"name","type","nonBasicTypeName","stringMaxLength","sequenceMaxLength","arrayDimensions","mapMaxLength",
                "mapKeyType","mapKeyNonBasicTypeName","mapKeyStringMaxLength","id","key","optional","mustUnderstand","nonSerialized","external","tryConstruct"});
            auto mt=xml_token(m);const auto type=member_type(m,owner);
            StructMemberDeclaration d{idl_identifier(mt),type,{},{},{},{},{},{},{},{}};
            if(const auto a=attr(m,"id"))d.id=number<std::uint32_t>(*a);
            d.key=boolean(m,"key");d.optional=boolean(m,"optional");d.must_understand=boolean(m,"mustUnderstand");
            d.non_serialized=boolean(m,"nonSerialized");d.external=boolean(m,"external");
            if(const auto a=attr(m,"tryConstruct"))d.try_construct=AnnotationSetting<TryConstruct>::explicit_value(try_construct(*a));
            elements(m,[&](Node annotation){debit_element();member_annotation(annotation,d,owner,{id,AnnotationSiteKind::StructMember,members.size()});});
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
        const auto resolved=resolve_alias(disc);
        const auto& spec=arena_.defined_at(resolved);
        if(const auto* en=std::get_if<EnumSpec>(&spec)) {
            text=trim(text);
            for(unsigned depth=0;text.size()>=2 && text.front()=='(' && text.back()==')';++depth){
                if(depth>=64 || (options_ && depth>=options_->limits.syntax_depth))
                    throw std::length_error("enum expression depth");
                text=trim(text.substr(1,text.size()-2));
            }
            std::string token(text);
            const auto offset=token.find_last_of(':')+1;
            if(idl_keyword(text.substr(offset)))token.insert(offset,"_");
            const auto& literal=scope_.at(resolve_symbol(owner,token));
            if(!literal.enumerator || scope_.at(literal.enumerator->enumeration).node!=resolved)invalid("wrong enum discriminator literal");
            return std::int64_t(en->literals.at(literal.enumerator->index).value);
        }
        const auto* p=std::get_if<PrimitiveSpec>(&spec);
        if(!p)invalid("invalid XML discriminator type");
        // 공통 TypeArena가 판별자 범위와 중복 레이블을 검사한다.
        switch(p->kind) {
        case Kind::Char8:case Kind::Char16: {
            // XML attributes contain decoded text. Keep whitespace significant.
            if(budget_)require_ok(budget_->charge(text.size()+1,0,0));
            std::size_t steps=text.size()+16;
            return std::get<std::uint64_t>(AnnotationLiteral::parse_character_content(p->kind,text,steps));
        }
        case Kind::Boolean:
            if(trim(text)=="TRUE")return std::uint64_t{1};
            if(trim(text)=="FALSE")return std::uint64_t{0};
            invalid("invalid Boolean discriminator label");
        case Kind::Int8:case Kind::Int16:case Kind::Int32:return integer<std::int64_t>(owner,text,32);
        case Kind::Int64:return integer<std::int64_t>(owner,text);
        case Kind::Byte:case Kind::UInt8:case Kind::UInt16:case Kind::UInt32:return integer<std::uint64_t>(owner,text,32);
        case Kind::UInt64:return integer<std::uint64_t>(owner,text);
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
            if(t=="annotate" && !disc){aggregate_annotation(child,annotations,parent,id);return;}
            if(t=="discriminator") {
                if(disc||!branches.empty())invalid("misplaced union discriminator");
                attrs(child,{"type","nonBasicTypeName","key"});
                elements(child,[&](Node a){debit_element();custom(a,owner,{id,AnnotationSiteKind::Discriminator,0});});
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
                            "mapKeyType","mapKeyNonBasicTypeName","mapKeyStringMaxLength","external","tryConstruct"});
                        elements(c,[&](Node a){debit_element();custom(a,owner,{id,AnnotationSiteKind::UnionBranch,branches.size()});});
                        auto token=xml_token(c);const auto type=member_type(c,owner);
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
        const auto id=arena_.reserve_node();
        std::vector<std::string> tokens;std::vector<EnumLiteralDeclaration> values;
        elements(n,[&](Node m){debit_element();
            if(tag(m)=="annotate" && values.empty()){custom(m,parent,{id,AnnotationSiteKind::Type,0});return;}
            if(tag(m)!="enumerator")invalid("unsupported enum child");
            attrs(m,{"name","value","defaultLiteral"});elements(m,[&](Node a){debit_element();custom(a,parent,{id,AnnotationSiteKind::EnumLiteral,values.size()});});auto name=xml_token(m);
            const auto v=attr(m,"value");values.push_back({idl_identifier(name),v?std::optional<std::int64_t>{integer<std::int32_t>(parent,*v,32)}:std::nullopt,boolean(m,"defaultLiteral").resolve(false,true)});tokens.push_back(std::move(name));});
        std::vector<std::string_view> names;for(const auto& t:tokens)names.push_back(t);
        scope_.declare_enumeration(parent,token,id,names,[&](const ScopeRegistry& registry,ScopeSymbolId owner){
            auto name=registry.qualified_name(owner);name.erase(0,2);arena_.define_node(id,resolve_enum(std::move(name),values,bits));});publish(id);
    }
    void bitmask(Node n,ScopeSymbolId parent) {
        attrs(n,{"name","bitBound"});const auto bitbound=attr(n,"bitBound");const auto bits=bitbound?number<std::uint32_t>(*bitbound):32u;
        const auto id=arena_.reserve_node();const auto owner=scope_.declare(parent,required(n,"name"),ScopeSymbolKind::Bitmask,id);
        std::vector<BitFlagDeclaration> flags;std::set<std::string> names;
        elements(n,[&](Node m){debit_element();
            if(tag(m)=="annotate" && flags.empty()){custom(m,parent,{id,AnnotationSiteKind::Type,0});return;}
            if(tag(m)!="flag")invalid("unsupported bitmask child");
            attrs(m,{"name","position"});
            elements(m,[&](Node a){debit_element();custom(a,parent,{id,AnnotationSiteKind::BitFlag,flags.size()});});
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
    void declarations(Node n,ScopeSymbolId owner,const fs::path& directory,std::size_t depth,
                      std::string_view uri={},std::size_t include_depth=0) {
        if(depth>64 || (options_ && depth>options_->limits.syntax_depth))
            throw std::length_error("XML nesting limit");
        elements(n,[&](Node child){with_source_diagnostic(uri,child,[&]{debit_element();const auto t=tag(child);
            if(t=="module") {
                // Only the injected path has a caller budget.
                std::optional<DepthGuard> nesting;
                if(budget_){nesting.emplace(*budget_);require_ok(nesting->status());}
                attrs(child,{"name","autoid"});ModuleDefaultSettings defaults;defaults.autoid=autoid(child);
                const auto module=scope_.declare_module(owner,required(child,"name"),defaults);
                declarations(child,module,directory,depth+1,uri,include_depth);}
            else if(t=="include"||t=="include2") {attrs(child,{"file"});leaf(child);
                if(++include_calls_>limits_.include_count)throw std::length_error("XML include count");
                // Deduplicate within a module, but detect recursive includes across all modules.
                const auto ref=required(child,"file");
                if(resolver_)include_source(uri,ref,include_depth+1,owner);
                else file(find_include(ref,directory),depth+1,owner);}
            else if(t=="directive" && profile_==XmlProfile::Rti){
                attrs(child,{"kind"});
                if(required(child,"kind")!="copyC")invalid("unknown RTI directive");
                // 지시문 본문을 실행하거나 생성 코드에 복사하지 않는다.
                for(auto* p=child->children;p;p=p->next)
                    if(p->type!=XML_TEXT_NODE && p->type!=XML_CDATA_SECTION_NODE)
                        invalid("invalid RTI directive");
            }
            else if(t=="const")constant(child,owner);
            else if(t=="struct")structure(child,owner);
            else if(t=="union")union_type(child,owner);
            else if(t=="forward_dcl") {attrs(child,{"name","kind"});leaf(child);const auto kind=required(child,"kind");
                if(kind!="struct"&&kind!="union")invalid("unsupported forward declaration kind");
                (void)aggregate(owner,required(child,"name"),kind=="struct"?ScopeSymbolKind::Structure:ScopeSymbolKind::Union,true);}
            else if(t=="typedef")alias(child,owner);
            else if(t=="annotation")annotation_type(child,owner);
            else if(t=="enum")enumeration(child,owner);
            else if(t=="bitmask")bitmask(child,owner);
            else if(t=="bitset"){
                // XTypes 1.3 Annex A moduleElements has no bitset declaration.
                // Keep the exception API and report the exact source site to TypeParser.
                if(options_)throw XmlParseFailure{Status::Unsupported};
                invalid("bitset declaration unavailable in XTypes 1.3 XML");
            }
            else invalid("unsupported XML declaration");});});
    }
    void include_source(std::string_view uri,std::string_view ref,std::size_t depth,ScopeSymbolId owner) {
        if(depth>64 || depth>options_->limits.include_depth || ref.size()>limits_.path_bytes || !bytes_)
            throw std::length_error("XML include limit");
        if(ref.empty() || !valid_utf8_no_nul(ref))invalid("invalid XML include reference");
        DepthGuard nesting(*budget_);require_ok(nesting.status());
        require_ok(budget_->charge(ref.size(),0,0));
        ParserSourceText source;
        require_ok(resolve_parser_source(*resolver_,{SourceRequestKind::XmlInclude,uri,ref,
            options_->include_roots,parser_source_allowance(limits_.source_bytes,bytes_)},
            limits_.path_bytes,bytes_,*budget_,source));
        resolved_document(source,depth,owner);
    }

    void parse(std::string_view text,const fs::path& directory,std::size_t depth,std::string_view uri={},ScopeSymbolId owner=0) {
        if(depth>64)throw std::length_error("XML include depth");
        if(text.empty()||!valid_utf8_no_nul(text)||text.find("<!DOCTYPE")!=std::string_view::npos)invalid("invalid UTF-8 or prohibited XML DTD");
        if(text.size()>static_cast<std::size_t>((std::numeric_limits<int>::max)()))throw std::length_error("XML document size");
        // No NOENT, DTDLOAD, DTDATTR, HUGE, RECOVER or XInclude processing.
        Doc doc(xmlReadMemory(text.data(),static_cast<int>(text.size()),nullptr,"UTF-8",XML_PARSE_NONET|XML_PARSE_NOERROR|XML_PARSE_NOWARNING),xmlFreeDoc);
        if(!doc||doc->intSubset||doc->extSubset)invalid("malformed XML or prohibited DTD");
        Node root=xmlDocGetRootElement(doc.get());
        if(root && profile_==XmlProfile::Rti && tag(root)=="dds" && ns(root).empty()){
            attrs(root,{"version"});
            Node types=nullptr;
            elements(root,[&](Node child){
                if(types || tag(child)!="types")invalid("expected a single RTI types section");
                types=child;
            });
            root=types;
        }
        if(!root||tag(root)!="types"||(ns(root)!=dds_ns&&!ns(root).empty()))invalid("expected DDS types root");
        attrs(root,{});declarations(root,owner,directory,uri.empty()?depth:0,uri,depth);
    }
public:
    Session(const ExternalTypeLimits& limits,AggregateExt fallback,const std::vector<std::string>& includes)
        :limits_(limits),fallback_(fallback),bytes_(limits.source_bytes) {
        if(includes.size()>limits_.include_count)throw std::length_error("XML include path count");
        for(const auto& p:includes){auto d=fs::canonical(file_uri(p,limits_));if(!fs::is_directory(d))invalid("include path is not directory");include_dirs_.push_back(std::move(d));}
    }
    Session(const TypeParseOptions& options,TypeSourceResolver& resolver,OperationBudget& budget,
            detail::ParseFailure* failure=nullptr)
        :limits_{options.limits.source_bytes,options.limits.path_bytes,options.limits.include_count,options.limits.type_count},
         fallback_(options.default_ext),bytes_(options.limits.max_session_bytes),elements_(options.limits.syntax_items),
         arena_({{options.limits.syntax_items,options.limits.syntax_items},budget.remaining().steps,
                 options.limits.syntax_items,options.limits.max_session_bytes}),
         scope_({options.limits.syntax_items,options.limits.max_session_bytes,options.limits.path_bytes,budget.remaining().steps}),
         constants_(scope_,budget.remaining().steps,budget,options.limits.syntax_depth),
         options_(&options),resolver_(&resolver),budget_(&budget),failure_(failure) {}

    void profile(XmlProfile value) noexcept {profile_=value;}
    void resolved_document(const ParserSourceText& source,std::size_t depth=0,ScopeSymbolId owner=0) {
        with_source_diagnostic(source.uri,nullptr,[&]{
        require_ok(parser_source_extent(source,limits_.path_bytes,limits_.source_bytes,bytes_));
        require_ok(budget_->charge(source.uri.size()+source.text.size(),1,0));
        if(source.uri.empty() || !valid_utf8_no_nul(source.uri))invalid("invalid canonical XML URI");
        bytes_-=source.uri.size()+source.text.size();
        require_ok(budget_->charge(binary_lookup_steps(active_sources_.size()),0,0));
        if(active_sources_.count(source.uri))invalid("cyclic resolved XML include");
        require_ok(budget_->charge(binary_lookup_steps(loaded_sources_.size()),0,0));
        if(loaded_sources_.count({owner,source.uri}))return;
        require_ok(budget_->charge(binary_lookup_steps(active_sources_.size()),1,sizeof(std::string)));
        require_ok(budget_->charge(0,0,source.uri.size()));
        const auto active=active_sources_.insert(source.uri).first;
        parse(source.text,{},depth,source.uri,owner);
        require_ok(budget_->charge(binary_lookup_steps(loaded_sources_.size()),0,0));
        require_ok(budget_->charge(0,1,sizeof(ScopeSymbolId)+sizeof(std::string)));
        loaded_sources_.emplace(owner,std::move(active_sources_.extract(active).value()));
        });
    }
    void file(const fs::path& path,std::size_t depth=0,ScopeSymbolId owner=0) {
        if(depth>64)throw std::length_error("XML include depth");
        const auto p=fs::canonical(path);if(!fs::is_regular_file(p))invalid("XML source is not regular file");
        if(active_.count(p))invalid("cyclic XML include");
        if(loaded_.count({owner,p}))return;
        if(!depth)include_dirs_.insert(include_dirs_.begin(),p.parent_path());
        active_.insert(p);
        std::ifstream stream(p,std::ios::binary);if(!stream)invalid("cannot open XML source");
        std::string text;std::array<char,8192> chunk{};
        while(stream) {stream.read(chunk.data(),static_cast<std::streamsize>(chunk.size()));const auto count=static_cast<std::size_t>(stream.gcount());
            if(count>bytes_)throw std::length_error("XML cumulative source byte limit");
            bytes_-=count;text.append(chunk.data(),count);}
        if(!stream.eof()||stream.bad())invalid("XML source read failure");
        parse(text,p.parent_path(),depth,{},owner);active_.erase(p);loaded_.emplace(owner,p);
    }
    void document(std::string_view text) {if(text.size()>bytes_)throw std::length_error("XML source byte limit");bytes_-=text.size();parse(text,{},0);}
    std::vector<TypeRef> finish() {
        if(budget_)require_ok(budget_->charge(scope_.size(),0,0));
        scope_.validate_complete();if(declarations_.empty())return {};
        const auto frozen=[&] {
            if(!budget_)return arena_.freeze();
            ParserSemanticWork work(*budget_);
            try {return arena_.freeze_with_budget(work.remaining());}
            catch(const ValidationStepsExceeded&) {throw XmlParseFailure{Status::BudgetExceeded};}
        }();
        if(budget_){
            require_ok(budget_->charge(scope_.size(),0,0));
            require_ok(charge_parser_root_storage(declarations_.size(),*budget_));
        }
        scope_.validate_complete(frozen->graph());
        const auto shared=metadata(frozen);
        std::vector<TypeRef> result;result.reserve(declarations_.size());for(auto id:declarations_)result.emplace_back(frozen,id,shared);return result;
    }
};
} // namespace
XmlTypeSource::XmlTypeSource(detail::AggregateExt default_ext):default_ext_(default_ext) {
    if(default_ext!=detail::AggregateExt::Final&&default_ext!=detail::AggregateExt::Appendable&&default_ext!=detail::AggregateExt::Mutable)invalid("invalid XML default extensibility");
    // For older libxml2, construct the first backend on the main thread
    // before starting worker threads. Never call process-global cleanup here.
    initialize_xml();
}
XmlTypeSource::XmlTypeSource(XmlProfile profile,detail::AggregateExt ext):XmlTypeSource(ext){profile_=profile;}
XmlParserBackend::XmlParserBackend(){initialize_xml();}
XmlParserBackend::XmlParserBackend(XmlProfile profile):XmlParserBackend(){profile_=profile;}
detail::Status XmlParserBackend::parse(const detail::ParserSourceText& source,const detail::TypeParseOptions& options,
        detail::TypeSourceResolver& resolver,detail::OperationBudget& budget,
        detail::ParsedTypeDocument& out) const noexcept {
    return parse_with_failure(source,options,resolver,budget,out,nullptr);
}
detail::Status XmlParserBackend::parse_with_failure(const detail::ParserSourceText& source,const detail::TypeParseOptions& options,
        detail::TypeSourceResolver& resolver,detail::OperationBudget& budget,
        detail::ParsedTypeDocument& out,detail::ParseFailure* failure) const noexcept {
    detail::ParseFailure witness{};
    const auto fail=[&](detail::Status st) noexcept {
        if(failure){detail::record_parse_failure(witness,st);*failure=witness;}
        return st;
    };
    if(options.syntax!=detail::TypeSyntax::Xml || options.memory!=detail::ParserMemoryPolicy::SourceBoundedDom)
        return fail(detail::Status::Unsupported);
    try{
        Session session(options,resolver,budget,failure?&witness:nullptr);
        session.profile(profile_);
        session.resolved_document(source);
        detail::ParsedTypeDocument next;next.roots=session.finish();out.swap(next);return detail::Status::Ok;
    }catch(const XmlParseFailure& e){return fail(e.status);}
     catch(const std::bad_alloc&){return fail(detail::Status::NoMemory);}
     catch(const detail::ValidationStepsExceeded&){return fail(detail::Status::BudgetExceeded);}
     catch(const std::length_error&){return fail(detail::Status::LimitExceeded);}
     catch(const std::logic_error&){return fail(detail::Status::Malformed);}
     catch(...){return fail(detail::Status::Error);}
}
std::vector<detail::TypeRef> XmlTypeSource::load_uri(std::string_view uri,const std::vector<std::string>& includes,const detail::ExternalTypeLimits& limits) const {
    Session session(limits,default_ext_,includes);session.profile(profile_);session.file(file_uri(uri,limits));return session.finish();
}
std::vector<detail::TypeRef> XmlTypeSource::load_document(std::string_view document,const std::vector<std::string>& includes,const detail::ExternalTypeLimits& limits) const {
    Session session(limits,default_ext_,includes);session.profile(profile_);session.document(document);return session.finish();
}
} // namespace dds::xtypes::frontend
