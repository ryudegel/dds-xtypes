// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NativeData.hpp>
#include <dds/xtypes/detail/NameValidation.hpp>
#include <dds/xtypes/detail/Binary128Literal.hpp>
#include <charconv>
#include <cmath>
#include <limits>
#include <map>
#include <type_traits>

namespace dds::xtypes::detail {
namespace {
Status scalar_text_kind(const NativeData& sample,OperationBudget& budget,Kind& kind) noexcept {
    if(!sample)return Status::Precondition;
    const auto layout=sample.layout();
    if(!layout)return Status::Precondition;
    auto root=layout.root();
    const auto st=layout.resolve_alias(root,budget);if(st!=Status::Ok)return st;
    kind=(*layout.nodes())[root].kind;
    return Status::Ok;
}
Status admit_text_scalar(Kind kind) noexcept {
    switch(kind){
    case Kind::Boolean:case Kind::Byte:
    case Kind::Int8:case Kind::Int16:case Kind::Int32:case Kind::Int64:
    case Kind::UInt8:case Kind::UInt16:case Kind::UInt32:case Kind::UInt64:
    case Kind::Float32:case Kind::Float64:case Kind::Float128:
    case Kind::String8:case Kind::String16:return Status::Ok;
    default:return Status::Unsupported;
    }
}
bool xml_character(std::uint32_t cp) noexcept {
    return cp==9 || cp==10 || cp==13 || (cp>=32 && cp<=0xd7ff) ||
           (cp>=0xe000 && cp<=0xfffd) || (cp>=0x10000 && cp<=0x10ffff);
}

bool json_escape(std::string_view input,std::size_t& pos,std::uint32_t& cp) noexcept {
    if(pos>=input.size())return false;
    const auto digit4=[&](std::uint32_t& n){
        if(input.size()-pos<4)return false;
        const auto* begin=input.data()+pos;
        const auto result=std::from_chars(begin,begin+4,n,16);
        pos+=4;
        return result.ec==std::errc{} && result.ptr==begin+4;
    };
    const auto c=input[pos++];
    switch(c){
    case '"':case '\\':case '/':cp=static_cast<unsigned char>(c);return true;
    case 'b':cp=8;return true;
    case 'f':cp=12;return true;
    case 'n':cp=10;return true;
    case 'r':cp=13;return true;
    case 't':cp=9;return true;
    case 'u':break;
    default:return false;
    }
    if(!digit4(cp) || !cp)return false;
    if(cp<0xd800 || cp>0xdfff)return true;
    if(cp>0xdbff || input.substr(pos,2)!="\\u")return false;
    pos+=2;
    std::uint32_t low=0;
    if(!digit4(low) || low<0xdc00 || low>0xdfff)return false;
    cp=0x10000+((cp-0xd800)<<10)+(low-0xdc00);
    return true;
}

bool xml_reference(std::string_view input,std::size_t& pos,std::uint32_t& cp) noexcept {
    const auto end=input.find(';',pos);
    if(end==std::string_view::npos)return false;
    auto name=input.substr(pos,end-pos);
    pos=end+1;
    if(name=="amp")cp='&';
    else if(name=="lt")cp='<';
    else if(name=="gt")cp='>';
    else if(name=="apos")cp='\'';
    else if(name=="quot")cp='"';
    else{
        if(name.empty() || name.front()!='#')return false;
        name.remove_prefix(1);
        const bool hex=!name.empty() && name.front()=='x';
        if(hex)name.remove_prefix(1);
        if(name.empty())return false;
        const auto* last=name.data()+name.size();
        const auto result=std::from_chars(name.data(),last,cp,hex?16:10);
        if(result.ec!=std::errc{} || result.ptr!=last)return false;
    }
    return xml_character(cp);
}

Status read_string_token(DataSyntax syntax,std::string_view input,Kind kind,
                         ValueInput& value,OperationBudget& budget) noexcept {
    const bool json=syntax==DataSyntax::Json;
    if(json){
        if(input.size()<2 || input.front()!='"' || input.back()!='"')return Status::Malformed;
        input.remove_prefix(1);
        input.remove_suffix(1);
    }
    const bool wide=kind==Kind::String16;
    const auto width=wide?sizeof(char16_t):sizeof(char);
    if(input.size()>(std::numeric_limits<std::size_t>::max)()/width)return Status::LimitExceeded;
    const auto st=budget.charge(input.size(),1,input.size()*width);if(st!=Status::Ok)return st;
    try{
        std::string narrow;
        std::u16string units;
        if(wide)units.reserve(input.size());else narrow.reserve(input.size());
        bool literal=false;
        for(std::size_t i=0;i<input.size();){
            if(!json){
                if(!literal && input.substr(i,9)=="<![CDATA["){
                    literal=true;
                    i+=9;
                    continue;
                }
                if(input.substr(i,3)=="]]>"){
                    if(!literal)return Status::Malformed;
                    literal=false;
                    i+=3;
                    continue;
                }
            }
            std::uint32_t cp=0;
            if(!next_utf8_no_nul(input,i,cp))return Status::Malformed;
            if(json){
                if(cp=='"' || cp<32)return Status::Malformed;
                if(cp=='\\' && !json_escape(input,i,cp))return Status::Malformed;
            }else{
                if((!literal && cp=='<') || !xml_character(cp))return Status::Malformed;
                if(cp=='\r'){
                    if(i<input.size() && input[i]=='\n')++i;
                    cp='\n';
                }else if(!literal && cp=='&' && !xml_reference(input,i,cp))return Status::Malformed;
            }
            if(!wide)append_utf8_scalar(narrow,cp);
            else if(cp<=0xffff)units.push_back(static_cast<char16_t>(cp));
            else{
                cp-=0x10000;
                units.push_back(static_cast<char16_t>(0xd800+(cp>>10)));
                units.push_back(static_cast<char16_t>(0xdc00+(cp&1023)));
            }
        }
        if(literal)return Status::Malformed;
        value.kind=kind;
        if(wide)value.scalar=std::move(units);
        else value.scalar=std::move(narrow);
        return Status::Ok;
    }catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(const std::length_error&){return Status::LimitExceeded;}
     catch(...){return Status::Error;}
}

Status write_string_token(DataSyntax syntax,const ValueInput& value,OperationBudget& budget,std::string& out) {
    const auto* narrow=std::get_if<std::string>(&value.scalar);
    const auto* wide=std::get_if<std::u16string>(&value.scalar);
    if((value.kind==Kind::String8 && !narrow) || (value.kind==Kind::String16 && !wide))return Status::Error;
    const bool json=syntax==DataSyntax::Json;
    const auto size=narrow?narrow->size():wide->size();
    auto st=budget.charge(size,1,0);if(st!=Status::Ok)return st;
    if(wide && !valid_utf16_no_nul(*wide))return Status::Malformed;
    std::string next;
    if(json){
        st=budget.charge(1,0,2);if(st!=Status::Ok)return st;
        next.push_back('"');
    }
    for(std::size_t i=0;i<size;){
        std::uint32_t cp=0;
        if(narrow){
            if(!next_utf8_no_nul(*narrow,i,cp))return Status::Malformed;
        }else{
            cp=(*wide)[i++];
            if(cp>=0xd800 && cp<=0xdbff)cp=0x10000+((cp-0xd800)<<10)+((*wide)[i++]-0xdc00);
        }
        std::string_view escaped;
        char control[]="\\u0000";
        if(json){
            if(cp=='"')escaped="\\\"";
            else if(cp=='\\')escaped="\\\\";
            else if(cp<32){
                constexpr char hex[]="0123456789abcdef";
                control[4]=hex[cp>>4];control[5]=hex[cp&15];escaped={control,6};
            }
        }else{
            if(!xml_character(cp))return Status::Unsupported;
            if(cp=='&')escaped="&amp;";
            else if(cp=='<')escaped="&lt;";
            else if(cp=='>')escaped="&gt;";
            else if(cp=='\r')escaped="&#13;";
        }
        const auto bytes=escaped.empty()?(cp<128?1u:cp<2048?2u:cp<65536?3u:4u):escaped.size();
        st=budget.charge(1,0,bytes);if(st!=Status::Ok)return st;
        if(escaped.empty())append_utf8_scalar(next,cp);else next.append(escaped);
    }
    if(json)next.push_back('"');
    out.swap(next);
    return Status::Ok;
}

bool json_number(std::string_view input) noexcept {
    std::size_t pos=0;
    const auto take=[&](char ch){
        if(pos==input.size() || input[pos]!=ch)return false;
        ++pos;return true;
    };
    const auto digits=[&](){
        const auto start=pos;
        while(pos<input.size() && input[pos]>='0' && input[pos]<='9')++pos;
        return pos!=start;
    };
    take('-');
    if(!take('0') && !digits())return false;
    if(take('.') && !digits())return false;
    if(take('e') || take('E')){
        if(!take('+'))take('-');
        if(!digits())return false;
    }
    return pos==input.size();
}

// Shared exact decimal conversion. Settle consumed arithmetic steps even on failure.
template<class Convert>
Status binary128_text(OperationBudget& budget,Convert convert) noexcept {
    const auto initial=budget.remaining().steps;
    auto steps=initial;
    Status result=Status::Ok;
    try{convert(steps);}
    catch(const std::length_error&){result=Status::BudgetExceeded;}
    catch(const std::invalid_argument&){result=Status::Malformed;}
    catch(const std::bad_alloc&){result=Status::NoMemory;}
    catch(...){result=Status::Error;}
    const auto charged=budget.charge(initial-steps,0,0);
    return charged==Status::Ok?result:charged;
}

Status parse_text_value(DataSyntax syntax,std::string_view input,ValueInput& value,OperationBudget& budget) noexcept {
    if(admit_text_scalar(value.kind)!=Status::Ok)return Status::Unsupported;
    if(syntax==DataSyntax::Xml && (value.kind==Kind::String8 || value.kind==Kind::String16))
        return read_string_token(syntax,input,value.kind,value,budget);
    // XML character references and CDATA precede lexical conversion, including for numbers.
    ValueInput decoded{};
    if(syntax==DataSyntax::Xml && input.find_first_of("<&")!=std::string_view::npos){
        const auto st=read_string_token(syntax,input,Kind::String8,decoded,budget);
        if(st!=Status::Ok)return st;
        const auto* text=std::get_if<std::string>(&decoded.scalar);
        if(!text)return Status::Error;
        input=*text;
    }
    const auto first=input.find_first_not_of(" \t\r\n");
    if(first==std::string_view::npos)return Status::Malformed;
    input=input.substr(first,input.find_last_not_of(" \t\r\n")-first+1);
    if(value.kind==Kind::String8 || value.kind==Kind::String16)
        return read_string_token(syntax,input,value.kind,value,budget);
    if(value.kind==Kind::Boolean){
        if(input=="true" || (syntax==DataSyntax::Xml && input=="1"))value.scalar=true;
        else if(input=="false" || (syntax==DataSyntax::Xml && input=="0"))value.scalar=false;
        else return Status::Malformed;
    }else{
        if(syntax==DataSyntax::Json && !json_number(input))return Status::Malformed;
        if(syntax==DataSyntax::Xml && input.front()=='+'){
            input.remove_prefix(1);
            if(input.empty() || input.front()=='-')return Status::Malformed;
        }
        if(value.kind==Kind::Float128){
            if(input.size()>256)return Status::LimitExceeded;
            // The annotation parser requires a decimal point or exponent, including for zero.
            std::array<char,256> normalized{};
            if(input.find_first_of(".eE")==std::string_view::npos){
                if(input.size()>normalized.size()-2)return Status::LimitExceeded;
                input.copy(normalized.data(),input.size());
                normalized[input.size()]='.';
                normalized[input.size()+1]='0';
                input={normalized.data(),input.size()+2};
            }
            return binary128_text(budget,[&](std::size_t& steps){
                value.scalar=Binary128{Binary128Literal::parse(input,steps)};
            });
        }
        const auto parse=[&](auto number){
            const auto end=input.data()+input.size();
            const auto result=std::from_chars(input.data(),end,number);
            if(result.ec!=std::errc{} || result.ptr!=end)return false;
            if constexpr(std::is_floating_point_v<decltype(number)>)
                if(!std::isfinite(number))return false;
            value.scalar=number;
            return true;
        };
        bool ok=false;
        switch(value.kind){
        case Kind::Float32:ok=parse(float{});break;
        case Kind::Float64:ok=parse(double{});break;
        case Kind::Int8:case Kind::Int16:case Kind::Int32:case Kind::Int64:ok=parse(std::int64_t{});break;
        default:ok=parse(std::uint64_t{});break;
        }
        if(!ok)return Status::Malformed;
    }
    return Status::Ok;
}

Status render_text_value(DataSyntax syntax,const ValueInput& value,OperationBudget& budget,std::string& out) noexcept {
    const auto kind=value.kind;
    Status st=admit_text_scalar(kind);if(st!=Status::Ok)return st;
    try{
        if(kind==Kind::String8 || kind==Kind::String16)return write_string_token(syntax,value,budget,out);
        if(kind==Kind::Float128){
            const auto* exact=std::get_if<Binary128>(&value.scalar);
            if(!exact)return Status::Error;
            if((exact->bits[0]&0x7f)==0x7f && exact->bits[1]==0xff)return Status::Unsupported;
            std::string next;
            st=binary128_text(budget,[&](std::size_t& steps){
                next=Binary128Literal::format(exact->bits,steps);
            });
            if(st!=Status::Ok)return st;
            st=budget.charge(next.size(),1,next.size());
            if(st==Status::Ok)out.swap(next);
            return st;
        }
        char buffer[64];
        std::string_view token;
        std::visit([&](const auto& number){
            using V=std::decay_t<decltype(number)>;
            if constexpr(std::is_same_v<V,bool>)token=number?"true":"false";
            else if constexpr(std::is_arithmetic_v<V>){
                if constexpr(std::is_floating_point_v<V>)if(!std::isfinite(number))return;
                const auto result=std::to_chars(buffer,buffer+sizeof(buffer),number);
                if(result.ec==std::errc{})token={buffer,static_cast<std::size_t>(result.ptr-buffer)};
            }
        },value.scalar);
        if(token.empty())return Status::Unsupported;
        st=budget.charge(token.size(),1,token.size());if(st!=Status::Ok)return st;
        std::string next(token);
        out.swap(next);
        return Status::Ok;
    }catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(const std::length_error&){return Status::LimitExceeded;}
     catch(...){return Status::Error;}
}

bool text_container(Kind kind) noexcept {
    return kind==Kind::Structure || kind==Kind::Array || kind==Kind::Sequence || kind==Kind::Map || kind==Kind::Union;
}
struct TextField {
    std::uint32_t child;
    LayoutAddress address;
    Kind kind;
    std::string_view name;
    bool optional;
    bool seen=false;
};
Status text_fields(const ValueLayout& layout,std::uint32_t root,OperationBudget& budget,std::vector<TextField>& out) {
    auto st=layout.resolve_alias(root,budget);if(st!=Status::Ok)return st;
    const auto& slots=(*layout.nodes())[root].slots;
    if(slots.size()>out.max_size())return Status::LimitExceeded;
    st=budget.charge(slots.size(),slots.size(),slots.size()*sizeof(TextField));if(st!=Status::Ok)return st;
    out.reserve(slots.size());
    for(const auto& slot:slots){
        const LayoutAddress address{layout.identity(),root,slot.slot};
        LayoutMemberDeclaration site;
        st=layout.structure_member_declaration(address,budget,site);if(st!=Status::Ok)return st;
        const auto* owner=std::get_if<StructSpec>(&site.owner.spec());
        if(!owner || site.index>=owner->members.size())return Status::Error;
        const auto& member=owner->members[site.index];
        if(member.non_serialized || member.external)return Status::Unsupported;
        auto child=slot.child;
        st=layout.resolve_alias(child,budget);if(st!=Status::Ok)return st;
        const auto kind=(*layout.nodes())[child].kind;
        if(!text_container(kind) && admit_text_scalar(kind)!=Status::Ok)return Status::Unsupported;
        out.push_back({child,address,kind,member.name,slot.optional,false});
    }
    return Status::Ok;
}
void skip_text_space(std::string_view& input) noexcept {
    const auto n=input.find_first_not_of(" \t\r\n");
    input.remove_prefix(n==std::string_view::npos?input.size():n);
}
bool json_take(std::string_view& input,char delimiter) noexcept {
    skip_text_space(input);
    if(input.empty() || input.front()!=delimiter)return false;
    input.remove_prefix(1);
    return true;
}
bool json_token(std::string_view& input,std::string_view& token) noexcept {
    skip_text_space(input);
    if(input.empty())return false;
    if(input.front()=='"'){
        for(std::size_t i=1;i<input.size();++i){
            if(input[i]=='\\'){++i;continue;}
            if(input[i]=='"'){
                token=input.substr(0,i+1);
                input.remove_prefix(i+1);
                return true;
            }
        }
        return false;
    }
    const auto n=input.find_first_of(",}] \t\r\n");
    if(!n || n==std::string_view::npos)return false;
    token=input.substr(0,n);
    input.remove_prefix(n);
    return true;
}

Status text_element(const ValueLayout& layout,const LayoutNode& node,OperationBudget& budget,
        std::uint32_t& element,Kind& kind) {
    if(!node.element)return Status::Unsupported;
    element=*node.element;
    auto st=layout.resolve_alias(element,budget);if(st!=Status::Ok)return st;
    kind=(*layout.nodes())[element].kind;
    return text_container(kind)?Status::Ok:admit_text_scalar(kind);
}

// Size a variable collection before materializing it. Only the typed pass accepts
// a value. This scan treats quoted delimiters and nested aggregates as opaque.
Status sequence_size(std::string_view scan,std::uint64_t bound,unsigned level,
        OperationBudget& budget,std::size_t& count) {
    if(!json_take(scan,'['))return Status::Malformed;
    count=0;
    if(json_take(scan,']'))return Status::Ok;
    do{
        skip_text_space(scan);
        if(scan.empty())return Status::Malformed;
        if(bound && count>=bound)return Status::LimitExceeded;
        ++count;
        std::string_view token;
        if(scan.front()=='[' || scan.front()=='{'){
            char close[64];
            unsigned depth=0;
            do{
                if(scan.empty())return Status::Malformed;
                const char ch=scan.front();
                if(ch=='"'){
                    if(!json_token(scan,token))return Status::Malformed;
                    auto st=budget.charge(token.size(),0,0);if(st!=Status::Ok)return st;
                    continue;
                }
                auto st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
                scan.remove_prefix(1);
                if(ch=='[' || ch=='{'){
                    if(level+1+depth>=64)return Status::LimitExceeded;
                    close[depth++]=ch=='['?']':'}';
                }else if(ch==']' || ch=='}'){
                    if(!depth || close[--depth]!=ch)return Status::Malformed;
                }
            }while(depth);
        }else{
            if(!json_token(scan,token))return Status::Malformed;
            auto st=budget.charge(token.size()+1,0,0);if(st!=Status::Ok)return st;
        }
    }while(json_take(scan,','));
    return json_take(scan,']')?Status::Ok:Status::Malformed;
}

// Both directions visit the same row-major indexes and exact dimension boundaries.
template<class Punctuation,class Item>
Status text_dimension(const LayoutNode& shape,std::size_t count,std::size_t axis,
        std::size_t& index,OperationBudget& budget,Punctuation& punctuation,Item& item) {
    const bool fixed=shape.kind==Kind::Array;
    const auto width=fixed?shape.dimensions[axis]:count;
    auto st=punctuation('[');if(st!=Status::Ok)return st;
    for(std::size_t i=0;i<width;++i){
        if(i){st=punctuation(',');if(st!=Status::Ok)return st;}
        if(fixed && axis+1<shape.dimensions.size()){
            DepthGuard guard(budget);if(guard.status()!=Status::Ok)return guard.status();
            st=text_dimension(shape,count,axis+1,index,budget,punctuation,item);
        }else{
            if(index>=count)return Status::Error;
            st=item(index++);
        }
        if(st!=Status::Ok)return st;
    }
    return punctuation(']');
}

Status text_extent(const LayoutNode& shape,unsigned level,std::size_t& count,unsigned& rank) {
    rank=1;
    if(shape.kind==Kind::Sequence)return Status::Ok;
    if(shape.kind!=Kind::Array || shape.dimensions.empty())return Status::Unsupported;
    if(shape.dimensions.size()>64-level)return Status::LimitExceeded;
    rank=static_cast<unsigned>(shape.dimensions.size());
    std::uint64_t extent=0;
    try{extent=checked_array_extent(shape.dimensions);}
    catch(const std::overflow_error&){return Status::LimitExceeded;}
    if(extent>(std::numeric_limits<std::size_t>::max)())return Status::LimitExceeded;
    count=static_cast<std::size_t>(extent);
    return Status::Ok;
}

Status read_json_node(std::string_view&,const ValueLayout&,std::uint32_t,StagedWrite&,
        std::uint64_t,OperationBudget&,unsigned);

Status union_text_slot(const ValueLayout& layout,std::uint32_t node,MemberId active,
        OperationBudget& budget,TextField& field) {
    const auto& slots=(*layout.nodes())[node].slots;
    for(const auto& slot:slots){
        auto st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
        if(slot.member!=active)continue;
        auto child=slot.child;
        st=layout.resolve_alias(child,budget);if(st!=Status::Ok)return st;
        const auto kind=(*layout.nodes())[child].kind;
        if(!text_container(kind) && admit_text_scalar(kind)!=Status::Ok)return Status::Unsupported;
        field={child,{layout.identity(),node,slot.slot},kind,{},false,false};
        return Status::Ok;
    }
    return Status::Error;
}

// Project JSON convention: [discriminator,value] or [discriminator] for no active branch.
Status read_json_union(std::string_view& input,const ValueLayout& layout,std::uint32_t node,
        StagedWrite& stage,std::uint64_t root,OperationBudget& budget,unsigned level) {
    const auto& shape=(*layout.nodes())[node];
    if(!shape.discriminator)return Status::Error;
    auto disc=*shape.discriminator;
    auto st=layout.resolve_alias(disc,budget);if(st!=Status::Ok)return st;
    std::string_view token;
    if(!json_take(input,'[') || !json_token(input,token))return Status::Malformed;
    ValueInput discriminator{};
    discriminator.kind=(*layout.nodes())[disc].kind;
    st=parse_text_value(DataSyntax::Json,token,discriminator,budget);if(st!=Status::Ok)return st;
    std::optional<MemberId> active;
    st=stage.projected_union_member(root,discriminator,active,budget);if(st!=Status::Ok)return st;
    st=stage.select_union(root,discriminator,budget);if(st!=Status::Ok)return st;
    if(active){
        if(!json_take(input,','))return Status::Malformed;
        TextField field{};
        st=union_text_slot(layout,node,*active,budget,field);if(st!=Status::Ok)return st;
        if(text_container(field.kind)){
            std::uint64_t child=0;
            st=stage.prepare_child(root,field.address,child,budget);if(st!=Status::Ok)return st;
            st=read_json_node(input,layout,field.child,stage,child,budget,level+1);
        }else{
            if(!json_token(input,token))return Status::Malformed;
            ValueInput value{};
            value.kind=field.kind;
            st=parse_text_value(DataSyntax::Json,token,value,budget);
            if(st==Status::Ok)st=stage.write_union_scalar(root,field.address,value,budget);
        }
        if(st!=Status::Ok)return st;
    }
    return json_take(input,']')?Status::Ok:Status::Malformed;
}

Status map_types(const ValueLayout& layout,const LayoutNode& shape,OperationBudget& budget,
        Kind& key_kind,std::uint32_t& element,Kind& kind) {
    if(!shape.key)return Status::Error;
    auto key=*shape.key;
    auto st=layout.resolve_alias(key,budget);if(st!=Status::Ok)return st;
    key_kind=(*layout.nodes())[key].kind;
    if(admit_text_scalar(key_kind)!=Status::Ok)return Status::Unsupported;
    return text_element(layout,shape,budget,element,kind);
}

Status read_json_map(std::string_view& input,const ValueLayout& layout,const LayoutNode& shape,
        StagedWrite& stage,std::uint64_t root,OperationBudget& budget,unsigned level) {
    Kind key_kind{},kind{};
    std::uint32_t element=0;
    auto st=map_types(layout,shape,budget,key_kind,element,kind);if(st!=Status::Ok)return st;
    if(!json_take(input,'['))return Status::Malformed;
    st=stage.reset_map_for_conversion(root,budget);if(st!=Status::Ok)return st;
    if(json_take(input,']'))return Status::Ok;
    std::size_t count=0;
    do{
        if(level+1>=64)return Status::LimitExceeded;
        DepthGuard pair(budget);if(pair.status()!=Status::Ok)return pair.status();
        std::string_view token;
        if(!json_take(input,'[') || !json_token(input,token) || !json_take(input,','))return Status::Malformed;
        if(shape.bound && ++count>shape.bound)return Status::LimitExceeded;
        ValueInput raw{};
        raw.kind=key_kind;
        st=parse_text_value(DataSyntax::Json,token,raw,budget);if(st!=Status::Ok)return st;
        MapKey key{key_kind,std::move(raw.scalar)};
        if(text_container(kind)){
            std::uint64_t child=0;
            st=stage.insert_unique_map_entry(root,key,nullptr,&child,budget);
            if(st==Status::Ok)st=read_json_node(input,layout,element,stage,child,budget,level+2);
        }else{
            if(!json_token(input,token))return Status::Malformed;
            ValueInput value{};
            value.kind=kind;
            st=parse_text_value(DataSyntax::Json,token,value,budget);if(st!=Status::Ok)return st;
            st=stage.insert_unique_map_entry(root,key,&value,nullptr,budget);
        }
        if(st!=Status::Ok)return st==Status::InvalidArgument?Status::Malformed:st;
        if(!json_take(input,']'))return Status::Malformed;
    }while(json_take(input,','));
    return json_take(input,']')?Status::Ok:Status::Malformed;
}

Status read_json_array(std::string_view& input,const ValueLayout& layout,const LayoutNode& node,
        StagedWrite& stage,std::uint64_t root,OperationBudget& budget,unsigned level) {
    Kind kind{};
    std::uint32_t element=0;
    auto st=text_element(layout,node,budget,element,kind);if(st!=Status::Ok)return st;
    std::size_t count=0,index=0;
    unsigned rank=0;
    st=text_extent(node,level,count,rank);if(st!=Status::Ok)return st;
    if(node.kind==Kind::Sequence){
        st=sequence_size(input,node.bound,level,budget,count);if(st!=Status::Ok)return st;
    }
    st=stage.prepare_collection(root,count,budget);if(st!=Status::Ok)return st;
    auto punctuation=[&](char c){return json_take(input,c)?Status::Ok:Status::Malformed;};
    auto item=[&](std::size_t i){
        if(text_container(kind)){
            std::uint64_t child=0;
            auto result=stage.collection_child(root,i,child,budget);
            return result==Status::Ok?read_json_node(input,layout,element,stage,child,budget,level+rank):result;
        }
        std::string_view token;
        if(!json_token(input,token))return Status::Malformed;
        ValueInput value{};
        value.kind=kind;
        auto result=parse_text_value(DataSyntax::Json,token,value,budget);
        return result==Status::Ok?stage.write_collection_value(root,i,value,budget):result;
    };
    return text_dimension(node,count,0,index,budget,punctuation,item);
}

Status read_json_node(std::string_view& input,const ValueLayout& layout,std::uint32_t node,
        StagedWrite& stage,std::uint64_t root,OperationBudget& budget,unsigned level) {
    if(level>=64)return Status::LimitExceeded;
    DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
    const auto& shape=(*layout.nodes())[node];
    if(shape.kind==Kind::Union)return read_json_union(input,layout,node,stage,root,budget,level);
    if(shape.kind==Kind::Map)return read_json_map(input,layout,shape,stage,root,budget,level);
    if(shape.kind!=Kind::Structure)return read_json_array(input,layout,shape,stage,root,budget,level);
    if(!json_take(input,'{'))return Status::Malformed;
    std::vector<TextField> fields;
    auto st=text_fields(layout,node,budget,fields);if(st!=Status::Ok)return st;
    std::map<std::string_view,TextField*> index;
    for(auto& field:fields){
        st=budget.charge(binary_lookup_steps(index.size()),1,sizeof(decltype(index)::value_type));
        if(st!=Status::Ok)return st;
        if(!index.emplace(field.name,&field).second)return Status::Unsupported;
    }
    if(!json_take(input,'}')){
        for(;;){
            std::string_view token;
            if(!json_token(input,token) || !json_take(input,':'))return Status::Malformed;
            ValueInput key{};
            st=read_string_token(DataSyntax::Json,token,Kind::String8,key,budget);if(st!=Status::Ok)return st;
            st=budget.charge(binary_lookup_steps(index.size()),0,0);if(st!=Status::Ok)return st;
            const auto found=index.find(std::get<std::string>(key.scalar));
            if(found==index.end() || found->second->seen)return Status::Malformed;
            auto& field=*found->second;
            field.seen=true;
            skip_text_space(input);
            if(field.optional && input.substr(0,4)=="null"){
                input.remove_prefix(4);
                st=stage.clear_optional(root,field.address,budget);
            }else if(text_container(field.kind)){
                std::uint64_t child=0;
                st=stage.prepare_child(root,field.address,child,budget);
                if(st==Status::Ok)st=read_json_node(input,layout,field.child,stage,child,budget,level+1);
            }else{
                if(!json_token(input,token))return Status::Malformed;
                ValueInput value{};
                value.kind=field.kind;
                st=parse_text_value(DataSyntax::Json,token,value,budget);
                if(st==Status::Ok)st=stage.write_slot(root,field.address,value,budget);
            }
            if(st!=Status::Ok)return st;
            if(json_take(input,'}'))break;
            if(!json_take(input,','))return Status::Malformed;
        }
    }
    for(const auto& field:fields){
        if(field.seen)continue;
        if(!field.optional)return Status::Malformed;
        st=stage.clear_optional(root,field.address,budget);if(st!=Status::Ok)return st;
    }
    return Status::Ok;
}

// DDS-XTypes 1.3 7.4.4.2, unqualified elements. Reject attributes, DTDs
// and processing instructions rather than passing them to an entity resolver.
bool xml_local_name(std::string_view name) noexcept {
    if(name.empty())return false;
    bool first=true;
    for(char c:name){
        if(!((c>='a' && c<='z') || (c>='A' && c<='Z') || c=='_' ||
             (!first && ((c>='0' && c<='9') || c=='-' || c=='.'))))return false;
        first=false;
    }
    return true;
}

std::string_view xml_type_name(const ValueLayout& layout) {
    const auto type=layout.model_type();
    if(const auto* def=std::get_if<StructSpec>(&type.spec()))return def->name;
    if(const auto* def=std::get_if<UnionSpec>(&type.spec()))return def->name;
    if(const auto* def=std::get_if<AliasSpec>(&type.spec()))return def->name;
    return {};
}

Status xml_root_name(const ValueLayout& layout,std::string_view& name) {
    name=xml_type_name(layout);
    const auto scope=name.rfind("::");
    if(scope!=std::string_view::npos)name.remove_prefix(scope+2);
    return xml_local_name(name)?Status::Ok:Status::Unsupported;
}

// XTypes 1.3 7.4.4.1 implied namespace for a scoped type without an XSD override.
Status xml_namespace(const ValueLayout& layout,OperationBudget& budget,std::string& uri) {
    auto path=xml_type_name(layout);
    if(path.substr(0,2)=="::")path.remove_prefix(2);
    if(path.find("::")==std::string_view::npos)return Status::Unsupported;
    auto st=budget.charge(path.size(),1,path.size()+24);if(st!=Status::Ok)return st;
    uri="ddstype://www.omg.org";
    for(;;){
        const auto stop=path.find("::");
        if(stop==std::string_view::npos)break;
        if(!xml_local_name(path.substr(0,stop)))return Status::Unsupported;
        uri+='/';uri+=path.substr(0,stop);
        path.remove_prefix(stop+2);
    }
    return Status::Ok;
}

// Resolve a single root binding, preserving text, entity references and CDATA verbatim.
// The typed reader below still checks every start/end pair and the document boundary.
Status xml_unqualify(std::string_view input,std::string_view root,std::string_view uri,
        OperationBudget& budget,std::string& plain) {
    auto st=budget.charge(input.size(),1,input.size());if(st!=Status::Ok)return st;
    plain.reserve(input.size());
    skip_text_space(input);
    if(input.empty() || input.front()!='<')return Status::Malformed;
    input.remove_prefix(1);
    const auto split=input.find_first_of(" \t\r\n");
    if(split==std::string_view::npos)return Status::Malformed;
    auto tag=input.substr(0,split);
    std::string_view prefix;
    if(tag!=root){
        const auto colon=tag.find(':');
        if(colon==std::string_view::npos || tag.substr(colon+1)!=root)return Status::Malformed;
        prefix=tag.substr(0,colon);
        if(!xml_local_name(prefix) || prefix=="xml" || prefix=="xmlns")return Status::Malformed;
    }
    input.remove_prefix(split);
    skip_text_space(input);
    if(input.substr(0,5)!="xmlns")return Status::Malformed;
    input.remove_prefix(5);
    if(!prefix.empty()){
        if(input.empty() || input.front()!=':' || input.substr(1,prefix.size())!=prefix)return Status::Malformed;
        input.remove_prefix(prefix.size()+1);
    }
    if(!json_take(input,'='))return Status::Malformed;
    skip_text_space(input);
    if(input.empty() || (input.front()!='"' && input.front()!='\''))return Status::Malformed;
    const char quote=input.front();
    input.remove_prefix(1);
    if(input.size()<=uri.size() || input.substr(0,uri.size())!=uri || input[uri.size()]!=quote)
        return Status::Malformed;
    input.remove_prefix(uri.size()+1);
    skip_text_space(input);
    if(input.empty() || (input.front()!='>' && input.substr(0,2)!="/>"))return Status::Malformed;
    plain+='<';plain+=root;
    if(prefix.empty()){plain+=input;return Status::Ok;}
    while(!input.empty()){
        const auto pos=input.find('<');
        if(pos==std::string_view::npos){plain+=input;break;}
        plain+=input.substr(0,pos);
        input.remove_prefix(pos);
        if(input.substr(0,9)=="<![CDATA["){
            const auto end=input.find("]]>",9);
            if(end==std::string_view::npos)return Status::Malformed;
            plain+=input.substr(0,end+3);input.remove_prefix(end+3);
            continue;
        }
        const auto start=input.substr(0,2)=="</"?2u:1u;
        plain+=input.substr(0,start);input.remove_prefix(start);
        if(input.size()<=prefix.size() || input.substr(0,prefix.size())!=prefix ||
           input[prefix.size()]!=':')return Status::Malformed;
        input.remove_prefix(prefix.size()+1);
    }
    return Status::Ok;
}

bool xml_open(std::string_view& input,std::string_view name,bool& empty) noexcept {
    auto rest=input;
    skip_text_space(rest);
    if(rest.empty() || rest.front()!='<' || rest.substr(1,name.size())!=name)return false;
    rest.remove_prefix(name.size()+1);
    skip_text_space(rest);
    empty=rest.substr(0,2)=="/>";
    if(!empty && (rest.empty() || rest.front()!='>'))return false;
    rest.remove_prefix(empty?2:1);
    input=rest;
    return true;
}
bool xml_close(std::string_view& input,std::string_view name) noexcept {
    if(input.substr(0,2)!="</" || input.substr(2,name.size())!=name)return false;
    input.remove_prefix(name.size()+2);
    return json_take(input,'>');
}
bool xml_content(std::string_view& input,std::string_view name,bool empty,std::string_view& token) noexcept {
    token={};
    if(empty)return true;
    std::size_t at=0;
    for(;;){
        at=input.find('<',at);
        if(at==std::string_view::npos)return false;
        if(input.substr(at,9)!="<![CDATA[")break;
        at=input.find("]]>",at+9);
        if(at==std::string_view::npos)return false;
        at+=3;
    }
    token=input.substr(0,at);
    input.remove_prefix(at);
    return xml_close(input,name);
}

Status read_xml_body(std::string_view&,const ValueLayout&,std::uint32_t,StagedWrite&,
        std::uint64_t,OperationBudget&,unsigned);

// First pass only sizes the collection. The typed pass checks names and exact nesting.
Status skip_xml_item(std::string_view& input,unsigned level,OperationBudget& budget) {
    unsigned depth=1;
    while(depth){
        const auto start=input.find('<');
        if(start==std::string_view::npos)return Status::Malformed;
        input.remove_prefix(start);
        const bool literal=input.substr(0,9)=="<![CDATA[";
        const auto end=literal?input.find("]]>",9):input.find('>');
        if(end==std::string_view::npos || !end)return Status::Malformed;
        const auto length=end+(literal?3:1);
        auto st=budget.charge(start+length,0,0);if(st!=Status::Ok)return st;
        if(!literal){
            if(input[1]=='/')--depth;
            else if(input[end-1]!='/'){
                if(level+depth>=64)return Status::LimitExceeded;
                ++depth;
            }
        }
        input.remove_prefix(length);
    }
    return Status::Ok;
}

Status read_xml_items(std::string_view& input,const ValueLayout& layout,const LayoutNode& shape,
        StagedWrite& stage,std::uint64_t instance,OperationBudget& budget,unsigned level) {
    const bool map=shape.kind==Kind::Map;
    Kind kind{},key_kind{};
    std::uint32_t element=0;
    auto st=map?map_types(layout,shape,budget,key_kind,element,kind):
        text_element(layout,shape,budget,element,kind);
    if(st!=Status::Ok)return st;
    unsigned rank=1;
    const std::string_view tag=map?"value":"item";
    auto scan=input;
    std::size_t count=0;
    bool empty=false;
    std::string_view token;
    if(map){
        st=stage.reset_map_for_conversion(instance,budget);if(st!=Status::Ok)return st;
    }else if(shape.kind==Kind::Array){
        st=text_extent(shape,level,count,rank);if(st!=Status::Ok)return st;
        st=stage.prepare_collection(instance,count,budget);if(st!=Status::Ok)return st;
    }else{
        while(xml_open(scan,tag,empty)){
            if(!empty){
                st=skip_xml_item(scan,level,budget);if(st!=Status::Ok)return st;
            }
            st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
            ++count;
            if(shape.kind==Kind::Sequence && shape.bound && count>shape.bound)return Status::LimitExceeded;
        }
        st=stage.prepare_collection(instance,count,budget);if(st!=Status::Ok)return st;
    }
    auto item=[&](std::size_t i,const MapKey& key){
        if(!xml_open(input,tag,empty))return Status::Malformed;
        if(text_container(kind)){
            std::uint64_t child=0;
            st=map?stage.insert_unique_map_entry(instance,key,nullptr,&child,budget):
                stage.collection_child(instance,i,child,budget);
            if(st!=Status::Ok)return st==Status::InvalidArgument?Status::Malformed:st;
            std::string_view blank;
            st=read_xml_body(empty?blank:input,layout,element,stage,child,budget,level+rank);
            if(st!=Status::Ok)return st;
            skip_text_space(input);
            if(!empty && !xml_close(input,tag))return Status::Malformed;
        }else{
            if(!xml_content(input,tag,empty,token))return Status::Malformed;
            ValueInput value{};
            value.kind=kind;
            st=parse_text_value(DataSyntax::Xml,token,value,budget);if(st!=Status::Ok)return st;
            st=map?stage.insert_unique_map_entry(instance,key,&value,nullptr,budget):
                stage.write_collection_value(instance,i,value,budget);
            if(st!=Status::Ok)return st==Status::InvalidArgument?Status::Malformed:st;
        }
        return Status::Ok;
    };
    if(shape.kind==Kind::Array){
        unsigned axis=0;
        std::size_t index=0;
        auto punctuation=[&](char c){
            if(c=='[' && axis++!=0){
                bool blank=false;
                if(!xml_open(input,"item",blank) || blank)return Status::Malformed;
            }
            if(c==']' && --axis!=0){
                skip_text_space(input);
                if(!xml_close(input,"item"))return Status::Malformed;
            }
            return Status::Ok;
        };
        auto leaf=[&](std::size_t i){return item(i,MapKey{});};
        return text_dimension(shape,count,0,index,budget,punctuation,leaf);
    }
    for(std::size_t i=0;map || i<count;++i){
        MapKey key{};
        if(map){
            if(!xml_open(input,"key",empty))break;
            if(shape.bound && i>=shape.bound)return Status::LimitExceeded;
            if(!xml_content(input,"key",empty,token))return Status::Malformed;
            ValueInput parsed{};
            parsed.kind=key_kind;
            st=parse_text_value(DataSyntax::Xml,token,parsed,budget);if(st!=Status::Ok)return st;
            key={key_kind,std::move(parsed.scalar)};
        }
        st=item(i,key);if(st!=Status::Ok)return st;
    }
    return Status::Ok;
}

Status xml_union_field(const ValueLayout& layout,std::uint32_t node,MemberId active,
        OperationBudget& budget,std::vector<TextField>& fields) {
    const auto type=layout.model_type_at(node);
    if(!type || !std::holds_alternative<UnionSpec>(type.spec()))return Status::Error;
    const auto arena=type.arena();
    TextField field{};
    auto st=union_text_slot(layout,node,active,budget,field);if(st!=Status::Ok)return st;
    const auto count=arena->union_branch_count(type.node());
    for(std::size_t i=0;i<count;++i){
        st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
        const auto& branch=arena->union_branch_at(type.node(),i);
        if(branch.id!=active)continue;
        if(branch.external)return Status::Unsupported;
        st=budget.charge(branch.name.size(),1,sizeof(TextField));if(st!=Status::Ok)return st;
        field.name=branch.name;
        fields.push_back(field);
        return Status::Ok;
    }
    return Status::Error;
}

Status read_xml_body(std::string_view& input,const ValueLayout& layout,std::uint32_t node,
        StagedWrite& stage,std::uint64_t root,OperationBudget& budget,unsigned level) {
    if(level>=64)return Status::LimitExceeded;
    DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
    const auto& shape=(*layout.nodes())[node];
    std::vector<TextField> fields;
    Status st=Status::Ok;
    if(shape.kind==Kind::Union){
        if(!shape.discriminator)return Status::Error;
        auto disc=*shape.discriminator;
        st=layout.resolve_alias(disc,budget);if(st!=Status::Ok)return st;
        bool empty=false;
        std::string_view token;
        if(!xml_open(input,"discriminator",empty) ||
           !xml_content(input,"discriminator",empty,token))return Status::Malformed;
        ValueInput value{};
        value.kind=(*layout.nodes())[disc].kind;
        st=parse_text_value(DataSyntax::Xml,token,value,budget);if(st!=Status::Ok)return st;
        std::optional<MemberId> active;
        st=stage.projected_union_member(root,value,active,budget);if(st!=Status::Ok)return st;
        st=stage.select_union(root,value,budget);if(st!=Status::Ok || !active)return st;
        st=xml_union_field(layout,node,*active,budget,fields);
    }else if(shape.kind==Kind::Structure)st=text_fields(layout,node,budget,fields);
    else return read_xml_items(input,layout,shape,stage,root,budget,level);
    if(st!=Status::Ok)return st;
    for(const auto& field:fields){
        if(!xml_local_name(field.name))return Status::Unsupported;
        bool empty=false;
        if(!xml_open(input,field.name,empty)){
            if(!field.optional)return Status::Malformed;
            st=stage.clear_optional(root,field.address,budget);
        }else if(text_container(field.kind)){
            std::uint64_t child=0;
            st=stage.prepare_child(root,field.address,child,budget);if(st!=Status::Ok)return st;
            std::string_view blank;
            st=read_xml_body(empty?blank:input,layout,field.child,stage,child,budget,level+1);
            if(st!=Status::Ok)return st;
            skip_text_space(input);
            if(!empty && !xml_close(input,field.name))return Status::Malformed;
        }else{
            std::string_view token;
            if(!xml_content(input,field.name,empty,token))return Status::Malformed;
            ValueInput value{};
            value.kind=field.kind;
            st=parse_text_value(DataSyntax::Xml,token,value,budget);
            if(st==Status::Ok)st=stage.write_slot(root,field.address,value,budget);
        }
        if(st!=Status::Ok)return st;
    }
    return Status::Ok;
}

Status xml_tag(std::string& next,std::string_view name,bool closing,OperationBudget& budget) {
    auto st=budget.charge(name.size()+1,1,name.size()+3);if(st!=Status::Ok)return st;
    next+=closing?"</":"<";
    next+=name;
    next+='>';
    return Status::Ok;
}

Status write_xml_scalar(std::string& next,const ValueInput& value,OperationBudget& budget) {
    std::string token;
    auto st=render_text_value(DataSyntax::Xml,value,budget,token);if(st!=Status::Ok)return st;
    st=budget.charge(1,0,token.size());if(st==Status::Ok)next+=token;
    return st;
}

Status write_xml_body(const ValueLayout& layout,std::uint32_t node,ConstBoundAccess& access,
        std::uint64_t root,OperationBudget& budget,std::string& next,unsigned level) {
    if(level>=64)return Status::LimitExceeded;
    DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
    const auto& shape=(*layout.nodes())[node];
    if(shape.kind!=Kind::Structure && shape.kind!=Kind::Union){
        const bool map=shape.kind==Kind::Map;
        const std::string_view tag=map?"value":"item";
        Kind kind{},key_kind{};
        std::uint32_t element=0;
        auto st=map?map_types(layout,shape,budget,key_kind,element,kind):
            text_element(layout,shape,budget,element,kind);
        if(st!=Status::Ok)return st;
        unsigned rank=1;
        std::size_t count=0;
        st=access.collection_count(root,count,budget);if(st!=Status::Ok)return st;
        auto item=[&](std::size_t i){
            ValueInput value{};
            std::uint64_t child=0;
            if(map){
                MapKey key{};
                st=text_container(kind)?access.map_entry(root,i,key,child,budget):
                    access.map_scalar_entry(root,i,key,value,budget);
                if(st!=Status::Ok)return st;
                if(key.kind!=key_kind)return Status::Error;
                st=xml_tag(next,"key",false,budget);if(st!=Status::Ok)return st;
                st=write_xml_scalar(next,{key.kind,std::move(key.value)},budget);if(st!=Status::Ok)return st;
                st=xml_tag(next,"key",true,budget);if(st!=Status::Ok)return st;
            }else{
                st=text_container(kind)?access.collection_child(root,i,child,budget):
                    access.collection_value(root,i,value,budget);
                if(st!=Status::Ok)return st;
            }
            st=xml_tag(next,tag,false,budget);if(st!=Status::Ok)return st;
            if(text_container(kind))st=write_xml_body(layout,element,access,child,budget,next,level+rank);
            else{
                if(value.kind!=kind)return Status::Error;
                st=write_xml_scalar(next,value,budget);
            }
            if(st!=Status::Ok)return st;
            st=xml_tag(next,tag,true,budget);if(st!=Status::Ok)return st;
            return Status::Ok;
        };
        if(shape.kind==Kind::Array){
            std::size_t expected=0,index=0;
            st=text_extent(shape,level,expected,rank);if(st!=Status::Ok)return st;
            if(count!=expected)return Status::Error;
            unsigned axis=0;
            auto punctuation=[&](char c){
                if(c=='[' && axis++!=0)return xml_tag(next,"item",false,budget);
                if(c==']' && --axis!=0)return xml_tag(next,"item",true,budget);
                return Status::Ok;
            };
            return text_dimension(shape,count,0,index,budget,punctuation,item);
        }
        for(std::size_t i=0;i<count;++i){
            st=item(i);if(st!=Status::Ok)return st;
        }
        return Status::Ok;
    }
    std::vector<TextField> fields;
    Status st=Status::Ok;
    if(shape.kind==Kind::Union){
        ValueInput disc{};
        st=access.union_discriminator(root,disc,budget);if(st!=Status::Ok)return st;
        st=xml_tag(next,"discriminator",false,budget);if(st!=Status::Ok)return st;
        st=write_xml_scalar(next,disc,budget);if(st!=Status::Ok)return st;
        st=xml_tag(next,"discriminator",true,budget);if(st!=Status::Ok)return st;
        std::optional<MemberId> active;
        st=access.union_active_member(root,active,budget);if(st!=Status::Ok || !active)return st;
        st=xml_union_field(layout,node,*active,budget,fields);
    }else st=text_fields(layout,node,budget,fields);
    if(st!=Status::Ok)return st;
    for(const auto& field:fields){
        if(!xml_local_name(field.name))return Status::Unsupported;
        if(field.optional){
            bool present=false;
            st=access.slot_present(root,field.address,present,budget);if(st!=Status::Ok)return st;
            if(!present)continue;
        }
        st=xml_tag(next,field.name,false,budget);if(st!=Status::Ok)return st;
        if(text_container(field.kind)){
            std::optional<std::uint64_t> child;
            st=access.resolve_child(root,field.address,child,budget);if(st!=Status::Ok)return st;
            if(!child)return Status::Precondition;
            st=write_xml_body(layout,field.child,access,*child,budget,next,level+1);
        }else{
            ValueInput value{};
            st=access.read_slot(root,field.address,value,budget);if(st!=Status::Ok)return st;
            if(value.kind!=field.kind)return Status::Error;
            st=write_xml_scalar(next,value,budget);
        }
        if(st!=Status::Ok)return st;
        st=xml_tag(next,field.name,true,budget);if(st!=Status::Ok)return st;
    }
    return Status::Ok;
}

Status read_record(DataSyntax syntax,std::string_view input,NativeData& sample,OperationBudget& budget) {
    const auto layout=sample.layout();
    auto node=layout.root();
    auto st=layout.resolve_alias(node,budget);if(st!=Status::Ok)return st;
    StagedWrite stage;
    st=sample.begin_write(layout,stage,budget);if(st!=Status::Ok)return st;
    std::uint64_t root=0;
    st=stage.root_instance(root);if(st!=Status::Ok)return st;
    if(syntax!=DataSyntax::Json){
        std::string_view name,blank;
        st=xml_root_name(layout,name);if(st!=Status::Ok)return st;
        std::string plain;
        if(syntax==DataSyntax::XmlQualified){
            std::string uri;
            st=xml_namespace(layout,budget,uri);if(st!=Status::Ok)return st;
            st=xml_unqualify(input,name,uri,budget,plain);if(st!=Status::Ok)return st;
            input=plain;
        }
        bool empty=false;
        if(!xml_open(input,name,empty))return Status::Malformed;
        st=read_xml_body(empty?blank:input,layout,node,stage,root,budget,0);
        if(st!=Status::Ok)return st;
        skip_text_space(input);
        if(!empty && !xml_close(input,name))return Status::Malformed;
        skip_text_space(input);
        if(!input.empty())return Status::Malformed;
        input={};
    }else{
        st=read_json_node(input,layout,node,stage,root,budget,0);if(st!=Status::Ok)return st;
    }
    skip_text_space(input);
    return input.empty()?stage.commit_checked(budget):Status::Malformed;
}

Status write_json_node(const ValueLayout& layout,std::uint32_t node,ConstBoundAccess& access,
        std::uint64_t root,OperationBudget& budget,std::string& next,unsigned level) {
    if(level>=64)return Status::LimitExceeded;
    DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
    auto st=budget.charge(1,1,2);if(st!=Status::Ok)return st;
    const auto& shape=(*layout.nodes())[node];
    if(shape.kind==Kind::Union){
        ValueInput disc{};
        st=access.union_discriminator(root,disc,budget);if(st!=Status::Ok)return st;
        std::optional<MemberId> active;
        st=access.union_active_member(root,active,budget);if(st!=Status::Ok)return st;
        std::string token;
        st=render_text_value(DataSyntax::Json,disc,budget,token);if(st!=Status::Ok)return st;
        st=budget.charge(1,0,token.size()+1);if(st!=Status::Ok)return st;
        next+='[';next+=token;
        if(active){
            TextField field{};
            st=union_text_slot(layout,node,*active,budget,field);if(st!=Status::Ok)return st;
            next+=',';
            if(text_container(field.kind)){
                std::optional<std::uint64_t> child;
                st=access.resolve_child(root,field.address,child,budget);if(st!=Status::Ok)return st;
                if(!child)return Status::Precondition;
                st=write_json_node(layout,field.child,access,*child,budget,next,level+1);
                if(st!=Status::Ok)return st;
            }else{
                ValueInput value{};
                st=access.read_union_scalar(root,field.address,value,budget);if(st!=Status::Ok)return st;
                if(value.kind!=field.kind)return Status::Error;
                st=render_text_value(DataSyntax::Json,value,budget,token);if(st!=Status::Ok)return st;
                st=budget.charge(1,0,token.size());if(st!=Status::Ok)return st;
                next+=token;
            }
        }
        next+=']';
        return Status::Ok;
    }
    if(shape.kind==Kind::Map){
        Kind key_kind{},kind{};
        std::uint32_t element=0;
        st=map_types(layout,shape,budget,key_kind,element,kind);if(st!=Status::Ok)return st;
        std::size_t count=0;
        st=access.collection_count(root,count,budget);if(st!=Status::Ok)return st;
        next+='[';
        for(std::size_t i=0;i<count;++i){
            if(level+1>=64)return Status::LimitExceeded;
            DepthGuard pair(budget);if(pair.status()!=Status::Ok)return pair.status();
            MapKey key{};
            ValueInput value{};
            std::uint64_t child=0;
            st=text_container(kind)?access.map_entry(root,i,key,child,budget):
                access.map_scalar_entry(root,i,key,value,budget);
            if(st!=Status::Ok)return st;
            if(key.kind!=key_kind)return Status::Error;
            std::string token;
            st=render_text_value(DataSyntax::Json,{key.kind,std::move(key.value)},budget,token);
            if(st!=Status::Ok)return st;
            st=budget.charge(1,0,token.size()+4);if(st!=Status::Ok)return st;
            if(i)next+=',';
            next+='[';next+=token;next+=',';
            if(text_container(kind)){
                st=write_json_node(layout,element,access,child,budget,next,level+2);
                if(st!=Status::Ok)return st;
            }else{
                if(value.kind!=kind)return Status::Error;
                st=render_text_value(DataSyntax::Json,value,budget,token);if(st!=Status::Ok)return st;
                st=budget.charge(1,0,token.size());if(st!=Status::Ok)return st;
                next+=token;
            }
            next+=']';
        }
        next+=']';
        return Status::Ok;
    }
    if(shape.kind!=Kind::Structure){
        Kind kind{};
        std::uint32_t element=0;
        st=text_element(layout,shape,budget,element,kind);if(st!=Status::Ok)return st;
        std::size_t count=0,index=0;
        st=access.collection_count(root,count,budget);if(st!=Status::Ok)return st;
        std::size_t expected=count;
        unsigned rank=0;
        st=text_extent(shape,level,expected,rank);if(st!=Status::Ok)return st;
        if(expected!=count)return Status::Error;
        auto punctuation=[&](char c){
            const auto result=budget.charge(1,0,1);
            if(result==Status::Ok)next+=c;
            return result;
        };
        auto item=[&](std::size_t i){
            if(text_container(kind)){
                std::uint64_t child=0;
                auto result=access.collection_child(root,i,child,budget);
                return result==Status::Ok?
                    write_json_node(layout,element,access,child,budget,next,level+rank):result;
            }
            ValueInput value{};
            auto result=access.collection_value(root,i,value,budget);if(result!=Status::Ok)return result;
            if(value.kind!=kind)return Status::Error;
            std::string token;
            result=render_text_value(DataSyntax::Json,value,budget,token);if(result!=Status::Ok)return result;
            result=budget.charge(1,0,token.size());if(result==Status::Ok)next+=token;
            return result;
        };
        return text_dimension(shape,count,0,index,budget,punctuation,item);
    }
    std::vector<TextField> fields;
    st=text_fields(layout,node,budget,fields);if(st!=Status::Ok)return st;
    next+='{';
    bool first=true;
    for(const auto& field:fields){
        bool present=true;
        if(field.optional){
            st=access.slot_present(root,field.address,present,budget);if(st!=Status::Ok)return st;
        }
        st=budget.charge(field.name.size(),1,field.name.size());if(st!=Status::Ok)return st;
        std::string key,token;
        st=write_string_token(DataSyntax::Json,{Kind::String8,std::string(field.name)},budget,key);
        if(st!=Status::Ok)return st;
        st=budget.charge(1,0,key.size()+2);if(st!=Status::Ok)return st;
        if(!first)next+=',';
        first=false;
        next+=key;next+=':';
        if(present && text_container(field.kind)){
            std::optional<std::uint64_t> child;
            st=access.resolve_child(root,field.address,child,budget);if(st!=Status::Ok)return st;
            if(!child)return Status::Precondition;
            st=write_json_node(layout,field.child,access,*child,budget,next,level+1);
            if(st!=Status::Ok)return st;
            continue;
        }
        if(present){
            ValueInput value{};
            st=access.read_slot(root,field.address,value,budget);if(st!=Status::Ok)return st;
            if(value.kind!=field.kind)return Status::Error;
            st=render_text_value(DataSyntax::Json,value,budget,token);if(st!=Status::Ok)return st;
        }else token="null";
        st=budget.charge(1,0,token.size());if(st!=Status::Ok)return st;
        next+=token;
    }
    next+='}';
    return Status::Ok;
}

Status write_record(DataSyntax syntax,const NativeData& sample,OperationBudget& budget,std::string& out) {
    const auto layout=sample.layout();
    auto node=layout.root();
    auto st=layout.resolve_alias(node,budget);if(st!=Status::Ok)return st;
    ConstBoundAccess access;
    st=sample.bind_read(layout,access);if(st!=Status::Ok)return st;
    std::uint64_t root=0;
    st=access.root_instance(root);if(st!=Status::Ok)return st;
    std::string next;
    if(syntax!=DataSyntax::Json){
        std::string_view name;
        st=xml_root_name(layout,name);if(st!=Status::Ok)return st;
        st=xml_tag(next,name,false,budget);if(st!=Status::Ok)return st;
        if(syntax==DataSyntax::XmlQualified){
            std::string uri;
            st=xml_namespace(layout,budget,uri);if(st!=Status::Ok)return st;
            st=budget.charge(uri.size(),1,uri.size()+10);if(st!=Status::Ok)return st;
            next.pop_back();
            next+=" xmlns=\"";next+=uri;next+="\">";
        }
        st=write_xml_body(layout,node,access,root,budget,next,0);if(st!=Status::Ok)return st;
        st=xml_tag(next,name,true,budget);
    }else st=write_json_node(layout,node,access,root,budget,next,0);
    if(st==Status::Ok)out.swap(next);
    return st;
}
} // namespace

Status read_text(DataSyntax syntax,std::string_view input,NativeData& sample,OperationBudget& budget) noexcept {
    if(syntax!=DataSyntax::Json && syntax!=DataSyntax::Xml && syntax!=DataSyntax::XmlQualified)return Status::Unsupported;
    auto st=budget.charge(input.size(),1,input.size());if(st!=Status::Ok)return st;
    ValueInput value{};
    st=scalar_text_kind(sample,budget,value.kind);if(st!=Status::Ok)return st;
    if(text_container(value.kind)){
        try{return read_record(syntax,input,sample,budget);}
        catch(const std::bad_alloc&){return Status::NoMemory;}
        catch(const std::length_error&){return Status::LimitExceeded;}
        catch(...){return Status::Error;}
    }
    if(syntax==DataSyntax::XmlQualified)return Status::Unsupported;
    st=parse_text_value(syntax,input,value,budget);
    return st==Status::Ok?sample.write({},value,budget):st;
}
Status write_text(DataSyntax syntax,const NativeData& sample,OperationBudget& budget,std::string& out) noexcept {
    if(syntax!=DataSyntax::Json && syntax!=DataSyntax::Xml && syntax!=DataSyntax::XmlQualified)return Status::Unsupported;
    Kind kind{};
    auto st=scalar_text_kind(sample,budget,kind);if(st!=Status::Ok)return st;
    if(text_container(kind)){
        try{return write_record(syntax,sample,budget,out);}
        catch(const std::bad_alloc&){return Status::NoMemory;}
        catch(const std::length_error&){return Status::LimitExceeded;}
        catch(...){return Status::Error;}
    }
    if(syntax==DataSyntax::XmlQualified || admit_text_scalar(kind)!=Status::Ok)return Status::Unsupported;
    ValueInput value{};
    st=sample.read({},value,budget);if(st!=Status::Ok)return st;
    if(value.kind!=kind)return Status::Precondition;
    return render_text_value(syntax,value,budget,out);
}
} // namespace dds::xtypes::detail
