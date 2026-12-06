#include <smartdds/xtypes/DynamicData.hpp>
#include <dds/serialization/SlotSerializationPlan.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iostream>
#include <stdexcept>
namespace xt=smartdds::xtypes;
namespace ser=dds::serialization;
using Clock=std::chrono::steady_clock;
void check(bool b,const char* message){if(!b)throw std::runtime_error(message);}
void ok(xt::ReturnCode_t r){check(r==xt::ReturnCode_t::RETCODE_OK,"XTypes operation failed");}
xt::DynamicTypePtr build_type(const std::vector<std::string>& names,bool mixed){
    auto& f=xt::DynamicTypeBuilderFactory::get_instance();
    xt::TypeDescriptor desc;desc.kind=xt::TK_STRUCTURE;desc.name="Compare::Sample";desc.extensibility_kind=xt::ExtensibilityKind::FINAL;
    auto b=f.create_type(desc);check(bool(b),"builder");
    for(size_t i=0;i<names.size();++i){xt::MemberDescriptor m;m.name=names[i];m.id=static_cast<xt::MemberId>(i);m.type=mixed&&i==2?f.create_string_type(64)->build():f.get_primitive_type(mixed&&i==1?xt::TK_UINT64:xt::TK_UINT32);ok(b->add_member(m));}
    auto t=b->build();check(bool(t),"type");return t;
}
xt::DynamicDataPtr create(const xt::DynamicTypePtr& t){auto d=xt::DynamicDataFactory::get_instance().create_data(t);check(bool(d),"data");return d;}
template<class T>const T* field(const xt::DynamicData& d,xt::MemberId id){auto* v=d.raw_member_value(id);return v?std::get_if<T>(v):nullptr;}
struct Mixed{uint32_t id;uint64_t counter;std::string label;};
const std::array<Mixed,2> mixed_values{{{123,0x20000000000001ull,"A01"},{456,0xf123456789abcdefull,"B02"}}};
void set_mixed(xt::DynamicData& d,const Mixed& v){ok(d.set_uint32_value(0,v.id));ok(d.set_uint64_value(1,v.counter));ok(d.set_string_value(2,v.label));}
void verify_mixed(const xt::DynamicData& d,const Mixed& v){uint32_t i=0;uint64_t u=0;std::string s;ok(d.get_uint32_value(i,0));ok(d.get_uint64_value(u,1));ok(d.get_string_value(s,2));check(i==v.id&&u==v.counter&&s==v.label,"mixed values");}
void mixed_test(){
    auto t=build_type({"id","counter","label"},true);auto d=create(t),dst=create(t);
    const ser::SlotSerializationPlan p{ser::SerializationSchema({{0,ser::Kind::U32,0},{1,ser::Kind::U64,0},{2,ser::Kind::String,64}}),{{0,ser::Kind::U32},{1,ser::Kind::U64},{2,ser::Kind::String}}};
    for(auto v:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2})for(auto e:{dds::cdr::Endianness::LITTLE,dds::cdr::Endianness::BIG}){
        ser::Options o;o.version=v;o.endian=e;ser::SerializationWorkspace w(o);
        for(const auto& x:mixed_values){set_mixed(*d,x);verify_mixed(*d,x);
            const std::array<ser::ReadField,3> dyn{field<uint32_t>(*d,0),field<uint64_t>(*d,1),field<std::string>(*d,2)},stat{&x.id,&x.counter,&x.label};ser::Octets a,b;size_t n=0;
            check(p.serialize(dyn.data(),dyn.size(),w,a)&&p.serialize(stat.data(),stat.size(),o,b)&&a==b,"static/dynamic bytes");check(p.serialized_size(dyn.data(),dyn.size(),o,n)&&n==a.size(),"size");
            if(v==dds::cdr::CdrVersion::XCDR1&&e==dds::cdr::Endianness::LITTLE&&x.id==123){const ser::Octets golden{0,1,0,0,123,0,0,0,0,0,0,0,1,0,0,0,0,0,32,0,4,0,0,0,'A','0','1',0};check(a==golden,"golden");}
            auto decode=[&](const ser::Octets& input){Mixed stage{};const std::array<ser::WriteField,3> out{&stage.id,&stage.counter,&stage.label};if(!p.decode_stage(out.data(),out.size(),o,ser::Trust::Untrusted,input.data(),input.size()))return false;auto next=create(t);set_mixed(*next,stage);dst.swap(next);return true;};
            check(decode(b),"decode runtime");verify_mixed(*dst,x);b.pop_back();check(!decode(b),"truncation");verify_mixed(*dst,x);
            Mixed out{};const std::array<ser::WriteField,3> sw{&out.id,&out.counter,&out.label};check(p.decode_stage(sw.data(),sw.size(),o,ser::Trust::Untrusted,a.data(),a.size())&&out.id==x.id&&out.counter==x.counter&&out.label==x.label,"dynamic to static");
        }
    }
    // A rejected raw or typed write must not change the existing values.
    const auto bad=xt::ReturnCode_t::RETCODE_BAD_PARAMETER;
    check(d->set_member_variant(0,std::string("wrong"))==bad,"wrong variant accepted");
    check(d->set_member_variant(0,int32_t{-1})==bad,"wrong signedness accepted");
    check(d->set_member_variant(1,double{1})==bad,"wrong counter tag accepted");
    check(d->set_member_variant(2,std::string(65,'x'))==bad,"oversize string accepted");
    check(d->set_member_variant(2,uint32_t{1})==bad,"wrong string tag accepted");
    check(d->set_member_variant(9,uint32_t{1})==bad,"unknown member accepted");
    check(d->set_string_value(2,std::string(65,'x'))==bad,"oversize typed string accepted");
    check(d->set_uint64_value(0,UINT64_MAX)==bad,"wrong typed width accepted");
    verify_mixed(*d,mixed_values[1]);
    ok(d->set_member_variant(0,mixed_values[0].id));
    ok(d->set_member_variant(1,mixed_values[0].counter));
    ok(d->set_member_variant(2,mixed_values[0].label));
    verify_mixed(*d,mixed_values[0]);
    // Preserve the existing typed widening rule in this narrow checkpoint.
    ok(d->set_uint16_value(0,123));
    verify_mixed(*d,mixed_values[0]);
}
template<class F,class V>void measure(size_t members,const char* path,int run,size_t count,F f,V verify){
    for(size_t i=0;i<std::min<size_t>(100,count);++i){f(i%2);}
    std::vector<double> times;times.reserve(count);double sum=0;
    for(size_t i=0;i<count;++i){auto a=Clock::now();f(i%2);auto b=Clock::now();double ns=std::chrono::duration<double,std::nano>(b-a).count();times.push_back(ns);sum+=ns;}
    verify((count-1)%2);std::sort(times.begin(),times.end());auto q=[&](double p){return times[static_cast<size_t>(std::ceil(p*count))-1];};std::cout<<members<<','<<path<<','<<run<<','<<count<<','<<sum/count<<','<<q(.5)<<','<<q(.99)<<','<<times.back()<<'\n';
}
template<size_t N>void bench(size_t count){
    std::vector<std::string> names;std::vector<ser::Member> members;std::vector<ser::SlotDescriptor> layout;for(uint32_t i=0;i<N;++i){names.push_back("field_"+std::to_string(i));members.push_back({i,ser::Kind::U32,0});layout.push_back({i,ser::Kind::U32});}
    auto type=build_type(names,false);auto d=create(type);std::array<xt::MemberId,N> ids{};for(size_t i=0;i<N;++i){ids[i]=d->get_member_id_by_name(names[i]);check(ids[i]==i,"ID");}
    std::array<std::array<uint32_t,N>,2> input{};for(size_t j=0;j<2;++j)for(size_t i=0;i<N;++i)input[j][i]=static_cast<uint32_t>((j+1)*1000+i*17);
    const ser::SlotSerializationPlan plan{ser::SerializationSchema(members),layout};ser::Options o;ser::SerializationWorkspace w(o);
    auto set=[&](size_t j,bool named){for(size_t i=0;i<N;++i)ok(d->set_uint32_value(named?d->get_member_id_by_name(names[i]):ids[i],input[j][i]));};
    auto verify=[&](size_t j){for(size_t i=0;i<N;++i){uint32_t x=0;ok(d->get_uint32_value(x,ids[i]));check(x==input[j][i],"input mismatch");}};
    auto bind=[&]{std::array<ser::ReadField,N> r;for(size_t i=0;i<N;++i)r[i]=field<uint32_t>(*d,ids[i]);return r;};
    set(0,false);verify(0);set(1,true);verify(1);set(0,false);std::array<ser::ReadField,N> stat;for(size_t i=0;i<N;++i)stat[i]=&input[0][i];ser::Octets ref,out;check(plan.serialize(stat.data(),N,o,ref),"ref");auto fixed=bind();check(plan.serialize(fixed.data(),N,o,out)&&out==ref,"runtime bytes");
    uint64_t sum=0,expected=0;for(auto x:input[0])expected+=x;auto get=[&](bool named){sum=0;for(size_t i=0;i<N;++i){uint32_t x=0;ok(d->get_uint32_value(x,named?d->get_member_id_by_name(names[i]):ids[i]));sum+=x;}};
    for(int run=0;run<5;++run){for(int i=0;i<4;++i){switch((run+i)%4){
        case 0:measure(N,"create_destroy",run,count,[&](size_t){auto data=create(type);},[](size_t){});break;
        case 1:measure(N,"build_type",run,count,[&](size_t){auto t=build_type(names,false);check(bool(t),"build");},[](size_t){});break;
        case 2:measure(N,"set_member_id",run,count,[&](size_t j){set(j,false);},verify);break;
        case 3:measure(N,"set_named",run,count,[&](size_t j){set(j,true);},verify);break;
    }}
        set(0,false);fixed=bind();auto bytes=[&](size_t){check(out==ref,"timed bytes");};auto read_ok=[&](size_t){check(sum==expected,"get mismatch");};for(int i=0;i<5;++i){switch((run+i)%5){
        case 0:measure(N,"get_member_id",run,count,[&](size_t){get(false);},read_ok);break;
        case 1:measure(N,"get_named",run,count,[&](size_t){get(true);},read_ok);break;
        case 2:measure(N,"encode_bind_each",run,count,[&](size_t){auto r=bind();check(plan.serialize(r.data(),N,w,out),"encode");},bytes);break;
        case 3:measure(N,"encode_prebound",run,count,[&](size_t){check(plan.serialize(fixed.data(),N,w,out),"encode");},bytes);break;
        case 4:measure(N,"encode_static",run,count,[&](size_t){check(plan.serialize(stat.data(),N,w,out),"encode");},bytes);break;
    }}}
}
int main(int argc,char** argv){try{check(argc==2,"usage: bench_dynamic_data --smoke|iterations");mixed_test();const std::string arg=argv[1];size_t count=4;if(arg!="--smoke"){check(!arg.empty()&&arg.find_first_not_of("0123456789")==std::string::npos,"count");auto n=std::stoull(arg);check(n>0&&n<=1000000,"range");count=static_cast<size_t>(n);}std::cout<<"members,path,run,iterations,mean_ns,median_ns,p99_ns,max_ns\n";bench<1>(count);bench<16>(count);bench<64>(count);return 0;}catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<'\n';return 1;}}
