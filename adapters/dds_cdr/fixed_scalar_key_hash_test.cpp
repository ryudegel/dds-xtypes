// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <cmath>
#include <cstring>
#include "StaticKeyProjection.hpp"
#include "StaticUnionCodec.hpp"
#include "CanonicalKeyProjection.hpp"
#include "../../tests/test_check.hpp"

using namespace dds::xtypes::detail;
namespace {

NodeId add(TypeArenaBuilder& b,TypeSpec spec) {
    const auto id=b.reserve_node();b.define_node(id,std::move(spec));return id;
}
ValueSelector member(MemberId id){return ValueSelector{{MemberSelector{id}}};}
ValueInput integer(std::int32_t v){return {Kind::Int32,std::int64_t{v}};}
OperationBudget enough(){return OperationBudget({100000,100000,64,1024*1024});}
struct Command {std::int32_t tag,value;};
struct CommandCases {
    static constexpr bool discriminator_key=true;
    static std::optional<std::uint32_t> select(std::int32_t d) noexcept {
        if(d==7)return 1;
        return std::nullopt;
    }
};
struct PayloadCases : CommandCases {
    static constexpr bool discriminator_key=false;
    static constexpr bool reachable(std::uint32_t id) noexcept {return id==1;}
};
struct Envelope {Command command;};
struct Row {std::int32_t id,ignored;};
struct Rows {std::vector<Row> rows;};
struct Text {std::string name;};
constexpr DataAccessLimits cap{4,0,1,65536};
}
struct BaseKey {std::array<std::uint32_t,4> words;};
struct DerivedKey : BaseKey {
    using XTypesDirectBase=BaseKey;
    std::uint32_t ignored;
};
static void inherited_array(){
    using Codec=StaticFinalStructCodec<DerivedKey,StaticKeyArrayField<7,&BaseKey::words>,
                                                 StaticField<1,&DerivedKey::ignored>>;
    auto work=enough();
    const DerivedKey data{{{0x01020304,0x05060708,0x090a0b0c,0x0d0e0f10}},99};
    KeyHash expected{1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16},actual{};
    check(Codec::calculate_key_hash(data,16,work,actual)==Status::Ok && actual==expected);
    TypeArenaBuilder types({{8,12},10000});
    const auto u=add(types,PrimitiveSpec{Kind::UInt32});
    const auto words=add(types,ArraySpec{u,{4}});
    const auto base=add(types,StructSpec{"BaseKey",AggregateExt::Final,{},{{7,"words",words,true,false,true}}});
    const auto derived=add(types,StructSpec{"DerivedKey",AggregateExt::Final,base,{{1,"ignored",u}}});
    ValueLayout layout;
    check(ValueLayout::compile(TypeRef(types.freeze(),derived),work,layout)==Status::Ok);
    NativeData sample;
    check(NativeData::create(layout,{},cap,work,sample)==Status::Ok);
    for(unsigned i=0;i<4;++i)
        check(sample.write({{MemberSelector{7},IndexSelector{i}}},{Kind::UInt32,std::uint64_t{data.words[i]}},work)==Status::Ok);
    CanonicalKeyProjection keys;
    check(CanonicalKeyProjection::lower(layout,16,work,keys)==Status::Ok && keys.maximum_size()==16);
    BoundKeyHash bound;
    check(BoundKeyHash::bind(keys,layout,work,bound)==Status::Ok && !bound.uses_md5());
    actual={};
    check(bound.calculate(sample,work,actual)==Status::Ok && actual==expected);
    check(sample.write(member(1),{Kind::UInt32,std::uint64_t{123}},work)==Status::Ok);
    check(bound.calculate(sample,work,actual)==Status::Ok && actual==expected);
}
template<class T> static void floating_point_contract(Kind kind){
    struct Record {T value;};
    using Key=StaticFinalStructCodec<Record,StaticKeyField<1,&Record::value>>;
    using Codec=StaticScalarCodec<T>;
    TypeArenaBuilder types({{2,2},10000});
    const auto scalar=add(types,PrimitiveSpec{kind});
    const auto root=add(types,StructSpec{"Floating",AggregateExt::Final,{},{{1,"value",scalar,true,false,true}}});
    const auto arena=types.freeze();
    auto work=enough();
    ValueLayout layout,plain;
    check(ValueLayout::compile(TypeRef(arena,root),work,layout)==Status::Ok);
    check(ValueLayout::compile(TypeRef(arena,scalar),work,plain)==Status::Ok);
    NativeData sample,number;
    check(NativeData::create(layout,{},cap,work,sample)==Status::Ok);
    check(NativeData::create(plain,{},cap,work,number)==Status::Ok);
    CanonicalKeyProjection keys;
    check(CanonicalKeyProjection::lower(layout,16,work,keys)==Status::Ok);
    BoundKeyHash bound;
    check(BoundKeyHash::bind(keys,layout,work,bound)==Status::Ok);
    using E=dds::cdr::Endianness;
    using V=dds::cdr::CdrVersion;
    const T inf=std::numeric_limits<T>::infinity();
    for(T v:{T{0},-T{0},inf,-inf,std::numeric_limits<T>::quiet_NaN()}){
        check(sample.write(member(1),{kind,v},work)==Status::Ok);
        check(number.write({},{kind,v},work)==Status::Ok);
        KeyHash expected{},classic{},dynamic{};
        for(auto version:{V::XCDR1,V::XCDR2})for(auto endian:{E::BIG,E::LITTLE}){
            const StaticScalarProfile p{version,endian,16};
            std::vector<std::uint8_t> bytes;
            check(Codec::encode_atomic(v,p,work,bytes)==Status::Ok && bytes.size()==sizeof(T));
            T copy{};
            check(Codec::decode_bare_exact({bytes.data(),bytes.size()},p,copy,work)==Status::Ok);
            check(std::memcmp(&v,&copy,sizeof(T))==0);
            if(endian==E::BIG)std::copy(bytes.begin(),bytes.end(),expected.begin());
        }
        check(Key::calculate_key_hash({v},16,work,classic)==Status::Ok && classic==expected);
        check(bound.calculate(sample,work,dynamic)==Status::Ok && dynamic==expected);
        std::string diagnostic;
        check(Codec::print_data(v,64,work,diagnostic)==Status::Ok && !diagnostic.empty());
        for(auto syntax:{DataSyntax::Json,DataSyntax::Xml}){
            std::string token="prior";
            if(std::isfinite(v)){
                check(write_text(syntax,number,work,token)==Status::Ok);
                check(token==(std::signbit(v)?"-0":"0"));
                check(read_text(syntax,token,number,work)==Status::Ok);
            }else{
                check(write_text(syntax,number,work,token)==Status::Unsupported && token=="prior");
                check(read_text(syntax,diagnostic,number,work)==Status::Malformed);
            }
            ValueInput out{};
            check(number.read({},out,work)==Status::Ok && std::memcmp(&v,&std::get<T>(out.scalar),sizeof(T))==0);
        }
    }
}
int main(){
    floating_point_contract<float>(Kind::Float32);
    floating_point_contract<double>(Kind::Float64);
    inherited_array();
    {
        auto work=enough();
        TypeArenaBuilder types({{16,64},10000});
        const auto scalar=add(types,PrimitiveSpec{Kind::Int32});
        const auto command=add(types,UnionSpec{"Command",AggregateExt::Appendable,scalar,
            {{1,"value",scalar,{{DiscriminatorValue{std::int64_t{7}}}}}},true});
        const auto choice=add(types,UnionSpec{"Choice",AggregateExt::Final,scalar,
            {{1,"value",scalar,{{DiscriminatorValue{std::int64_t{7}}}}}},false});
        const auto envelope=add(types,StructSpec{"Envelope",AggregateExt::Final,{},{
            {2,"command",choice,true,false,true}}});
        const auto item=add(types,StructSpec{"Row",AggregateExt::Mutable,{},{
            {8,"ignored",scalar},{3,"id",scalar,true,false,true}}});
        const auto sequence=add(types,SequenceSpec{item,1});
        const auto rows=add(types,StructSpec{"Rows",AggregateExt::Final,{},{
            {4,"rows",sequence,true,false,true}}});
        const auto string=add(types,StringSpec{Kind::String8,0});
        const auto text=add(types,StructSpec{"Text",AggregateExt::Final,{},{
            {6,"name",string,true,false,true}}});
        auto arena=types.freeze();
        const auto compare=[&](NodeId root,const InitialValues& initial,const KeyHash& expected,bool infinite){
            ValueLayout layout;
            check(ValueLayout::compile(TypeRef(arena,root),work,layout)==Status::Ok);
            CanonicalKeyProjection projection;
            check(CanonicalKeyProjection::lower(layout,16,work,projection)==Status::Ok);
            BoundKeyHash binding;
            check(BoundKeyHash::bind(projection,layout,work,binding)==Status::Ok);
            check(binding.unbounded()==infinite && binding.uses_md5()==infinite);
            NativeData sample;
            check(NativeData::create(layout,initial,cap,work,sample)==Status::Ok);
            if(root==command)check(sample.write_union_branch({},1,integer(7),integer(91),work)==Status::Ok);
            if(root==envelope)check(sample.write_union_branch(member(2),1,integer(7),integer(91),work)==Status::Ok);
            check(binding.declared_maximum().has_value()!=infinite);
            KeyHash actual{};
            check(binding.calculate(sample,work,actual)==Status::Ok && actual==expected);
        };
        using U=StaticUnionCodec<Command,&Command::tag,CommandCases,StaticField<1,&Command::value>>;
        KeyHash hash{};
        check(U::calculate_key_hash({7,33},16,work,hash)==Status::Ok && (hash==KeyHash{0,0,0,7}));
        compare(command,{},hash,false);
        using Choice=StaticUnionCodec<Command,&Command::tag,PayloadCases,StaticField<1,&Command::value>>;
        using Nested=StaticKeyRecord<Envelope,StaticKeyPart<2,&Envelope::command,Choice>>;
        check(Choice::calculate_key_hash({7,91},16,work,hash)==Status::Precondition);
        check(Nested::calculate_key_hash({{7,91}},16,work,hash)==Status::Ok && (hash==KeyHash{0,0,0,7,0,0,0,91}));
        compare(envelope,{},hash,false);
        using Item=StaticKeyRecord<Row,StaticKeyPart<3,&Row::id,StaticKeyScalar<std::int32_t>>>;
        using List=StaticKeyRecord<Rows,StaticKeyPart<4,&Rows::rows,StaticKeyCollection<std::vector<Row>,Item,1>>>;
        check(List::calculate_key_hash(Rows{{{42,99}}},16,work,hash)==Status::Ok);
        check((hash==KeyHash{0,0,0,8,0,0,0,1,0,0,0,42}));
        compare(rows,{{ValueSelector{{MemberSelector{4},IndexSelector{0},MemberSelector{3}}},integer(42)}},hash,false);
        using Name=StaticKeyRecord<Text,StaticKeyPart<6,&Text::name,StaticKeyText<std::string>>>;
        check(Name::calculate_key_hash({"x"},16,work,hash)==Status::Ok);
        check(hash==finish_key_hash(std::string_view("\0\0\0\2x\0",6),std::nullopt));
        compare(text,{{member(6),{Kind::String8,std::string("x")}}},hash,true);
        const auto before=hash;
        check(Name::calculate_key_hash({"x"},5,work,hash)==Status::LimitExceeded && hash==before);
    }
    {
        TypeArenaBuilder types({{16,64},10000});
        const auto scalar=add(types,PrimitiveSpec{Kind::Int32});
        const auto map=add(types,MapSpec{scalar,scalar,2});
        add(types,StructSpec{"InvalidKey",AggregateExt::Final,{},{{1,"entries",map,true,false,true}}});
        bool rejected=false;
        try{(void)types.freeze();}catch(const std::invalid_argument&){rejected=true;}
        check(rejected);
    }
    {
        struct Pair {std::array<std::uint16_t,2> words;};
        using Codec=StaticFinalStructCodec<Pair,StaticKeyArrayField<1,&Pair::words>>;
        auto work=enough();
        KeyHash hash{};
        check(Codec::calculate_key_hash(Pair{{0x1234,0xabcd}},16,work,hash)==Status::Ok);
        check((hash==KeyHash{0x12,0x34,0xab,0xcd}));
        std::string printed="unchanged";
        check(Codec::print_data(Pair{{1,2}},3,work,printed)!=Status::Ok && printed=="unchanged");
        check(Codec::print_data(Pair{{1,2}},64,work,printed)==Status::Ok && printed=="{1: [1, 2]}");
        TypeArenaBuilder types({{16,64},10000});
        const auto mode=add(types,EnumSpec{"Mode",8,Extensibility::Final,{{"Off",0,true},{"On",1}}});
        const auto mask=add(types,BitmaskSpec{"Mask",8,Extensibility::Final,{{"Ready",7}}});
        const auto keyed=add(types,StructSpec{"Keyed",AggregateExt::Final,{},{
            {2,"flags",mask,true,false,true},{1,"mode",mode,true,false,true}}});
        ValueLayout model;
        check(ValueLayout::compile(TypeRef(types.freeze(),keyed),work,model)==Status::Ok);
        CanonicalKeyProjection keys;
        check(CanonicalKeyProjection::lower(model,16,work,keys)==Status::Ok && keys.maximum_size()==2);
        BoundKeyHash bound;
        check(BoundKeyHash::bind(keys,model,work,bound)==Status::Ok);
        NativeData data;
        check(NativeData::create(model,{{member(1),{Kind::Enum,std::int64_t{1}}},
              {member(2),{Kind::Bitmask,std::uint64_t{128}}}},cap,work,data)==Status::Ok);
        check(bound.calculate(data,work,hash)==Status::Ok && (hash==KeyHash{1,128}));
    }
    TypeArenaBuilder b({{16,64},10000});
    const auto p=add(b,PrimitiveSpec{Kind::Int32});
    const auto f=add(b,PrimitiveSpec{Kind::Boolean});
    const auto a=add(b,AliasSpec{"Number",p});
    const auto base=add(b,StructSpec{"Base",AggregateExt::Final,{},{
        {40,"n",a,true,false,true},{10,"flag",f,true,false,true},{1,"nonkey",p}}});
    const auto root=add(b,StructSpec{"Root",AggregateExt::Final,base,{{8,"other",p}}});
    const auto large=add(b,StructSpec{"Large",AggregateExt::Mutable,{},{
        {5,"e",p,true,false,true},{4,"d",p,true,false,true},{3,"c",p,true,false,true},
        {2,"b",p,true,false,true},{1,"a",p,true,false,true}}});
    const auto word=add(b,PrimitiveSpec{Kind::UInt16});
    const auto wide=add(b,PrimitiveSpec{Kind::UInt64});
    const auto origin=add(b,StructSpec{"Origin",AggregateExt::Final,{},{
        {40,"serial",wide,true,false,true},{10,"prefix",word,true,false,true}}});
    const auto derived=add(b,StructSpec{"Derived",AggregateExt::Final,origin,{{7,"ignored",p}}});
    const auto wrapper=add(b,StructSpec{"Wrapper",AggregateExt::Final,{},{{5,"inner",derived,true,false,true}}});
    const auto arena=b.freeze();const TypeRef type(arena,root);
    auto budget=enough();
    ValueLayout layout;
    check(ValueLayout::compile(type,budget,layout)==Status::Ok);
    CanonicalKeyProjection projection;
    check(CanonicalKeyProjection::lower(layout,65536,budget,projection)==Status::Ok);
    BoundKeyHash plan;
    check(BoundKeyHash::bind(projection,layout,budget,plan)==Status::Ok);
    check(plan.maximum_size()==8 && !plan.uses_md5());
    NativeData sample;
    check(NativeData::create(layout,{{member(40),integer(0x12345678)},
        {member(10),{Kind::Boolean,true}}},cap,budget,sample)==Status::Ok);
    const KeyHash expected{1,0,0,0,0x12,0x34,0x56,0x78};
    KeyHash result{};
    check(plan.calculate(sample,budget,result)==Status::Ok && result==expected);
    check(sample.write(member(1),integer(-1),budget)==Status::Ok);
    check(sample.write(member(8),integer(99),budget)==Status::Ok);
    check(plan.calculate(sample,budget,result)==Status::Ok && result==expected);
    // DAT authority blocks hash while a stage is active; legacy scalar loan
    // is not part of the approved compound-only loan contract.
    StagedWrite stage;
    check(sample.begin_write(layout,stage,budget)==Status::Ok);
    check(plan.calculate(sample,budget,result)==Status::Precondition && result==expected);
    stage.abort();
    check(sample.write(member(40),integer(-1),budget)==Status::Ok);
    const KeyHash changed{1,0,0,0,255,255,255,255};
    check(plan.calculate(sample,budget,result)==Status::Ok && result==changed);
    NativeData clone;
    check(sample.clone(budget,clone)==Status::Ok);
    check(plan.calculate(clone,budget,result)==Status::Ok && result==changed);
    ValueLayout foreign_layout;
    check(ValueLayout::compile(type.related(base),budget,foreign_layout)==Status::Ok);
    NativeData foreign;
    check(NativeData::create(foreign_layout,{},cap,budget,foreign)==Status::Ok);
    check(plan.calculate(foreign,budget,result)==Status::InvalidArgument && result==changed);
    // Even identical schema compiled into a separate layout is a foreign binding.
    check(ValueLayout::compile(type,budget,foreign_layout)==Status::Ok);
    check(NativeData::create(foreign_layout,{},cap,budget,foreign)==Status::Ok);
    check(plan.calculate(foreign,budget,result)==Status::InvalidArgument && result==changed);
    ConstBoundAccess read;check(sample.bind_read(layout,read)==Status::Ok);
    ValueInput value{};
    LayoutAddress foreign_slot{};
    check(foreign_layout.resolve_declared(40,foreign_slot)==Status::Ok);
    check(read.read_slot(1,foreign_slot,value,budget)==Status::InvalidArgument);
    LayoutAddress invalid_slot{};
    check(layout.resolve_declared(40,invalid_slot)==Status::Ok);
    invalid_slot.slot=999;
    check(read.read_slot(1,invalid_slot,value,budget)==Status::InvalidArgument);
    // MemberId order, XCDR2 alignment (4), big-endian, then zero fill.
    for(const auto target:{derived,wrapper}){
        ValueLayout key_layout;
        check(ValueLayout::compile(type.related(target),budget,key_layout)==Status::Ok);
        check(CanonicalKeyProjection::lower(key_layout,65536,budget,projection)==Status::Ok);
        BoundKeyHash key_plan;
        check(BoundKeyHash::bind(projection,key_layout,budget,key_plan)==Status::Ok);
        check(key_plan.maximum_size()==12 && !key_plan.uses_md5());
        const auto path=[&](MemberId id){
            return target==derived?member(id):ValueSelector{{MemberSelector{5},MemberSelector{id}}};
        };
        NativeData key_sample;
        check(NativeData::create(key_layout,{{path(10),{Kind::UInt16,std::uint64_t{0x1234}}},
            {path(40),{Kind::UInt64,std::uint64_t{0x0102030405060708ULL}}}},cap,budget,key_sample)==Status::Ok);
        const KeyHash reference{0x12,0x34,0,0,1,2,3,4,5,6,7,8};
        KeyHash actual{};
        check(key_plan.calculate(key_sample,budget,actual)==Status::Ok && actual==reference);
    }
    // Common projection separates schema size from execution cap.
    check(CanonicalKeyProjection::lower(layout,7,budget,projection)==Status::Ok);
    BoundKeyHash small;
    check(BoundKeyHash::bind(projection,layout,budget,small)==Status::Ok && small.maximum_size()==8);
    check(small.calculate(sample,budget,result)==Status::LimitExceeded && result==changed);
    ValueLayout large_layout;
    check(ValueLayout::compile(type.related(large),budget,large_layout)==Status::Ok);
    check(CanonicalKeyProjection::lower(large_layout,65536,budget,projection)==Status::Ok);
    BoundKeyHash big;
    check(BoundKeyHash::bind(projection,large_layout,budget,big)==Status::Ok);
    check(big.maximum_size()==20 && big.uses_md5());
    NativeData large_sample;
    check(NativeData::create(large_layout,{},cap,budget,large_sample)==Status::Ok);
    for(std::uint32_t i=1;i<=5;++i)
        check(large_sample.write(member(i),integer(static_cast<std::int32_t>(i)),budget)==Status::Ok);
    const KeyHash md5{0x43,0x21,0xf7,0x28,0x8e,0x52,0x1a,0xa6,0x2a,0xee,0x27,0x45,0xf3,0xf8,0xd9,0x2b};
    check(big.calculate(large_sample,budget,result)==Status::Ok && result==md5);
}
