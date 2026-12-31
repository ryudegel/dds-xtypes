#include <dds/xtypes/detail/TypeBuilderCore.hpp>
#include <ctime>
#include <cstdio>
using namespace dds::xtypes::detail;
int main(){
    for(unsigned n:{100u,1000u,10000u})for(bool alternating:{false,true}){
        ArenaLimits limits{{4,20000},10000000};
        TypeBuilderCore builder(limits);
        auto type=builder.import_type(TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits));
        builder.define_type(StructSpec{"Table",AggregateExt::Final,{},{}});
        auto lookup=[&](unsigned i){
            if(builder.declared_member_index_by_id(i)!=i ||
               builder.declared_member_index_by_name("c"+std::to_string(i))!=i)std::abort();
        };
        const auto start=std::clock();
        for(unsigned i=0;i<n;++i){
            builder.add_member(StructMember{i,"c"+std::to_string(i),builder.local_id(type)},type);
            if(alternating)lookup(i);
        }
        const auto edited=std::clock();
        if(!alternating)for(unsigned i=0;i<n;++i)lookup(i);
        const auto end=std::clock();
        std::printf("%u,%d,%.3f,%.3f\n",n,alternating,1e3*(edited-start)/CLOCKS_PER_SEC,1e3*(end-start)/CLOCKS_PER_SEC);
    }
}
