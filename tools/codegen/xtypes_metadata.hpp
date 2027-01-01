// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
// Opt-in registration path. Metadata is never reconstructed per sample.
#include "OrdinaryTypeInformation.hpp"
#include <dds/xtypes/detail/IdlTypeParser.hpp>
#include <dds/xtypes/detail/TypeLookupStore.hpp>

namespace xtypes_gen {
namespace native=::dds::xtypes::detail;
namespace object=::dds::xtypes::type_object_preview;
struct ExpandedSource final : native::TypeSourceResolver {
    native::Status resolve(const native::ParserSourceRequest&,native::OperationBudget&,
                           native::ParserSourceText&) noexcept override {
        return native::Status::Unsupported;
    }
};
template<class T>
native::Status load_schema(native::OperationBudget& work,native::TypeRef& type){
    native::TypeParser parser(std::make_shared<ExpandedSource>(),std::make_shared<native::IdlTypeParser>(),{});
    native::TypeParseOptions opts{native::TypeSyntax::Idl,{}, {1048576,256,0,64,0,64*1024*1024}};
    opts.memory=native::ParserMemoryPolicy::SourceBoundedDom;
    return parser.load_named_document({"local:generated.idl",T::xt_idl()},T::xt_name,opts,work,type);
}

template<class T>
native::Status publish_metadata(native::TypeLookupStore& store,native::OperationBudget& work,
                                object::NativePublication& result){
    native::TypeRef type;
    const auto rc=load_schema<T>(work,type);
    if(rc!=native::Status::Ok)return rc;
    return object::project_generated_objects(type,store,::dds::cdr::Endianness::LITTLE,{},1048576,1048576,work,result);
}
}
