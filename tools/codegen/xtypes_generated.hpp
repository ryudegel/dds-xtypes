// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
// Static operations shared by Python-emitted headers. No run-time IDL loading
// or DynamicData conversion is used on the sample path.
#if __has_include(<dds/xtypes/wire/NativeSequence.hpp>)
#include <dds/xtypes/wire/NativeSequence.hpp>
#else
#include "NativeSequence.hpp"
#endif
#include <dds/cdr/AggregateCodec.h>
#include <dds/cdr/CdrSizeCalculator.h>
#include <dds/cdr/CollectionCodec.h>
#include <dds/cdr/ValueCodec.h>
#include <dds/cdr/Xcdr1Codec.h>
#include <dds/xtypes/detail/KeyHash.hpp>
#include <algorithm>
#include <array>
#include <cstring>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace xtypes_gen {
namespace c=::dds::cdr;
using Version=c::CdrVersion;
using Endian=c::Endianness;
using Ext=c::Extensibility;
using Buffer=c::CdrBuffer;
using Aggregate=c::AggregateCodec;
using Collection=c::CollectionCodec;
using CK=c::CollectionKind;
using VC=c::ValueCodec;
using Bytes=std::vector<std::uint8_t>;
constexpr std::size_t byte_limit=64u*1024*1024;
constexpr std::size_t item_limit=4u*1024*1024;
struct Size {
    Version version;
    c::CdrSizeCalculator calc;
    std::size_t left=item_limit;
    explicit Size(Version v):version(v),calc(v,byte_limit){}
    bool take(std::size_t n){if(n>left)return false;left-=n;return true;}
};
struct Read {
    Buffer& b;
    std::size_t left=byte_limit;
    // Fixed primitive arrays have no callback per element. Budget their bytes
    // independently of dynamic allocations and callback work.
    std::size_t fixed_left=byte_limit;
    bool take(std::size_t n){if(n>left)return false;left-=n;return true;}
};
struct Composite {static constexpr bool primitive=false;};
template<class T> struct Scalar {
    using value=T;
    static constexpr bool primitive=true;
    static bool size(Size& s,const T*){return s.calc.scalar(sizeof(T));}
    static bool write(Buffer& b,const T& v){
        if constexpr(std::is_same_v<T,bool>)return VC::write_bool(b,v);
        else return b.write_scalar(&v,sizeof(T));
    }
    static bool read(Read& r,T& v){
        if constexpr(std::is_same_v<T,bool>)return VC::read_bool(r.b,v);
        else return r.b.read_scalar(&v,sizeof(T));
    }
};
template<class T,unsigned Bits,bool Mask,std::int64_t... Valid> struct Enum : Composite {
    using value=T;
    static bool valid(T x){
        if constexpr(Mask)return (static_cast<std::uint64_t>(x) >> (Bits-1))<=1;
        else return ((static_cast<std::int64_t>(x)==Valid)||...);
    }
    static bool size(Size& s,const T* p){
        return (!p||valid(*p)) && (Mask?s.calc.bitmask_value(Bits):s.calc.enum_value(Bits));
    }
    static bool write(Buffer& b,const T& v){
        if(!valid(v))return false;
        if constexpr(Mask)return VC::write_bitmask(b,static_cast<std::uint64_t>(v),Bits);
        else return VC::write_enum(b,static_cast<std::int32_t>(v),Bits);
    }
    static bool read(Read& r,T& v){
        if constexpr(Mask){
            std::uint64_t x=0;if(!VC::read_bitmask(r.b,x,Bits))return false;
            v=static_cast<T>(x);
        }else{
            std::int32_t x=0;if(!VC::read_enum(r.b,x,Bits))return false;
            v=static_cast<T>(x);
        }
        return valid(v);
    }
};
template<bool Wide,std::size_t Bound> struct Text : Composite {
    using value=std::conditional_t<Wide,std::u16string,std::string>;
    static constexpr auto limit=Bound?Bound:byte_limit;
    static bool size(Size& s,const value* p){
        if(!p&&!Bound)return false;
        auto n=p?p->size():Bound;
        return n<=limit && (Wide?s.calc.wstring(n):s.calc.string(n));
    }
    static bool write(Buffer& b,const value& v){
        if constexpr(Wide)return VC::write_wstring(b,v,limit);
        else return VC::write_string(b,v,limit);
    }
    static bool read(Read& r,value& v){
        if constexpr(Wide)return VC::read_wstring(r.b,v,limit);
        else return VC::read_string(r.b,v,limit);
    }
};
template<class T>
bool unpack_at(const std::uint8_t* src,std::size_t size,std::size_t offset,T& out) noexcept {
    const auto value=VC::read_native_at<T>(src,size,offset);
    if(!value)return false;
    out=*value;
    return true;
}
template<class T> struct Record;
template<class E,class=void> struct Packed {static constexpr std::size_t width=0;};
template<class T> struct Packed<Record<T>,std::void_t<decltype(T::xt_packed_width)>> {
    static constexpr std::size_t width=T::xt_packed_width;
};
template<class T,class=void> struct DelimitedSize {static constexpr std::uint32_t value=0;};
template<class T> struct DelimitedSize<T,std::void_t<decltype(T::xt_body_size_v2)>> {
    static constexpr std::uint32_t value=T::xt_body_size_v2;
};
template<class T,class=void> struct PackedDelimiter : std::false_type {};
template<class T> struct PackedDelimiter<T,std::void_t<decltype(&T::xt_pack_delimited)>>
    : std::is_same<decltype(&T::xt_pack_delimited),bool(T::*)(std::uint8_t*,std::size_t) const noexcept> {};
template<class T,class=void> struct PackedChildren : std::false_type {};
template<class T> struct PackedChildren<T,std::void_t<decltype(&T::xt_pack_children_v2)>>
    : std::is_same<decltype(&T::xt_pack_children_v2),bool(T::*)(std::uint8_t*,std::size_t) const noexcept> {};
template<class T,class=void> struct ReadDelimitedBody : std::false_type {};
template<class T> struct ReadDelimitedBody<T,std::void_t<decltype(&T::xt_read_body_v2)>>
    : std::is_same<decltype(&T::xt_read_body_v2),bool(T::*)(const std::uint8_t*,std::size_t,std::size_t&) noexcept> {};
// Previously emitted headers provide xt_pack only.
template<class T,class=void> struct ReadDelimitedChildren : std::false_type {};
template<class T> struct ReadDelimitedChildren<T,std::void_t<decltype(&T::xt_read_children_v2)>>
    : std::is_same<decltype(&T::xt_read_children_v2),bool(T::*)(const std::uint8_t*,std::size_t,std::size_t&) noexcept> {};
// Called only for a generated, range-checked offset in a native XCDR2 root.
// An extended leaf shifts later members. Let Core locate them in that case.
template<class T> bool read_leaf_v2(const std::uint8_t* src,std::uint32_t expected,
                                    T& value,std::size_t& fixed_left) noexcept {
    static_assert(ReadDelimitedBody<T>::value);
    std::uint32_t length;
    std::memcpy(&length,src,4);
    return length==expected && value.xt_read_body_v2(src+4,length,fixed_left);
}
template<class T,class=void> struct CanUnpack : std::false_type {};
template<class T> struct CanUnpack<T,std::void_t<decltype(&T::xt_unpack)>> : std::true_type {};
template<class T,class=void> struct CanReadRows : std::false_type {};
template<class T> struct CanReadRows<T,std::void_t<decltype(&T::xt_unpack_rows)>>
    : std::is_invocable_r<bool,decltype(&T::xt_unpack_rows),const std::uint8_t*,std::size_t,
                          std::size_t,std::vector<T>&> {};
// Previously generated headers and unmarked mappings use the original path.
template<class T,class=void> struct KnownSequenceLength : std::false_type {};
template<class T> struct KnownSequenceLength<T,std::void_t<decltype(T::xt_known_sequence_length)>>
    : std::bool_constant<T::xt_known_sequence_length> {};
using NativeSequence=::dds::xtypes::detail::NativeSequence;
template<class E,std::size_t N,bool Fixed> struct List : Composite {
    using T=typename E::value;
    using value=std::conditional_t<Fixed,std::array<T,N>,std::vector<T>>;
    static constexpr auto kind=Fixed?CK::ARRAY:CK::SEQUENCE;
    static constexpr auto limit=N?N:item_limit;
    static constexpr bool bulk=E::primitive && !std::is_same_v<T,bool>;
    static bool size(Size& s,const value* p){
        if(!p && !N)return false;
        const auto n=p?p->size():N;
        if(n>limit)return false;
        if constexpr(!Fixed || !bulk){
            if(!s.take(n))return false;
        }
        if constexpr(E::primitive){
            return Fixed?s.calc.array(n,sizeof(T)):s.calc.sequence(n,sizeof(T));
        }else{
            if((s.version==Version::XCDR2&&!s.calc.dheader()) || (!Fixed&&!s.calc.scalar(4)))return false;
            if constexpr(!Fixed && Packed<E>::width!=0)
                return NativeSequence::measure(s.calc,s.version,n,T::xt_first_width,Packed<E>::width);
            for(std::size_t i=0;i<n;++i)if(!E::size(s,p?&(*p)[i]:nullptr))return false;
            return true;
        }
    }
    static bool write(Buffer& b,const value& v){
        if(v.size()>limit)return false;
        if constexpr(!Fixed && Packed<E>::width!=0){
            if(VC::native_order(b.endianness()))
                return NativeSequence::write<Packed<E>::width,KnownSequenceLength<T>::value>(b,v.size(),T::xt_first_width,Packed<E>::width,
                    [&](std::size_t i,std::uint8_t* dst){return v[i].xt_pack(dst,Packed<E>::width);});
        }
        if constexpr(bulk){
            if constexpr(!Fixed){
                auto n=static_cast<std::uint32_t>(v.size());
                if(!b.write_scalar(&n,4))return false;
            }
            return v.empty()||VC::write_primitive_array(b,v.data(),v.size(),sizeof(T));
        }else{
            auto* data=&v;
            return Collection::write(b,kind,E::primitive,v.size(),limit,
                [](Buffer& stream,std::size_t i,void* ctx){
                    return E::write(stream,(**static_cast<const value**>(ctx))[i]);
                },&data);
        }
    }
    // Read only into the unpublished sample. The first scalar establishes
    // the actual CDR origin. Subsequent rows have a fixed wire stride.
    static bool read_rows(Read& r,value& v,bool delimited,std::uint32_t count){
        auto& b=r.b;
        if(count>limit||!b.consume_elements(count))return false;
        if(!count)return !delimited||!b.remaining();
        Buffer::ReadTransaction rows(b);
        if(!b.depth_valid())return false; // one FINAL aggregate below the sequence
        constexpr auto width=Packed<E>::width;
        constexpr auto first=T::xt_first_width;
        const auto stride=width+NativeSequence::gap(b.version(),first,width);
        // XCDR2 aligns the count to four, so a four-byte-multiple
        // stride starts immediately. Retain Core's scope and depth guards.
        if constexpr(width%4==0 && CanReadRows<T>::value){
            if(delimited){
                const auto span=b.remaining();
                if(count>span/width || count*width!=span || count>r.left/sizeof(T))return false;
                const auto start=b.position();
                r.left-=count*sizeof(T);
                v.resize(count);
                return rows.commit(T::xt_unpack_rows(b.input_data()+start,span,width,v) &&
                                   b.seek(start+span));
            }
        }
        std::uint8_t aligned[8];
        if(!b.read_scalar(aligned,first)||b.remaining()<width-first)return false;
        const auto start=b.position()-first;
        const auto tail=b.remaining()-(width-first);
        if(count-1>tail/stride || (delimited && (count-1)*stride!=tail))return false;
        if(count>r.left/sizeof(T))return false;
        r.left-=count*sizeof(T);
        v.resize(count);
        const auto* src=b.input_data()+start;
        const auto span=(count-1)*stride+width;
        if constexpr(CanReadRows<T>::value){
            if(!T::xt_unpack_rows(src,span,stride,v))return false;
        }else{
            for(std::size_t i=0;i<count;++i)
                if(!v[i].xt_unpack(src+i*stride,width))return false;
        }
        return rows.commit(b.seek(start+span));
    }
    static bool read(Read& r,value& v){
        if constexpr(!Fixed && Packed<E>::width!=0 && CanUnpack<T>::value){
            if(VC::native_order(r.b.endianness())){
                Buffer::ReadTransaction tx(r.b);
                if(!r.b.depth_valid())return false;
                if(r.b.version()==Version::XCDR1){
                    std::uint32_t count;
                    return tx.commit(r.b.read_scalar(&count,4) && read_rows(r,v,false,count));
                }
                // DHEADER and element count are adjacent 32-bit words. The
                // sequence transaction owns rollback, including the budget.
                std::uint32_t header[2];
                if(r.b.version()!=Version::XCDR2 || !r.b.read_array(header,2,4) ||
                   header[0]<4 || header[0]-4>r.b.remaining())return false;
                if(!header[1])return tx.commit(header[0]==4 && r.b.consume_elements(0));
                bool ok=false;
                {
                    Buffer::ScopedReadLimit scope(r.b,r.b.position()+(header[0]-4));
                    ok=scope.valid() && read_rows(r,v,true,header[1]);
                }
                return tx.commit(ok);
            }
        }
        if constexpr(bulk){
            if constexpr(!Fixed){
                std::uint32_t n=0;
                if(!r.b.read_scalar(&n,4)||n>limit||n>r.b.remaining()/sizeof(T)||!r.b.consume_elements(n)||!r.take(n*sizeof(T)))return false;
                v.resize(n);
            }else{
                if(N>r.fixed_left/sizeof(T))return false;
                r.fixed_left-=N*sizeof(T);
            }
            // Core checks width, aligned extent and aliasing before copying.
            return v.empty()||r.b.read_array(v.data(),v.size(),sizeof(T));
        }else{
            struct State { Read& r; value& data; } state{r,v};
            std::size_t count=0;
            return Collection::read(r.b,kind,E::primitive,Fixed?N:0,limit,
                [](Buffer&,std::size_t i,void* ctx){
                    auto& st=*static_cast<State*>(ctx);
                    if constexpr(Fixed)return E::read(st.r,st.data[i]);
                    else{
                        if(!st.r.take(sizeof(T)))return false;
                        if constexpr(std::is_same_v<T,bool>){
                            bool x=false;if(!E::read(st.r,x))return false;
                            st.data.push_back(x);return true;
                        }else return E::read(st.r,st.data.emplace_back());
                    }
                },&state,count);
        }
    }
};
template<class K,class V,std::size_t Bound> struct Dictionary : Composite {
    using value=std::map<typename K::value,typename V::value>;
    static constexpr bool plain=K::primitive&&V::primitive;
    static constexpr auto limit=Bound?Bound:item_limit;
    static bool size(Size& s,const value* p){
        if(!p&&!Bound)return false;
        const auto n=p?p->size():Bound;
        if(n>limit||!s.take(n))return false;
        if(!plain&&s.version==Version::XCDR2){if(!s.calc.dheader())return false;}
        else if(!s.calc.scalar(4))return false;
        if(p){
            for(const auto& entry:*p)if(!K::size(s,&entry.first)||!V::size(s,&entry.second))return false;
        }else for(std::size_t i=0;i<n;++i)if(!K::size(s,nullptr)||!V::size(s,nullptr))return false;
        return true;
    }
    static bool write(Buffer& b,const value& v){
        auto it=v.begin();
        return Collection::write(b,CK::MAP,plain,v.size(),limit,[](Buffer& stream,std::size_t,void* ctx){
            auto& pos=*static_cast<typename value::const_iterator*>(ctx);
            const auto& entry=*pos++;
            return K::write(stream,entry.first)&&V::write(stream,entry.second);
        },&it);
    }
    static bool read(Read& r,value& v){
        struct State { Read& r; value& data; } state{r,v};
        std::size_t count=0;
        return Collection::read(r.b,CK::MAP,plain,0,limit,[](Buffer&,std::size_t,void* ctx){
            auto& st=*static_cast<State*>(ctx);
            if(!st.r.take(sizeof(typename value::value_type)+4*sizeof(void*)))return false;
            typename K::value key{};
            if(!K::read(st.r,key))return false;
            auto entry=st.data.try_emplace(std::move(key));
            return entry.second && V::read(st.r,entry.first->second);
        },&state,count);
    }
};

template<class Fields,class Fn> bool each(Fields fields,Fn fn){
    return std::apply([&](auto... f){return (fn(f)&&...);},fields);
}
template<class S,auto Ptr,std::uint32_t Id,bool Optional,bool Must> struct Field {
    using V=typename S::value;
    static constexpr bool optional=Optional;
    static constexpr auto id=Id;
    template<class T> static const V* get(const T* t){
        if(!t)return nullptr;
        if constexpr(Optional)return (t->*Ptr)?&*(t->*Ptr):nullptr;
        else return &(t->*Ptr);
    }
    template<class T> static bool size(Size& s,const T* t,bool mut){
        const auto* p=get(t);
        const bool absent=t&&!p;
        if(mut){
            if(absent)return true;
            if(!s.calc.sized_member_header(Id))return false;
            if(s.version==Version::XCDR1){
                c::CdrSizeCalculator::ScopedOrigin local(s.calc);
                return S::size(s,p);
            }
        }else if constexpr(Optional){
            if(s.version==Version::XCDR1){
                Size inner(s.version);
                if(!absent&&!S::size(inner,p))return false;
                return s.calc.parameter_header(Id,static_cast<std::uint32_t>(inner.calc.size())) &&
                       s.calc.bytes(inner.calc.size());
            }
            if(!s.calc.optional_xcdr2())return false;
            if(absent)return true;
        }
        return S::size(s,p);
    }
    template<class T> static bool write(Buffer& b,const T& t,bool mut){
        auto p=get(&t);
        auto body=[](Buffer& buf,void* x){return S::write(buf,**static_cast<const V**>(x));};
        if(mut)return !p || Aggregate::write_mutable_member_sized(b,Id,Must,body,&p);
        if constexpr(Optional){
            if(b.version()==Version::XCDR1){
                Size inner(b.version());
                if(p&&!S::size(inner,p))return false;
                return Aggregate::write_optional_xcdr1(b,Id,p!=nullptr,
                    static_cast<std::uint32_t>(inner.calc.size()),body,&p,Must);
            }
            return Aggregate::write_optional(b,p!=nullptr,body,&p);
        }else return S::write(b,*p);
    }
    template<class T> static bool read(Read& r,T& t,bool mut){
        auto& v=t.*Ptr;
        if constexpr(Optional){
            if(mut)return S::read(r,v.emplace());
            struct Context {Read& r;std::optional<V>& out;} ctx{r,v};
            auto body=[](Buffer&,void* x){
                auto& a=*static_cast<Context*>(x);
                return S::read(a.r,a.out.emplace());
            };
            bool present=false;
            return r.b.version()==Version::XCDR1?
                Aggregate::read_optional_xcdr1(r.b,Id,present,body,&ctx):
                Aggregate::read_optional(r.b,present,body,&ctx);
        }else return S::read(r,v);
    }
};
// Delay schema lookup until the definition of a recursive aggregate is visible.
template<class T> struct Deferred : Composite {
    using value=T;
    inline static thread_local unsigned depth=0;
    struct Guard { Guard(){++depth;} ~Guard(){--depth;} };
    static bool size(Size& s,const T* p){
        Guard guard;
        using S=typename T::xt_schema;
        return depth<=64 && (p || depth==1) && S::size(s,p);
    }
    static bool write(Buffer& b,const T& v){
        Guard guard;
        using S=typename T::xt_schema;
        return depth<=64 && S::write(b,v);
    }
    static bool read(Read& r,T& v){
        Guard guard;
        using S=typename T::xt_schema;
        return depth<=64 && S::read(r,v);
    }
};
template<class S> struct External : Composite {
    using T=typename S::value;
    using value=std::shared_ptr<T>;
    static bool size(Size& s,const value* p){return (!p || *p) && S::size(s,p?p->get():nullptr);}
    static bool write(Buffer& b,const value& p){return p && S::write(b,*p);}
    static bool read(Read& r,value& p){
        if(!r.take(sizeof(T)))return false;
        auto candidate=std::make_shared<T>();
        if(!S::read(r,*candidate))return false;
        p=std::move(candidate);
        return true;
    }
};
template<class T> struct KeyRecord : Composite {
    using value=T;
    static bool size(Size& s,const T* p){
        return each(T::xt_keys(),[&](auto f){return f.size(s,p,false);});
    }
    static bool write(Buffer& b,const T& t){
        return each(T::xt_keys(),[&](auto f){return f.write(b,t,false);});
    }
};
// Pack individual fields, never C++ object padding. Core aligns once and
// swaps each scalar independently when the target byte order differs.
template<std::size_t Width,auto... Ptr> struct ScalarRun {
    template<class T> static bool write(Buffer& b,const T& t,bool){
        static_assert(((sizeof(t.*Ptr)==Width) && ...));
        std::uint8_t data[sizeof...(Ptr)*Width];
        std::size_t i=0;
        return (VC::write_native_at(data,sizeof(data),Width*i++,t.*Ptr) && ...) &&
               b.write_array(data,sizeof...(Ptr),Width);
    }
    // The four-byte tail follows a variable field. Core aligns it at the
    // actual position and swaps each scalar independently when required.
    template<class T> static bool read(Read& r,T& t,bool){
        static_assert(Width==4 && ((sizeof(t.*Ptr)==Width) && ...));
        std::uint8_t data[sizeof...(Ptr)*Width];
        if(!r.b.read_array(data,sizeof...(Ptr),Width))return false;
        std::size_t i=0;
        (std::memcpy(&(t.*Ptr),data+Width*i++,Width),...);
        return true;
    }
};
// Fixed arrays of equal-width primitives form a single CDR array even
// after a variable field. Never transfer std::array object padding.
template<std::size_t Width,auto... Ptr> struct ArrayRun {
    template<class T> static constexpr std::size_t count=
        (std::tuple_size_v<std::remove_reference_t<decltype(std::declval<T&>().*Ptr)>> + ...);
    template<class T> static bool write(Buffer& b,const T& t,bool){
        static_assert(((sizeof((t.*Ptr)[0])==Width) && ...));
        static_assert(count<T>*Width<=256);
        std::uint8_t data[count<T>*Width];
        auto* cursor=data;
        auto pack=[&](const auto& a){
            std::memcpy(cursor,a.data(),a.size()*Width);
            cursor+=a.size()*Width;
        };
        (pack(t.*Ptr),...);
        return b.write_array(data,count<T>,Width);
    }
    template<class T> static bool read(Read& r,T& t,bool){
        static_assert(((sizeof((t.*Ptr)[0])==Width) && ...));
        static_assert(count<T>*Width<=256);
        std::uint8_t data[count<T>*Width];
        if(r.fixed_left<sizeof(data) || !r.b.read_array(data,count<T>,Width))return false;
        r.fixed_left-=sizeof(data);
        const auto* cursor=data;
        auto unpack=[&](auto& a){
            std::memcpy(a.data(),cursor,a.size()*Width);
            cursor+=a.size()*Width;
        };
        (unpack(t.*Ptr),...);
        return true;
    }
};
template<class T,class=void> struct TextTail : std::false_type {};
template<class T> struct TextTail<T,std::void_t<typename T::xt_text_tail_owner,decltype(T::xt_write_fields())>>
    : std::is_same<T,typename T::xt_text_tail_owner> {};
template<class T,class=void> struct RootPrefix : std::false_type {};
template<class T> struct RootPrefix<T,std::void_t<typename T::xt_prefix_owner,
    decltype(T::xt_prefix_max),decltype(&T::xt_pack_prefix),decltype(&T::xt_read_prefix),
    decltype(T::xt_tail_fields())>>
    : std::is_same<T,typename T::xt_prefix_owner> {};
template<class T,class=void> struct GroupedWrite : std::false_type {};
template<class T> struct GroupedWrite<T,std::void_t<typename T::xt_write_owner,decltype(T::xt_write_fields())>>
    : std::is_same<T,typename T::xt_write_owner> {};
// 생성기가 검증한 단일 정수형 FINAL의 본문 전체가 선언 순서와 일치할 때만
// Core에 넘긴다. 상속으로 물려받은 표식과 내부·꼬리 패딩을 배제한다.
template<class T,class=void> struct DenseInteger : std::false_type {};
template<class T> struct DenseInteger<T,std::void_t<typename T::xt_dense_owner,
    typename T::xt_dense_scalar,decltype(T::xt_dense_count),decltype(T::xt_dense_width)>>
    : std::bool_constant<std::is_same_v<T,typename T::xt_dense_owner> &&
                        std::is_standard_layout_v<T> && std::is_trivially_copyable_v<T> &&
                        std::has_unique_object_representations_v<typename T::xt_dense_scalar> &&
                        sizeof(typename T::xt_dense_scalar)==T::xt_dense_width &&
                        sizeof(T)==T::xt_dense_count*T::xt_dense_width> {};
template<class T> struct Record : Composite {
    using value=T;
    static constexpr bool mut=T::xt_ext==Ext::MUTABLE;
    static bool size(Size& s,const T* p){
        if(T::xt_ext!=Ext::FINAL&&s.version==Version::XCDR2&&!s.calc.dheader())return false;
        if(!each(T::xt_fields(),[&](auto f){return f.size(s,p,mut);}))return false;
        return !mut||s.version!=Version::XCDR1||s.calc.sentinel();
    }
    static bool write(Buffer& b,const T& t){
        if constexpr(T::xt_ext==Ext::FINAL){
            Buffer::WriteTransaction tx(b);
            if(!tx.valid())return false;
            constexpr auto width=Packed<Record<T>>::width;
            if constexpr(width>0 && width<=256){
                if(VC::native_order(b.endianness())){
                    std::uint8_t data[width];
                    constexpr auto first=T::xt_first_width;
                    if(!t.xt_pack(data,width))return false;
                    // XCDR2 caps alignment at four. The packed bytes already
                    // have native wire order, with no internal gaps.
                    if constexpr(first>=4 && width%4==0){
                        if(b.version()==Version::XCDR2)return tx.commit(b.write_array(data,width/4,4));
                    }
                    return tx.commit(b.write_scalar(data,first) &&
                        (width==first || b.write_bytes(data+first,width-first)));
                }
            }
            if constexpr(DenseInteger<T>::value)
                return tx.commit(b.write_array(std::addressof(t),T::xt_dense_count,T::xt_dense_width));
            else if constexpr(GroupedWrite<T>::value)
                return tx.commit(each(T::xt_write_fields(),[&](auto f){return f.write(b,t,false);}));
            else
                return tx.commit(each(T::xt_fields(),[&](auto f){return f.write(b,t,false);}));
        }else if constexpr(T::xt_ext==Ext::APPENDABLE){
            Buffer::WriteTransaction tx(b);
            if(!tx.valid())return false;
            const bool delimited=b.version()==Version::XCDR2;
            if constexpr(DelimitedSize<T>::value!=0){
                if(delimited){
                    constexpr auto length=DelimitedSize<T>::value;
                    if constexpr(PackedDelimiter<T>::value && length<=256 && length%4==0){
                        if(VC::native_order(b.endianness())){
                            std::uint8_t data[4+length]{};
                            return tx.commit(t.xt_pack_delimited(data,sizeof(data)) &&
                                             b.write_array(data,sizeof(data)/4,4));
                        }
                    }
                    if(!b.write_scalar(&length,4))return false;
                    const auto start=b.position();
                    return tx.commit(each(T::xt_fields(),[&](auto f){return f.write(b,t,false);}) &&
                                     b.position()-start==length);
                }
            }
            std::size_t marker=0;
            if(delimited && !c::Xcdr2Codec::begin_delimited(b,marker))return false;
            if(!each(T::xt_fields(),[&](auto f){return f.write(b,t,false);}))return false;
            return tx.commit(!delimited || c::Xcdr2Codec::end_delimited(b,marker));
        }
        const T* p=&t;
        return Aggregate::write(b,T::xt_ext,[](Buffer& stream,void* x){
            const auto& sample=**static_cast<const T**>(x);
            if(!each(T::xt_fields(),[&](auto f){return f.write(stream,sample,mut);}))return false;
            return !mut||stream.version()!=Version::XCDR1||c::Xcdr1Codec::write_sentinel(stream);
        },&p);
    }
    static bool read(Read& r,T& t){
        struct Context {Read& r;T& t;} ctx{r,t};
        if constexpr(T::xt_ext==Ext::FINAL){
            Buffer::ReadTransaction tx(r.b);
            if(!r.b.depth_valid())return false;
            constexpr auto width=Packed<Record<T>>::width;
            if constexpr(width>0 && width<=256 && CanUnpack<T>::value){
                if(VC::native_order(r.b.endianness())){
                    constexpr auto first=T::xt_first_width;
                    if constexpr(first>=4 && width%4==0 && width<=64){
                        if(r.b.version()==Version::XCDR2){
                            std::uint8_t data[width];
                            return tx.commit(r.b.read_array(data,width/4,4) && t.xt_unpack(data,width));
                        }
                    }
                    std::uint8_t aligned[8];
                    if(!r.b.read_scalar(aligned,first) || r.b.remaining()<width-first)return false;
                    const auto start=r.b.position()-first;
                    return tx.commit(t.xt_unpack(r.b.input_data()+start,width) && r.b.seek(start+width));
                }
            }
            if constexpr(TextTail<T>::value)
                return tx.commit(each(T::xt_write_fields(),[&](auto f){return f.read(r,t,false);}));
            else
                return tx.commit(each(T::xt_fields(),[&](auto f){return f.read(r,t,false);}));
        }else if constexpr(mut){
            std::array<std::uint32_t,std::tuple_size_v<decltype(T::xt_fields())>> required{};
            std::size_t count=0;
            each(T::xt_fields(),[&](auto f){if(!f.optional)required[count++]=f.id;return true;});
            return Aggregate::read_mutable(r.b,[](Buffer&,std::uint32_t id,void* x){
                auto& a=*static_cast<Context*>(x);
                auto result=c::MemberResult::UNKNOWN;
                each(T::xt_fields(),[&](auto f){
                    if(f.id!=id)return true;
                    result=f.read(a.r,a.t,true)?c::MemberResult::HANDLED:c::MemberResult::ERROR;
                    return false;
                });
                return result;
            },&ctx,required.data(),count);
        }else return Aggregate::read(r.b,T::xt_ext,[](Buffer&,void* x){
            auto& a=*static_cast<Context*>(x);
            if constexpr(ReadDelimitedBody<T>::value && DelimitedSize<T>::value!=0){
                auto& b=a.r.b;
                // Core already restricted the reader to the DHEADER. Its
                // APPENDABLE transaction skips any unknown suffix on success.
                if(b.version()==Version::XCDR2 && VC::native_order(b.endianness()))
                    return a.t.xt_read_body_v2(b.input_data()+b.position(),b.remaining(),a.r.fixed_left);
            }
            return each(T::xt_fields(),[&](auto f){return f.read(a.r,a.t,false);});
        },&ctx);
    }
};
template<class T,class D,class... Branch> struct Choice : Composite {
    using value=T;
    template<class Fn,std::size_t... I> static bool select(std::size_t index,Fn fn,std::index_sequence<I...>){
        return index==0 || ((index==I+1 && fn(Branch{},std::integral_constant<std::size_t,I+1>{}))||...);
    }
    using Indices=std::index_sequence_for<Branch...>;
    static constexpr bool mut=T::xt_ext==Ext::MUTABLE;
    struct State { const T* src; T* dst; Read* reader; };
    static bool disc(Buffer& b,void* ctx){
        auto& st=*static_cast<State*>(ctx);
        return st.src?D::write(b,st.src->discriminator):D::read(*st.reader,st.dst->discriminator);
    }
    static bool payload(Buffer& b,void* ctx){
        auto& st=*static_cast<State*>(ctx);
        const auto index=st.src?st.src->data.index():T::xt_select(st.dst->discriminator);
        return select(index,[&](auto branch,auto i){
            constexpr auto n=decltype(i)::value;
            return st.src?branch.write(b,std::get<n>(st.src->data)):
                branch.read(*st.reader,st.dst->data.template emplace<n>());
        },Indices{});
    }
    static bool resolve(void* ctx,std::uint32_t& id,c::BodyCodec& body){
        auto& st=*static_cast<State*>(ctx);
        const auto index=st.src?st.src->data.index():T::xt_select(st.dst->discriminator);
        if(!index && st.dst)st.dst->data.template emplace<0>();
        id=T::xt_ids[index];
        body=index?payload:nullptr;
        return true;
    }
    template<class S> static bool measure(Size& s,std::size_t index,const typename S::value* p){
        if constexpr(mut){
            if(!s.calc.sized_member_header(T::xt_ids[index]))return false;
            if(s.version==Version::XCDR1){
                c::CdrSizeCalculator::ScopedOrigin local(s.calc);
                return S::size(s,p);
            }
        }
        return S::size(s,p);
    }
    static bool size(Size& s,const T* p){
        if(T::xt_ext!=Ext::FINAL && s.version==Version::XCDR2 && !s.calc.dheader())return false;
        if constexpr(mut){
            Size width(s.version);
            if(!D::size(width,nullptr))return false;
            const auto n=static_cast<std::uint32_t>(width.calc.size());
            if(!(s.version==Version::XCDR1?s.calc.parameter_header(0,n):s.calc.compact_emheader(n))
                || !s.calc.bytes(n))return false;
        }else if(!D::size(s,p?&p->discriminator:nullptr))return false;
        if(!p){
            const auto origin=s;
            std::size_t index=0;
            const auto visit=[&](auto branch){
                auto candidate=origin;
                if(!measure<decltype(branch)>(candidate,++index,nullptr))return false;
                if(candidate.calc.size()>s.calc.size())s=candidate;
                return true;
            };
            if(!(visit(Branch{})&&...))return false;
        }else if(p->data.index()!=T::xt_select(p->discriminator) ||
            !select(p->data.index(),[&](auto branch,auto i){
                return measure<decltype(branch)>(s,i,&std::get<decltype(i)::value>(p->data));
            },Indices{}))return false;
        return !mut || s.version!=Version::XCDR1 || s.calc.sentinel();
    }
    static bool write(Buffer& b,const T& v){
        if constexpr(mut){
            if(v.data.index()!=T::xt_select(v.discriminator))return false;
            Size width(b.version());
            if(!D::size(width,nullptr))return false;
            State st{&v,nullptr,nullptr};
            return Aggregate::write_mutable_union_sized(b,disc,
                static_cast<std::uint32_t>(width.calc.size()),resolve,&st,T::xt_mu[v.data.index()]);
        }
        const T* p=&v;
        return Aggregate::write(b,T::xt_ext,[](Buffer& stream,void* ctx){
            const auto& x=**static_cast<const T**>(ctx);
            return D::write(stream,x.discriminator) && x.data.index()==T::xt_select(x.discriminator) &&
                select(x.data.index(),[&](auto branch,auto i){
                    return branch.write(stream,std::get<decltype(i)::value>(x.data));
                },Indices{});
        },&p);
    }
    static bool read(Read& r,T& v){
        if constexpr(mut){
            State st{nullptr,&v,&r};
            return Aggregate::read_mutable_union(r.b,disc,resolve,&st);
        }
        struct Context {Read& r;T& v;} ctx{r,v};
        return Aggregate::read(r.b,T::xt_ext,[](Buffer&,void* x){
            auto& a=*static_cast<Context*>(x);
            if(!D::read(a.r,a.v.discriminator))return false;
            const auto index=T::xt_select(a.v.discriminator);
            if(!index)a.v.data.template emplace<0>();
            return select(index,[&](auto branch,auto i){
                return branch.read(a.r,a.v.data.template emplace<decltype(i)::value>());
            },Indices{});
        },&ctx);
    }
};

// A FINAL record containing exactly one required byte array has no headers,
// alignment gaps, or invalid bit patterns. Match the generated field schema,
// never the host struct layout. Unions do not have xt_fields().
template<class Fields> struct ByteArrayField {
    static constexpr bool direct=false;
};
template<std::size_t N,auto Ptr,std::uint32_t Id,bool Must>
struct ByteArrayField<std::tuple<Field<List<Scalar<std::uint8_t>,N,true>,Ptr,Id,false,Must>>> {
    static constexpr bool direct=N>0 && N<=byte_limit;
    template<class T> static bool copy(const Bytes& input,T& out){
        if(input.size()!=N)return false;
        std::memcpy((out.*Ptr).data(),input.data(),N);
        return true;
    }
    static constexpr std::size_t size=N;
    template<class T> static auto data(T& sample){return (sample.*Ptr).data();}
};
template<class T,class=void> struct DirectBytes {
    static constexpr bool direct=false;
};
template<class T> struct DirectBytes<T,std::void_t<decltype(T::xt_fields())>>
    : ByteArrayField<decltype(T::xt_fields())> {};

// Only TypeSupport can supply a complete, proven byte or integer body.
// The schema guarantees count*width == the exact wire length <= byte_limit.
// Model, key and layout metadata stay out of the transport operation.
class FixedBody {
    template<class> friend struct TypeSupport;
    static bool write(Buffer& b,Bytes& out,const void* src,std::size_t count,std::size_t width){
        if(!b.reset_output() || !b.set_string_validation(c::StringValidation::Strict))return false;
        if(width==1 || VC::native_order(b.endianness())){
            if(!b.write_bytes(static_cast<const std::uint8_t*>(src),count*width))return false;
        }else if(!b.write_array(src,count,width))return false;
        return b.exchange_output(out);
    }
    static bool read(const Bytes& input,Version v,Endian e,void* dst,
                     std::size_t count,std::size_t width){
        if(input.size()!=count*width || (v!=Version::XCDR1 && v!=Version::XCDR2) ||
           (e!=Endian::LITTLE && e!=Endian::BIG))return false;
        if(width==1 || VC::native_order(e)){
            std::memmove(dst,input.data(),input.size());
            return true;
        }
        // Core validates the extent and aliases before the first store.
        Buffer b(v,e,byte_limit);
        return b.set_string_validation(c::StringValidation::Strict) &&
               b.configure_decode_budgets(item_limit,byte_limit,64) &&
               b.borrow_input(input.data(),input.size()) && b.read_array(dst,count,width);
    }
};

// Null input to the size visitor requests the declared upper bound.
// No finite result is returned for an unbounded or over-budget schema.
template<class T> struct TypeSupport {
    using Schema=typename T::xt_schema;
    static std::optional<std::size_t> serialized_size(const T& data,Version v){
        Size s(v);
        if(!Schema::size(s,&data))return {};
        return s.calc.size();
    }
    static std::optional<std::size_t> maximum_size(Version v){
        Size s(v);
        if(!Schema::size(s,nullptr))return {};
        return s.calc.size();
    }
    static bool serialize(const T& data,Version v,Endian e,Bytes& out){
        Buffer b(v,e,byte_limit);
        // A previous body is only a bounded capacity hint. Preserve it on failure.
        if(!out.empty() && !b.reserve_output((std::min)(out.size(),std::size_t{65536})))return false;
        if(!b.set_string_validation(c::StringValidation::Strict)||!Schema::write(b,data))return false;
        return b.exchange_output(out);
    }
private:
    // Only called after reset_output, at a root with its origin at zero.
    static bool write_root(const T& data,Buffer& b){
        constexpr auto length=DelimitedSize<T>::value;
        if constexpr(T::xt_ext==Ext::APPENDABLE && std::is_same_v<Schema,Record<T>> &&
                     PackedChildren<T>::value && length>0 && length<=256 && 4+length<=byte_limit){
            if(b.version()==Version::XCDR2 && VC::native_order(b.endianness())){
                // Zero the alignment gaps, including those of leaf bodies.
                // All nested records are siblings. Check both original write
                // depths before assembling any of them, then append once.
                std::uint8_t body[4+length]{};
                {
                    Buffer::WriteTransaction root(b);
                    if(!root.valid())return false;
                    {
                        Buffer::WriteTransaction child(b);
                        if(!child.valid() || !child.commit(data.xt_pack_children_v2(body,sizeof(body))))return false;
                    }
                    if(!root.commit(b.write_bytes(body,sizeof(body))))return false;
                }
                return true;
            }
        }
        if constexpr(T::xt_ext==Ext::FINAL && std::is_same_v<Schema,Record<T>> && RootPrefix<T>::value){
            if(VC::native_order(b.endianness())){
                static_assert(T::xt_prefix_max<=256);
                std::uint8_t prefix[T::xt_prefix_max]{};
                const auto n=data.xt_pack_prefix(prefix,sizeof(prefix),b.version()==Version::XCDR2);
                if(!n || n>sizeof(prefix))return false;
                if constexpr(std::tuple_size_v<decltype(T::xt_tail_fields())> == 0){
                    if(!b.write_bytes(prefix,n))return false;
                }else{
                    Buffer::WriteTransaction tx(b);
                    if(!tx.valid() || !b.write_bytes(prefix,n) ||
                       !tx.commit(each(T::xt_tail_fields(),[&](auto f){return f.write(b,data,false);})))return false;
                    if(b.position()>byte_limit)return false;
                }
                return true;
            }
        }
        return Schema::write(b,data) && b.position()<=byte_limit;
    }
    static constexpr bool bytes_body=T::xt_ext==Ext::FINAL && DirectBytes<T>::direct;
    static constexpr bool integer_body=T::xt_ext==Ext::FINAL && DenseInteger<T>::value &&
        std::is_same_v<Schema,Record<T>> && Packed<Schema>::width==sizeof(T) && sizeof(T)<=byte_limit;
public:
    // Reuse two caller-owned buffers. Publish only a complete body.
    static bool serialize_reusing(const T& data,Buffer& b,Bytes& out){
        if constexpr(bytes_body)
            return FixedBody::write(b,out,DirectBytes<T>::data(data),DirectBytes<T>::size,1);
        else if constexpr(integer_body)
            return FixedBody::write(b,out,std::addressof(data),T::xt_dense_count,T::xt_dense_width);
        else return b.reset_output() && b.set_string_validation(c::StringValidation::Strict) &&
                    write_root(data,b) && b.exchange_output(out);
    }
    static bool deserialize(const Bytes& input,Version v,Endian e,T& out){
        static_assert(std::is_nothrow_move_assignable_v<T>);
        if constexpr(bytes_body){
            // A byte array has no endianness conversion. Keep its exact
            // generated extent instead of routing it through an integer loop.
            if((v!=Version::XCDR1 && v!=Version::XCDR2) ||
               (e!=Endian::LITTLE && e!=Endian::BIG))return false;
            return DirectBytes<T>::copy(input,out);
        }else if constexpr(integer_body)
            return FixedBody::read(input,v,e,std::addressof(out),T::xt_dense_count,T::xt_dense_width);
        else{
            if(input.size()>byte_limit)return false;
            if constexpr(std::is_same_v<Schema,Record<T>> && T::xt_ext==Ext::APPENDABLE &&
                         ReadDelimitedChildren<T>::value && sizeof(T)<=1024){
                // A root owns the complete input and publishes once. At most two
                // levels, no variable allocations, only bounded fixed arrays.
                if(v==Version::XCDR2 && (e==Endian::LITTLE || e==Endian::BIG) && VC::native_order(e)){
                    if(input.size()<4)return false;
                    std::uint32_t length;
                    std::memcpy(&length,input.data(),4);
                    if(length!=input.size()-4)return false;
                    std::size_t fixed=byte_limit;
                    T next{};
                    if(next.xt_read_children_v2(input.data()+4,length,fixed)){
                        out=std::move(next);
                        return true;
                    }
                    // Discard the attempt (including its budget) on schema evolution.
                }
            }
            Buffer b(v,e,byte_limit);
            if(!b.set_string_validation(c::StringValidation::Strict) ||
               !b.configure_decode_budgets(item_limit,byte_limit,64) ||
               !b.borrow_input(input.data(),input.size()))return false;
            Read r{b};
            if constexpr(sizeof(T)<=1024){
                T next{};
                if constexpr(T::xt_ext==Ext::FINAL && std::is_same_v<Schema,Record<T>> && RootPrefix<T>::value){
                    if(VC::native_order(e)){
                        Buffer::ReadTransaction tx(b);
                        if(!b.depth_valid() || !next.xt_read_prefix(b) ||
                           !tx.commit(each(T::xt_tail_fields(),[&](auto f){return f.read(r,next,false);})))return false;
                    }else if(!Schema::read(r,next))return false;
                    if(b.remaining())return false;
                }else if(!Schema::read(r,next)||b.remaining())return false;
                out=std::move(next);
            }else{
                auto next=std::make_unique<T>();
                if(!Schema::read(r,*next)||b.remaining())return false;
                out=std::move(*next);
            }
            return true;
        }
    }
    static bool key_hash(const T& data,::dds::xtypes::detail::KeyHash& out){
        if constexpr(!T::xt_keyed)return false;
        else{
            Buffer b(Version::XCDR2,Endian::BIG,byte_limit);
            Size max(Version::XCDR2);
            if(!b.set_string_validation(c::StringValidation::Strict))return false;
            if(!each(T::xt_keys(),[&](auto f){return f.write(b,data,false);}))return false;
            const bool bounded=each(T::xt_keys(),[&](auto f){return f.size(max,static_cast<const T*>(nullptr),false);});
            Bytes bytes;
            if(!b.exchange_output(bytes))return false;
            out=::dds::xtypes::detail::finish_key_hash(
                {reinterpret_cast<const char*>(bytes.data()),bytes.size()},
                bounded?std::optional<std::size_t>(max.calc.size()):std::nullopt);
            return true;
        }
    }
};
}
