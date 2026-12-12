#pragma once

#include "MinimalXcdr2.hpp"

namespace dds::xtypes::type_object_preview {

// Annex B Complete 도메인의 정규 XCDR2 LE 본문. 현재 ordinary alias,
// struct, union 및 익명 collection의 주석 없는 부분집합만 지원한다. SCC identifier는 읽고
// 쓸 수 있지만 SCC TypeObject 그룹의 검증은 별도 계약이다.
// 동일한 Core 및 기존 identifier/framing 경로를 사용한다.
class CompleteXcdr2 final {
    using Kind=detail::Kind;
    using Wire=MinimalXcdr2;
public:
    static std::vector<std::uint8_t> encode_identifier(const TypeIdentifier& id,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        validate_identifier(id,steps,0,false,true);
        Wire writer(max_bytes);
        writer.identifier(id,true);
        return writer.output();
    }

    static TypeIdentifier decode_identifier(std::string_view received,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        Wire reader(max_bytes);
        borrow(reader,received,max_bytes);
        auto id=reader.read_identifier(0,steps,false,true).id;
        require(reader.buffer_.remaining()==0);
        Wire writer(max_bytes);
        writer.identifier(id,true);
        require(Wire::matches_received(writer.output(),received));
        return id;
    }

    // Hash closure를 확인한 뒤 기존 TypeArena importer로 root 의미를 검증한다.
    // 전체 supplied ordinary 카탈로그의 wire/hash는 검사하지만, root에서
    // 도달하지 않는 객체의 semantic import까지 보증하는 계약은 아니다.
    static std::vector<std::uint8_t> encode_object(const CompleteTypeObject& object,
            detail::ArenaLimits limits,const CompleteDependencies& dependencies={},
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        auto bytes=encode_body(object,max_bytes,steps);
        max_bytes-=bytes.size();
        verify_dependencies(dependencies,max_bytes,steps);
        validate_semantics(object,dependencies,limits,steps);
        return bytes;
    }

    static CompleteTypeObject decode_object(const CompleteHash& id,std::string_view received,
            detail::ArenaLimits limits,const CompleteDependencies& dependencies={},
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        return decode_verified(id,received,limits,dependencies,max_bytes,steps).first;
    }

    // 검증과 의미 import를 한 번만 수행한다. 공개 바인딩은 동일한 불변
    // TypeRef를 공유하고, 검증되지 않은 decoded DTO를 다시 import하지 않는다.
    static detail::TypeRef decode_type_ref(const CompleteHash& id,std::string_view received,
            detail::ArenaLimits limits,const CompleteDependencies& dependencies={},
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        return decode_verified(id,received,limits,dependencies,max_bytes,steps).second;
    }

private:
    static std::pair<CompleteTypeObject,detail::TypeRef> decode_verified(const CompleteHash& id,
            std::string_view received,detail::ArenaLimits limits,const CompleteDependencies& dependencies,
            std::size_t max_bytes,std::size_t steps) {
        Wire reader(max_bytes);
        borrow(reader,received,max_bytes);
        verify_hash(id.bytes,received);
        auto read_steps=steps;
        auto object=read_body(reader,read_steps);
        require(reader.buffer_.remaining()==0);
        const auto canonical=encode_body(object,max_bytes,steps);
        require(Wire::matches_received(canonical,received));
        max_bytes-=canonical.size();
        verify_dependencies(dependencies,max_bytes,steps);
        auto ref=validate_semantics(object,dependencies,limits,steps);
        return {std::move(object),std::move(ref)};
    }

    static void require(bool valid) {
        if (!valid) throw std::invalid_argument("invalid or unsupported Complete XCDR2 wire data");
    }
    static void debit(std::size_t& steps,std::size_t count=1) {
        if (steps<count) throw std::length_error("Complete XCDR2 work limit");
        steps-=count;
    }
    static void borrow(Wire& reader,std::string_view received,std::size_t max_bytes) {
        if (received.size()>max_bytes) throw std::length_error("Complete XCDR2 received byte limit");
        require(reader.buffer_.borrow_input(reinterpret_cast<const std::uint8_t*>(received.data()),received.size()));
        require(reader.buffer_.set_string_validation(cdr::StringValidation::Strict));
    }
    static std::string_view range(const std::vector<std::uint8_t>& bytes) {
        return {reinterpret_cast<const char*>(bytes.data()),bytes.size()};
    }
    static void verify_hash(const EquivalenceHash& id,std::string_view bytes) {
        require(equivalence_hash_bytes(bytes)==id);
    }
    static void verify_dependencies(const CompleteDependencies& dependencies,std::size_t& bytes,std::size_t& steps) {
        for (const auto& entry:dependencies) {
            const auto encoded=encode_body(entry.second,bytes,steps);
            verify_hash(entry.first,range(encoded));
            bytes-=encoded.size();
        }
    }
    static detail::TypeRef validate_semantics(const CompleteTypeObject& object,const CompleteDependencies& dependencies,
            detail::ArenaLimits limits,std::size_t steps) {
        limits.validation_steps=(std::min)(limits.validation_steps,steps);
        return detail::CompleteObjectImport::import(object,dependencies,limits,{},
            {SccReferenceForm::Resolved,true,true});
    }
    // 쓰기 전에 variant shape와 작업/깊이 상한을 확인한다. 반환값은
    // Fully-descriptive와 Complete hash-dependent의 구분에 사용한다.
    static bool validate_identifier(const TypeIdentifier& id,std::size_t& steps,std::size_t depth,
            bool allow_none,bool allow_scc) {
        if (depth>64) throw std::length_error("Complete TypeIdentifier depth limit");
        debit(steps);
        if (const auto* kind=std::get_if<Kind>(&id.value)) {
            require(detail::is_primitive(*kind) || (allow_none && *kind==Kind::None));
            return false;
        }
        if (const auto* text=std::get_if<StringIdentifier>(&id.value)) {
            require(text->discriminator>=0x70 && text->discriminator<=0x73 &&
                ((text->discriminator&1u)?text->bound>255:text->bound<=255));
            return false;
        }
        if (std::holds_alternative<CompleteHash>(id.value)) return true;
        if (const auto* scc=std::get_if<CompleteComponentMemberId>(&id.value)) {
            require(allow_scc && scc->length>=2 && scc->index>=1 && scc->index<=scc->length &&
                scc->component.bytes!=EquivalenceHash{});
            return true;
        }
        const auto* collection=std::get_if<TypeIdentifier::PlainCollection>(&id.value);
        require(collection!=nullptr);
        const auto family=collection->discriminator&0xfeu;
        const bool map=family==0xa0u,array=family==0x90u,large=(collection->discriminator&1u)!=0;
        require((map || array || family==0x80u) && collection->children.size()==(map?2u:1u) &&
            (array?(!collection->bounds.empty() && collection->bounds.size()<=32):collection->bounds.size()==1) &&
            Wire::valid_collection_flags(collection->element_flags) &&
            (map?Wire::valid_collection_flags(collection->key_flags):collection->key_flags==0));
        debit(steps,collection->bounds.size());
        for (const auto bound:collection->bounds) require((large || bound<=255) && (!array || bound>0));
        bool hash_dependent=false;
        for (const auto& child:collection->children)
            hash_dependent=validate_identifier(child,steps,depth+1,false,allow_scc) || hash_dependent;
        require(collection->equivalence_kind==(hash_dependent?0xf2:0xf3));
        return hash_dependent;
    }
    static void identifier(Wire& writer,const TypeIdentifier& id,std::size_t& steps,bool allow_none=false) {
        validate_identifier(id,steps,0,allow_none,false);
        writer.identifier(id,true);
    }
    static void absent_annotations(Wire& writer) {
        // XCDR2 PLAIN/DELIMITED optional의 부재 표시: 각 boolean false.
        writer.scalar(std::uint8_t{0});
        writer.scalar(std::uint8_t{0});
    }
    static void read_absent_annotations(Wire& reader) {
        require(reader.read_scalar<std::uint8_t>()==0);
        require(reader.read_scalar<std::uint8_t>()==0);
    }
    static void name(Wire& writer,const std::string& value) {
        require(detail::valid_complete_name(value));
        Wire::require_room(cdr::ValueCodec::write_string(writer.buffer_,value,256));
    }
    static std::string read_name(Wire& reader) {
        std::string value;
        require(cdr::ValueCodec::read_string(reader.buffer_,value,256) && detail::valid_complete_name(value));
        return value;
    }
    static void type_detail(Wire& writer,const CompleteTypeDetail& value,const AppliedAnnotationSeq& custom) {
        require(!value.has_annotations && !value.ann_builtin && custom.empty());
        absent_annotations(writer);
        name(writer,value.type_name);
    }
    static CompleteTypeDetail read_type_detail(Wire& reader) {
        read_absent_annotations(reader);
        return {read_name(reader)};
    }
    template<class Member> static void member_detail(Wire& writer,const Member& value) {
        require(!value.has_annotations && !value.ann_builtin && value.ann_custom.empty());
        name(writer,value.name);
        absent_annotations(writer);
    }
    template<class Member> static void read_member_detail(Wire& reader,Member& value) {
        value.name=read_name(reader);
        read_absent_annotations(reader);
    }
    static std::vector<std::uint8_t> encode_body(const CompleteTypeObject& object,std::size_t max_bytes,
            std::size_t& steps) {
        debit(steps);
        Wire writer(max_bytes);
        writer.delimited([&] {
            writer.scalar(std::uint8_t{0xf2});
            std::visit([&](const auto& value) {
                using T=std::decay_t<decltype(value)>;
                if constexpr (std::is_same_v<T,CompleteAliasType> || std::is_same_v<T,CompleteStructType> ||
                              std::is_same_v<T,CompleteUnionType> || std::is_same_v<T,CompleteSequenceType> ||
                              std::is_same_v<T,CompleteArrayType> || std::is_same_v<T,CompleteMapType>)
                    write(writer,value,steps);
                else require(false);
            },object);
        });
        return writer.output();
    }
    static void write(Wire& w,const CompleteAliasType& v,std::size_t& steps) {
        require(!v.flags && !v.related_flags && !v.has_body_annotations &&
            !v.related_ann_builtin && v.related_ann_custom.empty());
        w.kind(Kind::Alias);
        w.scalar(v.flags);
        w.delimited([&] {type_detail(w,v.detail,v.ann_custom);});
        w.delimited([&] {w.scalar(v.related_flags);identifier(w,v.related_type,steps);absent_annotations(w);});
    }
    static void write(Wire& w,const CompleteStructType& v,std::size_t& steps) {
        w.kind(Kind::Structure);
        w.scalar(v.flags);
        w.delimited([&] {identifier(w,v.base,steps,true);type_detail(w,v.detail,v.ann_custom);});
        debit(steps,v.members.size());
        w.member_sequence(v.members,[&](const auto& member) {
            w.scalar(member.id);w.scalar(member.flags);identifier(w,member.type,steps);member_detail(w,member);
        });
    }
    static void write(Wire& w,const CompleteUnionType& v,std::size_t& steps) {
        require(!v.has_discriminator_annotations && !v.discriminator_ann_builtin && v.discriminator_ann_custom.empty());
        w.kind(Kind::Union);
        w.scalar(v.flags);
        w.delimited([&] {type_detail(w,v.detail,v.ann_custom);});
        w.delimited([&] {
            w.scalar(v.discriminator_flags);identifier(w,v.discriminator,steps);absent_annotations(w);
        });
        debit(steps,v.members.size());
        w.member_sequence(v.members,[&](const auto& member) {
            w.scalar(member.id);w.scalar(member.flags);identifier(w,member.type,steps);
            debit(steps,member.labels.size());
            require(std::is_sorted(member.labels.begin(),member.labels.end()) &&
                std::adjacent_find(member.labels.begin(),member.labels.end())==member.labels.end());
            w.count(member.labels.size());
            for (const auto label:member.labels) w.scalar(label);
            member_detail(w,member);
        });
    }
    // 현재 TypeArena는 collection의 이름을 보존하지 않는다. 따라서
    // sequence/map의 선택적 detail은 부재만, array의 필수 detail은 빈 이름만 허용한다.
    static void collection_element(Wire& w,std::uint16_t flags,const TypeIdentifier& type,
            bool has_annotations,const AppliedAnnotationSeq& custom,
            const std::optional<AppliedBuiltinMemberAnnotations>& builtin,std::size_t& steps) {
        require(Wire::valid_collection_flags(flags) && !has_annotations && custom.empty() && !builtin);
        w.delimited([&] {w.scalar(flags);identifier(w,type,steps);absent_annotations(w);});
    }
    static void read_collection_element(Wire& r,std::uint16_t& flags,TypeIdentifier& type,std::size_t& steps) {
        r.read_frame([&] {
            flags=r.read_scalar<std::uint16_t>();
            require(Wire::valid_collection_flags(flags));
            type=r.read_identifier(0,steps,false,true).id;
            read_absent_annotations(r);
        });
    }
    static void collection_header(Wire& w,std::uint32_t bound) {
        w.delimited([&] {w.scalar(bound);w.scalar(std::uint8_t{0});});
    }
    static std::uint32_t read_collection_header(Wire& r) {
        std::uint32_t bound=0;
        r.read_frame([&] {bound=r.read_scalar<std::uint32_t>();require(r.read_scalar<std::uint8_t>()==0);});
        return bound;
    }
    static void write(Wire& w,const CompleteSequenceType& v,std::size_t& steps) {
        require(!v.flags && !v.detail);
        w.kind(Kind::Sequence);w.scalar(v.flags);collection_header(w,v.bound);
        collection_element(w,v.element_flags,v.element,v.has_element_annotations,v.element_ann_custom,v.element_ann_builtin,steps);
    }
    static void write(Wire& w,const CompleteMapType& v,std::size_t& steps) {
        require(!v.flags && !v.detail);
        w.kind(Kind::Map);w.scalar(v.flags);collection_header(w,v.bound);
        // TypeObject는 key, element 순서; plain identifier의 순서와 다르다.
        collection_element(w,v.key_flags,v.key,v.has_key_annotations,v.key_ann_custom,v.key_ann_builtin,steps);
        collection_element(w,v.element_flags,v.element,v.has_element_annotations,v.element_ann_custom,v.element_ann_builtin,steps);
    }
    static void write(Wire& w,const CompleteArrayType& v,std::size_t& steps) {
        require(!v.flags && v.detail.type_name.empty() && !v.detail.has_annotations &&
                !v.detail.ann_builtin && v.ann_custom.empty() && !v.dimensions.empty() && v.dimensions.size()<=32);
        debit(steps,v.dimensions.size());
        // Annex B CompleteArrayType 자체가 APPENDABLE (MinimalArrayType은 FINAL).
        w.kind(Kind::Array);
        w.delimited([&] {
            w.scalar(v.flags);
            w.delimited([&] {
                w.count(v.dimensions.size());
                for (auto dimension:v.dimensions) {require(dimension>0);w.scalar(dimension);}
                absent_annotations(w);
                Wire::require_room(cdr::ValueCodec::write_string(w.buffer_,v.detail.type_name,256));
            });
            collection_element(w,v.element_flags,v.element,v.has_element_annotations,v.element_ann_custom,v.element_ann_builtin,steps);
        });
    }
    static CompleteTypeObject read_body(Wire& r,std::size_t& steps) {
        debit(steps);
        CompleteTypeObject object;
        r.read_frame([&] {
            require(r.read_scalar<std::uint8_t>()==0xf2);
            switch (static_cast<Kind>(r.read_scalar<std::uint8_t>())) {
            case Kind::Alias: {
                CompleteAliasType v{};
                v.flags=r.read_scalar<std::uint16_t>();
                r.read_frame([&] {v.detail=read_type_detail(r);});
                r.read_frame([&] {
                    v.related_flags=r.read_scalar<std::uint16_t>();
                    v.related_type=r.read_identifier(0,steps,false,true).id;
                    read_absent_annotations(r);
                });
                object=std::move(v);
                break;
            }
            case Kind::Structure: {
                CompleteStructType v{};
                v.flags=r.read_scalar<std::uint16_t>();
                r.read_frame([&] {v.base=r.read_identifier(0,steps,true,true).id;v.detail=read_type_detail(r);});
                v.members=r.read_members<CompleteStructMember>(steps,[&](auto& member) {
                    member.id=r.read_scalar<std::uint32_t>();member.flags=r.read_scalar<std::uint16_t>();
                    member.type=r.read_identifier(0,steps,false,true).id;read_member_detail(r,member);
                });
                object=std::move(v);
                break;
            }
            case Kind::Union: {
                CompleteUnionType v{};
                v.flags=r.read_scalar<std::uint16_t>();
                r.read_frame([&] {v.detail=read_type_detail(r);});
                r.read_frame([&] {
                    v.discriminator_flags=r.read_scalar<std::uint16_t>();
                    v.discriminator=r.read_identifier(0,steps,false,true).id;
                    read_absent_annotations(r);
                });
                v.members=r.read_members<CompleteUnionMember>(steps,[&](auto& member) {
                    member.id=r.read_scalar<std::uint32_t>();member.flags=r.read_scalar<std::uint16_t>();
                    member.type=r.read_identifier(0,steps,false,true).id;
                    const auto count=r.read_sequence_count(steps);
                    member.labels.reserve(count);
                    for (std::uint32_t i=0;i<count;++i) member.labels.push_back(r.read_scalar<std::int32_t>());
                    read_member_detail(r,member);
                });
                object=std::move(v);
                break;
            }
            case Kind::Sequence: {
                CompleteSequenceType v{};
                v.flags=r.read_scalar<std::uint16_t>();
                v.bound=read_collection_header(r);
                read_collection_element(r,v.element_flags,v.element,steps);
                object=std::move(v);
                break;
            }
            case Kind::Map: {
                CompleteMapType v{};
                v.flags=r.read_scalar<std::uint16_t>();
                v.bound=read_collection_header(r);
                read_collection_element(r,v.key_flags,v.key,steps);
                read_collection_element(r,v.element_flags,v.element,steps);
                object=std::move(v);
                break;
            }
            case Kind::Array: {
                CompleteArrayType v{};
                r.read_frame([&] {
                    v.flags=r.read_scalar<std::uint16_t>();
                    r.read_frame([&] {
                        v.dimensions=r.read_bounds(true,true,steps);
                        read_absent_annotations(r);
                        require(cdr::ValueCodec::read_string(r.buffer_,v.detail.type_name,256) && v.detail.type_name.empty());
                    });
                    read_collection_element(r,v.element_flags,v.element,steps);
                });
                object=std::move(v);
                break;
            }
            default:require(false);
            }
        });
        return object;
    }
};

} // namespace dds::xtypes::type_object_preview
