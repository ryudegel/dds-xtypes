// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/BindingDataReference.hpp>
#include <cmath>

namespace dds::xtypes::detail {

// 복합/소유/대여/조회 경로는 기존 NativeData와 LoanLease의 단일 권한과 budget을 유지한다.
// 작은 scalar read/write, selector validation, 템플릿 경로는 HPP에 남긴다.
Status BindingDataReference::create(const TypeRef& type,DataAccessLimits limits,OperationBudget& budget,
                         BindingDataReference& out) noexcept {
        ValueLayout layout;auto status=ValueLayout::compile(type,budget,layout);
        if(status!=Status::Ok) return status;
        NativeData root;status=NativeData::create(layout,{},limits,budget,root);
        return status==Status::Ok?make_root(std::move(root),budget,out):status;
    }

namespace {
unsigned signed_width(Kind k) noexcept {
    switch(k){
    case Kind::Int8:return 8;case Kind::Int16:return 16;
    case Kind::Int32:return 32;case Kind::Int64:return 64;
    default:return 0;
    }
}
unsigned unsigned_width(Kind k) noexcept {
    switch(k){
    case Kind::UInt8:return 8;case Kind::UInt16:return 16;
    case Kind::UInt32:return 32;case Kind::UInt64:return 64;
    default:return 0;
    }
}

// All allowed source significands fit exactly within binary128's 113 bits.
Binary128 widen_binary128(bool negative,std::uint64_t significand,int exponent) noexcept {
    Binary128 result{};
    if(negative)result.bits[0]=0x80;
    if(!significand)return result;
    unsigned leading=0;
    for(auto v=significand;v>1;v>>=1)++leading;
    const auto biased=static_cast<unsigned>(16383+exponent+static_cast<int>(leading));
    result.bits[0]|=static_cast<std::uint8_t>(biased>>8);
    result.bits[1]=static_cast<std::uint8_t>(biased);
    for(unsigned i=0;i<leading;++i)
        if((significand>>(leading-i-1))&1u)
            result.bits[2+i/8]|=static_cast<std::uint8_t>(0x80u>>(i%8));
    return result;
}
}

// Numeric conversion, independent of byte order and the host long double ABI.
// NaNs remain available through the raw accessor, including signaling/payload bits.
Status exact_float128(long double value,Binary128& out,OperationBudget& budget) noexcept {
    using Host=std::numeric_limits<long double>;
    if(!Host::is_iec559 || Host::radix!=2 || Host::digits>113 || std::isnan(value))
        return Status::Unsupported;
    const auto debit=budget.charge(113,1,0);if(debit!=Status::Ok)return debit;
    Binary128 bits{};
    if(std::signbit(value))bits.bits[0]=0x80;
    if(std::isinf(value)){
        bits.bits[0]|=0x7f;bits.bits[1]=0xff;
    }else if(value!=0){
        int exponent=0;
        auto fraction=std::frexp(std::fabs(value),&exponent);
        if(exponent>16384 || exponent< -16493)return Status::Unsupported;
        const int biased=exponent+16382;
        if(biased>0){
            bits.bits[0]|=static_cast<std::uint8_t>(biased>>8);
            bits.bits[1]=static_cast<std::uint8_t>(biased);
            fraction=fraction*2-1;
        }else fraction=std::ldexp(fraction,biased);
        for(unsigned i=0;i<112 && fraction!=0;++i){
            fraction*=2;
            if(fraction>=1){
                bits.bits[2+i/8]|=static_cast<std::uint8_t>(0x80u>>(i%8));
                fraction-=1;
            }
        }
        if(fraction!=0)return Status::Unsupported;
    }
    out=bits;return Status::Ok;
}

Status exact_float128(const Binary128& value,long double& out,OperationBudget& budget) noexcept {
    using Host=std::numeric_limits<long double>;
    if constexpr(!Host::is_iec559 || Host::radix!=2 || Host::digits>113)return Status::Unsupported;
    const auto debit=budget.charge(113,1,0);if(debit!=Status::Ok)return debit;
    const auto& b=value.bits;
    const int biased=((b[0]&0x7f)<<8)|b[1];
    const int power=(biased?biased:1)-16383;
    long double magnitude=0;
    int first=-1;
    for(int i=0;i<=112;++i){
        const bool set=i==0?biased!=0 && biased!=32767:
            (b[2+(i-1)/8]&(0x80u>>((i-1)%8)))!=0;
        if(!set)continue;
        if(first<0)first=i;
        if(biased==32767 || i-first>=Host::digits || power-i>=Host::max_exponent ||
           power-i<Host::min_exponent-Host::digits)return Status::Unsupported;
        magnitude+=std::ldexp(1.0L,power-i);
    }
    if(biased==32767)magnitude=Host::infinity();
    out=(b[0]&0x80)?-magnitude:magnitude;
    return Status::Ok;
}

Status BindingDataReference::promote_scalar(MemberId id,ValueInput& value,Kind requested,bool writing,
                                            OperationBudget& budget) const noexcept {
    View view{};auto status=inspect(view);if(status!=Status::Ok)return status;
    std::size_t slot=0;
    return promote_inspected(view,id,value,requested,writing,budget,slot);
}

Status BindingDataReference::promote_inspected(const View& view,MemberId id,ValueInput& value,
        Kind requested,bool writing,OperationBudget& budget,std::size_t& slot) noexcept {
    auto status=Status::Ok;
    const auto& p=*view.payload;
    const TypeSpec* spec=nullptr;
    if(view.kind==Kind::Structure || view.kind==Kind::Union || view.kind==Kind::Map){
        const auto* record=NativeData::record_at(p,view.id);if(!record)return Status::Error;
        if(record->map)spec=&NativeData::node_spec(p,record->map->value);
        else if(record->choice &&
                id==discriminator_id(std::get<UnionSpec>(NativeData::node_spec(p,record->node))))
            spec=&NativeData::node_spec(p,record->choice->resolved);
        else{
            status=NativeData::find_slot(p,*record,id,slot,budget);
            if(status!=Status::Ok)return status;
            spec=&NativeData::field_spec(p,record->aggregate.fields[slot]);
        }
    }else if(view.kind==Kind::Array || view.kind==Kind::Sequence){
        const auto* record=NativeData::record_at(p,view.id);
        std::uint32_t declared=0,resolved=0;bool compound=false;
        status=NativeData::collection_shape(p,record?record->node:p.layout.state_->resolved_root,
            declared,resolved,compound,budget);
        if(status!=Status::Ok)return status;
        spec=&NativeData::node_spec(p,resolved);
    }else if(view.kind==Kind::Bitset || (id!=self_id &&
             (view.kind==Kind::String8 || view.kind==Kind::String16 || view.kind==Kind::Bitmask)))
        return writing?Status::Ok:Status::InvalidArgument;
    else spec=&p.resolved_type.spec();
    return convert_access_value(*spec,value,requested,writing,budget);
}

Status BindingDataReference::convert_access_value(const TypeSpec& declaration,ValueInput& value,
        Kind requested,bool writing,OperationBudget& budget) noexcept {
    const auto* spec=&declaration;
    const auto declared=binding_kind(*spec);
    if(requested==declared)return Status::Ok;
    const auto status=budget.charge(1,1,0);if(status!=Status::Ok)return status;
    const auto target=writing?declared:requested;
    if(declared==Kind::Enum || declared==Kind::Bitmask){
        const bool ok=declared==Kind::Enum?signed_width(requested)>=std::get<EnumSpec>(*spec).bound:
            unsigned_width(requested)>=std::get<BitmaskSpec>(*spec).bound;
        if(!ok)return Status::InvalidArgument;
        value.kind=target;return Status::Ok;
    }
    const auto source=value.kind;
    const auto sw=signed_width(source),uw=unsigned_width(source);
    const auto ts=signed_width(target),tu=unsigned_width(target);
    const bool boolean=source==Kind::Boolean,byte=source==Kind::Byte;
    const bool character=source==Kind::Char8 || source==Kind::Char16;
    const bool floating=source==Kind::Float32 || source==Kind::Float64;
    if(!sw && !uw && !boolean && !byte && !character && !floating)return Status::InvalidArgument;
    const auto width=sw?sw:uw?uw:source==Kind::Char16?16u:boolean?1u:8u;
    const bool integral=!floating && ((ts && (ts>width || (byte && ts==8))) ||
        (tu && !sw && !character && (tu>width || (byte && tu==8))) ||
        (target==Kind::Char16 && (source==Kind::Char8 || byte)) ||
        (byte && (target==Kind::Char8 || target==Kind::Boolean)));
    const bool real=target==Kind::Float128 || (target==Kind::Float64 && source!=Kind::Float64 && width<=32) ||
        (target==Kind::Float32 && !floating && width<=16);
    if(!integral && !real)return Status::InvalidArgument;
    try {
        if(floating){
            const double number=source==Kind::Float32?static_cast<double>(std::get<float>(value.scalar)):
                std::get<double>(value.scalar);
            if(target==Kind::Float64)value.scalar=number;
            else{
                Binary128 bits{};
                if(!std::isfinite(number)){
                    bits.bits[0]=std::signbit(number)?0xff:0x7f;bits.bits[1]=0xff;
                    if(std::isnan(number))bits.bits[2]=0x80;
                }else{
                    int exp=0;
                    const auto fraction=std::frexp(std::fabs(number),&exp);
                    bits=widen_binary128(std::signbit(number),static_cast<std::uint64_t>(std::ldexp(fraction,53)),exp-53);
                }
                value.scalar=bits;
            }
        }else{
            const auto s=sw?std::get<std::int64_t>(value.scalar):std::int64_t{0};
            const auto u=sw?static_cast<std::uint64_t>(s):boolean?static_cast<std::uint64_t>(std::get<bool>(value.scalar)):
                std::get<std::uint64_t>(value.scalar);
            if(target==Kind::Float128)value.scalar=widen_binary128(s<0,s<0?std::uint64_t{0}-u:u,0);
            else if(target==Kind::Float64)value.scalar=sw?static_cast<double>(s):static_cast<double>(u);
            else if(target==Kind::Float32)value.scalar=sw?static_cast<float>(s):static_cast<float>(u);
            else if(target==Kind::Boolean){if(u>1)return Status::InvalidArgument;value.scalar=bool(u);}
            else if(ts){if(byte && ts==8 && u>127)return Status::InvalidArgument;value.scalar=sw?s:static_cast<std::int64_t>(u);}
            else value.scalar=u;
        }
        value.kind=target;return Status::Ok;
    }catch(...){return Status::InvalidArgument;}
}

Status BindingDataReference::member_by_name(std::string_view name,MemberId& out,OperationBudget& budget) const noexcept {
        View view{};auto status=inspect(view);
        if(status!=Status::Ok) return status;
        if(name.empty() && (is_primitive(view.kind) || view.kind==Kind::Enum)){
            status=budget.charge(1,0,0);if(status==Status::Ok)out=self_id;return status;
        }
        if(view.kind==Kind::Bitmask)return NativeData::mask_flag_name(*view.payload,view.id,{},name,out,budget);
        if(view.kind==Kind::Bitset){
            const auto* record=NativeData::record_at(*view.payload,view.id);
            if(!record)return Status::Error;
            return NativeData::bitfield_by_name(*view.payload,*record,name,out,budget);
        }
        if(view.kind==Kind::Map){
            const auto* record=NativeData::record_at(*view.payload,view.id);
            if(!record || !record->map)return Status::Error;
            MapKey key{};
            status=NativeData::parse_key_spec(NativeData::node_spec(*view.payload,record->map->key),name,budget,key);
            if(status!=Status::Ok)return status;
            std::size_t ordinal=0;
            FixedScalarValue prepared{};
            status=NativeData::find_map_entry(*view.payload,*record,key,ordinal,budget,nullptr,&prepared);
            if(status==Status::NotFound){
                auto* state=writable_state();
                if(!state || !state->limits.max_lookup_tokens)return Status::NotFound;
                const auto bound=view.payload->layout.state_->nodes[record->node].bound;
                if(bound && record->aggregate.fields.size()/2>=bound)return Status::LimitExceeded;
                const auto id=state->payload->next_map_id;
                if(id==self_id)return Status::LimitExceeded;
                DataMemberHandle handle{};
                status=NativeData::reserve_member(*state,
                    {state->storage_id,current_view(),0,state->revision,id},handle,budget,&key,record,&prepared);
                if(status==Status::Ok){
                    if(handle.public_id==id)++state->payload->next_map_id;
                    out=handle.public_id;
                }
                return status;
            }
            if(status!=Status::Ok)return status;
            out=record->aggregate.fields[2*ordinal].map_id;return Status::Ok;
        }
        if(view.kind!=Kind::Structure && view.kind!=Kind::Union)return Status::Unsupported;
        const auto& payload=*view.payload;
        const auto* record=NativeData::record_at(payload,view.id);
        if(!record) return Status::Error;
        if(view.kind==Kind::Union && name=="discriminator"){
            out=discriminator_id(std::get<UnionSpec>(NativeData::node_spec(payload,record->node)));return Status::Ok;
        }
        std::size_t slot=0;
        status=NativeData::find_named_slot(payload,*record,name,slot,budget);
        if(status==Status::Ok) out=NativeData::record_slots(payload,*record)[slot].member;
        return status;
    }

namespace {
// Implicit primitive types have no node in the containing declaration.
// Intern one immutable one-node snapshot per holder, independent of samples.
template<Kind K> TypeRef implicit_holder() {
    static const TypeRef type=[]{
        TypeArenaBuilder builder({{1,1},1000});
        builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{K});
        return TypeRef(builder.freeze(),0);
    }();
    return type;
}

TypeRef implicit_holder(Kind kind) {
    switch(kind){
    case Kind::Boolean:return implicit_holder<Kind::Boolean>();
    case Kind::Char8:return implicit_holder<Kind::Char8>();
    case Kind::Char16:return implicit_holder<Kind::Char16>();
    case Kind::Byte:return implicit_holder<Kind::Byte>();
    case Kind::Int8:return implicit_holder<Kind::Int8>();
    case Kind::UInt8:return implicit_holder<Kind::UInt8>();
    case Kind::Int16:return implicit_holder<Kind::Int16>();
    case Kind::UInt16:return implicit_holder<Kind::UInt16>();
    case Kind::Int32:return implicit_holder<Kind::Int32>();
    case Kind::UInt32:return implicit_holder<Kind::UInt32>();
    case Kind::Int64:return implicit_holder<Kind::Int64>();
    case Kind::UInt64:return implicit_holder<Kind::UInt64>();
    default:return {};
    }
}
}

Status BindingDataReference::describe_element(MemberId id,ElementDescriptor& out,
                                               OperationBudget& budget) const noexcept {
    View view{};
    auto st=inspect(view);if(st!=Status::Ok)return st;
    if(view.kind!=Kind::Array && view.kind!=Kind::Sequence && view.kind!=Kind::Map){
        if(id==self_id && (is_primitive(view.kind) || view.kind==Kind::Enum ||
           view.kind==Kind::Bitmask || view.kind==Kind::String8 || view.kind==Kind::String16)){
            TypeRef type;
            st=budget.charge(1,1,0);if(st!=Status::Ok)return st;
            st=view_type(type);if(st!=Status::Ok)return st;
            out={std::move(type),0,{}};return Status::Ok;
        }
        if(view.kind!=Kind::String8 && view.kind!=Kind::String16 &&
           view.kind!=Kind::Bitmask && view.kind!=Kind::Bitset)return Status::Unsupported;
        ValueInput unit{};
        st=read(id,unit,budget);if(st!=Status::Ok)return st;
        st=budget.charge(1,1,sizeof(TypeRef));if(st!=Status::Ok)return st;
        try{
            auto type=implicit_holder(unit.kind);
            if(!type)return Status::Unsupported;
            out={std::move(type),id,{}};return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(...){return Status::Error;}
    }
    // Map lookup converts the local ID copy to the current insertion index.
    st=validate_scalar_id(view,id,budget);if(st!=Status::Ok)return st;
    try{
        const auto& p=*view.payload;
        const auto* record=NativeData::record_at(p,view.id);
        const auto node=record?record->node:p.layout.state_->resolved_root;
        const auto element=p.layout.state_->nodes[node].element;
        if(!element)return Status::Error;
        const auto& spec=NativeData::node_spec(p,node);
        const auto flags=view.kind==Kind::Map?std::get<MapSpec>(spec).element_flags:
            view.kind==Kind::Array?std::get<ArraySpec>(spec).element_flags:
                                  std::get<SequenceSpec>(spec).element_flags;
        out={NativeData::declared_type(p,*element),id,flags};
        return Status::Ok;
    }catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(...){return Status::Error;}
}

Status BindingDataReference::describe(MemberId id,std::optional<MemberView>& out,OperationBudget& budget) const noexcept {
        View view{};auto status=inspect(view);
        if(status!=Status::Ok) return status;
        if(view.kind!=Kind::Structure && view.kind!=Kind::Union)return Status::Unsupported;
        const auto& payload=*view.payload;
        const auto* record=NativeData::record_at(payload,view.id);
        if(!record) return Status::Error;
        try {
            const auto& layout=*payload.layout.state_;
            if(view.kind==Kind::Union &&
               id==discriminator_id(std::get<UnionSpec>(NativeData::node_spec(payload,record->node)))){
                status=budget.charge(1,1,0);if(status!=Status::Ok)return status;
                out=MemberView(NativeData::declared_type(payload,record->node),AnnotationSiteKind::Discriminator,0,0);
                return Status::Ok;
            }
            std::size_t slot=0;status=NativeData::find_slot(payload,*record,id,slot,budget);
            if(status!=Status::Ok)return status;
            const auto& site=layout.member_sites[record->node][slot];
            const auto& declared=NativeData::record_slots(payload,*record)[slot];
            MemberView next(layout.model.related(site.owner),view.kind==Kind::Union?
                            AnnotationSiteKind::UnionBranch:AnnotationSiteKind::StructMember,
                            site.index,declared.declaration_index);
            out=std::move(next);return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

Status BindingDataReference::member_by_index(std::uint64_t index,MemberId& out,OperationBudget& budget) const noexcept {
        View view{};auto status=inspect(view);
        if(status!=Status::Ok) return status;
        if(view.kind==Kind::Structure) {
            const auto* record=NativeData::record_at(*view.payload,view.id);
            if(!record) return Status::Error;
            std::size_t slot=0;
            status=NativeData::find_present_slot(*view.payload,*record,index,slot,budget);
            if(status==Status::Ok) out=NativeData::record_slots(*view.payload,*record)[slot].member;
            return status;
        }
        if(view.kind==Kind::Union){
            const auto* record=NativeData::record_at(*view.payload,view.id);
            if(!record)return Status::Error;
            if(index==0){
                out=discriminator_id(std::get<UnionSpec>(NativeData::node_spec(*view.payload,record->node)));return Status::Ok;
            }
            if(index!=1)return Status::NotFound;
            std::optional<MemberId> active;
            status=NativeData::active_union_member(*view.payload,view.id,active,budget);
            if(status!=Status::Ok)return status;
            if(!active)return Status::NotFound;
            out=*active;return Status::Ok;
        }
        if(view.kind==Kind::Bitmask){
            const BitmaskSpec* mask=nullptr;std::uint64_t bits=0;
            status=NativeData::mask_value(*view.payload,view.id,{},mask,bits,budget);
            if(status!=Status::Ok)return status;
            if(index>=mask->bound)return Status::NotFound;
            out=static_cast<MemberId>(index);return Status::Ok;
        }
        if(view.kind==Kind::Bitset){
            const auto* record=NativeData::record_at(*view.payload,view.id);
            if(!record)return Status::Error;
            return NativeData::bitfield_by_index(*view.payload,*record,index,out,budget);
        }
        if(view.kind==Kind::String8 || view.kind==Kind::String16){
            std::size_t size=0;status=item_count(size,budget);if(status!=Status::Ok)return status;
            if(index>size)return Status::NotFound;
            const auto bound=std::get<StringSpec>(view.payload->resolved_type.spec()).bound;
            if(index==size && bound && size>=bound)return Status::LimitExceeded;
            if(index>=self_id)return Status::LimitExceeded;
            out=static_cast<MemberId>(index);return Status::Ok;
        }
        if(view.kind==Kind::Sequence || view.kind==Kind::Array || view.kind==Kind::Map) {
            status=budget.charge(1,1,0);if(status!=Status::Ok) return status;
            const auto count=NativeData::collection_size(*view.payload,view.id);
            if(!count || index>*count || (index==*count && view.kind!=Kind::Sequence))return Status::NotFound;
            if(view.kind==Kind::Map){
                const auto* record=NativeData::record_at(*view.payload,view.id);
                if(!record || !record->map)return Status::Error;
                out=record->aggregate.fields[2*static_cast<std::size_t>(index)].map_id;
                return Status::Ok;
            }
            if(index==*count){
                const auto* record=NativeData::record_at(*view.payload,view.id);
                const auto& layout=*view.payload->layout.state_;
                const auto bound=layout.nodes[record?record->node:layout.resolved_root].bound;
                if(bound && index>=bound)return Status::LimitExceeded;
            }
            if(index>=self_id) return Status::LimitExceeded;
            out=static_cast<MemberId>(index);return Status::Ok;
        }
        if(is_primitive(view.kind)||view.kind==Kind::Enum){
            status=budget.charge(1,1,0);if(status!=Status::Ok) return status;
            if(index) return Status::NotFound;
            out=self_id;return Status::Ok;
        }
        return Status::Unsupported;
    }

Status BindingDataReference::item_count(std::size_t& out,OperationBudget& budget) const noexcept {
        View view{};auto status=inspect(view);
        if(status!=Status::Ok) return status;
        if(is_primitive(view.kind)||view.kind==Kind::Enum){
            status=budget.charge(1,1,0);if(status!=Status::Ok) return status;
            out=1;return Status::Ok;
        }
        if(view.kind==Kind::String8 || view.kind==Kind::String16){
            status=budget.charge(1,0,0);if(status!=Status::Ok)return status;
            out=view.kind==Kind::String8?std::get<NativeData::Text8>(view.payload->value).size():
                std::get<NativeData::Text16>(view.payload->value).size();
            return Status::Ok;
        }
        if(const auto* root=std::get_if<Root>(&owner_)) return (*root)->item_count({},out,budget);
        return std::get<Lease>(owner_)->item_count({},out,budget);
    }

Status BindingDataReference::read_values(MemberId id,Kind kind,OperationBudget& budget,
                       std::vector<ValueInput>& out) const noexcept {
        ValueSelector path;const auto status=collection_selector(id,path,budget);
        if(status!=Status::Ok) return status;
        if(const auto* root=std::get_if<Root>(&owner_)) return (*root)->read_collection_as(path,kind,budget,out);
        return std::get<Lease>(owner_)->read_collection_as(path,kind,budget,out);
    }

Status BindingDataReference::write_values(MemberId id,const std::vector<ValueInput>& input,OperationBudget& budget) noexcept {
        ValueSelector path;const auto status=collection_selector(id,path,budget);
        if(status!=Status::Ok) return status;
        if(auto* root=std::get_if<Root>(&owner_)) return (*root)->replace_collection(path,input,budget);
        return std::get<Lease>(owner_)->replace_collection(path,input,budget);
    }

Status BindingDataReference::measure_bulk(MemberId id,BulkRequest request,std::size_t& needed,OperationBudget& budget) const noexcept {
        ValueSelector path;const auto status=collection_selector(id,path,budget);
        if(status!=Status::Ok) return status;
        if(const auto* root=std::get_if<Root>(&owner_)) return (*root)->measure_bulk(path,request,needed,budget);
        return std::get<Lease>(owner_)->measure_bulk(path,request,needed,budget);
    }

Status BindingDataReference::read_collection_block(MemberId id,BulkRequest request,MutableByteView output,
                                 BulkResult& result,OperationBudget& budget) const noexcept {
        ValueSelector path;const auto status=collection_selector(id,path,budget);
        if(status!=Status::Ok) return status;
        if(const auto* root=std::get_if<Root>(&owner_)) return (*root)->read_collection_block(path,request,output,result,budget);
        return std::get<Lease>(owner_)->read_collection_block(path,request,output,result,budget);
    }

Status BindingDataReference::write_collection_block(MemberId id,BulkRequest request,ByteView input,
                                  OperationBudget& budget) noexcept {
        ValueSelector path;const auto status=collection_selector(id,path,budget);
        if(status!=Status::Ok) return status;
        if(auto* root=std::get_if<Root>(&owner_)) return (*root)->write_collection_block(path,request,input,budget);
        return std::get<Lease>(owner_)->write_collection_block(path,request,input,budget);
    }

Status BindingDataReference::loan(MemberId id,LoanMode mode,BindingDataReference& out,OperationBudget& budget) noexcept {
        View view{};
        auto status=inspect(view);
        if(status!=Status::Ok)return status;
        ValueSelector path;
        const bool direct=view.kind==Kind::Structure || view.kind==Kind::Array || view.kind==Kind::Sequence;
        status=direct?validate_scalar_id(view,id,budget,sizeof(SelectorStep)):make_selector(view,id,path,budget);
        if(status!=Status::Ok)return status;
        if((!direct && path.path.empty()) || out)return Status::Precondition;
        status=budget.charge(1,1,sizeof(LoanLease));
        if(status!=Status::Ok) return status;
        try {
            const auto* root_owner=std::get_if<Root>(&owner_);
            const auto& state=root_owner?(*root_owner)->state_:std::get<Lease>(owner_)->control_;
            Lease next;
            if(state && state->loans.size()<state->cached_depth)
                next=std::move(state->returned[state->loans.size()]);
            if(!next)next=std::make_shared<LoanLease>();
            if(direct){
                const SelectorStep step=view.kind==Kind::Structure?
                    SelectorStep{MemberSelector{id}}:SelectorStep{IndexSelector{id}};
                status=LoanLease::mint(state,view.id,current_view(),path,mode,*next,budget,&step);
            }else if(auto* root=std::get_if<Root>(&owner_)) status=(*root)->loan(path,mode,*next,budget);
            else status=std::get<Lease>(owner_)->loan(path,mode,*next,budget);
            if(status==Status::Ok) out.owner_=std::move(next);
            return status;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

Status BindingDataReference::return_loan(BindingDataReference& child) noexcept {
        auto* lease=std::get_if<Lease>(&child.owner_);
        if(!lease) return Status::Precondition;
        Status status=Status::Precondition;
        if(auto* root=std::get_if<Root>(&owner_)) status=(*root)->return_loan(**lease);
        else if(auto* parent=std::get_if<Lease>(&owner_)) status=(*parent)->return_loan(**lease);
        if(status==Status::Ok){
            // release() has invalidated the token and dropped the control.
            // A copied binding must stay revoked across subsequent loans.
            const auto* owner=std::get_if<Root>(&owner_);
            const auto& state=owner?(*owner)->state_:std::get<Lease>(owner_)->control_;
            if(lease->use_count()==1 && state->loans.size()<state->cached_depth)
                state->returned[state->loans.size()]=std::move(*lease);
            child.owner_=std::monostate{};
        }
        return status;
    }

Status BindingDataReference::read_complex_copy(MemberId id,OperationBudget& budget,BindingDataReference& out) const noexcept {
        ValueSelector path;const auto selected=selector(id,path,budget);
        if(selected!=Status::Ok) return selected;
        NativeData candidate;
        const auto* root=std::get_if<Root>(&owner_);
        const auto status=root?(*root)->read_complex_copy(path,budget,candidate):
            std::get<Lease>(owner_)->read_complex_copy(path,budget,candidate);
        return status==Status::Ok?make_root(std::move(candidate),budget,out):status;
    }

Status BindingDataReference::write_complex_copy(MemberId id,const BindingDataReference& source,OperationBudget& budget) noexcept {
        const auto* owning_source=std::get_if<Root>(&source.owner_);
        const auto* leased_source=std::get_if<Lease>(&source.owner_);
        if((!owning_source || !*owning_source) && (!leased_source || !*leased_source))return Status::Precondition;
        ValueSelector path;
        View view{};
        auto status=inspect(view);if(status!=Status::Ok)return status;
        const auto selected=make_selector(view,id,path,budget);
        bool create=selected==Status::NotFound && (view.kind==Kind::Map ||
            (view.kind==Kind::Sequence && NativeData::collection_size(*view.payload,view.id)==id));
        if(selected!=Status::Ok && !create)return selected;
        if(view.kind==Kind::Union){
            const auto* record=NativeData::record_at(*view.payload,view.id);
            if(!record || !record->choice)return Status::Error;
            std::size_t slot=0;
            status=NativeData::find_slot(*view.payload,*record,id,slot,budget);
            if(status!=Status::Ok)return status;
            create=record->choice->active!=slot;
        }
        NativeData detached;
        const NativeData* input=owning_source?owning_source->get():nullptr;
        if(!input){
            // 활성 loan은 먼저 독립 사본을 만든다. 입력 lease 또는 권한을 대상에 이전하지 않는다.
            const auto copied=(*leased_source)->clone(budget,detached);
            if(copied!=Status::Ok)return copied;
            input=&detached;
        }
        if(create)return create_complex_member(view,id,*input,budget);
        // 대상의 기존 allocator/loan 및 동일 schema 규칙으로 완성 후보를 발행한다.
        if(auto* root=std::get_if<Root>(&owner_))return (*root)->write_complex_copy(path,*input,budget);
        return std::get<Lease>(owner_)->write_complex_copy(path,*input,budget);
    }

Status BindingDataReference::clone(OperationBudget& budget,BindingDataReference& out) const noexcept {
        NativeData copy;
        Status status=Status::Precondition;
        if(const auto* root=std::get_if<Root>(&owner_))status=(*root)->clone(budget,copy);
        else if(const auto* lease=std::get_if<Lease>(&owner_)){
            // 활성 복합 loan을 같은 권한으로 읽고 새 독립 root에만 발행한다.
            // 읽기 전용 loan 자체는 계속 읽기 전용이며 만료 loan에서 복사하지 않는다.
            status=(*lease)->clone(budget,copy);
        }
        return status==Status::Ok?make_root(std::move(copy),budget,out):status;
    }

// A missing compound member is built in a private candidate. No placeholder
// becomes visible on failure, including a failed copy after union selection.
Status BindingDataReference::create_complex_member(const View& view,MemberId id,
        const NativeData& input,OperationBudget& budget) noexcept {
    auto* state=writable_state();
    if(!state || !NativeData::available(input.state_))return Status::Precondition;
    if(state->revision==(std::numeric_limits<std::uint64_t>::max)())return Status::LimitExceeded;
    if(!budget.remaining().depth)return Status::BudgetExceeded;
    try{
        const auto& p=*view.payload;
        const auto& source=*input.state_->payload;
        if(!NativeData::record_at(source,1) && !NativeData::block_at(source,1))return Status::InvalidArgument;
        const auto* record=NativeData::record_at(p,view.id);
        if(!record)return Status::InvalidArgument;
        std::uint32_t node=0;
        std::size_t slot=0;
        ValueInput disc{};
        MapKey key{};
        Status st=Status::Ok;
        if(view.kind==Kind::Union){
            if(!record->choice)return Status::Error;
            st=NativeData::find_slot(p,*record,id,slot,budget);if(st!=Status::Ok)return st;
            node=NativeData::record_slots(p,*record)[slot].child;
            st=branch_discriminator(p,*record,slot,disc,budget);if(st!=Status::Ok)return st;
        }else{
            const auto element=p.layout.state_->nodes[record->node].element;
            if(!element)return Status::InvalidArgument;
            node=*element;
            if(view.kind==Kind::Map){
                st=reserved_key(view,id,key,budget);if(st!=Status::Ok)return st;
            }else if(view.kind!=Kind::Sequence || !record->elements || record->elements->size()!=id)
                return Status::InvalidArgument;
        }
        if(!NativeData::declared_type(p,node).same_snapshot(source.layout.model_type()))
            return Status::InvalidArgument;
        std::shared_ptr<NativeData::PayloadState> candidate;
        st=NativeData::prepare_payload_candidate(*state,budget,candidate);if(st!=Status::Ok)return st;
        const auto limit=state->limits.max_live_instances;
        std::uint64_t child=0;
        if(view.kind==Kind::Union){
            st=NativeData::select_union_candidate(*candidate,view.id,&disc,limit,state->account,budget,true,false);
            if(st!=Status::Ok)return st;
            const auto* parent=NativeData::record_at(*candidate,view.id);
            if(!parent || !parent->choice || parent->choice->active!=slot)return Status::Error;
            st=NativeData::member_child(*candidate,*parent,slot,child);
        }else if(view.kind==Kind::Map){
            st=NativeData::prepare_map_child(*candidate,view.id,key,limit,state->account,budget,child,true,true);
        }else{
            st=NativeData::resize_elements(*candidate,view.id,std::uint64_t{id}+1,limit,state->account,budget,true);
            if(st==Status::Ok)st=NativeData::lookup_collection_child(*candidate,view.id,id,child,budget);
        }
        if(st!=Status::Ok)return st;
        st=NativeData::reset_copy_target(*candidate,child,budget);if(st!=Status::Ok)return st;
        st=NativeData::copy_record_tree(*candidate,child,source,1,limit,state->account,budget);
        if(st!=Status::Ok)return st;
        state->payload.swap(candidate);++state->revision;return Status::Ok;
    }catch(const std::length_error&){return Status::LimitExceeded;}
     catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(...){return Status::Error;}
}

Status BindingDataReference::insert_reserved_key(const View& view,MemberId id,const ValueInput& input,
                                                       OperationBudget& budget) noexcept {
    MapKey key{};
    const auto st=reserved_key(view,id,key,budget);
    return st==Status::Ok?insert_map(key,input,budget):st;
}

Status BindingDataReference::reserved_key(const View& view,MemberId id,MapKey& out,OperationBudget& budget) const noexcept {
    auto* state=writable_state();if(!state)return Status::Precondition;
    if(!budget.remaining().depth)return Status::BudgetExceeded;
    const auto& tokens=state->reservations;
    auto st=budget.charge(1+tokens.size(),1,0);if(st!=Status::Ok)return st;
    for(const auto& token:tokens){
        if(!token.map_key || token.handle.public_id!=id || token.handle.view_id!=current_view())continue;
        if(token.handle.epoch!=state->revision)return Status::Precondition;
        ValueInput key{};
        st=NativeData::read_field_value(*view.payload,*token.map_key,key,budget);
        if(st!=Status::Ok)return st;
        out={key.kind,std::move(key.scalar)};return Status::Ok;
    }
    return Status::NotFound;
}

Status BindingDataReference::insert_map(const MapKey& key,const ValueInput& value,OperationBudget& budget) noexcept {
    if(auto* root=std::get_if<Root>(&owner_))return (*root)->insert_map({},key,value,budget);
    if(auto* loan=std::get_if<Lease>(&owner_))return (*loan)->insert_map({},key,value,budget);
    return Status::Precondition;
}

Status BindingDataReference::activate_branch(NativeData::StorageState& state,std::uint64_t instance,
        const NativeData::InstanceRecord& record,std::size_t slot,MemberId member,
        const ValueInput& value,OperationBudget& budget) noexcept {
    ValueInput disc{};
    const auto st=branch_discriminator(*state.payload,record,slot,disc,budget);
    return st==Status::Ok?NativeData::write_union_instance(state,instance,member,disc,value,budget):st;
}

Status BindingDataReference::branch_discriminator(const NativeData::PayloadState& p,
        const NativeData::InstanceRecord& record,std::size_t slot,ValueInput& out,OperationBudget& budget) noexcept {
    try {
        const auto& layout=*p.layout.state_;
        const auto node=layout.model_nodes[record.node];
        const auto& arena=*layout.model.arena();
        const auto& cases=arena.union_branch_at(node,slot).cases;
        const auto st=budget.charge(1,1,0);if(st!=Status::Ok)return st;
        if(cases.labels.empty() && (!cases.is_default || !arena.union_default_reachable(node)))
            return Status::NotFound;
        auto label=cases.labels.empty()?arena.union_default_discriminator(node):cases.labels.front();
        const auto& spec=NativeData::node_spec(p,record.choice->resolved);
        ValueInput disc{binding_kind(spec),false};
        if(cases.labels.empty() && arena.select_union_branch(node,label)!=slot){
            // A type's initial discriminator may select an explicit case. Search
            // for an unused value in declaration order for enums, then 0,-1,1,... for signed.
            const auto* enumeration=std::get_if<EnumSpec>(&spec);
            for(std::uint64_t i=0;;++i){
                const auto debit=budget.charge(1,1,0);if(debit!=Status::Ok)return debit;
                if(enumeration){
                    if(i>=enumeration->literals.size())return Status::NotFound;
                    label=std::int64_t{enumeration->literals[static_cast<std::size_t>(i)].value};
                }else if(signed_width(disc.kind)){
                    const auto n=static_cast<std::int64_t>(i/2);
                    label=i%2?-n-1:n;
                }else{
                    if(disc.kind==Kind::Char16 && i==0xd800u)i=0xe000u;
                    label=i;
                }
                if(arena.select_union_branch(node,label)==slot)break;
                if(i==(std::numeric_limits<std::uint64_t>::max)())return Status::NotFound;
            }
        }
        std::visit([&](auto raw){
            if(disc.kind==Kind::Boolean)disc.scalar=bool(raw);
            else if(disc.kind==Kind::Enum || signed_width(disc.kind))disc.scalar=static_cast<std::int64_t>(raw);
            else disc.scalar=static_cast<std::uint64_t>(raw);
        },label);
        out=std::move(disc);return Status::Ok;
    }catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(const std::invalid_argument&){return Status::InvalidArgument;}
     catch(...){return Status::Error;}
}

Status BindingDataReference::edit_text_unit(MemberId id,const ValueInput* value,OperationBudget& budget) noexcept {
    auto* state=writable_state();if(!state)return Status::Precondition;
    if(state->revision==(std::numeric_limits<std::uint64_t>::max)())return Status::LimitExceeded;
    auto& payload=*state->payload;
    const auto edit=[&](auto& text)->Status {
        using Storage=std::decay_t<decltype(text)>;
        using Char=typename Storage::value_type;
        constexpr bool narrow=std::is_same_v<Char,char>;
        if(id>text.size() || (!value && id==text.size()))return Status::NotFound;
        const auto bound=std::get<StringSpec>(payload.resolved_type.spec()).bound;
        if(id==text.size() && bound && text.size()>=bound)return Status::LimitExceeded;
        Char replacement{};
        if(value){
            const auto* raw=std::get_if<std::uint64_t>(&value->scalar);
            if(!raw || *raw>(narrow?255u:65535u) || !*raw ||
               value->kind!=(narrow?Kind::Char8:Kind::Char16))return Status::InvalidArgument;
            replacement=static_cast<Char>(*raw);
        }
        const auto n=text.size()+(id==text.size()?1u:0u);
        if(n>((std::numeric_limits<std::size_t>::max)()-1)/(3*sizeof(Char)))return Status::LimitExceeded;
        const auto st=budget.charge(1+3*n,n,n*sizeof(Char));if(st!=Status::Ok)return st;
        Storage candidate(text,text.get_allocator());
        if(id==candidate.size())candidate.push_back(replacement);
        else if(value)candidate[id]=replacement;
        else candidate.erase(id,1);
        const std::basic_string_view<Char> view(candidate.data(),candidate.size());
        if constexpr(narrow){
            if(!valid_utf8_no_nul(view))return Status::InvalidArgument;
        }else if(!valid_utf16_no_nul(view))return Status::InvalidArgument;
        text.swap(candidate);++state->revision;return Status::Ok;
    };
    try{
        if(payload.kind==Kind::String8)return edit(std::get<NativeData::Text8>(payload.value));
        if(payload.kind==Kind::String16)return edit(std::get<NativeData::Text16>(payload.value));
        return Status::Unsupported;
    }catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(const std::length_error&){return Status::LimitExceeded;}
     catch(...){return Status::Error;}
}

Status BindingDataReference::clear(ClearMode mode,MemberId id,OperationBudget& budget) noexcept {
    ValueSelector path;
    if(mode==ClearMode::Value){
        View view{};
        auto st=inspect(view);if(st!=Status::Ok)return st;
        if((view.kind==Kind::String8 || view.kind==Kind::String16) && id!=self_id)
            return edit_text_unit(id,nullptr,budget);
        if(view.kind==Kind::Bitmask && id!=self_id)return write(id,{Kind::Boolean,false},budget);
        if(view.kind==Kind::Bitset){
            ValueInput old{};
            st=read(id,old,budget);if(st!=Status::Ok)return st;
            if(std::holds_alternative<bool>(old.scalar))old.scalar=false;
            else if(std::holds_alternative<std::int64_t>(old.scalar))old.scalar=std::int64_t{0};
            else if(std::holds_alternative<std::uint64_t>(old.scalar))old.scalar=std::uint64_t{0};
            else return Status::Error;
            return write(id,old,budget);
        }
        st=make_selector(view,id,path,budget);if(st!=Status::Ok)return st;
    }else if(id!=self_id)return Status::InvalidArgument;
    if(auto* root=std::get_if<Root>(&owner_))return (*root)->clear(mode,path,budget);
    if(auto* loan=std::get_if<Lease>(&owner_))return (*loan)->clear(mode,path,budget);
    return Status::Precondition;
}

Status BindingDataReference::equals(const BindingDataReference& other,bool& out,OperationBudget& budget) const noexcept {
    const auto resolve=[](const BindingDataReference& ref,const NativeData::StorageState*& state,
                          const NativeData::LoanRecord*& active){
        if(const auto* root=std::get_if<Root>(&ref.owner_)){
            if(!*root || !NativeData::available((*root)->state_))return Status::Precondition;
            state=(*root)->state_.get();return Status::Ok;
        }
        const auto* lease=std::get_if<Lease>(&ref.owner_);
        if(!lease || !*lease || !(active=(*lease)->active()))return Status::Precondition;
        state=(*lease)->control_.get();return Status::Ok;
    };
    const NativeData::StorageState *left=nullptr,*right=nullptr;
    const NativeData::LoanRecord *lhs=nullptr,*rhs=nullptr;
    auto st=resolve(*this,left,lhs);if(st!=Status::Ok)return st;
    st=resolve(other,right,rhs);if(st!=Status::Ok)return st;
    return NativeData::equal_payload(*left,*right,out,budget,lhs,rhs);
}

Status BindingDataReference::erase_optional(MemberId id,OperationBudget& budget) noexcept {
        ValueSelector path;const auto status=selector(id,path,budget);
        if(status!=Status::Ok) return status;
        if(auto* root=std::get_if<Root>(&owner_)) return (*root)->erase(path,budget);
        return std::get<Lease>(owner_)->erase(path,budget);
    }

Status BindingDataReference::resize(std::size_t count,OperationBudget& budget) noexcept {
        if(auto* root=std::get_if<Root>(&owner_)) return (*root)->resize({},count,budget);
        if(auto* loan=std::get_if<Lease>(&owner_)) return (*loan)->resize({},count,budget);
        return Status::Precondition;
    }

} // namespace dds::xtypes::detail
