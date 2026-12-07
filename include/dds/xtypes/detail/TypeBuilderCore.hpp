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
    TypeView build() const {return TypeView(graph_.build(root_));}
private:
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
