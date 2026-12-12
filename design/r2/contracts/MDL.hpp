#pragma once
// R2 DESIGN ONLY: Existing immutable arena and declaration metadata
#include "FND_GRAPH.hpp"
#include "COMMON.hpp"
#include <dds/xtypes/detail/TypeArena.hpp>
#include <dds/xtypes/detail/DeclarationMetadata.hpp>
namespace dds::xtypes::design_r2 {
using detail::TypeArena; using detail::DeclarationMetadata;
}
