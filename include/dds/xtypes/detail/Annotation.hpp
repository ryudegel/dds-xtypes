// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "TypeArena.hpp"
#include "NameValidation.hpp"
#include <array>

namespace dds::xtypes::detail {
struct AnnotationArgument { std::size_t index; AnnotationValue value; };
// Already lexically resolved identifier (no leading escape marker or scope).
struct NamedAnnotationArgument { std::string name; AnnotationValue value; };
// Omitted arguments differ between the normative XTypes 1.3 and IDL 4.2
// application rules. The frontend must select the source profile explicitly.
enum class AnnotationOmissionPolicy { XTypes13, Idl42 };
struct AnnotationLimits {
    std::size_t parameters = 1024;
    std::size_t value_bytes = 1024 * 1024;
    std::size_t steps = 1000000;
};

// Immutable-by-interface declaration sharing an existing frozen data arena.
// Parameter indices are declaration order; source helpers accept normalized
// member names. The frontend still resolves lexical tokens and annotation scope.
// No attachment, annotation inheritance or TypeObject projection yet.
class AnnotationDeclaration final : private AnnotationConstant {
public:
    AnnotationDeclaration(TypeArena::Ref arena, std::string name,
                          const std::vector<AnnotationParameter>& parameters,
                          AnnotationLimits limits = {})
        : arena_(std::move(arena)), name_(std::move(name)), limits_(limits) {
        initialize(parameters);
    }
    // Arena-backed path: the immutable node, not this adapter, owns the schema.
    AnnotationDeclaration(TypeArena::Ref arena,NodeId node,AnnotationLimits limits={})
        :arena_(std::move(arena)),limits_(limits),node_(node) {
        if (!arena_ || !std::holds_alternative<AnnotationSpec>(arena_->at(node)))
            throw std::invalid_argument("annotation type node");
        initialize(parameters());
    }
    // Cumulative sidecar publication; retain the declaration-local cap.
    AnnotationDeclaration(TypeArena::Ref arena,NodeId node,AnnotationLimits limits,std::size_t& shared)
        :arena_(std::move(arena)),limits_(limits),node_(node) {
        if (!arena_ || !std::holds_alternative<AnnotationSpec>(arena_->at(node)))
            throw std::invalid_argument("annotation type node");
        initialize(parameters(),&shared);
    }
    AnnotationDeclaration(const AnnotationDeclaration&) = delete;
    AnnotationDeclaration& operator=(const AnnotationDeclaration&) = delete;
    AnnotationDeclaration(AnnotationDeclaration&&) = delete;
    AnnotationDeclaration& operator=(AnnotationDeclaration&&) = delete;
    const TypeArena::Ref& arena() const noexcept { return arena_; }
    const std::string& name() const noexcept { return node_?std::get<AnnotationSpec>(arena_->at(*node_)).name:name_; }
    const std::vector<AnnotationParameter>& parameters() const noexcept {
        return node_?std::get<AnnotationSpec>(arena_->at(*node_)).parameters:parameters_;
    }
    std::optional<NodeId> annotation_node() const noexcept {return node_;}
    // Return a complete independent value vector; omitted arguments use defaults.
    // Repeated applications are independent; duplicate arguments are errors.
    std::vector<AnnotationValue> apply(const std::vector<AnnotationArgument>& arguments,
        AnnotationOmissionPolicy policy = AnnotationOmissionPolicy::XTypes13) const {
        auto steps=limits_.steps;
        return apply_indexed(arguments,policy,steps);
    }
    std::vector<AnnotationValue> apply_with_budget(const std::vector<AnnotationArgument>& arguments,
            std::size_t& shared,AnnotationOmissionPolicy policy=AnnotationOmissionPolicy::XTypes13) const {
        auto local=limits_.steps;
        return with_validation_step_limit(local,&shared,[&](std::size_t& steps){
            return apply_indexed(arguments,policy,steps);
        });
    }
private:
    std::vector<AnnotationValue> apply_indexed(const std::vector<AnnotationArgument>& arguments,
            AnnotationOmissionPolicy policy,std::size_t& steps) const {
        validate_policy(policy);
        if (arguments.size()>parameters().size()) throw std::invalid_argument("annotation argument count");
        std::vector<const AnnotationValue*> selected(parameters().size(),nullptr);
        for (const auto& a : arguments) {
            debit_validation_steps(steps,1);
            if (a.index>=selected.size() || selected[a.index]) throw std::invalid_argument("annotation argument index");
            selected[a.index]=&a.value;
        }
        return finish_apply(selected,policy,steps);
    }
public:
    // Validate replacement and aggregate byte limits before cloning any values.
    // All selected parameters are explicit in an already resolved application.
    std::vector<AnnotationValue> replace_parameter_value(const std::vector<AnnotationValue>& current,
            std::size_t index,const AnnotationValue& value) const {
        if (current.size()!=parameters().size() || index>=current.size())
            throw std::invalid_argument("annotation replacement index/count");
        auto steps=limits_.steps;
        std::vector<const AnnotationValue*> selected;
        selected.reserve(current.size());
        for (std::size_t i=0;i<current.size();++i) selected.push_back(i==index?&value:&current[i]);
        return finish_apply(selected,AnnotationOmissionPolicy::XTypes13,steps);
    }
    // Explicit named-argument source form. XTypes 1.3 permits case-insensitive
    // references; IDL 4.2 requires consistent spelling of a definition.
    std::vector<AnnotationValue> apply_named(const std::vector<NamedAnnotationArgument>& arguments,
        AnnotationOmissionPolicy policy=AnnotationOmissionPolicy::XTypes13) const {
        validate_policy(policy);
        if (arguments.size()>parameters().size() ||
            (arguments.empty() && policy==AnnotationOmissionPolicy::Idl42))
            throw std::invalid_argument("annotation named argument count");
        auto steps=limits_.steps;
        std::vector<const AnnotationValue*> selected(parameters().size(),nullptr);
        for (const auto& arg : arguments) {
            debit_validation_steps(steps,1);
            if (!valid_complete_name(arg.name)) throw std::invalid_argument("annotation argument name");
            std::size_t i=0;
            for (;i<parameters().size();++i) {
                debit_validation_steps(steps,1);
                if (ascii_iequals(parameters()[i].name,arg.name)) break;
            }
            if (i==parameters().size() || selected[i] ||
                (policy==AnnotationOmissionPolicy::Idl42 && parameters()[i].name!=arg.name))
                throw std::invalid_argument("unknown, duplicate or inconsistently spelled annotation argument");
            selected[i]=&arg.value;
        }
        return finish_apply(selected,policy,steps);
    }
    // Bare and positional source forms are separate from already-resolved
    // indexed application, whose empty vector may represent explicit defaults.
    std::vector<AnnotationValue> apply_bare(
        AnnotationOmissionPolicy policy=AnnotationOmissionPolicy::XTypes13) const {
        validate_policy(policy);
        if (policy==AnnotationOmissionPolicy::Idl42 &&
            (parameters().size()>1 || (parameters().size()==1 && !parameters()[0].default_value)))
            throw std::invalid_argument("invalid bare IDL annotation");
        return apply({},policy);
    }
    std::vector<AnnotationValue> apply_positional(const AnnotationValue& value,
        AnnotationOmissionPolicy policy=AnnotationOmissionPolicy::XTypes13) const {
        validate_policy(policy);
        if (parameters().size()!=1) throw std::invalid_argument("positional annotation requires one member");
        auto steps=limits_.steps;
        debit_validation_steps(steps,1);
        std::vector<const AnnotationValue*> selected{&value};
        return finish_apply(selected,policy,steps);
    }
private:
    void initialize(const std::vector<AnnotationParameter>& parameters,std::size_t* shared=nullptr) {
        if (!arena_ || !valid_complete_name(name())) throw std::invalid_argument("annotation declaration");
        if (parameters.size() > limits_.parameters) throw std::length_error("annotation parameter budget");
        auto local=limits_.steps;
        with_validation_step_limit(local,shared,[&](std::size_t& steps){initialize_checked(parameters,steps);});
    }
    void initialize_checked(const std::vector<AnnotationParameter>& parameters,std::size_t& steps) {
        auto bytes = limits_.value_bytes;
        std::unordered_set<std::string> names;
        std::unordered_set<std::uint32_t> member_ids;
        if (!node_) parameters_.reserve(parameters.size());
        resolved_.reserve(parameters.size());
        defaults_.reserve(parameters.size());
        for (const auto& p : parameters) {
            debit_validation_steps(steps,1);
            if (!valid_complete_name(p.name) || !names.insert(ascii_fold(p.name)).second)
                throw std::invalid_argument("annotation parameter name");
            if (p.member_id && (!valid_member_id(*p.member_id,MemberIdRange::StrictV13) ||
                    !member_ids.insert(*p.member_id).second))
                throw std::invalid_argument("annotation parameter member ID");
            const auto id=resolve_constant_type(*arena_,p.type,steps);
            const auto& type=arena_->at(id);
            const bool representation=representation_mask_parameter(name(),parameters.size(),p.name,type);
            if (representation && p.default_value) throw std::invalid_argument("fixed representation mask annotation signature");
            auto implicit=parameter_default(type,representation,steps);
            const auto& value=p.default_value?*p.default_value:implicit;
            charge_value(value,bytes);
            AnnotationConstant::validate_parameter(type,representation,value,steps);
            resolved_.push_back(id);
            defaults_.push_back(clone_annotation_value(value));
            if (!node_) parameters_.push_back(p);
        }
    }
    static void validate_policy(AnnotationOmissionPolicy policy) {
        if (policy != AnnotationOmissionPolicy::XTypes13 && policy != AnnotationOmissionPolicy::Idl42)
            throw std::invalid_argument("annotation omission policy");
    }
    std::vector<AnnotationValue> finish_apply(std::vector<const AnnotationValue*>& selected,
        AnnotationOmissionPolicy policy,std::size_t& steps) const {
        auto bytes=limits_.value_bytes;
        for (std::size_t i=0;i<selected.size();++i) {
            debit_validation_steps(steps,1);
            const bool supplied=selected[i]!=nullptr;
            if (!supplied) {
                if (policy == AnnotationOmissionPolicy::Idl42 && !parameters()[i].default_value)
                    throw std::invalid_argument("missing required IDL annotation argument");
                selected[i]=&defaults_[i];
            }
            charge_value(*selected[i],bytes);
            if (supplied) AnnotationConstant::validate_parameter(arena_->at(resolved_[i]),is_representation_mask(i),*selected[i],steps);
        }
        std::vector<AnnotationValue> result;
        result.reserve(selected.size());
        for (const auto* v : selected) result.push_back(clone_annotation_value(*v));
        return result;
    }
public:
    bool is_representation_mask(std::size_t index) const {
        const auto& p=parameters().at(index);
        return representation_mask_parameter(name(),parameters().size(),p.name,arena_->at(resolved_.at(index)));
    }
    // Parameter-aware validation is separate from ordinary data constants.
    void validate_argument(std::size_t index,const AnnotationValue& value,std::size_t& bytes,std::size_t& steps) const {
        charge_value(value,bytes);
        AnnotationConstant::validate_parameter(arena_->at(resolved_.at(index)),is_representation_mask(index),value,steps);
    }
    // Reuse exact-typed constant validation for resolved member defaults.
    static void validate_constant(const TypeArena& arena, NodeId id,
                                  const AnnotationValue& value,
                                  std::size_t& bytes, std::size_t& steps) {
        charge_value(value,bytes);
        validate(arena.at(resolve_constant_type(arena,id,steps)),value,steps);
    }
    static AnnotationValue scalar_type_default(const TypeArena& arena, NodeId id,
                                                std::size_t steps) {
        return scalar_type_default_with_budget(arena,id,steps);
    }
    // Share a caller's remaining budget across composed metadata queries.
    static AnnotationValue scalar_type_default_with_budget(const TypeArena& arena, NodeId id,
                                                            std::size_t& steps) {
        const auto resolved=resolve_constant_type(arena,id,steps);
        return implicit_default(arena.at(resolved),steps);
    }
private:
    static NodeId resolve_constant_type(const TypeArena& arena, NodeId id, std::size_t& steps) {
        return resolve_alias_node(id,[&](NodeId node)->const TypeSpec& {return arena.at(node);},steps);
    }
    TypeArena::Ref arena_;
    std::string name_;
    std::vector<AnnotationParameter> parameters_;
    AnnotationLimits limits_;
    std::optional<NodeId> node_;
    std::vector<NodeId> resolved_;
    std::vector<AnnotationValue> defaults_;
};
} // namespace dds::xtypes::detail
