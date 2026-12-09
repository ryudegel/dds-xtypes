#pragma once
#include "DynamicType.hpp"

namespace dds::core::xtypes {
class CollectionType : public DynamicType {
public:
    static constexpr std::uint32_t UNBOUNDED=0xffffffffu;
    std::uint32_t bounds() const {
        return dds::xtypes::detail::psm2012::CollectionReference(native(*this).model_type()).bounds();
    }
protected:
    explicit CollectionType(Native value,std::vector<DynamicType> children={})
        :DynamicType(std::move(value),{},std::move(children)) {}
    static DynamicType child(Native value,const DynamicType& source) {
        // Preserve the public primitive name and the imported owning snapshot.
        // Child wrappers do not borrow storage from the caller's type object.
        return Child(std::move(value),name_if_available(source));
    }
private:
    class Child : public DynamicType {
    public:
        Child(Native value,std::string name):DynamicType(std::move(value),std::move(name)) {}
    };
    static std::string name_if_available(const DynamicType& source) {
        if (isPrimitiveType(source)) return source.name();
        return {};
    }
};
class SequenceType : public CollectionType {
public:
    explicit SequenceType(const DynamicType& type):SequenceType(type,UNBOUNDED) {}
    SequenceType(const DynamicType& type,std::uint32_t bound)
        :SequenceType(dds::xtypes::detail::psm2012::SequenceReference(native(type),bound,limits()),type) {}
    // Preview extension: the archive's key_type() spelling for a sequence
    // is not treated as a normative key accessor.
    const DynamicType& element_type() const {return child_at(TypeKind::SEQUENCE_TYPE,0);}
private:
    SequenceType(const dds::xtypes::detail::psm2012::SequenceReference& value,const DynamicType& type)
        :CollectionType(value,{child(value.element_type(),type)}) {}
};
class MapType : public CollectionType {
public:
    MapType(const DynamicType& key,const DynamicType& value):MapType(key,value,UNBOUNDED) {}
    MapType(const DynamicType& key,const DynamicType& value,std::uint32_t bound)
        :MapType(dds::xtypes::detail::psm2012::MapReference(native(key),native(value),bound,limits()),key,value) {}
    const DynamicType& key_type() {return child_at(TypeKind::MAP_TYPE,0);}
    const DynamicType& value_type() {return child_at(TypeKind::MAP_TYPE,1);}
private:
    MapType(const dds::xtypes::detail::psm2012::MapReference& ref,const DynamicType& key,const DynamicType& value)
        :CollectionType(ref,{child(ref.key_type(),key),child(ref.value_type(),value)}) {}
};
template<class CHAR_T> class TStringType : public CollectionType {
    static Native make(std::uint32_t bound) {
        if constexpr (std::is_same_v<CHAR_T,char>) return dds::xtypes::detail::psm2012::StringReference(bound,limits());
        else throw std::logic_error("unsupported PSM character domain");
    }
public:
    explicit TStringType(std::uint32_t bound):CollectionType(make(bound)) {}
};
} // namespace dds::core::xtypes
