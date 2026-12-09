#pragma once
#include "TypeKind.hpp"
#include <dds/xtypes/detail/Psm2012Reference.hpp>

namespace dds::core::xtypes {
// Opt-in public API preview: concrete owning reference, not the final DDS
// Reference<DELEGATE> specialization. No native model accessor is public.
class DynamicType {
public:
    DynamicType()=default;
    DynamicType(const DynamicType&)=default;
    DynamicType(DynamicType&&) noexcept=default;
    DynamicType& operator=(const DynamicType& b) {
        if (this!=&b) {DynamicType copy(b);*this=std::move(copy);}
        return *this;
    }
    DynamicType& operator=(DynamicType&&) noexcept=default;
    virtual ~DynamicType()=default;
    bool is_nil() const noexcept {return reference_.is_nil();}
    TypeKind kind() const {return static_cast<TypeKind::type>(reference_.kind());}
    const std::string& name() const {
        if (is_nil()) throw std::invalid_argument("nil type reference");
        if (name_.empty()) throw std::logic_error("implicit PSM type name not mapped");
        return name_;
    }
    // Explicit preview policy: Reference identity, not Annex C equals().
    bool operator==(const DynamicType& b) const {return reference_.same_reference(b.reference_);}
    bool operator!=(const DynamicType& b) const {return !(*this==b);}
protected:
    using Native=dds::xtypes::detail::psm2012::TypeReference;
    explicit DynamicType(Native reference,std::string name={},std::vector<DynamicType> children={})
        :reference_(std::move(reference)),name_(std::move(name)),children_(std::move(children)) {}
    const DynamicType& child_at(TypeKind expected,std::size_t index) const {
        if (kind()!=expected) throw std::invalid_argument("collection reference kind mismatch");
        return children_.at(index);
    }
    static const Native& native(const DynamicType& value) noexcept {return value.reference_;}
    static dds::xtypes::detail::ArenaLimits limits() noexcept {return {{65536,262144},1000000};}
private:
    Native reference_;
    std::string name_;
    std::vector<DynamicType> children_;
};
inline bool isPrimitiveType(const DynamicType& t) {return (t.kind().underlying()&TypeKind::PRIMITIVE_TYPE)!=0;}
inline bool isConstructedType(const DynamicType& t) {return (t.kind().underlying()&TypeKind::CONSTRUCTED_TYPE)!=0;}
inline bool isCollectionType(const DynamicType& t) {return (t.kind().underlying()&TypeKind::COLLECTION_TYPE)!=0;}
inline bool isAggregationType(const DynamicType& t) {return (t.kind().underlying()&TypeKind::AGGREGATION_TYPE)!=0;}
} // namespace dds::core::xtypes
