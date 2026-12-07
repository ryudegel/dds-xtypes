#include <dds/xtypes/detail/TypeRef.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
int main() {
    auto ref=[] {
        TypeArenaBuilder builder({{2,1},100});
        auto p=builder.reserve_node(), a=builder.reserve_node();
        builder.define_node(p,PrimitiveSpec{Kind::Int32});
        builder.define_node(a,AliasSpec{"AliasType",p});
        return TypeRef(builder.freeze(),a);
    }();
    if (binding_kind(ref.spec())!=Kind::Alias || binding_name(ref.spec())!="AliasType" ||
        ref.resolve_alias().node()!=0) std::abort();
    auto primitive=ref.resolve_alias();
    if (!primitive.same_node(ref.related(0)) || primitive.same_node(ref)) std::abort();
    static_assert(!is_primitive(Kind::Structure) && !is_primitive(Kind::Annotation));
}
