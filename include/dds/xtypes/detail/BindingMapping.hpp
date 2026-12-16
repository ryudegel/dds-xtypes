#pragma once
#include "BindingFacade.hpp"
#include "OperationBudget.hpp"

namespace dds::xtypes::detail::binding_candidate {
// 선언 lookup 실패와 선언은 존재하지만 값이 없는 경우를 구분한다.
// operation 별 nil/exception 계약은 각 preview/PSM 진입점이 책임진다.
enum class BindingOperation {General,MemberLookup};
// Native COMMON status translation belongs to the mapping layer, not DAT.
// Method-specific nil/throw/return policy stays in each facade.
inline constexpr Status common_status(::dds::xtypes::detail::Status status) noexcept {
    using Native=::dds::xtypes::detail::Status;
    switch(status) {
    case Native::Ok:return Status::Ok;
    case Native::InvalidArgument:case Native::Malformed:return Status::BadParameter;
    case Native::NotFound:return Status::NoData;
    case Native::Precondition:return Status::Precondition;
    case Native::Unsupported:case Native::InsufficientInformation:return Status::Unsupported;
    case Native::BudgetExceeded:case Native::LimitExceeded:case Native::NoMemory:return Status::OutOfResources;
    default:return Status::Error;
    }
}
inline constexpr Status classify_operation(Status status,BindingOperation operation) noexcept {
    return operation==BindingOperation::MemberLookup && status==Status::NoData?Status::BadParameter:status;
}
// Internal language-mapping adapter. DDS 1.4 IDL numeric ReturnCode_t values;
// not an installed DDS namespace or an ABI declaration.
namespace traditional {
using ReturnCode=std::int32_t;
inline constexpr ReturnCode return_code(Status status) noexcept {
    switch (status) {
    case Status::Ok:return 0;
    case Status::Error:return 1;
    case Status::Unsupported:return 2;
    case Status::BadParameter:return 3;
    case Status::Precondition:return 4;
    case Status::OutOfResources:return 5;
    case Status::NoData:return 11;
    }
    return 1;
}
// Only failure codes are admitted here: an exception carrying OK is an error.
// Derive the reverse mapping from the existing numeric authority.
inline constexpr Status failure_status(ReturnCode code) noexcept {
    switch(code) {
    case return_code(Status::Unsupported):return Status::Unsupported;
    case return_code(Status::BadParameter):return Status::BadParameter;
    case return_code(Status::Precondition):return Status::Precondition;
    case return_code(Status::OutOfResources):return Status::OutOfResources;
    case return_code(Status::NoData):return Status::NoData;
    default:return Status::Error;
    }
}
inline constexpr ReturnCode member_lookup_code(Status status) noexcept {
    return return_code(classify_operation(status,BindingOperation::MemberLookup));
}
template<class F> ReturnCode invoke(F&& operation) noexcept {
    return return_code(boundary(std::forward<F>(operation)));
}
// Pointer/status candidate for Annex C AnnotationDescriptor operations.
struct AnnotationDescriptorOperations {
    static ReturnCode get_value(const AnnotationStringDescriptor* d,std::string* out,std::string_view key) noexcept {
        return return_code(get_annotation_value(d,out,key));
    }
    static ReturnCode get_all_value(const AnnotationStringDescriptor* d,AnnotationStringDescriptor::Values* out) noexcept {
        return return_code(get_all_annotation_values(d,out));
    }
    static ReturnCode set_value(AnnotationStringDescriptor* d,std::string_view key,std::string_view value) noexcept {
        return return_code(set_annotation_value(d,key,value));
    }
    static ReturnCode copy_from(AnnotationStringDescriptor* out,const AnnotationStringDescriptor* other) noexcept {
        return return_code(copy_annotation_descriptor(out,other));
    }
    static ReturnCode check_subset(const AnnotationStringDescriptor* d,bool* out,std::size_t steps=1000000) noexcept {
        return return_code(d && out?check_annotation_descriptor(*d,*out,steps):Status::BadParameter);
    }
    static ReturnCode equals(const AnnotationStringDescriptor* d,const AnnotationStringDescriptor* other,
            bool* out,std::size_t steps=1000000) noexcept {
        return return_code(d && out?equal_annotation_descriptors(*d,other,*out,steps):Status::BadParameter);
    }
};
// Preserve the shared status/out contract for unsupported comparisons and
// checks. These are internal mapping candidates, not installed PSM APIs.
struct TypeDescriptorOperations {
    static ReturnCode copy_from(TypeDescriptorProperties* out,DescriptorConstructionOptions* options,
            const TypeDescriptorProperties* other,const DescriptorConstructionOptions* other_options) noexcept {
        return return_code(copy_descriptor_value(out,options,other,other_options));
    }
    static ReturnCode equals(const TypeDescriptorProperties* d,const DescriptorConstructionOptions* options,
            const TypeDescriptorProperties* other,const DescriptorConstructionOptions* other_options,
            bool* out,std::size_t steps=1000000) noexcept {
        return return_code(d && options && out?equal_type_descriptors(*d,*options,other,other_options,*out,steps):Status::BadParameter);
    }
    static ReturnCode check_subset(const TypeDescriptorProperties* d,const DescriptorConstructionOptions* options,
            bool* out,std::size_t steps=1000000) noexcept {
        return return_code(d && options && out?check_type_descriptor(*d,*options,*out,steps):Status::BadParameter);
    }
};
struct MemberDescriptorOperations {
    static ReturnCode copy_from(MemberDescriptorProperties* out,MemberConstructionOptions* options,
            const MemberDescriptorProperties* other,const MemberConstructionOptions* other_options) noexcept {
        return return_code(copy_descriptor_value(out,options,other,other_options));
    }
    static ReturnCode equals(const MemberDescriptorProperties* d,const MemberConstructionOptions* options,
            const MemberDescriptorProperties* other,const MemberConstructionOptions* other_options,
            bool* out,std::size_t steps=1000000) noexcept {
        return return_code(d && options && out?equal_member_descriptors(*d,*options,other,other_options,*out,steps):Status::BadParameter);
    }
    static ReturnCode check_subset(const MemberDescriptorProperties* d,const MemberConstructionOptions* options,
            Kind owner,bool adding,bool* out,std::size_t steps=1000000) noexcept {
        return return_code(d && options && out?check_member_descriptor(*d,*options,owner,adding,*out,steps):Status::BadParameter);
    }
};
struct VerbatimDescriptorOperations {
    static ReturnCode copy_from(VerbatimDescriptorValue* out,const VerbatimDescriptorValue* other) noexcept {
        return return_code(copy_verbatim_descriptor(out,other));
    }
    static ReturnCode equals(const VerbatimDescriptorValue* d,const VerbatimDescriptorValue* other,bool* out) noexcept {
        if (!d || !out) return return_code(Status::BadParameter);
        *out=other && d->equals(*other);return return_code(Status::Ok);
    }
    static ReturnCode check_subset(const VerbatimDescriptorValue* d,bool* out,std::size_t steps=1000000) noexcept {
        return return_code(d && out?check_verbatim_descriptor(*d,*out,steps):Status::BadParameter);
    }
};
}
// Candidate reference handles and exception boundary. Exact OMG C++ PSM
// declarations, namespace, nil sentinel and ABI require the normative headers.
namespace modern {
struct Error : std::runtime_error {using std::runtime_error::runtime_error;};
struct InvalidArgumentError : Error {using Error::Error;};
struct UnsupportedError : Error {using Error::Error;};
struct PreconditionNotMetError : Error {using Error::Error;};
struct OutOfResourcesError : Error {using Error::Error;};
inline void require(Status status,BindingOperation operation) {
    switch (classify_operation(status,operation)) {
    case Status::Ok:return;
    case Status::BadParameter:throw InvalidArgumentError("invalid XTypes argument");
    case Status::Unsupported:throw UnsupportedError("XTypes projection not supported");
    case Status::Precondition:throw PreconditionNotMetError("XTypes precondition");
    case Status::OutOfResources:throw OutOfResourcesError("XTypes resource limit");
    case Status::NoData:throw Error("XTypes no data");
    case Status::Error:break;
    }
    throw Error("XTypes operation failed");
}
inline void require(Status status,bool member_lookup=false) {
    require(status,member_lookup?BindingOperation::MemberLookup:BindingOperation::General);
}
template<class T,class F> T result(F&& f,bool member_lookup=false) {
    T out{};Status status;
    try {status=f(out);}
    catch (const Error&) {throw;}
    catch (...) {status=boundary([]()->Status {throw;});}
    require(status,member_lookup);return out;
}
template<class T,class F> T value(F&& f) {
    return result<T>([&](T& out){out=f();return Status::Ok;});
}
// Both mappings expose the same supported subset check, not a fabricated
// public PSM is_consistent signature.
inline bool check_verbatim_subset(const VerbatimDescriptorValue& d,std::size_t steps=1000000) {
    return result<bool>([&](bool& out){return check_verbatim_descriptor(d,out,steps);});
}
template<class Handle> class Reference {
public:
    Reference()=default;
    explicit Reference(Handle handle):handle_(std::move(handle)) {}
    explicit operator bool() const noexcept {return bool(handle_);}
    bool same_reference(const Reference& other) const noexcept {return handle_==other.handle_;}
    void reset() noexcept {handle_.reset();}
    const Handle& native() const & noexcept {return handle_;}
    const Handle& native() const &&=delete;
protected:
    const typename Handle::element_type& get() const {
        if (!handle_) throw PreconditionNotMetError("nil XTypes reference");
        return *handle_;
    }
    Handle handle_;
};
// Value/exception candidate. Own the same native descriptor and lexical
// map; no second schema or claim of final ISO C++ PSM signatures.
struct AnnotationDescriptorValue {
    AnnotationStringDescriptor properties;
    std::string get_value(std::string_view key) const {
        return result<std::string>([&](auto& out){return get_annotation_value(&properties,&out,key);});
    }
    AnnotationStringDescriptor::Values get_all_value() const {
        return result<AnnotationStringDescriptor::Values>([&](auto& out){return get_all_annotation_values(&properties,&out);});
    }
    void set_value(std::string_view key,std::string_view literal) {require(set_annotation_value(&properties,key,literal));}
    void copy_from(const AnnotationDescriptorValue& other) {require(copy_annotation_descriptor(&properties,&other.properties));}
    bool equals(const AnnotationDescriptorValue& other) const {
        return result<bool>([&](bool& out){return equal_annotation_descriptors(properties,&other.properties,out);});
    }
    bool check_subset() const {return result<bool>([&](bool& out){return check_annotation_descriptor(properties,out);});}
};
struct TypeDescriptorValue {
    TypeDescriptorProperties properties;
    DescriptorConstructionOptions options;
    DescriptorComparisonResult compare(const TypeDescriptorValue& other) const {
        if (options.extensibility!=other.options.extensibility || options.nested!=other.options.nested)
            return DescriptorComparisonResult::NotEqual;
        return value<DescriptorComparisonResult>([&]{return DescriptorComparison().descriptors(properties,other.properties);});
    }
    void copy_from(const TypeDescriptorValue& other) {
        require(copy_descriptor_value(&properties,&options,&other.properties,&other.options));
    }
    bool equals(const TypeDescriptorValue& other) const {
        return result<bool>([&](bool& out){return equal_type_descriptors(properties,options,&other.properties,&other.options,out);});
    }
    bool check_subset() const {return result<bool>([&](bool& out){return check_type_descriptor(properties,options,out);});}
};
struct MemberDescriptorValue {
    MemberDescriptorProperties properties;
    MemberConstructionOptions options;
    DescriptorComparisonResult compare(const MemberDescriptorValue& other) const {
        const auto& a=options;const auto& b=other.options;
        if (a.key!=b.key || a.optional!=b.optional || a.must_understand!=b.must_understand || a.shared!=b.shared || a.try_construct!=b.try_construct)
            return DescriptorComparisonResult::NotEqual;
        return value<DescriptorComparisonResult>([&]{return DescriptorComparison().members(properties,other.properties);});
    }
    void copy_from(const MemberDescriptorValue& other) {
        require(copy_descriptor_value(&properties,&options,&other.properties,&other.options));
    }
    bool equals(const MemberDescriptorValue& other) const {
        return result<bool>([&](bool& out){return equal_member_descriptors(properties,options,&other.properties,&other.options,out);});
    }
    bool check_subset(Kind owner,bool adding=false) const {
        return result<bool>([&](bool& out){return check_member_descriptor(properties,options,owner,adding,out);});
    }
};
class MemberReference final:public Reference<MemberRef> {
public:
    using Reference::Reference;
    std::string name() const {return result<std::string>([&](auto& out){return get().get_name(out);});}
    std::optional<std::uint32_t> id() const {return result<std::optional<std::uint32_t>>([&](auto& out){return get().get_id(out);});}
    MemberDescriptorValue descriptor() const {return result<MemberDescriptorValue>([&](auto& out){return get().get_descriptor(out.properties,out.options);});}
    bool check_descriptor_consistency() const {return result<bool>([&](auto& out){return get().check_descriptor_consistency(out);});}
    EnumLiteral enum_literal() const {return result<EnumLiteral>([&](auto& out){return get().get_enum_literal(out);});}
    BitFlag bit_flag() const {return result<BitFlag>([&](auto& out){return get().get_bit_flag(out);});}
    std::size_t annotation_count() const {return result<std::size_t>([&](auto& out){return get().get_annotation_count(out);});}
    AnnotationStringDescriptor annotation(std::size_t index) const {return result<AnnotationStringDescriptor>([&](auto& out){return get().get_annotation(out,index);});}
    AnnotationDescriptorValue annotation_descriptor(std::size_t index) const {return {annotation(index)};}
    std::size_t verbatim_text_count() const {return result<std::size_t>([&](auto& out){return get().get_verbatim_text_count(out);});}
    VerbatimDescriptorValue verbatim_text(std::size_t index) const {return result<VerbatimDescriptorValue>([&](auto& out){return get().get_verbatim_text(out,index);});}
    // Candidate Boolean operation; unsupported projections are exceptions,
    // not silent false results. Exact public PSM declarations are still pending.
    bool equals(const MemberReference& other) const {
        return result<bool>([&](bool& out){return get().equal_to(other.handle_.get(),out);});
    }
    DescriptorComparisonResult compare_properties(const MemberReference& other) const {
        return result<DescriptorComparisonResult>([&](auto& out){return get().compare_properties(other.get(),out);});
    }
};
using MembersByIdValue=std::map<std::uint32_t,MemberReference>;
using MembersByNameValue=std::map<std::string,MemberReference,std::less<>>;
template<class Result,class Source,class Object,class Query> Result members(const Object& object,Query&& query) {
    const auto source=result<Source>([&](Source& out){return query(object,out);});
    return value<Result>([&]{Result out;for (const auto& entry:source) out.emplace(entry.first,MemberReference(entry.second));return out;});
}
class TypeReference final:public Reference<TypeHandle> {
public:
    using Reference::Reference;
    Kind kind() const {return value<Kind>([&]{return get().get_kind();});}
    std::string name() const {return value<std::string>([&]{return get().get_name();});}
    std::size_t member_count() const {return value<std::size_t>([&]{return get().get_member_count();});}
    TypeDescriptorValue descriptor() const {return result<TypeDescriptorValue>([&](auto& out){return get().get_descriptor(out.properties,out.options);});}
    std::size_t annotation_count() const {return value<std::size_t>([&]{return get().get_annotation_count();});}
    AnnotationStringDescriptor annotation(std::size_t index) const {return result<AnnotationStringDescriptor>([&](auto& out){return get().get_annotation(out,index);});}
    AnnotationDescriptorValue annotation_descriptor(std::size_t index) const {return {annotation(index)};}
    MemberReference member(std::uint32_t id) const {return MemberReference(result<MemberRef>([&](auto& out){return get().get_member(out,id);},true));}
    MemberReference member_by_name(std::string_view name) const {return MemberReference(result<MemberRef>([&](auto& out){return get().get_member_by_name(out,name);},true));}
    MemberReference member_by_index(std::size_t index) const {return MemberReference(result<MemberRef>([&](auto& out){return get().get_member_by_index(out,index);},true));}
    MembersByIdValue all_members() const {return members<MembersByIdValue,MembersById>(get(),[](const auto& object,auto& out){return object.get_all_members(out);});}
    MembersByNameValue all_members_by_name() const {return members<MembersByNameValue,MembersByName>(get(),[](const auto& object,auto& out){return object.get_all_members_by_name(out);});}
    std::size_t verbatim_text_count() const {return value<std::size_t>([&]{return get().get_verbatim_text_count();});}
    VerbatimDescriptorValue verbatim_text(std::size_t index) const {return result<VerbatimDescriptorValue>([&](auto& out){return get().get_verbatim_text(out,index);});}
    bool equals(const TypeReference& other) const {
        return result<bool>([&](bool& out){return get().equal_to(other.handle_.get(),out);});
    }
    DescriptorComparisonResult compare_properties(const TypeReference& other) const {return value<DescriptorComparisonResult>([&]{return get().compare_properties(other.get());});}
};
class BuilderReference final:public Reference<BuilderHandle> {
public:
    using Reference::Reference;
    Kind kind() const {return value<Kind>([&]{return get().get_kind();});}
    std::string name() const {return value<std::string>([&]{return get().get_name();});}
    TypeDescriptorValue descriptor() const {return result<TypeDescriptorValue>([&](auto& out){return get().get_descriptor(out.properties,out.options);});}
    std::size_t member_count() const {return value<std::size_t>([&]{return get().get_member_count();});}
    std::size_t annotation_count() const {return result<std::size_t>([&](auto& out){return get().get_annotation_count(out);});}
    AnnotationStringDescriptor annotation(std::size_t index) const {return result<AnnotationStringDescriptor>([&](auto& out){return get().get_annotation(out,index);});}
    AnnotationDescriptorValue annotation_descriptor(std::size_t index) const {return {annotation(index)};}
    MemberReference member(std::uint32_t id) const {return MemberReference(result<MemberRef>([&](auto& out){return get().get_member(out,id);},true));}
    MemberReference member_by_name(std::string_view name) const {return MemberReference(result<MemberRef>([&](auto& out){return get().get_member_by_name(out,name);},true));}
    MemberReference member_by_index(std::size_t index) const {return MemberReference(result<MemberRef>([&](auto& out){return get().get_member_by_index(out,index);},true));}
    MembersByIdValue all_members() const {return members<MembersByIdValue,MembersById>(get(),[](const auto& object,auto& out){return object.get_all_members(out);});}
    MembersByNameValue all_members_by_name() const {return members<MembersByNameValue,MembersByName>(get(),[](const auto& object,auto& out){return object.get_all_members_by_name(out);});}
    void add_member(const MemberDescriptorValue& d) {require(edit().add_member(d.properties,d.options));}
    void apply_annotation(const AnnotationStringDescriptor& d) {require(edit().apply_annotation(d));}
    void apply_annotation(const AnnotationDescriptorValue& d) {apply_annotation(d.properties);}
    void apply_annotation_to_member(std::uint32_t id,const AnnotationStringDescriptor& d) {require(edit().apply_annotation_to_member(id,d));}
    void apply_annotation_to_member(std::uint32_t id,const AnnotationDescriptorValue& d) {apply_annotation_to_member(id,d.properties);}
    // Native extension: enumerated members have no standard MemberId.
    void apply_annotation_to_enumerated_member(std::size_t index,const AnnotationStringDescriptor& d) {
        require(edit().apply_annotation_to_enumerated_member(index,d));
    }
    void add_enum_literal(const EnumLiteral& literal,std::size_t index) {require(edit().add_enum_literal(literal,index));}
    void add_bit_flag(const BitFlag& flag,std::size_t index) {require(edit().add_bit_flag(flag,index));}
    bool equals(const TypeReference& other) const {return result<bool>([&](bool& out){return get().equal_to(other.native().get(),out);});}
    bool equals_builder(const BuilderReference& other) const {return result<bool>([&](bool& out){return get().equal_builder(other.handle_.get(),out);});}
    TypeReference build() const {return TypeReference(result<TypeHandle>([&](auto& out){return get().build(out);}));}
private:
    DynamicTypeBuilder& edit() {if (!handle_) throw PreconditionNotMetError("nil XTypes builder");return *handle_;}
};
struct ReferenceFactory {
    static const ReferenceFactory* get_instance() noexcept {
        static const ReferenceFactory instance{};return &instance;
    }
    static void delete_instance() {require(FactoryCore::delete_instance());}
    static void delete_type(TypeReference& type) {
        auto handle=type.native();require(FactoryCore::delete_type(handle));
        if (!handle) type.reset();
    }
    static BuilderReference create_bitmask_type(std::uint32_t bound,ArenaLimits limits) {
        return BuilderReference(result<BuilderHandle>([&](auto& out){return FactoryCore::create_bitmask_type(bound,out,limits);}));
    }
    static TypeReference get_primitive_type(Kind kind,ArenaLimits limits) {return TypeReference(result<TypeHandle>([&](auto& out){return FactoryCore::get_primitive_type(kind,out,limits);}));}
    static BuilderReference create_type(const TypeDescriptorValue& d,ArenaLimits limits) {return BuilderReference(result<BuilderHandle>([&](auto& out){return FactoryCore::create_type(d.properties,out,limits,d.options);}));}
    static BuilderReference create_type_copy(const TypeReference& source,ArenaLimits limits) {return BuilderReference(result<BuilderHandle>([&](auto& out){return FactoryCore::create_type_copy(source.native(),out,limits);}));}
    static BuilderReference create_string_type(std::uint32_t bound,ArenaLimits limits) {return BuilderReference(result<BuilderHandle>([&](auto& out){return FactoryCore::create_string_type(bound,out,limits);}));}
    static BuilderReference create_wstring_type(std::uint32_t bound,ArenaLimits limits) {return BuilderReference(result<BuilderHandle>([&](auto& out){return FactoryCore::create_wstring_type(bound,out,limits);}));}
    static BuilderReference create_sequence_type(const TypeReference& element,std::uint32_t bound,ArenaLimits limits) {return BuilderReference(result<BuilderHandle>([&](auto& out){return FactoryCore::create_sequence_type(element.native(),bound,out,limits);}));}
    static BuilderReference create_array_type(const TypeReference& element,const std::vector<std::uint32_t>& bound,ArenaLimits limits) {return BuilderReference(result<BuilderHandle>([&](auto& out){return FactoryCore::create_array_type(element.native(),bound,out,limits);}));}
    static BuilderReference create_map_type(const TypeReference& key,const TypeReference& element,std::uint32_t bound,ArenaLimits limits) {return BuilderReference(result<BuilderHandle>([&](auto& out){return FactoryCore::create_map_type(key.native(),element.native(),bound,out,limits);}));}
};
}
} // namespace dds::xtypes::detail::binding_candidate
