#pragma once
#include "model.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

// Each generated consumer also runs when the dynamic loader failed.
template<class T>
void exercise_static(const char* name,const std::string& prefix){
    using namespace xtypes_gen;
    using Wire=typename T::TypeSupport;
    try{
        int i=0;
        int compared=0;
        bool mismatch=false;
        for(auto v:{Version::XCDR1,Version::XCDR2})for(auto e:{Endian::LITTLE,Endian::BIG}){
            auto a=std::make_unique<T>();
            auto b=std::make_unique<T>();
            Bytes wire,again;
            if(!Wire::serialize(*a,v,e,wire) || !Wire::deserialize(wire,v,e,*b) ||
               !Wire::serialize(*b,v,e,again) || wire!=again)
                throw std::runtime_error("generated default round trip");
            for(const auto* mode:{"idl-minimal","idl-full","xml-minimal","xml-full"}){
                std::ifstream f(prefix+"raw-"+mode+std::to_string(i),std::ios::binary);
                if(!f)f.open(prefix+"projected-"+mode+std::to_string(i),std::ios::binary);
                if(!f)continue;
                ++compared;
                Bytes input{std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>()};
                if(!Wire::deserialize(input,v,e,*b) || !Wire::serialize(*b,v,e,again) || again!=input)
                    mismatch=true;
            }
            ++i;
        }
        std::cout<<name<<"\tPASS\n";
        std::cout<<name<<"#cross\t";
        if(mismatch)std::cout<<"FAIL cross wire\n";
        else if(compared!=16)std::cout<<"FAIL incomplete "<<compared<<"/16\n";
        else std::cout<<"PASS\n";
    }catch(const std::exception& ex){std::cout<<name<<"\tFAIL "<<ex.what()<<'\n';}
}
