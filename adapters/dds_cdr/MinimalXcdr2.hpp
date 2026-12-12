#pragma once

#include <dds/cdr/Xcdr2Codec.h>
#include <dds/xtypes/detail/MinimalTypeObject.hpp>

namespace dds::xtypes::type_object_preview {

// Annex B decoded TypeObject를 dds-cdr Core의 XCDR2 LE로 직렬화한다.
// §7.3.4.5 해시 대상은 encapsulation이 없는 TypeObject 본문이다.
class MinimalXcdr2 final {
    using Kind=detail::Kind;
    using Result=MinimalEquivalenceResult;
    using Validator=MinimalDependencyValidator;
public:
    static std::vector<std::uint8_t> encode_object(const MinimalTypeObject& object,
            const MinimalDependencies& dependencies={},std::size_t max_bytes=64u*1024u*1024u,
            std::size_t steps=1000000) {
        const MinimalComponents components;
        Validator validator(dependencies,components,steps,MinimalProjectionPolicy{});
        validator.object(object,0,nullptr);
        return encode_validated(object,max_bytes);
    }

    // 양쪽의 도달 가능한 ordinary 해시를 각각 재계산한다. SCC 및
    // annotation은 아직 이 절차에 포함되지 않는다.
    static Result check_equivalence(const TypeIdentifier& left,const MinimalDependencies& left_objects,
            const TypeIdentifier& right,const MinimalDependencies& right_objects,
            const MinimalComponents& left_components={},const MinimalComponents& right_components={},
            std::size_t steps=1000000,std::size_t max_bytes=64u*1024u*1024u) {
        Validator l(left_objects,left_components,steps,MinimalProjectionPolicy{});
        Validator r(right_objects,right_components,steps,MinimalProjectionPolicy{});
        l.identifier(left,0,nullptr);
        r.identifier(right,0,nullptr);
        const bool left_verified=verify_closure(l,max_bytes);
        const bool right_verified=verify_closure(r,max_bytes);
        if (!left_verified || !right_verified) return Result::Indeterminate;
        return MinimalEquivalence::equal_identifiers(left,right)?Result::Equivalent:Result::NotEquivalent;
    }
private:
    explicit MinimalXcdr2(std::size_t max_bytes):buffer_(cdr::CdrVersion::XCDR2,cdr::Endianness::LITTLE,max_bytes) {}

    static bool verify_closure(const Validator& validator,std::size_t remaining_bytes) {
        if (!validator.component_states_.empty()) return false;
        for (const auto& state:validator.object_states_) {
            const auto& object=validator.objects_.at(state.first);
            if (std::holds_alternative<MinimalAnnotationType>(object)) return false;
            const auto bytes=encode_validated(object,remaining_bytes);
            const std::string_view range(reinterpret_cast<const char*>(bytes.data()),bytes.size());
            if (equivalence_hash_bytes(range)!=state.first)
                throw std::invalid_argument("Minimal TypeObject EquivalenceHash mismatch");
            remaining_bytes-=bytes.size();
        }
        return true;
    }

    static std::vector<std::uint8_t> encode_validated(const MinimalTypeObject& object,std::size_t max_bytes) {
        MinimalXcdr2 writer(max_bytes);
        writer.delimited([&] {
            writer.scalar(std::uint8_t{0xf1});
            std::visit([&](const auto& value) {writer.write(value);},object);
        });
        std::vector<std::uint8_t> bytes;
        if (!writer.buffer_.exchange_output(bytes)) throw std::logic_error("Minimal TypeObject output state");
        return bytes;
    }

    static void require_room(bool written) {
        if (!written) throw std::length_error("Minimal TypeObject XCDR2 byte limit");
    }
    template<class Scalar> void scalar(Scalar value) {
        require_room(buffer_.write_scalar(&value,sizeof(value)));
    }
    void kind(Kind value) {scalar(static_cast<std::uint8_t>(value));}
    template<std::size_t Size> void octets(const std::array<std::uint8_t,Size>& value) {
        require_room(buffer_.write_bytes(value.data(),value.size()));
    }

    template<class Body> void delimited(Body write_body) {
        cdr::CdrBuffer::WriteTransaction transaction(buffer_);
        std::size_t marker=0;
        require_room(transaction.valid() && cdr::Xcdr2Codec::begin_delimited(buffer_,marker));
        write_body();
        require_room(transaction.commit(cdr::Xcdr2Codec::end_delimited(buffer_,marker)));
    }
    void count(std::size_t size) {
        if (size>(std::numeric_limits<std::uint32_t>::max)())
            throw std::length_error("Minimal TypeObject XCDR2 sequence length");
        scalar(static_cast<std::uint32_t>(size));
    }
    template<class Members,class WriteMember>
    void member_sequence(const Members& values,WriteMember write_member) {
        delimited([&] {
            count(values.size());
            for (const auto& value:values) delimited([&] {write_member(value);});
        });
    }
    void bound(std::uint32_t value,bool large) {
        if (large) scalar(value);
        else scalar(static_cast<std::uint8_t>(value));
    }
    void identifier(const TypeIdentifier& id) {
        if (const auto* primitive=std::get_if<Kind>(&id.value)) {
            kind(*primitive);
        } else if (const auto* str=std::get_if<StringIdentifier>(&id.value)) {
            const bool large=(str->discriminator&1u)!=0;
            if (large && str->bound<=255) throw std::invalid_argument("non-canonical large string TypeIdentifier");
            scalar(str->discriminator);
            bound(str->bound,large);
        } else if (const auto* hash=std::get_if<MinimalHash>(&id.value)) {
            scalar(std::uint8_t{0xf1});
            octets(hash->bytes);
        } else if (const auto* collection=std::get_if<TypeIdentifier::PlainCollection>(&id.value)) {
            const auto discriminator=collection->discriminator;
            const bool large=(discriminator&1u)!=0;
            scalar(discriminator);
            scalar(collection->equivalence_kind);
            scalar(collection->element_flags);
            if ((discriminator&0xfeu)==0x90u) count(collection->bounds.size());
            for (const auto value:collection->bounds) bound(value,large);
            identifier(collection->children.front());
            if (collection->children.size()==2) {
                scalar(collection->key_flags);
                identifier(collection->children.back());
            }
        } else throw std::invalid_argument("unsupported Minimal TypeIdentifier for XCDR2 encoding");
    }

    void element(std::uint16_t flags,const TypeIdentifier& type) {
        delimited([&] {scalar(flags);identifier(type);});
    }
    void write(const MinimalAliasType& v) {
        kind(Kind::Alias);
        scalar(v.flags);
        delimited([] {});
        element(v.related_flags,v.related_type);
    }
    void write(const MinimalStructType& v) {
        kind(Kind::Structure);
        scalar(v.flags);
        delimited([&] {identifier(v.base);});
        member_sequence(v.members,[&](const auto& member) {
            scalar(member.id);
            scalar(member.flags);
            identifier(member.type);
            octets(member.name_hash);
        });
    }
    void write(const MinimalUnionType& v) {
        kind(Kind::Union);
        scalar(v.flags);
        delimited([] {});
        element(v.discriminator_flags,v.discriminator);
        member_sequence(v.members,[&](const auto& member) {
            scalar(member.id);
            scalar(member.flags);
            identifier(member.type);
            count(member.labels.size());
            for (const auto label:member.labels) scalar(label);
            octets(member.name_hash);
        });
    }
    void write(const MinimalSequenceType& v) {
        kind(Kind::Sequence);
        scalar(v.flags);
        delimited([&] {scalar(v.bound);});
        element(v.element_flags,v.element);
    }
    void write(const MinimalArrayType& v) {
        kind(Kind::Array);
        scalar(v.flags);
        delimited([&] {
            count(v.dimensions.size());
            for (const auto dimension:v.dimensions) scalar(dimension);
        });
        element(v.element_flags,v.element);
    }
    void write(const MinimalMapType& v) {
        kind(Kind::Map);
        scalar(v.flags);
        delimited([&] {scalar(v.bound);});
        element(v.key_flags,v.key);
        element(v.element_flags,v.element);
    }
    void write(const MinimalEnumeratedType& v) {
        kind(Kind::Enum);
        scalar(v.flags);
        delimited([&] {scalar(v.bit_bound);});
        member_sequence(v.literals,[&](const auto& literal) {
            delimited([&] {scalar(literal.value);scalar(literal.flags);});
            octets(literal.name_hash);
        });
    }
    void write(const MinimalBitmaskType& v) {
        kind(Kind::Bitmask);
        delimited([&] {
            scalar(v.flags);
            delimited([&] {scalar(v.bit_bound);});
            member_sequence(v.bits,[&](const auto& bit) {
                scalar(bit.position);
                scalar(bit.flags);
                octets(bit.name_hash);
            });
        });
    }
    void write(const MinimalBitsetType& v) {
        kind(Kind::Bitset);
        delimited([&] {
            scalar(v.flags);
            delimited([] {});
            member_sequence(v.fields,[&](const auto& field) {
                scalar(field.position);
                scalar(field.flags);
                scalar(field.bitcount);
                kind(field.holder_type);
                octets(field.name_hash);
            });
        });
    }
    void write(const MinimalAnnotationType&) {
        throw std::invalid_argument("Minimal annotation XCDR2 encoding is unsupported");
    }

    cdr::CdrBuffer buffer_;
};

} // namespace dds::xtypes::type_object_preview
