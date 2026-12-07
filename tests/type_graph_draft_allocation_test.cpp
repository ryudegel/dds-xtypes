#include <dds/xtypes/detail/TypeGraphDraft.hpp>
#include "allocation_failure_fixture.hpp"
using namespace dds::xtypes::detail;
int main() {
    const ArenaLimits limits{{8,16},1000};
    TypeArenaBuilder arena(limits);auto p=arena.reserve_node(),s=arena.reserve_node();
    arena.define_node(p,PrimitiveSpec{Kind::Int32});
    arena.define_node(s,StructSpec{"Sample",AggregateExt::Final,{},{{1,"value",p}}});
    auto a=arena.freeze();MemberDefaultBuilder defaults(a);defaults.add({s,0},std::int64_t{42});
    auto m=std::make_shared<const DeclarationMetadata>(a,DeclarationMetadataParts{{},defaults.freeze(),{},{}});
    const TypeRef source(a,s,m);
    const auto imports=sweep([&](std::size_t n){
        TypeGraphDraft graph(limits);auto keep=graph.reserve_type();graph.define_type(keep,PrimitiveSpec{Kind::Boolean});
        TypeGraphDraft::Id imported;
        const bool failed=fail_at(n,[&]{imported=graph.import_type(source);});
        if (failed) {check(graph.size()==1);imported=graph.import_type(source);}
        check(graph.size()==3 && graph.build(imported).metadata()->parts().defaults!=nullptr);
        check(graph.local_id(keep)==0);return failed;
    });
    const auto builds=sweep([&](std::size_t n){
        TypeGraphDraft graph(limits);auto imported=graph.import_type(source);TypeRef output;
        const bool failed=fail_at(n,[&]{output=graph.build(imported);});
        if (failed) {check(!output);output=graph.build(imported);}
        check(graph.size()==2 && std::get<std::int64_t>(*output.metadata()->parts().defaults->lookup({output.node(),0}).value)==42);
        return failed;
    });
    std::cout<<"draft import allocation positions: "<<imports<<"; build positions: "<<builds<<'\n';
}
