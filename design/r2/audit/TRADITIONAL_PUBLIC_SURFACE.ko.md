# Traditional C++ public source-level candidate — 182 Annex C records

Review sheet, not compilable product header. Actual DDS Core aliases/ref ownership/allocator/exception mapping require target Core integration headers. Original conflicting declarations retained; corrected extensions in TSV.

## DynamicTypeBuilderFactory

```cpp
static DynamicTypeBuilderFactory_ptr get_instance();
static DDS::ReturnCode_t delete_instance();
DynamicType_ptr get_primitive_type(TypeKind kind);
DynamicTypeBuilder_ptr create_type(TypeDescriptor* descriptor);
DynamicTypeBuilder_ptr create_type_copy(DynamicType_ptr type);
DynamicTypeBuilder_ptr create_type_w_type_object(const TypeObject& type_object);
DynamicTypeBuilder_ptr create_string_type(DDS::UnsignedLong bound);
DynamicTypeBuilder_ptr create_wstring_type(DDS::UnsignedLong bound);
DynamicTypeBuilder_ptr create_sequence_type(DynamicType_ptr element_type, DDS::UnsignedLong bound);
DynamicTypeBuilder_ptr create_array_type(DynamicType_ptr element_type, const BoundSeq& bound);
DynamicTypeBuilder_ptr create_map_type(DynamicType_ptr key_element_type, DynamicType_ptr element_type, DDS::UnsignedLong bound);
DynamicTypeBuilder_ptr create_bitmask_type(DDS::UnsignedLong bound);
DynamicTypeBuilder_ptr create_type_w_uri(const char* document_url, const char* type_name, const IncludePathSeq& include_paths);
DynamicTypeBuilder_ptr create_type_w_document(const char* document, const char* type_name, const IncludePathSeq& include_paths);
DDS::ReturnCode_t delete_type(DynamicType_ptr type);
```

## AnnotationDescriptor

```cpp
DDS::ReturnCode_t get_value(char*& value, const char* key);
DDS::ReturnCode_t get_all_value(Parameters& value);
DDS::ReturnCode_t set_value(const char* key, const char* value);
DDS::ReturnCode_t copy_from(AnnotationDescriptor* other);
DDS::Boolean equals(AnnotationDescriptor* other);
DDS::Boolean is_consistent();
DynamicType_ptr type() const; void type(DynamicType_ptr);
```

## VerbatimTextDescriptor

```cpp
DDS::ReturnCode_t copy_from(VerbatimTextDescriptor* other);
DDS::Boolean equals(VerbatimTextDescriptor* other);
DDS::Boolean is_consistent();
const char* placement() const; void placement(char*); void placement(const char*); void placement(const String_var&);
const char* text() const; void text(char*); void text(const char*); void text(const String_var&);
```

## TypeDescriptor

```cpp
DDS::ReturnCode_t copy_from(TypeDescriptor* other);
DDS::Boolean equals(TypeDescriptor* other);
DDS::Boolean is_consistent();
TypeKind kind() const; void kind(TypeKind);
const char* name() const; void name(char*); void name(const char*); void name(const String_var&);
DynamicType_ptr base_type() const; void base_type(DynamicType_ptr);
DynamicType_ptr discriminator_type() const; void discriminator_type(DynamicType_ptr);
const BoundSeq& bound() const; BoundSeq& bound(); void bound(const BoundSeq&);
DynamicType_ptr element_type() const; void element_type(DynamicType_ptr);
DynamicType_ptr key_element_type() const; void key_element_type(DynamicType_ptr);
ExtensibilityKind extensibility_kind() const; void extensibility_kind(ExtensibilityKind);
DDS::Boolean is_nested() const; void is_nested(DDS::Boolean);
```

## MemberDescriptor

```cpp
DDS::ReturnCode_t copy_from(MemberDescriptor* descriptor);
DDS::Boolean equals(MemberDescriptor* descriptor);
DDS::Boolean is_consistent();
const char* name() const; void name(char*); void name(const char*); void name(const String_var&);
MemberId id() const; void id(MemberId);
DynamicType_ptr type() const; void type(DynamicType_ptr);
const char* default_value() const; void default_value(char*); void default_value(const char*); void default_value(const String_var&);
DDS::UnsignedLong index() const; void index(DDS::UnsignedLong);
const UnionCaseLabelSeq& label() const; UnionCaseLabelSeq& label(); void label(const UnionCaseLabelSeq&);
TryConstructKind try_construct_kind() const; void try_construct_kind(TryConstructKind);
DDS::Boolean is_key() const; void is_key(DDS::Boolean);
DDS::Boolean is_optional() const; void is_optional(DDS::Boolean);
DDS::Boolean is_must_understand() const; void is_must_understand(DDS::Boolean);
DDS::Boolean is_shared() const; void is_shared(DDS::Boolean);
DDS::Boolean is_default_label() const; void is_default_label(DDS::Boolean);
```

## DynamicTypeMember

```cpp
DDS::ReturnCode_t get_descriptor(MemberDescriptor*& descriptor);
DDS::UnsignedLong get_annotation_count();
DDS::ReturnCode_t get_annotation(AnnotationDescriptor*& descriptor, DDS::UnsignedLong idx);
DDS::UnsignedLong get_verbatim_text_count();
DDS::ReturnCode_t get_verbatim_text(VerbatimTextDescriptor*& descriptor, DDS::UnsignedLong idx);
DDS::Boolean equals(DynamicTypeMember_ptr other);
MemberId get_id();
char* get_name();
```

## DynamicTypeBuilder

```cpp
DDS::ReturnCode_t get_descriptor(TypeDescriptor*& descriptor);
char* get_name();
TypeKind get_kind();
DDS::ReturnCode_t get_member_by_name(DynamicTypeMember_ptr& member, const char* name);
DDS::ReturnCode_t get_all_members_by_name(DynamicTypeMembersByName& member);
DDS::ReturnCode_t get_member(DynamicTypeMember_ptr& member, MemberId id);
DDS::ReturnCode_t get_all_members(DynamicTypeMembersById& member);
DDS::UnsignedLong get_member_count();
DDS::ReturnCode_t get_member_by_index(DynamicTypeMember_ptr& member, DDS::UnsignedLong index);
DDS::UnsignedLong get_annotation_count();
DDS::ReturnCode_t get_annotation(AnnotationDescriptor*& descriptor, DDS::UnsignedLong idx);
DDS::Boolean equals(DynamicType_ptr other);
DDS::ReturnCode_t add_member(MemberDescriptor* descriptor);
DDS::ReturnCode_t apply_annotation(AnnotationDescriptor* descriptor);
DynamicType_ptr build();
```

## DynamicType

```cpp
DDS::ReturnCode_t get_descriptor(TypeDescriptor*& descriptor);
char* get_name();
TypeKind get_kind();
DDS::ReturnCode_t get_member_by_name(DynamicTypeMember_ptr& member, const char* name);
DDS::ReturnCode_t get_all_members_by_name(DynamicTypeMembersByName& member);
DDS::ReturnCode_t get_member(DynamicTypeMember_ptr& member, MemberId id);
DDS::ReturnCode_t get_all_members(DynamicTypeMembersById& member);
DDS::UnsignedLong get_member_count();
DDS::ReturnCode_t get_member_by_index(DynamicTypeMember_ptr& member, DDS::UnsignedLong index);
DDS::UnsignedLong get_annotation_count();
DDS::ReturnCode_t get_annotation(AnnotationDescriptor*& descriptor, DDS::UnsignedLong idx);
DDS::UnsignedLong get_verbatim_text_count();
DDS::ReturnCode_t get_verbatim_text(VerbatimTextDescriptor*& descriptor, DDS::UnsignedLong idx);
DDS::Boolean equals(DynamicType_ptr other);
```

## DynamicDataFactory

```cpp
static DynamicDataFactory_ptr get_instance();
static DDS::ReturnCode_t delete_instance();
DynamicData_ptr create_data();
DDS::ReturnCode_t delete_data(DynamicData_ptr data);
```

## DynamicData

```cpp
DDS::ReturnCode_t get_descriptor(MemberDescriptor*& value, MemberId id);
DDS::ReturnCode_t set_descriptor(MemberId id, MemberDescriptor* value);
DDS::Boolean equals(DynamicData_ptr other);
MemberId get_member_id_by_name(const char* name);
MemberId get_member_id_at_index(DDS::UnsignedLong index);
DDS::UnsignedLong get_item_count();
DDS::ReturnCode_t clear_all_values();
DDS::ReturnCode_t clear_nonkey_values();
DDS::ReturnCode_t clear_value(MemberId id);
DynamicData_ptr loan_value(MemberId id);
DDS::ReturnCode_t return_loaned_value(DynamicData_ptr value);
DynamicData_ptr clone();
DDS::ReturnCode_t get_int32_value(DDS::Long& value, MemberId id);
DDS::ReturnCode_t set_int32_value(MemberId id, DDS::Long value);
DDS::ReturnCode_t get_uint32_value(DDS::UnsignedLong& value, MemberId id);
DDS::ReturnCode_t set_uint32_value(MemberId id, DDS::UnsignedLong value);
DDS::ReturnCode_t get_int8_value(std::int8_t& value, MemberId id);
DDS::ReturnCode_t set_int8_value(MemberId id, std::int8_t value);
DDS::ReturnCode_t get_uint8_value(std::uint8_t& value, MemberId id);
DDS::ReturnCode_t set_uint8_value(MemberId id, std::uint8_t value);
DDS::ReturnCode_t get_int16_value(DDS::Short& value, MemberId id);
DDS::ReturnCode_t set_int16_value(MemberId id, DDS::Short value);
DDS::ReturnCode_t get_uint16_value(DDS::UnsignedShort& value, MemberId id);
DDS::ReturnCode_t set_uint16_value(MemberId id, DDS::UnsignedShort value);
DDS::ReturnCode_t get_int64_value(DDS::LongLong& value, MemberId id);
DDS::ReturnCode_t set_int64_value(MemberId id, DDS::LongLong value);
DDS::ReturnCode_t get_uint64_value(DDS::UnsignedLongLong& value, MemberId id);
DDS::ReturnCode_t set_uint64_value(MemberId id, DDS::UnsignedLongLong value);
DDS::ReturnCode_t get_float32_value(DDS::Float& value, MemberId id);
DDS::ReturnCode_t set_float32_value(MemberId id, DDS::Float value);
DDS::ReturnCode_t get_float64_value(DDS::Double& value, MemberId id);
DDS::ReturnCode_t set_float64_value(MemberId id, DDS::Double value);
DDS::ReturnCode_t get_float128_value(DDS::LongDouble& value, MemberId id);
DDS::ReturnCode_t set_float128_value(MemberId id, DDS::LongDouble value);
DDS::ReturnCode_t get_char8_value(DDS::Char& value, MemberId id);
DDS::ReturnCode_t set_char8_value(MemberId id, DDS::Char value);
DDS::ReturnCode_t get_char16_value(DDS::Wchar& value, MemberId id);
DDS::ReturnCode_t set_char16_value(MemberId id, DDS::Wchar value);
DDS::ReturnCode_t get_byte_value(DDS::Octet& value, MemberId id);
DDS::ReturnCode_t set_byte_value(MemberId id, DDS::Octet value);
DDS::ReturnCode_t get_boolean_value(DDS::Boolean& value, MemberId id);
DDS::ReturnCode_t set_boolean_value(MemberId id, DDS::Boolean value);
DDS::ReturnCode_t get_string_value(char*& value, MemberId id);
DDS::ReturnCode_t set_string_value(MemberId id, const char* value);
DDS::ReturnCode_t get_wstring_value(DDS::Wchar*& value, MemberId id);
DDS::ReturnCode_t set_wstring_value(MemberId id, const DDS::Wchar* value);
DDS::ReturnCode_t get_complex_value(DynamicData_ptr& value, MemberId id);
DDS::ReturnCode_t set_complex_value(MemberId id, DynamicData_ptr value);
DDS::ReturnCode_t get_int32_values(Int32Seq& value, MemberId id);
DDS::ReturnCode_t set_int32_values(MemberId id, const Int32Seq& value);
DDS::ReturnCode_t get_uint32_values(UInt32Seq& value, MemberId id);
DDS::ReturnCode_t set_uint32_values(MemberId id, const UInt32Seq& value);
DDS::ReturnCode_t get_int8_values(Int8Seq& value, MemberId id);
DDS::ReturnCode_t set_int8_values(MemberId id, const Int8Seq& value);
DDS::ReturnCode_t get_uint8_values(UInt8Seq& value, MemberId id);
DDS::ReturnCode_t set_uint8_values(MemberId id, const UInt8Seq& value);
DDS::ReturnCode_t get_int16_values(Int16Seq& value, MemberId id);
DDS::ReturnCode_t set_int16_values(MemberId id, const Int16Seq& value);
DDS::ReturnCode_t get_uint16_values(UInt16Seq& value, MemberId id);
DDS::ReturnCode_t set_uint16_values(MemberId id, const UInt16Seq& value);
DDS::ReturnCode_t get_int64_values(Int64Seq& value, MemberId id);
DDS::ReturnCode_t set_int64_values(MemberId id, const Int64Seq& value);
DDS::ReturnCode_t get_uint64_values(UInt64Seq& value, MemberId id);
DDS::ReturnCode_t set_uint64_values(MemberId id, const UInt64Seq& value);
DDS::ReturnCode_t get_float32_values(Float32Seq& value, MemberId id);
DDS::ReturnCode_t set_float32_values(MemberId id, const Float32Seq& value);
DDS::ReturnCode_t get_float64_values(Float64Seq& value, MemberId id);
DDS::ReturnCode_t set_float64_values(MemberId id, const Float64Seq& value);
DDS::ReturnCode_t get_float128_values(Float128Seq& value, MemberId id);
DDS::ReturnCode_t set_float128_values(MemberId id, const Float128Seq& value);
DDS::ReturnCode_t get_char8_values(CharSeq& value, MemberId id);
DDS::ReturnCode_t set_char8_values(MemberId id, const CharSeq& value);
DDS::ReturnCode_t get_char16_values(WcharSeq& value, MemberId id);
DDS::ReturnCode_t set_char16_values(MemberId id, const WcharSeq& value);
DDS::ReturnCode_t get_byte_values(ByteSeq& value, MemberId id);
DDS::ReturnCode_t set_byte_values(MemberId id, const ByteSeq& value);
DDS::ReturnCode_t get_boolean_values(BooleanSeq& value, MemberId id);
DDS::ReturnCode_t set_boolean_values(MemberId id, const BooleanSeq& value);
DDS::ReturnCode_t get_string_values(StringSeq& value, MemberId id);
DDS::ReturnCode_t set_string_values(MemberId id, const StringSeq& value);
DDS::ReturnCode_t get_wstring_values(WstringSeq& value, MemberId id);
DDS::ReturnCode_t set_wstring_values(MemberId id, const WstringSeq& value);
DynamicType_ptr type();
```

## DynamicTypeSupport

```cpp
static DynamicTypeSupport_ptr create_type_support(DynamicType_ptr type);
static DDS::ReturnCode_t delete_type_support(DynamicTypeSupport_ptr type_support);
DDS::ReturnCode_t register_type(DDS::DomainParticipant_ptr participant, const char* type_name);
char* get_type_name();
```
