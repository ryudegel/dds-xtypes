// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
// Interoperability regression only. No DDS participant or vendor match is implied.
#include <dds/xtypes/frontend/LocalXmlImport.hpp>
#include <dds/xtypes/traditional/DynamicData.hpp>
#include <dds/core/xtypes/TypeProvider.hpp>
#include <dds/xtypes/detail/NativeConversion.hpp>
#include <dds/xtypes/detail/NativeSchema.hpp>
#include <dds/xtypes/detail/WireAssignability.hpp>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <stdexcept>

namespace {
using namespace dds::xtypes::detail;
void require(bool ok,const std::string& message) {
    if(!ok)throw std::runtime_error(message);
}
void checked(Status status,const std::string& stage) {
    require(status==Status::Ok,stage+" status="+std::to_string(static_cast<int>(status)));
}
OperationBudget work(){return OperationBudget({10000000,10000000,128,67108864});}
struct Model { ValueLayout layout; WireSchema schema; };
using Models=std::map<std::string,Model>;
template<class Source>
Models parse(const std::string& path) {
    namespace t=dds::xtypes::traditional;
    namespace m=dds::core::xtypes;
    Source source(std::filesystem::path(path).parent_path());
    auto uri=dds::xtypes::frontend::file_url(path);
    auto budget=work();
    Models result;
    for(const auto& listed:m::TypeProvider::load_types(uri)){
        const auto& name=listed.name();
        auto builder=t::DynamicTypeBuilderFactory::create_type_w_uri(uri,name,{});
        auto built=builder?builder->build():nullptr;
        require(built && built->get_name()==name && t::DynamicDataFactory::create_data(built),name+" public import");
        const auto type=t::preview_detail::Access::get(built)->model_type();
        auto entry=result.try_emplace(name);
        require(entry.second,"duplicate "+name);
        auto& model=entry.first->second;
        checked(ValueLayout::compile(type,budget,model.layout),name+" layout");
        checked(NativeSchema::from_layout(model.layout,budget,model.schema),name+" schema");
    }
    require(result.size()==25,"expected 25 types in "+path);
    return result;
}
const WireSchemaNode& root(const Model& m){return m.schema.nodes()->at(m.schema.root());}
const WireSchemaNode& child(const Model& m,const WireAggregateMember& field){
    return m.schema.nodes()->at(field.child);
}
void compare_models(const Model& a,const Model& b,const std::string& name){
    const auto& x=root(a);
    const auto& y=root(b);
    require(x.extensibility==y.extensibility && x.members.size()==y.members.size(),name+" structure");
    std::size_t keys=0;
    for(std::size_t i=0;i<x.members.size();++i){
        const auto& p=x.members[i];
        const auto& q=y.members[i];
        require(p.id==q.id && p.name==q.name && p.key==q.key && p.optional==q.optional &&
                child(a,p).kind==child(b,q).kind && child(a,p).bound==child(b,q).bound,name+"."+p.name);
        if(p.key){
            ++keys;
            require(p.name=="color" && child(a,p).kind==Kind::String8 && child(a,p).bound==32,name+" key");
        }
    }
    require(keys==1,name+" key count");
}
std::int64_t marker(const std::string& name){
    if(name=="x")return 11;
    if(name=="y")return 22;
    if(name=="z")return 33;
    if(name=="shapesize")return 44;
    throw std::runtime_error("unknown field "+name);
}
void transfer(const Model& reader,const Model& writer,const NativeConversionPlan& plan,OperationBudget& budget){
    NativeData from,to;
    const DataAccessLimits limits{32,64,0,1048576};
    checked(NativeData::create(writer.layout,{},limits,budget,from),"writer");
    checked(NativeData::create(reader.layout,{},limits,budget,to),"reader");
    for(const auto& f:root(writer).members){
        ValueInput input{};
        input.kind=child(writer,f).kind;
        if(f.name=="color")input.scalar=std::string("BLUE");
        else if(f.name=="angle")input.scalar=1.25f;
        else input.scalar=marker(f.name);
        checked(from.write(ValueSelector{{MemberSelector{f.id}}},input,budget),"write "+f.name);
    }
    checked(NativeConversion::execute(plan,to,from,budget),"convert");
    for(const auto& f:root(reader).members){
        bool present=false;
        for(const auto& source:root(writer).members)if(source.id==f.id && source.name==f.name)present=true;
        ValueInput value{};
        checked(to.read(ValueSelector{{MemberSelector{f.id}}},value,budget),"read "+f.name);
        if(f.name=="color")require(std::get<std::string>(value.scalar)=="BLUE","lost key");
        else if(f.name=="angle")require(std::get<float>(value.scalar)==(present?1.25f:0.0f),"angle");
        else require(std::get<std::int64_t>(value.scalar)==(present?marker(f.name):0),f.name);
    }
}
char compare_pair(const Model& reader,const Model& writer,bool same){
    auto budget=work();
    // Use writer-aware evolution, not the same-shape local copy contract.
    constexpr auto encoding=RepresentationId::Xcdr2;
    WireAssignment result;
    checked(WireAssignability::compare(TargetSchema(reader.schema),SourceSchema(writer.schema),budget,result,encoding),
            "assignability");
    require(result.verdict!=WireAssignmentVerdict::Indeterminate,"indeterminate");
    const bool allowed=result.verdict==WireAssignmentVerdict::Assignable;
    require(!same || allowed,"identity rejected");
    require(!allowed || root(reader).extensibility==root(writer).extensibility,"mixed extensibility");
    NativeConversionPlan plan;
    const auto status=NativeConversionPlan::make(reader.layout,writer.layout,budget,plan,encoding);
    if(!allowed){
        require(status==Status::Unsupported,"rejected pair admitted or unexpected error");
        return 'N';
    }
    checked(status,"plan");
    transfer(reader,writer,plan,budget);
    return 'Y';
}
// Keep historical spreadsheet observations independent of these XCDR2
// policy requirements. A return to a historical N must not silently pass.
void check_policies(const Models& readers,const Models& writers){
    const auto verify=[&](const std::string& writer,const std::string& reader,
                          char expected,WireAssignmentVerdict strict){
        const auto& target=readers.at(reader);
        const auto& source=writers.at(writer);
        const auto pair=writer+" -> "+reader;
        require(compare_pair(target,source,false)==expected,"default policy: "+pair);
        WireAssignmentOptions options{};
        options.prevent_type_widening=true;
        auto budget=work();
        WireAssignment result;
        checked(WireAssignability::compare(TargetSchema(target.schema),SourceSchema(source.schema),
                budget,result,RepresentationId::Xcdr2,options),"prevent_type_widening: "+pair);
        require(result.verdict==strict,"strict policy: "+pair);
    };
    using Verdict=WireAssignmentVerdict;
    verify("Shape2Final","Shape5Final",'Y',Verdict::Assignable);
    verify("Shape5Final","Shape2Final",'Y',Verdict::Assignable);
    verify("Shape1Mutable","Shape2Mutable",'Y',Verdict::NotAssignable);
    verify("Shape2Mutable","Shape1Mutable",'Y',Verdict::Assignable);
    verify("Shape1Final","Shape2Final",'N',Verdict::NotAssignable);
}
int run(const std::string& folder){
    const auto writers=parse<dds::xtypes::frontend::ScopedIdlImport>(folder+"/shapes.idl");
    const auto readers=parse<dds::xtypes::frontend::ScopedXmlImport>(folder+"/shapes.xml");
    std::ifstream baseline(folder+"/baseline.txt");
    std::vector<std::pair<std::string,std::string>> cases;
    std::string name,row;
    while(baseline>>name>>row){
        require(row.size()==25 && row.find_first_not_of("YN?")==std::string::npos,"bad baseline");
        for(const auto& seen:cases)require(name!=seen.first,"duplicate baseline name");
        compare_models(writers.at(name),readers.at(name),name);
        cases.emplace_back(name,row);
    }
    require(cases.size()==25,"bad baseline count");
    std::ofstream report(folder+"/results.tsv");
    report<<"writer\treader\tlegacy_fill\tassignable\tresult\n";
    unsigned errors=0,differences=0,pairs=0;
    for(const auto& w:cases)for(std::size_t i=0;i<cases.size();++i){
        const auto& r=cases[i].first;
        const char old=w.second[i];
        report<<w.first<<'\t'<<r<<'\t'<<old<<'\t';
        ++pairs;
        try{
            const char actual=compare_pair(readers.at(r),writers.at(w.first),r==w.first);
            const bool delta=old!='?' && old!=actual;
            if(delta)++differences;
            report<<actual<<'\t'<<(old=='?'?"UNMARKED":delta?"REVIEW":"MATCH")<<'\n';
        }catch(const std::exception& error){
            ++errors;
            report<<"ERROR\t"<<error.what()<<'\n';
        }
    }
    report.close();
    require(bool(report),"cannot save matrix");
    std::cout<<pairs<<" directed pairs, "<<errors<<" errors, "<<differences<<" historical differences\n";
    check_policies(readers,writers);
    return errors==0 && pairs==625?0:1;
}
}
int main(int argc,char** argv){
    if(argc!=2)return 2;
    try{return run(argv[1]);}
    catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
