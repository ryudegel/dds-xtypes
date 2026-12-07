#include <dds/xtypes/detail/AnnotationAttachments.hpp>
#include <dds/xtypes/detail/MemberDefaults.hpp>
#include <cstdlib>
#include <iostream>
#include <new>

// Test-only replacement of ordinary global allocation. The tested model
// uses normally aligned types. Do not change production allocator behavior.
namespace {
thread_local bool injecting = false;
thread_local std::size_t countdown = 0;
void check(bool ok) { if (!ok) std::abort(); }
struct FailAllocation {
    explicit FailAllocation(std::size_t index) { countdown=index; injecting=true; }
    ~FailAllocation() { injecting=false; }
    FailAllocation(const FailAllocation&) = delete;
    FailAllocation& operator=(const FailAllocation&) = delete;
};
}
#if defined(_MSC_VER)
#define XTYPES_TEST_NOINLINE __declspec(noinline)
#elif defined(__GNUC__) || defined(__clang__)
#define XTYPES_TEST_NOINLINE __attribute__((noinline))
#else
#define XTYPES_TEST_NOINLINE
#endif
XTYPES_TEST_NOINLINE void* operator new(std::size_t size) {
    if (injecting && countdown-- == 0) { injecting=false; throw std::bad_alloc(); }
    if (auto* p=std::malloc(size ? size : 1)) return p;
    throw std::bad_alloc();
}
XTYPES_TEST_NOINLINE void* operator new[](std::size_t size) { return ::operator new(size); }
XTYPES_TEST_NOINLINE void operator delete(void* p) noexcept { std::free(p); }
XTYPES_TEST_NOINLINE void operator delete[](void* p) noexcept { std::free(p); }
XTYPES_TEST_NOINLINE void operator delete(void* p,std::size_t) noexcept { std::free(p); }
XTYPES_TEST_NOINLINE void operator delete[](void* p,std::size_t) noexcept { std::free(p); }
#undef XTYPES_TEST_NOINLINE

using namespace dds::xtypes::detail;
namespace {
template<class Operation>
bool fail_at(std::size_t index, Operation&& operation) {
    try { FailAllocation guard(index); operation(); }
    catch (const std::bad_alloc&) { return true; }
    return false;
}
template<class Attempt>
std::size_t sweep(Attempt&& attempt) {
    for (std::size_t n=0;n<512;++n) if (!attempt(n)) { check(n>0); return n; }
    std::abort(); // the complete allocation sequence must be exhausted
}
void fill_model(TypeArenaBuilder& b) {
    for (NodeId i=0;i<4;++i) check(b.reserve_node()==i);
    b.define_node(0,PrimitiveSpec{Kind::Boolean});
    b.define_node(1,StringSpec{Kind::String8,0});
    b.define_node(2,UnionSpec{"Base",AggregateExt::Final,0,{{1,"zero",1,{{std::uint64_t{0}}}}}});
    UnionSpec derived{"Derived",AggregateExt::Final,0,{{2,"one",1,{{std::uint64_t{1}}}},
        {3,"otherwise",1,{{},true}}}};
    derived.base=2;
    b.define_node(3,std::move(derived));
}
void check_snapshot(const TypeArena& arena) {
    check(arena.size()==4 && arena.graph().size()==4);
    check(arena.union_branch_count(3)==3);
    check(arena.select_union_branch(3,std::uint64_t{0})==0);
    check(arena.select_union_branch(3,std::uint64_t{1})==1);
    arena.require_idl_union_default_reachable(2);
    try { arena.require_idl_union_default_reachable(3); }
    catch (const std::invalid_argument&) { return; }
    std::abort();
}
}
int main() {
    // A failed reserve must not consume the next payload/graph index.
    const auto reserve_failures=sweep([](std::size_t n) {
        TypeArenaBuilder b({{2,0},64});
        const bool failed=fail_at(n,[&]{check(b.reserve_node()==0);});
        if (failed) { check(b.size()==0); check(b.reserve_node()==0); }
        check(b.size()==1); check(b.reserve_node()==1);
        b.define_node(0,PrimitiveSpec{Kind::Boolean});
        b.define_node(1,PrimitiveSpec{Kind::Int32});
        check(b.freeze()->graph().size()==2);
        return failed;
    });
    // Define must preserve both the descriptor and logical quotas on failure.
    const auto define_failures=sweep([](std::size_t n) {
        const std::string long_name(64,'T'), member_name(32,'m');
        TypeArenaBuilder b({{2,1},128,1,96});
        b.reserve_node(); b.reserve_node(); b.define_node(0,PrimitiveSpec{Kind::Int32});
        const StructSpec spec{long_name,AggregateExt::Final,{},{{7,member_name,0}}};
        const bool failed=fail_at(n,[&]{b.define_node(1,spec);});
        if (failed) { check(!b.try_defined_at(1)); b.define_node(1,spec); }
        const auto a=b.freeze();
        check(a->graph().dependencies(1).size()==1);
        check(std::get<StructSpec>(a->at(1)).members[0].name==member_name);
        return failed;
    });
    const auto freeze_failures=sweep([](std::size_t n) {
        TypeArenaBuilder b({{4,12},1024}); fill_model(b);
        const auto saved=b.freeze();
        TypeArena::Ref next;
        const bool failed=fail_at(n,[&]{next=b.freeze();});
        if (failed) { check(!next); next=b.freeze(); }
        check_snapshot(*saved); check_snapshot(*next);
        return failed;
    });
    TypeArenaBuilder b({{4,12},1024}); fill_model(b); const auto arena=b.freeze();
    const auto ann=std::make_shared<const AnnotationDeclaration>(arena,"Text",
        std::vector<AnnotationParameter>{{"value",1,{}}});
    const std::string value(64,'a');
    const std::vector<AnnotationArgument> args{{0,value}};
    const AnnotationSite site{2,AnnotationSiteKind::Type};
    const std::vector<AnnotationParameter> params{{"value",1,AnnotationValue{value}}};
    const auto declaration_failures=sweep([&](std::size_t n) {
        std::shared_ptr<const AnnotationDeclaration> declaration;
        const bool failed=fail_at(n,[&]{declaration=std::make_shared<const AnnotationDeclaration>(arena,"Explicit",params);});
        if (failed) { check(!declaration); declaration=std::make_shared<const AnnotationDeclaration>(arena,"Explicit",params); }
        check(declaration->apply({}).at(0)==AnnotationValue{value});
        check(*params[0].default_value==AnnotationValue{value});
        return failed;
    });
    const auto attachments_new=sweep([&](std::size_t n) {
        AnnotationAttachmentBuilder target(arena,{1,1,64});
        const bool failed=fail_at(n,[&]{target.add_custom(site,ann,args,AnnotationOmissionPolicy::Idl42);});
        if (failed) { check(target.freeze()->at(site).empty()); target.add_custom(site,ann,args,AnnotationOmissionPolicy::Idl42); }
        check(target.freeze()->at(site).at(0).values.at(0)==AnnotationValue{value});
        try { target.add_custom(site,ann,args); } catch (const std::length_error&) { return failed; }
        std::abort();
    });
    const auto attachments_existing=sweep([&](std::size_t n) {
        AnnotationAttachmentBuilder target(arena,{2,2,128});
        target.add_custom(site,ann,args);
        const auto saved=target.freeze();
        const bool failed=fail_at(n,[&]{target.add_custom(site,ann,args);});
        if (failed) { check(target.freeze()->at(site).size()==1); target.add_custom(site,ann,args); }
        check(saved->at(site).size()==1 && target.freeze()->at(site).size()==2);
        return failed;
    });
    const auto attachments_freeze=sweep([&](std::size_t n) {
        AnnotationAttachmentBuilder target(arena,{1,1,64});
        target.add_custom(site,ann,args);
        AnnotationAttachments::Ref snapshot;
        const bool failed=fail_at(n,[&]{snapshot=target.freeze();});
        if (failed) { check(!snapshot); snapshot=target.freeze(); }
        check(snapshot->at(site).at(0).values.at(0)==AnnotationValue{value});
        return failed;
    });
    const AnnotationValue member_value{value};
    const MemberDefaultSite member_site{2,0};
    const auto defaults_add=sweep([&](std::size_t n) {
        MemberDefaultBuilder target(arena,{1,64,2});
        const bool failed=fail_at(n,[&]{target.add(member_site,member_value);});
        if (failed) {
            check(target.freeze()->lookup(member_site).kind==MemberDefaultKind::TypeDefault);
            target.add(member_site,member_value);
        }
        const auto saved=target.freeze();
        const auto selected=saved->lookup(member_site);
        check(selected.kind==MemberDefaultKind::Explicit && *selected.value==member_value);
        return failed;
    });
    const auto defaults_freeze=sweep([&](std::size_t n) {
        MemberDefaultBuilder target(arena,{1,64,2});
        target.add(member_site,member_value);
        MemberDefaults::Ref snapshot;
        const bool failed=fail_at(n,[&]{snapshot=target.freeze();});
        if (failed) { check(!snapshot); snapshot=target.freeze(); }
        check(*snapshot->lookup(member_site).value==member_value);
        return failed;
    });
    TypeArenaBuilder aliases({{2,1},64});
    aliases.reserve_node(); aliases.reserve_node();
    aliases.define_node(0,StringSpec{Kind::String8,0});
    aliases.define_node(1,AliasSpec{"Text",0});
    const auto alias_arena=aliases.freeze();
    const auto alias_add=sweep([&](std::size_t n) {
        MemberDefaultBuilder target(alias_arena,{1,64,3});
        const bool failed=fail_at(n,[&]{target.add_alias(1,member_value);});
        if (failed) {
            check(target.freeze()->lookup_alias(1).kind==MemberDefaultKind::TypeDefault);
            target.add_alias(1,member_value);
        }
        check(*target.freeze()->lookup_alias(1).value==member_value);
        return failed;
    });
    const auto alias_freeze=sweep([&](std::size_t n) {
        MemberDefaultBuilder target(alias_arena,{1,64,3});
        target.add_alias(1,member_value);
        MemberDefaults::Ref snapshot;
        const bool failed=fail_at(n,[&]{snapshot=target.freeze();});
        if (failed) { check(!snapshot); snapshot=target.freeze(); }
        check(*snapshot->lookup_alias(1).value==member_value);
        return failed;
    });
    std::cout << "allocation failure sites: reserve=" << reserve_failures
              << " define=" << define_failures << " arena_freeze=" << freeze_failures
              << " declaration=" << declaration_failures
              << " attachment_new=" << attachments_new << " attachment_existing=" << attachments_existing
              << " attachment_freeze=" << attachments_freeze
              << " default_add=" << defaults_add << " default_freeze=" << defaults_freeze
              << " alias_add=" << alias_add << " alias_freeze=" << alias_freeze << '\n';
}
