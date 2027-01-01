// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/frontend/LocalXmlImport.hpp>
#include <dds/core/xtypes/TypeProvider.hpp>
#include <dds/xtypes/extensions/BindingInterop.hpp>
#include <filesystem>
#include <stdexcept>

namespace modern=dds::core::xtypes;
namespace classic=dds::xtypes::traditional;
namespace extensions=dds::xtypes::extensions;
static void require(bool value,int line) {if(!value) throw std::runtime_error("installed XML check at line "+std::to_string(line));}
#define check(value) require((value),__LINE__)
int main(int argc,char** argv) {
    check(argc==2);
    const auto path=std::filesystem::absolute(std::filesystem::u8path(argv[1]));
    const auto uri=dds::xtypes::frontend::file_url(path);
    modern::DynamicType retained;
    {
        dds::xtypes::frontend::ScopedXmlImport source(path.parent_path());
        const auto all=modern::TypeProvider::load_types(uri);
        check(all.size()==2 && all[0].name()=="M::Record" && all[1].name()=="M::Other");
        retained=modern::TypeProvider::load_type(uri,"::M::Record");
        check(modern::TypeProvider::load_type(uri).name()=="M::Record");
        const auto classic_type=extensions::to_traditional(retained);
        check(classic_type && classic_type->get_member_count()==1);
        classic::DynamicTypeMemberRef member;
        check(classic_type->get_member(member,7)==classic::RETCODE_OK);
        classic::MemberDescriptor descriptor;
        check(member->get_descriptor(descriptor)==classic::RETCODE_OK && descriptor.name=="value");
        check(descriptor.type && descriptor.type->get_kind()==classic::TK_INT32);
        check(extensions::to_modern(classic_type)==retained);
        auto builder=classic::DynamicTypeBuilderFactory::create_type_w_uri(uri,"M::Record",{});
        check(builder && builder->build()->get_name()=="M::Record");
        auto doc=classic::DynamicTypeBuilderFactory::create_type_w_document(
            "<types><struct name='LocalRecord'><member name='x' type='int32'/></struct></types>","LocalRecord",{});
        check(doc && doc->build()->get_member_count()==1);
        check(!classic::DynamicTypeBuilderFactory::create_type_w_uri(uri,"Missing",{}));
        check(!classic::DynamicTypeBuilderFactory::create_type_w_document("<types>","LocalRecord",{}));
    }
    // Lifetime of the immutable type is independent of the backend registration.
    check(retained.name()=="M::Record");
}
