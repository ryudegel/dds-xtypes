#include <dds/xtypes/traditional/DynamicData.hpp>
#include <cstdlib>
using namespace dds::xtypes::traditional;
static void check(bool v){if(!v) std::abort();}
int main(){
    const auto f=DynamicTypeBuilderFactory::get_instance();
    DynamicDataRef data;
    check(DynamicData::create(f->get_primitive_type(TK_INT32),data)==RETCODE_OK);
    check(data->set_int32_value(MEMBER_ID_INVALID,17)==RETCODE_OK);
    std::int32_t v=0;check(data->get_int32_value(v,MEMBER_ID_INVALID)==RETCODE_OK && v==17);
    bool bad=true;check(data->get_boolean_value(bad,MEMBER_ID_INVALID)==RETCODE_BAD_PARAMETER && bad);
    check(data->get_item_count()==1 && data->get_member_id_at_index(0)==MEMBER_ID_INVALID);
    auto copy=data->clone();check(copy->set_int32_value(MEMBER_ID_INVALID,8)==RETCODE_OK);
    check(data->get_int32_value(v,MEMBER_ID_INVALID)==RETCODE_OK && v==17);
}
