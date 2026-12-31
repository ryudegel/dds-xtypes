#include "StaticFinalStructCodec.hpp"
#include "test_check.hpp"
#include <cstdio>
#include <cstdlib>
#include <new>
using namespace dds::xtypes::detail;
namespace {
bool tracking,fail;
std::size_t calls,bytes,largest;
OperationBudget enough(){return OperationBudget({10000000,10000000,64,64*1024*1024});}
}
void* operator new(std::size_t n){
    if(tracking){if(fail)throw std::bad_alloc();++calls;bytes+=n;if(n>largest)largest=n;}
    if(auto* p=std::malloc(n?n:1))return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept {std::free(p);}
void operator delete(void* p,std::size_t) noexcept {std::free(p);}
void* operator new[](std::size_t n){return ::operator new(n);}
void operator delete[](void* p) noexcept {std::free(p);}
void operator delete[](void* p,std::size_t) noexcept {std::free(p);}
template<std::size_t N> void measure(){
    struct Row {std::array<std::uint8_t,N-1> data;bool tail;};
    static_assert(sizeof(Row)==N);
    using Codec=StaticFinalStructCodec<Row,StaticArrayField<1,&Row::data>,StaticField<2,&Row::tail>>;
    auto row=std::make_unique<Row>();
    const StaticScalarProfile p{dds::cdr::CdrVersion::XCDR2,dds::cdr::Endianness::BIG,N};
    std::vector<std::uint8_t> bytes_in(N,3);
    const auto run=[&](bool inject,std::uint8_t last){
        auto budget=enough();
        bytes_in.back()=last;
        calls=bytes=largest=0;
        fail=inject;tracking=true;
        auto st=Codec::decode_bare_exact({bytes_in.data(),N},p,*row,budget);
        tracking=false;
        return st;
    };
    check(run(false,2)==Status::Malformed && !row->tail && !row->data.back());
    const auto st=run(true,1);
    if constexpr(N>1024)check(st==Status::NoMemory && !row->tail && !row->data.front());
    else check(st==Status::Ok);
    check(run(false,1)==Status::Ok && row->tail && row->data.back()==3);
    std::printf("%zu %zu %zu %zu\n",N,calls,bytes,largest);
}
int main(){measure<64>();measure<1024>();measure<1025>();measure<65536>();measure<1048576>();}
