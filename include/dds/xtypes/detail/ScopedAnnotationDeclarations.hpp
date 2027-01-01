// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "ScopeArena.hpp"
#include "AnnotationAttachments.hpp"
#include <algorithm>
#include <cstring>

namespace dds::xtypes::detail {
// Bind lexical annotation symbols to the canonical immutable arena node.
// Temporary resolved declarations may validate subsequent occurrences, but
// a published source catalog never owns a second authoritative schema.
class ScopedAnnotationDeclarations final {
public:
    using Ref = std::shared_ptr<const ScopedAnnotationDeclarations>;
    using Declaration = std::shared_ptr<const AnnotationDeclaration>;
    const ScopedTypeModel::Ref& types() const noexcept { return types_; }
    const Declaration& at(const SourceAnnotationRef& ref) const {
        return entries_.at(types_->local_annotation_id(ref));
    }
    const Declaration& lookup(ScopeSymbolId scope, std::string_view name,
        AnnotationNameCase spelling = AnnotationNameCase::Insensitive) const {
        return at(types_->lookup_annotation(scope, name, spelling));
    }
    // Strict source composition: applications refer to the canonical bound
    // declaration object, not a same-name copy or a foreign declaration.
    void validate_applications(const AnnotationAttachments::Ref& custom,
        std::size_t steps = 1000000) const {
        if (!custom) return;
        if (custom->arena().get() != types_->arena_ref().get())
            throw std::invalid_argument("scoped annotation attachment arena mismatch");
        std::unordered_set<const AnnotationDeclaration*> canonical;
        for (const auto& entry : entries_) {
            debit(steps);
            canonical.insert(entry.second.get());
        }
        custom->visit_applications([&](AnnotationSite, const AppliedAnnotation& applied) {
            debit(steps);
            if (!canonical.count(applied.declaration.get()))
                throw std::invalid_argument("unbound source annotation application");
        });
    }
private:
    friend class ScopedAnnotationDeclarationBuilder;
    using Entries = std::map<ScopeSymbolId, Declaration>;
    static void debit(std::size_t& steps) {
        if (!steps) throw std::length_error("scoped annotation work budget");
        --steps;
    }
    ScopedAnnotationDeclarations(ScopedTypeModel::Ref types, Entries entries)
        : types_(std::move(types)), entries_(std::move(entries)) {}
    const ScopedTypeModel::Ref types_;
    const Entries entries_;
};
class ScopedAnnotationDeclarationBuilder final {
public:
    explicit ScopedAnnotationDeclarationBuilder(ScopedTypeModel::Ref types,
        std::size_t max_entries = 100000, std::size_t steps = 1000000)
        : types_(std::move(types)), max_entries_(max_entries), steps_(steps) {
        if (!types_) throw std::invalid_argument("null scoped annotation types");
    }
    ScopedAnnotationDeclarationBuilder(const ScopedAnnotationDeclarationBuilder&) = delete;
    ScopedAnnotationDeclarationBuilder& operator=(const ScopedAnnotationDeclarationBuilder&) = delete;
    // Repeated bindings of the same lexical symbol are accepted only for
    // consistent resolved parameter declarations. Retain the first object.
    // Parser-level body declarations and lexical redefinition are separate.
    ScopedAnnotationDeclarations::Declaration bind(const SourceAnnotationRef& ref,
        ScopedAnnotationDeclarations::Declaration declaration) {
        return bind_occurrence(ref, 0, std::move(declaration));
    }
    ScopedAnnotationDeclarations::Declaration bind_definition(const SourceAnnotationDefinitionRef& definition,
        ScopedAnnotationDeclarations::Declaration declaration) {
        return bind_occurrence(definition.annotation(), definition.ordinal(), std::move(declaration));
    }
    // Create the first source declaration view directly from its arena node.
    // Repeated lexical occurrences still require bind_definition evidence.
    ScopedAnnotationDeclarations::Declaration bind_canonical(const SourceAnnotationRef& ref) {
        const auto node=types_->annotation_node(ref);
        if (!node) throw std::invalid_argument("source annotation has no canonical node");
        const auto found=entries_.find(types_->local_annotation_id(ref));
        if (found!=entries_.end()) return found->second.declaration;
        return bind(ref,std::make_shared<const AnnotationDeclaration>(types_->arena_ref(),*node));
    }
    ScopedAnnotationDeclarations::Ref freeze() const {
        if (entries_.size() != types_->scopes().annotation_count())
            throw std::logic_error("unbound source annotation declaration");
        ScopedAnnotationDeclarations::Entries snapshot;
        for (const auto& entry : entries_) {
            if (entry.second.checked != types_->scopes().annotation_definition_count(entry.first))
                throw std::logic_error("unchecked source annotation definition");
            snapshot.emplace(entry.first, entry.second.declaration);
        }
        return ScopedAnnotationDeclarations::Ref(new ScopedAnnotationDeclarations(types_, std::move(snapshot)));
    }
private:
    struct Binding { ScopedAnnotationDeclarations::Declaration declaration; std::size_t checked; };
    ScopedAnnotationDeclarations::Declaration bind_occurrence(const SourceAnnotationRef& ref, std::size_t ordinal,
        ScopedAnnotationDeclarations::Declaration declaration) {
        const auto id = types_->local_annotation_id(ref);
        if (ordinal >= types_->scopes().annotation_definition_count(id))
            throw std::invalid_argument("annotation definition outside model snapshot");
        if (!declaration || declaration->arena().get() != types_->arena_ref().get() ||
            declaration->name() != source_model_name(types_->qualified_annotation_name(ref)))
            throw std::invalid_argument("source annotation declaration mismatch");
        auto remaining = steps_;
        debit(remaining);
        const auto found = entries_.find(id);
        if (found != entries_.end()) {
            auto& binding = found->second;
            if (ordinal > binding.checked) throw std::logic_error("annotation definition order");
            if (!consistent(*binding.declaration, *declaration, remaining))
                throw std::invalid_argument("inconsistent annotation redefinition");
            if (ordinal == binding.checked) ++binding.checked;
            return binding.declaration;
        }
        if (ordinal != 0) throw std::logic_error("annotation definition order");
        // Never accept a competing schema as the first canonical binding.
        // Later occurrences are temporary validation inputs, not retained schemas.
        const auto node=types_->annotation_node(ref);
        if (!node || declaration->annotation_node()!=node)
            throw std::invalid_argument("source annotation canonical node required");
        if (entries_.size() >= max_entries_) throw std::length_error("scoped annotation entry budget");
        return entries_.emplace(id, Binding{std::move(declaration), 1}).first->second.declaration;
    }
    static void debit(std::size_t& steps) { ScopedAnnotationDeclarations::debit(steps); }
    template<class Read>
    static bool same_constant_type(NodeId lhs, NodeId rhs, Read read,std::size_t& steps) {
        lhs = resolve_alias_node(lhs, read, steps);
        rhs = resolve_alias_node(rhs, read, steps);
        if (lhs == rhs) return true;
        const auto& a = read(lhs);
        const auto& b = read(rhs);
        if (const auto* p = std::get_if<PrimitiveSpec>(&a)) {
            const auto* q = std::get_if<PrimitiveSpec>(&b);
            return q && p->kind == q->kind;
        }
        if (const auto* p = std::get_if<StringSpec>(&a)) {
            const auto* q = std::get_if<StringSpec>(&b);
            return q && p->kind == q->kind && p->bound == q->bound;
        }
        // Distinct named enumeration nodes are not the same source type.
        return false;
    }
    // Local equality for resolved declaration constants, not wire identity.
    // Preserve NaN payload/sign (equal representations compare equal), while
    // both signed zeros are numerically equal at all three floating widths.
    // Explicit-vs-omitted default provenance remains significant.
    static bool same_default(const std::optional<AnnotationValue>& a,
                             const std::optional<AnnotationValue>& b) {
        if (a.has_value() != b.has_value()) return false;
        if (!a) return true;
        if (a->index() != b->index()) return false;
        return std::visit([&](const auto& x) {
            using T = std::decay_t<decltype(x)>;
            const auto& y = std::get<T>(*b);
            if constexpr (std::is_floating_point_v<T>) {
                return std::memcmp(&x, &y, sizeof(T)) == 0 || x == y;
            } else if constexpr (std::is_same_v<T, std::array<std::uint8_t,16>>) {
                const auto zero = [](const T& bits) {
                    return (bits[0] & 0x7fu) == 0 &&
                        std::all_of(bits.begin()+1, bits.end(), [](auto c){ return c == 0; });
                };
                return x == y || (zero(x) && zero(y));
            } else return x == y;
        }, *a);
    }
    bool consistent(const AnnotationDeclaration& a, const AnnotationDeclaration& b,
        std::size_t& steps) const {
        return consistent_parameters(a.parameters(),b.parameters(),[&](NodeId id)->const TypeSpec&{
            return types_->arena().at(id);
        },steps);
    }
public:
    // 기존 freeze 후 비교와 IDL의 freeze 전 재정의 비교가 동일한 타입/값 계약을 사용한다.
    // read는 같은 authoritative arena를 읽으며 두 번째 schema를 만들지 않는다.
    template<class Read>
    static bool consistent_parameters(const std::vector<AnnotationParameter>& lhs,
            const std::vector<AnnotationParameter>& rhs,Read read,std::size_t& steps) {
        if (lhs.size() != rhs.size()) return false;
        for (std::size_t i = 0; i < lhs.size(); ++i) {
            debit(steps);
            if (lhs[i].name != rhs[i].name || lhs[i].member_id != rhs[i].member_id ||
                !same_constant_type(lhs[i].type, rhs[i].type,read,steps)) return false;
            // 가변 길이 default 비교는 실제 바이트 수에 비례한다.
            if(lhs[i].default_value){
                const auto& value=*lhs[i].default_value;
                const auto bytes=std::visit([](const auto& v)->std::size_t{
                    using V=std::decay_t<decltype(v)>;
                    if constexpr(std::is_same_v<V,std::string> || std::is_same_v<V,std::u16string>)
                        return v.size();
                    else return 1;
                },value);
                if(bytes>steps)throw std::length_error("annotation redefinition value comparison budget");
                steps-=bytes;
            }
            if(!same_default(lhs[i].default_value, rhs[i].default_value))return false;
        }
        return true;
    }
private:
    const ScopedTypeModel::Ref types_;
    const std::size_t max_entries_, steps_;
    std::map<ScopeSymbolId, Binding> entries_;
};
} // namespace dds::xtypes::detail
