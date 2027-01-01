// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/core/xtypes/TypeProvider.hpp>
#include <dds/xtypes/extensions/BindingInterop.hpp>
#include "../tests/allocation_failure_fixture.hpp"

namespace model=dds::xtypes::detail;
namespace modern=dds::core::xtypes;
namespace classic=dds::xtypes::traditional;
using Loading=model::ExternalTypeLoading;

struct Source final : model::ExternalTypeSource {
    std::vector<model::TypeRef> types;
    mutable unsigned uri_calls=0,doc_calls=0;
    std::vector<model::TypeRef> load_uri(std::string_view uri,const std::vector<std::string>& paths,
            const model::ExternalTypeLimits& limits) const override {
        ++uri_calls;check(uri=="file:///types.xml");check(limits.type_count>0);
        if (!paths.empty()) check(paths==classic::IncludePathSeq{"file:///include"});
        return types;
    }
    std::vector<model::TypeRef> load_document(std::string_view text,const std::vector<std::string>& paths,
            const model::ExternalTypeLimits& limits) const override {
        ++doc_calls;check(text=="<types/>");check(paths==classic::IncludePathSeq{"file:///include"});
        check(limits.source_bytes>=text.size());return types;
    }
};
// Holds/restores previous configuration in all normal and failure paths.
struct SourceGuard {
    std::shared_ptr<const model::ExternalTypeSource> previous;
    explicit SourceGuard(std::shared_ptr<const model::ExternalTypeSource> source):previous(Loading::exchange_source(std::move(source))) {}
    ~SourceGuard(){(void)Loading::exchange_source(std::move(previous));}
};
template<class Exception,class F> static void rejects(F&& f) {
    bool failed=false;try{f();}catch(const Exception&){failed=true;}check(failed);
}
int main() {
    const std::string uri="file:///types.xml",doc="<types/>";
    const classic::IncludePathSeq includes{"file:///include"};
    SourceGuard none({});
    rejects<model::ExternalTypeSourceUnavailable>([&]{(void)modern::TypeProvider::load_type(uri);});
    check(!classic::DynamicTypeBuilderFactory::create_type_w_uri(uri,"M::First",includes));
    check(!classic::DynamicTypeBuilderFactory::create_type_w_document(doc,"M::First",includes));
    const model::ArenaLimits limits{{128,512},1000000};
    {
        model::TypeBuilderCore annotated(limits);
        annotated.define_type(model::StructSpec{"AnnotationProjection",model::AggregateExt::Appendable,{},{}});
        model::apply_builtin_lexical_annotation(annotated,model::AnnotationSiteKind::Type,0,
            "extensibility",{{"value","FINAL"}},limits);
        const auto native=annotated.build().model_type();
        const auto typed=classic::preview_detail::Access::wrap(
            std::make_shared<const classic::bc::DynamicType>(native));
        const auto projected=dds::xtypes::extensions::to_modern_struct(typed);
        check(modern::isFinal(projected) && projected.annotations().size()==1);
        check(projected.annotations().front().annotation_kind()==modern::AnnotationKind::EXTENSIBILITY_ANNOTATION_TYPE);
    }
    const auto make=[&](const char* name){model::TypeBuilderCore b(limits);b.define_type(model::StructSpec{name,model::AggregateExt::Appendable,{},{}});return b.build().model_type();};
    auto source=std::make_shared<Source>();const auto first=make("M::First"),second=make("M::Second");source->types={first,second};
    SourceGuard installed(source);
    const auto one=modern::TypeProvider::load_type(uri),two=modern::TypeProvider::load_type(uri,"::M::Second");
    const auto all=modern::TypeProvider::load_types(uri);
    check(all.size()==2 && all[0]==one && all[1]==two && one.name()=="M::First" && two.name()=="M::Second");
    auto traditional=dds::xtypes::extensions::to_traditional(one);
    check(classic::preview_detail::Access::get(traditional)->model_type().same_snapshot(first));
    check(dds::xtypes::extensions::to_modern(traditional)==one);
    check(dds::xtypes::extensions::to_modern({}).is_nil());
    auto builder=classic::DynamicTypeBuilderFactory::create_type_w_uri(uri,"M::Second",includes);
    auto document=classic::DynamicTypeBuilderFactory::create_type_w_document(doc,"::M::First",includes);
    check(builder && document && builder->build()->get_name()=="M::Second" && document->build()->equals(traditional));
    const auto primitive=classic::DynamicTypeBuilderFactory::get_primitive_type(classic::TK_INT32);
    classic::MemberDescriptor m;m.name="newMember";m.type=primitive;
    check(document->add_member(&m)==classic::RETCODE_OK && traditional->get_member_count()==0 && document->get_member_count()==1);
    check(source->uri_calls==4 && source->doc_calls==1);
    const auto before=source->uri_calls;
    check(!classic::DynamicTypeBuilderFactory::create_type_w_uri(uri,"",includes));
    check(!classic::DynamicTypeBuilderFactory::create_type_w_uri("", "M::First",includes));
    check(!classic::DynamicTypeBuilderFactory::create_type_w_uri(uri,"M::First",{""}));
    check(source->uri_calls==before);
    rejects<std::out_of_range>([&]{(void)modern::TypeProvider::load_type(uri,"First");});
    rejects<std::out_of_range>([&]{(void)modern::TypeProvider::load_type(uri,"m::First");});
    check(!classic::DynamicTypeBuilderFactory::create_type_w_uri(uri,"Missing",includes));
    rejects<std::invalid_argument>([&]{(void)Loading::load_uri(std::string("x\0y",3));});
    rejects<std::length_error>([&]{(void)Loading::load_uri(uri,{},model::ExternalTypeLimits{100,3,1,2});});
    rejects<std::length_error>([&]{(void)Loading::load_uri(uri,{},model::ExternalTypeLimits{100,4096,1,1});});
    source->types={first,make("::M::First")};
    rejects<std::invalid_argument>([&]{(void)modern::TypeProvider::load_type(uri);});
    source->types={first,{}};rejects<std::invalid_argument>([&]{(void)modern::TypeProvider::load_types(uri);});
    source->types={};check(modern::TypeProvider::load_types(uri).empty());
    rejects<std::out_of_range>([&]{(void)modern::TypeProvider::load_type(uri);});
    source->types={first,second};
    const auto positions=sweep([&](std::size_t n){
        classic::DynamicTypeBuilderRef result;
        const auto failed=fail_at(n,[&]{result=classic::DynamicTypeBuilderFactory::create_type_w_uri(uri,"M::First",includes);
            if (!result) throw std::bad_alloc();});
        if(failed){check(!result);result=classic::DynamicTypeBuilderFactory::create_type_w_uri(uri,"M::First",includes);}
        check(result && result->build()->equals(traditional));return failed;
    });
    std::cout<<"external type builder allocation positions: "<<positions<<'\n';
    (void)Loading::exchange_source({});
    check(one==all.front() && two.name()=="M::Second"); // ownership survives configuration change
}
