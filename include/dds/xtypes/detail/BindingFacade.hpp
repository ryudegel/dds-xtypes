// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "BindingCore.hpp"
// Compatibility factories for the original internal pointer and reference consumers.
namespace dds::xtypes::detail::binding_candidate {
namespace traditional {
// Pointer argument style. Shared handles are provisional, not DDS _var ABI.
struct DynamicTypeBuilderFactory {
    static const DynamicTypeBuilderFactory* get_instance() noexcept {
        static const DynamicTypeBuilderFactory instance{};return &instance;
    }
    static Status delete_instance() noexcept {return FactoryCore::delete_instance();}
    static Status delete_type(TypeHandle* type) noexcept {return type?FactoryCore::delete_type(*type):Status::Ok;}
    static Status create_bitmask_type(std::uint32_t bound,BuilderHandle* out,ArenaLimits limits) noexcept {
        return out?FactoryCore::create_bitmask_type(bound,*out,limits):Status::BadParameter;
    }
    static Status create_string_type(std::uint32_t bound,BuilderHandle* out,ArenaLimits limits) noexcept {
        return out?FactoryCore::create_string_type(bound,*out,limits):Status::BadParameter;
    }
    static Status create_wstring_type(std::uint32_t bound,BuilderHandle* out,ArenaLimits limits) noexcept {
        return out?FactoryCore::create_wstring_type(bound,*out,limits):Status::BadParameter;
    }
    static Status create_sequence_type(const TypeHandle& element,std::uint32_t bound,BuilderHandle* out,ArenaLimits limits) noexcept {
        return out?FactoryCore::create_sequence_type(element,bound,*out,limits):Status::BadParameter;
    }
    static Status create_array_type(const TypeHandle& element,const std::vector<std::uint32_t>* bound,BuilderHandle* out,ArenaLimits limits) noexcept {
        return out && bound?FactoryCore::create_array_type(element,*bound,*out,limits):Status::BadParameter;
    }
    static Status create_map_type(const TypeHandle& key,const TypeHandle& element,std::uint32_t bound,BuilderHandle* out,ArenaLimits limits) noexcept {
        return out?FactoryCore::create_map_type(key,element,bound,*out,limits):Status::BadParameter;
    }
    static Status create_type(const TypeDescriptorProperties* d,BuilderHandle* out,ArenaLimits limits,DescriptorConstructionOptions options={}) noexcept {
        return d && out?FactoryCore::create_type(*d,*out,limits,options):Status::BadParameter;
    }
    static Status create_type_copy(const TypeHandle& source,BuilderHandle* out,ArenaLimits limits) noexcept {
        return out?FactoryCore::create_type_copy(source,*out,limits):Status::BadParameter;
    }
    static Status get_primitive_type(Kind kind,TypeHandle* out,ArenaLimits limits) noexcept {
        return out?FactoryCore::get_primitive_type(kind,*out,limits):Status::BadParameter;
    }
};
}
namespace modern {
// Reference argument style; delegates all work to exactly the same core.
using DynamicTypeBuilderFactory=FactoryCore;
}
} // namespace dds::xtypes::detail::binding_candidate
