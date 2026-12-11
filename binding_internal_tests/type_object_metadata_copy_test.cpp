#include <dds/xtypes/detail/TypeObjectImport.hpp>
#include <dds/xtypes/detail/TypeGraphDraft.hpp>
#include <cstdlib>
namespace n=dds::xtypes::detail;
namespace w=dds::xtypes::type_object_preview;
using n::Kind;
namespace {
constexpr n::ArenaLimits limits{{256,1024},10000};
void check_copy(const n::TypeRef& source) {
    n::TypeGraphDraft draft(limits);
    const auto copy=draft.build(draft.import_type(source));
    if (!n::same_resolved_declaration(source,copy) || source.arena()==copy.arena()) std::abort();
}
}
int main() {
    // Prior origin/hash/range copy regression moved out of the independent module.
    w::CompleteHash hash{};hash.bytes[0]=1;
    const w::CompleteAnnotationType note{0,{"M::Note"},{{0,{Kind::Int32},"count",Kind::Int32,std::int64_t{3},true}},std::vector<std::size_t>{0}};
    w::CompleteStructType st{4,{"M::S"},{},{{1,1,{Kind::Int32},"value"}}};
    st.ann_custom={{hash,std::vector<w::AppliedAnnotationParameter>{{n::name_hash_bytes("count"),Kind::Int32,std::int64_t{42}}}}};
    st.members[0].ann_custom={{hash,{}}};
    const w::CompleteDependencies deps{{hash.bytes,note}};
    check_copy(n::CompleteObjectImport::import(st,deps,limits));
    st.members[0].ann_builtin=w::AppliedBuiltinMemberAnnotations{std::string("m"),
        w::BuiltinNumericValue{Kind::Int32,std::int64_t{0}},w::BuiltinNumericValue{Kind::Int32,std::int64_t{10}},std::string("id")};
    check_copy(n::CompleteObjectImport::import(st,deps,limits));
    w::CompleteSequenceType seq{0,7,{},1,{Kind::Int32}};
    seq.element_ann_builtin=st.members[0].ann_builtin;
    seq.element_ann_custom=st.ann_custom;
    check_copy(n::CompleteObjectImport::import(seq,deps,limits));
}
