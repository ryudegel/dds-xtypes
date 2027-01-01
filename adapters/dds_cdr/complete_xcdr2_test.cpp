// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "../../tests/test_check.hpp"
#include <dds/xtypes/detail/TypeBuilderCore.hpp>
#include "CompleteXcdr2.hpp"
#include <dds/xtypes/detail/TypeRegistry.hpp>
#include <dds/xtypes/detail/TypeLookupDto.hpp>
#include <dds/xtypes/detail/TypeConsistency.hpp>
#include <dds/xtypes/detail/Representation.hpp>
#include <dds/xtypes/detail/EndpointMatch.hpp>
#include "TypeDiscoveryXcdr2.hpp"
#include "TypeLookupService.hpp"
#include "DynamicExecutionTypeSupport.hpp"
#include "BuiltinExecutionTypeSupport.hpp"
#include "OrdinaryTypeInformation.hpp"
#include <cstdlib>
#include <iostream>

namespace w=dds::xtypes::type_object_preview;
using dds::xtypes::detail::Kind;
namespace {
using xtypes_test::rejects;
std::string wire(std::string_view digits) {
    auto nibble=[](char c){return c<='9'?c-'0':c-'a'+10;};
    std::string result;
    for (std::size_t i=0;i<digits.size();i+=2) result.push_back(static_cast<char>((nibble(digits[i])<<4)|nibble(digits[i+1])));
    return result;
}
std::string hex(std::string_view bytes) {
    std::string result;
    for (const char c:bytes) {const auto b=static_cast<unsigned char>(c);result+="0123456789abcdef"[b>>4];result+="0123456789abcdef"[b&15];}
    return result;
}
std::string_view range(const std::vector<std::uint8_t>& bytes) {return {reinterpret_cast<const char*>(bytes.data()),bytes.size()};}
const dds::xtypes::detail::ArenaLimits limits{{1000,4000},100000};
w::CompleteHash fixture(const w::CompleteTypeObject& obj,std::string_view expected,std::string_view hash,
        const w::CompleteDependencies& deps={}) {
    const auto bytes=w::CompleteXcdr2::encode_object(obj,limits,deps);
    if (hex(range(bytes))!=expected) {std::cerr<<"expected "<<expected<<"\nactual   "<<hex(range(bytes))<<'\n';std::abort();}
    const w::CompleteHash id{w::equivalence_hash_bytes(range(bytes))};
    check(hex({reinterpret_cast<const char*>(id.bytes.data()),id.bytes.size()})==hash);
    const auto decoded=w::CompleteXcdr2::decode_object(id,range(bytes),limits,deps);
    check(w::CompleteXcdr2::encode_object(decoded,limits,deps)==bytes);
    for (std::size_t i=0;i<bytes.size();++i) {
        const auto truncated=range(bytes).substr(0,i);
        rejects<std::invalid_argument>([&]{(void)w::CompleteXcdr2::decode_object({w::equivalence_hash_bytes(truncated)},truncated,limits,deps);});
    }
    auto trailing=std::string(range(bytes));trailing+='\0';
    rejects<std::invalid_argument>([&]{(void)w::CompleteXcdr2::decode_object({w::equivalence_hash_bytes(trailing)},trailing,limits,deps);});
    rejects<std::length_error>([&]{(void)w::CompleteXcdr2::decode_object(id,range(bytes),limits,deps,bytes.size()-1);});
    rejects<std::length_error>([&]{(void)w::CompleteXcdr2::decode_object(id,range(bytes),limits,deps,1000,0);});
    auto wrong=id;wrong.bytes[0]^=1;
    rejects<std::invalid_argument>([&]{(void)w::CompleteXcdr2::decode_object(wrong,range(bytes),limits,deps);});
    return id;
}
void witnessed_fixture(const w::CompleteTypeObject& obj,std::string_view expected,std::string_view hash) {
    using X=w::CompleteXcdr2;
    const auto bytes=X::encode_object(obj,limits);
    if (hex(range(bytes))!=expected) {std::cerr<<"expected "<<expected<<"\nactual   "<<hex(range(bytes))<<'\n';std::abort();}
    const w::CompleteHash id{w::equivalence_hash_bytes(range(bytes))};
    check(hex({reinterpret_cast<const char*>(id.bytes.data()),id.bytes.size()})==hash);
    const auto decoded=X::decode_wire_object(id,range(bytes));
    check(X::encode_wire_object(decoded)==bytes);
    check(bool(X::verify_projected_type_ref(id,range(bytes),obj,limits)));
    rejects<std::invalid_argument>([&]{(void)X::decode_type_ref(id,range(bytes),limits);});
    for (std::size_t i=0;i<bytes.size();++i) {
        const auto truncated=range(bytes).substr(0,i);
        rejects<std::invalid_argument>([&]{(void)X::decode_wire_object({w::equivalence_hash_bytes(truncated)},truncated);});
    }
    auto wrong=id;wrong.bytes[0]^=1;
    rejects<std::invalid_argument>([&]{(void)X::decode_wire_object(wrong,range(bytes));});
    rejects<std::length_error>([&]{(void)X::decode_wire_object(id,range(bytes),bytes.size()-1);});
    rejects<std::length_error>([&]{(void)X::decode_wire_object(id,range(bytes),bytes.size(),0);});
    std::visit([](const auto& v) {
        using T=std::decay_t<decltype(v)>;
        if constexpr (std::is_same_v<T,w::CompleteEnumeratedType> || std::is_same_v<T,w::CompleteBitmaskType>) check(!v.projection);
        else if constexpr (std::is_same_v<T,w::CompleteBitsetType>) check(!v.unbased_extent);
        else if constexpr (std::is_same_v<T,w::CompleteAnnotationType>) {check(!v.declaration_order);for (const auto& p:v.parameters) check(!p.explicit_default);}
    },decoded);
}
void named_collection_fixture(const w::CompleteTypeObject& obj,std::string_view expected,std::string_view hash) {
    using X=w::CompleteXcdr2;
    const auto bytes=X::encode_wire_object(obj);
    if (hex(range(bytes))!=expected) {std::cerr<<"expected "<<expected<<"\nactual   "<<hex(range(bytes))<<'\n';std::abort();}
    const w::CompleteHash id{w::equivalence_hash_bytes(range(bytes))};
    check(hex({reinterpret_cast<const char*>(id.bytes.data()),id.bytes.size()})==hash);
    const auto decoded=X::decode_wire_object(id,range(bytes));
    check(X::encode_wire_object(decoded)==bytes);
    rejects<std::invalid_argument>([&]{(void)X::encode_object(obj,limits);});
    rejects<std::invalid_argument>([&]{(void)X::decode_type_ref(id,range(bytes),limits);});
    for (std::size_t i=0;i<bytes.size();++i) {
        const auto truncated=range(bytes).substr(0,i);
        rejects<std::invalid_argument>([&]{(void)X::decode_wire_object({w::equivalence_hash_bytes(truncated)},truncated);});
    }
    auto trailing=std::string(range(bytes));trailing+='\0';
    rejects<std::invalid_argument>([&]{(void)X::decode_wire_object({w::equivalence_hash_bytes(trailing)},trailing);});
    rejects<std::length_error>([&]{(void)X::decode_wire_object(id,range(bytes),bytes.size()-1);});
    auto wrong=id;wrong.bytes[0]^=1;
    rejects<std::invalid_argument>([&]{(void)X::decode_wire_object(wrong,range(bytes));});
}
void id_fixture(const w::TypeIdentifier& id,std::string_view expected) {
    const auto bytes=w::CompleteXcdr2::encode_identifier(id);
    check(range(bytes)==wire(expected));
    check(w::CompleteXcdr2::encode_identifier(w::CompleteXcdr2::decode_identifier(range(bytes)))==bytes);
    for (std::size_t i=0;i<bytes.size();++i) rejects<std::invalid_argument>([&]{(void)w::CompleteXcdr2::decode_identifier(range(bytes).substr(0,i));});
}
}
static void component_dependencies(){
    using namespace dds::xtypes::detail;
    TypeArenaBuilder b({{7,14},10000});for(int i=0;i<7;++i)b.reserve_node();
    b.define_node(0,StructSpec{"Parent",AggregateExt::Final,{},{{1,"parents",1},{2,"child",2},{3,"leaf",4}}});
    b.define_node(1,SequenceSpec{0,4});
    b.define_node(2,StructSpec{"Child",AggregateExt::Final,{},{{1,"children",3}}});
    b.define_node(3,SequenceSpec{2,4});
    b.define_node(4,StructSpec{"Leaf",AggregateExt::Final,{},{{1,"value",5}}});
    b.define_node(5,PrimitiveSpec{Kind::Int32});
    b.define_node(6,StructSpec{"Envelope",AggregateExt::Final,{},{{1,"payload",0}}});
    TypeRef type(b.freeze(),0);
    OperationBudget budget({1000000000,10000000,128,1000000000});
    w::NativeComponentPublication result{};
    auto st=w::project_native_component(type,65536,65536,budget,result);
    check(st==Status::Ok && result.snapshot.records.size()==6);
    const auto clock=std::make_shared<int>(1);
    for(auto endian:{dds::cdr::Endianness::LITTLE,dds::cdr::Endianness::BIG}){
        auto cache=std::make_shared<TypeLookupStore>(8,65536,8,78,
            LookupClock{clock,[](const void*) noexcept ->std::uint64_t{return 1;}});
        w::TypeLookupService service(cache,{4,2,4,1,8,65536,5});
        w::LookupAdvertisementLease lease;
        const ArenaLimits component_limits{{64,256},100000};
        check(service.pin_component_sequence(type,component_limits,endian,{0,0,true,false},65536,65536,budget,lease)==Status::Ok);
        const auto adv=w::TypeInformationWire::decode(range(lease.get()->body),65536,65536,endian);
        check(!adv.minimal.known_total() && adv.complete.known_total()==2 &&
              adv.complete.dependent_typeids.empty() && adv.minimal.dependent_typeids.empty());
        auto index=adv;
        std::vector<w::TypeIdentifier> expected;
        MixedLookupReply received;
        for(auto* domain:{&index.complete,&index.minimal}){
            const LookupPeer owner{{},11},other{{},12};
            DependencyPage page;
            DependencyQuery query{{domain->root.id},{}};
            check(service.get_dependencies(owner,lease,query,budget,page)==Status::Ok && page.ids.size()==1 && page.continuation);
            query.continuation=page.continuation;
            const auto first=page.ids.front();
            check(service.get_dependencies(other,lease,query,budget,page)==Status::Precondition);
            check(service.get_dependencies(owner,lease,query,budget,page)==Status::Ok && page.ids.size()==1 && !page.continuation);
            const auto second=page.ids.front();
            check(first.id.value.index()!=second.id.value.index());
            domain->dependent_typeids={first,second};
            for(const auto& item:{domain->root,first,second}){
                check(cache->erase(item.id,budget)==Status::Precondition);
                MixedLookupReply reply;
                LookupDeadline deadline{};
                check(cache->deadline_after(5,deadline)==Status::Ok);
                check(service.get_snapshot({{item.id}},deadline,budget,reply)==Status::Ok &&
                      reply.records.size()==1 && reply.records.front().body.size()==item.serialized_body_size);
                expected.push_back(item.id);
                received.records.push_back(std::move(reply.records.front()));
            }
            check(service.get_dependencies(owner,lease,query,budget,page)==Status::Precondition);
        }
        auto destination=std::make_shared<TypeLookupStore>(8,65536,8,79,
            LookupClock{clock,[](const void*) noexcept ->std::uint64_t{return 1;}});
        w::TypeLookupService receiver(destination,{4,2,4,8,8,65536,5});
        const LookupPeer peer{{},31};
        w::AssemblyTicket ticket{};
        const w::AssemblyRequest request{1,{expected}};
        check(receiver.begin_assembly(peer,expected,request,budget,ticket)==Status::Ok);
        check(receiver.stage_snapshot(ticket,peer,request,received,budget)==Status::Ok);
        const auto publish=[&](const auto& input){
            return receiver.publish_component_sequence(ticket,peer,input,lease.get()->mapping,component_limits,65536,65536,budget);
        };
        check(publish(adv)==Status::InsufficientInformation);
        auto wrong=index;
        std::swap(wrong.complete.root,wrong.minimal.root);
        check(publish(wrong)!=Status::Ok);
        wrong=index;
        wrong.minimal.dependent_typeids[1]=wrong.minimal.dependent_typeids[0];
        check(publish(wrong)==Status::Malformed);
        auto broken=lease.get()->mapping;
        check(!broken.components.empty());
        broken.components.begin()->second.bytes.front()^=1;
        check(receiver.publish_component_sequence(ticket,peer,index,broken,component_limits,65536,65536,budget)!=Status::Ok);
        w::LookupUsage before_retry{};
        check(receiver.usage(before_retry)==Status::Ok && !before_retry.records && before_retry.assemblies==1);
        ++index.minimal.dependent_typeids.front().serialized_body_size;
        check(publish(index)==Status::Malformed);
        --index.minimal.dependent_typeids.front().serialized_body_size;
        w::LookupUsage usage{};
        check(receiver.usage(usage)==Status::Ok && usage.records==0 && usage.assemblies==1);
        check(publish(index)==Status::Ok);
        check(receiver.usage(usage)==Status::Ok && usage.records==6 && usage.assemblies==0);
        // A nonrecursive envelope uses ordinary root hashes and the
        // exact same component bodies as the direct member projection.
        const auto envelope=type.related(6);
        w::LookupAdvertisementLease outer;
        check(service.pin_component_sequence(envelope,component_limits,endian,{},65536,65536,budget,outer)==Status::Ok);
        const auto full=w::TypeInformationWire::decode(range(outer.get()->body),65536,65536,endian);
        check(std::holds_alternative<w::CompleteHash>(full.complete.root.id.value) &&
              std::holds_alternative<w::MinimalHash>(full.minimal.root.id.value));
        expected.clear();
        for(const auto* d:{&full.complete,&full.minimal}){
            check(d->advertises_all() && d->dependent_typeids.size()==3);
            expected.push_back(d->root.id);
            DependencyQuery q{{d->root.id},{}};
            for(std::size_t i=0;i<3;++i){
                DependencyPage page;
                check(service.get_dependencies(peer,outer,q,budget,page)==Status::Ok && page.ids.size()==1);
                expected.push_back(page.ids.front().id);
                q.continuation=page.continuation;
                check(bool(q.continuation)==(i<2));
            }
        }
        const w::AssemblyRequest wrapped{2,{expected}};
        LookupDeadline deadline{};
        check(cache->deadline_after(5,deadline)==Status::Ok);
        MixedLookupReply snapshot;
        check(cache->get_mixed_before(wrapped.query,deadline,budget,snapshot)==Status::Ok && snapshot.records.size()==8);
        // Independent Annex B reference, design/r2_3/P0_SCC_REFERENCE_942.py.
        // Check resolved extents separately from the canonical group hashes.
        const auto reference=[&](const char* digest,std::size_t size){
            const auto expected_hash=wire(digest);
            return std::any_of(snapshot.records.begin(),snapshot.records.end(),[&](const auto& record){
                if(record.body.size()!=size)return false;
                const auto matches=[&](const auto& hash){
                    return std::string_view(reinterpret_cast<const char*>(hash.data()),hash.size())==expected_hash;
                };
                if(const auto* h=std::get_if<w::CompleteHash>(&record.id.value))return matches(h->bytes);
                if(const auto* h=std::get_if<w::MinimalHash>(&record.id.value))return matches(h->bytes);
                if(const auto* g=std::get_if<w::CompleteComponentMemberId>(&record.id.value))
                    return g->index==0 && g->length==2 && matches(g->component.bytes);
                if(const auto* g=std::get_if<w::MinimalComponentMemberId>(&record.id.value))
                    return g->index==0 && g->length==2 && matches(g->component.bytes);
                return false;
            });
        };
        check(reference("27748010794fc81396ac31038aef",250));
        check(reference("af10511a266387fc083803f541c9",60));
        check(reference("3028df51d7e13e571ede710d3123",158));
        check(reference("27747b805e41d43b092bbdadc509",94));
        check(reference("21146c5c1a1db5a3e85613bad76b",204));
        check(reference("b39d73b5877a28f91370f3b0627a",39));
        check(reference("a730c7083f0e840d24ff21664681",128));
        check(reference("e691820c539b149f316ca5063f37",68));
        for(const auto& record:result.snapshot.records)
            check(std::any_of(snapshot.records.begin(),snapshot.records.end(),
                [&](const auto& r){return r.body==record.body;}));
        check(receiver.begin_assembly(peer,expected,wrapped,budget,ticket)==Status::Ok);
        check(receiver.stage_snapshot(ticket,peer,wrapped,snapshot,budget)==Status::Ok);
        check(receiver.publish_component_sequence(ticket,peer,full,outer.get()->mapping,component_limits,65536,65536,budget)==Status::Ok);
        check(receiver.usage(usage)==Status::Ok && usage.records==8);
        // No singleton identifier is synthesized and the old lease survives.
        TypeArenaBuilder cycle({{1,1},1000});
        cycle.reserve_node();
        cycle.define_node(0,StructSpec{"Self",AggregateExt::Mutable,{},{{1,"next",0,false,true}}});
        const auto* saved=outer.get();
        check(service.pin_component_sequence(TypeRef(cycle.freeze(),0),component_limits,endian,{},65536,65536,budget,outer)
              ==Status::Unsupported && outer.get()==saved);
        outer={};
        auto missing=result.snapshot;
        missing.records.pop_back();
        std::optional<w::ClosedSccPairEvidence> proof;
        check(w::verify_mixed_scc_snapshot(missing,adv.complete.root,adv.minimal.root,result.mapping,
              component_limits,65536,65536,budget,proof)!=Status::Ok && !proof);
        auto corrupt=result.snapshot;
        corrupt.records.back().body.back()^=1;
        check(w::verify_mixed_scc_snapshot(corrupt,adv.complete.root,adv.minimal.root,result.mapping,
              component_limits,65536,65536,budget,proof)!=Status::Ok && !proof);
        lease={};
        check(cache->erase(adv.complete.root.id,budget)==Status::Ok);
    }
}

int main() {
    component_dependencies();
    {
        using namespace dds::xtypes::detail;
        // The third node refers to the sequence but is unreachable from Node.
        // Two declarations inside Node are genuinely ambiguous.
        const auto tree=[](bool unrelated,bool shared){
            TypeArenaBuilder builder({{3,8},10000});
            builder.reserve_node();builder.reserve_node();
            StructSpec root{"Node",AggregateExt::Final,{},{{1,"children",1}}};
            if(shared)root.members.push_back({2,"other",1});
            builder.define_node(0,root);
            builder.define_node(1,SequenceSpec{0,4});
            if(unrelated){
                builder.reserve_node();
                builder.define_node(2,StructSpec{"Other",AggregateExt::Final,{},{{3,"more",1}}});
            }
            return TypeRef(builder.freeze(),0);
        };
        OperationBudget work({100000000,10000000,64,100000000});
        w::NativeClosedGroup base,actual;
        check(w::project_native_closed_group(tree(false,false),65536,65536,work,base)==Status::Ok);
        check(w::project_native_closed_group(tree(true,false),65536,65536,work,actual)==Status::Ok);
        check(actual.complete_body==base.complete_body && actual.minimal_body==base.minimal_body &&
              actual.complete.component.bytes==base.complete.component.bytes &&
              actual.minimal.component.bytes==base.minimal.component.bytes);
        check(w::project_native_closed_group(tree(false,true),65536,65536,work,actual)==Status::Unsupported);
        check(actual.complete_body==base.complete_body && actual.minimal_body==base.minimal_body);
        const auto shared=tree(false,true);
        DeclarationMetadataParts parts{};
        parts.collections=std::make_shared<CollectionDeclarationIdentity>(shared.arena(),
            CollectionDeclarationIdentity::Names{{1,"NamedChildren"}},1,128);
        const TypeRef declared(shared.arena(),0,std::make_shared<DeclarationMetadata>(shared.arena(),parts));
        check(w::project_native_closed_group(declared,65536,65536,work,actual)==Status::Ok);
    }
    // 같은 standalone 도메인 검사와 1.3 PDF/20190301 machine IDL 판본 차이를 확인한다.
    {
        using E=w::TypeIdentifierEdition;
        using K=dds::xtypes::detail::Kind;
        const w::TypeIdentifier exact{K::Int32}, pdf_only{K::Int8}, nil{K::None};
        const auto m=w::MinimalXcdr2Wire::encode_identifier(exact,E::RequireAgreement);
        check(m==std::vector<std::uint8_t>({0x04}));
        check(std::get<K>(w::MinimalXcdr2Wire::decode_identifier(range(m),E::MachineIdl20190301).value)==K::Int32);
        const auto c=w::CompleteXcdr2Wire::encode_identifier(pdf_only,E::PdfAnnexB13);
        check(c==std::vector<std::uint8_t>({0x0c}));
        rejects<std::invalid_argument>([&]{(void)w::CompleteXcdr2Wire::decode_identifier(range(c),E::RequireAgreement);});
        rejects<std::invalid_argument>([&]{(void)w::MinimalXcdr2Wire::encode_identifier(pdf_only,E::MachineIdl20190301);});
        rejects<std::invalid_argument>([&]{(void)w::MinimalXcdr2Wire::encode_identifier(nil,E::RequireAgreement);});
        rejects<std::invalid_argument>([&]{(void)w::MinimalXcdr2Wire::encode_identifier({w::CompleteHash{}},E::RequireAgreement);});
    }
    using X=w::CompleteXcdr2;
    const w::TypeIdentifier integer{Kind::Int32};
    const w::CompleteAliasType alias{{"M::A"},integer};
    const auto aid=fixture(alias,"21000000f23000000d00000000000000050000004d3a3a4100000000050000000000040000","da50296609906a172b59297a27bf");
    // 이 짧은 alias는 읽기 2, 재인코딩 2, MD5 1, 바이트 대조 1 단계를 쓴다.
    const auto wire_alias=X::encode_wire_object(alias);
    {
        namespace d=dds::xtypes::detail;
        using M=w::MinimalXcdr2Wire;
        const w::MinimalTypeObject leaf=w::MinimalAliasType{0,0,integer};
        const auto leaf_id=M::canonical_hash(leaf);
        const w::MinimalDependencies deps{{leaf_id.bytes,leaf}};
        const w::MinimalTypeObject root=w::MinimalSequenceType{0,8,1,{leaf_id}};
        const auto id=M::canonical_hash(root,deps);
        d::ParsedTypeObjectSet input;
        input.graph.roots.push_back({id});
        input.graph.records.push_back({{id},root,M::encode_object(root,deps)});
        input.graph.records.push_back({{leaf_id},leaf,M::encode_object(leaf)});
        input.ordinary_edges.push_back({0,1});
        d::IdentityPolicy policy;policy.profile.idl_edition=d::TypeObjectIdlEdition::PdfAnnexB13;
        d::VerifiedTypeEvidence proof;
        d::OperationBudget work({100000,100000,64,1024*1024});
        check(d::verify_closure(input,policy,work,proof)==d::Status::Ok);
        check(proof.scope().selection==d::EquivalenceSelection::Minimal);
        {
            d::OperationBudget final_work({100000,1000,64,1024*1024});
            const auto expected_root=input.graph.records[0].canonical;
            const auto expected_leaf=input.graph.records[1].canonical;
            for(auto& record:input.graph.records)record.canonical.clear();
            const auto* previous=proof.graph();
            d::OperationBudget too_small({1000,100,64,4096});
            check(d::finalize_identity(input,policy,4096,4096,too_small,proof)==d::Status::BudgetExceeded &&
                  proof.graph()==previous && input.graph.records[0].canonical.empty());
            check(d::finalize_identity(input,policy,4096,4096,final_work,proof)==d::Status::Ok &&
                  input.graph.records[0].canonical==expected_root && input.graph.records[1].canonical==expected_leaf);
        }
        const auto* saved=proof.graph();
        std::vector<d::OrdinaryRecordExtent> extents;std::vector<d::OrdinaryReferenceEdge> edges;
        check(proof.ordinary_closure({id},work,extents,edges)==d::Status::Ok && extents.size()==2 && edges.size()==1);
        input.ordinary_edges.clear();
        check(d::verify_closure(input,policy,work,proof)==d::Status::Malformed && proof.graph()==saved);
        input.ordinary_edges.push_back({0,1});input.graph.records[0].object=leaf;
        check(d::verify_closure(input,policy,work,proof)==d::Status::Malformed && proof.graph()==saved);
    }
    {
        namespace d=dds::xtypes::detail;
        d::IdentityPolicy policy;policy.profile.idl_edition=d::TypeObjectIdlEdition::PdfAnnexB13;
        d::ParsedTypeObjectSet input;
        input.graph.records.push_back({{aid},w::CompleteTypeObject{alias},wire_alias});
        input.graph.roots.push_back({aid});
        d::VerifiedTypeEvidence evidence;
        d::OperationBudget work({100000,100000,64,1024*1024});
        check(d::verify_closure(input,policy,work,evidence)==d::Status::Ok && bool(evidence));
        input.graph.records.front().canonical.clear();
        check(d::finalize_identity(input,policy,4096,4096,work,evidence)==d::Status::Ok &&
              input.graph.records.front().canonical==wire_alias);
        bool root=false;check(evidence.contains_root({aid},root)==d::Status::Ok && root);
        const auto* saved=evidence.graph();
        check(saved && saved->records.size()==1 && evidence.scope().ordering==d::OrderingEvidence::NotRequired);
        std::vector<d::OrdinaryRecordExtent> extents;std::vector<d::OrdinaryReferenceEdge> edges;
        check(evidence.ordinary_closure({aid},work,extents,edges)==d::Status::Ok);
        check(extents.size()==1 && extents[0].canonical_body_size==wire_alias.size() && edges.empty());
        d::TypeRef published;
        check(d::import_complete(evidence,{aid},work,published)==d::Status::Ok && bool(published));
        check(d::binding_name(published.spec())=="M::A");
        const auto saved_type=published;
        auto other_id=aid;other_id.bytes[0]^=1;
        check(d::import_complete(evidence,{other_id},work,published)==d::Status::NotFound && published.same_snapshot(saved_type));
        d::OperationBudget no_work({0,0,64,1024*1024});
        check(d::import_complete(evidence,{aid},no_work,published)==d::Status::BudgetExceeded && published.same_snapshot(saved_type));
        auto mismatch=input;std::get<w::CompleteAliasType>(std::get<w::CompleteTypeObject>(mismatch.graph.records[0].object)).detail.type_name="Other";
        check(d::verify_closure(mismatch,policy,work,evidence)==d::Status::Malformed && evidence.graph()==saved);
        mismatch=input;mismatch.graph.records[0].canonical.back()^=1;
        check(d::verify_closure(mismatch,policy,work,evidence)==d::Status::Malformed && evidence.graph()==saved);
        mismatch=input;mismatch.ordinary_edges={{0,0}};
        check(d::verify_closure(mismatch,policy,work,evidence)==d::Status::Malformed && evidence.graph()==saved);
        mismatch=input;mismatch.graph.records.push_back(input.graph.records[0]);
        check(d::verify_closure(mismatch,policy,work,evidence)==d::Status::Malformed && evidence.graph()==saved);
        d::OperationBudget zero_depth({100000,100000,0,1024*1024});
        check(d::verify_closure(input,policy,zero_depth,evidence)==d::Status::BudgetExceeded && evidence.graph()==saved);
        input.graph.records.clear();check(saved->records.size()==1);
    }
    check(w::CompleteXcdr2Wire::canonical_hash(alias).bytes==aid.bytes);
    rejects<std::length_error>([&]{(void)w::CompleteXcdr2Wire::canonical_hash(alias,wire_alias.size(),2);});
    rejects<std::length_error>([&] {
        (void)X::decode_wire_object(aid,range(wire_alias),wire_alias.size(),5);
    });
    const auto alias_evidence=X::decode_ordinary_evidence(aid,range(wire_alias),{},wire_alias.size(),6);
    check(alias_evidence.root_serialized_body_size()==wire_alias.size() && alias_evidence.dependencies().empty());
    check(alias_evidence.root_bytes()==wire_alias);
    {
        using namespace dds::xtypes::detail;
        OperationBudget budget({20,20,8,256});
        ReaderEndpoint reader{{"Record",AdvertisementState::Absent,{},{}},{2},{}};
        WriterEndpoint writer{{"Record",AdvertisementState::Absent,{},{}},2,representation_bit(RepresentationId::Xcdr2)};
        MatchDecision match;
        check(match_endpoints(reader,writer,budget,match)==Status::Ok &&
              match.outcome==MatchOutcome::Compatible && match.reason==MatchReason::LegacyName);
        reader.policy.force_validation=true;
        check(match_endpoints(reader,writer,budget,match)==Status::Ok && match.outcome==MatchOutcome::Incompatible);
        reader.type.state=writer.type.state=AdvertisementState::Advertised;
        check(match_endpoints(reader,writer,budget,match)==Status::Ok && match.outcome==MatchOutcome::PendingEvidence);
        writer.type.state=AdvertisementState::Invalid;
        check(match_endpoints(reader,writer,budget,match)==Status::Ok && match.reason==MatchReason::InvalidEvidence);
    }
    {
        using namespace dds::xtypes::detail;
        OperationBudget budget({16,16,8,128});
        RepresentationSelection selected;
        const auto xcdr2=representation_bit(RepresentationId::Xcdr2);
        check(select_representation(2,{0,2},{},{},xcdr2,budget,selected)==Status::Ok &&
              selected.compatibility==RepresentationCompatibility::Matched && selected.selected==RepresentationId::Xcdr2);
        check(select_representation(2,{0},{},{},xcdr2,budget,selected)==Status::Ok &&
              selected.compatibility==RepresentationCompatibility::Incompatible && !selected.selected);
        check(select_representation(0,{0},{},{},xcdr2,budget,selected)==Status::Ok &&
              selected.compatibility==RepresentationCompatibility::Unsupported && !selected.selected);
    }
    {
        using namespace dds::xtypes::detail;
        const auto narrow=TypeBuilderFactoryCore::create_string_type(Kind::String8,4,limits);
        const auto wide=TypeBuilderFactoryCore::create_string_type(Kind::String8,8,limits);
        OperationBudget budget({1000,1000,24,8192});
        TypeConsistencyPolicy policy;
        TypeConsistencyVerdict result=TypeConsistencyVerdict::Indeterminate;
        check(assess_type_consistency(narrow,wide,policy,budget,result)==Status::Ok &&
              result==TypeConsistencyVerdict::Assignable);
        policy.ignore_string_bounds=false;
        check(assess_type_consistency(narrow,wide,policy,budget,result)==Status::Ok &&
              result==TypeConsistencyVerdict::Incompatible);
        check(assess_type_consistency(wide,narrow,policy,budget,result)==Status::Ok &&
              result==TypeConsistencyVerdict::Assignable);
        policy.kind=TypeConsistencyKind::DisallowCoercion;
        check(assess_type_consistency(wide,narrow,policy,budget,result)==Status::Ok &&
              result==TypeConsistencyVerdict::Incompatible);
    }
    {
        using namespace dds::xtypes::detail;
        auto proof=X::decode_ordinary_evidence(aid,range(wire_alias)).take_lookup_object();
        struct ClockState {mutable std::uint64_t now;};
        const auto clock=std::make_shared<ClockState>(ClockState{10});
        TypeLookupStore store(1,wire_alias.size(),2,1,{clock,[](const void* context) noexcept {
            return static_cast<const ClockState*>(context)->now++;
        }});
        {
            const auto ticks=std::make_shared<ClockState>(ClockState{12});
            const TypeLookupStore observed(1,128,1,2,{ticks,[](const void* context) noexcept {
                return static_cast<const ClockState*>(context)->now;
            }});
            std::uint64_t tick=0;
            check(observed.current_tick(tick)==Status::Ok && tick==12);
            ticks->now=11;
            tick=99;
            check(observed.current_tick(tick)==Status::Precondition && tick==99);
            ticks->now=12;
            check(observed.current_tick(tick)==Status::Ok && tick==12);
        }
        OperationBudget budget({16,16,8,4096});
        check(store.insert(proof,budget)==Status::Ok && store.insert(proof,budget)==Status::Ok);
        TypeObjectReply reply;
        check(store.get_types({{w::TypeIdentifier{aid}}},budget,reply)==Status::Ok);
        check(reply.objects.size()==1 && reply.objects.front().body==wire_alias && reply.mappings.empty());
        LookupDeadline deadline;
        check(store.deadline_after(2,deadline)==Status::Ok);
        check(store.get_types_before({{w::TypeIdentifier{aid}}},deadline,budget,reply)==Status::Precondition &&
              reply.objects.size()==1 && reply.objects.front().body==wire_alias);
        clock->now=9;
        check(store.deadline_after(2,deadline)==Status::Precondition);
        clock->now=20;
        check(store.deadline_after(10,deadline)==Status::Ok);
        OperationBudget resolution({2048,64,16,4096});
        TypeRef resolved;
        const auto decodedAlias=X::decode_type_ref(aid,range(wire_alias),limits);
        check(w::resolve_ordinary_complete(store,deadline,aid,{},limits,256,256,resolution,resolved)==Status::Ok &&
              binding_name(resolved.spec())==binding_name(decodedAlias.spec()));
        const auto saved=resolved;
        OperationBudget insufficient({16,16,8,4096});
        check(w::resolve_ordinary_complete(store,deadline,aid,{},limits,256,256,insufficient,resolved)==Status::BudgetExceeded &&
              resolved.same_snapshot(saved));
        const w::MinimalHash other{aid.bytes};
        check(store.get_types({{w::TypeIdentifier{aid},w::TypeIdentifier{other}}},budget,reply)==Status::NotFound &&
              reply.objects.size()==1 && reply.objects.front().body==wire_alias);
    }
    {
        using namespace dds::xtypes::detail;
        const std::string token_bytes("\0point",6);
        DependencyQuery query{{w::TypeIdentifier{aid}},{}};
        OperationBudget budget({8,8,8,128});
        check(validate_ordinary_lookup_roots(query.roots,1,budget)==Status::Ok);
        check(validate_ordinary_lookup_roots(query.roots,0,budget)==Status::LimitExceeded);
        check(WireContinuation::from_wire(token_bytes,query.continuation)==Status::Ok && query.continuation &&
              query.continuation->wire_bytes()==token_bytes);
        check(WireContinuation::from_wire(std::string(33,'x'),query.continuation)==Status::Malformed &&
              query.continuation->wire_bytes()==token_bytes);
        check(WireContinuation::from_wire({},query.continuation)==Status::Ok && !query.continuation);
    }
    {
        using namespace dds::xtypes::detail;
        const auto evidence=w::OrdinaryCompleteRegistration::registration_evidence(aid,range(wire_alias),limits);
        {
            TypeRegistry batch(3,5,2,32);
            OperationBudget work({10000,10000,32,65536});
            std::vector<RegistrationToken> tokens;
            check(batch.register_batch({{"a",evidence},{"b",evidence},{"c",evidence}},work,tokens)
                  ==Status::LimitExceeded && tokens.empty());
            std::vector<std::string> names;
            check(batch.find_names(aid,work,names)==Status::NotFound);
            check(batch.register_batch({{"a",evidence},{"b",evidence}},work,tokens)==Status::Ok);
            check(batch.find_names(aid,work,names)==Status::Ok && names.size()==2);
            std::optional<EndpointSupportLease> lease;
            check(batch.pin_endpoint(tokens[0],work,lease)==Status::Ok);
            check(batch.unregister_batch({tokens[0],tokens[0]},work)==Status::InvalidArgument);
            check(batch.unregister_batch(tokens,work)==Status::Ok);
            check(batch.pin_endpoint(tokens[0],work,lease)==Status::NotFound &&
                  lease->registration.evidence.native().same_snapshot(evidence.native()));
        }
        TypeRegistry registry(1,2,1,16);
        OperationBudget budget({100,100,8,1024});
        RegistrationToken token{},again{};
        check(registry.register_ordinary("alias",evidence,budget,token)==Status::Ok);
        check(registry.register_ordinary("alias",evidence,budget,again)==Status::Ok && token.serial==again.serial);
        check(registry.register_ordinary("other",evidence,budget,again)==Status::LimitExceeded && again.serial==token.serial);
        TypeRef pinned;
        check(registry.find("alias",budget,pinned)==Status::Ok && pinned.same_snapshot(evidence.native()));
        check(registry.unregister_type({1,3,token.serial},budget)==Status::Precondition);
        check(registry.unregister_type(token,budget)==Status::Ok);
        check(registry.find("alias",budget,pinned)==Status::NotFound && pinned.same_snapshot(evidence.native()));
        check(registry.register_ordinary("alias",evidence,budget,again)==Status::Ok && again.serial>token.serial);
        check(registry.unregister_type(token,budget)==Status::NotFound);
        std::shared_ptr<const TypeSupport> pin;
        check(registry.pin_execution(again,budget,pin)==Status::Precondition && !pin);
        TypeRegistry executable(1,2,1,64);
        const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,128,16};
        const DynamicSupportOptions options{profile,profile,{32,32,8,65536}};
        OperationBudget execution_budget({100000,100000,64,16*1024*1024});
        std::shared_ptr<const DynamicExecutionTypeSupport> support;
        check(DynamicExecutionTypeSupport::create("Registered",evidence.native(),options,execution_budget,support)==Status::Ok);
        // Annex B does not supply alias defaults. Bind an explicitly initialized
        // root so the registry lifetime test retains the original metadata.
        OwnedSample owned;
        check(support->create_data(execution_budget,owned)==Status::InsufficientInformation && !owned);
        NativeData alias_sample;
        InitialValues alias_initial;
        alias_initial.emplace_back();
        alias_initial.back().value={Kind::Int32,std::int64_t{42}};
        check(NativeData::create(support->layout(),alias_initial,options.limits,execution_budget,alias_sample)==Status::Ok);
        BindingDataReference alias_owner;
        check(BindingDataReference::make_root(std::move(alias_sample),execution_budget,alias_owner)==Status::Ok);
        check(DynamicTypeSupport::bind("Registered",alias_owner,options,execution_budget,support,owned)==Status::Ok);
        alias_owner=BindingDataReference{};
        check(DynamicExecutionTypeSupport::register_execution(executable,"alias",evidence,support,execution_budget,token)==Status::Ok);
        check(executable.pin_execution(token,execution_budget,pin)==Status::Ok && pin && pin!=support);
        const auto first_pin=pin;
        {
            TypeRegistry group(8,9,2,64);
            OperationBudget quota({10000,10000,64,1048576});
            std::vector<RegistrationToken> ids{{8,9,99}};
            const std::vector<RegistrationRequest> requests{{"left",evidence},{"right",evidence}};
            check(DynamicTypeSupport::register_support_batch(group,requests,{support,nullptr},quota,ids)
                  ==Status::Precondition && ids.size()==1 && ids.front().serial==99);
            TypeRef absent;
            check(group.find("left",quota,absent)==Status::NotFound);
            check(DynamicTypeSupport::register_support_batch(group,requests,{support,support},quota,ids)
                  ==Status::Ok && ids.size()==2);
            std::optional<EndpointSupportLease> held;
            check(group.pin_support_endpoint(ids.front(),quota,held)==Status::Ok && held->execution);
            check(held->execution.get()!=support.get());
            check(group.unregister_batch(ids,quota)==Status::Ok);
            check(group.pin_support_endpoint(ids.front(),quota,held)==Status::NotFound &&
                  held->execution->get_type_name()=="Registered");
        }
        // 이전 출력 owner의 custom deleter가 registry를 재조회해도 lock 밖에서 실행된다.
        bool released=false;
        std::shared_ptr<const TypeSupport> previous(support.get(),
            [support,&executable,&released](const TypeSupport*) noexcept {
                (void)support; // keep the old pointee alive until this deleter runs
                OperationBudget lookup_work({100,100,8,1024});
                TypeRef observed;
                released=executable.find("alias",lookup_work,observed)==Status::Ok && bool(observed);
            });
        check(executable.pin_execution({1,2,0},execution_budget,previous)==Status::NotFound && !released);
        check(executable.pin_execution(token,execution_budget,previous)==Status::Ok && released && previous==first_pin);
        const auto mutable_copy=std::make_shared<DynamicTypeSupport>(*support);
        check(DynamicTypeSupport::register_execution(executable,"alias",evidence,mutable_copy,execution_budget,again)==Status::Ok &&
            again.serial==token.serial);
        check(executable.pin_execution(again,execution_budget,pin)==Status::Ok && pin==first_pin);
        std::optional<RegistrationRecord> record;
        check(executable.find_record("alias",execution_budget,record)==Status::Ok && record &&
            record->token.serial==token.serial && record->name=="alias" &&
            record->evidence.native().same_snapshot(evidence.native()) &&
            record->evidence.root().bytes==evidence.root().bytes && !record->evidence.paired_minimal());
        // 같은 이름/타입이어도 다른 binding identity와 metadata-only 등록은 충돌한다.
        std::shared_ptr<const DynamicTypeSupport> other_support;
        check(DynamicTypeSupport::create("Registered",evidence.native(),options,execution_budget,other_support)==Status::Ok);
        check(DynamicTypeSupport::register_execution(executable,"alias",evidence,other_support,execution_budget,again)==Status::InvalidArgument &&
            again.serial==token.serial);
        check(executable.register_ordinary("alias",evidence,execution_budget,again)==Status::InvalidArgument && again.serial==token.serial);
        check(DynamicTypeSupport::register_execution(registry,"alias",evidence,support,execution_budget,again)==Status::InvalidArgument &&
            again.serial==token.serial);
        // 실제 mutable caller로 처음 등록한 경우에도 registry는 동일 State의 불변 실행 복사본만 보관한다.
        TypeRegistry mutable_registry(3,4,1,64);
        RegistrationToken mutable_token{};
        check(DynamicTypeSupport::register_execution(mutable_registry,"mutable",evidence,mutable_copy,execution_budget,mutable_token)==Status::Ok);
        check(support->create_data(execution_budget,owned)==Status::InsufficientInformation && owned);
        *mutable_copy=DynamicTypeSupport{};
        check(!*mutable_copy);
        std::shared_ptr<const TypeSupport> frozen_pin;
        check(mutable_registry.pin_execution(mutable_token,execution_budget,frozen_pin)==Status::Ok &&
            frozen_pin->get_type_name()=="Registered");
        ConstSampleRef owned_read;
        check(frozen_pin->borrow_data(static_cast<const OwnedSample&>(owned),owned_read)==Status::Ok);
        check(mutable_registry.unregister_type(mutable_token,execution_budget)==Status::Ok);
        check(frozen_pin->borrow_data(static_cast<const OwnedSample&>(owned),owned_read)==Status::Ok);
        ValueInput registered_value{};
        check(support->get(owned_read,{},execution_budget,registered_value)==Status::Ok &&
              registered_value.kind==Kind::Int32 && std::get<std::int64_t>(registered_value.scalar)==42);
        check(executable.unregister_type(token,execution_budget)==Status::Ok);
        check(executable.find_record("alias",execution_budget,record)==Status::NotFound && record &&
            record->evidence.native().same_snapshot(evidence.native()));
        check(executable.pin_execution(token,execution_budget,pin)==Status::NotFound && pin==first_pin);
        support.reset();
        check(pin && pin->get_type_name()=="Registered");
        const w::CompleteAliasType text_alias{{"BuiltinText"},w::TypeIdentifier{w::StringIdentifier{0x70,16}}};
        const auto text_bytes=X::encode_wire_object(text_alias);
        const auto text_id=X::canonical_hash(text_alias);
        const auto text_evidence=w::OrdinaryCompleteRegistration::registration_evidence(text_id,range(text_bytes),limits);
        auto text_options=options;text_options.graph=true;
        check(register_builtin_string(executable,"BuiltinText",evidence,text_options,execution_budget,token)==Status::Unsupported);
        check(register_builtin_string(executable,"BuiltinText",text_evidence,text_options,execution_budget,token)==Status::Ok);
        check(executable.pin_execution(token,execution_budget,pin)==Status::Ok && pin->get_type_name()=="BuiltinText");
        check(executable.unregister_type(token,execution_budget)==Status::Ok);
    }
    {
        // verified root mapping 없이는 두 서로 다른 hash domain을 짝짓지 않는다.
        const auto minimal=w::MinimalProjection::project(w::CompleteTypeObject{alias},w::CompleteToMinimalIds{});
        const auto bytes=w::MinimalXcdr2Wire::encode_object(minimal);
        const auto id=w::MinimalXcdr2Wire::canonical_hash(minimal);
        const auto min_e=w::MinimalXcdr2Wire::decode_ordinary_evidence(id,range(bytes));
        const auto mapping=w::OrdinaryLeafIdentifierMapping::verify(alias_evidence,min_e);
        check(mapping.has_value());
        const auto info=w::OrdinaryTypeInformation::describe(alias_evidence,min_e,*mapping);
        check(info && info->complete().id.bytes==aid.bytes && info->minimal().id.bytes==id.bytes &&
            info->complete().serialized_body_size==wire_alias.size() && info->minimal().serialized_body_size==bytes.size() &&
            info->complete().dependent_typeid_count==0 && info->minimal().dependent_typeid_count==0);
        const w::MinimalTypeObject other=w::MinimalAliasType{0,0,{Kind::Boolean}};
        const auto other_bytes=w::MinimalXcdr2Wire::encode_object(other);
        const auto other_id=w::MinimalXcdr2Wire::canonical_hash(other);
        const auto other_e=w::MinimalXcdr2Wire::decode_ordinary_evidence(other_id,range(other_bytes));
        check(!w::OrdinaryTypeInformation::describe(alias_evidence,other_e,*mapping));
        // Annex B MUTABLE + APPENDABLE framing: leaf pair body 92 bytes.
        const auto advertised=w::TypeInformationWire::encode(*info);
        check(advertised.size()==92 && advertised.front()==88 &&
              advertised[4]==1 && advertised[5]==0x10 && advertised[7]==0x50);
        const auto decoded=w::TypeInformationWire::decode(range(advertised));
        check(std::get<w::MinimalHash>(decoded.minimal.root.id.value).bytes==id.bytes &&
              std::get<w::CompleteHash>(decoded.complete.root.id.value).bytes==aid.bytes &&
              decoded.minimal.dependent_typeids.empty() && decoded.complete.dependent_typeid_count==0);
        // TypeInformation은 전송 endian을 사용하지만 TypeObject hash의
        // canonical LE body는 변하지 않는다.
        const auto big=w::TypeInformationWire::encode(*info,4096,4096,dds::cdr::Endianness::BIG);
        check(big.size()==advertised.size() && big[3]==88 && big[4]==0x50 && big[7]==1);
        const auto big_info=w::TypeInformationWire::decode(range(big),4096,4096,dds::cdr::Endianness::BIG);
        check(std::get<w::CompleteHash>(big_info.complete.root.id.value).bytes==aid.bytes &&
            big_info.complete.root.serialized_body_size==wire_alias.size());
        rejects<std::invalid_argument>([&]{(void)w::TypeInformationWire::decode(range(big));});
        // DHEADER 뒤에 unknown non-MU member LC0(1 byte)를 추가한다.
        auto extension=advertised;extension[0]=93;
        extension.insert(extension.end(),{3,0x10,0,0,0x7f});
        const auto extended=w::TypeInformationWire::decode(range(extension));
        check(std::get<w::CompleteHash>(extended.complete.root.id.value).bytes==aid.bytes);
        extension[advertised.size()+3]=0x80;
        rejects<std::invalid_argument>([&]{(void)w::TypeInformationWire::decode(range(extension));});
        auto invalid_count=advertised;
        invalid_count[36]=0xfe;invalid_count[37]=invalid_count[38]=invalid_count[39]=0xff;
        rejects<std::invalid_argument>([&]{(void)w::TypeInformationWire::decode(range(invalid_count));});
        auto trailing=std::string(range(advertised));trailing.push_back('\0');
        rejects<std::invalid_argument>([&]{(void)w::TypeInformationWire::decode(trailing);});
        rejects<std::length_error>([&]{(void)w::TypeInformationWire::decode(range(advertised),advertised.size()-1);});
    }
    const w::CompleteDependencies deps{{aid.bytes,alias}};
    const w::CompleteStructType structure{1,{"M::S"},{Kind::None},{{9,1,{aid},"value"},{2,1,{Kind::Boolean},"ok"}}};
    const auto sid=fixture(structure,"5d000000f25101000d00000000000000050000004d3a3a5300000000410000000200000024000000090000000100f2da50296609906a172b59297a27bf0000000600000076616c7565000000110000000200000001000100030000006f6b000000","69416584cfc462075a6408f91b49",deps);
    const w::CompleteUnionType u{1,{"M::U"},1,integer,{{7,1,integer,{-2,3},"x"}}};
    fixture(u,"4c000000f25201000d00000000000000050000004d3a3a550000000005000000010004000000000024000000010000001c000000070000000100040002000000feffffff030000000200000078000000","7bb95ee07b460bd7f39dcd36d4d1");
    // arena의 실제 semantic 작업을 호출자가 넘긴 allowance에서 차감한다.
    {
        dds::xtypes::detail::TypeArenaBuilder builder({{1,0},1000});
        builder.reserve_node();
        builder.define_node(0,dds::xtypes::detail::PrimitiveSpec{Kind::Int32});
        std::size_t budget=100;
        check(builder.freeze_with_budget(budget)->size()==1 && budget<100);
        const auto needed=100-budget;
        auto too_small=needed-1;
        rejects<std::length_error>([&]{(void)builder.freeze_with_budget(too_small);});
        check(too_small<needed);
    }
    // canonical DTO 왕복, wire evidence 발행, native 발행의 범위를 분리한다.
    const auto rejects_local_aggregate=[&](const w::CompleteTypeObject& malformed) {
        const auto bytes=X::encode_wire_object(malformed);
        const w::CompleteHash id{w::equivalence_hash_bytes(range(bytes))};
        check(X::encode_wire_object(X::decode_wire_object(id,range(bytes)))==bytes);
        rejects<std::invalid_argument>([&] { (void)X::decode_ordinary_evidence(id,range(bytes),deps); });
        rejects<std::invalid_argument>([&] { (void)X::decode_type_ref(id,range(bytes),limits,deps); });
    };
    auto duplicate_member=structure;
    duplicate_member.members[1].id=duplicate_member.members[0].id;
    rejects_local_aggregate(duplicate_member);
    duplicate_member=structure;
    duplicate_member.members[1].name=duplicate_member.members[0].name;
    rejects_local_aggregate(duplicate_member);
    auto invalid_cases=u;
    invalid_cases.members.push_back({8,1,integer,{3},"y"});
    rejects_local_aggregate(invalid_cases);
    invalid_cases.members[0].flags|=0x40u;
    invalid_cases.members[1].flags|=0x40u;
    invalid_cases.members[1].labels.clear();
    rejects_local_aggregate(invalid_cases);
    invalid_cases=u;
    invalid_cases.members[0].labels.clear();
    rejects_local_aggregate(invalid_cases);

    // root가 가리키는 객체에도 동일한 DTO 로컬 검사를 적용한다.
    const auto bad_dependency_bytes=X::encode_wire_object(duplicate_member);
    const w::CompleteHash bad_dependency{w::equivalence_hash_bytes(range(bad_dependency_bytes))};
    const w::CompleteSequenceType dependent{0,0,{},5,{bad_dependency}};
    const auto dependent_bytes=X::encode_wire_object(dependent);
    const w::CompleteHash dependent_id{w::equivalence_hash_bytes(range(dependent_bytes))};
    const w::CompleteDependencies bad_dependencies{{bad_dependency.bytes,duplicate_member},{aid.bytes,alias}};
    rejects<std::invalid_argument>([&] {
        (void)X::decode_ordinary_evidence(dependent_id,range(dependent_bytes),bad_dependencies);
    });

    const w::CompleteSequenceType sequence{0,0,{},5,{aid}};
    const auto seqid=fixture(sequence,"27000000f2600000050000000000000000000000130000000500f2da50296609906a172b59297a27bf0000","26473247cc66cbcf31b713c5abc7",deps);
    // sequence root 6 단계와 alias 의존성 방문/쓰기/MD5 4 단계를 함께 차감한다.
    const auto wire_sequence=X::encode_wire_object(sequence);
    {
        namespace d=dds::xtypes::detail;
        d::IdentityPolicy policy;policy.profile.idl_edition=d::TypeObjectIdlEdition::PdfAnnexB13;
        d::ParsedTypeObjectSet input;
        // Deliberately put the dependency first: index order is not DFS order.
        input.graph.records.push_back({{aid},w::CompleteTypeObject{alias},wire_alias});
        input.graph.records.push_back({{seqid},w::CompleteTypeObject{sequence},wire_sequence});
        input.graph.roots.push_back({seqid});
        input.ordinary_edges.push_back({1,0});
        d::VerifiedTypeEvidence evidence;
        d::OperationBudget work({100000,100000,64,1024*1024});
        check(d::verify_closure(input,policy,work,evidence)==d::Status::Ok);
        const auto* saved=evidence.graph();
        std::vector<d::OrdinaryRecordExtent> extents;std::vector<d::OrdinaryReferenceEdge> edges;
        check(evidence.ordinary_closure({seqid},work,extents,edges)==d::Status::Ok);
        check(extents.size()==2 && edges.size()==1 && edges[0].from_record==1 && edges[0].to_record==0);
        d::TypeRef published;
        check(d::import_complete(evidence,{seqid},work,published)==d::Status::Ok && bool(published));
        check(d::binding_kind(published.spec())==Kind::Sequence);
        const auto saved_type=published;
        check(d::import_complete(evidence,{aid},work,published)==d::Status::NotFound && published.same_snapshot(saved_type));
        bool is_root=true;
        check(evidence.contains_root({aid},is_root)==d::Status::Ok && !is_root);
        check(evidence.ordinary_closure({aid},work,extents,edges)==d::Status::NotFound && extents.size()==2);
        auto bad=input;bad.ordinary_edges.clear();
        check(d::verify_closure(bad,policy,work,evidence)==d::Status::Malformed && evidence.graph()==saved);
        bad=input;bad.graph.records[0].canonical.back()^=1;
        check(d::verify_closure(bad,policy,work,evidence)==d::Status::Malformed && evidence.graph()==saved);
        bad=input;bad.graph.roots[0]={aid};bad.ordinary_edges.clear();
        check(d::verify_closure(bad,policy,work,evidence)==d::Status::Malformed && evidence.graph()==saved);
        auto unsupported=policy;unsupported.profile.idl_edition=d::TypeObjectIdlEdition::RequireAgreement;
        check(d::verify_closure(input,unsupported,work,evidence)==d::Status::Unsupported && evidence.graph()==saved);
        d::SccExtentEvidence group;
        check(evidence.scc_extents({seqid},work,group)==d::Status::Unsupported);
        // Multi-root proof shares the same immutable records. A root that is
        // also a dependency has its own smaller closure; the order is stable.
        auto multi=input;multi.graph.roots.push_back({aid});
        d::VerifiedTypeEvidence multi_evidence;
        d::OperationBudget multi_work({100000,100000,64,4*1024*1024});
        check(d::verify_closure(multi,policy,multi_work,multi_evidence)==d::Status::Ok);
        const auto* multi_graph=multi_evidence.graph();
        check(multi_graph->roots.size()==2);
        check(multi_evidence.contains_root({aid},is_root)==d::Status::Ok && is_root);
        check(multi_evidence.ordinary_closure({aid},multi_work,extents,edges)==d::Status::Ok);
        check(extents.size()==1 && extents[0].record==0 && edges.empty());
        check(d::import_complete(multi_evidence,{aid},multi_work,published)==d::Status::Ok);
        check(d::binding_kind(published.spec())==Kind::Alias);
        check(multi_evidence.ordinary_closure({seqid},multi_work,extents,edges)==d::Status::Ok);
        check(extents.size()==2 && edges.size()==1 && edges[0].from_record==1);
        check(d::import_complete(multi_evidence,{seqid},multi_work,published)==d::Status::Ok);
        check(d::binding_kind(published.spec())==Kind::Sequence);
        auto duplicate=multi;duplicate.graph.roots[1]={seqid};
        check(d::verify_closure(duplicate,policy,multi_work,multi_evidence)==d::Status::Malformed);
        check(multi_evidence.graph()==multi_graph);
        std::swap(multi.graph.roots[0],multi.graph.roots[1]);
        check(d::verify_closure(multi,policy,multi_work,multi_evidence)==d::Status::Ok);
        d::OperationBudget exhausted({0,0,0,0});
        check(multi_evidence.ordinary_closure({aid},exhausted,extents,edges)==d::Status::BudgetExceeded);
        check(extents.size()==2 && edges.size()==1);
    }
    const auto sequence_budget=wire_sequence.size()+wire_alias.size();
    rejects<std::length_error>([&] {
        (void)X::decode_ordinary_evidence(seqid,range(wire_sequence),deps,sequence_budget,9);
    });
    const auto sequence_evidence=X::decode_ordinary_evidence(seqid,range(wire_sequence),deps,sequence_budget,10);
    check(sequence_evidence.dependencies().size()==1);
    check(sequence_evidence.dependencies().front().id.bytes==aid.bytes);
    check(sequence_evidence.dependencies().front().serialized_body_size==wire_alias.size());
    {
        using namespace dds::xtypes::detail;
        w::CompleteOrdinaryWireEvidence::DependencyPage page;
        OperationBudget budget({16,16,8,4096});
        check(sequence_evidence.dependency_page(0,1,budget,page)==Status::Ok);
        check(page.ids.size()==1 && !page.next && page.ids.front().id.bytes==aid.bytes &&
              page.ids.front().serialized_body_size==wire_alias.size());
        check(sequence_evidence.dependency_page(2,1,budget,page)==Status::InvalidArgument && page.ids.size()==1);
        OperationBudget exhausted({0,0,0,0});
        check(sequence_evidence.dependency_page(0,1,exhausted,page)==Status::BudgetExceeded && page.ids.size()==1);
        check(sequence_evidence.dependency_page(1,1,budget,page)==Status::Ok && page.ids.empty() && !page.next);
    }
    {
        // ordinary non-leaf root의 Complete/Minimal 폐쇄를 실제 정규 본문으로
        // 대조한다. 잘못된 mapping이나 부족한 budget은 기존 결과를 보존한다.
        using namespace dds::xtypes::detail;
        const auto min_alias=w::MinimalProjection::project(w::CompleteTypeObject{alias},{});
        const auto min_aid=w::MinimalXcdr2Wire::canonical_hash(min_alias);
        const w::MinimalDependencies min_deps{{min_aid.bytes,min_alias}};
        w::CompleteToMinimalIds mapping;mapping.objects.emplace(aid.bytes,min_aid);
        const w::CompleteSequenceType paired{0,5,{},1,{aid}};
        const auto paired_bytes=X::encode_wire_object(paired);
        const auto paired_id=X::canonical_hash(paired);
        const auto c=X::decode_ordinary_evidence(paired_id,range(paired_bytes),deps);
        const auto projected=w::MinimalProjection::project(w::CompleteTypeObject{paired},mapping);
        const auto min_bytes=w::MinimalXcdr2Wire::encode_object(projected,min_deps);
        const auto min_id=w::MinimalXcdr2Wire::canonical_hash(projected,min_deps);
        const auto m=w::MinimalXcdr2Wire::decode_ordinary_evidence(min_id,range(min_bytes),min_deps);
        std::optional<w::OrdinaryTypeInformation> info;
        OperationBudget budget({100000,100,64,1000000});
        check(w::OrdinaryTypeInformation::describe_closure(c,m,deps,min_deps,mapping,4096,4096,budget,info)==Status::Ok);
        check(info && info->complete().dependent_typeid_count==1 && info->minimal().dependent_typeid_count==1);
        check(info && info->complete().serialized_body_size==paired_bytes.size() &&
              info->minimal().serialized_body_size==min_bytes.size());
        check(info && info->complete_dependencies().size()==1 &&
              info->complete_dependencies().front().id.bytes==aid.bytes &&
              info->complete_dependencies().front().serialized_body_size==wire_alias.size());
        check(info && info->minimal_dependencies().size()==1 &&
              info->minimal_dependencies().front().id.bytes==min_aid.bytes &&
              info->minimal_dependencies().front().serialized_body_size==w::MinimalXcdr2Wire::encode_object(min_alias).size());
        // unknown total과 known partial을 구분하고 실제 proof와 비교한다.
        const auto partial=w::TypeInformationWire::encode_partial(*info,0,0,true,false);
        const auto announcement=w::TypeInformationWire::decode(range(partial));
        check(!announcement.minimal.known_total() && !announcement.minimal.advertises_all() &&
              announcement.minimal.dependent_typeids.empty());
        check(announcement.complete.known_total()==1 && !announcement.complete.advertises_all() &&
              announcement.complete.dependent_typeids.empty());
        check(w::TypeInformationWire::check_ordinary_advertisement(announcement,*info,budget)==Status::Ok);
        const auto full=w::TypeInformationWire::decode(range(w::TypeInformationWire::encode(*info)));
        check(full.minimal.advertises_all() && full.complete.advertises_all() &&
              w::TypeInformationWire::check_ordinary_advertisement(full,*info,budget)==Status::Ok);
        auto bad_extent=full;
        ++bad_extent.complete.dependent_typeids.front().serialized_body_size;
        check(w::TypeInformationWire::check_ordinary_advertisement(bad_extent,*info,budget)==Status::InsufficientInformation);
        auto bad_count=announcement;
        bad_count.minimal.dependent_typeid_count=-2;
        check(w::TypeInformationWire::check_ordinary_advertisement(bad_count,*info,budget)==Status::Malformed);
        // 같은 paired evidence의 Complete 본문을 저장소에서 읽어
        // 별도 native import 없이 WireSchema로 발행한다.
        struct Clock {std::uint64_t now=10;mutable unsigned reads=0;};
        const auto clock=std::make_shared<Clock>();
        const auto min_alias_bytes=w::MinimalXcdr2Wire::encode_object(min_alias);
        TypeLookupStore store(4,paired_bytes.size()+wire_alias.size()+min_bytes.size()+min_alias_bytes.size(),4,7,
            {clock,[](const void* p) noexcept {const auto* source=static_cast<const Clock*>(p);++source->reads;return source->now;}});
        OperationBudget remote_budget({100000,1000,64,1000000});
        LookupDeadline deadline;
        check(store.deadline_after(10,deadline)==Status::Ok);
        check(store.insert(X::decode_ordinary_evidence(paired_id,range(paired_bytes),deps).take_lookup_object(),
              remote_budget)==Status::Ok);
        std::optional<w::OrdinaryRemoteSchema> remote;
        check(w::OrdinaryRemoteSchema::resolve(store,deadline,*info,4096,4096,remote_budget,remote)==Status::NotFound && !remote);
        check(store.insert(X::decode_ordinary_evidence(aid,range(wire_alias)).take_lookup_object(),
              remote_budget)==Status::Ok);
        check(w::OrdinaryRemoteSchema::resolve(store,deadline,*info,4096,4096,remote_budget,remote)==Status::Ok);
        check(remote && remote->root_id().bytes==paired_id.bytes);
        const auto schema=remote->schema();
        const auto& nodes=*schema.nodes();
        const auto& root_node=nodes[schema.root()];
        check(root_node.kind==Kind::Sequence && root_node.bound==5u &&
              root_node.element_flags.try_construct==TryConstruct::Discard &&
              root_node.element_flags.external==false);
        const auto& alias_node=nodes[*root_node.element];
        check(alias_node.kind==Kind::Alias && nodes[*alias_node.related].kind==Kind::Int32);
        WireAssignment compared;
        check(WireAssignability::compare(schema,schema,remote_budget,compared)==Status::Ok &&
              compared.verdict==WireAssignmentVerdict::Assignable);
        TypeConsistencyPolicy wire_policy;
        TypeConsistencyVerdict wire_verdict=TypeConsistencyVerdict::Indeterminate;
        OperationBudget policy_budget({100000,1000,64,1000000});
        check(assess_wire_consistency(schema,schema,wire_policy,policy_budget,wire_verdict,
              RepresentationId::Xcdr2)==Status::Ok && wire_verdict==TypeConsistencyVerdict::Assignable);
        wire_policy.ignore_sequence_bounds=false;
        check(assess_wire_consistency(schema,schema,wire_policy,policy_budget,wire_verdict,
              RepresentationId::Xcdr2)==Status::Ok && wire_verdict==TypeConsistencyVerdict::Assignable);
        wire_policy.kind=TypeConsistencyKind::DisallowCoercion;
        check(assess_wire_consistency(schema,schema,wire_policy,policy_budget,wire_verdict,
              RepresentationId::Xcdr2)==Status::Ok && wire_verdict==TypeConsistencyVerdict::Indeterminate);
        OperationBudget remote_exhausted({0,0,0,0});
        check(w::OrdinaryRemoteSchema::resolve(store,deadline,*info,4096,4096,remote_exhausted,remote)==Status::BudgetExceeded &&
              remote->schema().same_snapshot(schema));
        // 부분 광고는 신뢰된 매핑 없이 직접 schema를 만들지 않는다.
        OperationBudget lookup_budget({300000,3000,64,3000000});
        std::optional<w::OrdinaryTypeInformation> lookup_info;
        check(w::resolve_ordinary_information(store,deadline,announcement,mapping,4096,4096,
              lookup_budget,lookup_info)==Status::NotFound && !lookup_info);
        check(store.insert(w::MinimalXcdr2Wire::decode_ordinary_evidence(min_id,range(min_bytes),min_deps)
              .take_lookup_object(),lookup_budget)==Status::Ok);
        check(store.insert(w::MinimalXcdr2Wire::decode_ordinary_evidence(min_aid,range(min_alias_bytes))
              .take_lookup_object(),lookup_budget)==Status::Ok);
        check(w::resolve_ordinary_information(store,deadline,announcement,mapping,4096,4096,
              lookup_budget,lookup_info)==Status::Ok);
        check(lookup_info && lookup_info->complete().id.bytes==paired_id.bytes);
        std::optional<w::OrdinaryRemoteSchema> advertised_remote;
        const auto reads=clock->reads;
        check(w::OrdinaryRemoteSchema::resolve_advertised(store,deadline,announcement,mapping,
              4096,4096,lookup_budget,advertised_remote)==Status::Ok);
        check(advertised_remote && advertised_remote->root_id().bytes==paired_id.bytes);
        // 한 조회의 전후 tick, pair 검증 후 tick, 최종 schema 발행 전 tick.
        check(clock->reads-reads==4);
        {
            OperationBudget pair_work({1000000,10000,64,4000000});
            w::VerifiedOrdinaryMapping proof;
            w::TypeIdentifier mid{min_id};
            check(proof.find_minimal({aid},pair_work,mid)==Status::Precondition);
            check(w::VerifiedOrdinaryMapping::verify_complete_minimal_mapping(store,deadline,announcement,
                  mapping,4096,4096,pair_work,proof)==Status::Ok && proof);
            check(proof.find_minimal({aid},pair_work,mid)==Status::Ok &&
                  std::get<w::MinimalHash>(mid.value).bytes==min_aid.bytes);
            std::vector<std::uint8_t> prefix;
            check(proof.prepare_static_advertisement(0,4096,4096,pair_work,prefix)==Status::Ok);
            std::size_t consumed_bytes=0;
            const auto extent_bytes=prefix.size();
            prefix.push_back(0xff);
            const auto advertised_info=w::TypeInformationWire::decode_information_prefix(
                range(prefix),extent_bytes,consumed_bytes,4096,4096);
            check(consumed_bytes==extent_bytes && advertised_info.complete.dependent_typeids.empty());
            auto sequence_bytes=w::CompleteXcdr2Wire::encode_object_seq({alias},4096,4096);
            const auto sequence_extent=sequence_bytes.size();
            sequence_bytes.push_back(0xff);
            const auto objects_read=w::CompleteXcdr2Wire::decode_object_seq_prefix(
                range(sequence_bytes),sequence_extent,consumed_bytes,4096,4096);
            check(objects_read.size()==1 && consumed_bytes==sequence_extent);
            const auto empty_seq=w::MinimalXcdr2Wire::encode_object_seq({},4096,4096);
            check(w::MinimalXcdr2Wire::decode_object_seq_exact(range(empty_seq),4096,4096).empty());
        }
        std::optional<OrdinaryRegistrationEvidence> paired_native;
        check(w::OrdinaryCompleteRegistration::resolve_with_minimal_identity(store,deadline,announcement,mapping,
            limits,4096,4096,lookup_budget,paired_native)==Status::Ok);
        check(paired_native && paired_native->paired_minimal() &&
              paired_native->paired_minimal()->bytes==min_id.bytes);
        // The paired identity is validated here. Python tests cover header emission.
        check(paired_native->root().bytes.size()==14 && paired_native->paired_minimal()->bytes.size()==14);
        {
            std::shared_ptr<TypeLookupStore> target;
            OperationBudget init_work({1000,100,64,65536});
            check(TypeLookupStore::create(77,{4,65536,4},
                LookupClock{clock,[](const void* p) noexcept {return static_cast<const Clock*>(p)->now;}},
                init_work,target)==Status::Ok);
            w::TypeLookupService service(target,{2,2,1,2,4,65536,5,1});
            OperationBudget work({1000000,10000,64,4000000});
            const LookupPeer peer{{},3},other{{},4};
            w::AssemblyTicket ticket{};
            const w::AssemblyRequest first{1,{{{paired_id},{min_id}}}},last{2,{{{aid},{min_aid}}}};
            const std::vector<w::TypeIdentifier> all{{paired_id},{min_id},{aid},{min_aid}};
            check(service.begin_assembly(peer,all,first,work,ticket)==Status::Ok);
            w::LookupUsage usage{};
            check(service.usage(usage)==Status::Ok && usage.records==0 &&
                  usage.assemblies==1 && usage.retained_bytes>0);
            const auto reserved=usage.retained_bytes;
            w::TypeIdentifier paired_result{min_aid};
            check(target->find_minimal_for_complete(all.front(),work,paired_result)==Status::NotFound &&
                  std::get<w::MinimalHash>(paired_result.value).bytes==min_aid.bytes);
            TypeObjectReply part;
            check(store.get_types(first.query,work,part)==Status::Ok);
            check(service.stage_reply(ticket,other,first,part,work)==Status::Precondition);
            check(service.stage_reply(ticket,peer,first,part,work)==Status::Ok);
            check(service.stage_reply(ticket,peer,first,part,work)==Status::Precondition);
            check(service.usage(usage)==Status::Ok && usage.retained_bytes>reserved);
            w::AssemblyProgress progress;
            check(service.progress(ticket,peer,work,progress)==Status::Ok && progress.missing.size()==2);
            std::optional<w::VerifiedOrdinaryLookupSnapshot> verified;
            check(service.verify_and_publish(ticket,peer,announcement,mapping,4096,4096,work,verified)
                  ==Status::InsufficientInformation && !verified);
            check(target->get_types(first.query,work,part)==Status::NotFound);
            check(service.expect_reply(ticket,peer,last,work)==Status::Ok);
            check(store.get_types(last.query,work,part)==Status::Ok);
            check(service.stage_reply(ticket,peer,last,part,work)==Status::Ok);
            check(service.verify_and_publish(ticket,peer,announcement,mapping,4096,4096,work,verified)
                  ==Status::Ok && verified);
            check(target->get_types({all},work,part)==Status::Ok && part.objects.size()==4);
            check(target->find_minimal_for_complete(all.front(),work,paired_result)==Status::Ok &&
                  std::get<w::MinimalHash>(paired_result.value).bytes==min_id.bytes);
            check(target->find_minimal_for_complete(all[2],work,paired_result)==Status::Ok &&
                  std::get<w::MinimalHash>(paired_result.value).bytes==min_aid.bytes);
            check(service.cancel(ticket)==Status::Precondition);
            check(service.begin_assembly(peer,all,first,work,ticket)==Status::Ok);
            check(service.cancel_peer(peer,work)==Status::Ok && service.cancel(ticket)==Status::Precondition);
            check(service.usage(usage)==Status::Ok && usage.assemblies==0 && usage.records==4);
            const auto declaration=paired_native->native().collection_identity_record();
            check(declaration && declaration->empty());
            w::LookupAdvertisementLease lease,overflow;
            check(service.pin_advertisement(paired_native->native(),dds::cdr::Endianness::LITTLE,
                  {0,0,false,false},4096,4096,work,lease)==Status::Ok);
            check(service.pin_advertisement(paired_native->native(),dds::cdr::Endianness::LITTLE,
                  {},4096,4096,work,overflow)==Status::LimitExceeded && !overflow);
            check(service.usage(usage)==Status::Ok && usage.pinned_snapshots==1);
            DependencyPage page;
            check(service.get_dependencies(peer,lease,DependencyQuery{{{paired_id}},{}},work,page)==Status::Ok &&
                  page.ids.size()==1 && std::get<w::CompleteHash>(page.ids[0].id.value).bytes==aid.bytes);
            {
                const std::vector<w::LookupAdvertisementLease> leases{lease,lease};
                check(service.get_dependencies(peer,leases,DependencyQuery{{{paired_id},{min_id}},{}},work,page)==
                      Status::InvalidArgument && page.ids.size()==1);
            }
            std::shared_ptr<TypeRegistry> registry_owner;
            check(TypeRegistry::create(41,42,2,64,work,registry_owner)==Status::Ok);
            check(TypeRegistry::create(0,42,2,64,work,registry_owner)==Status::InvalidArgument && registry_owner);
            auto& endpoint_registry=*registry_owner;
            RegistrationToken endpoint_token{};
            check(endpoint_registry.register_ordinary("endpoint",*paired_native,work,endpoint_token)==Status::Ok);
            w::PairedEndpointLease endpoint_pin;
            check(service.pin_paired_endpoint(endpoint_registry,endpoint_token,lease,work,endpoint_pin)==Status::Ok);
            check(endpoint_registry.unregister_type(endpoint_token,work)==Status::Ok);
            check(service.pin_paired_endpoint(endpoint_registry,endpoint_token,lease,work,endpoint_pin)==Status::NotFound);
            lease={};
            check(endpoint_pin && endpoint_pin.endpoint()->registration.name=="endpoint");
            for(const auto& protected_id:all)check(target->erase(protected_id,work)==Status::Precondition);
            check(service.get_dependencies(peer,endpoint_pin.advertisement(),DependencyQuery{{{paired_id}},{}},
                  work,page)==Status::Ok && page.ids.size()==1);
            check(target->get_types({all},work,part)==Status::Ok && part.objects.size()==4);
            TypeLookupStore::RecordLease independent;
            check(target->pin_ordinary(all,work,independent)==Status::Ok);
            endpoint_pin={};
            check(target->erase(all.front(),work)==Status::Precondition);
            independent={};
            check(service.usage(usage)==Status::Ok && usage.pinned_snapshots==0);
            check(service.usage(usage)==Status::Ok && usage.records==4);
            const auto before_erase=usage.retained_bytes;
            check(target->erase(all.front(),work)==Status::Ok);
            check(target->erase(all.front(),work)==Status::NotFound);
            check(service.usage(usage)==Status::Ok && usage.records==3 && usage.retained_bytes<before_erase);
            check(target->find_minimal_for_complete(all.front(),work,paired_result)==Status::NotFound);
            check(target->erase(all[3],work)==Status::Ok &&
                  target->find_minimal_for_complete(all[2],work,paired_result)==Status::NotFound);
        }
        {
            const w::CompleteAliasType outer{{"M::Outer"},{paired_id}};
            const auto outer_id=X::canonical_hash(outer);
            const auto body=X::encode_wire_object(outer);
            const w::CompleteDependencies catalog{{paired_id.bytes,paired},{aid.bytes,alias}};
            const auto source=w::OrdinaryCompleteRegistration::registration_evidence(outer_id,
                range(body),limits,catalog,4096,4096);
            const auto page_clock=std::make_shared<Clock>();
            auto cache=std::make_shared<TypeLookupStore>(6,65536,6,78,
                LookupClock{page_clock,[](const void* p) noexcept {return static_cast<const Clock*>(p)->now;}});
            w::TypeLookupService service(cache,{2,2,1,1,6,65536,5});
            OperationBudget work({2000000,10000,64,4000000});
            w::LookupAdvertisementLease lease;
            check(service.pin_advertisement(source.native(),dds::cdr::Endianness::LITTLE,
                  {0,0,true,true},4096,4096,work,lease)==Status::Ok);
            const LookupPeer owner{{},11},other{{},12};
            DependencyPage page;
            DependencyQuery query{{{outer_id}},{}};
            check(service.get_dependencies(owner,lease,query,work,page)==Status::Ok &&
                  page.ids.size()==1 && page.continuation);
            const auto first=std::get<w::CompleteHash>(page.ids[0].id.value);
            query.continuation=page.continuation;
            check(service.get_dependencies(other,lease,query,work,page)==Status::Precondition);
            check(service.get_dependencies(owner,lease,query,work,page)==Status::Ok &&
                  page.ids.size()==1 && !page.continuation &&
                  first.bytes!=std::get<w::CompleteHash>(page.ids[0].id.value).bytes);
            check(service.get_dependencies(owner,lease,query,work,page)==Status::Precondition);
            query.continuation.reset();
            check(service.get_dependencies(owner,lease,query,work,page)==Status::Ok && page.continuation);
            query.continuation=page.continuation;
            page_clock->now=15;
            check(service.expire(work)==Status::Ok);
            check(service.get_dependencies(owner,lease,query,work,page)==Status::Precondition);
        }
        TypeRegistry paired_registry(11,12,2,64);
        {
            std::vector<RegistrationToken> paired_ids;
            check(paired_registry.register_paired_batch({{"paired",*paired_native}},lookup_budget,paired_ids)
                  ==Status::Ok && paired_ids.size()==1);
            check(paired_registry.unregister_batch(paired_ids,lookup_budget)==Status::Ok);
        }
        RegistrationToken paired_token{},paired_again{};
        std::optional<RegistrationRecord> paired_record;
        check(paired_registry.register_ordinary("paired",*paired_native,lookup_budget,paired_token)==Status::Ok);
        check(paired_registry.register_ordinary("paired",*paired_native,lookup_budget,paired_again)==Status::Ok &&
              paired_again.serial==paired_token.serial);
        check(paired_registry.find_record("paired",lookup_budget,paired_record)==Status::Ok && paired_record &&
              paired_record->evidence.paired_minimal() &&
              paired_record->evidence.paired_minimal()->bytes==min_id.bytes);
        {
            ReaderEndpoint local{{"paired",AdvertisementState::Advertised,paired_native->native(),{}},{2},{}};
            WriterEndpoint peer{{"remote",AdvertisementState::Advertised,{},{}},2,representation_bit(RepresentationId::Xcdr2)};
            MatchDecision result;
            OperationBudget work({1000000,10000,64,4000000});
            check(match_endpoints(local,peer,work,result)==Status::Ok && result.outcome==MatchOutcome::PendingEvidence);
            check(w::rematch_after_lookup(paired_registry,paired_token,true,local,peer,store,deadline,
                announcement,mapping,4096,4096,work,result)==Status::Ok &&
                result.outcome==MatchOutcome::Compatible && result.reason==MatchReason::Equivalent);
        }
        check(paired_registry.unregister_type(paired_token,lookup_budget)==Status::Ok);
        check(paired_registry.find_record("paired",lookup_budget,paired_record)==Status::NotFound && paired_record &&
              paired_record->evidence.native().same_snapshot(paired_native->native()));
        check(advertised_remote->assess_paired_native(*paired_native,true,wire_policy,lookup_budget,wire_verdict,
            RepresentationId::Xcdr2)==Status::Ok && wire_verdict==TypeConsistencyVerdict::Equivalent);
        check(advertised_remote->assess_paired_native(*paired_native,false,wire_policy,lookup_budget,wire_verdict,
            RepresentationId::Xml)==Status::Unsupported && wire_verdict==TypeConsistencyVerdict::Equivalent);
        check(w::resolve_ordinary_information(store,deadline,announcement,{},4096,4096,
              lookup_budget,lookup_info)==Status::InsufficientInformation &&
              lookup_info->complete().id.bytes==paired_id.bytes);
        clock->now=20;
        check(w::OrdinaryRemoteSchema::resolve(store,deadline,*info,4096,4096,remote_budget,remote)==Status::Precondition &&
              remote->schema().same_snapshot(schema));
        w::CompleteToMinimalIds wrong;
        OperationBudget bad({100000,100,64,1000000});
        check(w::OrdinaryTypeInformation::describe_closure(c,m,deps,min_deps,wrong,4096,4096,bad,info)==Status::InsufficientInformation);
        check(info && info->complete().id.bytes==paired_id.bytes);
        // Complete 이름만 바뀌어 Minimal 투영이 같아도 교체 카탈로그는 원본 해시를 증명해야 한다.
        const w::CompleteDependencies substituted{{aid.bytes,w::CompleteAliasType{{"M::Different"},integer}}};
        OperationBudget replaced({100000,100,64,1000000});
        check(w::OrdinaryTypeInformation::describe_closure(c,m,substituted,min_deps,mapping,
            4096,4096,replaced,info)==Status::InsufficientInformation);
        check(info && info->complete().id.bytes==paired_id.bytes &&
              info->complete_dependencies().front().id.bytes==aid.bytes);
        OperationBudget exhausted({0,0,0,0});
        check(w::OrdinaryTypeInformation::describe_closure(c,m,deps,min_deps,mapping,4096,4096,exhausted,info)==Status::BudgetExceeded);
        check(info && info->minimal().id.bytes==min_id.bytes);
    }
    {
        using namespace dds::xtypes::detail;
        const w::CompleteStructType plain{1,{"RemoteStruct"},{Kind::None},{{1,1,integer,"value"}}};
        const auto bytes=X::encode_wire_object(plain);
        const auto id=X::canonical_hash(plain);
        const auto c=X::decode_ordinary_evidence(id,range(bytes));
        const auto mobj=w::MinimalProjection::project(w::CompleteTypeObject{plain},{});
        const auto mb=w::MinimalXcdr2Wire::encode_object(mobj);
        const auto m=w::MinimalXcdr2Wire::decode_ordinary_evidence(w::MinimalXcdr2Wire::canonical_hash(mobj),range(mb));
        const auto mapping=w::OrdinaryLeafIdentifierMapping::verify(c,m);
        check(mapping.has_value());
        const auto info=w::OrdinaryTypeInformation::describe(c,m,*mapping);
        check(info.has_value());
        TypeLookupStore store(1,bytes.size(),1,9,{{},[](const void*) noexcept {return std::uint64_t{1};}});
        OperationBudget budget({20000,200,32,65536});
        LookupDeadline deadline;
        check(store.deadline_after(10,deadline)==Status::Ok);
        check(store.insert(X::decode_ordinary_evidence(id,range(bytes)).take_lookup_object(),budget)==Status::Ok);
        std::optional<w::OrdinaryRemoteSchema> remote;
        check(w::OrdinaryRemoteSchema::resolve(store,deadline,*info,4096,4096,budget,remote)==Status::Ok);
        const auto schema=remote->schema();
        const auto& n=(*schema.nodes())[schema.root()];
        check(n.kind==Kind::Structure && n.extensibility==WireAggregateExt::Final && n.members.size()==1 &&
              n.members.front().name=="value" && n.members.front().id==1u &&
              !n.members.front().source_declaration_index);
        const auto native=X::decode_type_ref(id,range(bytes),limits);
        OperationBudget compare_budget({20000,2000,32,65536});
        WireAssignment assignment;
        check(remote->compare_native_reader(native,compare_budget,assignment)==Status::Ok &&
              assignment.verdict==WireAssignmentVerdict::Assignable);
        check(remote->compare_native_writer(native,compare_budget,assignment)==Status::Ok &&
              assignment.verdict==WireAssignmentVerdict::Assignable);
        ReaderEndpoint reader{{"sample",AdvertisementState::Advertised,native,{}},{2},{}};
        WriterEndpoint writer{{"sample",AdvertisementState::Advertised,native,{}},2,
            representation_bit(RepresentationId::Xcdr2)};
        MatchDecision decision;
        check(w::match_native_reader_remote_writer(reader,writer,id,&*remote,compare_budget,decision)==Status::Ok &&
              decision.outcome==MatchOutcome::Compatible && decision.representation==RepresentationId::Xcdr2);
        check(w::match_remote_reader_native_writer(reader,writer,id,&*remote,compare_budget,decision)==Status::Ok &&
              decision.outcome==MatchOutcome::Compatible);
        check(w::match_remote_reader_native_writer(reader,writer,aid,&*remote,compare_budget,decision)==Status::InvalidArgument &&
              decision.outcome==MatchOutcome::Compatible);
        check(w::match_native_reader_remote_writer(reader,writer,id,nullptr,compare_budget,decision)==Status::Ok &&
              decision.outcome==MatchOutcome::PendingEvidence);
        reader.policy.kind=TypeConsistencyKind::DisallowCoercion;
        check(w::match_native_reader_remote_writer(reader,writer,id,&*remote,compare_budget,decision)==Status::Ok &&
              decision.outcome==MatchOutcome::Indeterminate);
        auto mu=plain;mu.members.front().flags=0x11;
        const auto mu_bytes=X::encode_wire_object(mu);
        const auto mu_native=X::decode_type_ref(X::canonical_hash(mu),range(mu_bytes),limits);
        check(remote->compare_native_reader(mu_native,compare_budget,assignment)==Status::Ok &&
              assignment.verdict==WireAssignmentVerdict::Indeterminate);
        auto incompatible=plain;incompatible.members.front().type={Kind::Boolean};
        const auto wrong_bytes=X::encode_wire_object(incompatible);
        const auto wrong=X::decode_type_ref(X::canonical_hash(incompatible),range(wrong_bytes),limits);
        check(remote->compare_native_reader(wrong,compare_budget,assignment)==Status::Ok &&
              assignment.verdict==WireAssignmentVerdict::NotAssignable);
        OperationBudget no_budget({0,0,0,0});
        check(remote->compare_native_writer(native,no_budget,assignment)==Status::BudgetExceeded &&
              assignment.verdict==WireAssignmentVerdict::NotAssignable);
    }
    {
        using namespace dds::xtypes::detail;
        // 기존 Annex B union의 실제 signed label과 discriminator domain.
        auto remote_union=u;
        remote_union.members.push_back({8,1,{Kind::Boolean},{4},"other"});
        const auto bytes=X::encode_wire_object(remote_union);
        const auto id=X::canonical_hash(remote_union);
        const auto c=X::decode_ordinary_evidence(id,range(bytes));
        const auto mobj=w::MinimalProjection::project(w::CompleteTypeObject{remote_union},{});
        const auto mb=w::MinimalXcdr2Wire::encode_object(mobj);
        const auto m=w::MinimalXcdr2Wire::decode_ordinary_evidence(w::MinimalXcdr2Wire::canonical_hash(mobj),range(mb));
        const auto mapping=w::OrdinaryLeafIdentifierMapping::verify(c,m);
        check(mapping.has_value());
        const auto info=w::OrdinaryTypeInformation::describe(c,m,*mapping);
        check(info.has_value());
        TypeLookupStore store(1,bytes.size(),1,10,{{},[](const void*) noexcept {return std::uint64_t{1};}});
        OperationBudget budget({20000,200,32,65536});
        LookupDeadline deadline;
        check(store.deadline_after(10,deadline)==Status::Ok);
        check(store.insert(X::decode_ordinary_evidence(id,range(bytes)).take_lookup_object(),budget)==Status::Ok);
        std::optional<w::OrdinaryRemoteSchema> remote;
        check(w::OrdinaryRemoteSchema::resolve(store,deadline,*info,4096,4096,budget,remote)==Status::Ok);
        const auto schema=remote->schema();
        const auto& n=(*schema.nodes())[schema.root()];
        check(n.kind==Kind::Union && n.extensibility==WireAggregateExt::Final && n.members.size()==2 &&
              (*schema.nodes())[*n.discriminator].kind==Kind::Int32);
        check(n.discriminator_try_construct==((remote_union.discriminator_flags&3u)==1?
                  TryConstruct::Discard:TryConstruct::UseDefault) && !n.union_id_policy &&
              !n.members[0].source_declaration_index && !n.members[1].source_declaration_index);
        check(n.members.front().labels==std::vector<std::uint64_t>({static_cast<std::uint64_t>(-2),3}) &&
              n.members.front().reachable && !n.members.front().default_branch);
        auto reordered=remote_union;
        std::reverse(reordered.members.begin(),reordered.members.end());
        const auto reordered_bytes=X::encode_wire_object(reordered);
        const auto native=X::decode_type_ref(X::canonical_hash(reordered),range(reordered_bytes),limits);
        OperationBudget compare_budget({20000,2000,32,65536});
        WireAssignment assignment;
        check(remote->compare_native_reader(native,compare_budget,assignment)==Status::Ok &&
              assignment.verdict==WireAssignmentVerdict::Assignable);
        check(remote->compare_native_writer(native,compare_budget,assignment)==Status::Ok &&
              assignment.verdict==WireAssignmentVerdict::Assignable);
        reordered.members.front().labels={5};
        const auto changed_bytes=X::encode_wire_object(reordered);
        const auto changed=X::decode_type_ref(X::canonical_hash(reordered),range(changed_bytes),limits);
        check(remote->compare_native_reader(changed,compare_budget,assignment)==Status::Ok &&
              assignment.verdict==WireAssignmentVerdict::NotAssignable);
        // 동일 FINAL label domain을 다른 branch로 분할해도 대응 타입을 비교한다.
        auto split=remote_union;
        split.members.front().labels={-2};
        split.members.push_back({9,1,integer,{3},"split"});
        const auto sb=X::encode_wire_object(split);
        const auto sn=X::decode_type_ref(X::canonical_hash(split),range(sb),limits);
        check(remote->compare_native_reader(sn,compare_budget,assignment)==Status::Ok &&
              assignment.verdict==WireAssignmentVerdict::Assignable);
    }
    {
        using namespace dds::xtypes::detail;
        // APPENDABLE/MUTABLE: 공통 label, 추가 case와 default 대응 및 거부.
        for(const auto flags:{2,4}){
            auto r=u;r.flags=static_cast<std::uint16_t>(flags);r.members={{1,1,integer,{1},"first"},{2,0x41,integer,{},"fallback"}};
            auto wobj=r;wobj.members.push_back({3,1,integer,{2},"extra"});
            OperationBudget budget({50000,5000,32,65536});
            const auto make=[&](const w::CompleteUnionType& obj){
                const auto bytes=X::encode_wire_object(obj);
                const auto native=X::decode_type_ref(X::canonical_hash(obj),range(bytes),limits);
                WireSchema schema;check(NativeSchema::from_type(native,budget,schema)==Status::Ok);
                return schema;
            };
            const auto rs=make(r),ws=make(wobj);
            WireAssignment result;
            check(WireAssignability::compare(rs,ws,budget,result)==Status::Ok &&
                  result.verdict==WireAssignmentVerdict::Assignable);
            check(WireAssignability::compare(ws,rs,budget,result)==Status::Ok &&
                  result.verdict==WireAssignmentVerdict::Assignable);
            wobj.members.back().type={Kind::Boolean};
            const auto incompatible=make(wobj);
            check(WireAssignability::compare(rs,incompatible,budget,result)==Status::Ok &&
                  result.verdict==WireAssignmentVerdict::NotAssignable);
            auto disjoint=r;disjoint.members.front().labels={9};
            const auto ds=make(disjoint);
            check(WireAssignability::compare(rs,ds,budget,result)==Status::Ok &&
                  result.verdict==WireAssignmentVerdict::NotAssignable);
        }
    }
    {
        using namespace dds::xtypes::detail;
        // nested APPENDABLE union은 XCDR2에서만 strong assignment를 증명한다.
        auto nested=u;nested.flags=2;
        const auto nh=X::canonical_hash(nested);
        w::CompleteStructType outer{1,{"M::NestedUnion"},{Kind::None},{{1,1,{nh},"value"}}};
        const w::CompleteDependencies dep{{nh.bytes,nested}};
        const auto bytes=X::encode_wire_object(outer);
        const auto native=X::decode_type_ref(X::canonical_hash(outer),range(bytes),limits,dep);
        OperationBudget budget({50000,5000,32,65536});
        WireSchema schema;check(NativeSchema::from_type(native,budget,schema)==Status::Ok);
        WireAssignment result;
        check(WireAssignability::compare(schema,schema,budget,result,RepresentationId::Xcdr1)==Status::Ok &&
              result.verdict==WireAssignmentVerdict::Indeterminate);
        check(WireAssignability::compare(schema,schema,budget,result,RepresentationId::Xcdr2)==Status::Ok &&
              result.verdict==WireAssignmentVerdict::Assignable);
    }
    {
        using namespace dds::xtypes::detail;
        // 복합 구조체의 이름 무시 및 nested string bound 정책 전파.
        const auto make_policy_type=[&](const char* name,std::uint32_t bound){
            w::CompleteStructType object{1,{"M::Policy"},{Kind::None},
                {{1,1,w::TypeIdentifier{w::StringIdentifier{0x70,bound}},name}}};
            const auto bytes=X::encode_wire_object(object);
            return X::decode_type_ref(X::canonical_hash(object),range(bytes),limits);
        };
        const auto r=make_policy_type("old_name",8),wr=make_policy_type("new_name",16);
        OperationBudget budget({50000,5000,32,65536});
        TypeConsistencyPolicy policy;
        TypeConsistencyVerdict verdict=TypeConsistencyVerdict::Indeterminate;
        check(assess_type_consistency(r,wr,policy,budget,verdict)==Status::Ok &&
              verdict==TypeConsistencyVerdict::Incompatible);
        policy.ignore_member_names=true;
        check(assess_type_consistency(r,wr,policy,budget,verdict)==Status::Ok &&
              verdict==TypeConsistencyVerdict::Assignable);
        policy.ignore_string_bounds=false;
        check(assess_type_consistency(r,wr,policy,budget,verdict)==Status::Ok &&
              verdict==TypeConsistencyVerdict::Incompatible);
    }
    {
        using namespace dds::xtypes::detail;
        // reader widening 방향성: reader-only 필수 member만 거부한다.
        const auto make=[&](bool extra,bool optional){
            w::CompleteStructType obj{4,{"M::Widen"},{Kind::None},{{1,1,integer,"a"}}};
            if(extra)obj.members.push_back({2,static_cast<std::uint16_t>(optional?9:1),integer,"b"});
            const auto bytes=X::encode_wire_object(obj);
            return X::decode_type_ref(X::canonical_hash(obj),range(bytes),limits);
        };
        const auto small=make(false,false),large=make(true,false),opt=make(true,true);
        OperationBudget widening_budget({50000,5000,32,65536});
        TypeConsistencyPolicy widening_policy;
        TypeConsistencyVerdict widening_result=TypeConsistencyVerdict::Indeterminate;
        check(assess_type_consistency(large,small,widening_policy,widening_budget,widening_result)==Status::Ok &&
              widening_result==TypeConsistencyVerdict::Assignable);
        widening_policy.prevent_type_widening=true;
        check(assess_type_consistency(large,small,widening_policy,widening_budget,widening_result)==Status::Ok &&
              widening_result==TypeConsistencyVerdict::Incompatible);
        check(assess_type_consistency(small,large,widening_policy,widening_budget,widening_result)==Status::Ok &&
              widening_result==TypeConsistencyVerdict::Assignable);
        check(assess_type_consistency(opt,small,widening_policy,widening_budget,widening_result)==Status::Ok &&
              widening_result==TypeConsistencyVerdict::Assignable);
    }
    {
        using namespace dds::xtypes::detail;
        // 서로 다른 native TypeArena의 재귀 pair 전체를 닫힌 obligation으로 비교.
        const auto recursive=[&](const char* name,Kind leaf,AggregateExt ext){
            TypeArenaBuilder builder({{4,12},10000});
            const auto value=builder.reserve_node(),root=builder.reserve_node(),seq=builder.reserve_node();
            builder.define_node(value,PrimitiveSpec{leaf});
            builder.define_node(root,StructSpec{name,ext,{},{{1,"children",seq},{2,"value",value}}});
            builder.define_node(seq,SequenceSpec{root,8});
            return TypeRef(builder.freeze(),root);
        };
        const auto r=recursive("R",Kind::Int32,AggregateExt::Mutable),
                   wr=recursive("W",Kind::Int32,AggregateExt::Mutable),
                   wrong=recursive("W2",Kind::Boolean,AggregateExt::Mutable);
        OperationBudget budget({50000,5000,32,65536});
        WireSchema rs,ws,bs;
        check(NativeSchema::from_type(r,budget,rs)==Status::Ok);
        check(NativeSchema::from_type(wr,budget,ws)==Status::Ok);
        check(NativeSchema::from_type(wrong,budget,bs)==Status::Ok);
        WireAssignment result;
        check(WireAssignability::compare(rs,ws,budget,result,RepresentationId::Xcdr2)==Status::Ok &&
              result.verdict==WireAssignmentVerdict::Assignable);
        check(WireAssignability::compare(rs,bs,budget,result,RepresentationId::Xcdr2)==Status::Ok &&
              result.verdict!=WireAssignmentVerdict::Assignable);
    }
    {
        using namespace dds::xtypes::detail;
        // KeyHolder union: writer default 영역과 실제 branch bound를 보존한다.
        const auto make=[&](bool fallback,std::uint32_t bound,bool enum_domain=false){
            TypeArenaBuilder builder({{8,16},10000});
            const auto disc=builder.reserve_node(),number=builder.reserve_node(),text=builder.reserve_node();
            const auto choice=builder.reserve_node(),root=builder.reserve_node();
            if(enum_domain)builder.define_node(disc,EnumSpec{"M::ChoiceKind",32,Extensibility::Final,
                {{"negative",-1},{"zero",0}}});
            else builder.define_node(disc,PrimitiveSpec{Kind::Boolean});
            builder.define_node(number,PrimitiveSpec{Kind::Int32});
            builder.define_node(text,StringSpec{Kind::String8,bound});
            UnionSpec keyChoice{"M::Choice",AggregateExt::Mutable,disc,
                {{1,"a",number,{{std::uint64_t{0}},false}}}};
            if(fallback)keyChoice.branches.push_back({2,"b",text,{{},true}});
            builder.define_node(choice,std::move(keyChoice));
            builder.define_node(root,StructSpec{"M::Key",AggregateExt::Final,{},{{1,"value",choice,true,false,true}}});
            return TypeRef(builder.freeze(),root);
        };
        const auto narrow=make(true,8),wide=make(true,16),missing=make(false,8);
        OperationBudget budget({100000,10000,32,131072});
        WireSchema ns,ws,ms;
        check(NativeSchema::from_type(narrow,budget,ns)==Status::Ok);
        check(NativeSchema::from_type(wide,budget,ws)==Status::Ok);
        check(NativeSchema::from_type(missing,budget,ms)==Status::Ok);
        WireAssignment result;
        check(WireAssignability::compare(ns,ws,budget,result)==Status::Ok &&
              result.verdict==WireAssignmentVerdict::NotAssignable);
        check(WireAssignability::compare(ws,ns,budget,result)==Status::Ok &&
              result.verdict==WireAssignmentVerdict::Assignable);
        check(WireAssignability::compare(ms,ns,budget,result)==Status::Ok &&
              result.verdict==WireAssignmentVerdict::NotAssignable);
        WireSchema enum_narrow,enum_wide,enum_missing;
        check(NativeSchema::from_type(make(true,8,true),budget,enum_narrow)==Status::Ok);
        check(NativeSchema::from_type(make(true,16,true),budget,enum_wide)==Status::Ok);
        check(NativeSchema::from_type(make(false,8,true),budget,enum_missing)==Status::Ok);
        check(WireAssignability::compare(enum_narrow,enum_wide,budget,result)==Status::Ok &&
              result.verdict==WireAssignmentVerdict::NotAssignable);
        check(WireAssignability::compare(enum_wide,enum_narrow,budget,result)==Status::Ok &&
              result.verdict==WireAssignmentVerdict::Assignable);
        check(WireAssignability::compare(enum_missing,enum_narrow,budget,result)==Status::Ok &&
              result.verdict==WireAssignmentVerdict::NotAssignable);
    }
    {
        using namespace dds::xtypes::detail;
        // Flat KeyHolder: outer key의 내부 string bound 손실을 구분한다.
        const auto make_holder=[&](std::uint32_t bound){
            w::CompleteStructType inner{4,{"M::Inner"},{Kind::None},
                {{1,0x31,w::TypeIdentifier{w::StringIdentifier{0x70,bound}},"key"},{2,1,integer,"data"}}};
            const auto ih=X::canonical_hash(inner);
            w::CompleteStructType outer{1,{"M::Outer"},{Kind::None},{{1,0x31,{ih},"holder"}}};
            const w::CompleteDependencies dep{{ih.bytes,inner}};
            const auto bytes=X::encode_wire_object(outer);
            return X::decode_type_ref(X::canonical_hash(outer),range(bytes),limits,dep);
        };
        const auto small=make_holder(8),large=make_holder(16);
        OperationBudget budget({50000,5000,32,65536});
        WireSchema rs,ws;
        check(NativeSchema::from_type(small,budget,rs)==Status::Ok);
        check(NativeSchema::from_type(large,budget,ws)==Status::Ok);
        WireAssignment result;
        check(WireAssignability::compare(rs,ws,budget,result)==Status::Ok &&
              result.verdict==WireAssignmentVerdict::NotAssignable);
        check(WireAssignability::compare(ws,rs,budget,result)==Status::Ok &&
              result.verdict==WireAssignmentVerdict::Assignable);
        // MUTABLE nested holder는 ID 대응으로 key 순서를 분리한다.
        auto reordered_inner=w::CompleteStructType{4,{"M::Inner"},{Kind::None},
            {{2,1,integer,"data"},{1,0x31,w::TypeIdentifier{w::StringIdentifier{0x70,8}},"key"}}};
        const auto ih=X::canonical_hash(reordered_inner);
        w::CompleteStructType outer{1,{"M::Outer"},{Kind::None},{{1,0x31,{ih},"holder"}}};
        const auto rb=X::encode_wire_object(outer);
        const auto reordered=X::decode_type_ref(X::canonical_hash(outer),range(rb),limits,{{ih.bytes,reordered_inner}});
        WireSchema reordered_schema;check(NativeSchema::from_type(reordered,budget,reordered_schema)==Status::Ok);
        check(WireAssignability::compare(rs,reordered_schema,budget,result)==Status::Ok &&
              result.verdict==WireAssignmentVerdict::Assignable);
    }
    {
        using namespace dds::xtypes::detail;
        const auto remote_enumerated=[&](const w::CompleteTypeObject& object,Kind kind,
                                        std::uint16_t bound,std::int32_t first,std::int32_t last){
            const auto bytes=X::encode_wire_object(object);
            const auto id=X::canonical_hash(object);
            const auto c=X::decode_ordinary_evidence(id,range(bytes));
            const auto mobj=w::MinimalProjection::project(object,{});
            const auto mb=w::MinimalXcdr2Wire::encode_object(mobj);
            const auto m=w::MinimalXcdr2Wire::decode_ordinary_evidence(w::MinimalXcdr2Wire::canonical_hash(mobj),range(mb));
            const auto mapping=w::OrdinaryLeafIdentifierMapping::verify(c,m);
            check(mapping.has_value());
            const auto info=w::OrdinaryTypeInformation::describe(c,m,*mapping);
            check(info.has_value());
            TypeLookupStore store(1,bytes.size(),1,11,{{},[](const void*) noexcept {return std::uint64_t{1};}});
            OperationBudget budget({20000,200,32,65536});
            LookupDeadline deadline;
            check(store.deadline_after(10,deadline)==Status::Ok);
            check(store.insert(X::decode_ordinary_evidence(id,range(bytes)).take_lookup_object(),budget)==Status::Ok);
            std::optional<w::OrdinaryRemoteSchema> remote;
            check(w::OrdinaryRemoteSchema::resolve(store,deadline,*info,4096,4096,budget,remote)==Status::Ok);
            const auto schema=remote->schema();
            const auto& n=(*schema.nodes())[schema.root()];
            check(n.kind==kind && n.bit_bound==bound && !n.extensibility && n.enumerated.size()==2 &&
                  n.enumerated.front().value==first && n.enumerated.back().value==last);
            WireAssignment comparison;
            check(WireAssignability::compare(schema,schema,budget,comparison)==Status::Ok &&
                  comparison.verdict==(kind==Kind::Bitmask?WireAssignmentVerdict::Assignable:
                      WireAssignmentVerdict::Indeterminate));
            check(remote->minimal_root_id().bytes==m.root_id().bytes && remote->same_minimal_wire_identity(*remote));
            if(kind==Kind::Bitmask){
                WireSchemaNode uint_node;uint_node.kind=Kind::UInt64;
                WireSchema primitive;
                check(WireSchema::validate_graph({uint_node},0,budget,primitive)==Status::Ok);
                check(WireAssignability::compare(schema,primitive,budget,comparison)==Status::Ok &&
                    comparison.verdict==WireAssignmentVerdict::Assignable);
                check(WireAssignability::compare(primitive,schema,budget,comparison)==Status::Ok &&
                    comparison.verdict==WireAssignmentVerdict::Assignable);
                uint_node.kind=Kind::UInt32;
                check(WireSchema::validate_graph({uint_node},0,budget,primitive)==Status::Ok);
                check(WireAssignability::compare(schema,primitive,budget,comparison)==Status::Ok &&
                    comparison.verdict==WireAssignmentVerdict::NotAssignable);
            }
        };
        remote_enumerated(w::CompleteEnumeratedType{0,8,{"RemoteEnum"},{{-3,0,"Neg"},{8,0,"Pos"}}},
            Kind::Enum,8,-3,8);
        remote_enumerated(w::CompleteBitmaskType{0,64,{"RemoteMask"},{{1,0,"Low"},{63,0,"High"}}},
            Kind::Bitmask,64,1,63);
    }
    {
        using namespace dds::xtypes::detail;
        // Table 19: 상속 멤버가 파생 선언 앞에 놓인다. 동일 ID 충돌은
        // hash가 올바르더라도 의미적으로 유효한 remote schema가 아니다.
        const w::CompleteStructType parent{1,{"RemoteBase"},{Kind::None},{{1,1,integer,"base_value"}}};
        const auto parent_bytes=X::encode_wire_object(parent);
        const auto parent_id=X::canonical_hash(parent);
        const w::CompleteDependencies parents{{parent_id.bytes,parent}};
        const auto min_parent=w::MinimalProjection::project(w::CompleteTypeObject{parent},{});
        const auto min_parent_id=w::MinimalXcdr2Wire::canonical_hash(min_parent);
        const w::MinimalDependencies min_parents{{min_parent_id.bytes,min_parent}};
        w::CompleteToMinimalIds mapping;mapping.objects.emplace(parent_id.bytes,min_parent_id);
        const auto resolve_derived=[&](const w::CompleteStructType& derived){
            const auto bytes=X::encode_wire_object(derived);
            const auto id=X::canonical_hash(derived);
            const auto c=X::decode_ordinary_evidence(id,range(bytes),parents);
            const auto min_obj=w::MinimalProjection::project(w::CompleteTypeObject{derived},mapping);
            const auto mb=w::MinimalXcdr2Wire::encode_object(min_obj,min_parents);
            const auto m=w::MinimalXcdr2Wire::decode_ordinary_evidence(
                w::MinimalXcdr2Wire::canonical_hash(min_obj,min_parents),range(mb),min_parents);
            OperationBudget budget({100000,1000,64,1000000});
            std::optional<w::OrdinaryTypeInformation> info;
            check(w::OrdinaryTypeInformation::describe_closure(c,m,parents,min_parents,mapping,4096,4096,budget,info)==Status::Ok);
            TypeLookupStore store(2,bytes.size()+parent_bytes.size(),2,12,
                {{},[](const void*) noexcept{return std::uint64_t{1};}});
            LookupDeadline deadline;check(store.deadline_after(10,deadline)==Status::Ok);
            check(store.insert(X::decode_ordinary_evidence(parent_id,range(parent_bytes)).take_lookup_object(),budget)==Status::Ok);
            check(store.insert(X::decode_ordinary_evidence(id,range(bytes),parents).take_lookup_object(),budget)==Status::Ok);
            std::optional<w::OrdinaryRemoteSchema> remote;
            check(w::OrdinaryRemoteSchema::resolve(store,deadline,*info,4096,4096,budget,remote)==Status::Ok && remote);
            {
                const auto schema=remote->schema();const auto& node=(*schema.nodes())[schema.root()];
                check(node.members.size()==2 && node.members[0].name=="base_value" && node.members[1].name=="local_value");
                const auto native=X::decode_type_ref(id,range(bytes),limits,parents);
                WireAssignment result;
                check(remote->compare_native_reader(native,budget,result)==Status::Ok &&
                    result.verdict==WireAssignmentVerdict::Assignable);
            }
        };
        resolve_derived(w::CompleteStructType{1,{"RemoteDerived"},{parent_id},{{2,1,integer,"local_value"}}});
        // A duplicate inherited ID cannot produce a verified Minimal closure.
        // Check both validation boundaries before constructing remote information.
        const w::CompleteStructType conflict{1,{"RemoteConflict"},{parent_id},{{1,1,integer,"local_value"}}};
        const auto conflict_bytes=X::encode_wire_object(conflict);
        const auto conflict_id=X::canonical_hash(conflict);
        const auto conflict_min=w::MinimalProjection::project(w::CompleteTypeObject{conflict},mapping);
        rejects<std::invalid_argument>([&]{
            (void)w::MinimalXcdr2Wire::encode_object(conflict_min,min_parents);
        });
        rejects<std::invalid_argument>([&]{
            (void)X::decode_type_ref(conflict_id,range(conflict_bytes),limits,parents);
        });
    }
    {
        using namespace dds::xtypes::detail;
        // 동일 canonical lookup에서 APPENDABLE/MUTABLE 및 비키 MU를
        // 보존한다. 비교 정책은 후속 IMPL-113에서 별도로 확인한다.
        for(const auto ext:{std::uint16_t{2},std::uint16_t{4}}){
            const w::CompleteStructType object{ext,{"RemoteExtensible"},{Kind::None},
                {{1,1,integer,"value"},{2,0x11,integer,"required"}}};
            const auto bytes=X::encode_wire_object(object);
            const auto id=X::canonical_hash(object);
            const auto c=X::decode_ordinary_evidence(id,range(bytes));
            const auto mo=w::MinimalProjection::project(w::CompleteTypeObject{object},{});
            const auto mb=w::MinimalXcdr2Wire::encode_object(mo);
            const auto m=w::MinimalXcdr2Wire::decode_ordinary_evidence(w::MinimalXcdr2Wire::canonical_hash(mo),range(mb));
            const auto mapping=w::OrdinaryLeafIdentifierMapping::verify(c,m);
            check(mapping.has_value());
            const auto info=w::OrdinaryTypeInformation::describe(c,m,*mapping);
            check(info.has_value());
            OperationBudget budget({100000,1000,64,1000000});
            TypeLookupStore store(1,bytes.size(),1,13,{{},[](const void*) noexcept{return std::uint64_t{1};}});
            LookupDeadline deadline;check(store.deadline_after(10,deadline)==Status::Ok);
            check(store.insert(X::decode_ordinary_evidence(id,range(bytes)).take_lookup_object(),budget)==Status::Ok);
            std::optional<w::OrdinaryRemoteSchema> remote;
            check(w::OrdinaryRemoteSchema::resolve(store,deadline,*info,4096,4096,budget,remote)==Status::Ok);
            const auto schema=remote->schema();const auto& node=(*schema.nodes())[schema.root()];
            check(node.extensibility==(ext==2?WireAggregateExt::Appendable:WireAggregateExt::Mutable) &&
                node.members.size()==2 && node.members[1].must_understand && !node.members[1].key);
            const auto native=X::decode_type_ref(id,range(bytes),limits);
            WireAssignment comparison;
            check(remote->compare_native_reader(native,budget,comparison)==Status::Ok &&
                comparison.verdict==WireAssignmentVerdict::Assignable);
            check(remote->compare_native_writer(native,budget,comparison)==Status::Ok &&
                comparison.verdict==WireAssignmentVerdict::Assignable);
            auto reordered=object;std::reverse(reordered.members.begin(),reordered.members.end());
            const auto rb=X::encode_wire_object(reordered);
            const auto rn=X::decode_type_ref(X::canonical_hash(reordered),range(rb),limits);
            check(remote->compare_native_reader(rn,budget,comparison)==Status::Ok &&
                comparison.verdict==(ext==4?WireAssignmentVerdict::Assignable:WireAssignmentVerdict::NotAssignable));
        }
    }
    {
        using namespace dds::xtypes::detail;
        const w::CompleteEnumeratedType en{0,8,{"RemoteChoiceEnum"},{{-2,0,"Neg"},{3,0,"Pos"}}};
        const auto eb=X::encode_wire_object(en);const auto ei=X::canonical_hash(en);
        const w::CompleteDependencies ed{{ei.bytes,en}};
        const auto em=w::MinimalProjection::project(w::CompleteTypeObject{en},{});
        const auto emi=w::MinimalXcdr2Wire::canonical_hash(em);
        const w::MinimalDependencies emd{{emi.bytes,em}};
        w::CompleteToMinimalIds ids;ids.objects.emplace(ei.bytes,emi);
        // Native import additionally requires declaration order and extensibility.
        auto declared=en;
        declared.projection=w::EnumeratedProjection{Extensibility::Appendable,{0,1}};
        const w::CompleteDependencies source_deps{{ei.bytes,declared}};
        const auto resolve_enum_union=[&](std::uint16_t ext,std::int32_t label,Status expected){
            const w::CompleteUnionType choice{ext,{"RemoteChoice"},1,{ei},
                {{1,1,integer,{label},"pick"},{2,1,integer,{label==-2?3:-2},"other"}}};
            const auto cb=X::encode_wire_object(choice);const auto ci=X::canonical_hash(choice);
            const auto c=X::decode_ordinary_evidence(ci,range(cb),ed);
            const auto mo=w::MinimalProjection::project(w::CompleteTypeObject{choice},ids);
            if(expected==Status::Malformed){
                rejects<std::invalid_argument>([&]{(void)w::MinimalXcdr2Wire::encode_object(mo,emd);});
                rejects<std::invalid_argument>([&]{(void)CompleteObjectImport::import(choice,source_deps,limits);});
                return;
            }
            const auto mb=w::MinimalXcdr2Wire::encode_object(mo,emd);
            const auto m=w::MinimalXcdr2Wire::decode_ordinary_evidence(w::MinimalXcdr2Wire::canonical_hash(mo,emd),range(mb),emd);
            OperationBudget budget({100000,1000,64,1000000});
            std::optional<w::OrdinaryTypeInformation> info;
            check(w::OrdinaryTypeInformation::describe_closure(c,m,ed,emd,ids,4096,4096,budget,info)==Status::Ok);
            TypeLookupStore store(2,cb.size()+eb.size(),2,14,{{},[](const void*) noexcept{return std::uint64_t{1};}});
            LookupDeadline deadline;check(store.deadline_after(10,deadline)==Status::Ok);
            check(store.insert(X::decode_ordinary_evidence(ei,range(eb)).take_lookup_object(),budget)==Status::Ok);
            check(store.insert(X::decode_ordinary_evidence(ci,range(cb),ed).take_lookup_object(),budget)==Status::Ok);
            std::optional<w::OrdinaryRemoteSchema> remote;
            check(w::OrdinaryRemoteSchema::resolve(store,deadline,*info,4096,4096,budget,remote)==expected);
            if(expected==Status::Ok){
                const auto schema=remote->schema();const auto& n=(*schema.nodes())[schema.root()];
                check(n.kind==Kind::Union && n.extensibility==(ext==2?WireAggregateExt::Appendable:WireAggregateExt::Mutable) &&
                    (*schema.nodes())[*n.discriminator].kind==Kind::Enum &&
                    n.members[0].labels.front()==static_cast<std::uint64_t>(static_cast<std::int64_t>(label)) &&
                    !n.members[1].default_branch && n.members[1].reachable);
                // Default bits differ between the numeric and named Minimal masks.
                // Exercise default reachability with Complete evidence independently.
                auto fallback=choice;
                fallback.members[1]={2,0x41,integer,{},"fallback"};
                rejects<std::invalid_argument>([&]{
                    (void)w::MinimalProjection::project(w::CompleteTypeObject{fallback},ids);
                });
                const auto native=CompleteObjectImport::import(fallback,source_deps,limits);
                WireSchema fs;
                check(NativeSchema::from_type(native,budget,fs)==Status::Ok);
                const auto& branch=fs.nodes()->at(fs.root()).members.at(1);
                check(branch.default_branch && branch.reachable);
            }else check(!remote);
        };
        resolve_enum_union(2,-2,Status::Ok);resolve_enum_union(4,3,Status::Ok);
        resolve_enum_union(2,4,Status::Malformed);
    }
    {
        using namespace dds::xtypes::detail;
        const w::CompleteBitsetType object{0,{"RemoteBits"},
            {{2,0,4,Kind::UInt8,"small"},{16,0,8,Kind::UInt16,"large"}}};
        const auto bytes=X::encode_wire_object(object);const auto id=X::canonical_hash(object);
        const auto c=X::decode_ordinary_evidence(id,range(bytes));
        const auto mo=w::MinimalProjection::project(w::CompleteTypeObject{object},{});
        const auto mb=w::MinimalXcdr2Wire::encode_object(mo);
        const auto m=w::MinimalXcdr2Wire::decode_ordinary_evidence(w::MinimalXcdr2Wire::canonical_hash(mo),range(mb));
        const auto mapping=w::OrdinaryLeafIdentifierMapping::verify(c,m);
        check(mapping.has_value());
        const auto info=w::OrdinaryTypeInformation::describe(c,m,*mapping);check(info.has_value());
        OperationBudget budget({100000,1000,64,1000000});
        TypeLookupStore store(1,bytes.size(),1,15,{{},[](const void*) noexcept{return std::uint64_t{1};}});
        LookupDeadline deadline;check(store.deadline_after(10,deadline)==Status::Ok);
        check(store.insert(X::decode_ordinary_evidence(id,range(bytes)).take_lookup_object(),budget)==Status::Ok);
        std::optional<w::OrdinaryRemoteSchema> remote;
        check(w::OrdinaryRemoteSchema::resolve(store,deadline,*info,4096,4096,budget,remote)==Status::Ok);
        const auto schema=remote->schema();const auto& n=(*schema.nodes())[schema.root()];
        check(n.kind==Kind::Bitset && !n.bound && !n.bit_bound && n.bitfields.size()==2 &&
            n.bitfields[0].position==2 && n.bitfields[0].width==4 &&
            n.bitfields[1].holder==Kind::UInt16 && n.bitfields[1].name=="large");
        WireAssignment result;
        check(WireAssignability::compare(schema,schema,budget,result)==Status::Ok &&
            result.verdict==WireAssignmentVerdict::Indeterminate);
    }
    const w::CompleteArrayType array{0,{2,256},{},6,{aid}};
    fixture(array,"3f000000f2610000370000000000000015000000020000000200000000010000000000000100000000000000130000000600f2da50296609906a172b59297a27bf0000","c86bc0077411567e8991f07ae877",deps);
    const w::CompleteMapType map{0,17,{},1,{Kind::UInt32},6,{aid}};
    fixture(map,"33000000f2620000050000001100000000000000050000000100070000000000130000000600f2da50296609906a172b59297a27bf0000","1068ef555e4f64a6d966711ce6de",deps);
    const w::CompleteSequenceType named_sequence{0,7,w::CompleteTypeDetail{"M::Sequence"},1,integer};
    const w::CompleteArrayType named_array{0,{2,3},{"M::Array"},1,integer};
    const w::CompleteMapType named_map{0,7,w::CompleteTypeDetail{"M::Map"},1,{Kind::UInt32},1,integer};
    named_collection_fixture(named_sequence,"29000000f26000001800000007000000010000000c0000004d3a3a53657175656e636500050000000100040000","203190e91feacb710b4670ca40c1");
    named_collection_fixture(named_array,"39000000f261000031000000000000001d00000002000000020000000300000000000000090000004d3a3a417272617900000000050000000100040000","3fcf7a7bb25410400beb208e7271");
    named_collection_fixture(named_map,"31000000f2620000130000000700000001000000070000004d3a3a4d61700000050000000100070000000000050000000100040000","e05cdae420f51073f9ba72eb378b");
    auto invalid_named=named_sequence;invalid_named.detail->type_name="";
    rejects<std::invalid_argument>([&]{(void)X::encode_wire_object(invalid_named);});
    invalid_named.detail->type_name=std::string(257,'x');
    rejects<std::invalid_argument>([&]{(void)X::encode_wire_object(invalid_named);});
    invalid_named.detail.reset();invalid_named.ann_custom.push_back({w::CompleteHash{}, {}});
    rejects<std::invalid_argument>([&]{(void)X::encode_wire_object(invalid_named);});
    rejects<std::invalid_argument>([&]{(void)dds::xtypes::detail::CompleteObjectImport::import(invalid_named,{},limits);});
    const auto seqbytes=X::encode_object(sequence,limits,deps);
    const w::CompleteDependencies collection_deps{{aid.bytes,alias},{seqid.bytes,sequence}};
    const w::CompleteStructType collection_parent{1,{"M::Collections"},{Kind::None},{{1,1,{seqid},"items"}}};
    const auto parent_bytes=X::encode_object(collection_parent,limits,collection_deps);
    check(X::encode_object(X::decode_object({w::equivalence_hash_bytes(range(parent_bytes))},range(parent_bytes),limits,collection_deps),limits,collection_deps)==parent_bytes);
    rejects<std::invalid_argument>([&]{(void)X::decode_object(seqid,range(seqbytes),limits);});
    auto bad_sequence=sequence;bad_sequence.detail=w::CompleteTypeDetail{"M::Named"};
    rejects<std::invalid_argument>([&]{(void)X::encode_object(bad_sequence,limits,deps);});
    bad_sequence=sequence;bad_sequence.has_element_annotations=true;
    rejects<std::invalid_argument>([&]{(void)X::encode_object(bad_sequence,limits,deps);});
    bad_sequence=sequence;bad_sequence.element_flags=0;
    rejects<std::invalid_argument>([&]{(void)X::encode_object(bad_sequence,limits,deps);});
    auto bad_array=array;bad_array.dimensions={2,0};
    rejects<std::invalid_argument>([&]{(void)X::encode_object(bad_array,limits,deps);});
    bad_array=array;bad_array.dimensions.assign(33,1);
    rejects<std::invalid_argument>([&]{(void)X::encode_object(bad_array,limits,deps);});
    bad_array=array;bad_array.detail.type_name="M::Named";
    rejects<std::invalid_argument>([&]{(void)X::encode_object(bad_array,limits,deps);});
    auto bad_map=map;bad_map.key_flags=0x80;
    rejects<std::invalid_argument>([&]{(void)X::encode_object(bad_map,limits,deps);});
    auto mutated_collection=std::string(range(seqbytes));mutated_collection[16]=1;
    rejects<std::invalid_argument>([&]{(void)X::decode_object({w::equivalence_hash_bytes(mutated_collection)},mutated_collection,limits,deps);});
    mutated_collection=std::string(range(seqbytes));mutated_collection[17]=1;
    rejects<std::invalid_argument>([&]{(void)X::decode_object({w::equivalence_hash_bytes(mutated_collection)},mutated_collection,limits,deps);});
    const w::EnumeratedProjection order{dds::xtypes::detail::Extensibility::Appendable,{1,0}};
    const w::CompleteEnumeratedType enumeration{0,8,{"M::Enum"},{{-3,0,"Negative"},{8,0x40,"First"}},order};
    witnessed_fixture(enumeration,"5c000000f24000001000000008000000080000004d3a3a456e756d0040000000020000001b00000006000000fdffffff00000000090000004e656761746976650000000018000000060000000800000040000000060000004669727374000000","5b6b6c31ae2a25bdbad709e9f1a1");
    const w::CompleteBitmaskType mask{0,64,{"M::Mask"},{{1,0,"Low"},{63,0,"High"}},order};
    witnessed_fixture(mask,"4f000000f241000047000000000000001000000040000000080000004d3a3a4d61736b002b000000020000000e00000001000000040000004c6f7700000000000f0000003f0000000500000048696768000000","835a17e34cc7826fcac1f422524b");
    // Shape-only graph에서도 잘못된 flag 위치나 enum은 발행하지 않는다.
    {
        using namespace dds::xtypes::detail;
        OperationBudget budget({5000,5000,32,65536});
        WireSchemaNode leaf;leaf.kind=Kind::Int32;
        WireSchemaNode seq;seq.kind=Kind::Sequence;seq.element=0;seq.bound=8;
        WireSchema schema;
        check(WireSchema::validate_graph({leaf,seq},1,budget,schema)==Status::Ok);
        const auto old=schema;
        seq.element_flags.try_construct=static_cast<TryConstruct>(99);
        check(WireSchema::validate_graph({leaf,seq},1,budget,schema)==Status::Malformed && schema.same_snapshot(old));
        seq.element_flags.try_construct.reset();seq.key_flags.external=false;
        check(WireSchema::validate_graph({leaf,seq},1,budget,schema)==Status::Malformed && schema.same_snapshot(old));
        // DCR-622: external은 저장 방식만 바꾸며 wire의 원소 타입은 유지한다.
        seq.key_flags.external.reset();seq.element_flags.external=true;
        WireSchema external;
        check(WireSchema::validate_graph({leaf,seq},1,budget,external)==Status::Ok);
        WireAssignment external_result;
        check(WireAssignability::compare(external,old,budget,external_result)==Status::Ok &&
              external_result.verdict==WireAssignmentVerdict::Assignable);
        auto different_leaf=leaf;different_leaf.kind=Kind::Boolean;
        WireSchema incompatible;
        check(WireSchema::validate_graph({different_leaf,seq},1,budget,incompatible)==Status::Ok);
        check(WireAssignability::compare(external,incompatible,budget,external_result)==Status::Ok &&
              external_result.verdict==WireAssignmentVerdict::NotAssignable);
        // 순환 shape-only collection은 재방문을 동등성으로 승격하지 않는다.
        WireSchemaNode cycle;cycle.kind=Kind::Sequence;cycle.element=0;cycle.bound=8;
        WireSchema recursive;
        check(WireSchema::validate_graph({cycle},0,budget,recursive)==Status::Ok);
        WireAssignment comparison;
        check(WireAssignability::compare(recursive,recursive,budget,comparison)==Status::Ok &&
              comparison.verdict==WireAssignmentVerdict::Indeterminate);
        leaf.discriminator_key=true;
        check(WireSchema::validate_graph({leaf},0,budget,schema)==Status::Malformed && schema.same_snapshot(old));
    }
    // APPENDABLE enum key는 writer의 전체 literal domain을 보존해야 한다.
    {
        using namespace dds::xtypes::detail;
        const auto make=[&](bool extra){
            TypeArenaBuilder builder({{4,8},10000});
            const auto en=builder.reserve_node(),root=builder.reserve_node();
            EnumSpec e{"M::KeyEnum",8,Extensibility::Appendable,{{"A",0}}};
            if(extra)e.literals.push_back({"B",1});
            builder.define_node(en,std::move(e));
            builder.define_node(root,StructSpec{"M::EnumKey",AggregateExt::Final,{},{{1,"key",en,true,false,true}}});
            return TypeRef(builder.freeze(),root);
        };
        OperationBudget budget({50000,5000,32,65536});
        WireSchema narrow,wide;
        check(NativeSchema::from_type(make(false),budget,narrow)==Status::Ok);
        check(NativeSchema::from_type(make(true),budget,wide)==Status::Ok);
        WireAssignment result;
        check(WireAssignability::compare(wide,narrow,budget,result)==Status::Ok &&
              result.verdict==WireAssignmentVerdict::Assignable);
        check(WireAssignability::compare(narrow,wide,budget,result)==Status::Ok &&
              result.verdict==WireAssignmentVerdict::NotAssignable);
    }
    // Native enum/bitmask projection은 선언 기본값과 wire 정규 순서를 분리한다.
    {
        using namespace dds::xtypes::detail;
        const auto eb=X::encode_wire_object(enumeration),bb=X::encode_wire_object(mask);
        const auto er=X::verify_projected_type_ref(X::canonical_hash(enumeration),range(eb),enumeration,limits);
        const auto br=X::verify_projected_type_ref(X::canonical_hash(mask),range(bb),mask,limits);
        OperationBudget budget({50000,5000,32,65536});
        WireSchema es,bs;
        check(NativeSchema::from_type(er,budget,es)==Status::Ok);
        check(NativeSchema::from_type(br,budget,bs)==Status::Ok);
        const auto& en=es.nodes()->at(es.root());
        check(en.enumerated_ext && en.enum_default_value==8 && en.enumerated.front().value==-3);
        WireAssignment result;
        check(WireAssignability::compare(es,es,budget,result)==Status::Ok &&
              result.verdict==WireAssignmentVerdict::Assignable);
        check(WireAssignability::compare(bs,bs,budget,result)==Status::Ok &&
              result.verdict==WireAssignmentVerdict::Assignable);
    }
    const w::CompleteBitsetType bitset{0,{"M::Bits"},{{2,0,4,Kind::UInt8,"Small"},{16,0,8,Kind::UInt16,"Large"}},32};
    witnessed_fixture(bitset,"58000000f253000050000000000000001000000000000000080000004d3a3a426974730034000000020000001400000002000000040d000006000000536d616c6c000000140000001000000008060000060000004c61726765000000","826899a7e681c5938d73de712f69");
    {
        using namespace dds::xtypes::detail;
        TypeArenaBuilder builder({{4,8},10000});
        const auto base=builder.reserve_node(),derived=builder.reserve_node();
        builder.define_node(base,BitsetSpec{"M::BaseBits",16,{{"low",2,4,Kind::UInt8}}});
        builder.define_node(derived,BitsetSpec{"M::DerivedBits",16,{{"high",1,4,Kind::UInt8}},base});
        OperationBudget budget({50000,5000,32,65536});
        WireSchema schema;
        check(NativeSchema::from_type(TypeRef(builder.freeze(),derived),budget,schema)==Status::Ok);
        const auto& node=schema.nodes()->at(schema.root());
        check(node.bitset_extent==32u && node.bitfields.size()==2 &&
              node.bitfields[0].position==2 && node.bitfields[1].position==17);
        WireAssignment assignment;
        check(WireAssignability::compare(schema,schema,budget,assignment)==Status::Ok &&
              assignment.verdict==WireAssignmentVerdict::Indeterminate);
        TypeArenaBuilder native({{1,2},10000});
        const auto bits=native.reserve_node();
        native.define_node(bits,BitsetSpec{"Flags",1,{{"flag",0,1,Kind::Boolean}}});
        const auto* retained_nodes=schema.nodes();
        check(NativeSchema::from_type(TypeRef(native.freeze(),bits),budget,schema)==Status::Unsupported);
        check(schema.nodes()==retained_nodes && schema.nodes()->at(schema.root()).bitset_extent==32u);
    }
    const w::CompleteAnnotationType annotation{0,{"M::Note"},{{0,integer,"count",Kind::Int32,std::int64_t{3},true},
        {0,integer,"level",Kind::Int32,std::int64_t{-8},true}},std::vector<std::size_t>{1,0}};
    witnessed_fixture(annotation,"4c000000f25000000c000000080000004d3a3a4e6f7465003400000002000000140000000000040006000000636f756e74000400030000001400000000000400060000006c6576656c000400f8ffffff","6c674da01afeda2057407592b359");
    // Annex B applied annotation fixtures, independent Python bytes and MD5.
    namespace d=dds::xtypes::detail;
    w::CompleteAliasType measure{{"M::Measure"},integer};
    measure.detail.ann_builtin=w::AppliedBuiltinTypeAnnotations{w::AppliedVerbatimAnnotation{"BEFORE_DECLARATION","cpp","text"}};
    measure.related_ann_builtin=w::AppliedBuiltinMemberAnnotations{std::string("m"),
        w::BuiltinNumericValue{Kind::Int32,std::int64_t{-2}},w::BuiltinNumericValue{Kind::Int32,std::int64_t{5}}};
    const auto measure_id=fixture(measure,"76000000f230000047000000010000002d00000001000000130000004245464f52455f4445434c41524154494f4e000004000000637070000500000074657874000000000b0000004d3a3a4d656173757265000022000000000004011900000001000000020000006d000104feffffff01040000050000000000","b2b0d0bafa5125f6a2a1507fed3d");
    const auto measure_bytes=X::encode_object(measure,limits);
    const auto measure_ref=X::decode_type_ref(measure_id,range(measure_bytes),limits);
    const auto measure_site=d::AnnotationSite{measure_ref.node(),d::AnnotationSiteKind::Type};
    const auto* measure_text=measure_ref.metadata()->parts().builtin->text_at(measure_site);
    check(measure_text && measure_text->unit()==std::optional<std::string>{"m"} && measure_text->verbatim()[0].text=="text");
    check(measure_ref.metadata()->parts().ranges->declared_alias(measure_ref.node())!=nullptr);
    const auto note_bytes=X::encode_object(annotation,limits);
    const w::CompleteHash note_id{w::equivalence_hash_bytes(range(note_bytes))};
    const w::CompleteDependencies note_deps{{note_id.bytes,annotation}};
    const w::AppliedAnnotation note{note_id,std::vector<w::AppliedAnnotationParameter>{
        {d::name_hash_bytes("count"),Kind::Int32,std::int64_t{42}}}};
    auto annotated_named=named_sequence;
    annotated_named.ann_custom={note};
    annotated_named.detail->ann_builtin=measure.detail.ann_builtin;
    const auto named_bytes=X::encode_wire_object(annotated_named);
    const w::CompleteHash named_id{w::equivalence_hash_bytes(range(named_bytes))};
    const auto decoded_named=std::get<w::CompleteSequenceType>(X::decode_wire_object(named_id,range(named_bytes)));
    check(decoded_named.detail && decoded_named.detail->type_name=="M::Sequence" &&
          decoded_named.detail->ann_builtin->verbatim->text=="text" &&
          decoded_named.ann_custom.size()==1 && decoded_named.ann_custom.front().annotation_typeid.bytes==note_id.bytes);
    check(X::encode_wire_object(decoded_named)==named_bytes);
    rejects<std::invalid_argument>([&]{(void)X::decode_type_ref(named_id,range(named_bytes),limits,note_deps);});
    w::CompleteStructType applied{1,{"M::Applied"},{Kind::None},{{1,1,integer,"x"}},{note}};
    applied.members[0].ann_custom={{note_id,{}}};
    const auto applied_id=fixture(applied,"88000000f25101004700000000000100300000000100000028000000f26c674da01afeda2057407592b3590114000000010000000c000000e2942a04040000002a0000000b0000004d3a3a4170706c696564000034000000010000002c00000001000000010004000200000078000001180000000100000010000000f26c674da01afeda2057407592b35900","65c4ec3265339637c4e05dfb95dc",note_deps);
    const auto applied_bytes=X::encode_object(applied,limits,note_deps);
    const auto applied_ref=X::decode_type_ref(applied_id,range(applied_bytes),limits,note_deps);
    const auto& root_notes=applied_ref.custom_annotations({applied_ref.node(),d::AnnotationSiteKind::Type});
    const auto& member_notes=applied_ref.custom_annotations({applied_ref.node(),d::AnnotationSiteKind::StructMember});
    check(root_notes.size()==1 && member_notes.size()==1 && root_notes[0].decoded_origin && member_notes[0].decoded_origin);
    check(std::get<std::int64_t>(root_notes[0].values[1])==42 && !member_notes[0].decoded_origin->parameter_indices);
    rejects<std::invalid_argument>([&]{(void)X::decode_object(applied_id,range(applied_bytes),limits);});
    // CompleteHash가 일치해도 annotation edge가 alias 객체를 가리키면 evidence로 승격하지 않는다.
    {
        auto wrong_role=applied;
        wrong_role.ann_custom={{aid,{}}};wrong_role.members[0].ann_custom.clear();
        const auto bytes=X::encode_wire_object(wrong_role);
        const w::CompleteHash id{w::equivalence_hash_bytes(range(bytes))};
        (void)X::decode_wire_object(id,range(bytes));
        const w::CompleteDependencies alias_only{{aid.bytes,alias}};
        rejects<std::invalid_argument>([&]{(void)X::decode_ordinary_evidence(id,range(bytes),alias_only);});
        const auto evidence=X::decode_ordinary_evidence(applied_id,range(applied_bytes),note_deps);
        check(evidence.dependencies().size()==1 && evidence.dependencies().front().id.bytes==note_id.bytes);
    }
    // 실제 의미 확인을 거친 type-level verbatim만 wire schema에서 제외한다.
    {
        auto documented=applied;
        documented.ann_custom.clear();
        for(auto& field:documented.members)field.ann_custom.clear();
        documented.detail.ann_builtin=w::AppliedBuiltinTypeAnnotations{
            w::AppliedVerbatimAnnotation{"BEFORE_DECLARATION","cpp","layout-neutral text"}};
        const auto documented_bytes=X::encode_wire_object(documented);
        const auto documented_id=X::canonical_hash(documented);
        const auto min_object=w::MinimalProjection::project(documented,{});
        const auto min_bytes=w::MinimalXcdr2Wire::encode_object(min_object);
        const w::MinimalHash min_id{w::equivalence_hash_bytes(range(min_bytes))};
        const auto complete=w::CompleteXcdr2Wire::decode_ordinary_evidence(documented_id,range(documented_bytes));
        const auto minimal=w::MinimalXcdr2Wire::decode_ordinary_evidence(min_id,range(min_bytes));
        d::OperationBudget work({500000,10000,64,2000000});
        std::optional<w::OrdinaryTypeInformation> info;
        check(w::OrdinaryTypeInformation::describe_closure(complete,minimal,{}, {}, {},4096,10000,work,info)==d::Status::Ok);
        check(info && !info->annotation_semantics_verified());
        const auto ad_bytes=w::TypeInformationWire::encode(*info);
        const auto ad=w::TypeInformationWire::decode(range(ad_bytes));
        d::TypeLookupStore store(2,documented_bytes.size()+min_bytes.size(),2,45,
            {{},[](const void*) noexcept{return std::uint64_t{1};}});
        d::LookupDeadline deadline;
        check(store.deadline_after(10,deadline)==d::Status::Ok);
        check(store.insert(w::CompleteXcdr2Wire::decode_ordinary_evidence(documented_id,range(documented_bytes))
            .take_lookup_object(),work)==d::Status::Ok);
        check(store.insert(w::MinimalXcdr2Wire::decode_ordinary_evidence(min_id,range(min_bytes))
            .take_lookup_object(),work)==d::Status::Ok);
        std::optional<w::OrdinaryRemoteSchema> remote;
        check(w::OrdinaryRemoteSchema::resolve(store,deadline,*info,4096,10000,work,remote)==d::Status::Unsupported && !remote);
        check(w::OrdinaryRemoteSchema::resolve_advertised_with_annotations(store,deadline,ad,{}, {},limits,4096,10000,
            work,remote)==d::Status::Ok && remote);
        const auto advertisedSchema=remote->schema();
        check(advertisedSchema.nodes()->at(advertisedSchema.root()).members.size()==1);
    }
    // Complete-only annotation 의존성과 Minimal data closure는 별도 count를 가진다.
    {
        const auto complete_evidence=X::decode_ordinary_evidence(applied_id,range(applied_bytes),note_deps);
        const auto projected=w::MinimalProjection::project(applied,{});
        const auto minimal_bytes=w::MinimalXcdr2Wire::encode_object(projected);
        const w::MinimalHash minimal_id{w::equivalence_hash_bytes(range(minimal_bytes))};
        const auto minimal_evidence=w::MinimalXcdr2Wire::decode_ordinary_evidence(minimal_id,range(minimal_bytes));
        d::OperationBudget annotation_budget({1000000,10000,64,10000000});
        std::optional<w::OrdinaryTypeInformation> info;
        check(w::OrdinaryTypeInformation::describe_closure(complete_evidence,minimal_evidence,
            note_deps,{}, {},4096,10000,annotation_budget,info)==d::Status::InsufficientInformation && !info);
        check(w::OrdinaryTypeInformation::describe_closure_with_annotations(complete_evidence,minimal_evidence,
            note_deps,{}, {},limits,4096,10000,annotation_budget,info)==d::Status::Ok);
        check(info && info->complete().dependent_typeid_count==1 && info->minimal().dependent_typeid_count==0);
        check(info->annotation_only_dependencies().size()==1 &&
              info->annotation_only_dependencies().front().bytes==note_id.bytes);
        const auto announcement_bytes=w::TypeInformationWire::encode(*info);
        const auto announcement=w::TypeInformationWire::decode(range(announcement_bytes));
        d::TypeLookupStore store(3,applied_bytes.size()+note_bytes.size()+minimal_bytes.size(),3,44,
            {{},[](const void*) noexcept{return std::uint64_t{1};}});
        d::LookupDeadline deadline;check(store.deadline_after(10,deadline)==d::Status::Ok);
        check(store.insert(X::decode_ordinary_evidence(applied_id,range(applied_bytes),note_deps)
            .take_lookup_object(),annotation_budget)==d::Status::Ok);
        check(store.insert(w::MinimalXcdr2Wire::decode_ordinary_evidence(minimal_id,range(minimal_bytes))
            .take_lookup_object(),annotation_budget)==d::Status::Ok);
        std::optional<w::OrdinaryRemoteSchema> remote;
        check(w::OrdinaryRemoteSchema::resolve_advertised_with_annotations(store,deadline,announcement,{}, {note_id},
            limits,4096,10000,annotation_budget,remote)==d::Status::NotFound && !remote);
        check(store.insert(X::decode_ordinary_evidence(note_id,range(note_bytes))
            .take_lookup_object(),annotation_budget)==d::Status::Ok);
        check(w::OrdinaryRemoteSchema::resolve_advertised_with_annotations(store,deadline,announcement,{}, {note_id},
            limits,4096,10000,annotation_budget,remote)==d::Status::Ok && remote);
        // Resolving the same advertisement again owns a fresh snapshot.
        // Both validated roots and the single annotation dependency are sufficient.
        {
            const auto original=remote->schema();
            d::OperationBudget empty({0,0,0,0});
            check(w::OrdinaryRemoteSchema::resolve_advertised_with_annotations(store,deadline,announcement,{}, {note_id},
                limits,4096,10000,empty,remote)==d::Status::BudgetExceeded && remote);
            const auto retained=remote->schema();
            check(retained.nodes()==original.nodes());
            for(unsigned i=0;i<3;++i){
                d::OperationBudget repeated({10000000,1000000,64,64*1024*1024});
                check(w::OrdinaryRemoteSchema::resolve_advertised_with_annotations(store,deadline,announcement,{}, {note_id},
                    limits,4096,10000,repeated,remote)==d::Status::Ok && remote);
                const auto current_schema=remote->schema();
                check(current_schema.nodes()->at(current_schema.root()).members.size()==1);
            }
        }
        const auto remote_schema=remote->schema();
        check(remote_schema.nodes()->at(remote_schema.root()).members.size()==1);
        d::TypeConsistencyPolicy policy;policy.kind=d::TypeConsistencyKind::DisallowCoercion;
        d::TypeConsistencyVerdict verdict=d::TypeConsistencyVerdict::Indeterminate;
        check(remote->assess_remote_writer(*remote,policy,annotation_budget,verdict)==d::Status::Ok &&
              verdict==d::TypeConsistencyVerdict::Equivalent);
        check(w::OrdinaryRemoteSchema::resolve_advertised_with_annotations(store,deadline,announcement,{}, {note_id,note_id},
            limits,4096,10000,annotation_budget,remote)==d::Status::InsufficientInformation &&
              remote->schema().same_snapshot(remote_schema));
        // Annotation parameter의 별도 alias가 data graph에 없으면 양쪽 count가 다르다.
        auto aliased_note=annotation;aliased_note.parameters[0].type={aid};
        const auto aliased_note_bytes=X::encode_wire_object(aliased_note);
        const w::CompleteHash aliased_note_id{w::equivalence_hash_bytes(range(aliased_note_bytes))};
        const w::CompleteDependencies alias_annotation_deps{{aid.bytes,alias},{aliased_note_id.bytes,aliased_note}};
        auto alias_applied=applied;
        alias_applied.ann_custom.front().annotation_typeid=aliased_note_id;
        alias_applied.members.front().ann_custom.front().annotation_typeid=aliased_note_id;
        const auto alias_applied_bytes=X::encode_wire_object(alias_applied);
        const w::CompleteHash alias_applied_id{w::equivalence_hash_bytes(range(alias_applied_bytes))};
        const auto alias_applied_evidence=X::decode_ordinary_evidence(alias_applied_id,range(alias_applied_bytes),alias_annotation_deps);
        std::optional<w::OrdinaryTypeInformation> alias_info;
        check(w::OrdinaryTypeInformation::describe_closure_with_annotations(alias_applied_evidence,minimal_evidence,
            alias_annotation_deps,{}, {},limits,4096,10000,annotation_budget,alias_info)==d::Status::Ok);
        check(alias_info && alias_info->annotation_only_dependencies().size()==2);
        const auto& dependencies=alias_info->annotation_only_dependencies();
        check(dependencies[0].bytes!=dependencies[1].bytes &&
              (dependencies[0].bytes==aliased_note_id.bytes || dependencies[1].bytes==aliased_note_id.bytes));
        auto invalid=applied;invalid.ann_custom[0].param_seq->front().paramname_hash={};
        const auto bytes=X::encode_wire_object(invalid);
        const w::CompleteHash id{w::equivalence_hash_bytes(range(bytes))};
        const auto malformed=X::decode_ordinary_evidence(id,range(bytes),note_deps);
        check(w::OrdinaryTypeInformation::describe_closure_with_annotations(malformed,minimal_evidence,
            note_deps,{}, {},limits,4096,10000,annotation_budget,info)==d::Status::InsufficientInformation);
        check(info && info->complete().id.bytes==applied_id.bytes);
    }
    auto corrupt=applied;corrupt.ann_custom[0].param_seq->front().paramname_hash={};
    rejects<std::invalid_argument>([&]{(void)X::encode_object(corrupt,limits,note_deps);});
    corrupt=applied;corrupt.ann_custom[0].param_seq->push_back(corrupt.ann_custom[0].param_seq->front());
    rejects<std::invalid_argument>([&]{(void)X::encode_wire_object(corrupt);});
    corrupt=applied;corrupt.ann_custom[0].param_seq->front().value_kind=Kind::Int8;
    rejects<std::invalid_argument>([&]{(void)X::encode_wire_object(corrupt);});
    auto wrong_annotation=note_deps;std::get<w::CompleteAnnotationType>(wrong_annotation.begin()->second).detail.type_name="M::Other";
    rejects<std::invalid_argument>([&]{(void)X::decode_object(applied_id,range(applied_bytes),limits,wrong_annotation);});
    auto empty=applied;empty.members[0].ann_custom[0].param_seq.emplace();
    const auto empty_bytes=X::encode_object(empty,limits,note_deps);
    check(empty_bytes!=applied_bytes);
    const auto empty_decoded=std::get<w::CompleteStructType>(X::decode_object({w::equivalence_hash_bytes(range(empty_bytes))},range(empty_bytes),limits,note_deps));
    check(empty_decoded.members[0].ann_custom[0].param_seq && empty_decoded.members[0].ann_custom[0].param_seq->empty());
    auto bad_measure=measure;bad_measure.related_ann_builtin->unit=std::string(1,static_cast<char>(0xff));
    rejects<std::length_error>([&]{(void)X::encode_wire_object(bad_measure);});
    bad_measure=measure;bad_measure.detail.ann_builtin->verbatim->language=std::string(33,'a');
    rejects<std::length_error>([&]{(void)X::encode_wire_object(bad_measure);});
    // Every modeled annotation site shares the codec, and decoded semantic
    // types continue to require explicit missing declaration witnesses.
    auto annotated_union=u;annotated_union.discriminator_ann_builtin=measure.detail.ann_builtin;
    annotated_union.members[0].ann_builtin=w::AppliedBuiltinMemberAnnotations{std::string("s")};
    annotated_union.ann_custom={note};annotated_union.discriminator_ann_custom={note};
    auto annotated_alias=alias;annotated_alias.ann_custom={note};annotated_alias.related_ann_custom={note};
    auto annotated_seq=sequence;annotated_seq.element_ann_custom={note};annotated_seq.element_ann_builtin=measure.related_ann_builtin;
    auto annotated_arr=array;annotated_arr.ann_custom={note};annotated_arr.element_ann_custom={note};
    auto annotated_map=map;annotated_map.key_ann_custom={note};annotated_map.element_ann_custom={note};
    annotated_map.key_ann_builtin=w::AppliedBuiltinMemberAnnotations{std::string("")};
    auto annotated_enum=enumeration;annotated_enum.ann_custom={note};annotated_enum.literals[0].ann_custom={note};
    auto annotated_mask=mask;annotated_mask.bits[0].ann_custom={note};
    auto annotated_bitset=bitset;annotated_bitset.fields[1].ann_custom={note};
    auto all_deps=note_deps;all_deps.insert(deps.begin(),deps.end());
    const auto verify_sites=[&](const w::CompleteTypeObject& v,bool needs_witness) {
        const auto bytes=X::encode_object(v,limits,all_deps);
        const w::CompleteHash id{w::equivalence_hash_bytes(range(bytes))};
        const auto decoded=X::decode_wire_object(id,range(bytes));check(X::encode_wire_object(decoded)==bytes);
        if (needs_witness) check(bool(X::verify_projected_type_ref(id,range(bytes),v,limits,all_deps)));
        else check(bool(X::decode_type_ref(id,range(bytes),limits,all_deps)));
    };
    for (const w::CompleteTypeObject& v:{w::CompleteTypeObject{annotated_union},w::CompleteTypeObject{annotated_alias},
        w::CompleteTypeObject{annotated_seq},w::CompleteTypeObject{annotated_arr},w::CompleteTypeObject{annotated_map}}) verify_sites(v,false);
    for (const w::CompleteTypeObject& v:{w::CompleteTypeObject{annotated_enum},w::CompleteTypeObject{annotated_mask},
        w::CompleteTypeObject{annotated_bitset}}) verify_sites(v,true);
    auto invalid_enum=enumeration;std::swap(invalid_enum.literals[0],invalid_enum.literals[1]);
    rejects<std::invalid_argument>([&]{(void)X::encode_wire_object(invalid_enum);});
    auto invalid_mask=mask;invalid_mask.bits[1].position=64;
    rejects<std::invalid_argument>([&]{(void)X::encode_wire_object(invalid_mask);});
    auto invalid_bitset=bitset;invalid_bitset.fields[1].position=4;
    rejects<std::invalid_argument>([&]{(void)X::encode_wire_object(invalid_bitset);});
    auto invalid_annotation=annotation;invalid_annotation.parameters[0].default_value=std::int64_t{1}<<40;
    rejects<std::invalid_argument>([&]{(void)X::encode_wire_object(invalid_annotation);});
    const auto enum_bytes=X::encode_wire_object(enumeration);
    const w::CompleteHash enum_id{w::equivalence_hash_bytes(range(enum_bytes))};
    {
        namespace d=dds::xtypes::detail;
        d::IdentityPolicy policy;policy.profile.idl_edition=d::TypeObjectIdlEdition::PdfAnnexB13;
        d::ParsedTypeObjectSet input;
        input.graph.records.push_back({{enum_id},w::CompleteTypeObject{enumeration},enum_bytes});
        input.graph.roots.push_back({enum_id});
        d::OperationBudget work({100000,100000,64,1024*1024});
        d::VerifiedTypeEvidence evidence;
        check(d::verify_closure(input,policy,work,evidence)==d::Status::Ok);
        // Supplied projection witness was not authenticated by the bytes.
        const auto& decoded=std::get<w::CompleteTypeObject>(evidence.graph()->records[0].object);
        check(!std::get<w::CompleteEnumeratedType>(decoded).projection);
        auto published=X::decode_type_ref(aid,range(wire_alias),limits);
        const auto saved=published;
        check(d::import_complete(evidence,{enum_id},work,published)==d::Status::InsufficientInformation);
        check(published.same_snapshot(saved));
    }
    invalid_enum=enumeration;invalid_enum.projection->declaration_order={0,0};
    rejects<std::invalid_argument>([&]{(void)X::verify_projected_type_ref(enum_id,range(enum_bytes),invalid_enum,limits);});
    invalid_enum=enumeration;invalid_enum.literals[0].name="Different";
    rejects<std::invalid_argument>([&]{(void)X::verify_projected_type_ref(enum_id,range(enum_bytes),invalid_enum,limits);});
    id_fixture(integer,"04");
    id_fixture({w::StringIdentifier{0x71,256}},"7100000000010000");
    id_fixture({aid},"f2da50296609906a172b59297a27bf");
    id_fixture({w::CompleteComponentMemberId{aid,2,1}},"b000000018000000f2da50296609906a172b59297a27bf000200000001000000");
    id_fixture({w::TypeIdentifier::PlainCollection{0x80,0xf3,1,0,{8},{integer}}},"80f301000804");
    id_fixture({w::TypeIdentifier::PlainCollection{0xa0,0xf2,1,1,{8},{{aid},integer}}},"a0f2010008f2da50296609906a172b59297a27bf010004");
    id_fixture({w::StringIdentifier{0x70,255}},"70ff");
    id_fixture({w::StringIdentifier{0x72,0}},"7200");
    id_fixture({w::StringIdentifier{0x73,256}},"7300000000010000");
    id_fixture({w::TypeIdentifier::PlainCollection{0x81,0xf3,1,0,{256},{integer}}},"81f301000001000004");
    id_fixture({w::TypeIdentifier::PlainCollection{0x90,0xf3,1,0,{2,3},{integer}}},"90f3010002000000020304");
    id_fixture({w::TypeIdentifier::PlainCollection{0x91,0xf3,1,0,{256,3},{integer}}},"91f3010002000000000100000300000004");
    id_fixture({w::TypeIdentifier::PlainCollection{0xa1,0xf3,1,1,{256},{integer,integer}}},"a1f30100000100000400010004");
    rejects<std::invalid_argument>([&]{(void)X::decode_identifier(wire("7101000000010000"));});
    rejects<std::invalid_argument>([&]{(void)X::encode_identifier({w::StringIdentifier{0x70,256}});});
    rejects<std::invalid_argument>([&]{(void)X::encode_identifier({w::TypeIdentifier::PlainCollection{0x90,0xf3,1,0,{0},{integer}}});});
    w::TypeIdentifier deep=integer;
    for (int i=0;i<66;++i) deep={w::TypeIdentifier::PlainCollection{0x80,0xf3,1,0,{1},{std::move(deep)}}};
    rejects<std::length_error>([&]{(void)X::encode_identifier(deep);});
    rejects<std::invalid_argument>([&]{(void)X::encode_identifier({w::MinimalHash{aid.bytes}});});
    rejects<std::invalid_argument>([&]{(void)X::decode_identifier(wire("f1da50296609906a172b59297a27bf"));});
    rejects<std::invalid_argument>([&]{(void)X::decode_identifier(wire("b000000018000000f1da50296609906a172b59297a27bf000200000001000000"));});
    rejects<std::invalid_argument>([&]{(void)X::encode_identifier({w::CompleteComponentMemberId{aid,2,0}});});
    rejects<std::invalid_argument>([&]{(void)X::encode_identifier({w::TypeIdentifier::PlainCollection{0x80,0xf2,1,0,{8},{integer}}});});
    rejects<std::invalid_argument>([&]{(void)X::encode_identifier({w::TypeIdentifier::PlainCollection{0x80,0xf3,1,0,{8},{}}});});
    rejects<std::length_error>([&]{(void)X::encode_identifier(integer,100,0);});
    rejects<std::length_error>([&]{(void)X::decode_identifier(wire("04"),100,0);});
    const auto sbytes=X::encode_object(structure,limits,deps);
    rejects<std::invalid_argument>([&]{(void)X::decode_object(sid,range(sbytes),limits);});
    auto forged=alias;forged.detail.type_name="M::B";
    rejects<std::invalid_argument>([&]{(void)X::decode_object(sid,range(sbytes),limits,{{aid.bytes,forged}});});
    rejects<std::length_error>([&]{(void)X::decode_object(sid,range(sbytes),limits,deps,sbytes.size());});
    auto annotated=alias;annotated.has_body_annotations=true;
    rejects<std::invalid_argument>([&]{(void)X::encode_object(annotated,limits);});
    auto unsorted=u;unsorted.members.front().labels={3,-2};
    rejects<std::invalid_argument>([&]{(void)X::encode_object(unsorted,limits);});
    auto invalid=structure;invalid.members[0].type={w::CompleteComponentMemberId{aid,2,1}};
    rejects<std::invalid_argument>([&]{(void)X::encode_object(invalid,limits,deps);});
    auto abytes=X::encode_object(alias,limits);
    auto mutated=std::string(range(abytes));mutated[12]=1;
    rejects<std::invalid_argument>([&]{(void)X::decode_object({w::equivalence_hash_bytes(mutated)},mutated,limits);});
    mutated=std::string(range(abytes));mutated[14]=1;
    rejects<std::invalid_argument>([&]{(void)X::decode_object({w::equivalence_hash_bytes(mutated)},mutated,limits);});
    mutated=std::string(range(abytes));mutated[20]=static_cast<char>(0xff);
    rejects<std::invalid_argument>([&]{(void)X::decode_object({w::equivalence_hash_bytes(mutated)},mutated,limits);});
    check(X::encode_object(alias,limits)==abytes);
    std::cout<<"Complete identifier and ordinary alias/struct/union/collection fixtures passed\n";
}
