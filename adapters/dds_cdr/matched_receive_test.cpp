#include "DynamicTypeSupport.hpp"
#include "../../tests/allocation_failure_fixture.hpp"
using namespace dds::xtypes::detail;
static OperationBudget enough(){return OperationBudget({100000000,100000000,64,1000000000});}
constexpr DataAccessLimits cap{1,0,0,1024*1024};
int main(){
    // A matched receive is scoped to one writer layout and one immutable
    // reader binding. Never borrow the reader TX profile or skip conversion.
    for(bool framed:{false,true}){
        auto work=enough();
        TypeArenaBuilder wb({{3,4},10000}),rb({{2,4},10000});
        for(unsigned i=0;i<3;++i)wb.reserve_node();
        for(unsigned i=0;i<2;++i)rb.reserve_node();
        wb.define_node(0,StringSpec{Kind::String8,16});
        wb.define_node(1,PrimitiveSpec{Kind::Int32});
        wb.define_node(2,StructSpec{"Packet",AggregateExt::Appendable,{},{
            {1,"text",0,false,false,false,true},{2,"tail",1}}});
        rb.define_node(0,StringSpec{Kind::String8,3});
        rb.define_node(1,StructSpec{"Packet",AggregateExt::Appendable,{},{
            {1,"text",0,false,false,false,false,TryConstruct::Trim}}});
        const TypeRef reader(rb.freeze(),1);
        const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,1024,32,dds::cdr::CdrVersion::XCDR2};
        DynamicSupportOptions options{profile,profile,cap,true};
        if(framed)options.tx_frame=options.rx_frame=SampleFraming::CoreTable60;
        DynamicTypeSupport tx;
        std::shared_ptr<const DynamicTypeSupport> rx,other;
        check(DynamicTypeSupport::create(TypeRef(wb.freeze(),2),options,work,tx)==Status::Ok);
        check(DynamicTypeSupport::create("Packet",reader,options,work,rx)==Status::Ok);
        auto distinct=options;
        distinct.limits={2,0,0,1024*1024};
        check(DynamicTypeSupport::create("Packet",reader,distinct,work,other)==Status::Ok);
        NativeData source;
        OwnedSample target;
        SampleRef dst;
        ConstSampleRef read;
        check(tx.create_sample(work,source)==Status::Ok);
        check(rx->create_data(work,target)==Status::Ok);
        check(rx->borrow_data(target,dst)==Status::Ok && rx->borrow_data(target,read)==Status::Ok);
        const ValueSelector path{{MemberSelector{1}}};
        const auto writer=tx.layout();
        DynamicTypeSupport::MatchedReceive match;
        check(rx->deserialize_matched(match,writer,{},dst,work)==Status::Precondition);
        check(rx->prepare_receive_from(writer,work,match)==Status::Ok);
        OperationBudget denied({0,0,0,0});
        check(rx->prepare_receive_from(writer,denied,match)==Status::BudgetExceeded);
        for(const auto& value:{std::string("abcdef"),std::string("xyz789")}){
            check(source.write(path,{Kind::String8,value},work)==Status::Ok);
            std::vector<std::uint8_t> bytes;
            check((framed?tx.serialize_framed(source,work,bytes):tx.serialize(source,work,bytes))==Status::Ok);
            const ByteView input{bytes.data(),bytes.size()};
            check(other->deserialize_matched(match,writer,input,dst,work)==Status::Precondition);
            check(rx->deserialize_matched(match,rx->layout(),input,dst,work)==Status::Precondition);
            check(rx->deserialize_matched(match,writer,input,dst,work)==Status::Ok);
            check(rx->deserialize_matched(match,writer,{bytes.data(),bytes.size()-1},dst,work)!=Status::Ok);
            check(rx->deserialize_matched(match,writer,input,dst,denied)==Status::BudgetExceeded);
            ValueInput actual{};
            check(rx->get(read,path,work,actual)==Status::Ok &&
                  std::get<std::string>(actual.scalar)==value.substr(0,3));
        }
        std::vector<std::uint8_t> payload;
        check((framed?tx.serialize_framed(source,work,payload):tx.serialize(source,work,payload))==Status::Ok);
        const ByteView packet{payload.data(),payload.size()};
        check(rx->prepare_receive_from({},work,match)==Status::InvalidArgument);
        check(rx->deserialize_matched(match,{},packet,dst,work)==Status::InvalidArgument);
        check(rx->deserialize_matched(match,writer,packet,{},work)==Status::Precondition);
        OwnedSample foreign;
        SampleRef foreign_ref;
        check(other->create_data(work,foreign)==Status::Ok);
        check(other->borrow_data(foreign,foreign_ref)==Status::Ok);
        check(rx->deserialize_matched(match,writer,packet,foreign_ref,work)==Status::Precondition);
        check(other->deserialize_matched(match,writer,packet,foreign_ref,work)==Status::Precondition);
        auto tx_only=options;
        tx_only.rx.reset();tx_only.rx_frame.reset();
        std::shared_ptr<const DynamicTypeSupport> no_rx;
        check(DynamicTypeSupport::create("Packet",reader,tx_only,work,no_rx)==Status::Ok);
        check(no_rx->prepare_receive_from(writer,work,match)==Status::Unsupported);
        check(tx.prepare_receive_from(writer,work,match)==Status::Precondition);
        check(rx->deserialize_matched(match,writer,packet,dst,work)==Status::Ok);
        auto bad=payload;
        bad.push_back(0x11);
        check(rx->deserialize_matched(match,writer,{bad.data(),bad.size()},dst,work)!=Status::Ok);
        if(framed){
            bad=payload;bad.front()=0xff;
            check(rx->deserialize_matched(match,writer,{bad.data(),bad.size()},dst,work)!=Status::Ok);
        }
        ValueInput stable{};
        check(rx->get(read,path,work,stable)==Status::Ok && std::get<std::string>(stable.scalar)=="xyz");
        DynamicTypeSupport::MatchedReceive old;
        check(other->prepare_receive_from(writer,work,old)==Status::Ok);
        foreign=OwnedSample{};
        foreign_ref=SampleRef{};
        other.reset();
        check(rx->deserialize_matched(old,writer,packet,dst,work)==Status::Precondition);
        // A named binding to an existing PSM root must keep its own identity,
        // even when that root and the original reader share a layout.
        BindingDataReference root;
        check(rx->create_sample(work,root)==Status::Ok);
        std::shared_ptr<const DynamicTypeSupport> bound;
        OwnedSample adopted;
        SampleRef ref;
        check(DynamicTypeSupport::bind("Packet",root,options,work,bound,adopted)==Status::Ok);
        check(bound->borrow_data(adopted,ref)==Status::Ok);
        check(bound->deserialize_matched(match,writer,packet,ref,work)==Status::Precondition);
        DynamicTypeSupport::MatchedReceive prepared;
        check(bound->prepare_receive_from(writer,work,prepared)==Status::Ok);
        check(bound->deserialize_matched(prepared,writer,packet,ref,work)==Status::Ok);
        // A failed replacement must leave the original writer usable.
        ValueLayout alternate;
        check(ValueLayout::compile(writer.model_type(),work,alternate)==Status::Ok);
        check(alternate.identity()!=writer.identity());
        for(unsigned k=0;k<512;++k){
            Status st;
            {FailAllocation fail(k);st=rx->prepare_receive_from(alternate,work,match);}
            if(st==Status::Ok){
                check(k>0);
                check(rx->deserialize_matched(match,writer,packet,dst,work)==Status::Precondition);
                check(rx->deserialize_matched(match,alternate,packet,dst,work)==Status::Ok);
                break;
            }
            check(rx->deserialize_matched(match,writer,packet,dst,work)==Status::Ok);
            check(k!=511);
        }
        check(rx->prepare_receive_from(rx->layout(),work,match)==Status::Ok);
        // A prepared exact-layout match delegates to the existing decoder.
        std::vector<std::uint8_t> exact;
        check(rx->serialize(read,work,exact)==Status::Ok);
        check(rx->deserialize_matched(match,rx->layout(),{exact.data(),exact.size()},dst,work)==Status::Ok);
        target=OwnedSample{};
        check(rx->deserialize_matched(match,rx->layout(),{exact.data(),exact.size()},dst,work)==Status::Precondition);
    }
}
