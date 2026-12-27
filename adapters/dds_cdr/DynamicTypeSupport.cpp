#include "DynamicTypeSupport.hpp"
#include <type_traits>
#include "BuiltinExecutionTypeSupport.hpp"

namespace dds::xtypes::detail {


// 동일 타입과 진화 수신 모두 writer의 실제 표현으로 decoder를 확정한다.
// prepared_tx는 같은 layout의 불변 IR만 제공하며 RX 권한을 부여하지 않는다.
Status DynamicTypeSupport::bind_graph_receive(const ValueLayout& writer,const DynamicSupportOptions& options,
            const WirePlan* prepared_tx,OperationBudget& budget,DynamicDecoder& decoder,cdr::Encoding& expected) noexcept {
    if(!writer)return Status::InvalidArgument;
    if(!options.graph || !options.rx)return Status::Unsupported;
    WirePlan wire;
    if(prepared_tx){
        if(!*prepared_tx || prepared_tx->layout().identity()!=writer.identity())return Status::InvalidArgument;
        if(prepared_tx->profile().matches(*options.rx) && prepared_tx->map_profile()==options.rx_map)
            wire=*prepared_tx;
        else{
            const auto st=WirePlan::compile(prepared_tx->ir(),*options.rx,options.rx_map,budget,wire);
            if(st!=Status::Ok)return st;
        }
    }else{
        const auto st=WirePlan::compile(writer,*options.rx,options.rx_map,budget,wire);
        if(st!=Status::Ok)return st;
    }
    const auto st=PrimitiveDynamicSupport::bind_decoder(wire,writer,options.rx,options.rx_map,budget,decoder);
    if(st!=Status::Ok)return st;
    expected=encoding(wire.entry(wire.root()).extensibility,wire.profile().version);
    return Status::Ok;
}

Status DynamicTypeSupport::ReceivePlan::bind(const ValueLayout& writer,const ValueLayout& reader,
        const DynamicSupportOptions& receive,OperationBudget& budget,ReceivePlan& out) noexcept {
    if(!writer || !reader)return Status::InvalidArgument;
    if(!receive.rx || !receive.graph)return Status::Unsupported;
    ReceivePlan next;
    next.rx_=*receive.rx;
    if(receive.rx_frame){
        next.context_=DynamicTypeSupport::frame_context(*receive.rx_frame);
        if(!next.context_)return Status::Unsupported;
        if(next.rx_.valid() && next.rx_.max_bytes<4)return Status::LimitExceeded;
    }
    const bool exact=writer.identity()==reader.identity();
    if(!exact){
        const auto allowed=admit_sample_profile(reader,next.rx_,budget);
        if(allowed!=Status::Ok)return allowed;
    }
    auto st=DynamicTypeSupport::bind_graph_receive(writer,receive,nullptr,budget,next.decoder_,next.encoding_);
    if(st!=Status::Ok)return st;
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
    return decode_body(body,target,budget);
}

Status DynamicTypeSupport::ReceivePlan::decode_body(ByteView body,NativeData& target,
                                                    OperationBudget& budget) const noexcept {
    if(!conversion_)return decoder_.decode_exact(body,target,budget);
    // An invalid writer sample must never be repaired by reader try_construct.
    NativeData scratch;
    auto st=NativeConversion::create_writer_scratch(writer_,target,scratch_limits_,budget,scratch);
    if(st!=Status::Ok)return st;
    st=decoder_.decode_exact(body,scratch,budget);
    if(st!=Status::Ok)return st;
    return NativeConversion::execute(conversion_,target,scratch,budget);
}

Status DynamicTypeSupport::DecodePolicy::bind(const ValueLayout& writer,const ValueLayout& reader,
        const DataAccessLimits& limits,const std::vector<ReceiveProfile>& bare,
        const std::vector<ReceiveProfile>& framed,SampleFraming framing,
        OperationBudget& budget,DecodePolicy& out) noexcept {
    if(!writer || !reader)return Status::InvalidArgument;
    if(bare.size()>32 || framed.size()>32)return Status::LimitExceeded;
    const auto count=bare.size()+framed.size();
    auto st=budget.charge(count+bare.size()*bare.size()+framed.size()*framed.size(),count,count*sizeof(Entry));
    if(st!=Status::Ok)return st;
    try{
        DecodePolicy next;
        const auto prepare=[&](const auto& profiles,bool encapsulated,std::vector<Entry>& entries)->Status{
            entries.reserve(profiles.size());
            // Only XCDR2 has a map edition. The frame carries no edition bit,
            // so all framed XCDR2 entries for this writer must agree.
            std::optional<cdr::Xcdr2MapProfile> framed_map;
            for(const auto& profile:profiles){
                if(encapsulated && profile.body.version==cdr::CdrVersion::XCDR2){
                    if(framed_map && *framed_map!=profile.map)return Status::InvalidArgument;
                    framed_map=profile.map;
                }
                for(const auto& entry:entries)
                    if(entry.plan.rx_.version==profile.body.version && entry.plan.rx_.endian==profile.body.endian)
                        return Status::InvalidArgument;
                DynamicSupportOptions options{profile.body,profile.body,limits,true};
                options.rx_map=profile.map;
                if(encapsulated)options.rx_frame=framing;
                entries.push_back({ReceivePlan{},profile.map});
                const auto result=ReceivePlan::bind(writer,reader,options,budget,entries.back().plan);
                if(result!=Status::Ok)return result;
            }
            return Status::Ok;
        };
        st=prepare(bare,false,next.bare_);if(st!=Status::Ok)return st;
        st=prepare(framed,true,next.framed_);if(st!=Status::Ok)return st;
        out=std::move(next);
        return Status::Ok;
    }catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(const std::length_error&){return Status::LimitExceeded;}
     catch(...){return Status::Error;}
}

Status DynamicTypeSupport::DecodePolicy::validate_decode_policy(const ValidatedProfile& candidate) const noexcept {
    const auto st=validate_core_profile_support(candidate);
    if(st!=Status::Ok)return st;
    const auto layout=candidate.layout();
    if(!layout)return Status::Unsupported;
    const auto context=candidate.framing()?sample_frame_context(*candidate.framing()):std::nullopt;
    for(const auto& entry:context?framed_:bare_){
        const auto& plan=entry.plan;
        if(plan.writer_.identity()!=layout.identity() || plan.context_!=context ||
           plan.encoding_!=candidate.encoding() || !plan.rx_.matches(candidate.body()))continue;
        if(candidate.body().version==cdr::CdrVersion::XCDR2 && candidate.map_profile()!=entry.map)
            return Status::Unsupported;
        return Status::Ok;
    }
    return Status::Unsupported;
}

Status DynamicTypeSupport::DecodePolicy::decode_bare_exact(ByteView input,const ReceiveProfile& hint,
        NativeData& target,OperationBudget& budget) const noexcept {
    if(bare_.empty())return Status::Unsupported;
    const auto st=budget.charge(bare_.size(),0,0);if(st!=Status::Ok)return st;
    if(hint.map!=cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED && hint.map!=cdr::Xcdr2MapProfile::COUNTED)
        return Status::Unsupported;
    for(const auto& entry:bare_)
        if(entry.plan.rx_.matches(hint.body) &&
           (hint.body.version==cdr::CdrVersion::XCDR1 || entry.map==hint.map))
            return entry.plan.decode_exact(input,target,budget);
    return Status::Unsupported;
}

Status DynamicTypeSupport::DecodePolicy::decode_framed_exact(ByteView input,NativeData& target,
        OperationBudget& budget) const noexcept {
    if(framed_.empty())return Status::Unsupported;
    if(!input.data || input.size<4)return Status::Malformed;
    const auto context=*framed_.front().plan.context_;
    const auto debit=budget.charge(1+framed_.size(),0,4);if(debit!=Status::Ok)return debit;
    cdr::Encapsulation header;
    if(!cdr::inspect_encapsulation(input.data,input.size,context,header))return Status::Malformed;
    for(const auto& entry:framed_){
        const auto& plan=entry.plan;
        if(header.version!=plan.rx_.version || header.endian!=plan.rx_.endian)continue;
        if(!target || target.layout().identity()!=plan.reader_.identity())return Status::Precondition;
        ByteView body;
        const auto st=check_sample_frame(input,context,plan.rx_,plan.encoding_,header,body);
        if(st!=Status::Ok)return st;
        return plan.decode_body(body,target,budget);
    }
    return Status::Unsupported;
}

struct DynamicTypeSupport::State {
    std::string name;
    cdr::Encoding tx_encoding_=cdr::Encoding::PLAIN,rx_encoding_=cdr::Encoding::PLAIN;
    ValueLayout layout_;
    DynamicSupportOptions options_{{cdr::Endianness::LITTLE,0,0},{},{0,0,0,0}};
    DynamicEncoder encoder_;
    BoundKeyHash key_;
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
                    st=append_collection(access,child_instance->instance,collection_kind,max_chars,budget,candidate,true);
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
                                    std::size_t max_chars,OperationBudget& budget,std::string& candidate,
                                    bool depth_entered) noexcept {
        std::size_t count=0;
        auto st=access.collection_count(instance,count,budget);if(st!=Status::Ok)return st;
        // 현재 child instance에 결속된 원소 단위로 읽고 새 collection snapshot은 만들지 않는다.
        return append_list_tokens(count,max_chars,budget,candidate,
            [&](std::size_t i,std::string& output) noexcept {
                ValueInput value{};
                const auto read=access.collection_value(instance,i,value,budget);
                if(read!=Status::Ok)return read;
                return append_checked_element(value,kind,output,max_chars,budget);
            },depth_entered);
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
        if(!state_->options_.rx || !state_->options_.rx->matches(rx))return Status::Unsupported;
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
        if(!state_->options_.rx || !state_->options_.rx->matches(rx))return Status::Unsupported;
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

ValueLayout ValidatedProfile::layout() const noexcept {return layout_?*layout_:ValueLayout{};}

std::optional<cdr::WireContext> DynamicTypeSupport::frame_context(SampleFraming f) noexcept {
    return sample_frame_context(f);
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

Status DynamicTypeSupport::is_keyed(bool& out) const noexcept {
    if(!state_ || !state_->layout_)return Status::Precondition;
    out=state_->layout_.root_keyed();
    return Status::Ok;
}

Status DynamicTypeSupport::serialized_size(const ConstSampleRef& sample,OperationBudget& budget,std::size_t& out) const noexcept {
        const auto pin=lock_sample(sample);
        const auto* native=static_cast<const NativeData*>(pin.get());
        if(!native) return Status::Precondition;
        return state_->options_.tx_frame?framed_size(*native,budget,out)
                                       :size(*native,budget,out);
    }

Status DynamicTypeSupport::bound_profile(bool receive,ValidatedProfile& out) const noexcept {
    if(!state_)return Status::Precondition;
    const auto& options=state_->options_;
    if(receive && !options.rx)return Status::Unsupported;
    ValidatedProfile next;
    next.layout_=std::shared_ptr<const ValueLayout>(state_,&state_->layout_);
    next.body_=receive?*options.rx:options.tx;
    next.frame_=receive?options.rx_frame:options.tx_frame;
    next.encoding_=receive?state_->rx_encoding_:state_->tx_encoding_;
    if(options.graph && next.body_.version==cdr::CdrVersion::XCDR2)
        next.map_=receive?options.rx_map:options.tx_map;
    out=std::move(next);
    return Status::Ok;
}

Status DynamicTypeSupport::get_profile(ValidatedProfile& out) const noexcept {
    return bound_profile(false,out);
}

Status DynamicTypeSupport::get_receive_profile(ValidatedProfile& out) const noexcept {
    return bound_profile(true,out);
}

Status DynamicTypeSupport::prove_size(OperationBudget& budget,SizeProof& out) const noexcept {
    SizeProof next;
    auto st=get_profile(next.profile_);
    if(st!=Status::Ok)return st;
    next.ir_=semantic_ir();
    if(!next.ir_)return Status::Unsupported;
    if(next.ir_.layout().identity()!=next.profile_.layout().identity())return Status::Precondition;
    st=maximum_serialized_size(budget,next.maximum_);
    if(st!=Status::Ok)return st;
    out=std::move(next);
    return Status::Ok;
}

Status DynamicTypeSupport::maximum_serialized_size(OperationBudget& budget,GraphSizeBound& out) const noexcept {
        if(!state_)return Status::Precondition;
        return state_->options_.tx_frame?framed_maximum_size(budget,out)
                                       :maximum_size(budget,out);
    }

namespace {
Status prepare_key_binding(const ValueLayout& layout,const SerializationIR& ir,std::size_t cap,
                           OperationBudget& budget,BoundKeyHash& out) noexcept {
    CanonicalKeyProjection projection;
    const auto st=ir?CanonicalKeyProjection::lower(ir,cap,budget,projection):
                     CanonicalKeyProjection::lower(layout,cap,budget,projection);
    if(st!=Status::Ok)return st;
    return BoundKeyHash::bind(projection,layout,budget,out);
}
}

Status DynamicTypeSupport::get_key_hash(const ConstSampleRef& sample,OperationBudget& budget,KeyHash& out) const noexcept {
    if(!state_ || !state_->layout_.root_keyed())return Status::Precondition;
    const auto pin=lock_sample(sample);
    const auto* native=static_cast<const NativeData*>(pin.get());
    if(!native)return Status::Precondition;
    if(state_->key_)return state_->key_.calculate(*native,budget,out);
    const auto cap=budget.remaining().bytes;
    if(!cap)return Status::BudgetExceeded;
    BoundKeyHash once;
    const auto st=prepare_key_binding(state_->layout_,semantic_ir(),cap,budget,once);
    return st==Status::Ok?once.calculate(*native,budget,out):st;
}

Status DynamicTypeSupport::bind_key_hash(std::size_t byte_limit,OperationBudget& budget,BoundKeyHash& out) const noexcept {
        if(!binding_identity())return Status::Precondition;
        if(state_->key_ && byte_limit==state_->options_.key_hash_byte_limit){
            out=state_->key_;
            return Status::Ok;
        }
        return prepare_key_binding(layout(),semantic_ir(),byte_limit,budget,out);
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

Status DynamicTypeSupport::register_support_batch(TypeRegistry& registry,
        const std::vector<RegistrationRequest>& requests,
        const std::vector<std::shared_ptr<const DynamicTypeSupport>>& supports,
        OperationBudget& budget,std::vector<RegistrationToken>& out) noexcept {
    if(requests.empty() || requests.size()!=supports.size())return Status::InvalidArgument;
    try {
        using Pin=std::shared_ptr<const TypeSupport>;
        std::vector<Pin> frozen;
        if(supports.size()>frozen.max_size())return Status::LimitExceeded;
        auto st=budget.charge(supports.size(),supports.size(),sizeof(Pin)*supports.size());
        if(st!=Status::Ok)return st;
        frozen.reserve(supports.size());
        for(std::size_t i=0;i<supports.size();++i){
            const auto& item=supports[i];
            if(!item || !item->binding_identity() ||
               !item->layout().model_type().same_snapshot(requests[i].evidence.native()))
                return Status::Precondition;
            st=budget.charge(1,1,sizeof(DynamicTypeSupport));
            if(st!=Status::Ok)return st;
            frozen.push_back(std::make_shared<const DynamicTypeSupport>(*item));
        }
        return registry.register_verified_batch(requests,&frozen,false,budget,out);
    }catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(const std::length_error&){return Status::LimitExceeded;}
     catch(...){return Status::Error;}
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
        if((options.tx_frame && !frame_context(*options.tx_frame)) ||
           (options.rx_frame && (!options.rx || !frame_context(*options.rx_frame))))return Status::Unsupported;
        // The sample cap includes the four-octet header in both supported contexts.
        if((options.tx_frame && options.tx.valid() && options.tx.max_bytes<4) ||
           (options.rx_frame && options.rx && options.rx->valid() && options.rx->max_bytes<4))
            return Status::LimitExceeded;

        // 동일 layout에서 불변 본문 계획만 공유한다. RX 권한과 frame 검사는 항상 독립이다.
        const auto bind_pair=[&](auto tx) noexcept -> Status {
            using Plan=decltype(tx);
            constexpr bool graph=std::is_same_v<Plan,WirePlan>;
            Status st=Status::Error;
            if constexpr(graph)
                st=Plan::compile(layout,options.tx,options.tx_map,budget,tx);
            else
                st=Plan::compile(layout,options.tx,budget,tx);
            if(st!=Status::Ok)return st;
            st=DynamicEncoder::bind(tx,layout,budget,next.encoder_);
            if(st!=Status::Ok)return st;
            if constexpr(graph)
                next.tx_encoding_=encoding(tx.entry(tx.root()).extensibility,options.tx.version);
            if(!options.rx)return Status::Ok;

            if constexpr(graph){
                return bind_graph_receive(layout,options,&tx,budget,next.decoder_,next.rx_encoding_);
            }else{
                Plan rx=tx;
                if(!options.tx.matches(*options.rx)){
                    st=Plan::compile(layout,*options.rx,budget,rx);
                    if(st!=Status::Ok)return st;
                }
                return PrimitiveDynamicSupport::bind_decoder(rx,layout,options.rx,budget,next.decoder_);
            }
        };
        if(options.graph)return bind_pair(WirePlan{});
        if(FinalAggregatePlan::is_structure(layout))return bind_pair(FinalAggregatePlan{});
        return bind_pair(PrimitiveWirePlan{});
    }

Status DynamicTypeSupport::make_state(std::string_view name,const ValueLayout& layout,const DynamicSupportOptions& options,
                             OperationBudget& budget,std::shared_ptr<const State>& out) noexcept {
        State next;
        auto st=prepare(layout,options,budget,next);if(st!=Status::Ok)return st;
        if(options.key_hash_byte_limit && layout.root_keyed()){
            st=prepare_key_binding(layout,next.encoder_.semantic_ir(),options.key_hash_byte_limit,budget,next.key_);
            if(st!=Status::Ok)return st;
        }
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

Status register_builtin_types(TypeRegistry& registry,const BuiltinTypeSet& types,OperationBudget& budget,
                              std::vector<RegistrationToken>& out) noexcept {
    try{
        std::array<bool,4> seen{};
        std::vector<RegistrationRequest> batch;
        auto st=budget.charge(4,4,4*sizeof(RegistrationRequest));if(st!=Status::Ok)return st;
        batch.reserve(4);
        for(const auto& item:types){
            const auto index=static_cast<std::size_t>(item.kind);
            if(index>=seen.size() || seen[index])return Status::InvalidArgument;
            seen[index]=true;
            const auto& request=item.registration;
            st=budget.charge(1,1,request.name.size());if(st!=Status::Ok)return st;
            for(const auto& previous:batch)if(previous.name==request.name)return Status::InvalidArgument;
            ValueLayout layout;
            st=ValueLayout::compile(request.evidence.native(),budget,layout);if(st!=Status::Ok)return st;
            auto payload=layout.root();
            st=layout.resolve_alias(payload,budget);if(st!=Status::Ok)return st;
            const auto& nodes=*layout.nodes();
            const bool keyed=item.kind==BuiltinTypeKind::KeyedString || item.kind==BuiltinTypeKind::KeyedBytes;
            if(layout.root_keyed()!=keyed)return Status::InvalidArgument;
            if(keyed){
                const auto& structure=nodes[payload];
                if(structure.kind!=Kind::Structure || structure.slots.size()!=2)return Status::Unsupported;
                const auto& key=structure.slots[0];
                const auto& data=structure.slots[1];
                if(!key.key || key.optional || data.key || data.optional)return Status::InvalidArgument;
                auto key_node=key.child;
                st=layout.resolve_alias(key_node,budget);if(st!=Status::Ok)return st;
                if(nodes[key_node].kind!=Kind::String8)return Status::Unsupported;
                payload=data.child;
                st=layout.resolve_alias(payload,budget);if(st!=Status::Ok)return st;
            }
            if(item.kind==BuiltinTypeKind::String || item.kind==BuiltinTypeKind::KeyedString){
                if(nodes[payload].kind!=Kind::String8)return Status::Unsupported;
            }else{
                if(nodes[payload].kind!=Kind::Sequence || !nodes[payload].element)return Status::Unsupported;
                auto element=*nodes[payload].element;
                st=layout.resolve_alias(element,budget);if(st!=Status::Ok)return st;
                if(nodes[element].kind!=Kind::Byte)return Status::Unsupported;
            }
            batch.push_back(request);
        }
        return registry.register_batch(batch,budget,out);
    }catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(const std::length_error&){return Status::LimitExceeded;}
     catch(...){return Status::Error;}
}

} // namespace dds::xtypes::detail
