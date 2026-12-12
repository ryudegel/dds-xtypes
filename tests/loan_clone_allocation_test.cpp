#include <dds/xtypes/detail/StructureScalarSample.hpp>
#include "allocation_failure_fixture.hpp"
#include <optional>
using namespace dds::xtypes::detail;
int main() {
    TypeArenaBuilder b({{4,8},128});
    const auto p=b.reserve_node(); const auto f=b.reserve_node(); const auto r=b.reserve_node();
    b.define_node(p,PrimitiveSpec{Kind::Int32});
    b.define_node(f,PrimitiveSpec{Kind::Boolean});
    b.define_node(r,StructSpec{"Record",AggregateExt::Final,{},{{7,"number",p},{9,"flag",f,false,true}}});
    const TypeRef type(b.freeze(),r);
    StructureScalarSample original(type);
    original.write({7},std::int32_t{5});
    auto loan=original.loan({7});
    check(bool(loan));
    const auto clone_failures=sweep([&](std::size_t i){
        std::optional<StructureScalarSample> copy;
        const bool failed=fail_at(i,[&]{copy.emplace(original.clone());});
        if(failed) {check(!copy); copy.emplace(original.clone());}
        check(copy->model_type().same_snapshot(type));
        check(copy->read({7})==ScalarSampleValue{std::int32_t{5}} && !copy->read({9}));
        auto cloned=copy->loan({7}); check(bool(cloned)); cloned.write(std::int32_t{6});
        check(loan && loan.read()==ScalarSampleValue{std::int32_t{5}} && !original.loan({7}));
        return failed;
    });
    const auto construction_failures=sweep([&](std::size_t i){
        std::optional<StructureScalarSample> sample;
        const bool failed=fail_at(i,[&]{sample.emplace(type);});
        if(failed) {check(!sample); sample.emplace(type);}
        check(sample->read({7})==ScalarSampleValue{std::int32_t{0}} && !sample->read({9}));
        check(loan && original.read({7})==ScalarSampleValue{std::int32_t{5}});
        return failed;
    });
    original.return_loan(loan);
    check(!loan);
    std::cout<<"clone allocation failures="<<clone_failures<<", construction allocation failures="<<construction_failures<<'\n';
}
