#pragma once
#include "Annotation.hpp"
#include <map>

namespace dds::xtypes::detail {
// Native owning view of the existing immutable annotation declaration.
// Parameter nodes are data types in its arena, not annotation type nodes.
// Native dynamic MemberIds are independent of declaration indices. Unknown
// source IDs stay absent until explicitly assigned; public mapping is separate.
class AnnotationMemberView final {
public:
    std::string get_name() const {return parameter().name;}
    std::size_t get_index() const noexcept {return index_;}
    std::optional<std::uint32_t> get_id() const noexcept {return parameter().member_id;}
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
    std::optional<AnnotationMemberView> get_member(std::uint32_t id,std::size_t steps=1000000) const {
        if (!valid_member_id(id,MemberIdRange::StrictV13)) return {};
        const auto& parameters=declaration_->parameters();
        for (std::size_t i=0;i<parameters.size();++i) {
            if (!steps) throw std::length_error("annotation member lookup budget");
            --steps;
            if (parameters[i].member_id==id) return AnnotationMemberView(declaration_,i);
        }
        return {};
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
// Native editor. The current declaration is the only authoritative
// snapshot. Validate a new immutable declaration before committing each edit.
// Foreign parameter roots can be combined using the existing arena builder.
// Public Descriptor/TypeRef metadata adapters remain separate.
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
        const auto id=select_member_id(parameter.member_id);
        index=(std::min)(index,old.size());
        std::vector<AnnotationParameter> next;next.reserve(old.size()+1);
        for (std::size_t i=0;i<=old.size();++i) {
            if (i==index) append(next,parameter.name,parameter.type,parameter.default_value,id);
            if (i<old.size()) append(next,old[i]);
        }
        publish(next);
    }
    // Import only the constant-type closure needed by the annotation, not
    // unrelated nodes in either source arena. Every parameter in the result
    // belongs to the same newly frozen arena. Source NodeIds never cross it.
    // This is a plain declaration import, not a TypeRef metadata import.
    void import_member(const TypeArena::Ref& arena,const AnnotationParameter& parameter,
            std::size_t index,ArenaLimits arena_limits) {
        if (!arena) throw std::invalid_argument("nil annotation parameter arena");
        const auto& old=current_->parameters();
        if (old.size()>=limits_.parameters) throw std::length_error("annotation parameter budget");
        if (!valid_complete_name(parameter.name)) throw std::invalid_argument("annotation parameter name");
        auto steps=arena_limits.validation_steps;
        for (const auto& p:old) {
            charge_import(steps,1);
            if (ascii_iequals(p.name,parameter.name)) throw std::invalid_argument("duplicate annotation parameter name");
        }
        if (parameter.default_value) {
            auto bytes=limits_.value_bytes;
            AnnotationDeclaration::validate_constant(*arena,parameter.type,*parameter.default_value,bytes,steps);
        }
        const auto id=select_member_id(parameter.member_id);
        TypeArenaBuilder builder(arena_limits);
        ImportMap imported;
        auto items=arena_limits.metadata_items,bytes=arena_limits.name_bytes;
        index=(std::min)(index,old.size());
        std::vector<AnnotationParameter> next;next.reserve(old.size()+1);
        const auto add=[&](const TypeArena::Ref& source,const AnnotationParameter& p,std::optional<std::uint32_t> member_id) {
            const auto node=import_constant(builder,imported,source,p.type,steps,items,bytes);
            append(next,p.name,node,p.default_value,member_id);
        };
        for (std::size_t i=0;i<=old.size();++i) {
            if (i==index) add(arena,parameter,id);
            if (i<old.size()) add(current_->arena(),old[i],old[i].member_id);
        }
        auto candidate=std::make_shared<const AnnotationDeclaration>(builder.freeze(),current_->name(),next,limits_);
        current_.swap(candidate);
    }
    void set_member_default(std::size_t index,const std::optional<AnnotationValue>& value) {
        const auto& old=current_->parameters();
        validate_explicit(old.at(index).type,value);
        std::vector<AnnotationParameter> next;next.reserve(old.size());
        for (std::size_t i=0;i<old.size();++i) {
            if (i==index) append(next,old[i].name,old[i].type,value,old[i].member_id);
            else append(next,old[i]);
        }
        publish(next);
    }
    // Explicit native policy for ID-less source/TypeObject declarations. This
    // allocates new local identities; it does not recover original remote IDs.
    // Preserve every known ID; assign missing ones after the current maximum.
    void assign_missing_member_ids() {
        const auto& old=current_->parameters();
        auto steps=limits_.steps;std::optional<std::uint32_t> largest;bool missing=false;
        for (const auto& p:old) {
            charge_import(steps,1);
            if (!p.member_id) missing=true;
            else if (!largest || *p.member_id>*largest) largest=p.member_id;
        }
        if (!missing) return;
        std::vector<AnnotationParameter> next;next.reserve(old.size());
        for (const auto& p:old) {
            charge_import(steps,1);auto id=p.member_id;
            if (!id) {id=next_member_id(largest);largest=id;}
            append(next,p.name,p.type,p.default_value,id);
        }
        publish(next);
    }
private:
    static std::uint32_t next_member_id(std::optional<std::uint32_t> largest) {
        if (largest && *largest>=max_application_member_id) throw std::invalid_argument("annotation member ID exhaustion");
        return largest?*largest+1u:0u;
    }
    std::uint32_t select_member_id(std::optional<std::uint32_t> requested) const {
        if (requested && !valid_member_id(*requested,MemberIdRange::StrictV13))
            throw std::invalid_argument("annotation member ID range");
        auto steps=limits_.steps;std::optional<std::uint32_t> largest;
        for (const auto& p:current_->parameters()) {
            charge_import(steps,1);
            if (!p.member_id) throw std::logic_error("assign missing annotation member IDs before insertion");
            if (requested==p.member_id) throw std::invalid_argument("duplicate annotation member ID");
            if (!largest || *p.member_id>*largest) largest=p.member_id;
        }
        return requested?*requested:next_member_id(largest);
    }
    using ImportMap=std::map<std::pair<TypeArena::Ref,NodeId>,NodeId>;
    static void charge_import(std::size_t& remaining,std::size_t count) {
        if (count>remaining) throw std::length_error("annotation import work budget");
        remaining-=count;
    }
    // Permitted constant type closure consists only of a scalar/string/enum
    // leaf and zero or more aliases. Use the arena's own quotas and validation
    // rather than a second general-purpose type graph or a synthetic root.
    static NodeId import_constant(TypeArenaBuilder& builder,ImportMap& imported,
            const TypeArena::Ref& source,NodeId root,std::size_t& steps,
            std::size_t& items,std::size_t& bytes) {
        auto node=root;std::vector<NodeId> aliases;
        NodeId mapped=0;
        for (;;) {
            charge_import(steps,1);
            const auto found=imported.find({source,node});
            if (found!=imported.end()) {mapped=found->second;break;}
            const auto& spec=source->at(node);
            if (const auto* alias=std::get_if<AliasSpec>(&spec)) {
                aliases.push_back(node);node=alias->base;continue;
            }
            if (!std::holds_alternative<PrimitiveSpec>(spec) && !std::holds_alternative<StringSpec>(spec) &&
                !std::holds_alternative<EnumSpec>(spec)) throw std::invalid_argument("annotation import constant kind");
            if (const auto* e=std::get_if<EnumSpec>(&spec)) charge_import(steps,e->literals.size());
            TypeArenaBuilder::charge_descriptor(spec,items,bytes);
            mapped=builder.reserve_node();
            std::visit([&](const auto& value) {
                using T=std::decay_t<decltype(value)>;
                if constexpr (std::is_same_v<T,PrimitiveSpec> || std::is_same_v<T,StringSpec> || std::is_same_v<T,EnumSpec>)
                    builder.define_node(mapped,TypeSpec(std::in_place_type<T>,value));
                else throw std::logic_error("annotation import leaf");
            },spec);
            imported.emplace(std::make_pair(source,node),mapped);break;
        }
        for (auto it=aliases.rbegin();it!=aliases.rend();++it) {
            charge_import(steps,1);
            const auto& spec=source->at(*it);
            TypeArenaBuilder::charge_descriptor(spec,items,bytes);
            const auto next=builder.reserve_node();
            builder.define_node(next,AliasSpec{std::get<AliasSpec>(spec).name,mapped});
            imported.emplace(std::make_pair(source,*it),next);mapped=next;
        }
        return mapped;
    }
    // Reject an oversized or ill-typed incoming value before cloning it.
    void validate_explicit(NodeId node,const std::optional<AnnotationValue>& value) const {
        if (!value) return;
        auto bytes=limits_.value_bytes,steps=limits_.steps;
        AnnotationDeclaration::validate_constant(*current_->arena(),node,*value,bytes,steps);
    }
    static void append(std::vector<AnnotationParameter>& out,std::string_view name,NodeId node,
            const std::optional<AnnotationValue>& value,std::optional<std::uint32_t> member_id) {
        AnnotationParameter p{std::string(name),node,{},member_id};
        if (value) p.default_value.emplace(clone_annotation_value(*value));
        out.push_back(std::move(p));
    }
    static void append(std::vector<AnnotationParameter>& out,const AnnotationParameter& p) {
        append(out,p.name,p.type,p.default_value,p.member_id);
    }
    void publish(const std::vector<AnnotationParameter>& next) {
        auto candidate=std::make_shared<const AnnotationDeclaration>(current_->arena(),current_->name(),next,limits_);
        current_.swap(candidate);
    }
    AnnotationLimits limits_;
    Declaration current_;
};
} // namespace dds::xtypes::detail
