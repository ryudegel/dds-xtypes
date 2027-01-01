// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <string>
#include "XmlDocument.hpp"
#include <random>
#include <iostream>
using Reader=dds::xtypes::frontend::xml_detail::XmlDocument;
int main(){
    // Attribute decoding is single-pass. Character references bypass
    // whitespace normalization, literal CRLF becomes a single space.
    const std::string original="<x a='&amp;lt;&#x20;&#9;\r\n&#x1F600;'/>";
    Reader fixed(original,1);
    const auto* attr=fixed.root()->find("a");
    if(!attr || attr->value!="&lt; \t \xf0\x9f\x98\x80")return 2;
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
