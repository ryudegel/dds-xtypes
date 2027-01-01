// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <string>
#include "XmlDocument.hpp"
#include <random>
#include <iostream>
using Reader=dds::xtypes::frontend::xml_detail::XmlDocument;
// This standalone test is single threaded. Measure the reader's upstream
// blocks only, excluding the input text, inline buffer and type construction.
class PoolProbe final:public std::pmr::memory_resource {
    std::pmr::memory_resource* upstream_;
    void* do_allocate(std::size_t bytes,std::size_t alignment) override {
        void* p=upstream_->allocate(bytes,alignment);
        live+=bytes;
        if(live>peak)peak=live;
        return p;
    }
    void do_deallocate(void* p,std::size_t bytes,std::size_t alignment) override {
        upstream_->deallocate(p,bytes,alignment);
        live-=bytes;
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this==&other;
    }
public:
    std::size_t live=0,peak=0;
    PoolProbe():upstream_(std::pmr::get_default_resource()){std::pmr::set_default_resource(this);}
    ~PoolProbe() override {std::pmr::set_default_resource(upstream_);}
};
static bool member_document(unsigned fields){
    std::string xml="<types><struct name='S'>";
    for(unsigned i=0;i<fields;++i)xml+="<member name='f"+std::to_string(i)+"' type='int32'/>";
    xml+="</struct></types>";
    PoolProbe pool;
    {
        Reader parsed(xml,fields+2);
        unsigned seen=0;
        for(auto* n=parsed.root()->children->children;n;n=n->next){
            const auto* type=n->find("type");
            if(!type || type->value!="int32" || !n->find("name"))return false;
            ++seen;
        }
        if(seen!=fields)return false;
    }
    std::cout<<"members="<<fields<<" source_bytes="<<xml.size()
             <<" peak_pmr_upstream_bytes="<<pool.peak<<'\n';
    return pool.live==0;
}
int main(){
    // Attribute decoding is single-pass. Character references bypass
    // whitespace normalization, literal CRLF becomes a single space.
    const std::string original="<x a='&amp;lt;&#x20;&#9;\r\n&#x1F600;'/>";
    Reader fixed(original,1);
    const auto* attr=fixed.root()->find("a");
    if(!attr || attr->value!="&lt; \t \xf0\x9f\x98\x80")return 2;
    // Resolve attributes declared before their prefix, keep a shadowed
    // binding alive after the stack unwinds and distinguish local names.
    Reader scoped("<r xmlns='urn:outer'><a p:k='x' k='y' xmlns:p='urn:key' xmlns='urn:inner'/>"
                  "<b flag='1'/></r>",3);
    const auto* first=scoped.root()->children;
    if(!first || !first->uri || *first->uri!="urn:inner" || first->attribute_uri(0)!="urn:key" ||
       !first->find("k") || first->find("k")->value!="y")return 6;
    if(!first->next || !first->next->uri || *first->next->uri!="urn:outer" ||
       first->next->attribute_uris || !first->next->find("flag"))return 7;
    std::string attrs="<x";
    for(unsigned i=0;i<64;++i)attrs+=" a"+std::to_string(i)+"='k'";
    const std::string allowed=attrs+"/>";
    Reader full(allowed,1);
    if(full.root()->attribute_count!=64 || !full.root()->find("a63"))return 8;
    try{Reader overflow(attrs+" extra='v'/>",1);return 9;}
    catch(const std::length_error&){}
    for(unsigned size:{16u,512u,65536u})if(!member_document(size))return 10;
    std::string wide="<root>";
    for(unsigned i=0;i<65536;++i)wide+="<item name='v'/>";
    wide+="</root>";
    Reader many(wide,65537);
    std::size_t count=0;
    for(auto* n=many.root()->children;n;n=n->next){
        const auto* key=n->find("name");
        if(!key || key->value!="v")return 3;
        ++count;
    }
    if(count!=65536)return 4;
    try{Reader limited(wide,65536);return 5;}
    catch(const std::length_error&){}
    // Mutated documents may be valid. Exercise both outcomes under sanitizers.
    std::mt19937 rng(9321);
    const std::string seeds[]={
      "<?xml version='1.0'?><types><struct name='X'><member name='a' type='int32'/></struct></types>",
      "<types><a x='&amp;&#x10ffff; \r\n&#128512;' y='xyz'><!-- ok --><![CDATA[<x>]]></a></types>",
      "<d:types xmlns:d='http://www.omg.org/dds'><d:struct name='Q&#65;'/></d:types>",
      "<x a='1' b='2' c='3'><a/><b/><c/></x>"};
    unsigned good=0;
    for(unsigned i=0;i<100000;++i){
        auto text=seeds[i%4];
        auto edits=1+rng()%5;
        for(unsigned k=0;k<edits&&!text.empty();++k){
            auto at=rng()%text.size();
            switch(rng()%4){
                case 0:text.erase(at,1);break;
                case 1:text.insert(at,1,static_cast<char>(rng()%256));break;
                case 2:text[at]=static_cast<char>(rng()%256);break;
                default:text.resize(at);break;
            }
        }
        try{Reader doc(text,1024); if(!doc.root())return 1;++good;}
        catch(const std::invalid_argument&){}
        catch(const std::length_error&){}
    }
    std::cout<<good<<" accepted, "<<100000-good<<" rejected\n";
}
