// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "DynamicType.hpp"
#include "Annotations.hpp"

namespace dds::core::xtypes {
class StructType;
template<class T> class UnionType;
// A detached member input, or an owning projection of a frozen declaration.
// The latter retains the underlying MemberView and must not be silently
// copied back as a detached input, which could lose source metadata.
class MemberType {
    using Access=preview_detail::AnnotationAccess;
    using ModelMember=dds::xtypes::detail::MemberView;
public:
    MemberType(const std::string& name,const DynamicType& type):MemberType(name,type,std::vector<Annotation>{}) {}
    MemberType(const std::string& name,const DynamicType& type,const Annotation& annotation)
        :MemberType(name,type,std::vector<Annotation>{annotation}) {}
    MemberType(const std::string& name,const DynamicType& type,const std::vector<Annotation>& annotations)
        :name_(name),type_(type),annotations_(annotations) {
        if (!dds::xtypes::detail::descriptor_identifier(name,false) || type.is_nil()) throw std::invalid_argument("member descriptor");
        validate_annotations();
    }
    template<class Iter> MemberType(const std::string& name,const DynamicType& type,const Iter& begin,const Iter& end)
        :MemberType(name,type,std::vector<Annotation>(begin,end)) {}
    const std::string& name() const noexcept {return name_;}
    const DynamicType& type() const noexcept {return type_;}
    MemberType add_annotation(const Annotation& value) const {
        auto result=annotation_edit_input();result.annotations_.push_back(value);result.validate_annotations();return result;
    }
    MemberType remove_annotation(const Annotation& value) const {
        auto result=annotation_edit_input();
        const auto it=std::find_if(result.annotations_.begin(),result.annotations_.end(),[&](const auto& a){return Access::same(a,value);});
        if (it==result.annotations_.end()) throw std::invalid_argument("annotation not found");
        result.annotations_.erase(it);return result;
    }
    // Explicit preview extensions for inspecting detached/reflected inputs.
    const std::vector<Annotation>& annotations() const noexcept {return annotations_;}
    std::uint32_t effective_id() const {
        if(sample_id_)return *sample_id_;
        if(!view_ || !view_->get_id())throw std::logic_error("member has no declared ID");
        return *view_->get_id();
    }
private:
    friend class StructType;
    friend class DynamicData;
    template<class T> friend class UnionType;
    // A reflected argument must identify the exact declaring snapshot. A
    // detached input must match the current member's name, type and ordered
    // explicit annotations. Never remove a different member by name alone.
    // Runtime elements have no declaration site or IDL identifier.
    MemberType(std::uint32_t id,DynamicType type):type_(std::move(type)),sample_id_(id) {}
    bool matches_removal(const MemberType& candidate) const {
        if(sample_id_ || candidate.sample_id_)return false;
        if (!candidate.view_) return false;
        if (view_) return view_->same_declaration(*candidate.view_);
        if (name_!=candidate.name_ || annotations_.size()!=candidate.annotations_.size()) return false;
        for (std::size_t i=0;i<annotations_.size();++i)
            if (!Access::same(annotations_[i],candidate.annotations_[i])) return false;
        return dds::xtypes::detail::same_resolved_declaration(model_type(),candidate.model_type());
    }
    // The historical member operation returns a member value, not an edit
    // to its owner. Only preview-created local declarations are known to be
    // losslessly representable as a detached input. Imported/inherited
    // declarations may carry unprojected metadata and remain unsupported.
    MemberType annotation_edit_input() const {
        if (sample_id_ || (view_ && !plain_local_input_)) throw dds::xtypes::detail::psm2012::UnsupportedProjection();
        auto result=*this;
        result.view_.reset();result.plain_local_input_=false;
        return result;
    }
    void require_detached() const {if (view_ || sample_id_) throw std::logic_error("reflected member insertion not supported");}
    void validate_annotations() const {
        Access::validate_unique(annotations_);
        for (const auto& a:annotations_) {
            switch (a.annotation_kind()) {
            case AnnotationKind::ID_ANNOTATION_TYPE:
                if (!dds::xtypes::detail::valid_member_id(Access::value(a),dds::xtypes::detail::MemberIdRange::StrictV13))
                    throw std::invalid_argument("member ID range");
                break;
            case AnnotationKind::KEY_ANNOTATION_TYPE:case AnnotationKind::MUST_UNDERSTAND_ANNOTATION_TYPE:break;
            default:throw std::invalid_argument("member annotation target");
            }
        }
    }
    // detached 입력의 명시 @id만 반환한다. 자동 할당은 각 진입점이 담당하며
    // 이미 발행된 멤버를 삽입 입력으로 사용하면 예외다.
    std::optional<std::uint32_t> explicit_id() const {
        require_detached();
        for (const auto& a:annotations_) if (a.annotation_kind()==AnnotationKind::ID_ANNOTATION_TYPE) return Access::value(a);
        return {};
    }
    dds::xtypes::detail::TypeRef model_type() const {return DynamicType::native(type_).model_type();}
    void apply(dds::xtypes::detail::TypeBuilderCore& builder,dds::xtypes::detail::AnnotationSiteKind kind,
            std::size_t local,dds::xtypes::detail::ArenaLimits limits) const {
        Access::apply(builder,kind,local,annotations_,limits);
    }
    static MemberType reflect(const ModelMember& view,bool plain_local_input=false) {
        const auto owner=view.declaring_type();
        auto type=DynamicType::reflect(DynamicType::Native(view.get_type()));
        MemberType member(view.get_name(),type,Access::reflect(owner,view.site()));
        member.view_=view;member.plain_local_input_=plain_local_input;
        for (const auto& a:member.annotations_) if (a.annotation_kind()==AnnotationKind::ID_ANNOTATION_TYPE &&
                Access::value(a)!=member.effective_id()) throw std::logic_error("member ID projection mismatch");
        return member;
    }
    std::string name_;
    DynamicType type_;
    std::vector<Annotation> annotations_;
    std::optional<ModelMember> view_;
    std::optional<std::uint32_t> sample_id_;
    bool plain_local_input_=false;
};
// Historical helpers inspect explicit annotations, not inferred wire flags.
inline bool has_annotation(const MemberType& member,AnnotationKind::type kind) {
    for (const auto& a:member.annotations()) if (a.annotation_kind()==kind) return true;
    return false;
}
inline bool isKey(const MemberType& member) {return has_annotation(member,AnnotationKind::KEY_ANNOTATION_TYPE);}
inline bool isMustUnderstand(const MemberType& member) {return has_annotation(member,AnnotationKind::MUST_UNDERSTAND_ANNOTATION_TYPE);}
inline bool hasId(const MemberType& member) {return has_annotation(member,AnnotationKind::ID_ANNOTATION_TYPE);}
inline std::int32_t getId(const MemberType& member) {
    for (const auto& a:member.annotations()) if (a.annotation_kind()==AnnotationKind::ID_ANNOTATION_TYPE)
        return static_cast<std::int32_t>(preview_detail::AnnotationAccess::value(a));
    throw std::logic_error("member has no explicit ID annotation");
}
} // namespace dds::core::xtypes
