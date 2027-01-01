// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/traditional/DynamicData.hpp>
#include <cstdlib>
using namespace dds::xtypes::traditional;
static void check(bool v){if(!v) std::abort();}
int main(){
    const auto f=DynamicTypeBuilderFactory::get_instance();
    DynamicDataRef data;
    check(DynamicData::create(f->get_primitive_type(TK_INT32),data)==RETCODE_OK);
    check(data->set_int32_value(MEMBER_ID_INVALID,17)==RETCODE_OK);
    {
        const auto retained=data;
        const auto factory=DynamicDataFactory::get_instance();
        DynamicDataRef duplicate;
        check(factory->clone_data(data,duplicate)==RETCODE_OK && duplicate!=data && duplicate->equals(data));
        check(duplicate->set_int32_value(MEMBER_ID_INVALID,18)==RETCODE_OK && !duplicate->equals(data));
        check(factory->clone_data({},data)==RETCODE_BAD_PARAMETER && data==retained);
        check(factory->create_data_into({},data)==RETCODE_BAD_PARAMETER && data==retained);
        check(factory->delete_data(duplicate)==RETCODE_OK && !duplicate);
        dds::xtypes::detail::DataBindingOptions limited;
        limited.work={0,0,0,0};
        check(DynamicData::create(f->get_primitive_type(TK_INT32),data,limited)==RETCODE_OUT_OF_RESOURCES);
        check(data==retained);
        check(DynamicData::create({},data)==RETCODE_BAD_PARAMETER && data==retained);
        // Native admission alone is insufficient for an owning PSM wrapper.
        namespace n=dds::xtypes::detail;
        const auto integer=f->get_primitive_type(TK_INT32);
        const auto model=preview_detail::Access::get(integer)->model_type();
        n::DataBindingOptions exact;
        n::OperationBudget probe(exact.work);
        n::BindingDataReference sample;
        check(n::BindingDataReference::create(model,exact.storage,probe,sample)==n::Status::Ok);
        const auto left=probe.remaining();
        exact.work={exact.work.steps-left.steps,exact.work.items-left.items,
                    exact.work.depth,exact.work.bytes-left.bytes};
        check(DynamicData::create(integer,data,exact)==RETCODE_OUT_OF_RESOURCES && data==retained);
        ++exact.work.steps;++exact.work.items;exact.work.bytes+=sizeof(DynamicData);
        DynamicDataRef admitted;
        check(DynamicData::create(integer,admitted,exact)==RETCODE_OK && admitted);
    }
    std::int32_t v=0;check(data->get_int32_value(v,MEMBER_ID_INVALID)==RETCODE_OK && v==17);
    bool bad=true;check(data->get_boolean_value(bad,MEMBER_ID_INVALID)==RETCODE_BAD_PARAMETER && bad);
    check(data->get_item_count()==1 && data->get_member_id_at_index(0)==MEMBER_ID_INVALID);
    auto copy=data->clone();check(copy->set_int32_value(MEMBER_ID_INVALID,8)==RETCODE_OK);
    check(data->get_int32_value(v,MEMBER_ID_INVALID)==RETCODE_OK && v==17);
    check(!data->equals(copy));
    check(copy->set_int32_value(MEMBER_ID_INVALID,17)==RETCODE_OK && data->equals(copy));
    check(bool(copy->get_type()));
    check(copy->clear_value(MEMBER_ID_INVALID)==RETCODE_OK);
    check(copy->get_int32_value(v,MEMBER_ID_INVALID)==RETCODE_OK && v==0);
    // preview sequence의 bulk 접근, 80KB, 범위 실패 및 다른 Kind의 빈 입력.
    const auto seq=f->create_sequence_type(f->get_primitive_type(TK_INT32),20000)->build();
    check(DynamicData::create(seq,data)==RETCODE_OK);
    const std::vector<std::int32_t> input(20000,-123);
    std::vector<std::int32_t> output{9};
    check(data->set_int32_values(MEMBER_ID_INVALID,input)==RETCODE_OK);
    check(data->get_int32_values(output,MEMBER_ID_INVALID)==RETCODE_OK && output==input);
    check(data->set_int32_values(MEMBER_ID_INVALID,std::vector<std::int32_t>(20001))!=RETCODE_OK);
    check(data->set_uint32_values(MEMBER_ID_INVALID,{})==RETCODE_BAD_PARAMETER);
    check(data->get_int32_values(output,MEMBER_ID_INVALID)==RETCODE_OK && output==input);
    {
        const auto integer=f->get_primitive_type(TK_INT32);
        TypeDescriptor descriptor;descriptor.kind=TK_STRUCTURE;descriptor.name="OptionalSample";
        auto builder=f->create_type(&descriptor);
        MemberDescriptor declaration;declaration.type=integer;declaration.name="reading";
        declaration.id=7;declaration.is_optional=true;
        check(builder->add_member(&declaration)==RETCODE_OK);
        const auto sample_type=builder->build();
        check(DynamicData::create(sample_type,data)==RETCODE_OK && data->get_item_count()==0);
        MemberDescriptor from_data,from_type;
        DynamicTypeMemberRef member;
        check(sample_type->get_member(member,7)==RETCODE_OK && member->get_descriptor(from_type)==RETCODE_OK);
        check(data->get_member_id_by_name("reading")==7);
        check(data->get_descriptor(from_data,7)==RETCODE_OK && from_data.equals(&from_type));
        check(data->get_descriptor(from_data,9)!=RETCODE_OK && from_data.equals(&from_type));
        check(data->set_descriptor(7,from_data)==RETCODE_OK);
        check(data->set_descriptor(7,&from_type)==RETCODE_OK);
        check(data->set_descriptor(7,nullptr)==RETCODE_BAD_PARAMETER);
        check(data->set_descriptor(9,from_data)!=RETCODE_OK);
        auto changed=from_data;
        changed.id=9;
        check(data->set_descriptor(7,changed)==RETCODE_BAD_PARAMETER);
        changed=from_data;changed.type.reset();
        check(data->set_descriptor(7,changed)==RETCODE_BAD_PARAMETER);
        changed=from_data;changed.is_optional=false;
        check(data->set_descriptor(7,changed)==RETCODE_PRECONDITION_NOT_MET);
        changed=from_data;changed.name="renamed";
        check(data->set_descriptor(7,changed)==RETCODE_PRECONDITION_NOT_MET);
        check(!data->loan_value(7) && !data->loan_value(999));
        check(data->get_item_count()==0);
        check(data->get_descriptor(from_data,7)==RETCODE_OK && from_data.equals(&from_type));
        check(data->set_int32_value(7,23)==RETCODE_OK && data->get_item_count()==1);
        check(data->get_member_id_at_index(0)==7);
    }
    {
        TypeDescriptor descriptor;descriptor.kind=TK_STRUCTURE;descriptor.name="Collections";
        auto builder=f->create_type(&descriptor);
        MemberDescriptor declaration;declaration.type=seq;declaration.name="readings";declaration.id=6;
        check(builder->add_member(&declaration)==RETCODE_OK);
        check(DynamicData::create(builder->build(),data)==RETCODE_OK);
        const std::vector<std::int32_t> stored{4,5};
        check(data->set_int32_values(6,stored)==RETCODE_OK);
        DynamicDataRef detached;
        check(data->get_complex_value(detached,6)==RETCODE_OK && detached);
        const auto retained=detached;
        check(data->get_complex_value(detached,77)!=RETCODE_OK && detached==retained);
        check(detached->set_int32_value(0,11)==RETCODE_OK);
        check(data->get_int32_values(output,6)==RETCODE_OK && output==stored);
        auto wrong_parent=data->clone();
        MemberDescriptor field,element;
        check(data->get_descriptor(field,6)==RETCODE_OK);
        auto loan=data->loan_value(6);
        check(loan && !data->loan_value(6));
        check(data->set_descriptor(6,field)==RETCODE_PRECONDITION_NOT_MET);
        check(loan->get_descriptor(element,0)==RETCODE_OK);
        check(loan->set_descriptor(0,element)==RETCODE_OK);
        check(!loan->loan_value(2));
        check(wrong_parent->return_loaned_value(loan)==RETCODE_PRECONDITION_NOT_MET);
        check(data->set_complex_value(6,detached)==RETCODE_PRECONDITION_NOT_MET);
        check(loan && loan->set_int32_value(0,13)==RETCODE_OK);
        check(data->return_loaned_value(loan)==RETCODE_OK);
        check(data->return_loaned_value(loan)==RETCODE_PRECONDITION_NOT_MET);
        check(loan->set_descriptor(0,element)==RETCODE_PRECONDITION_NOT_MET);
        auto reader=data->loan_readonly_value(6);
        check(reader && reader->set_descriptor(0,element)==RETCODE_PRECONDITION_NOT_MET);
        check(data->return_loaned_value(reader)==RETCODE_OK);
        auto again=data->loan_value(6);
        check(again && data->return_loaned_value(again)==RETCODE_OK);
        check(data->set_descriptor(6,field)==RETCODE_OK);
        check(data->get_int32_values(output,6)==RETCODE_OK && output.front()==13);
        check(detached->get_int32_value(v,0)==RETCODE_OK && v==11);
        check(data->set_complex_value(6,{})==RETCODE_BAD_PARAMETER);
        check(data->set_complex_value(6,detached)==RETCODE_OK);
        check(data->get_int32_values(output,6)==RETCODE_OK && output==std::vector<std::int32_t>({11,5}));
        check(detached->set_int32_value(0,17)==RETCODE_OK);
        check(data->get_int32_values(output,6)==RETCODE_OK && output.front()==11);
    }
    const auto bits=f->create_array_type(f->get_primitive_type(TK_BOOLEAN),{3})->build();
    check(DynamicData::create(bits,data)==RETCODE_OK);
    std::vector<bool> flags{true,false,true},result;
    check(data->set_boolean_values(MEMBER_ID_INVALID,flags)==RETCODE_OK);
    check(data->get_boolean_values(result,MEMBER_ID_INVALID)==RETCODE_OK && result==flags);
    check(data->set_boolean_values(MEMBER_ID_INVALID,{true})!=RETCODE_OK);
    check(data->get_boolean_values(result,MEMBER_ID_INVALID)==RETCODE_OK && result==flags);
}
