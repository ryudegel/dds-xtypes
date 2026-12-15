#include "PsmDynamicCodec.hpp"
#include <dds/core/xtypes/PrimitiveTypes.hpp>
#include <dds/core/xtypes/CollectionTypes.hpp>
#include <cstdlib>
#include <type_traits>

namespace n=dds::xtypes::detail;
namespace tr=dds::xtypes::traditional;
namespace mo=dds::core::xtypes;
static void check(bool v){if(!v) std::abort();}
static_assert(std::is_same_v<n::DynamicTypeSupport,n::DynamicExecutionTypeSupport>);
static_assert(std::is_base_of_v<n::TypeSupport,n::DynamicTypeSupport>);
int main(){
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
}
