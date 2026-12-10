#include <dds/xtypes/extensions/BindingInterop.hpp>
#include <dds/core/xtypes/PrimitiveTypes.hpp>
#include <stdexcept>
namespace t=dds::xtypes::traditional;
namespace m=dds::core::xtypes;
namespace x=dds::xtypes::extensions;
static void check(bool v) {if(!v) throw std::runtime_error("binding interop");}
template<class F> static void rejects(F&& f) {try {f();} catch(const std::logic_error&) {return;} check(false);}
int main() {
    check(!x::to_traditional(m::DynamicType{}) && x::to_modern({}).is_nil() && x::to_modern_struct({}).is_nil());
    const auto primitive=m::PrimitiveType<std::int32_t>();
    auto p=x::to_traditional(primitive);
    check(p->get_kind()==t::TK_INT32 && x::to_modern(p)==primitive);
    rejects([&]{(void)x::to_modern_struct(p);});
    const auto modern=m::StructType("Record",m::StructType{},
        {m::MemberType("value",primitive,m::annotation::Id(7))},m::annotation::Final());
    auto classic=x::to_traditional(modern);
    check(classic->get_kind()==t::TK_STRUCTURE && classic->get_name()=="Record");
    t::DynamicTypeMemberRef member;
    check(classic->get_member(member,7)==t::RETCODE_OK);
    t::MemberDescriptor descriptor;check(member->get_descriptor(descriptor)==t::RETCODE_OK && descriptor.name=="value");
    check(x::to_modern(descriptor.type)==modern.member(7).type());
    const auto reflected=x::to_modern_struct(classic);
    check(reflected==modern && m::isFinal(reflected) && m::getId(reflected.member(7))==7);
    t::AnnotationDescriptor annotation;
    check(classic->get_annotation(annotation,0)==t::RETCODE_OK && annotation.is_consistent());
    auto builder=t::DynamicTypeBuilderFactory::create_type_copy(classic);
    t::MemberDescriptor next;next.name="extra";next.id=9;next.type=p;next.index=100;
    check(builder->add_member(&next)==t::RETCODE_OK);
    auto extended=builder->build();const auto modern_extended=x::to_modern_struct(extended);
    check(modern_extended!=modern && modern_extended.members().size()==2 && modern_extended.member(9).name()=="extra");
    check(modern.members().size()==1 && classic->get_member_count()==1);
    builder.reset();extended.reset();classic.reset();
    check(modern_extended.member(7).name()=="value" && reflected==modern && member->get_name()=="value");
    const auto newer=modern_extended.add_member(m::MemberType("third",primitive,m::annotation::Id(11)));
    check(x::to_traditional(newer)->get_member_count()==3 && modern_extended.members().size()==2);
    auto collection=t::DynamicTypeBuilderFactory::create_sequence_type(p,20)->build();
    const auto generic=x::to_modern(collection);
    check(generic.kind()==m::TypeKind::SEQUENCE_TYPE);
    t::TypeDescriptor td;check(x::to_traditional(generic)->get_descriptor(td)==t::RETCODE_OK && td.bound==t::BoundSeq{20});
    auto mask=t::DynamicTypeBuilderFactory::create_bitmask_type(8)->build();
    check(bool(mask));rejects([&]{(void)x::to_modern(mask);});
    // Custom annotation survives generic roundtrip; typed reflection rejects.
    t::TypeDescriptor tag;tag.kind=t::TK_ANNOTATION;tag.name="Tag";
    auto schema=t::DynamicTypeBuilderFactory::create_type(&tag);
    t::MemberDescriptor parameter;parameter.name="value";parameter.type=p;
    check(schema->add_member(&parameter)==t::RETCODE_OK);
    t::AnnotationDescriptor custom;custom.type(schema->build());check(custom.set_value("value","8")==t::RETCODE_OK);
    auto edited=t::DynamicTypeBuilderFactory::create_type_copy(x::to_traditional(modern));
    check(edited->apply_annotation(&custom)==t::RETCODE_OK);auto annotated=edited->build();
    const auto retained=x::to_modern(annotated);auto roundtrip=x::to_traditional(retained);
    check(roundtrip->get_annotation_count()==annotated->get_annotation_count());
    rejects([&]{(void)x::to_modern_struct(annotated);});
    annotated.reset();edited.reset();
    bool found=false;for(std::uint32_t i=0;i<roundtrip->get_annotation_count();++i) {
        t::AnnotationDescriptor a;check(roundtrip->get_annotation(a,i)==t::RETCODE_OK);
        if(a.type()->get_name()=="Tag") {check(a.equals(&custom));found=true;}
    }
    check(found);
}
