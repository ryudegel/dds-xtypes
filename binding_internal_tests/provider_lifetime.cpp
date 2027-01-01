// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
// B30 / AR-008 P1-09: hold a callback open while replacing its provider.
#include <dds/xtypes/detail/ExternalTypeSource.hpp>
#include <dds/xtypes/detail/TypeArena.hpp>
#include "../tests/test_check.hpp"
#include <chrono>
#include <future>
#include <thread>

namespace {
using namespace dds::xtypes::detail;
using Loading=ExternalTypeLoading;
struct Scope final : Loading::ScopedSource {
    explicit Scope(std::shared_ptr<const ExternalTypeSource> provider):ScopedSource(std::move(provider)){}
};
using Types=std::vector<TypeRef>;
using Paths=std::vector<std::string>;
using namespace std::chrono_literals;

struct Source final : ExternalTypeSource {
    Types types;
    std::promise<void>* entered{};
    std::shared_future<void> release;

    bool reenter=false;
    ~Source() override {
        if(reenter)check(Loading::load_uri("from-destructor").size()==1);
    }
    explicit Source(const char* name){
        TypeArenaBuilder builder({{4,8},10000});
        builder.reserve_node();
        builder.define_node(0,StructSpec{name,AggregateExt::Final,{},{}});
        types.emplace_back(builder.freeze(),0);
    }
    Types load_uri(std::string_view,const Paths&,const ExternalTypeLimits&) const override {
        return types;
    }
    Types load_document(std::string_view,const Paths&,const ExternalTypeLimits&) const override {
        if(entered){
            entered->set_value();
            check(release.wait_for(15s)==std::future_status::ready);
        }
        return types;
    }
};
void exercise(){
    std::promise<void> entered,release;
    auto started=entered.get_future();
    auto first=std::make_shared<Source>("First");
    std::weak_ptr<const ExternalTypeSource> lifetime=first;
    const auto initial=first->types.at(0);
    first->entered=&entered;
    first->release=release.get_future().share();
    auto previous=Loading::exchange_source(std::move(first));
    auto pending=std::async(std::launch::async,[]{return Loading::load_document("pending");});
    check(started.wait_for(10s)==std::future_status::ready);
    // If calls hold the registry mutex, the blocked callback will time out.
    auto second=std::make_shared<Source>("Second");
    auto old=Loading::exchange_source(second);
    check(old==lifetime.lock());
    old.reset();
    check(!lifetime.expired());
    check(Loading::load_named_document("new","Second").same_snapshot(second->types.at(0)));
    check(Loading::load_named_uri("file:///local","Second").same_snapshot(second->types.at(0)));
    check(!lifetime.expired());
    release.set_value();
    auto result=pending.get();
    check(result.size()==1 && Loading::named(result,"First").same_snapshot(initial));
    check(lifetime.expired());
    check(Loading::exchange_source(std::move(previous))==second);
}
}
int main(){
    for(int i=0;i<64;++i)exercise();
    auto global=std::make_shared<Source>("Global");
    auto prior=Loading::exchange_source(global);
    const auto local=[](const char* name){
        auto provider=std::make_shared<Source>(name);
        Scope scope(provider);
        for(unsigned i=0;i<256;++i){
            {
                Scope inner(std::make_shared<Source>("Inner"));
                check(bool(Loading::load_named_document("document","Inner")));
            }
            check(Loading::load_named_uri("same.idl",name).same_snapshot(provider->types.front()));
        }
    };
    auto a=std::async(std::launch::async,local,"Left");
    auto b=std::async(std::launch::async,local,"Right");
    for(unsigned i=0;i<256;++i){
        auto temporary=std::make_shared<Source>("Transient");
        temporary->reenter=true;
        check(Loading::exchange_source(std::move(temporary))==global);
        Loading::exchange_source(global).reset();
    }
    a.get();b.get();
    check(Loading::exchange_source(std::move(prior))==global);
}
