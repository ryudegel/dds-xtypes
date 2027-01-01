// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/frontend/IdlTypeIndex.hpp>
#include <dds/xtypes/traditional/DynamicData.hpp>
#include <dds/core/xtypes/DynamicData.hpp>
#include <dds/core/xtypes/PrimitiveTypes.hpp>
#include <dds/core/xtypes/CollectionTypes.hpp>
#include <dds/xtypes/frontend/LocalXmlImport.hpp>
#include <chrono>
#include <fstream>
#include <cstdlib>
#include <cstdio>
#include <cstdint>
#include <stdexcept>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <array>
#ifdef _DEBUG
#include <crtdbg.h>
#endif
#endif
namespace t=dds::xtypes::traditional;
namespace m=dds::core::xtypes;
namespace f=dds::xtypes::frontend;
namespace fs=std::filesystem;
static constexpr auto xml="<types><struct name='Item'><member name='rpm' type='int32'/></struct></types>";
struct XmlFixture {
    const fs::path dir=fs::temp_directory_path()/("xtypes-memory-"+std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count()));
    const fs::path path=dir/"item.xml";
    XmlFixture(){
        if(!fs::create_directory(dir))throw std::runtime_error("create XML test directory");
        std::ofstream out(path);
        out<<xml;
        if(!out)throw std::runtime_error("write XML test document");
    }
    ~XmlFixture(){std::error_code ec;fs::remove_all(dir,ec);}
};
static void cycle(const fs::path& path){
    if(f::load_xml_document("<types><struct></types>","Item")||
       f::load_xml_document(xml,"Missing"))std::abort();
    auto mem=f::load_xml_document(xml,"Item");
    auto file=f::load_xml_file(path,"Item");
    if(!mem||!file||!mem->equals(file))std::abort();
    f::ScopedIdlImport source(".");
    auto builder=t::DynamicTypeBuilderFactory::create_type_w_document(
        "module Leak { struct Item { long value; }; };","Leak::Item",{});
    if(!builder)std::abort();
    auto type=builder->build();
    auto data=t::DynamicDataFactory::create_data(type);
    if(!data||data->set_int32_value(data->get_member_id_by_name("value"),1))std::abort();
    auto copy=data->clone();
    if(!data->equals(copy)||t::DynamicDataFactory::delete_data(copy))std::abort();
    m::SequenceType seq(m::PrimitiveType<std::int32_t>(),16);
    m::DynamicData sample(seq);sample.resize(4);
    sample.value<std::int32_t>(0,42);
    if(!sample.equals(sample.clone()))std::abort();
}
#ifdef _WIN32
// Release diagnostic: sum live process-heap blocks after all local owners expire.
// Do not allocate or call the CRT while a heap is locked.
static std::size_t busy(){
    std::array<HANDLE,256> heaps{};
    const DWORD count=GetProcessHeaps(static_cast<DWORD>(heaps.size()),heaps.data());
    if(!count||count>heaps.size())std::abort();
    std::size_t total=0;
    for(DWORD i=0;i<count;++i){
        PROCESS_HEAP_ENTRY e{};
        if(!HeapLock(heaps[i]))std::abort();
        while(HeapWalk(heaps[i],&e))if(e.wFlags&PROCESS_HEAP_ENTRY_BUSY)total+=e.cbData;
        auto error=GetLastError();
        if(!HeapUnlock(heaps[i])||error!=ERROR_NO_MORE_ITEMS)std::abort();
    }
    return total;
}
#endif
int main(){
    XmlFixture fixture;
    for(int i=0;i<100;++i)cycle(fixture.path);
#if defined(_WIN32) && defined(_DEBUG)
    _CrtMemState before{},after{},delta{};
    _CrtMemCheckpoint(&before);
    auto* probe=_malloc_dbg(16384,_NORMAL_BLOCK,__FILE__,__LINE__);
    _CrtMemCheckpoint(&after);
    if(!probe||!_CrtMemDifference(&delta,&before,&after)||
       delta.lSizes[_NORMAL_BLOCK]<16384)return 3;
    _free_dbg(probe,_NORMAL_BLOCK);
    _CrtMemCheckpoint(&before);
#elif defined(_WIN32)
    auto initial=busy();
    auto* probe=HeapAlloc(GetProcessHeap(),0,16384);
    if(!probe||busy()<initial+16384)return 3;
    HeapFree(GetProcessHeap(),0,probe);
    auto before=busy();
#endif
    for(int i=0;i<2000;++i)cycle(fixture.path);
#if defined(_WIN32) && defined(_DEBUG)
    _CrtMemCheckpoint(&after);
    if(_CrtMemDifference(&delta,&before,&after)){
        _CrtMemDumpStatistics(&delta);return 1;
    }
#elif defined(_WIN32)
    auto after=busy();
    std::printf("process heap before %zu after %zu\n",before,after);
    if(after>before)return 2;
#endif
    std::puts("2000 IDL, XML and data ownership cycles completed");
    return 0;
}
