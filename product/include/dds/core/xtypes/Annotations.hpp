// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <dds/xtypes/Values.hpp>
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
        if (id>dds::xtypes::detail::max_application_member_id)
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
}
