// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "ModernDynamicCodec.hpp"
#include "TraditionalDynamicCodec.hpp"
#include <dds/core/xtypes/PrimitiveTypes.hpp>
#include <dds/core/xtypes/CollectionTypes.hpp>
#include <dds/core/xtypes/StructType.hpp>
#include <dds/core/xtypes/UnionType.hpp>
#include <cstdlib>
#include <type_traits>

namespace n=dds::xtypes::detail;
namespace tr=dds::xtypes::traditional;
namespace mo=dds::core::xtypes;
static void check(bool v){if(!v) std::abort();}
static_assert(std::is_same_v<n::DynamicTypeSupport,n::DynamicExecutionTypeSupport>);
static_assert(std::is_base_of_v<n::TypeSupport,n::DynamicTypeSupport>);
static void data_binding_parity(){
    const auto factory=tr::DynamicTypeBuilderFactory::get_instance();
    const auto i=factory->get_primitive_type(tr::TK_INT32);
    const auto p=mo::PrimitiveType<std::int32_t>();
    tr::DynamicDataRef data;
    check(tr::DynamicData::create(factory->create_map_type(i,i,4)->build(),data)==tr::RETCODE_OK);
    mo::DynamicData map(mo::MapType(p,p,4));
    const n::MapKey key{n::Kind::Int32,std::int64_t{3}};
    const n::ValueInput input{n::Kind::Int32,std::int64_t{42}};
    check(data->insert_map_value(key,input)==tr::RETCODE_OK);
    map.insert_map_value(key,input);
    check(data->insert_map_value(key,input)==tr::RETCODE_BAD_PARAMETER);
    const auto invalid=[](auto operation){
        try{operation();}catch(const n::binding_candidate::modern::InvalidArgumentError&){return true;}
        return false;
    };
    check(invalid([&]{map.insert_map_value(key,input);}));
    const auto a=data->get_member_id_at_index(0),b=map.member_id_at_index(0);
    check(data->clear_value(a)==tr::RETCODE_OK);
    map.clear_value(b);
    check(!map.item_count() && !data->get_item_count());
    check(data->clear_value(a)==tr::RETCODE_NO_DATA);
    check(invalid([&]{map.clear_value(b);}));

    tr::TypeDescriptor u;u.kind=tr::TK_UNION;u.name="Choice";u.discriminator_type=i;
    auto builder=factory->create_type(&u);
    tr::MemberDescriptor branch;branch.name="one";branch.id=5;branch.type=i;branch.label={-4};
    check(builder->add_member(&branch)==tr::RETCODE_OK);
    check(tr::DynamicData::create(builder->build(),data)==tr::RETCODE_OK);
    mo::DynamicData choice(mo::UnionType<std::int32_t>("Choice",p,{{-4,mo::MemberType("one",p,mo::annotation::Id(5))}}));
    check(data->set_int32_value(5,17)==tr::RETCODE_OK);
    choice.value<std::int32_t>(5,17);
    std::int32_t disc=0;
    check(data->get_int32_value(disc,data->get_member_id_by_name("discriminator"))==tr::RETCODE_OK && disc==-4);
    check(choice.value<std::int32_t>("discriminator")==disc);

    auto mask=factory->create_bitmask_type(8);
    tr::MemberDescriptor flag;flag.name="flag";flag.type=factory->get_primitive_type(tr::TK_BOOLEAN);
    check(mask->add_member(&flag)==tr::RETCODE_OK);
    check(tr::DynamicData::create(mask->build(),data)==tr::RETCODE_OK);
    const auto bit=data->get_member_id_by_name("flag");
    check(data->set_boolean_value(bit,true)==tr::RETCODE_OK && data->get_item_count()==1);
    check(data->clear_value(bit)==tr::RETCODE_OK && data->get_item_count()==0);
}
int main(){
    data_binding_parity();
    n::OperationBudget budget({1000000,1000000,64,16*1024*1024});
    const n::BarePrimitiveProfile tx{dds::cdr::Endianness::BIG,65536,1024};
    const n::BarePrimitiveProfile rx{dds::cdr::Endianness::LITTLE,65536,1024};
    const n::DynamicSupportOptions options{tx,rx,{10,10,4,1024*1024}};
    const auto factory=tr::DynamicTypeBuilderFactory::get_instance();
    tr::DynamicDataRef traditional;
    check(tr::DynamicData::create(factory->get_primitive_type(tr::TK_INT32),traditional)==tr::RETCODE_OK);
    check(traditional->set_int32_value(tr::MEMBER_ID_INVALID,0x01020304)==tr::RETCODE_OK);
    n::DynamicTypeSupport classic;
    check(tr::preview_detail::DataCodecAccess::bind(traditional,options,budget,classic)==n::Status::Ok);
    n::OwnedSample unauthorized;
    check(classic.create_data(budget,unauthorized)==n::Status::Precondition && !unauthorized);
    n::DynamicTypeSupport empty;
    check(!empty && empty.get_type_name().empty());
    std::vector<std::uint8_t> wire;
    check(tr::preview_detail::DataCodecAccess::serialize(classic,traditional,budget,wire)==n::Status::Ok);
    check(wire==std::vector<std::uint8_t>({1,2,3,4}));
    const std::vector<std::uint8_t> incoming{4,3,2,1};
    check(tr::preview_detail::DataCodecAccess::deserialize(classic,{incoming.data(),incoming.size()},tx,traditional,budget)==n::Status::Unsupported);
    check(tr::preview_detail::DataCodecAccess::deserialize(classic,{incoming.data(),incoming.size()},rx,traditional,budget)==n::Status::Ok);
    std::int32_t value=0;check(traditional->get_int32_value(value,tr::MEMBER_ID_INVALID)==tr::RETCODE_OK && value==0x01020304);
    const mo::SequenceType sequence(mo::PrimitiveType<std::int32_t>(),16);
    mo::DynamicData modern(sequence);modern.resize(2);
    const auto element_type=modern.member_type(1u);
    check(element_type.effective_id()==1u && !element_type.type().is_nil());
    modern.value<std::int32_t>(0,123);modern.value<std::int32_t>(1,-456);
    auto shared=modern;shared.value<std::int32_t>(1,-7);
    n::DynamicTypeSupport support;
    check(mo::preview_detail::DataCodecAccess::bind(modern,options,budget,support)==n::Status::Ok);
    check(mo::preview_detail::DataCodecAccess::serialize(support,modern,budget,wire)==n::Status::Ok);
    check(wire.size()==12);
    auto copy=modern.clone();copy.value<std::int32_t>(0,99);
    const std::vector<std::uint8_t> sample{2,0,0,0,17,0,0,0,18,0,0,0};
    check(mo::preview_detail::DataCodecAccess::deserialize(support,{sample.data(),sample.size()},rx,modern,budget)==n::Status::Ok);
    check(shared.value<std::int32_t>(0)==17 && shared.value<std::int32_t>(1)==18);
    check(copy.value<std::int32_t>(0)==99);
    std::shared_ptr<const n::DynamicExecutionTypeSupport> common;
    n::OwnedSample retained;
    check(tr::preview_detail::DataCodecAccess::bind_execution("Classic",traditional,options,budget,common,retained)==n::Status::Ok);
    const auto copied=*common;
    check(copied.get_type_name()=="Classic");
    n::ConstSampleRef copied_borrow;
    check(copied.borrow_data(static_cast<const n::OwnedSample&>(retained),copied_borrow)==n::Status::Ok);
    check(classic.borrow_data(static_cast<const n::OwnedSample&>(retained),copied_borrow)==n::Status::Precondition);
    traditional.reset();
    check(n::to_cdr_buffer(*common,retained,budget,wire)==n::Status::Ok && wire==std::vector<std::uint8_t>({1,2,3,4}));
    check(n::to_cdr_buffer(copied,retained,budget,wire)==n::Status::Ok && wire==std::vector<std::uint8_t>({1,2,3,4}));
    check(mo::preview_detail::DataCodecAccess::bind_execution("Modern",modern,options,budget,common,retained)==n::Status::Ok);
    n::SampleRef writable;
    check(common->borrow_data(retained,writable)==n::Status::Ok);
    check(common->set(writable,n::ValueSelector{{n::IndexSelector{0}}},{n::Kind::Int32,std::int64_t{23}},budget)==n::Status::Ok);
    check(shared.value<std::int32_t>(0)==23 && copy.value<std::int32_t>(0)==99);

    // 기존 bare API는 frame을 암묵적으로 선택하지 않는다. TX/RX는 별도 admission이다.
    using ClassicAccess=tr::preview_detail::DataCodecAccess;
    using ModernAccess=mo::preview_detail::DataCodecAccess;
    check(tr::DynamicData::create(factory->get_primitive_type(tr::TK_INT32),traditional)==tr::RETCODE_OK);
    check(traditional->set_int32_value(tr::MEMBER_ID_INVALID,0x01020304)==tr::RETCODE_OK);
    auto tx_options=options;
    tx_options.tx_frame=n::SampleFraming::CoreTable60;
    auto rx_options=options;
    rx_options.rx=tx;
    rx_options.rx_frame=n::SampleFraming::CoreTable60;
    n::DynamicTypeSupport tx_support,rx_support;
    check(ClassicAccess::bind(traditional,tx_options,budget,tx_support)==n::Status::Ok);
    check(ClassicAccess::bind(traditional,rx_options,budget,rx_support)==n::Status::Ok);
    std::vector<std::uint8_t> frame;
    check(ClassicAccess::serialize_framed(tx_support,traditional,budget,frame)==n::Status::Ok && frame.size()==8);
    check(ClassicAccess::serialize(tx_support,traditional,budget,wire)==n::Status::Ok &&
        wire==std::vector<std::uint8_t>({1,2,3,4}));
    const auto saved_frame=frame;
    for(int i=0;i<4;++i)
        check(ClassicAccess::serialize_framed(tx_support,traditional,budget,frame)==n::Status::Ok && frame==saved_frame);
    check(ClassicAccess::serialize_framed(rx_support,traditional,budget,frame)==n::Status::Unsupported && frame==saved_frame);
    check(ClassicAccess::deserialize_framed_exact(tx_support,{frame.data(),frame.size()},traditional,budget)==n::Status::Unsupported);
    check(traditional->set_int32_value(tr::MEMBER_ID_INVALID,7)==tr::RETCODE_OK);
    check(ClassicAccess::deserialize_framed_exact(rx_support,{frame.data(),frame.size()-1},traditional,budget)==n::Status::Malformed);
    check(traditional->get_int32_value(value,tr::MEMBER_ID_INVALID)==tr::RETCODE_OK && value==7);
    check(ClassicAccess::deserialize_framed_exact(rx_support,{frame.data(),frame.size()},traditional,budget)==n::Status::Ok);
    check(traditional->get_int32_value(value,tr::MEMBER_ID_INVALID)==tr::RETCODE_OK && value==0x01020304);
    std::shared_ptr<const n::DynamicTypeSupport> framed_common;
    n::OwnedSample framed_owned;
    check(ClassicAccess::bind_execution("ClassicFrame",traditional,tx_options,budget,framed_common,framed_owned)==n::Status::Ok);
    check(n::to_cdr_buffer(*framed_common,framed_owned,budget,wire)==n::Status::Ok && wire==saved_frame);

    // Modern도 같은 frame codec을 사용하며 기존 copy/clone 의미를 변경하지 않는다.
    check(ModernAccess::bind(modern,tx_options,budget,tx_support)==n::Status::Ok);
    check(ModernAccess::bind(modern,rx_options,budget,rx_support)==n::Status::Ok);
    check(ModernAccess::serialize_framed(tx_support,modern,budget,frame)==n::Status::Ok && frame.size()==16);
    check(ModernAccess::bind_execution("ModernFrame",modern,tx_options,budget,framed_common,framed_owned)==n::Status::Ok);
    check(n::to_cdr_buffer(*framed_common,framed_owned,budget,wire)==n::Status::Ok && wire==frame);
    modern.value<std::int32_t>(0,77);
    check(ModernAccess::deserialize_framed_exact(rx_support,{frame.data(),frame.size()-1},modern,budget)==n::Status::Malformed);
    check(shared.value<std::int32_t>(0)==77);
    check(ModernAccess::deserialize_framed_exact(rx_support,{frame.data(),frame.size()},modern,budget)==n::Status::Ok);
    check(shared.value<std::int32_t>(0)==23 && copy.value<std::int32_t>(0)==99);

    // 실패한 bind는 이전 support 및 OwnedSample을 교체하지 않는다.
    const auto saved_support=framed_common;
    const auto saved_wire=wire;
    tr::DynamicDataRef nil_classic;
    mo::DynamicData nil_modern;
    check(ClassicAccess::bind_execution("Nil",nil_classic,tx_options,budget,framed_common,framed_owned)==n::Status::InvalidArgument);
    check(ModernAccess::bind_execution("Nil",nil_modern,tx_options,budget,framed_common,framed_owned)==n::Status::Precondition);
    check(framed_common==saved_support && n::to_cdr_buffer(*framed_common,framed_owned,budget,wire)==n::Status::Ok && wire==saved_wire);
    check(ClassicAccess::serialize_framed(tx_support,nil_classic,budget,wire)==n::Status::InvalidArgument && wire==saved_wire);
    check(ModernAccess::serialize_framed(tx_support,nil_modern,budget,wire)==n::Status::Precondition && wire==saved_wire);

    // loan을 owning root로 승격하거나 부모의 기존 권한 검사를 우회하지 않는다.
    const mo::StructType record_type("Record",mo::StructType{}, {mo::MemberType("numbers",sequence)});
    mo::DynamicData record(record_type);
    record.value(0,std::vector<std::int32_t>{8,9});
    auto loan=record.loan_value(0);
    const auto layout_before=tx_support.layout().identity();
    check(ModernAccess::bind(loan,tx_options,budget,tx_support)==n::Status::Precondition &&
        tx_support.layout().identity()==layout_before);
    check(ModernAccess::bind_execution("Loan",loan,tx_options,budget,framed_common,framed_owned)==n::Status::Precondition);
    check(ModernAccess::serialize_framed(tx_support,loan,budget,wire)==n::Status::Precondition && wire==saved_wire);
    check(ModernAccess::deserialize_framed_exact(rx_support,{frame.data(),frame.size()},loan,budget)==n::Status::Precondition);
    check(loan.value<std::int32_t>(0)==8);
    record.return_loaned_value(loan);
    check(loan.is_nil() && framed_common==saved_support);
    const auto classic_sequence=factory->create_sequence_type(factory->get_primitive_type(tr::TK_INT32),16)->build();
    tr::TypeDescriptor descriptor;descriptor.kind=tr::TK_STRUCTURE;descriptor.name="ClassicRecord";
    auto builder=factory->create_type(&descriptor);
    tr::MemberDescriptor member;member.type=classic_sequence;member.name="numbers";member.id=6;
    check(builder->add_member(&member)==tr::RETCODE_OK);
    const auto* data_factory=tr::DynamicDataFactory::get_instance();
    {
        auto octets=factory->create_array_type(factory->get_primitive_type(tr::TK_BYTE),{4});
        check(bool(octets));
        tr::TypeDescriptor packet_desc;packet_desc.kind=tr::TK_STRUCTURE;packet_desc.name="OctetPacket";
        packet_desc.extensibility_kind=tr::FINAL;
        auto packet_builder=factory->create_type(&packet_desc);
        tr::MemberDescriptor field;field.type=octets->build();field.name="payload";field.id=1;
        check(packet_builder && packet_builder->add_member(&field)==tr::RETCODE_OK);
        auto packet=data_factory->create_data(packet_builder->build());
        const std::vector<std::uint8_t> bytes{0,127,128,255};
        std::vector<std::uint8_t> received;
        check(packet && packet->set_byte_values(1,bytes)==tr::RETCODE_OK);
        check(packet->set_byte_values(1,{1,2,3})!=tr::RETCODE_OK);
        check(packet->set_byte_values(1,{1,2,3,4,5})!=tr::RETCODE_OK);
        check(packet->set_uint8_values(1,{1,2,3,4})!=tr::RETCODE_OK);
        check(packet->get_byte_values(received,1)==tr::RETCODE_OK && received==bytes);
        for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}){
            for(auto order:{dds::cdr::Endianness::BIG,dds::cdr::Endianness::LITTLE}){
                const n::BarePrimitiveProfile profile{order,65536,1024,version};
                n::DynamicTypeSupport direct;
                check(ClassicAccess::bind(packet,{profile,profile,options.limits,true},budget,direct)==n::Status::Ok);
                n::BindingDataReference handle;
                check(direct.create_sample(budget,handle)==n::Status::Ok);
                mo::DynamicData modern_packet;
                check(ModernAccess::project_modern_data(handle,budget,modern_packet)==n::Status::Ok);
                modern_packet.value(1,bytes);
                check(modern_packet.value<std::vector<std::uint8_t>>(1)==bytes);
                std::vector<std::uint8_t> roundtrip;
                check(ModernAccess::serialize(direct,modern_packet,budget,roundtrip)==n::Status::Ok && roundtrip==bytes);
                const auto* storage=roundtrip.data();
                modern_packet.value(1,std::vector<std::uint8_t>{4,3,2,1});
                check(ModernAccess::serialize(direct,modern_packet,budget,roundtrip)==n::Status::Ok &&
                      roundtrip.data()==storage && roundtrip==std::vector<std::uint8_t>({4,3,2,1}));
                n::DynamicSupportOptions framed{profile,profile,options.limits,true};
                framed.tx_frame=framed.rx_frame=n::SampleFraming::CoreTable39FourOctet;
                n::DynamicTypeSupport packet_tx;
                check(ClassicAccess::bind(packet,framed,budget,packet_tx)==n::Status::Ok);
                std::vector<std::uint8_t> message;
                check(ClassicAccess::serialize_framed(packet_tx,packet,budget,message)==n::Status::Ok);
                const auto reference=message;
                const auto* original=message.data();
                for(auto& octet:message)octet=0xaa;
                check(ClassicAccess::serialize_framed(packet_tx,packet,budget,message)==n::Status::Ok &&
                      message==reference && message.data()==original);
                n::OperationBudget tight({10000,10000,64,12});
                check(ClassicAccess::serialize_framed(packet_tx,packet,tight,message)==n::Status::BudgetExceeded &&
                      message==reference);
                auto invalid=message;
                invalid[0]=0xff;
                check(ClassicAccess::deserialize_framed_exact(packet_tx,{invalid.data(),invalid.size()},packet,budget)!=n::Status::Ok);
                check(packet->get_byte_values(received,1)==tr::RETCODE_OK && received==bytes);
                message.back()=42;
                check(ClassicAccess::deserialize_framed_exact(packet_tx,{message.data(),message.size()},packet,budget)==n::Status::Ok);
                check(packet->get_byte_values(received,1)==tr::RETCODE_OK &&
                      received==std::vector<std::uint8_t>({0,127,128,42}));
                check(packet->set_byte_values(1,bytes)==tr::RETCODE_OK);
                const std::vector<std::uint8_t> candidate{7,8,9,10,11};
                for(auto len:{0u,3u,5u}){
                    check(ClassicAccess::deserialize(direct,{candidate.data(),len},profile,packet,budget)==n::Status::Malformed);
                    check(packet->get_byte_values(received,1)==tr::RETCODE_OK && received==bytes);
                }
                n::OperationBudget denied({0,0,0,0});
                check(ClassicAccess::deserialize(direct,{candidate.data(),4},profile,packet,denied)==n::Status::BudgetExceeded);
                check(packet->get_byte_values(received,1)==tr::RETCODE_OK && received==bytes);
                check(ClassicAccess::deserialize(direct,{candidate.data(),4},profile,packet,budget)==n::Status::Ok);
                check(packet->get_byte_values(received,1)==tr::RETCODE_OK &&
                      received==std::vector<std::uint8_t>({7,8,9,10}));
                check(packet->set_byte_values(1,bytes)==tr::RETCODE_OK);
            }
        }
        check(packet->set_byte_values(1,{255,0,1,2})==tr::RETCODE_OK);
        check(packet->get_byte_values(received,1)==tr::RETCODE_OK &&
              received==std::vector<std::uint8_t>({255,0,1,2}));
    }
    {
        tr::TypeDescriptor scalar_desc;
        scalar_desc.kind=tr::TK_STRUCTURE;scalar_desc.name="ScalarRecord";
        auto scalars=factory->create_type(&scalar_desc);
        tr::MemberDescriptor field;
        field.type=factory->get_primitive_type(tr::TK_INT32);
        field.name="reading";field.id=42;
        check(scalars && scalars->add_member(&field)==tr::RETCODE_OK);
        auto scalar_sample=data_factory->create_data(scalars->build());
        check(scalar_sample && scalar_sample->set_int32_value(42,-13)==tr::RETCODE_OK);
        check(scalar_sample->set_int32_value(41,17)!=tr::RETCODE_OK);
        check(scalar_sample->set_int64_value(42,17)!=tr::RETCODE_OK);
        check(scalar_sample->get_int32_value(value,42)==tr::RETCODE_OK && value==-13);
        check(scalar_sample->set_int32_value(42,18)==tr::RETCODE_OK);
        check(scalar_sample->get_int32_value(value,42)==tr::RETCODE_OK && value==18);
    }
    {
        const mo::StructType point("Point",mo::StructType{},
            {mo::MemberType("reading",mo::PrimitiveType<std::int32_t>())});
        const mo::StructType outer("Outer",mo::StructType{},{mo::MemberType("point",point)});
        mo::DynamicData owner(outer);
        const auto precondition=[](auto operation){
            try{operation();}catch(const n::binding_candidate::modern::PreconditionNotMetError&){return true;}
            return false;
        };
        auto child=owner.loan_value("point");
        mo::DynamicData foreign(outer);
        check(precondition([&]{(void)owner.loan_value(0);}));
        check(precondition([&]{foreign.return_loaned_value(child);}));
        child.value<std::int32_t>(0,-31);
        child.value<std::int32_t>(0,97);
        auto alias=child;
        owner.return_loaned_value(child);
        check(precondition([&]{owner.return_loaned_value(child);}));
        auto read_only=owner.loan_readonly_value(0);
        bool rejected=false;
        try{read_only.value<std::int32_t>(0,12);}catch(...){rejected=true;}
        check(rejected && read_only.value<std::int32_t>(0)==97);
        owner.return_loaned_value(read_only);
        for(int i=0;i<4;++i){
            auto current=owner.loan_value(0);
            bool stale=false;
            try{alias.value<std::int32_t>(0,55);}catch(...){stale=true;}
            check(stale && current.value<std::int32_t>(0)==97);
            owner.return_loaned_value(current);
        }
    }
    auto classic_record=data_factory->create_data(builder->build());
    check(bool(classic_record));
    check(classic_record->set_int32_values(6,{8,9})==tr::RETCODE_OK);
    auto classic_loan=classic_record->loan_value(6);
    check(data_factory->delete_data(classic_record)==tr::RETCODE_PRECONDITION_NOT_MET);
    check(data_factory->delete_data(classic_loan)==tr::RETCODE_PRECONDITION_NOT_MET);
    tr::MemberDescriptor element_info;
    check(classic_loan->get_descriptor(element_info,1)==tr::RETCODE_OK &&
          element_info.id==1 && element_info.index==1 && element_info.type);
    check(classic_loan->get_descriptor(element_info,2)!=tr::RETCODE_OK &&
          element_info.id==1 && element_info.index==1);
    check(ClassicAccess::bind(classic_loan,tx_options,budget,tx_support)==n::Status::Precondition &&
        tx_support.layout().identity()==layout_before);
    check(ClassicAccess::bind_execution("Loan",classic_loan,tx_options,budget,framed_common,framed_owned)==n::Status::Precondition);
    check(ClassicAccess::serialize_framed(tx_support,classic_loan,budget,wire)==n::Status::Precondition && wire==saved_wire);
    check(ClassicAccess::deserialize_framed_exact(rx_support,{frame.data(),frame.size()},classic_loan,budget)==n::Status::Precondition);
    check(classic_loan->get_int32_value(value,0)==tr::RETCODE_OK && value==8);
    check(classic_record->return_loaned_value(classic_loan)==tr::RETCODE_OK);
    std::weak_ptr<tr::DynamicData> old=classic_loan;
    for(int i=0;i<8;++i){
        auto current=classic_record->loan_value(6);
        check(classic_loan->get_int32_value(value,0)!=tr::RETCODE_OK);
        check(current->get_int32_value(value,0)==tr::RETCODE_OK && value==8);
        check(classic_record->return_loaned_value(current)==tr::RETCODE_OK);
    }
    classic_loan.reset();
    auto fresh=classic_record->loan_readonly_value(6);
    check(old.expired() && !old.lock());
    check(classic_record->return_loaned_value(fresh)==tr::RETCODE_OK);
    auto retained_record=classic_record;
    check(data_factory->delete_data(classic_record)==tr::RETCODE_OK && !classic_record);
    check(data_factory->delete_data(classic_record)==tr::RETCODE_BAD_PARAMETER);
    check(retained_record->get_type()!=nullptr);
    check(framed_common==saved_support &&
        n::to_cdr_buffer(*framed_common,framed_owned,budget,wire)==n::Status::Ok && wire==saved_wire);
}
