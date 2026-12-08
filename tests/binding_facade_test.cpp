#include <dds/xtypes/detail/BindingFacade.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace bc=dds::xtypes::detail::binding_candidate;
namespace { void check(bool ok) {if (!ok) std::abort();} }
int main() {
    const ArenaLimits limits{{32,128},10000};using S=bc::Status;
    bc::TypeHandle p,q;
    check(bc::traditional::DynamicTypeBuilderFactory::get_primitive_type(Kind::Int32,&p,limits)==S::Ok);
    check(bc::modern::DynamicTypeBuilderFactory::get_primitive_type(Kind::Int32,q,limits)==S::Ok);
    check(p->same_resolved_type(*q));
    TypeDescriptorProperties td;td.kind=Kind::Structure;td.name="Common";
    bc::BuilderHandle b,c;
    check(bc::traditional::DynamicTypeBuilderFactory::create_type(&td,&b,limits)==S::Ok);
    check(bc::modern::DynamicTypeBuilderFactory::create_type(td,c,limits)==S::Ok);
    check(bc::traditional::DynamicTypeBuilderFactory::create_type(nullptr,&b,limits)==S::BadParameter && b);
    MemberDescriptorProperties m;m.name="value";m.type.type=p->model_type();m.default_value="10";
    check(b->add_member(&m)==S::Ok && c->add_member(m)==S::Ok);
    bc::MemberRef live;check(b->get_member_by_name(&live,"value")==S::Ok);
    bc::TypeHandle old,other;check(b->build(&old)==S::Ok && c->build(other)==S::Ok);
    check(old->same_resolved_type(*other));
    m.name="first";m.index=0;m.default_value.reset();check(b->add_member(&m)==S::Ok && c->add_member(m)==S::Ok);
    MemberDescriptorProperties desc;MemberConstructionOptions flags;
    check(live->get_descriptor(&desc,&flags)==S::Ok && desc.index==1 && desc.name=="value");
    check(live->get_descriptor(nullptr,&flags)==S::BadParameter);
    check(b->add_member(&m)==S::BadParameter && b->get_member_count()==2);
    bc::TypeHandle current;check(b->build(current)==S::Ok && c->build(&other)==S::Ok);
    check(current->same_resolved_type(*other) && old->get_member_count()==1);
    check(current->get_descriptor(&td)==S::Ok && td.name=="Common");
    bc::MemberRef frozen;check(current->get_member_by_index(frozen,1)==S::Ok);
    check(current->get_member_by_index(frozen,99)==S::NoData && frozen);
    check(current->get_member_by_name(&frozen,nullptr)==S::BadParameter);
    bc::BuilderHandle copy;check(bc::modern::DynamicTypeBuilderFactory::create_type_copy(current,copy,limits)==S::Ok);
    check(copy->build(other)==S::Ok && current->same_resolved_type(*other));
    b.reset();check(live->get_descriptor(desc,flags)==S::Precondition);
    current.reset();check(frozen->get_descriptor(desc,flags)==S::Ok && desc.name=="value");
    TypeDescriptorProperties ud;ud.kind=Kind::Union;ud.name="Choice";ud.discriminator_type.type=p->model_type();
    check(bc::modern::DynamicTypeBuilderFactory::create_type(ud,b,limits)==S::Ok);
    const auto before=other;check(b->build(other)!=S::Ok && other==before);
    m.name="branch";m.label={1};check(b->add_member(m)==S::Ok && b->build(other)==S::Ok);
    check(other->get_kind()==Kind::Union);
}
