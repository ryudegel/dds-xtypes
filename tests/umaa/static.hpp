#pragma once
#include "samples.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

template<class T>
void exercise_static(const char* name,const std::string& prefix,const std::string& mapping){
    using namespace xtypes_gen;
    using Wire=typename T::TypeSupport;
    auto run=[&](const std::string& stage,auto action){
        try{
            action();
            std::cout<<name<<"#"<<stage<<"\tPASS\n";
        }catch(const std::exception& ex){
            std::cout<<name<<"#"<<stage<<"\tFAIL "<<ex.what()<<'\n';
        }
    };
    int i=0;
    for(auto v:{Version::XCDR1,Version::XCDR2})for(auto e:{Endian::LITTLE,Endian::BIG}){
        const std::string profile=std::string(v==Version::XCDR1?"xcdr1":"xcdr2")+
                                  (e==Endian::LITTLE?"-le":"-be");
        run(profile+"-default",[&]{
            auto a=std::make_unique<T>();
            auto b=std::make_unique<T>();
            Bytes wire,again;
            if(!Wire::serialize(*a,v,e,wire) || !Wire::deserialize(wire,v,e,*b) ||
               !Wire::serialize(*b,v,e,again) || wire!=again)
                throw std::runtime_error("generated default round trip");
        });
        for(bool full:{false,true}){
            const std::string label=full?"idl-full":"idl-minimal";
            const auto path=prefix+label+std::to_string(i);
            const auto stage=label+"-"+profile;
            Bytes input,wire;
            run(stage+"-send",[&]{
                auto sample=std::make_unique<T>();
                populate(*sample,full,37u);
                if(!Wire::serialize(*sample,v,e,wire))throw std::runtime_error("static encode");
                std::ofstream out(path+"."+mapping,std::ios::binary);
                out.write(reinterpret_cast<const char*>(wire.data()),wire.size());
                out.close();
                if(!out)throw std::runtime_error("save static output");
                auto copy=std::make_unique<T>();
                Bytes again;
                if(!Wire::deserialize(wire,v,e,*copy) || !Wire::serialize(*copy,v,e,again) || wire!=again)
                    throw std::runtime_error("static sample round trip");
            });
            run(stage+"-receive",[&]{
                std::ifstream file(path,std::ios::binary);
                if(!file)throw std::runtime_error("missing dynamic output");
                input.assign(std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>());
                if(file.bad() || input.empty())throw std::runtime_error("read dynamic output");
                auto sample=std::make_unique<T>();
                Bytes again;
                if(!Wire::deserialize(input,v,e,*sample))throw std::runtime_error("static decode");
                if(!Wire::serialize(*sample,v,e,again) || again!=input)
                    throw std::runtime_error("static re-encode mismatch");
            });
            run(stage+"-match",[&]{
                if(input.empty() || wire.empty())throw std::runtime_error("missing sample");
                if(input!=wire){
                    auto diff=std::mismatch(input.begin(),input.end(),wire.begin(),wire.end());
                    throw std::runtime_error("first differing byte "+std::to_string(diff.first-input.begin())+
                        " dynamic/static sizes "+std::to_string(input.size())+"/"+std::to_string(wire.size()));
                }
            });
        }
        ++i;
    }
}
