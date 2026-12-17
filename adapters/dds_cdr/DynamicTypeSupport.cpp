#include "DynamicTypeSupport.hpp"
#include "BuiltinExecutionTypeSupport.hpp"
#include "CollectionTypeSupportConversion.hpp"
#include "StructureTypeSupportConversion.hpp"

namespace dds::xtypes::detail {

namespace {
Status inspect_sample_frame(ByteView frame,cdr::WireContext context,const BarePrimitiveProfile& rx,
                            cdr::Encoding expected,OperationBudget& budget,ByteView& body) noexcept {
    if(!frame.data || frame.size<4)return Status::Malformed;
    if(frame.size>rx.max_bytes)return Status::LimitExceeded;
    const auto debit=budget.charge(1,0,4);if(debit!=Status::Ok)return debit;
    cdr::Encapsulation header;
    if(!cdr::inspect_encapsulation(frame.data,frame.size,context,header))return Status::Malformed;
    if(header.version!=rx.version || header.endian!=rx.endian || header.encoding!=expected)
        return Status::Unsupported;
    if(context==cdr::WireContext::RTPS && frame.size%4)return Status::Malformed;
    if(header.padding>3 || header.padding>frame.size-4)return Status::Malformed;
    const auto end=frame.size-header.padding;
    for(std::size_t i=end;i<frame.size;++i)if(frame.data[i]!=0)return Status::Malformed;
    body={frame.data+4,end-4};
    return Status::Ok;
}
} // namespace

Status DynamicTypeSupport::ReceivePlan::bind(const ValueLayout& writer,const ValueLayout& reader,
        const DynamicSupportOptions& receive,OperationBudget& budget,ReceivePlan& out) noexcept {
    if(!writer || !reader)return Status::InvalidArgument;
    if(!receive.rx || !receive.graph)return Status::Unsupported;
    ReceivePlan next;
    next.rx_=*receive.rx;
    if(receive.rx_frame){
        next.context_=DynamicTypeSupport::frame_context(*receive.rx_frame);
        if(!next.context_)return Status::Unsupported;
    }
    const bool exact=writer.identity()==reader.identity();
    if(!exact){
        const auto allowed=admit_sample_profile(reader,next.rx_,budget);
        if(allowed!=Status::Ok)return allowed;
    }
    WirePlan wire;
    auto st=WirePlan::compile(writer,next.rx_,receive.rx_map,budget,wire);
    if(st!=Status::Ok)return st;
    st=PrimitiveDynamicSupport::bind_decoder(wire,writer,receive.rx,receive.rx_map,budget,next.decoder_);
    if(st!=Status::Ok)return st;
    next.encoding_=DynamicTypeSupport::encoding(wire.entry(wire.root()).extensibility,next.rx_.version);
    if(!exact){
        // 검증한 writer wire profile을 사용하는 수신 계획에만 표현 근거를 전달한다.
        const auto version=next.rx_.version;
        if(version!=cdr::CdrVersion::XCDR1 && version!=cdr::CdrVersion::XCDR2)return Status::Unsupported;
        const auto representation=version==cdr::CdrVersion::XCDR2?RepresentationId::Xcdr2:RepresentationId::Xcdr1;
        st=NativeConversionPlan::make(reader,writer,budget,next.conversion_,representation);
        if(st!=Status::Ok)return st;
    }
    next.writer_=writer;next.reader_=reader;next.scratch_limits_=receive.limits;
    out=std::move(next);
    return Status::Ok;
}

Status DynamicTypeSupport::ReceivePlan::decode_exact(ByteView input,NativeData& target,
                                                      OperationBudget& budget) const noexcept {
    if(!reader_ || !target || target.layout().identity()!=reader_.identity())return Status::Precondition;
    ByteView body=input;
    if(context_){
        const auto st=inspect_sample_frame(input,*context_,rx_,encoding_,budget,body);
        if(st!=Status::Ok)return st;
    }else{
        if(input.size>rx_.max_bytes)return Status::LimitExceeded;
        if(input.size && !input.data)return Status::Malformed;
    }
    if(!conversion_)return decoder_.decode_exact(body,target,budget);
    // An invalid writer sample must never be repaired by reader try_construct.
    NativeData scratch;
    auto st=NativeData::create(writer_,{},scratch_limits_,budget,scratch);
    if(st!=Status::Ok)return st;
    st=decoder_.decode_exact(body,scratch,budget);
    if(st!=Status::Ok)return st;
    return NativeConversion::execute(conversion_,target,scratch,budget);
}

struct DynamicTypeSupport::State {
    std::string name;
    cdr::Encoding tx_encoding_=cdr::Encoding::PLAIN,rx_encoding_=cdr::Encoding::PLAIN;
    ValueLayout layout_;
    DynamicSupportOptions options_{{cdr::Endianness::LITTLE,0,0},{},{0,0,0,0}};
    DynamicEncoder encoder_;
    DynamicDecoder decoder_;
};

Status DynamicTypeSupport::create(const TypeRef& type,const DynamicSupportOptions& options,
                         OperationBudget& budget,DynamicTypeSupport& out) noexcept {
        ValueLayout layout;auto status=ValueLayout::compile(type,budget,layout);
        return status==Status::Ok?create(layout,options,budget,out):status;
    }

Status DynamicTypeSupport::create(const ValueLayout& layout,const DynamicSupportOptions& options,
                         OperationBudget& budget,DynamicTypeSupport& out) noexcept {
        std::shared_ptr<const State> state;
        const auto st=make_state({},layout,options,budget,state);
        if(st==Status::Ok)out=DynamicTypeSupport(std::move(state));
        return st;
    }

Status DynamicTypeSupport::create(std::string_view name,const TypeRef& type,const DynamicSupportOptions& options,
                         OperationBudget& budget,std::shared_ptr<const DynamicTypeSupport>& out) noexcept {
        if(name.empty())return Status::InvalidArgument;
        ValueLayout layout;
        const auto st=ValueLayout::compile(type,budget,layout);
        return st==Status::Ok?make_bound(name,layout,options,budget,out):st;
    }

const std::shared_ptr<NativeData>* DynamicTypeSupport::owning_root(const BindingDataReference& ref) noexcept {
        const auto* root=std::get_if<BindingDataReference::Root>(&ref.owner_);
        // nil, loan 및 무효 root는 공통 실행 경계에서 거부한다.
        return root && *root && **root?root:nullptr;
    }

Status DynamicTypeSupport::bind(std::string_view name,const BindingDataReference& data,const DynamicSupportOptions& options,
                       OperationBudget& budget,std::shared_ptr<const DynamicTypeSupport>& out,
                       OwnedSample& sample) noexcept {
        if(name.empty())return Status::InvalidArgument;
        const auto* root=owning_root(data);
        if(!root)return Status::Precondition;
        TypeRef type;
        auto st=data.view_type(type);if(st!=Status::Ok)return st;
        std::shared_ptr<const DynamicTypeSupport> support;
        st=make_bound(name,(*root)->layout(),options,budget,support);
        if(st!=Status::Ok)return st;
        OwnedSample candidate;
        // 기존 PSM DAT root의 소유를 공유한다. loan을 root로 승격하지 않는다.
        st=support->adopt_owned(*root,candidate);if(st!=Status::Ok)return st;
        sample=std::move(candidate);
        out=std::move(support);
        return Status::Ok;
    }

ValueLayout DynamicTypeSupport::layout() const noexcept {return state_?state_->layout_:ValueLayout{};}

SerializationIR DynamicTypeSupport::semantic_ir() const noexcept {return state_?state_->encoder_.semantic_ir():SerializationIR{};}

Status DynamicTypeSupport::create_sample(OperationBudget& budget,NativeData& out) const noexcept {
        return state_?NativeData::create(state_->layout_,{},state_->options_.limits,budget,out):Status::Precondition;
    }

Status DynamicTypeSupport::create_sample(OperationBudget& budget,BindingDataReference& out) const noexcept {
        NativeData next;auto status=create_sample(budget,next);
        return status==Status::Ok?BindingDataReference::make_root(std::move(next),budget,out):status;
    }

Status DynamicTypeSupport::bind(const BindingDataReference& ref,const DynamicSupportOptions& options,
                       OperationBudget& budget,DynamicTypeSupport& out) noexcept {
        const auto* root=owning_root(ref);
        if(!root)return Status::Precondition;
        TypeRef type;
        const auto status=ref.view_type(type);
        if(status!=Status::Ok) return status;
        return create((*root)->layout(),options,budget,out);
    }

Status DynamicTypeSupport::maximum_size(OperationBudget& budget,GraphSizeBound& out) const noexcept {
        return state_?state_->encoder_.maximum_size(budget,out):Status::Unsupported;
    }

Status DynamicTypeSupport::size(const NativeData& data,OperationBudget& budget,std::size_t& out) const noexcept {
        return state_?state_->encoder_.size(data,budget,out):Status::Precondition;
    }

Status DynamicTypeSupport::print_data(const NativeData& data,std::size_t max_chars,OperationBudget& budget,
                      std::string& out) const noexcept {
        if(!state_)return Status::Precondition;
        ConstBoundAccess access;
        auto st=data.bind_read(state_->layout_,access);if(st!=Status::Ok)return st;
        const auto& nodes=*state_->layout_.nodes();
        auto root=state_->layout_.root();
        st=resolve_print_node(nodes,root,budget);if(st!=Status::Ok)return st;
        const auto& shape=nodes[root];
        if(shape.kind==Kind::Array || shape.kind==Kind::Sequence){
            Kind element=Kind::None;
            st=diagnostic_collection_kind(nodes,shape,budget,element);if(st!=Status::Ok)return st;
            return print_collection(access,element,max_chars,budget,out);
        }
        if(shape.kind==Kind::Structure)return print_structure(access,root,max_chars,budget,out);
        ValueInput value{};
        st=access.read_root_value(value,budget);if(st!=Status::Ok)return st;
        std::string candidate;
        st=append_checked_field(value,shape.kind,candidate,max_chars,budget);
        if(st==Status::Ok)out.swap(candidate);
        return st;
    }

Status DynamicTypeSupport::resolve_print_node(const std::vector<LayoutNode>& nodes,std::uint32_t& index,
                                     OperationBudget& budget) noexcept {
        while(nodes[index].related){
            const auto charged=budget.charge(1,0,0);
            if(charged!=Status::Ok)return charged;
            index=*nodes[index].related;
        }
        return Status::Ok;
    }

Status DynamicTypeSupport::print_structure(const ConstBoundAccess& access,std::uint32_t node,std::size_t max_chars,
                           OperationBudget& budget,std::string& out) const noexcept {
        std::uint64_t instance=0;
        auto st=access.root_instance(instance);if(st!=Status::Ok)return st;
        std::string candidate;
        st=append_structure(access,instance,node,1,max_chars,budget,candidate);
        if(st==Status::Ok)out.swap(candidate);
        return st;
    }

Status DynamicTypeSupport::append_structure(const ConstBoundAccess& access,std::uint64_t instance,std::uint32_t node,
                            std::size_t depth,std::size_t max_chars,OperationBudget& budget,
                            std::string& candidate) const noexcept {
        if(depth>32)return Status::BudgetExceeded;
        DepthGuard guard(budget);
        if(guard.status()!=Status::Ok)return guard.status();
        auto st=append_diagnostic_text(candidate,"{",max_chars,budget);
        if(st!=Status::Ok)return st;
        const auto& nodes=*state_->layout_.nodes();
        bool first=true;
        for(const auto& field:nodes[node].slots){
            auto child=field.child;
            st=resolve_print_node(nodes,child,budget);if(st!=Status::Ok)return st;
            const auto& child_shape=nodes[child];
            const auto kind=child_shape.kind;
            const bool collection=kind==Kind::Array || kind==Kind::Sequence;
            Kind collection_kind=Kind::None;
            if(collection){
                st=diagnostic_collection_kind(nodes,child_shape,budget,collection_kind);
                if(st!=Status::Ok)return st;
            }else if(!diagnostic_number(kind) && kind!=Kind::String8 &&
                     kind!=Kind::String16 && kind!=Kind::Structure)return Status::Unsupported;
            const LayoutAddress address{state_->layout_.identity(),node,field.slot};
            bool present=true;
            if(field.optional){
                st=access.slot_present(instance,address,present,budget);
                if(st!=Status::Ok)return st;
            }
            st=append_member_label(candidate,field.member,first,max_chars,budget);
            if(st!=Status::Ok)return st;
            first=false;
            if(!present)st=append_diagnostic_text(candidate,"null",max_chars,budget,1);
            else if(kind==Kind::Structure || collection){
                std::optional<ConstBoundAccess::ChildLocation> child_instance;
                st=access.resolve_child_location(instance,address,child_instance,budget);
                if(st!=Status::Ok)return st;
                if(!child_instance)return Status::Error;
                if(collection){
                    if(depth>=32)return Status::BudgetExceeded;
                    DepthGuard nested(budget);
                    if(nested.status()!=Status::Ok)return nested.status();
                    st=append_collection(access,child_instance->instance,collection_kind,max_chars,budget,candidate);
                }else{
                    if(child_instance->node!=child)return Status::Error;
                    st=append_structure(access,child_instance->instance,child_instance->node,depth+1,max_chars,budget,candidate);
                }
            }else{
                ValueInput value{};
                st=access.read_slot(instance,address,value,budget);
                if(st!=Status::Ok)return st;
                st=append_checked_field(value,kind,candidate,max_chars,budget);
            }
            if(st!=Status::Ok)return st;
        }
        return append_diagnostic_text(candidate,"}",max_chars,budget);
    }

Status DynamicTypeSupport::append_checked_field(const ValueInput& value,Kind kind,std::string& candidate,
                                       std::size_t max_chars,OperationBudget& budget) noexcept {
        if(value.kind!=kind)return Status::Error;
        if(kind==Kind::String8){
            const auto* text=std::get_if<std::string>(&value.scalar);
            return text?append_text_token(*text,candidate,max_chars,budget):Status::Error;
        }
        if(kind==Kind::String16){
            const auto* text=std::get_if<std::u16string>(&value.scalar);
            return text?append_text_token(*text,candidate,max_chars,budget):Status::Error;
        }
        return append_checked_element(value,kind,candidate,max_chars,budget);
    }

bool DynamicTypeSupport::diagnostic_signed(Kind kind) noexcept {
        return kind==Kind::Int8 || kind==Kind::Int16 || kind==Kind::Int32 || kind==Kind::Int64;
    }

bool DynamicTypeSupport::diagnostic_number(Kind kind) noexcept {
        return kind==Kind::Float32 || kind==Kind::Float64 ||
            kind==Kind::Boolean || diagnostic_signed(kind) || kind==Kind::UInt8 ||
            kind==Kind::UInt16 || kind==Kind::UInt32 || kind==Kind::UInt64;
    }

Status DynamicTypeSupport::append_checked_element(const ValueInput& value,Kind kind,std::string& candidate,
                                         std::size_t max_chars,OperationBudget& budget) noexcept {
        if(value.kind!=kind)return Status::Error;
        if(kind==Kind::Boolean){
            const auto* boolean=std::get_if<bool>(&value.scalar);
            return boolean?append_diagnostic_scalar(*boolean,candidate,max_chars,budget):Status::Error;
        }
        if(kind==Kind::Float32){
            const auto* number=std::get_if<float>(&value.scalar);
            return number?append_diagnostic_scalar(*number,candidate,max_chars,budget):Status::Error;
        }
        if(kind==Kind::Float64){
            const auto* number=std::get_if<double>(&value.scalar);
            return number?append_diagnostic_scalar(*number,candidate,max_chars,budget):Status::Error;
        }
        if(diagnostic_signed(kind)){
            const auto* number=std::get_if<std::int64_t>(&value.scalar);
            return number?append_diagnostic_scalar(*number,candidate,max_chars,budget):Status::Error;
        }
        if(!diagnostic_number(kind))return Status::Unsupported;
        const auto* number=std::get_if<std::uint64_t>(&value.scalar);
        return number?append_diagnostic_scalar(*number,candidate,max_chars,budget):Status::Error;
    }

Status DynamicTypeSupport::diagnostic_collection_kind(const std::vector<LayoutNode>& nodes,const LayoutNode& collection,
                                             OperationBudget& budget,Kind& out) noexcept {
        if(!collection.element)return Status::Error;
        auto element=*collection.element;
        const auto st=resolve_print_node(nodes,element,budget);
        if(st!=Status::Ok)return st;
        const auto kind=nodes[element].kind;
        // DAT가 이미 검증하는 fixed-width 정수/Boolean holder의 배열 및 시퀀스만 출력한다.
        if(!diagnostic_number(kind))return Status::Unsupported;
        out=kind;
        return Status::Ok;
    }

Status DynamicTypeSupport::print_collection(const ConstBoundAccess& access,Kind kind,std::size_t max_chars,
                                   OperationBudget& budget,std::string& out) noexcept {
        std::uint64_t root=0;
        auto st=access.root_instance(root);if(st!=Status::Ok)return st;
        std::string candidate;
        st=append_collection(access,root,kind,max_chars,budget,candidate);
        if(st==Status::Ok)out.swap(candidate);
        return st;
    }

Status DynamicTypeSupport::append_collection(const ConstBoundAccess& access,std::uint64_t instance,Kind kind,
                                    std::size_t max_chars,OperationBudget& budget,std::string& candidate) noexcept {
        std::size_t count=0;
        auto st=access.collection_count(instance,count,budget);if(st!=Status::Ok)return st;
        // 현재 child instance에 결속된 원소 단위로 읽고 새 collection snapshot은 만들지 않는다.
        return append_list_tokens(count,max_chars,budget,candidate,
            [&](std::size_t i,std::string& output) noexcept {
                ValueInput value{};
                const auto read=access.collection_value(instance,i,value,budget);
                if(read!=Status::Ok)return read;
                return append_checked_element(value,kind,output,max_chars,budget);
            });
    }

Status DynamicTypeSupport::serialize(const NativeData& data,OperationBudget& budget,std::vector<std::uint8_t>& out) const noexcept {
        return state_?state_->encoder_.encode_atomic(data,budget,out):Status::Precondition;
    }

Status DynamicTypeSupport::serialize(const BindingDataReference& ref,OperationBudget& budget,std::vector<std::uint8_t>& out) const noexcept {
        const auto* root=owning_root(ref);
        return root?serialize(**root,budget,out):Status::Precondition;
    }

Status DynamicTypeSupport::serialize_into(const NativeData& data,MutableByteView output,OperationBudget& budget,
                          std::size_t& written) const noexcept {
        return serialize_into_checked(data,output,budget,written,
            [this](const NativeData& sample,OperationBudget& work,std::size_t& result) noexcept {
                return size(sample,work,result);
            },
            [this](const NativeData& sample,OperationBudget& work,std::vector<std::uint8_t>& bytes) noexcept {
                return serialize(sample,work,bytes);
            });
    }

Status DynamicTypeSupport::deserialize_bare_exact(ByteView input,const BarePrimitiveProfile& rx,NativeData& target,
                                  OperationBudget& budget) const noexcept {
        if(!state_) return Status::Precondition;
        if(!state_->options_.rx) return Status::Unsupported;
        const auto& p=*state_->options_.rx;
        if(p.endian!=rx.endian || p.version!=rx.version || p.max_bytes!=rx.max_bytes ||
            p.max_elements!=rx.max_elements) return Status::Unsupported;
        return state_->decoder_.decode_exact(input,target,budget);
    }

Status DynamicTypeSupport::deserialize_bare_exact(ByteView input,const BarePrimitiveProfile& rx,BindingDataReference& ref,
                                  OperationBudget& budget) const noexcept {
        const auto* root=owning_root(ref);
        return root?deserialize_bare_exact(input,rx,**root,budget):Status::Precondition;
    }

Status DynamicTypeSupport::deserialize_bare_prefix(ByteView input,const BarePrimitiveProfile& rx,NativeData& target,
                                   OperationBudget& budget,std::size_t& consumed) const noexcept {
        if(!state_)return Status::Precondition;
        if(!state_->options_.rx)return Status::Unsupported;
        const auto& p=*state_->options_.rx;
        if(p.endian!=rx.endian || p.version!=rx.version || p.max_bytes!=rx.max_bytes ||
            p.max_elements!=rx.max_elements)return Status::Unsupported;
        return state_->decoder_.decode_bare_prefix(input,target,budget,consumed);
    }

Status DynamicTypeSupport::framed_size(const NativeData& data,OperationBudget& budget,std::size_t& out) const noexcept {
        if(!state_)return Status::Precondition;
        if(!state_->options_.tx_frame)return Status::Unsupported;
        const auto context=frame_context(*state_->options_.tx_frame);
        if(!context)return Status::Unsupported;
        std::size_t body=0;
        const auto st=size(data,budget,body);
        return st==Status::Ok?framed_extent(state_->options_.tx.version,*context,body,state_->options_.tx.max_bytes,out):st;
    }

Status DynamicTypeSupport::framed_maximum_size(OperationBudget& budget,GraphSizeBound& out) const noexcept {
        if(!state_)return Status::Precondition;
        if(!state_->options_.tx_frame)return Status::Unsupported;
        const auto context=frame_context(*state_->options_.tx_frame);
        if(!context)return Status::Unsupported;
        GraphSizeBound bound;
        auto st=maximum_size(budget,bound);if(st!=Status::Ok)return st;
        if(bound.knowledge==GraphSizeBound::Knowledge::Exact){
            // 정렬된 frame 끝은 bare size에 단조이므로 달성 가능한 최대를 옮긴다.
            st=framed_extent(state_->options_.tx.version,*context,bound.bytes,
                (std::numeric_limits<std::size_t>::max)(),bound.bytes);
            if(st!=Status::Ok)return st;
        }
        out=bound;return Status::Ok;
    }

Status DynamicTypeSupport::serialize_framed(const NativeData& data,OperationBudget& budget,std::vector<std::uint8_t>& out) const noexcept {
        if(!state_)return Status::Precondition;
        if(!state_->options_.tx_frame)return Status::Unsupported;
        const auto context=frame_context(*state_->options_.tx_frame);if(!context)return Status::Unsupported;
        try {
            std::vector<std::uint8_t> body;auto st=serialize(data,budget,body);if(st!=Status::Ok)return st;
            const auto& profile=state_->options_.tx;
            std::size_t n=0;
            st=framed_extent(profile.version,*context,body.size(),profile.max_bytes,n);
            if(st!=Status::Ok)return st;
            st=budget.charge(1,0,n);if(st!=Status::Ok)return st;
            cdr::CdrBuffer buffer(profile.version,profile.endian,profile.max_bytes);
            if(!buffer.reserve_output(n) || !cdr::write_encapsulation(buffer,state_->tx_encoding_,*context) ||
               !buffer.write_bytes(body.data(),body.size()))return Status::Error;
            if(*context==cdr::WireContext::RTPS && !cdr::finish_rtps_encapsulation(buffer))return Status::Error;
            if(buffer.input_size()!=n)return Status::Error;
            std::vector<std::uint8_t> next;if(!buffer.exchange_output(next))return Status::Error;
            out.swap(next);return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}catch(...){return Status::Error;}
    }

Status DynamicTypeSupport::serialize_framed(const BindingDataReference& ref,OperationBudget& budget,
                            std::vector<std::uint8_t>& out) const noexcept {
        const auto* root=owning_root(ref);
        return root?serialize_framed(**root,budget,out):Status::Precondition;
    }

Status DynamicTypeSupport::deserialize_framed_prefix(ByteView input,std::size_t frame_bytes,NativeData& target,
                                     OperationBudget& budget,std::size_t& consumed) const noexcept {
        if(!state_)return Status::Precondition;
        if(!state_->options_.rx || !state_->options_.rx_frame)return Status::Unsupported;
        const auto context=frame_context(*state_->options_.rx_frame);if(!context)return Status::Unsupported;
        if(!input.data || frame_bytes<4 || frame_bytes>input.size)return Status::Malformed;
        const auto a=reinterpret_cast<std::uintptr_t>(&consumed);
        const auto overlaps=[&](const void* data,std::size_t n)noexcept {
            const auto b=reinterpret_cast<std::uintptr_t>(data);
            return n && (a>=b?a-b<n:b-a<sizeof(consumed));
        };
        if(overlaps(input.data,input.size) || overlaps(&target,sizeof(target)) || overlaps(&budget,sizeof(budget)))
            return Status::InvalidArgument;
        ByteView body{};
        auto st=inspect_sample_frame({input.data,frame_bytes},*context,*state_->options_.rx,
                                     state_->rx_encoding_,budget,body);
        if(st!=Status::Ok)return st;
        st=state_->decoder_.decode_exact(body,target,budget);
        if(st==Status::Ok)consumed=frame_bytes;
        return st;
    }

Status DynamicTypeSupport::deserialize_framed_exact(ByteView input,NativeData& target,OperationBudget& budget) const noexcept {
        std::size_t consumed=0;return deserialize_framed_prefix(input,input.size,target,budget,consumed);
    }

Status DynamicTypeSupport::deserialize_framed_exact(ByteView input,BindingDataReference& ref,
                                         OperationBudget& budget) const noexcept {
        const auto* root=owning_root(ref);
        return root?deserialize_framed_exact(input,**root,budget):Status::Precondition;
    }

Status DynamicTypeSupport::framed_extent(cdr::CdrVersion version,cdr::WireContext context,
                                std::size_t body,std::size_t limit,std::size_t& out) noexcept {
        cdr::CdrSizeCalculator size(version,limit);
        if(!size.encapsulation() || !size.bytes(body) ||
           (context==cdr::WireContext::RTPS && !size.finish_rtps_encapsulation()))
            return Status::LimitExceeded;
        out=size.size();return Status::Ok;
    }

std::optional<cdr::WireContext> DynamicTypeSupport::frame_context(SampleFraming f) noexcept {
        if(f==SampleFraming::CoreTable60)return cdr::WireContext::RTPS;
        if(f==SampleFraming::CoreTable39FourOctet)return cdr::WireContext::XTYPES;
        return std::nullopt;
    }

cdr::Encoding DynamicTypeSupport::encoding(cdr::Extensibility ext,cdr::CdrVersion version) noexcept {
        if(ext==cdr::Extensibility::MUTABLE)return cdr::Encoding::PARAMETER_LIST;
        if(ext==cdr::Extensibility::APPENDABLE && version==cdr::CdrVersion::XCDR2)return cdr::Encoding::DELIMITED;
        return cdr::Encoding::PLAIN;
    }

std::string_view DynamicTypeSupport::get_type_name() const noexcept {return state_?std::string_view(state_->name):std::string_view{};}

Status DynamicTypeSupport::create_data(OperationBudget& budget,OwnedSample& out) const noexcept {
        if(!binding_identity())return Status::Precondition;
        NativeData candidate;
        const auto status=create_sample(budget,candidate);
        if(status!=Status::Ok) return status;
        const auto work=budget.charge(1,1,sizeof(NativeData));
        if(work!=Status::Ok) return work;
        try {return adopt_owned(std::make_shared<NativeData>(std::move(candidate)),out);}
        catch(const std::bad_alloc&) {return Status::NoMemory;}
        catch(...) {return Status::Error;}
    }

Status DynamicTypeSupport::get(const ConstSampleRef& sample,const ValueSelector& selector,OperationBudget& budget,
               ValueInput& out) const noexcept {
        const auto pin=lock_sample(sample);
        const auto* native=static_cast<const NativeData*>(pin.get());
        return native?native->read(selector,out,budget):Status::Precondition;
    }

Status DynamicTypeSupport::set(const SampleRef& sample,const ValueSelector& selector,const ValueInput& input,
               OperationBudget& budget) const noexcept {
        const auto pin=lock_sample(sample);
        auto* native=static_cast<NativeData*>(pin.get());
        // 실제 selector·kind·권한 검증 및 변경은 기존 DAT storage에 위임한다.
        return native?native->write(selector,input,budget):Status::Precondition;
    }

Status DynamicTypeSupport::serialized_size(const ConstSampleRef& sample,OperationBudget& budget,std::size_t& out) const noexcept {
        const auto pin=lock_sample(sample);
        const auto* native=static_cast<const NativeData*>(pin.get());
        if(!native) return Status::Precondition;
        return state_->options_.tx_frame?framed_size(*native,budget,out)
                                       :size(*native,budget,out);
    }

Status DynamicTypeSupport::maximum_serialized_size(OperationBudget& budget,GraphSizeBound& out) const noexcept {
        if(!state_)return Status::Precondition;
        return state_->options_.tx_frame?framed_maximum_size(budget,out)
                                       :maximum_size(budget,out);
    }

Status DynamicTypeSupport::bind_key_hash(std::size_t byte_limit,OperationBudget& budget,BoundKeyHash& out) const noexcept {
        if(!binding_identity())return Status::Precondition;
        const auto native_layout=layout();
        CanonicalKeyProjection projection;
        const auto ir=semantic_ir();
        auto st=ir?CanonicalKeyProjection::lower(ir,byte_limit,budget,projection):
            CanonicalKeyProjection::lower(native_layout,byte_limit,budget,projection);
        if(st!=Status::Ok)return st;
        return BoundKeyHash::bind(projection,native_layout,budget,out);
    }

Status DynamicTypeSupport::calculate_key_hash(const BoundKeyHash& binding,const ConstSampleRef& sample,
                              OperationBudget& budget,KeyHash& out) const noexcept {
        const auto pin=lock_sample(sample);
        const auto* native=static_cast<const NativeData*>(pin.get());
        if(!native || !binding)return Status::Precondition;
        if(!binding.matches_layout(layout()))return Status::InvalidArgument;
        return binding.calculate(*native,budget,out);
    }

Status DynamicTypeSupport::serialize(const ConstSampleRef& sample,OperationBudget& budget,
                     std::vector<std::uint8_t>& out) const noexcept {
        const auto pin=lock_sample(sample);
        const auto* native=static_cast<const NativeData*>(pin.get());
        if(!native) return Status::Precondition;
        return state_->options_.tx_frame?serialize_framed(*native,budget,out)
                                       :serialize(*native,budget,out);
    }

Status DynamicTypeSupport::data_to_string(const ConstSampleRef& sample,std::size_t max_chars,OperationBudget& budget,
                          std::string& out) const noexcept {
        const auto pin=lock_sample(sample);
        const auto* native=static_cast<const NativeData*>(pin.get());
        return native?print_data(*native,max_chars,budget,out):Status::Precondition;
    }

Status DynamicTypeSupport::deserialize_from(const ValueLayout& writer,ByteView bytes,
        const SampleRef& sample,OperationBudget& budget) const noexcept {
    if(!writer)return Status::InvalidArgument;
    if(!state_)return Status::Precondition;
    const auto reader=layout();
    if(writer.identity()==reader.identity())return deserialize(bytes,sample,budget);
    const auto pin=lock_sample(sample);
    auto* native=static_cast<NativeData*>(pin.get());
    if(!native)return Status::Precondition;
    ReceivePlan plan;
    const auto st=ReceivePlan::bind(writer,reader,state_->options_,budget,plan);
    if(st!=Status::Ok)return st;
    return plan.decode_exact(bytes,*native,budget);
}

Status DynamicTypeSupport::deserialize(ByteView bytes,const SampleRef& sample,OperationBudget& budget) const noexcept {
        const auto pin=lock_sample(sample);
        auto* native=static_cast<NativeData*>(pin.get());
        if(!native) return Status::Precondition;
        if(state_->options_.rx_frame) return deserialize_framed_exact(bytes,*native,budget);
        if(!state_->options_.rx) return Status::Unsupported;
        return deserialize_bare_exact(bytes,*state_->options_.rx,*native,budget);
    }

Status DynamicTypeSupport::register_execution(TypeRegistry& registry,std::string_view name,
            const OrdinaryRegistrationEvidence& evidence,std::shared_ptr<const DynamicTypeSupport> support,
            OperationBudget& budget,RegistrationToken& out) noexcept {
        // 타입 이름·root hash만으로 실행을 부여하지 않는다. 실행 계획이 같은 native snapshot에 묶여야 한다.
        if(!support || !support->binding_identity() || !support->layout().model_type().same_snapshot(evidence.native()))
            return Status::Precondition;
        // bare value handle도 같은 클래스다. caller가 가진 mutable alias의 재대입으로
        // 등록된 실행이 바뀌지 않도록 동일 immutable State를 pin하는 const 복사본을 발행한다.
        const auto debit=budget.charge(1,1,sizeof(DynamicTypeSupport));
        if(debit!=Status::Ok)return debit;
        try {
            auto frozen=std::make_shared<const DynamicTypeSupport>(*support);
            return registry.register_verified(name,evidence,std::move(frozen),budget,out);
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

Status DynamicTypeSupport::copy_data(const ConstSampleRef& source,const SampleRef& target,OperationBudget& budget) const noexcept {
        const auto source_pin=lock_sample(source);
        const auto target_pin=lock_sample(target);
        const auto* input=static_cast<const NativeData*>(source_pin.get());
        auto* output=static_cast<NativeData*>(target_pin.get());
        return input && output?output->copy_same_layout(*input,budget):Status::Precondition;
    }

Status DynamicTypeSupport::convert_from(const DynamicTypeSupport& source_support,const ConstSampleRef& source,
                        const SampleRef& target,OperationBudget& budget) const noexcept {
        const auto source_pin=source_support.lock_sample(source);
        const auto target_pin=lock_sample(target);
        const auto* native_source=static_cast<const NativeData*>(source_pin.get());
        auto* native_target=static_cast<NativeData*>(target_pin.get());
        if(!native_source || !native_target) return Status::Precondition;
        if(native_source==native_target) return Status::InvalidArgument;
        NativeConversionPlan plan;
        const auto planned=NativeConversionPlan::make(layout(),source_support.layout(),
            budget,plan);
        if(planned!=Status::Ok) return planned;
        // 동일 stage의 정책 판정/검증/commit으로 완성 전 대상 표본을 변경하지 않는다.
        return NativeConversion::execute(plan,*native_target,*native_source,budget);
    }

bool DynamicTypeSupport::graph_enabled() const noexcept {return state_ && state_->options_.graph;}

Status DynamicTypeSupport::prepare(const ValueLayout& layout,const DynamicSupportOptions& options,
                          OperationBudget& budget,State& next) noexcept {
        next.layout_=layout;next.options_=options;
        Status status=Status::Error;
        if((options.tx_frame && !frame_context(*options.tx_frame)) ||
           (options.rx_frame && (!options.rx || !frame_context(*options.rx_frame))))return Status::Unsupported;
        // 명시 root kind dispatch. 지원 실패를 다른 profile로 fallback하지 않는다.
        if(options.graph) {
            WirePlan plan;
            status=WirePlan::compile(layout,options.tx,options.tx_map,budget,plan);if(status!=Status::Ok) return status;
            next.tx_encoding_=encoding(plan.entry(plan.root()).extensibility,options.tx.version);
            status=DynamicEncoder::bind(plan,layout,budget,next.encoder_);if(status!=Status::Ok) return status;
            if(options.rx) {
                WirePlan rx;
                // TX/RX plan은 source IR을 공유하되 표현과 decode admission은 따로 검증한다.
                status=WirePlan::compile(plan.ir(),*options.rx,options.rx_map,budget,rx);if(status!=Status::Ok) return status;
                next.rx_encoding_=encoding(rx.entry(rx.root()).extensibility,options.rx->version);
                status=PrimitiveDynamicSupport::bind_decoder(rx,layout,options.rx,options.rx_map,budget,next.decoder_);
                if(status!=Status::Ok) return status;
            }
        } else if(FinalAggregatePlan::is_structure(layout)) {
            FinalAggregatePlan plan;
            status=FinalAggregatePlan::compile(layout,options.tx,budget,plan);
            if(status!=Status::Ok) return status;
            status=DynamicEncoder::bind(plan,layout,budget,next.encoder_);
            if(status!=Status::Ok) return status;
            if(options.rx) {
                FinalAggregatePlan rx;
                status=FinalAggregatePlan::compile(layout,*options.rx,budget,rx);
                if(status!=Status::Ok) return status;
                status=PrimitiveDynamicSupport::bind_decoder(rx,layout,options.rx,budget,next.decoder_);
                if(status!=Status::Ok) return status;
            }
        } else {
            PrimitiveWirePlan plan;
            status=PrimitiveWirePlan::compile(layout,options.tx,budget,plan);
            if(status!=Status::Ok) return status;
            status=DynamicEncoder::bind(plan,layout,budget,next.encoder_);
            if(status!=Status::Ok) return status;
            if(options.rx) {
                PrimitiveWirePlan rx;
                status=PrimitiveWirePlan::compile(layout,*options.rx,budget,rx);
                if(status!=Status::Ok) return status;
                status=PrimitiveDynamicSupport::bind_decoder(rx,layout,options.rx,budget,next.decoder_);
                if(status!=Status::Ok) return status;
            }
        }
        return Status::Ok;
    }

Status DynamicTypeSupport::make_state(std::string_view name,const ValueLayout& layout,const DynamicSupportOptions& options,
                             OperationBudget& budget,std::shared_ptr<const State>& out) noexcept {
        State next;
        auto st=prepare(layout,options,budget,next);if(st!=Status::Ok)return st;
        // named 경로는 기존 name debit 유지. bare 경로의 새 shared State는 별도 debit.
        st=budget.charge(1,1,name.empty()?sizeof(State):name.size());if(st!=Status::Ok)return st;
        try {
            if(!name.empty())next.name.assign(name.data(),name.size());
            auto candidate=std::make_shared<const State>(std::move(next));
            out=std::move(candidate);
            return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(...) {return Status::Error;}
    }

Status DynamicTypeSupport::make_bound(std::string_view name,const ValueLayout& layout,const DynamicSupportOptions& options,
                             OperationBudget& budget,std::shared_ptr<const DynamicTypeSupport>& out) noexcept {
        std::shared_ptr<const State> state;
        const auto st=make_state(name,layout,options,budget,state);if(st!=Status::Ok)return st;
        try {
            auto candidate=std::shared_ptr<const DynamicTypeSupport>(new DynamicTypeSupport(std::move(state)));
            out=std::move(candidate);
            return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

DynamicTypeSupport::DynamicTypeSupport(std::shared_ptr<const State> state) noexcept:state_(std::move(state)) {}

std::shared_ptr<const void> DynamicTypeSupport::binding_identity() const noexcept {
        return state_ && !state_->name.empty()?state_:std::shared_ptr<const State>{};
    }

// 공통 typed conversion의 비템플릿 admission / path 구현.
Status ScalarTypeSupportConversion::check_root(const ValueLayout& layout,Kind kind,OperationBudget& budget) noexcept {
        auto root=layout.root();
        const auto st=layout.resolve_alias(root,budget);if(st!=Status::Ok)return st;
        return (*layout.nodes())[root].kind==kind?Status::Ok:Status::InvalidArgument;
    }

Status CollectionTypeSupportConversion::check_collection(const ValueLayout& layout,Kind shape,Kind kind,std::size_t extent,
                                   OperationBudget& budget) noexcept {
        auto root=layout.root();
        auto st=layout.resolve_alias(root,budget);if(st!=Status::Ok)return st;
        const auto& nodes=*layout.nodes();
        const auto& collection=nodes[root];
        if(collection.kind!=shape || !collection.element)return Status::InvalidArgument;
        if(shape==Kind::Array && (collection.dimensions.size()!=1 || collection.dimensions.front()!=extent))
            return Status::InvalidArgument;
        auto element=*collection.element;
        st=layout.resolve_alias(element,budget);if(st!=Status::Ok)return st;
        return nodes[element].kind==kind?Status::Ok:Status::InvalidArgument;
    }

Status StructureTypeSupportConversion::resolve_member(const ValueLayout& layout,std::uint32_t node,MemberId member,
                                 OperationBudget& budget,LayoutAddress& address,
                                 LayoutMemberDeclaration& declaration,const StructSpec*& owner) noexcept {
        LayoutAddress candidate{};
        auto st=layout.resolve_structure_member(node,member,budget,candidate);
        if(st!=Status::Ok)return st;
        LayoutMemberDeclaration site;
        st=layout.structure_member_declaration(candidate,budget,site);
        if(st!=Status::Ok)return st;
        const auto* definition=std::get_if<StructSpec>(&site.owner.spec());
        if(!definition || site.index>=definition->members.size() ||
           definition->members[site.index].id!=member)return Status::Error;
        address=candidate;
        declaration=std::move(site);
        owner=definition;
        return Status::Ok;
    }

Status StructureTypeSupportConversion::select_child(const ValueLayout& layout,std::uint32_t parent_node,MemberId member,
                               OperationBudget& budget,SelectedChild& out) noexcept {
        LayoutAddress address{};
        LayoutMemberDeclaration declaration;
        const StructSpec* owner=nullptr;
        auto st=resolve_member(layout,parent_node,member,budget,address,declaration,owner);
        if(st!=Status::Ok)return st;
        const auto& parent=owner->members[declaration.index];
        if(parent.key || parent.external || parent.non_serialized)return Status::Unsupported;
        auto type=declaration.owner.related(parent.type);
        auto node=(*layout.nodes())[address.node].slots[address.slot].child;
        st=resolve_declared_node(layout,type,node,budget);if(st!=Status::Ok)return st;
        if(!std::holds_alternative<StructSpec>(type.spec()) ||
           (*layout.nodes())[node].kind!=Kind::Structure)return Status::Unsupported;
        out={address,std::move(type),node,parent.optional};
        return Status::Ok;
    }

Status StructureTypeSupportConversion::walk_edit_path(StagedWrite& candidate,const SelectedChild* selected,std::size_t count,
                                 bool create_terminal,OperationBudget& budget,std::uint64_t& out) noexcept {
        if(count && !selected)return Status::InvalidArgument;
        std::uint64_t instance=0;
        auto st=candidate.root_instance(instance);if(st!=Status::Ok)return st;
        for(std::size_t i=0;i<count;++i){
            const auto& step=selected[i];
            std::uint64_t child=0;
            st=candidate.prepare_structure_child(instance,step.address,step.node,child,budget,
                                                 create_terminal && i+1==count);
            if(st!=Status::Ok)return st;
            instance=child;
        }
        out=instance;return Status::Ok;
    }

Status StructureTypeSupportConversion::clear_and_commit(StagedWrite& candidate,const SelectedChild* selected,
                                   std::size_t count,OperationBudget& budget) noexcept {
        if(!selected || !count)return Status::InvalidArgument;
        const auto& leaf=selected[count-1];
        if(!leaf.optional)return Status::Precondition;
        std::uint64_t parent=0;
        auto st=walk_edit_path(candidate,selected,count-1,false,budget,parent);
        if(st!=Status::Ok)return st;
        st=candidate.clear_structure_child(parent,leaf.address,leaf.node,budget);
        return st==Status::Ok?candidate.commit_checked(budget):st;
    }

Status StructureTypeSupportConversion::read_path_instance(const ConstBoundAccess& access,const SelectedChild* selected,
                                     std::size_t count,bool allow_absent_terminal,OperationBudget& budget,
                                     std::optional<std::uint64_t>& out) noexcept {
        if(!selected || !count)return Status::InvalidArgument;
        std::uint64_t instance=0;
        auto st=access.root_instance(instance);if(st!=Status::Ok)return st;
        for(std::size_t i=0;i<count;++i){
            const auto& step=selected[i];
            std::optional<ConstBoundAccess::ChildLocation> child;
            st=access.resolve_child_location(instance,step.address,child,budget);if(st!=Status::Ok)return st;
            if(!child){
                if(!step.optional)return Status::Error;
                if(!allow_absent_terminal || i+1!=count)return Status::NotFound;
                out.reset();return Status::Ok;
            }
            if(step.node!=child->node)return Status::Error;
            instance=child->instance;
        }
        out=instance;return Status::Ok;
    }

Status StructureTypeSupportConversion::select_path(const ValueLayout& layout,const std::vector<MemberId>& path,
                              OperationBudget& budget,std::vector<SelectedChild>& out) noexcept {
        if(path.empty())return Status::InvalidArgument;
        if(path.size()>budget.remaining().depth)return Status::BudgetExceeded;
        if(path.size()>(std::numeric_limits<std::size_t>::max)()/sizeof(SelectedChild))return Status::LimitExceeded;
        auto st=budget.charge(path.size(),path.size(),path.size()*sizeof(SelectedChild));
        if(st!=Status::Ok)return st;
        try{
            std::vector<SelectedChild> candidate;
            candidate.reserve(path.size());
            auto node=layout.root();
            for(auto member:path){
                SelectedChild step;
                st=select_child(layout,node,member,budget,step);
                if(st!=Status::Ok)return st;
                node=step.node;
                candidate.push_back(std::move(step));
            }
            out.swap(candidate);
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

Status StructureTypeSupportConversion::resolve_declared_node(const ValueLayout& layout,TypeRef& type,std::uint32_t& resolved,
                                        OperationBudget& budget) noexcept {
        if(!layout || !type)return Status::InvalidArgument;
        const auto& nodes=*layout.nodes();
        auto node=resolved;
        auto declared=type;
        // 각 alias edge의 두 좌표계가 실제 원본 선언을 가리키는지 확인한다.
        // 실패 시 호출자의 type/node는 변경하지 않는다.
        for(;;){
            if(node>=nodes.size() || !layout.matches_declared_node(node,declared) ||
                nodes[node].kind!=binding_kind(declared.spec()))return Status::Error;
            const auto* alias=std::get_if<AliasSpec>(&declared.spec());
            if(!alias){
                if(nodes[node].related)return Status::Error;
                type=std::move(declared);
                resolved=node;
                return Status::Ok;
            }
            const auto debit=budget.charge(1,0,0);if(debit!=Status::Ok)return debit;
            if(!nodes[node].related)return Status::Error;
            node=*nodes[node].related;
            declared=declared.related(alias->base);
        }
    }

bool StructureTypeSupportConversion::matching_profile(AggregateExt ext,StaticAggregateFraming framing,bool native_graph) noexcept {
        switch(framing){
        case StaticAggregateFraming::Bare:return ext==AggregateExt::Final;
        case StaticAggregateFraming::PlainAppendableExact:
        case StaticAggregateFraming::DelimitedExact:return ext==AggregateExt::Appendable && native_graph;
        }
        return false;
    }

// 지원되는 단일 builtin String 등록은 기존 support 실행 소유자가 구현한다.
Status register_builtin_string(TypeRegistry& registry,std::string_view physical_name,
                                      const OrdinaryRegistrationEvidence& evidence,const DynamicSupportOptions& options,
                                      OperationBudget& budget,RegistrationToken& out) noexcept {
    if(physical_name.empty() || !evidence.native()) return Status::InvalidArgument;
    try {
        auto string_type=evidence.native();
        for(;;) {
            const auto work=budget.charge(1,0,0);
            if(work!=Status::Ok) return work;
            const auto* alias=std::get_if<AliasSpec>(&string_type.spec());
            if(!alias) break;
            string_type=string_type.related(alias->base);
        }
        if(binding_kind(string_type.spec())!=Kind::String8) return Status::Unsupported;
        std::shared_ptr<const DynamicExecutionTypeSupport> support;
        const auto status=DynamicExecutionTypeSupport::create(physical_name,evidence.native(),options,budget,support);
        if(status!=Status::Ok) return status;
        return DynamicExecutionTypeSupport::register_execution(registry,physical_name,evidence,std::move(support),budget,out);
    } catch(const std::bad_alloc&) {return Status::NoMemory;}
      catch(const std::length_error&) {return Status::LimitExceeded;}
      catch(...) {return Status::Error;}
}

} // namespace dds::xtypes::detail
