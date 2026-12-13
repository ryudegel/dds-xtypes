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
        dds::xtypes::detail::DataBindingOptions limited;
        limited.work={0,0,0,0};
        check(DynamicData::create(f->get_primitive_type(TK_INT32),data,limited)==RETCODE_OUT_OF_RESOURCES);
        check(data==retained);
        check(DynamicData::create({},data)==RETCODE_BAD_PARAMETER && data==retained);
    }
    std::int32_t v=0;check(data->get_int32_value(v,MEMBER_ID_INVALID)==RETCODE_OK && v==17);
    bool bad=true;check(data->get_boolean_value(bad,MEMBER_ID_INVALID)==RETCODE_BAD_PARAMETER && bad);
    check(data->get_item_count()==1 && data->get_member_id_at_index(0)==MEMBER_ID_INVALID);
    auto copy=data->clone();check(copy->set_int32_value(MEMBER_ID_INVALID,8)==RETCODE_OK);
    check(data->get_int32_value(v,MEMBER_ID_INVALID)==RETCODE_OK && v==17);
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
    const auto bits=f->create_array_type(f->get_primitive_type(TK_BOOLEAN),{3})->build();
    check(DynamicData::create(bits,data)==RETCODE_OK);
    std::vector<bool> flags{true,false,true},result;
    check(data->set_boolean_values(MEMBER_ID_INVALID,flags)==RETCODE_OK);
    check(data->get_boolean_values(result,MEMBER_ID_INVALID)==RETCODE_OK && result==flags);
    check(data->set_boolean_values(MEMBER_ID_INVALID,{true})!=RETCODE_OK);
    check(data->get_boolean_values(result,MEMBER_ID_INVALID)==RETCODE_OK && result==flags);
}
