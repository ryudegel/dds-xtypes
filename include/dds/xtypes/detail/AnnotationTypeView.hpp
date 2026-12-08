#pragma once
#include "Annotation.hpp"

namespace dds::xtypes::detail {
// Native owning view of the existing immutable annotation declaration.
// Parameter nodes are data types in its arena, not annotation type nodes.
// MemberId, public DynamicType/TypeRef integration and lexical defaults
// remain separate mapping work; declaration indices are not MemberIds.
class AnnotationMemberView final {
public:
    std::string get_name() const {return parameter().name;}
    std::size_t get_index() const noexcept {return index_;}
    TypeArena::Ref arena() const noexcept {return declaration_->arena();}
    NodeId type_node() const noexcept {return parameter().type;}
    std::optional<AnnotationValue> explicit_default() const {
        const auto& value=parameter().default_value;
        if (!value) return {};
        return clone_annotation_value(*value);
    }
    AnnotationValue default_value(std::size_t steps=1000000) const {
        const auto& p=parameter();
        return p.default_value?clone_annotation_value(*p.default_value):
            AnnotationDeclaration::scalar_type_default(*declaration_->arena(),p.type,steps);
    }
private:
    friend class AnnotationTypeView;
    AnnotationMemberView(std::shared_ptr<const AnnotationDeclaration> declaration,std::size_t index)
        :declaration_(std::move(declaration)),index_(index) {}
    const AnnotationParameter& parameter() const noexcept {return declaration_->parameters()[index_];}
    std::shared_ptr<const AnnotationDeclaration> declaration_;
    std::size_t index_;
};
class AnnotationTypeView final {
public:
    using Declaration=std::shared_ptr<const AnnotationDeclaration>;
    explicit AnnotationTypeView(Declaration declaration):declaration_(std::move(declaration)) {
        if (!declaration_) throw std::invalid_argument("nil annotation declaration");
    }
    Kind get_kind() const noexcept {return Kind::Annotation;}
    std::string get_name() const {return declaration_->name();}
    std::size_t get_member_count() const noexcept {return declaration_->parameters().size();}
    Declaration declaration() const noexcept {return declaration_;}
    std::optional<AnnotationMemberView> get_member_by_index(std::size_t index) const {
        if (index>=get_member_count()) return {};
        return AnnotationMemberView(declaration_,index);
    }
    std::optional<AnnotationMemberView> get_member_by_name(std::string_view name,std::size_t steps=1000000) const {
        const auto& parameters=declaration_->parameters();
        for (std::size_t i=0;i<parameters.size();++i) {
            if (!steps) throw std::length_error("annotation member lookup budget");
            --steps;
            if (parameters[i].name==name) return AnnotationMemberView(declaration_,i);
        }
        return {};
    }
private:
    Declaration declaration_;
};
// Same-arena native editor. The current declaration is the only authoritative
// snapshot. Validate a new immutable declaration before committing each edit.
// Cross-arena import/public Descriptor adapters are not implemented here.
class AnnotationTypeBuilder final {
public:
    using Declaration=AnnotationTypeView::Declaration;
    AnnotationTypeBuilder(TypeArena::Ref arena,std::string name,AnnotationLimits limits={})
        :limits_(limits),current_(std::make_shared<const AnnotationDeclaration>(std::move(arena),
            std::move(name),std::vector<AnnotationParameter>{},limits_)) {}
    explicit AnnotationTypeBuilder(const AnnotationTypeView& source,AnnotationLimits limits={})
        :limits_(limits),current_(std::make_shared<const AnnotationDeclaration>(source.declaration()->arena(),
            source.get_name(),source.declaration()->parameters(),limits_)) {}
    AnnotationTypeView build() const {return AnnotationTypeView(current_);}
    void add_member(const TypeArena::Ref& arena,const AnnotationParameter& parameter,std::size_t index) {
        if (arena!=current_->arena()) throw std::invalid_argument("annotation parameter arena mismatch");
        const auto& old=current_->parameters();
        if (old.size()>=limits_.parameters) throw std::length_error("annotation parameter budget");
        if (!valid_complete_name(parameter.name)) throw std::invalid_argument("annotation parameter name");
        validate_explicit(parameter.type,parameter.default_value);
        index=(std::min)(index,old.size());
        std::vector<AnnotationParameter> next;next.reserve(old.size()+1);
        for (std::size_t i=0;i<=old.size();++i) {
            if (i==index) append(next,parameter);
            if (i<old.size()) append(next,old[i]);
        }
        publish(next);
    }
    void set_member_default(std::size_t index,const std::optional<AnnotationValue>& value) {
        const auto& old=current_->parameters();
        validate_explicit(old.at(index).type,value);
        std::vector<AnnotationParameter> next;next.reserve(old.size());
        for (std::size_t i=0;i<old.size();++i) {
            if (i==index) append(next,old[i].name,old[i].type,value);
            else append(next,old[i]);
        }
        publish(next);
    }
private:
    // Reject an oversized or ill-typed incoming value before cloning it.
    void validate_explicit(NodeId node,const std::optional<AnnotationValue>& value) const {
        if (!value) return;
        auto bytes=limits_.value_bytes,steps=limits_.steps;
        AnnotationDeclaration::validate_constant(*current_->arena(),node,*value,bytes,steps);
    }
    static void append(std::vector<AnnotationParameter>& out,std::string_view name,NodeId node,
            const std::optional<AnnotationValue>& value) {
        AnnotationParameter p{std::string(name),node,{}};
        if (value) p.default_value.emplace(clone_annotation_value(*value));
        out.push_back(std::move(p));
    }
    static void append(std::vector<AnnotationParameter>& out,const AnnotationParameter& p) {
        append(out,p.name,p.type,p.default_value);
    }
    void publish(const std::vector<AnnotationParameter>& next) {
        auto candidate=std::make_shared<const AnnotationDeclaration>(current_->arena(),current_->name(),next,limits_);
        current_.swap(candidate);
    }
    AnnotationLimits limits_;
    Declaration current_;
};
} // namespace dds::xtypes::detail
