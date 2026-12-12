# Modern C++ 2012 — source-level signature review sheet
Source ptc-12-10-03.tar.gz (17 public +10 detail headers); API docs ptc-12-10-04.tar.gz (20 non-detail class pages, 73 table.memname entries including protected and UNBOUNDED), both reopened in this turn. Grouped source-level candidates below cover the documented entries; source-only APIs separately included. Not a compiled public header or ABI proof. Namespace dds::core::xtypes, explicit compatibility alias for historical dds::code::xtypes DynamicData. Reference/DELEGATE macro expansion and target Core exception ABI require actual integration headers.

## TDynamicData (9 documented)
```cpp
TDynamicData(const DynamicType& type);
uint32_t member_id(const std::string& name) const;
MemberType member_type(uint32_t id) const;
MemberType member_type(const std::string& name) const;
DynamicType type() const;
template<class T> void value(uint32_t mid,const T& v) const;
template<class T> T value(const std::string& mid,const T& v) const;
template<class T> T value(uint32_t mid) const;
template<class T> T value(const std::string& mid) const;
```
Original uint32_T corrected. Name setter returns T (source/doc), return accepted supplied value. Const handle permits sample mutation. Public Reference base candidate fixes implicit private base; self-include fixed. Four source free helper overloads value(DDT&,uint32_t,const T&)->void; value(const DDT&,const std::string&,const T&)->T; value(const DDT&,uint32_t)->T; value(const DDT&,const std::string&)->T. Additional loan/bulk/clone in separate extensions.

## Annotation classes (15 documented)
TAnnotation(); protected TAnnotation(const TypeKind&); TypeKind kind() const (original, conflicting AnnotationKind enum; explicit reviewer decision, no numeric cast). TIdAnnotation(uint32_t); uint32_t id() const. TKeyAnnotation(); TSharedAnnotation(); TNestedAnnotation(); TMustUnderstandAnnotation(); TBitsetAnnotation(); TBitBoundAnnotation(uint32_t); TExtensibilityAnnotation(ExtensibilityKind); ExtensibilityKind extensibility_kind() const; TVerbatimAnnotation(const std::string&); const std::string& verbatim_text() const.
Source free factories annotation::Id(uint32_t), Key(), Shared(), Nested(), Extensibility(ExtensibilityKind), Final(), Extensible(), Mutable(), MustUnderstand(), Verbatim(const std::string&), Bitset(), BitBound(uint32_t). BitBound original return BitsetAnnotation conflicts with TBitBoundAnnotation; propose BitBoundAnnotation and label source break. EXTENSIBLE -> APPENDABLE. No bitset/bitmask equivalence.

## Collections (11 documented)
TCollectionType protected (const std::string&,TypeKind), uint32_t bounds() const, const uint32_t UNBOUNDED=0xffffffff.
TMapType(const DynamicType&,const DynamicType&), same plus uint32_t, const DynamicType& key_type(), const DynamicType& value_type().
TSequenceType(const DynamicType&), (const DynamicType&,uint32_t), const DynamicType& key_type() const. Preserve legacy key_type spelling as element query; element_type() explicit extension. TStringType<CHAR_T,DELEGATE>(uint32_t); specialize base delegate as DELEGATE<CHAR_T>. Correct DyanmicType. Legacy sentinel maps unbounded, not finite 0xffffffff.
## TMemberType (8 documented)
```cpp
TMemberType(const std::string&,const DynamicType&);
TMemberType(const std::string&,const DynamicType&,const Annotation&);
template<class I> TMemberType(const std::string&,const DynamicType&,const I& begin,const I& end);
TMemberType(const std::string&,const DynamicType&,const std::vector<Annotation>&);
const std::string& name() const;
const DynamicType& type() const;
TMemberType add_annotation(const Annotation&);
TMemberType remove_annotation(const Annotation&);
```
Source free helpers isOptional/isShared/isKey/isMustUnderstand/isBitset/hasBitbound/getBitbound/hasId/getId(const TMemberType<T>&), bool except getBitbound/getId int32_t, checked range. Mutations return newly published delegate snapshot; original alias behavior review decision.
## TStructType (15 documented)
```cpp
TStructType(const std::string&);
TStructType(const std::string&,const TStructType&,const std::vector<MemberType>&);
template<class I> TStructType(const std::string&,const TStructType&,const I& begin,const I& end);
TStructType(const std::string&,const TStructType&,const std::vector<MemberType>&,const Annotation&);
TStructType(const std::string&,const TStructType&,const std::vector<MemberType>&,const std::vector<Annotation>&);
template<class A,class M> TStructType(const std::string&,const TStructType&,const M& mb,const M& me,const A& ab,const A& ae);
TStructType parent() const;
const std::vector<MemberType>& members() const;
const MemberType& member(uint32_t) const;
const MemberType& member(const std::string&) const;
const std::vector<Annotation>& annotations() const;
TStructType add_member(const MemberType&) const;
TStructType remove_member(const MemberType&) const;
TStructType add_annotation(const Annotation&) const;
TStructType remove_annotation(const Annotation&) const;
```
Duplicate iterator parameter names fixed. Source-only TStructForwardDeclaration(const std::string&) draft, not published TypeRef; base TDynamicType<DELEGATE> not invalid alias. isFinal/isExtensible/isMutable/isNested(const TStructType<T>&) bool. Borrowed references pinned by delegate, no temporaries.
## UnionType (11 documented)
```cpp
UnionType(const std::string&,const TPrimitiveType<T>&,const std::vector<UnionCase<T>>&);
UnionType(const std::string&,const TPrimitiveType<T>&,const std::vector<UnionCase<T>>&,const Annotation&);
UnionType(const std::string&,const TPrimitiveType<T>&,const std::vector<UnionCase<T>>&,const std::vector<Annotation>&);
const std::vector<UnionCase<T>>& members() const;
const MemberType& member(uint32_t) const;
const MemberType& member(const std::string&) const;
const std::vector<Annotation>& annotations() const;
UnionType add_member(const UnionCase<T>&) const;
UnionType remove_member(const UnionCase<T>&) const;
UnionType add_annotation(const Annotation&) const;
UnionType remove_annotation(const Annotation&) const;
```
Correct delegate template-template mismatch. Source-only UnionCase() default flag; UnionCase(T,const MemberType&); T discriminator(); const MemberType& member(). Default case no ordinary discriminator label, discriminator() Precondition candidate. Multiple labels/nonlegacy discriminator via native builder/extension. TUnionForwardDeclaration(const std::string&) draft.
## TypeProvider (3 documented), PrimitiveType (1 documented)
static DynamicType load_type(const std::string& uri); static std::vector<DynamicType> load_types(const std::string& uri); static DynamicType load_type(const std::string& uri,const std::string& name). Use explicit configured binding context, no hidden native provider/network. TPrimitiveType<T>(); source-only dynamic_type_traits<T>::TYPE_ID/NAME, PrimitiveType<T>(); correct constructor order, static t() most-vexing parse. Unsupported traits explicit.
## TDynamicType (source-only in inspected class page subset)
Protected TDynamicType(const std::string&,TypeKind); same plus const Annotation& or const std::vector<Annotation>&; template<class I> same plus const I& begin,const I& end; copy from const DynamicType& (DyamicType typo fixed); destructor. TypeKind kind() const; const std::string& name() const; const std::vector<Annotation>& annotations() const; bool operator==(const DynamicType&) const. Source free isPrimitiveType/isConstructedType/isCollectionType/isAggregationType(const TDynamicType<T>&). Explicit legacy Kind mapping; UINT8 distinct from Byte/Int8, CHAR_32 not 1.3, STRING width determined by template; forward declarations draft only. Reference macro/actual exception ABI not verified. 73 documented entries grouped (9+15+11+8+15+11+3+1); source-only items distinct, not claimed full independent conformance. 
