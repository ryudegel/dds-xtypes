// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <dds/xtypes/detail/IntegerExpression.hpp>
#include <dds/xtypes/detail/ScopeRegistry.hpp>
#include <dds/xtypes/detail/TypeParser.hpp>

namespace dds::xtypes::frontend::xml_detail {
// Source-session state only: constants participate in the existing lexical
// namespace and are evaluated before a declaration is published. Values
// never become TypeArena nodes. The enclosing XML session must be discarded
// on a failed parse; introduced-name guards belong to that same session.
class ScopedIntegerConstants {
    detail::ScopeRegistry& scope_;
    std::map<detail::ScopeSymbolId,detail::IntegerValue> values_;
    std::size_t steps_;
    detail::OperationBudget* budget_=nullptr;
    std::size_t syntax_depth_=64;

public:
    explicit ScopedIntegerConstants(detail::ScopeRegistry& scope,std::size_t steps=4000000):scope_(scope),steps_(steps) {}
    ScopedIntegerConstants(detail::ScopeRegistry& scope,std::size_t steps,detail::OperationBudget& budget,std::size_t syntax_depth)
        :scope_(scope),steps_(steps),budget_(&budget),syntax_depth_(syntax_depth) {}
    ScopedIntegerConstants(const ScopedIntegerConstants&)=delete;
    ScopedIntegerConstants& operator=(const ScopedIntegerConstants&)=delete;
    detail::IntegerValue evaluate(detail::ScopeSymbolId owner,std::string_view text,unsigned bits=64) {
        const auto run=[&](std::size_t& steps){
            return detail::IntegerExpression(text,bits,steps,budget_,syntax_depth_).evaluate([&](std::string_view name){
                if(budget_)detail::debit_validation_steps(steps,detail::binary_lookup_steps(values_.size()));
                const auto id=budget_?scope_.resolve(owner,name,steps):scope_.resolve(owner,name);
                const auto it=values_.find(id);
                if(it==values_.end())throw std::invalid_argument("name is not an evaluated integer constant");
                return it->second;
            });
        };
        if(!budget_)return run(steps_);
        detail::ParserSemanticWork work(*budget_);
        return detail::with_validation_step_limit(steps_,&work.remaining(),run);
    }
    void declare(detail::ScopeSymbolId owner,std::string_view name,detail::Kind kind,std::string_view text) {
        const auto value=evaluate(owner,text,detail::integer_expression_width(kind));detail::validate_integer_constant(kind,value);
        const auto prospective=scope_.size();
        const auto inserted=values_.emplace(prospective,value);
        if(!inserted.second)throw std::logic_error("constant symbol collision");
        try {
            // Constant declarations always append one symbol; the registry
            // rejects duplicates, type-name collisions and wrong case.
            (void)scope_.declare(owner,name,detail::ScopeSymbolKind::Constant);
        } catch (...) {values_.erase(inserted.first);throw;}
    }
};
} // namespace dds::xtypes::frontend::xml_detail
