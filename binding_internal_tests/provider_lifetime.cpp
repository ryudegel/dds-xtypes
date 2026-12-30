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
using Types=std::vector<TypeRef>;
using Paths=std::vector<std::string>;
using namespace std::chrono_literals;

struct Source final : ExternalTypeSource {
    Types types;
    std::promise<void>* entered{};
    std::shared_future<void> release;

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
}
