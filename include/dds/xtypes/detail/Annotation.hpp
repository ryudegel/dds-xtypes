#pragma once
#include "TypeArena.hpp"
#include "NameValidation.hpp"
#include <array>

namespace dds::xtypes::detail {
// Resolved constants, not IDL expressions or Annex B wire discriminants.
// Char8/16, Byte and unsigned integers use uint64_t; enum uses int64_t.
// Float128 is canonical MSB-first binary128 bits, not native long double.
using AnnotationValue = std::variant<bool, std::int64_t, std::uint64_t, float, double,
    std::array<std::uint8_t,16>, std::string, std::u16string>;
// Construct the held alternative directly, rather than copy-constructing a
// variant containing an allocating string. This also avoids a reproduced
// libstdc++ 14 variant-copy unwinding failure on std::bad_alloc.
inline AnnotationValue clone_annotation_value(const AnnotationValue& value) {
    return std::visit([](const auto& v) -> AnnotationValue {
        using T=std::decay_t<decltype(v)>;
        return AnnotationValue(std::in_place_type<T>,v);
    },value);
}
struct AnnotationParameter {
    std::string name;
    NodeId type;
    std::optional<AnnotationValue> default_value;
    // Native dynamic identity; absent for declarations with no known MemberId.
    // Annex B annotation parameters do not carry this field.
    std::optional<std::uint32_t> member_id={};
};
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
class AnnotationDeclaration final {
public:
    AnnotationDeclaration(TypeArena::Ref arena, std::string name,
                          const std::vector<AnnotationParameter>& parameters,
                          AnnotationLimits limits = {})
        : arena_(std::move(arena)), name_(std::move(name)), limits_(limits) {
        if (!arena_ || !valid_complete_name(name_)) throw std::invalid_argument("annotation declaration");
        if (parameters.size() > limits_.parameters) throw std::length_error("annotation parameter budget");
        auto steps = limits_.steps;
        auto bytes = limits_.value_bytes;
        std::unordered_set<std::string> names;
        std::unordered_set<std::uint32_t> member_ids;
        parameters_.reserve(parameters.size());
        resolved_.reserve(parameters.size());
        defaults_.reserve(parameters.size());
        for (const auto& p : parameters) {
            debit(steps,1);
            if (!valid_complete_name(p.name) || !names.insert(ascii_fold(p.name)).second)
                throw std::invalid_argument("annotation parameter name");
            if (p.member_id && (!valid_member_id(*p.member_id,MemberIdRange::StrictV13) ||
                    !member_ids.insert(*p.member_id).second))
                throw std::invalid_argument("annotation parameter member ID");
            const auto id=resolve_constant_type(*arena_,p.type,steps);
            const auto& type=arena_->at(id);
            auto implicit=implicit_default(type,steps);
            const auto& value=p.default_value?*p.default_value:implicit;
            charge_value(value,bytes);
            validate(type,value,steps);
            resolved_.push_back(id);
            defaults_.push_back(clone_annotation_value(value));
            AnnotationParameter parameter{p.name,p.type,{},p.member_id};
            if (p.default_value) parameter.default_value.emplace(clone_annotation_value(*p.default_value));
            parameters_.push_back(std::move(parameter));
        }
    }
    AnnotationDeclaration(const AnnotationDeclaration&) = delete;
    AnnotationDeclaration& operator=(const AnnotationDeclaration&) = delete;
    AnnotationDeclaration(AnnotationDeclaration&&) = delete;
    AnnotationDeclaration& operator=(AnnotationDeclaration&&) = delete;
    const TypeArena::Ref& arena() const noexcept { return arena_; }
    const std::string& name() const noexcept { return name_; }
    const std::vector<AnnotationParameter>& parameters() const noexcept { return parameters_; }
    // Return a complete independent value vector; omitted arguments use defaults.
    // Repeated applications are independent; duplicate arguments are errors.
    std::vector<AnnotationValue> apply(const std::vector<AnnotationArgument>& arguments,
        AnnotationOmissionPolicy policy = AnnotationOmissionPolicy::XTypes13) const {
        validate_policy(policy);
        if (arguments.size()>parameters_.size()) throw std::invalid_argument("annotation argument count");
        auto steps=limits_.steps;
        std::vector<const AnnotationValue*> selected(parameters_.size(),nullptr);
        for (const auto& a : arguments) {
            debit(steps,1);
            if (a.index>=selected.size() || selected[a.index]) throw std::invalid_argument("annotation argument index");
            selected[a.index]=&a.value;
        }
        return finish_apply(selected,policy,steps);
    }
    // Validate replacement and aggregate byte limits before cloning any values.
    // All selected parameters are explicit in an already resolved application.
    std::vector<AnnotationValue> replace_parameter_value(const std::vector<AnnotationValue>& current,
            std::size_t index,const AnnotationValue& value) const {
        if (current.size()!=parameters_.size() || index>=current.size())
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
        if (arguments.size()>parameters_.size() ||
            (arguments.empty() && policy==AnnotationOmissionPolicy::Idl42))
            throw std::invalid_argument("annotation named argument count");
        auto steps=limits_.steps;
        std::vector<const AnnotationValue*> selected(parameters_.size(),nullptr);
        for (const auto& arg : arguments) {
            debit(steps,1);
            if (!valid_complete_name(arg.name)) throw std::invalid_argument("annotation argument name");
            std::size_t i=0;
            for (;i<parameters_.size();++i) {
                debit(steps,1);
                if (ascii_iequals(parameters_[i].name,arg.name)) break;
            }
            if (i==parameters_.size() || selected[i] ||
                (policy==AnnotationOmissionPolicy::Idl42 && parameters_[i].name!=arg.name))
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
            (parameters_.size()>1 || (parameters_.size()==1 && !parameters_[0].default_value)))
            throw std::invalid_argument("invalid bare IDL annotation");
        return apply({},policy);
    }
    std::vector<AnnotationValue> apply_positional(const AnnotationValue& value,
        AnnotationOmissionPolicy policy=AnnotationOmissionPolicy::XTypes13) const {
        validate_policy(policy);
        if (parameters_.size()!=1) throw std::invalid_argument("positional annotation requires one member");
        auto steps=limits_.steps;
        debit(steps,1);
        std::vector<const AnnotationValue*> selected{&value};
        return finish_apply(selected,policy,steps);
    }
private:
    static void validate_policy(AnnotationOmissionPolicy policy) {
        if (policy != AnnotationOmissionPolicy::XTypes13 && policy != AnnotationOmissionPolicy::Idl42)
            throw std::invalid_argument("annotation omission policy");
    }
    std::vector<AnnotationValue> finish_apply(std::vector<const AnnotationValue*>& selected,
        AnnotationOmissionPolicy policy,std::size_t& steps) const {
        auto bytes=limits_.value_bytes;
        for (std::size_t i=0;i<selected.size();++i) {
            debit(steps,1);
            const bool supplied=selected[i]!=nullptr;
            if (!supplied) {
                if (policy == AnnotationOmissionPolicy::Idl42 && !parameters_[i].default_value)
                    throw std::invalid_argument("missing required IDL annotation argument");
                selected[i]=&defaults_[i];
            }
            charge_value(*selected[i],bytes);
            if (supplied) validate(arena_->at(resolved_[i]),*selected[i],steps);
        }
        std::vector<AnnotationValue> result;
        result.reserve(selected.size());
        for (const auto* v : selected) result.push_back(clone_annotation_value(*v));
        return result;
    }
public:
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
        for (;;) {
            debit(steps,1);
            const auto* alias=std::get_if<AliasSpec>(&arena.at(id));
            if (!alias) return id;
            id=alias->base;
        }
    }
    static void debit(std::size_t& remaining,std::size_t n) {
        if (n>remaining) throw std::length_error("annotation budget");
        remaining-=n;
    }
    static void charge_value(const AnnotationValue& v,std::size_t& bytes) {
        if (const auto* s=std::get_if<std::string>(&v)) debit(bytes,s->size());
        else if (const auto* w=std::get_if<std::u16string>(&v)) {
            if (w->size()>bytes/2) throw std::length_error("annotation value budget");
            debit(bytes,w->size()*2);
        } else debit(bytes,16); // conservative logical scalar charge
    }
    static bool signed_kind(Kind k) noexcept {
        return k==Kind::Int8 || k==Kind::Int16 || k==Kind::Int32 || k==Kind::Int64;
    }
    static AnnotationValue implicit_default(const TypeSpec& type,std::size_t& steps) {
        if (const auto* p=std::get_if<PrimitiveSpec>(&type)) {
            switch(p->kind) {
            case Kind::Boolean: return false;
            case Kind::Float32: return 0.0f;
            case Kind::Float64: return 0.0;
            case Kind::Float128: return std::array<std::uint8_t,16>{};
            default: return signed_kind(p->kind)?AnnotationValue{std::int64_t{0}}:AnnotationValue{std::uint64_t{0}};
            }
        }
        if (const auto* s=std::get_if<StringSpec>(&type))
            return s->kind==Kind::String8?AnnotationValue{std::string{}}:AnnotationValue{std::u16string{}};
        if (const auto* e=std::get_if<EnumSpec>(&type)) {
            debit(steps,e->literals.size());
            return std::int64_t(e->literals[default_literal_index(e->literals)].value);
        }
        throw std::invalid_argument("unsupported annotation parameter type");
    }
    static void validate(const TypeSpec& type,const AnnotationValue& v,std::size_t& steps) {
        bool ok=false;
        if (const auto* p=std::get_if<PrimitiveSpec>(&type)) {
            switch(p->kind) {
            case Kind::Boolean: ok=std::holds_alternative<bool>(v); break;
            case Kind::Float32: ok=std::holds_alternative<float>(v); break;
            case Kind::Float64: ok=std::holds_alternative<double>(v); break;
            case Kind::Float128: ok=std::holds_alternative<std::array<std::uint8_t,16>>(v); break;
            default:
                if (signed_kind(p->kind)) {
                    if (const auto* x=std::get_if<std::int64_t>(&v)) {
                        DiscriminatorDomain::primitive(p->kind).normalize(*x); ok=true;
                    }
                } else if (const auto* x=std::get_if<std::uint64_t>(&v)) {
                    DiscriminatorDomain::primitive(p->kind).normalize(*x); ok=true;
                }
            }
        } else if (const auto* s=std::get_if<StringSpec>(&type)) {
            // Local UTF-8 octet / UTF-16 code-unit bounds; validate encoded scalars.
            if (s->kind==Kind::String8) {
                if (const auto* x=std::get_if<std::string>(&v))
                    ok=(!s->bound || x->size()<=s->bound) && valid_utf8_no_nul(*x);
            } else if (const auto* x=std::get_if<std::u16string>(&v))
                ok=(!s->bound || x->size()<=s->bound) && valid_utf16_no_nul(*x);
        } else if (const auto* e=std::get_if<EnumSpec>(&type)) {
            if (const auto* x=std::get_if<std::int64_t>(&v)) {
                debit(steps,e->literals.size());
                for (const auto& l : e->literals) if (*x==l.value) { ok=true; break; }
            }
        }
        if (!ok) throw std::invalid_argument("annotation value type or range");
    }
    TypeArena::Ref arena_;
    std::string name_;
    std::vector<AnnotationParameter> parameters_;
    AnnotationLimits limits_;
    std::vector<NodeId> resolved_;
    std::vector<AnnotationValue> defaults_;
};
} // namespace dds::xtypes::detail
