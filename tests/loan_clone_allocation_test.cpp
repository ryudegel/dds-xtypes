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
    // 후보 할당 실패는 이전 대상 값과 원본의 활성 대여를 바꾸지 않는다.
    const auto replacement_failures=sweep([&](std::size_t i) {
        StructureScalarSample target(type,{{{7},std::int32_t{19}},{{9},true}});
        const bool failed=fail_at(i,[&] {target.replace_values_from(original);});
        if (failed) {
            check(target.read({7})==ScalarSampleValue{std::int32_t{19}} &&
                target.read({9})==ScalarSampleValue{true});
            target.replace_values_from(original);
        }
        check(target.read({7})==ScalarSampleValue{std::int32_t{5}} && !target.read({9}));
        check(loan && loan.read()==ScalarSampleValue{std::int32_t{5}});
        return failed;
    });
    // 기존 할당 실패 fixture가 감시하는 일반 new는 단일 성공 조회에서 호출하지 않는다.
    check(!fail_at(0,[&]{check(original.member_at({0}).value==7);}));
    original.write({9},false);
    check(!fail_at(0,[&]{check(original.member_at({1}).value==9);}));
    original.clear({9});
    check(!fail_at(0,[&]{check(original.member_at({0}).value==7);}));

    // 외부 스냅샷 할당 실패는 root의 값/활성 loan/이전 스냅샷을 변경하지 않는다.
    const auto previous=original.sample_indices();
    const auto index_failures=sweep([&](std::size_t i) {
        std::optional<StructureSampleIndexView> result;
        const bool failed=fail_at(i,[&]{result.emplace(original.sample_indices());});
        if (failed) check(!result);
        else check(result->size()==1 && result->slot_at({0}).value==0);
        check(previous.size()==1 && loan && loan.read()==ScalarSampleValue{std::int32_t{5}});
        check(!original.read({9}));
        return failed;
    });
    check(index_failures>0);
    original.return_loan(loan);
    check(!loan);
    std::cout<<"clone allocation failures="<<clone_failures<<", construction allocation failures="<<construction_failures
        <<", replacement allocation failures="<<replacement_failures<<'\n';
}
