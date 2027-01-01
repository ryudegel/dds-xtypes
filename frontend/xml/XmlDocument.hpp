// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <dds/xtypes/detail/NameValidation.hpp>
#include <cstddef>
#include <charconv>
#include <cstdint>
#include <memory>
#include <memory_resource>
#include <new>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <vector>

namespace dds::xtypes::frontend::xml_detail {

// A read-only document for the XTypes vocabulary. Attribute and name slices
// borrow the immutable input. The document owns all links and decoded values.
// Text is only checked, never retained or executed (including RTI copyC).
class XmlDocument final {
    using View=std::string_view;
public:
    // Ordinary DDS attributes are unqualified. Keep adjacent key/value
    // slices and create the namespace side table only for qualified keys.
    struct Attribute {View name,value;};
    struct Element {
        View name;
        const View* uri=nullptr;
        std::size_t line=0;
        Attribute* attributes=nullptr;
        View* attribute_uris=nullptr;
        Element* children=nullptr;
        Element* next=nullptr;
        std::uint8_t attribute_count=0;
        bool text=false,comment=false;
        View attribute_uri(std::size_t index) const noexcept {
            return attribute_uris?attribute_uris[index]:View{};
        }
        const Attribute* find(View key) const noexcept {
            for(std::size_t i=0;i<attribute_count;++i)
                if(attributes[i].name==key && attribute_uri(i).empty())return attributes+i;
            return nullptr;
        }
    };
    struct SyntaxError : std::invalid_argument {
        std::size_t line;
        SyntaxError(const char* reason,std::size_t n):std::invalid_argument(reason),line(n){}
    };
private:
    // No recursive descent or recursive destruction for nested documents.
    struct Frame {
        Element* node;
        Element** tail;
        View qualified;
        std::size_t bindings;
    };
    // The binding stack can reallocate or pop while its URI is still in use.
    struct Binding {View prefix;const View* uri;};
    static constexpr View xml_uri="http://www.w3.org/XML/1998/namespace";
    static constexpr View xmlns_uri="http://www.w3.org/2000/xmlns/";
    alignas(std::max_align_t) std::byte buffer_[2048];
    std::pmr::monotonic_buffer_resource pool_{buffer_,sizeof(buffer_)};
    std::pmr::vector<Frame> stack_{&pool_};
    std::pmr::vector<Binding> bindings_{&pool_};
    std::pmr::vector<Attribute> pending_{&pool_};
    View input_;
    std::size_t pos_=0,line_=1,remaining_;
    Element* root_=nullptr;

    template<class T> T* make(){
        static_assert(std::is_trivially_destructible_v<T>);
        return ::new(pool_.allocate(sizeof(T),alignof(T))) T{};
    }
    template<class T> T* array_storage(std::size_t n){
        static_assert(std::is_trivially_destructible_v<T>);
        return std::pmr::polymorphic_allocator<T>(&pool_).allocate(n);
    }
    [[noreturn]] void fail(const char* reason) const {throw SyntaxError(reason,line_);}
    static bool space(char c) noexcept {return c==' '||c=='\t'||c=='\r'||c=='\n';}
    static bool alpha(char c) noexcept {return (c>='A'&&c<='Z')||(c>='a'&&c<='z');}
    static bool valid_char(std::uint32_t cp) noexcept {
        return cp==9 || cp==10 || cp==13 || (cp>=32 && cp<=0xd7ff) ||
               (cp>=0xe000 && cp<=0xfffd) || (cp>=0x10000 && cp<=0x10ffff);
    }
    char peek() const noexcept {return pos_<input_.size()?input_[pos_]:'\0';}
    bool take(View s) noexcept {
        if(input_.substr(pos_,s.size())!=s)return false;
        pos_+=s.size();
        return true;
    }
    void advance(){
        const char c=input_[pos_++];
        if(c=='\r'||(c=='\n' && (pos_<2||input_[pos_-2]!='\r')))++line_;
    }
    bool skip(){
        const auto start=pos_;
        while(space(peek()))advance();
        return start!=pos_;
    }
    // XML 1.0 fifth edition, productions 4 and 4a. Colons are handled
    // separately so namespace prefixes and local names are both NCNames.
    bool unicode_name_char(bool initial){
        if(static_cast<unsigned char>(peek())<128)return false;
        auto next=pos_;
        std::uint32_t cp=0;
        if(!detail::next_utf8_no_nul(input_,next,cp))return false;
        const auto in=[cp](std::uint32_t lo,std::uint32_t hi){return cp>=lo && cp<=hi;};
        const bool start=in(0xc0,0xd6)||in(0xd8,0xf6)||in(0xf8,0x2ff)||in(0x370,0x37d)||
            in(0x37f,0x1fff)||in(0x200c,0x200d)||in(0x2070,0x218f)||in(0x2c00,0x2fef)||
            in(0x3001,0xd7ff)||in(0xf900,0xfdcf)||in(0xfdf0,0xfffd)||in(0x10000,0xeffff);
        if(!start && (initial || !(cp==0xb7||in(0x300,0x36f)||in(0x203f,0x2040))))return false;
        pos_=next;
        return true;
    }
    View name(){
        const auto start=pos_;
        if(alpha(peek())||peek()=='_')++pos_;
        else if(!unicode_name_char(true))fail("expected XML name");
        for(;;){
            const char c=peek();
            if(alpha(c)||c=='_'||c=='-'||c=='.'||(c>='0'&&c<='9'))++pos_;
            else if(!unicode_name_char(false))break;
        }
        return input_.substr(start,pos_-start);
    }
    View qualified(){
        const auto start=pos_;
        name();
        if(take(":"))name();
        return input_.substr(start,pos_-start);
    }
    std::uint32_t reference(){
        if(take("amp;"))return '&';
        if(take("lt;"))return '<';
        if(take("gt;"))return '>';
        if(take("quot;"))return '"';
        if(take("apos;"))return 39;
        if(!take("#"))fail("unknown XML entity");
        const int radix=take("x")?16:10;
        std::uint32_t cp=0;
        const auto* begin=input_.data()+pos_;
        const auto result=std::from_chars(begin,input_.data()+input_.size(),cp,radix);
        if(result.ec!=std::errc{}||!valid_char(cp))fail("invalid XML character reference");
        pos_+=static_cast<std::size_t>(result.ptr-begin);
        if(!take(";"))fail("unterminated XML reference");
        return cp;
    }
    static void encode(char*& dest,std::uint32_t cp){
        if(cp<0x80){*dest++=static_cast<char>(cp);return;}
        const unsigned count=cp<0x800?1u:cp<0x10000?2u:3u;
        const unsigned lead=count==1?0xc0u:count==2?0xe0u:0xf0u;
        *dest++=static_cast<char>(lead|(cp>>(6*count)));
        for(unsigned i=count;i>0;--i)*dest++=static_cast<char>(0x80u|((cp>>(6*(i-1)))&63u));
    }
    View value(bool declaration=false){
        skip();
        if(!take("="))fail("missing XML attribute separator");
        skip();
        const char quote=peek();
        if(quote!=39 && quote!='"')fail("XML attribute must be quoted");
        const auto start=++pos_;
        while(peek()!=quote){
            const auto c=peek();
            if(!c||c=='<')fail("invalid XML attribute");
            if(c=='&'||c=='\t'||c=='\n'||c=='\r')break;
            ++pos_;
        }
        if(peek()==quote){
            const auto raw=input_.substr(start,pos_-start);
            ++pos_;
            return raw;
        }
        if(declaration)fail("invalid XML declaration");
        const auto end=input_.find(quote,pos_);
        if(end==View::npos)fail("unterminated attribute");
        auto* data=static_cast<char*>(pool_.allocate(end-start,alignof(char)));
        auto* dest=data;
        input_.copy(dest,pos_-start,start);
        dest+=pos_-start;
        while(pos_<end){
            const auto c=peek();
            if(c=='<')fail("invalid XML attribute");
            advance();
            if(c=='&')encode(dest,reference());
            else {
                *dest++=space(c)?' ':c;
                if(c=='\r' && peek()=='\n')advance();
            }
        }
        ++pos_;
        return {data,static_cast<std::size_t>(dest-data)};
    }
    void declaration(){
        if(!skip()||name()!="version"||value(true)!="1.0")fail("expected XML 1.0");
        bool separated=skip();
        if(separated && take("encoding")){
            if(!detail::ascii_iequals(value(true),"utf-8"))fail("expected UTF-8 encoding");
            separated=skip();
        }
        if(separated && take("standalone")){
            const auto v=value(true);
            if(v!="no"&&v!="yes")fail("invalid standalone declaration");
            skip();
        }
        if(!take("?>"))fail("invalid XML declaration");
    }
    void bind(View prefix,View uri,std::size_t mark){
        if(prefix=="xmlns"||uri==xmlns_uri||(prefix=="xml")!=(uri==xml_uri)||
           (!prefix.empty()&&uri.empty()))fail("invalid XML namespace");
        for(auto i=mark;i<bindings_.size();++i)
            if(bindings_[i].prefix==prefix)fail("duplicate XML namespace declaration");
        if(bindings_.size()>=256)throw std::length_error("XML namespace limit");
        auto* stable=make<View>();
        *stable=uri;
        bindings_.push_back({prefix,stable});
    }
    const View* resolve(View& local,bool attribute){
        const auto colon=local.find(':');
        if(attribute && colon==View::npos)return {};
        const auto prefix=colon==View::npos?View{}:local.substr(0,colon);
        if(colon!=View::npos)local.remove_prefix(colon+1);
        if(prefix=="xml")return &xml_uri;
        for(auto it=bindings_.rbegin();it!=bindings_.rend();++it)
            if(it->prefix==prefix)return it->uri;
        if(!prefix.empty())fail("undeclared XML namespace");
        return {};
    }
    void open(){
        if(stack_.size()>=256 || !remaining_)throw std::length_error("XML tree limit");
        --remaining_;
        if(stack_.empty()&&root_)fail("multiple XML roots");
        auto* node=make<Element>();
        node->line=line_;
        const auto full=qualified();
        const auto mark=bindings_.size();
        bool empty=false;
        std::size_t count=0;
        pending_.clear();
        for(;;){
            const bool separated=skip();
            if(take(">"))break;
            if(take("/>")){empty=true;break;}
            if(!separated)fail("missing XML attribute whitespace");
            if(++count>64)throw std::length_error("XML attribute limit");
            const auto key=qualified();
            const auto v=value();
            if(key=="xmlns")bind({},v,mark);
            else if(key.substr(0,6)=="xmlns:")bind(key.substr(6),v,mark);
            else pending_.push_back({key,v});
        }
        node->name=full;
        node->uri=resolve(node->name,false);
        for(std::size_t i=0;i<pending_.size();++i){
            auto& key=pending_[i].name;
            if(const auto* uri=resolve(key,true)){
                if(!node->attribute_uris){
                    node->attribute_uris=array_storage<View>(pending_.size());
                    std::uninitialized_value_construct_n(node->attribute_uris,pending_.size());
                }
                node->attribute_uris[i]=*uri;
            }
            for(std::size_t j=0;j<i;++j)
                if(pending_[j].name==key && node->attribute_uri(j)==node->attribute_uri(i))
                    fail("duplicate XML attribute");
        }
        if(!pending_.empty()){
            node->attribute_count=static_cast<std::uint8_t>(pending_.size());
            node->attributes=array_storage<Attribute>(pending_.size());
            std::uninitialized_copy(pending_.begin(),pending_.end(),node->attributes);
        }
        if(stack_.empty())root_=node;
        else {
            auto& parent=stack_.back();
            *parent.tail=node;
            parent.tail=&node->next;
        }
        if(empty)bindings_.resize(mark);
        else stack_.push_back({node,&node->children,full,mark});
    }
    void close(){
        if(stack_.empty()||qualified()!=stack_.back().qualified)fail("mismatched XML closing tag");
        skip();
        if(!take(">"))fail("invalid XML closing tag");
        bindings_.resize(stack_.back().bindings);
        stack_.pop_back();
    }
    void until(View end){
        const auto stop=input_.find(end,pos_);
        if(stop==View::npos)fail("unterminated XML markup");
        while(pos_<stop)advance();
        pos_+=end.size();
    }
    void content(){
        if(stack_.empty())fail("text outside XML root");
        while(peek() && peek()!='<'){
            if(peek()==']'&&input_.substr(pos_,3)=="]]>")fail("unexpected CDATA terminator");
            if(take("&")){
                const auto cp=reference();
                if(cp>127||!space(static_cast<char>(cp)))stack_.back().node->text=true;
            }else {
                if(!space(peek()))stack_.back().node->text=true;
                advance();
            }
        }
    }
public:
    XmlDocument(View source,std::size_t limit):input_(source),remaining_(limit){
        for(std::size_t i=0;i<source.size();){
            std::uint32_t cp=0;
            const auto begin=i;
            if(!detail::next_utf8_no_nul(source,i,cp)||!valid_char(cp)){
                while(pos_<begin)advance();
                fail("invalid UTF-8 or XML character");
            }
        }
        take("\xef\xbb\xbf");
        if(input_.substr(pos_,5)=="<?xml" && input_.size()-pos_>5 && space(input_[pos_+5])){
            pos_+=5;
            declaration();
        }
        while(pos_<input_.size()){
            if(skip())continue;
            if(!take("<")){content();continue;}
            if(take("/"))close();
            else if(take("!--")){
                until("--");
                if(!take(">"))fail("invalid XML comment");
                if(!stack_.empty())stack_.back().node->comment=true;
            }else if(take("![CDATA[")){
                if(stack_.empty())fail("CDATA outside XML root");
                stack_.back().node->text=true;
                until("]]>");
            }else if(take("?")){
                if(!stack_.empty()||detail::ascii_iequals(qualified(),"xml"))fail("invalid processing instruction");
                if(!take("?>")){
                    if(!skip())fail("invalid processing instruction");
                    until("?>");
                }
            }else if(peek()=='!')fail("XML declarations and DTDs are not supported");
            else open();
        }
        if(!root_||!stack_.empty())fail("incomplete XML document");
    }
    const Element* root() const noexcept {return root_;}
};
} // namespace dds::xtypes::frontend::xml_detail
