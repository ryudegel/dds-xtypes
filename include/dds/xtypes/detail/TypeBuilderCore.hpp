#pragma once
#include "TypeGraphDraft.hpp"
#include "TypeView.hpp"

namespace dds::xtypes::detail {
// Native single-root construction facade. Not the final Annex C PSM.
class TypeBuilderCore final {
public:
    explicit TypeBuilderCore(ArenaLimits limits):graph_(limits),root_(graph_.reserve_type()) {}
    TypeBuilderCore(ArenaLimits limits,const TypeRef& source):graph_(limits),root_(graph_.import_type(source)) {}
    TypeBuilderCore(const TypeBuilderCore&)=delete;
    TypeBuilderCore& operator=(const TypeBuilderCore&)=delete;
    TypeGraphDraft::Id import_type(const TypeRef& type) {return graph_.import_type(type);}
    void define_type(TypeSpec spec,const std::vector<TypeGraphDraft::Id>& dependencies={}) {
        graph_.define_type(root_,std::move(spec),dependencies);
    }
    void replace_type(TypeSpec spec,const std::vector<TypeGraphDraft::Id>& dependencies={}) {
        graph_.replace_type(root_,std::move(spec),dependencies);
    }
    void remove_last_member() {graph_.remove_last_member(root_);}
    NodeId local_id(const TypeGraphDraft::Id& id) const {return graph_.local_id(id);}
    void add_member(StructMember member,const TypeGraphDraft::Id& type) {graph_.add_member(root_,std::move(member),type);}
    void add_member(UnionBranch member,const TypeGraphDraft::Id& type) {graph_.add_member(root_,std::move(member),type);}
    void add_member(EnumLiteral member) {graph_.add_member(root_,std::move(member));}
    void add_member(BitFlag member) {graph_.add_member(root_,std::move(member));}
    void set_bound(std::uint32_t bound) {graph_.set_bound(root_,bound);}
    // Local declaration values, not live standard DynamicTypeMember references.
    // No build/freeze needed; incomplete and invalid drafts remain inspectable.
    std::optional<MemberDefinition> declared_member_by_index(std::size_t index) const {
        return with_declared_members([&](const auto& members)->std::optional<MemberDefinition> {
            if (index>=members.size()) return {};
            return MemberDefinition{members[index]};
        });
    }
    std::optional<std::size_t> declared_member_index_by_name(std::string_view name,
            std::size_t steps=1000000) const {
        return with_declared_members([&](const auto& members)->std::optional<std::size_t> {
            for (std::size_t i=0;i<members.size();++i) {
                if (!steps) throw std::length_error("draft member query budget");
                --steps;
                if (members[i].name==name) return i;
            }
            return {};
        });
    }
    std::optional<std::size_t> declared_member_index_by_id(std::uint32_t id,
            std::size_t steps=1000000) const {
        return with_declared_members([&](const auto& members)->std::optional<std::size_t> {
            using T=typename std::decay_t<decltype(members)>::value_type;
            if constexpr (std::is_same_v<T,StructMember> || std::is_same_v<T,UnionBranch>) {
                for (std::size_t i=0;i<members.size();++i) {
                    if (!steps) throw std::length_error("draft member query budget");
                    --steps;
                    if (members[i].id==id) return i;
                }
            }
            return {};
        });
    }
    std::shared_ptr<const TypeSpec> descriptor() const {return graph_.descriptor(root_);}
    Kind get_kind() const {return binding_kind(*descriptor());}
    std::string get_name() const {return std::string(binding_name(*descriptor()));}
    // Local declaration order only, independent of inherited effective view.
    std::size_t declared_member_count() const {
        return std::visit([](const auto& s)->std::size_t {
            using T=std::decay_t<decltype(s)>;
            if constexpr (std::is_same_v<T,StructSpec>) return s.members.size();
            else if constexpr (std::is_same_v<T,UnionSpec>) return s.branches.size();
            else if constexpr (std::is_same_v<T,EnumSpec>) return s.literals.size();
            else if constexpr (std::is_same_v<T,BitmaskSpec>) return s.flags.size();
            else if constexpr (std::is_same_v<T,BitsetSpec>) return s.fields.size();
            else return 0;
        },*descriptor());
    }
    void apply_annotation(std::shared_ptr<const AnnotationDeclaration> declaration,const std::vector<AnnotationArgument>& args={}) {
        graph_.apply_custom(root_,AnnotationSiteKind::Type,0,std::move(declaration),args);
    }
    void apply_annotation_to_member(AnnotationSiteKind kind,std::size_t local_index,
            std::shared_ptr<const AnnotationDeclaration> declaration,const std::vector<AnnotationArgument>& args={}) {
        if (kind==AnnotationSiteKind::Type) throw std::invalid_argument("not a member site");
        graph_.apply_custom(root_,kind,local_index,std::move(declaration),args);
    }
    void set_member_default(std::size_t local_index,const AnnotationValue& value) {
        graph_.set_member_default(root_,local_index,value);
    }
    void apply_aggregate_annotations(const AggregateAnnotations& a) {graph_.apply_aggregate_annotations(root_,a);}
    void apply_struct_member_annotations(std::size_t index,const StructMemberAnnotations& a) {graph_.apply_struct_member_annotations(root_,index,a);}
    void apply_collection_annotations(AnnotationSiteKind kind,const AnnotationSetting<TryConstruct>& action,
            const AnnotationSetting<bool>& external={}) {graph_.apply_collection_annotations(root_,kind,action,external);}
    void apply_union_branch_annotations(std::size_t index,const AnnotationSetting<TryConstruct>& action,
            const AnnotationSetting<bool>& external={}) {graph_.apply_union_branch_annotations(root_,index,action,external);}
    void apply_union_discriminator_annotations(const AnnotationSetting<bool>& key,
            const AnnotationSetting<TryConstruct>& action={}) {graph_.apply_union_discriminator_annotations(root_,key,action);}
    TypeView build() const {return TypeView(graph_.build(root_));}
    bool same_resolved_type(const TypeView& other,std::size_t steps=1000000) const {
        return build().same_resolved_type(other,steps);
    }
private:
    template<class F> auto with_declared_members(F f) const
        -> decltype(f(std::declval<const std::vector<StructMember>&>())) {
        using R=decltype(f(std::declval<const std::vector<StructMember>&>()));
        return std::visit([&](const auto& s)->R {
            using T=std::decay_t<decltype(s)>;
            if constexpr (std::is_same_v<T,StructSpec>) return f(s.members);
            else if constexpr (std::is_same_v<T,UnionSpec>) return f(s.branches);
            else if constexpr (std::is_same_v<T,EnumSpec>) return f(s.literals);
            else if constexpr (std::is_same_v<T,BitmaskSpec>) return f(s.flags);
            else if constexpr (std::is_same_v<T,BitsetSpec>) return f(s.fields);
            else return {};
        },*descriptor());
    }
    TypeGraphDraft graph_;
    TypeGraphDraft::Id root_;
};
// Factory operations over the same native builder, no global singleton.
class TypeBuilderFactoryCore final {
public:
    static TypeRef get_primitive_type(Kind kind,ArenaLimits limits) {
        TypeBuilderCore b(limits);b.define_type(PrimitiveSpec{kind});return b.build().model_type();
    }
    static TypeRef create_string_type(Kind kind,std::uint32_t bound,ArenaLimits limits) {
        TypeBuilderCore b(limits);b.define_type(StringSpec{kind,bound});return b.build().model_type();
    }
    static TypeRef create_wstring_type(std::uint32_t bound,ArenaLimits limits) {
        return create_string_type(Kind::String16,bound,limits);
    }
    static TypeRef create_bitmask_type(std::string name,std::uint32_t bound,Extensibility ext,
                                       std::vector<BitFlag> flags,ArenaLimits limits) {
        TypeBuilderCore b(limits);b.define_type(BitmaskSpec{std::move(name),bound,ext,std::move(flags)});return b.build().model_type();
    }
    static TypeRef create_sequence_type(const TypeRef& element,std::uint32_t bound,ArenaLimits limits) {
        TypeBuilderCore b(limits);auto e=b.import_type(element);
        b.define_type(SequenceSpec{b.local_id(e),bound},{e});return b.build().model_type();
    }
    static TypeRef create_array_type(const TypeRef& element,std::vector<std::uint32_t> dimensions,ArenaLimits limits) {
        TypeBuilderCore b(limits);auto e=b.import_type(element);
        b.define_type(ArraySpec{b.local_id(e),std::move(dimensions)},{e});return b.build().model_type();
    }
    static TypeRef create_map_type(const TypeRef& key,const TypeRef& element,std::uint32_t bound,ArenaLimits limits) {
        TypeBuilderCore b(limits);auto k=b.import_type(key),e=b.import_type(element);
        b.define_type(MapSpec{b.local_id(k),b.local_id(e),bound},{k,e});return b.build().model_type();
    }
    static std::unique_ptr<TypeBuilderCore> create_type(ArenaLimits limits) {
        return std::make_unique<TypeBuilderCore>(limits);
    }
    static std::unique_ptr<TypeBuilderCore> create_type_copy(const TypeRef& type,ArenaLimits limits) {
        return std::make_unique<TypeBuilderCore>(limits,type);
    }
};
} // namespace dds::xtypes::detail
