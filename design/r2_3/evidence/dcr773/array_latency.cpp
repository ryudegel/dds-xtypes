#include "PrimitiveArrayXcdr2.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
using namespace dds::xtypes::detail;
int main(){
    for(std::size_t n:{64u,1024u,65536u,1048576u}){
        PrimitiveArrayCodec<std::byte> codec(dds::cdr::Endianness::LITTLE,n,n);
        std::vector<std::uint8_t> input(n);
        std::vector<std::byte> result(n);
        for(std::size_t i=0;i<n;++i)input[i]=static_cast<std::uint8_t>(i*37u+(i>>8));
        const int batch=n<=1024?256:n<=65536?8:1;
        std::vector<double> times;
        for(int run=-4;run<101;++run){
            OperationBudget work({1000000000,1000000000,64,1000000000});
            input[0]=static_cast<std::uint8_t>(run+4);
            const auto start=std::chrono::steady_clock::now();
            for(int j=0;j<batch;++j){
                if(codec.decode_exact_atomic({input.data(),n},result.data(),n,work)!=Status::Ok)std::abort();
                asm volatile("" : : : "memory");
            }
            const auto elapsed=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count();
            if(std::memcmp(input.data(),result.data(),n))std::abort();
            if(run>=0)times.push_back(elapsed/batch);
        }
        std::sort(times.begin(),times.end());
        std::printf("%zu,%d,%.4f,%.4f\n",n,batch,times[50],times[95]);
    }
}
