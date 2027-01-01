// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/FullBindingContext.hpp>
#include <limits>
#include <new>

namespace dds::xtypes::detail {
namespace {
Status context_failure(Status status,OperationBudget& budget,ParseFailure* failure=nullptr) noexcept {
    if(status==Status::Ok)return status;
    ErrorContext error{};error.code=status;error.stage=ErrorStage::Binding;
    budget.record_failure(error);
    if(failure){ParseFailure next{};record_parse_failure(next,status);*failure=next;}
    return status;
}

// Monotonic identity within the linked image; exhausted identities are
// never reused. No registry, model, resolver or external operation here.
std::uint64_t next_factory_identity() noexcept {
    static std::atomic<std::uint64_t> next{1};
    auto candidate=next.load(std::memory_order_relaxed);
    const auto max=(std::numeric_limits<std::uint64_t>::max)();
    while(candidate!=max){
        if(next.compare_exchange_weak(candidate,candidate+1,std::memory_order_relaxed))
            return candidate;
    }
    return 0;
}
} // namespace

Status FactoryContext::create(const BindingContext& context,OperationBudget& budget,
                              std::shared_ptr<FactoryContext>& out) noexcept {
    const auto status=budget.charge(1,1,sizeof(FactoryContext));
    if(status!=Status::Ok)return context_failure(status,budget);
    const auto id=next_factory_identity();
    if(!id)return context_failure(Status::LimitExceeded,budget);
    try{
        // Allocation of the control block is a separate allocator cost,
        // not included in the logical requested-object charge.
        std::shared_ptr<FactoryContext> next(new FactoryContext(id,context));
        out.swap(next);return Status::Ok;
    }catch(const std::bad_alloc&){return context_failure(Status::NoMemory,budget);}
     catch(...){return context_failure(Status::Error,budget);}
}
FactoryEpoch FactoryContext::epoch() const noexcept {
    return {id_,active_.load(std::memory_order_acquire)?std::uint64_t{1}:std::uint64_t{2}};
}
FactoryState FactoryContext::state() const noexcept {
    return active_.load(std::memory_order_acquire)?FactoryState::Active:FactoryState::Retired;
}
Status FactoryContext::retire() noexcept {
    active_.store(false,std::memory_order_release);return Status::Ok;
}
Status FactoryContext::admit(FactoryEpoch expected,BindingContext& out) const noexcept {
    // This acquire is the admission linearization point. A call admitted
    // before retirement may finish; later admission cannot reopen the epoch.
    if(expected.context!=id_ || expected.generation!=1 ||
       !active_.load(std::memory_order_acquire))return Status::Precondition;
    out=context_;return Status::Ok;
}

struct FullBindingContext::State {
    std::shared_ptr<FactoryContext> factory;
    FactoryEpoch epoch;
    std::shared_ptr<const TypeParser> parser;
    TypeParseOptions options;
    State(std::shared_ptr<FactoryContext> f,FactoryEpoch e,std::shared_ptr<const TypeParser> p,
          const TypeParseOptions& o):factory(std::move(f)),epoch(e),parser(std::move(p)),options(o) {}
};
Status FullBindingContext::create(std::shared_ptr<FactoryContext> factory,std::shared_ptr<const TypeParser> parser,
        const TypeParseOptions& options,OperationBudget& budget,FullBindingContext& out) noexcept {
    if(!factory || !parser)return context_failure(Status::InvalidArgument,budget);
    const auto epoch=factory->epoch();BindingContext admitted{};
    auto status=factory->admit(epoch,admitted);
    if(status!=Status::Ok)return context_failure(status,budget);
    OperationBudget::LimitScope scope(budget,admitted.limits);
    status=parser->validate_configuration(options,budget);
    if(status!=Status::Ok)return status;
    // Charge logical immutable options storage before allocating, using
    // both the caller's remaining allowance and the admitted factory cap.
    const auto count=options.include_roots.size();
    if(count>(std::numeric_limits<std::size_t>::max)()/sizeof(std::string))
        return context_failure(Status::LimitExceeded,budget);
    status=budget.charge(1,1,sizeof(State));
    if(status==Status::Ok)status=budget.charge(count,count,count*sizeof(std::string));
    if(status!=Status::Ok)return context_failure(status,budget);
    for(const auto& path:options.include_roots){
        status=budget.charge(path.size(),0,path.size());
        if(status!=Status::Ok)return context_failure(status,budget);
    }
    try{
        auto next=std::make_shared<const State>(std::move(factory),epoch,std::move(parser),options);
        out.state_.swap(next);return Status::Ok;
    }catch(const std::bad_alloc&){return context_failure(Status::NoMemory,budget);}
     catch(...){return context_failure(Status::Error,budget);}
}
Status FullBindingContext::admit(BindingContext& admitted,OperationBudget& budget,ParseFailure* failure) const noexcept {
    if(!state_)return context_failure(Status::Precondition,budget,failure);
    const auto status=state_->factory->admit(state_->epoch,admitted);
    return status==Status::Ok?status:context_failure(status,budget,failure);
}
Status FullBindingContext::load_uri(std::string_view uri,OperationBudget& budget,ParsedTypeDocument& out,
                                   ParseFailure* failure) const noexcept {
    BindingContext admitted{};
    auto status=admit(admitted,budget,failure);
    if(status!=Status::Ok)return status;
    OperationBudget::LimitScope scope(budget,admitted.limits);
    status=budget.charge(1,1,0);
    if(status!=Status::Ok)return context_failure(status,budget,failure);
    return state_->parser->load_uri(uri,state_->options,budget,out,failure);
}
Status FullBindingContext::load_document(const ParserSourceText& source,OperationBudget& budget,ParsedTypeDocument& out,
                                        ParseFailure* failure) const noexcept {
    BindingContext admitted{};
    auto status=admit(admitted,budget,failure);
    if(status!=Status::Ok)return status;
    OperationBudget::LimitScope scope(budget,admitted.limits);
    status=budget.charge(1,1,0);
    if(status!=Status::Ok)return context_failure(status,budget,failure);
    return state_->parser->load_document(source,state_->options,budget,out,failure);
}
Status FullBindingContext::create_data(const TypeRef& type,OperationBudget& budget,
                                       BindingDataReference& out) const noexcept {
    BindingContext admitted{};
    auto status=admit(admitted,budget,nullptr);
    if(status!=Status::Ok)return status;
    OperationBudget::LimitScope scope(budget,admitted.limits);
    status=budget.charge(1,1,0);
    if(status==Status::Ok)status=BindingDataReference::create(type,admitted.data_limits,budget,out);
    return status==Status::Ok?status:context_failure(status,budget);
}
} // namespace dds::xtypes::detail
