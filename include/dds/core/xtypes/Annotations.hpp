// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <dds/xtypes/detail/Psm2012UnionAnnotation.hpp>
#include <dds/xtypes/detail/OperationBudget.hpp>
#include <unordered_set>

namespace dds::core::xtypes {
// Preview values: the 2012 source inconsistently declares TAnnotation::kind
// as TypeKind and lacks a BitBound enumerator. Keep annotation_kind() separate.
struct AnnotationKind_def {
    enum type {ID_ANNOTATION_TYPE, OPTIONAL_ANNOTATION_TYPE, KEY_ANNOTATION_TYPE,
        SHARED_ANNOTATION_TYPE, NESTED_ANNOTATION_TYPE, EXTENSIBILITY_ANNOTATION_TYPE,
        MUST_UNDERSTAND_ANNOTATION_TYPE, VERBATIM_ANNOTATION_TYPE, BITSET_ANNOTATION_TYPE,
        BIT_BOUND_ANNOTATION_TYPE}; // preview extension, not a normative numeric code
};
struct ExtensibilityKind_def {enum type {FINAL, EXTENSIBLE, MUTABLE};};
// Use explicit values pending the common DDS safe_enum mapping.
using AnnotationKind=AnnotationKind_def;
using ExtensibilityKind=ExtensibilityKind_def;
namespace preview_detail {struct AnnotationAccess;}
class Annotation {
public:
    Annotation()=default;
    virtual ~Annotation()=default;
    bool is_nil() const noexcept {return !kind_;}
    AnnotationKind::type annotation_kind() const {
        if (!kind_) throw std::invalid_argument("nil annotation");
        return *kind_;
    }
protected:
    Annotation(AnnotationKind::type kind,std::uint32_t value=0):kind_(kind),value_(value) {}
    std::uint32_t value(AnnotationKind::type expected) const {
        if (annotation_kind()!=expected) throw std::invalid_argument("annotation kind mismatch");
        return value_;
    }
private:
    friend struct preview_detail::AnnotationAccess;
    std::optional<AnnotationKind::type> kind_;
    std::uint32_t value_=0;
};
class IdAnnotation : public Annotation {
public:
    explicit IdAnnotation(std::uint32_t id):Annotation(AnnotationKind::ID_ANNOTATION_TYPE,id) {
        if (!dds::xtypes::detail::valid_member_id(id,dds::xtypes::detail::MemberIdRange::StrictV13))
            throw std::invalid_argument("annotation member ID");
    }
    std::uint32_t id() const {return value(AnnotationKind::ID_ANNOTATION_TYPE);}
};
class KeyAnnotation : public Annotation {
public: KeyAnnotation():Annotation(AnnotationKind::KEY_ANNOTATION_TYPE) {}
};
class NestedAnnotation : public Annotation {
public: NestedAnnotation():Annotation(AnnotationKind::NESTED_ANNOTATION_TYPE) {}
};
class MustUnderstandAnnotation : public Annotation {
public: MustUnderstandAnnotation():Annotation(AnnotationKind::MUST_UNDERSTAND_ANNOTATION_TYPE) {}
};
class ExtensibilityAnnotation : public Annotation {
public:
    using ExtensibilityKind=dds::core::xtypes::ExtensibilityKind;
    explicit ExtensibilityAnnotation(ExtensibilityKind::type kind):Annotation(AnnotationKind::EXTENSIBILITY_ANNOTATION_TYPE,static_cast<std::uint32_t>(kind)) {
        if (kind!=ExtensibilityKind::FINAL && kind!=ExtensibilityKind::MUTABLE)
            throw std::logic_error("historical extensibility mapping not supported");
    }
    ExtensibilityKind::type extensibility_kind() const {return static_cast<ExtensibilityKind::type>(value(AnnotationKind::EXTENSIBILITY_ANNOTATION_TYPE));}
};
class BitBoundAnnotation : public Annotation {
public:
    explicit BitBoundAnnotation(std::uint32_t bound):Annotation(AnnotationKind::BIT_BOUND_ANNOTATION_TYPE,bound) {
        if (!bound || bound>64) throw std::invalid_argument("bit bound");
    }
    std::uint32_t bound() const {return value(AnnotationKind::BIT_BOUND_ANNOTATION_TYPE);}
};
namespace annotation {
inline IdAnnotation Id(std::uint32_t id) {return IdAnnotation(id);}
inline KeyAnnotation Key() {return KeyAnnotation();}
inline NestedAnnotation Nested() {return NestedAnnotation();}
inline MustUnderstandAnnotation MustUnderstand() {return MustUnderstandAnnotation();}
inline ExtensibilityAnnotation Extensibility(ExtensibilityKind::type kind) {return ExtensibilityAnnotation(kind);}
inline ExtensibilityAnnotation Final() {return Extensibility(ExtensibilityKind::FINAL);}
inline ExtensibilityAnnotation Mutable() {return Extensibility(ExtensibilityKind::MUTABLE);}
// The source declares BitBound() as returning BitsetAnnotation; the preview
// deliberately returns the corresponding bound value, not a bitset marker.
inline BitBoundAnnotation BitBound(std::uint32_t bound) {return BitBoundAnnotation(bound);}
} // namespace annotation
namespace preview_detail {
namespace model=dds::xtypes::detail;
namespace psm=dds::xtypes::detail::psm2012;
struct AnnotationAccess {
    // Logical projection work, not allocator overhead or RSS. Report the
    // first binding budget failure without constructing another diagnostic.
    static void charge_projection(model::OperationBudget* budget,std::size_t steps,
                                  std::size_t items=0,std::size_t bytes=0) {
        if(!budget)return;
        const auto st=budget->charge(steps,items,bytes);
        if(st==model::Status::Ok)return;
        model::ErrorContext error{};error.code=st;error.stage=model::ErrorStage::Binding;
        budget->record_failure(error);
        throw std::length_error("Modern projection budget");
    }
    static std::uint32_t value(const Annotation& a) {return a.value_;}
    static bool same(const Annotation& a,const Annotation& b) {return a.kind_==b.kind_ && a.value_==b.value_;}
    static void validate_unique(const std::vector<Annotation>& annotations) {
        std::unordered_set<int> seen;
        for (const auto& a:annotations) if (!seen.insert(a.annotation_kind()).second)
            throw std::invalid_argument("duplicate annotation kind");
    }
    static psm::AnnotationInput input(const Annotation& a) {
        switch (a.annotation_kind()) {
        case AnnotationKind::ID_ANNOTATION_TYPE:return psm::AnnotationInput::id(a.value_);
        case AnnotationKind::KEY_ANNOTATION_TYPE:return psm::AnnotationInput::key();
        case AnnotationKind::NESTED_ANNOTATION_TYPE:return psm::AnnotationInput::nested();
        case AnnotationKind::MUST_UNDERSTAND_ANNOTATION_TYPE:return psm::AnnotationInput::must_understand();
        case AnnotationKind::EXTENSIBILITY_ANNOTATION_TYPE:
            if (a.value_==ExtensibilityKind::FINAL) return psm::AnnotationInput::final_type();
            if (a.value_==ExtensibilityKind::MUTABLE) return psm::AnnotationInput::mutable_type();
            break;
        case AnnotationKind::BIT_BOUND_ANNOTATION_TYPE:return psm::AnnotationInput::bit_bound(a.value_);
        default:break;
        }
        throw psm::UnsupportedProjection();
    }
    static void apply(model::TypeBuilderCore& builder,model::AnnotationSiteKind site,std::size_t index,
            const std::vector<Annotation>& annotations,model::ArenaLimits limits) {
        validate_unique(annotations);
        for (const auto& a:annotations) input(a).apply(builder,site,index,limits);
    }
    // The reflected list was validated when the immutable projection was
    // created. Adding one kind needs a linear check, not a copied vector
    // and a second hash set. The original owner is never mutated.
    static model::TypeRef add_root(const model::TypeRef& owner,const std::vector<Annotation>& existing,
            const Annotation& a,model::ArenaLimits limits) {
        const auto kind=a.annotation_kind();
        if(std::any_of(existing.begin(),existing.end(),[&](const auto& current){
                return current.annotation_kind()==kind;}))
            throw std::invalid_argument("duplicate annotation kind");
        auto builder=model::TypeBuilderFactoryCore::create_type_copy(owner,limits);
        input(a).apply(*builder,model::AnnotationSiteKind::Type,0,limits);
        return builder->build().model_type();
    }
    static model::TypeRef remove_root(const model::TypeRef& owner,const Annotation& a,model::ArenaLimits limits) {
        const auto all=reflect(owner,{owner.node(),model::AnnotationSiteKind::Type,0});
        if (std::none_of(all.begin(),all.end(),[&](const auto& current){return same(a,current);}))
            throw std::invalid_argument("annotation not found");
        const char* name=nullptr;
        switch (a.annotation_kind()) {
        case AnnotationKind::NESTED_ANNOTATION_TYPE:name="nested";break;
        case AnnotationKind::EXTENSIBILITY_ANNOTATION_TYPE:
            if (a.value_==ExtensibilityKind::FINAL) name="final";
            else if (a.value_==ExtensibilityKind::MUTABLE) name="mutable";
            break;
        default:break;
        }
        if (!name) throw psm::UnsupportedProjection();
        return model::TypeGraphDraft::without_aggregate_annotation(owner,name,limits);
    }
    // Exact projection of the preview's retained builtin forms. Other source
    // annotations are not silently dropped or replaced by resolved flags.
    static Annotation reflect(const model::BuiltinOccurrence& o) {
        if (!o.lexical) throw psm::UnsupportedProjection();
        const auto& args=*o.lexical;
        if (args.empty()) {
            if (o.name=="key") return annotation::Key();
            if (o.name=="nested") return annotation::Nested();
            if (o.name=="must_understand") return annotation::MustUnderstand();
            if (o.name=="final") return annotation::Final();
            if (o.name=="mutable") return annotation::Mutable();
        } else if (args.size()==1 && o.name=="extensibility") {
            // 정식 @extensibility의 지원 값은 같은 PSM 투영으로 읽는다. 원본 표기는 native snapshot에 남는다.
            const auto it=args.find("value");
            if (it!=args.end()) {
                if (it->second=="FINAL") return annotation::Final();
                if (it->second=="MUTABLE") return annotation::Mutable();
            }
        } else if (args.size()==1 && (o.name=="id" || o.name=="bit_bound")) {
            const auto it=args.find("value");
            if (it!=args.end()) {
                std::size_t steps=1024;
                const auto v=std::get<std::uint64_t>(model::AnnotationLiteral::parse_integer(it->second,false,steps));
                if (v<=(std::numeric_limits<std::uint32_t>::max)()) {
                    const auto n=static_cast<std::uint32_t>(v);
                    if (o.name=="id") return annotation::Id(n);
                    return annotation::BitBound(n);
                }
            }
        }
        throw psm::UnsupportedProjection();
    }
    static std::vector<Annotation> reflect(const model::TypeRef& owner,model::AnnotationSite site) {
        return reflect(owner,site,nullptr);
    }
    static std::vector<Annotation> reflect(const model::TypeRef& owner,model::AnnotationSite site,
                                           model::OperationBudget* budget) {
        charge_projection(budget,1,1);
        if (!owner.custom_annotations(site).empty()) throw psm::UnsupportedProjection();
        const auto& occurrences=owner.builtin_occurrences(site);
        std::vector<Annotation> result;
        if(budget){
            if(occurrences.size()>(std::numeric_limits<std::size_t>::max)()/sizeof(Annotation))
                throw std::length_error("Modern annotation vector extent");
            charge_projection(budget,0,0,occurrences.size()*sizeof(Annotation));
            result.reserve(occurrences.size());
        }
        for (const auto& occurrence:occurrences) {
            charge_projection(budget,1,1);
            charge_projection(budget,occurrence->name.size());
            if(budget && occurrence->lexical)for(const auto& arg:*occurrence->lexical){
                charge_projection(budget,1,1);
                charge_projection(budget,arg.first.size());
                charge_projection(budget,arg.second.size());
            }
            result.push_back(reflect(*occurrence));
        }
        if(budget)for(const auto& a:result){(void)a;charge_projection(budget,1,1,sizeof(int));}
        validate_unique(result);return result;
    }
};
} // namespace preview_detail
} // namespace dds::core::xtypes
