#pragma once
#include <dds/xtypes/detail/BindingDataReference.hpp>
#include <dds/xtypes/detail/BindingCalls.hpp>
#include "../include/dds/core/xtypes/Annotations.hpp"
#include "../include/dds/core/xtypes/TypeKind.hpp"
namespace dds::core::runtime {
using xtypes::Annotation;
using xtypes::TypeKind;
using xtypes::AnnotationKind;
using xtypes::ExtensibilityKind;
using xtypes::IdAnnotation;
namespace annotation=xtypes::annotation;
namespace preview_detail {using xtypes::preview_detail::AnnotationAccess;}
}
#include "backend/DynamicData.hpp"
#include "backend/StructType.hpp"
#include "backend/UnionType.hpp"
#include "backend/CollectionTypes.hpp"
#include "backend/TypeProvider.hpp"
