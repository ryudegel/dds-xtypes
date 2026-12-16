#include <dds/xtypes/detail/NativeData.hpp>

namespace dds::xtypes::detail {

// Bound reads, loan authority and staged writes share the original DAT owner.
template<class Variant>
Status ConstBoundAccess::text_units(const Variant& value,Kind kind,std::size_t& out,
                             OperationBudget& budget) noexcept {
        std::size_t count=0;
        if(kind==Kind::String8) {
            const auto* text=std::get_if<NativeData::Text8>(&value);
            if(!text) return Status::Error;
            count=text->size();
        } else if(kind==Kind::String16) {
            const auto* text=std::get_if<NativeData::Text16>(&value);
            if(!text) return Status::Error;
            count=text->size();
        } else return Status::Unsupported;
        const auto status=budget.charge(1,0,0);
        if(status==Status::Ok) out=count;
        return status;
    }

Status ConstBoundAccess::read_bitfield(std::uint64_t instance,std::uint32_t position,ValueInput& out,
                         OperationBudget& budget) const noexcept {
        if(!valid()) return Status::Precondition;
        return NativeData::read_bitfield_at(*control_->payload,instance,position,out,budget);
    }

Status ConstBoundAccess::read_root_value(ValueInput& out,OperationBudget& budget) const noexcept {
        if (!valid()) return Status::Precondition;
        return NativeData::read_scalar(*control_,out,budget);
    }

Status ConstBoundAccess::slot_present(std::uint64_t instance,LayoutAddress address,bool& out,OperationBudget& budget) const noexcept {
        if (!valid()) return Status::Precondition;
        const auto* record=NativeData::record_at(*control_->payload,instance);
        if (!record) return Status::NotFound;
        if (!NativeData::matches_slot(*control_->payload,*record,address)) return Status::InvalidArgument;
        const auto debit=budget.charge(1,1,0);
        if (debit!=Status::Ok) return debit;
        out=record->aggregate.fields[address.slot].value.has_value();
        return Status::Ok;
    }

Status ConstBoundAccess::read_slot(std::uint64_t instance,LayoutAddress address,ValueInput& out,OperationBudget& budget) const noexcept {
        if (!valid()) return Status::Precondition;
        const auto* record=NativeData::record_at(*control_->payload,instance);
        if (!record) return Status::NotFound;
        if (!NativeData::matches_slot(*control_->payload,*record,address)) return Status::InvalidArgument;
        return NativeData::read_field(*control_->payload,*record,address.slot,out,budget);
    }

Status ConstBoundAccess::union_active_member(std::uint64_t instance,std::optional<MemberId>& out,OperationBudget& budget) const noexcept {
        if(!valid()) return Status::Precondition;
        return NativeData::active_union_member(*control_->payload,instance,out,budget);
    }

Status ConstBoundAccess::union_discriminator(std::uint64_t instance,ValueInput& out,OperationBudget& budget) const noexcept {
        if(!valid()) return Status::Precondition;
        return NativeData::read_discriminator(*control_->payload,instance,out,budget);
    }

Status ConstBoundAccess::read_union_scalar(std::uint64_t instance,LayoutAddress address,ValueInput& out,
                             OperationBudget& budget) const noexcept {
        if(!valid()) return Status::Precondition;
        const auto* record=NativeData::record_at(*control_->payload,instance);
        if(!record || !record->choice) return Status::Unsupported;
        return read_slot(instance,address,out,budget);
    }

Status ConstBoundAccess::resolve_child_location(std::uint64_t parent,LayoutAddress address,std::optional<ChildLocation>& out,
                                  OperationBudget& budget) const noexcept {
        if(!valid()) return Status::Precondition;
        const auto& payload=*control_->payload;
        const auto* record=NativeData::record_at(payload,parent);
        if(!record) return Status::NotFound;
        if(!NativeData::matches_slot(payload,*record,address)) return Status::InvalidArgument;
        if(record->choice && record->choice->active!=address.slot) return Status::NotFound;
        const auto& field=record->aggregate.fields[address.slot];
        const auto kind=binding_kind(NativeData::field_spec(payload,field));
        if(kind!=Kind::Structure && kind!=Kind::Array && kind!=Kind::Sequence && kind!=Kind::Map && kind!=Kind::Union && kind!=Kind::Bitset) return Status::Unsupported;
        const auto debit=budget.charge(1,1,0);
        if(debit!=Status::Ok) return debit;
        if(!field.value) {out.reset();return Status::Ok;}
        const auto* child=std::get_if<NativeData::ChildInstance>(&*field.value);
        if(!child)return Status::Error;
        const auto* child_record=NativeData::record_at(payload,child->id);
        if(!child_record || (kind==Kind::Structure &&
           (child->id<=parent || child_record->parent_id!=parent || child_record->node!=field.resolved_node)))
            return Status::Error;
        out=ChildLocation{child->id,child_record->node};
        return Status::Ok;
    }

Status ConstBoundAccess::resolve_child(std::uint64_t parent,LayoutAddress address,std::optional<std::uint64_t>& out,
                         OperationBudget& budget) const noexcept {
        std::optional<ChildLocation> location;
        const auto status=resolve_child_location(parent,address,location,budget);
        if(status==Status::Ok)out=location?std::optional<std::uint64_t>{location->instance}:std::nullopt;
        return status;
    }

Status ConstBoundAccess::root_instance(std::uint64_t& out) const noexcept {
        if (!valid()) return Status::Precondition;
        if (!std::holds_alternative<TypedBlock>(control_->payload->value) &&
            !std::holds_alternative<NativeData::InstanceRecord>(control_->payload->value)) return Status::Unsupported;
        out=1;
        return Status::Ok;
    }

Status ConstBoundAccess::collection_count(std::uint64_t instance,std::size_t& out,OperationBudget& budget) const noexcept {
        if (!valid()) return Status::Precondition;
        const auto count=NativeData::collection_size(*control_->payload,instance);
        if(!count) return Status::NotFound;
        const auto charged=budget.charge(1,0,0);
        if(charged!=Status::Ok) return charged;
        out=*count;return Status::Ok;
    }

Status ConstBoundAccess::collection_child(std::uint64_t instance,std::size_t index,std::uint64_t& out,
                            OperationBudget& budget) const noexcept {
        if(!valid()) return Status::Precondition;
        return NativeData::lookup_collection_child(*control_->payload,instance,index,out,budget);
    }

Status ConstBoundAccess::collection_value(std::uint64_t instance,std::uint64_t index,ValueInput& out,OperationBudget& budget) const noexcept {
        if (!valid()) return Status::Precondition;
        return NativeData::read_collection_element(*control_->payload,instance,index,out,budget);
    }

Status ConstBoundAccess::map_scalar_entry(std::uint64_t instance,std::size_t index,MapKey& key,ValueInput& out,
                            OperationBudget& budget) const noexcept {
        if(!valid()) return Status::Precondition;
        return NativeData::map_scalar_entry_at(*control_->payload,instance,index,key,out,budget);
    }

Status ConstBoundAccess::map_entry(std::uint64_t instance,std::size_t index,MapKey& key,std::uint64_t& out,
                     OperationBudget& budget) const noexcept {
        if(!valid()) return Status::Precondition;
        return NativeData::map_child_entry_at(*control_->payload,instance,index,key,out,budget);
    }

Status ConstBoundAccess::read_collection_block(std::uint64_t instance,BulkRequest request,MutableByteView output,
                                 BulkResult& result,OperationBudget& budget) const noexcept {
        if (!valid()) return Status::Precondition;
        const auto* block=NativeData::block_at(*control_->payload,instance);
        if (!block) return Status::NotFound;
        return block->read_block(request,output,result,budget);
    }

Status ConstBoundAccess::with_collection_block(std::uint64_t instance,BulkRequest request,void* context,
                                 ReadBlockFn read,OperationBudget& budget) const noexcept {
        if (!valid()) return Status::Precondition;
        if (!read) return Status::InvalidArgument;
        if (!NativeData::block_at(*control_->payload,instance)) return Status::NotFound;
        const auto revision=revision_;
        // callback이 bound handle을 교체하더라도 이후 this에 접근하지 않는다.
        NativeData::ScopedBlockRead guard(control_);
        const auto& block=*NativeData::block_at(guard.payload(),instance);
        const auto status=block.with_block(request,context,read,budget);
        if (!guard.still_live(revision)) return Status::Precondition;
        return status;
    }

Status ConstBoundAccess::root_text_units(Kind kind,std::size_t& out,OperationBudget& budget) const noexcept {
        if(!valid()) return Status::Precondition;
        const auto& payload=*control_->payload;
        if(payload.kind!=kind) return Status::Error;
        return text_units(payload.value,kind,out,budget);
    }

Status ConstBoundAccess::slot_text_units(std::uint64_t instance,LayoutAddress address,Kind kind,
                           std::size_t& out,OperationBudget& budget) const noexcept {
        if(!valid()) return Status::Precondition;
        const auto& payload=*control_->payload;
        const auto* record=NativeData::record_at(payload,instance);
        if(!record) return Status::NotFound;
        if(!NativeData::matches_slot(payload,*record,address)) return Status::InvalidArgument;
        if(record->choice && record->choice->active!=address.slot) return Status::NotFound;
        const auto& field=record->aggregate.fields[address.slot];
        if(!field.value) return Status::NotFound;
        if(binding_kind(NativeData::field_spec(payload,field))!=kind) return Status::Error;
        return text_units(*field.value,kind,out,budget);
    }

Status ConstBoundAccess::collection_text_units(std::uint64_t instance,std::size_t index,Kind kind,
                                 std::size_t& out,OperationBudget& budget) const noexcept {
        if(!valid()) return Status::Precondition;
        const auto& payload=*control_->payload;
        const auto* record=NativeData::record_at(payload,instance);
        if(!record) return Status::NotFound;
        if(!record->text) return Status::Unsupported;
        const auto& text=*record->text;
        if(NativeData::text_kind(payload,text)!=kind) return Status::Error;
        if(index>=text.size()) return Status::NotFound;
        std::size_t count=0;
        if(kind==Kind::String8) {
            const auto* values=std::get_if<NativeData::TextValues<char>>(&text.values);
            if(!values) return Status::Error;
            count=(*values)[index].size();
        } else if(kind==Kind::String16) {
            const auto* values=std::get_if<NativeData::TextValues<char16_t>>(&text.values);
            if(!values) return Status::Error;
            count=(*values)[index].size();
        } else return Status::Unsupported;
        const auto status=budget.charge(1,0,0);
        if(status==Status::Ok) out=count;
        return status;
    }

Status ConstBoundAccess::field_measure_units(const NativeData::PayloadState& payload,
                                      const NativeData::AggregateValueSlots::Field& field,
                                      Kind kind,std::size_t& out,OperationBudget& budget) noexcept {
        if(!field.value) return Status::NotFound;
        const auto& spec=NativeData::field_spec(payload,field);
        if(binding_kind(spec)!=kind) return Status::Error;
        if(kind==Kind::String8 || kind==Kind::String16)
            return text_units(*field.value,kind,out,budget);
        if(!FixedScalarStorage::width(spec) || !std::holds_alternative<FixedScalarValue>(*field.value))
            return Status::Unsupported;
        const auto status=budget.charge(1,1,0);
        if(status==Status::Ok) out=1;
        return status;
    }

Status ConstBoundAccess::map_measure_entry(std::uint64_t instance,std::size_t index,Kind key_kind,
                             std::optional<Kind> value_kind,std::size_t& key_units,
                             std::size_t& value_units,std::uint64_t& child,
                             OperationBudget& budget) const noexcept {
        if(!valid()) return Status::Precondition;
        const auto& payload=*control_->payload;
        const auto* record=NativeData::record_at(payload,instance);
        if(!record || !record->map) return Status::Unsupported;
        const auto& fields=record->aggregate.fields;
        if(index>=fields.size()/2) return Status::NotFound;
        const auto& k=fields[2*index];const auto& v=fields[2*index+1];
        if(k.resolved_node!=record->map->key || v.resolved_node!=record->map->value) return Status::Error;
        std::size_t nk=0,nv=0;std::uint64_t id=0;
        auto status=field_measure_units(payload,k,key_kind,nk,budget);
        if(status!=Status::Ok) return status;
        if(value_kind) status=field_measure_units(payload,v,*value_kind,nv,budget);
        else {
            if(!v.value) return Status::NotFound;
            const auto* location=std::get_if<NativeData::ChildInstance>(&*v.value);
            if(!location) return Status::Unsupported;
            const auto* next=NativeData::record_at(payload,location->id);
            if(!next || next->parent_id!=instance || next->node!=v.resolved_node) return Status::Error;
            status=budget.charge(1,1,0);id=location->id;
        }
        if(status==Status::Ok) {key_units=nk;value_units=nv;child=id;}
        return status;
    }

bool ConstBoundAccess::valid() const noexcept {
        return NativeData::available(control_) && control_->revision==revision_ &&
            control_->payload->layout.identity()==layout_id_;
    }

LoanLease::LoanLease(LoanLease&& other) noexcept
        : control_(std::move(other.control_)),token_(other.token_) {other.token_={};}

LoanLease& LoanLease::operator=(LoanLease&& other) noexcept {
        if(this!=&other) {release();control_=std::move(other.control_);token_=other.token_;other.token_={};}
        return *this;
    }

LoanLease::~LoanLease() noexcept {release();}

LoanPhase LoanLease::phase() const noexcept {
        if(!control_) return LoanPhase::Returned;
        if(!NativeData::live(control_) || token_.storage_id!=control_->storage_id) return LoanPhase::Revoked;
        const auto* record=NativeData::find_loan(*control_,token_.view_id);
        if(!record || !same_token(record->token,token_) ||
           !NativeData::record_at(*control_->payload,record->instance)) return LoanPhase::Revoked;
        return control_->active_leaf_serial==token_.serial?LoanPhase::Active:LoanPhase::Suspended;
    }

Status LoanLease::read_bitmask_flag(const ValueSelector& path,std::uint32_t position,bool& out,OperationBudget& budget) const noexcept {
        const auto* lease=active();if(!lease) return Status::Precondition;
        return NativeData::mask_flag(*control_->payload,lease->instance,path,position,out,budget);
    }

Status LoanLease::bitmask_flag_by_name(const ValueSelector& path,std::string_view name,std::uint32_t& out,OperationBudget& budget) const noexcept {
        const auto* lease=active();if(!lease) return Status::Precondition;
        return NativeData::mask_flag_name(*control_->payload,lease->instance,path,name,out,budget);
    }

Status LoanLease::bitmask_item_count(const ValueSelector& path,std::size_t& out,OperationBudget& budget) const noexcept {
        const auto* lease=active();if(!lease) return Status::Precondition;
        return NativeData::mask_count(*control_->payload,lease->instance,path,out,budget);
    }

Status LoanLease::write_bitmask_flag(const ValueSelector& path,std::uint32_t position,bool enabled,OperationBudget& budget) noexcept {
        const auto* lease=writable();if(!lease) return Status::Precondition;
        if(control_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        const auto status=NativeData::set_mask_flag(*control_->payload,lease->instance,path,position,enabled,budget);
        if(status==Status::Ok) ++control_->revision;
        return status;
    }

Status LoanLease::read_bitfield(const ValueSelector& path,std::uint32_t position,ValueInput& out,
                         OperationBudget& budget) const noexcept {
        const auto* lease=active();
        if(!lease) return Status::Precondition;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=NativeData::locate_instance(*control_->payload,path,id,declared,budget,path.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        return NativeData::read_bitfield_at(*control_->payload,id,position,out,budget);
    }

Status LoanLease::write_bitfield(const ValueSelector& path,std::uint32_t position,const ValueInput& input,
                          OperationBudget& budget) noexcept {
        const auto* lease=writable();
        if(!lease) return Status::Precondition;
        if(control_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=NativeData::locate_instance(*control_->payload,path,id,declared,budget,path.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        const auto status=NativeData::write_bitfield_at(*control_->payload,id,position,input,budget);
        if(status==Status::Ok) ++control_->revision;
        return status;
    }

Status LoanLease::read(const ValueSelector& selector,ValueInput& out,OperationBudget& budget) const noexcept {
        const auto* record=active();
        if(!record) return Status::Precondition;
        return NativeData::read_relative(*control_->payload,record->instance,selector,out,budget);
    }

Status LoanLease::write(const ValueSelector& selector,const ValueInput& input,OperationBudget& budget) noexcept {
        const auto* record=writable();
        if(!record) return Status::Precondition;
        if(control_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        if(!selector.path.empty() && std::holds_alternative<DiscriminatorSelector>(selector.path.back())) {
            if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
            std::uint64_t id=0;std::uint32_t declared=0;
            const auto found=NativeData::locate_instance(*control_->payload,selector,id,declared,budget,
                selector.path.size()-1,record->instance);
            if(found!=Status::Ok) return found;
            return NativeData::select_union_instance(*control_,id,input,budget);
        }
        const auto status=NativeData::write_relative(*control_->payload,record->instance,selector,input,budget);
        if(status==Status::Ok) ++control_->revision;
        return status;
    }

Status LoanLease::loan(const ValueSelector& selector,LoanLease& out,OperationBudget& budget) noexcept {
        const auto* record=active();
        if(!record) return Status::Precondition;
        return mint(control_,record->instance,token_.view_id,selector,record->mode,out,budget);
    }

Status LoanLease::loan(const ValueSelector& selector,LoanMode mode,LoanLease& out,OperationBudget& budget) noexcept {
        const auto* record=active();
        if(!record || (record->mode==LoanMode::ReadOnly && mode==LoanMode::ReadWrite))
            return Status::Precondition;
        return mint(control_,record->instance,token_.view_id,selector,mode,out,budget);
    }

Status LoanLease::return_loan(LoanLease& child) noexcept {
        if(!NativeData::live(control_) || NativeData::callback_busy(control_) ||
           phase()!=LoanPhase::Suspended || child.control_!=control_ ||
           child.token_.parent_view_id!=token_.view_id || !child.active())
            return Status::Precondition;
        child.release();return Status::Ok;
    }

Status LoanLease::member_by_index(std::uint64_t index,MemberLookupMode mode,OperationBudget& budget,DataMemberHandle& out) noexcept {
        const auto* lease=active();if(!lease) return Status::Precondition;
        return NativeData::member_index(*control_,lease->instance,token_.view_id,index,mode,lease->mode==LoanMode::ReadWrite,out,budget);
    }

Status LoanLease::member_by_name(std::string_view name,MemberLookupMode mode,OperationBudget& budget,DataMemberHandle& out) noexcept {
        const auto* lease=active();if(!lease) return Status::Precondition;
        return NativeData::member_name(*control_,lease->instance,token_.view_id,name,mode,lease->mode==LoanMode::ReadWrite,out,budget);
    }

Status LoanLease::describe_member(const DataMemberHandle& handle,OperationBudget& budget,RuntimeMemberInfo& out) const noexcept {
        const auto* lease=active();if(!lease) return Status::Precondition;
        return NativeData::describe_handle(*control_,lease->instance,token_.view_id,handle,out,budget);
    }

Status LoanLease::resolve_member(const DataMemberHandle& handle,OperationBudget& budget,ValueSelector& out) const noexcept {
        const auto* lease=active();if(!lease) return Status::Precondition;
        return NativeData::handle_selector(*control_,lease->instance,token_.view_id,handle,out,budget);
    }

Status LoanLease::write_member(const DataMemberHandle& handle,const ValueInput& input,OperationBudget& budget) noexcept {
        const auto* lease=writable();if(!lease) return Status::Precondition;
        return NativeData::write_handle(*control_,lease->instance,token_.view_id,handle,input,budget);
    }

Status LoanLease::read_complex_copy(const ValueSelector& selector,OperationBudget& budget,NativeData& out) const noexcept {
        const auto* lease=active();if(!lease) return Status::Precondition;
        try {
            return NativeData::read_complex(*control_,lease->instance,
                NativeData::declared_type(*control_->payload,lease->declared_node),selector,budget,out);
        } catch(...) {return Status::Error;}
    }

Status LoanLease::clone(OperationBudget& budget,NativeData& out) const noexcept {
        return read_complex_copy({},budget,out);
    }

Status LoanLease::write_complex_copy(const ValueSelector& selector,const NativeData& source,OperationBudget& budget) noexcept {
        const auto* lease=writable();if(!lease || !NativeData::available(source.state_)) return Status::Precondition;
        try {
            return NativeData::write_complex(*control_,lease->instance,
                NativeData::declared_type(*control_->payload,lease->declared_node),selector,*source.state_,budget);
        } catch(...) {return Status::Error;}
    }

Status LoanLease::view_type(TypeRef& out) const noexcept {
        const auto* record=active();
        if(!record) return Status::Precondition;
        try {
            auto next=NativeData::declared_type(*control_->payload,record->declared_node);
            out=std::move(next);return Status::Ok;
        } catch(...) {return Status::Error;}
    }

Status LoanLease::item_count(const ValueSelector& selector,std::size_t& out,OperationBudget& budget) const noexcept {
        const auto* lease=active();
        if(!lease) return Status::Precondition;
        const auto& payload=*control_->payload;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=NativeData::locate_instance(payload,selector,id,declared,budget,selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        return NativeData::count_instance(payload,id,out,budget);
    }

Status LoanLease::resize(const ValueSelector& selector,std::uint64_t count,OperationBudget& budget) noexcept {
        const auto* lease=writable();
        if(!lease) return Status::Precondition;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=NativeData::locate_instance(*control_->payload,selector,id,declared,budget,selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        return NativeData::resize_instance(*control_,id,count,budget);
    }

Status LoanLease::read_collection_as(const ValueSelector& selector,Kind kind,OperationBudget& budget,
                              std::vector<ValueInput>& out) const noexcept {
        const auto* lease=active();
        if(!lease) return Status::Precondition;
        const auto& payload=*control_->payload;
        std::uint64_t id=0;
        std::uint32_t declared=0;
        const auto found=NativeData::locate_instance(payload,selector,id,declared,budget,selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        return NativeData::read_owned_collection(payload,id,kind,budget,out);
    }

Status LoanLease::replace_collection(const ValueSelector& selector,const std::vector<ValueInput>& input,
                              OperationBudget& budget) noexcept {
        const auto* lease=writable();
        if(!lease) return Status::Precondition;
        if(control_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        auto& payload=*control_->payload;
        std::uint64_t id=0;
        std::uint32_t declared=0;
        const auto found=NativeData::locate_instance(payload,selector,id,declared,budget,selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        const auto status=NativeData::replace_owned_collection(payload,id,input,budget);
        if(status==Status::Ok) ++control_->revision;
        return status;
    }

Status LoanLease::measure_bulk(const ValueSelector& selector,BulkRequest request,std::size_t& out,
                        OperationBudget& budget) const noexcept {
        const auto* lease=active();
        if(!lease) return Status::Precondition;
        const auto& payload=*control_->payload;
        std::uint64_t id=0;
        const auto found=NativeData::locate_block(payload,selector,id,budget,selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        const auto* block=NativeData::block_at(payload,id);
        if(request.kind!=block->element_kind()) return Status::InvalidArgument;
        const auto debit=validate_bulk_request(request,block->size(),request.count,budget);
        if(debit!=Status::Ok) return debit;
        out=request.count;return Status::Ok;
    }

Status LoanLease::read_collection_block(const ValueSelector& selector,BulkRequest request,MutableByteView output,
                                 BulkResult& result,OperationBudget& budget) const noexcept {
        const auto* lease=active();
        if(!lease) return Status::Precondition;
        const auto& payload=*control_->payload;
        std::uint64_t id=0;
        const auto found=NativeData::locate_block(payload,selector,id,budget,selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        return NativeData::read_native_block(*NativeData::block_at(payload,id),request,output,result,budget);
    }

Status LoanLease::write_collection_block(const ValueSelector& selector,BulkRequest request,ByteView input,
                                  OperationBudget& budget) noexcept {
        const auto* lease=writable();
        if(!lease) return Status::Precondition;
        if(request.count && control_->revision==(std::numeric_limits<std::uint64_t>::max)())
            return Status::LimitExceeded;
        auto& payload=*control_->payload;
        std::uint64_t id=0;
        const auto found=NativeData::locate_block(payload,selector,id,budget,selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        const auto status=NativeData::write_native_block(*NativeData::block_at(payload,id),request,input,budget);
        if(status==Status::Ok && request.count) ++control_->revision;
        return status;
    }

Status LoanLease::insert_map(const ValueSelector& selector,const MapKey& key,const ValueInput& input,
                      OperationBudget& budget) noexcept {
        const auto* lease=writable();
        if(!lease) return Status::Precondition;
        if(control_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=NativeData::locate_instance(*control_->payload,selector,id,declared,budget,
            selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        const auto status=NativeData::write_map_value(*control_->payload,id,key,input,budget,true,true);
        if(status==Status::Ok) ++control_->revision;
        return status;
    }

Status LoanLease::union_active_member(const ValueSelector& selector,std::optional<MemberId>& out,
                               OperationBudget& budget) const noexcept {
        const auto* lease=active();if(!lease) return Status::Precondition;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=NativeData::locate_instance(*control_->payload,selector,id,declared,budget,
            selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        return NativeData::active_union_member(*control_->payload,id,out,budget);
    }

Status LoanLease::write_union_branch(const ValueSelector& selector,MemberId member,
                              const ValueInput& discriminator,const ValueInput& input,
                              OperationBudget& budget) noexcept {
        const auto* lease=writable();if(!lease) return Status::Precondition;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=NativeData::locate_instance(*control_->payload,selector,id,declared,budget,
            selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        return NativeData::write_union_instance(*control_,id,member,discriminator,input,budget);
    }

Status LoanLease::select_union(const ValueSelector& selector,const ValueInput& input,
                        OperationBudget& budget) noexcept {
        const auto* lease=writable();
        if(!lease) return Status::Precondition;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=NativeData::locate_instance(*control_->payload,selector,id,declared,budget,
            selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        return NativeData::select_union_instance(*control_,id,input,budget);
    }

Status LoanLease::insert_map_child(const ValueSelector& selector,const MapKey& key,
                            OperationBudget& budget) noexcept {
        const auto* lease=writable();
        if(!lease) return Status::Precondition;
        if(control_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=NativeData::locate_instance(*control_->payload,selector,id,declared,budget,
            selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        return NativeData::insert_map_child_instance(*control_,id,key,budget);
    }

Status LoanLease::optional_present(const ValueSelector& selector,bool& out,OperationBudget& budget) const noexcept {
        const auto* lease=active();if(!lease) return Status::Precondition;
        std::uint64_t parent=0;std::size_t slot=0;bool present=false;
        const auto status=NativeData::optional_slot(*control_->payload,lease->instance,selector,parent,slot,present,budget);
        if(status==Status::Ok) out=present;
        return status;
    }

Status LoanLease::ensure_optional(const ValueSelector& selector,OperationBudget& budget) noexcept {
        const auto* lease=writable();if(!lease) return Status::Precondition;
        return NativeData::ensure_optional_instance(*control_,lease->instance,selector,budget);
    }

Status LoanLease::clear(ClearMode mode,const ValueSelector& selector,OperationBudget& budget) noexcept {
        const auto* lease=writable();if(!lease) return Status::Precondition;
        return NativeData::clear_instance(*control_,lease->instance,mode,selector,budget);
    }

Status LoanLease::erase(const ValueSelector& selector,OperationBudget& budget) noexcept {
        const auto* lease=writable();
        if(!lease) return Status::Precondition;
        if(control_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        if(!selector.path.empty()) {
            if(const auto* key=std::get_if<MapKey>(&selector.path.back())) {
                if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
                std::uint64_t id=0;std::uint32_t declared=0;
                const auto found=NativeData::locate_instance(*control_->payload,selector,id,declared,budget,
                    selector.path.size()-1,lease->instance);
                if(found!=Status::Ok) return found;
                return NativeData::erase_map_value(*control_,id,*key,budget);
            }
        }
        auto& payload=*control_->payload;
        std::uint64_t parent=0;std::size_t slot=0;
        const auto found=NativeData::locate_member(payload,selector,parent,slot,budget,selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        const bool present=NativeData::record_at(payload,parent)->aggregate.fields[slot].value.has_value();
        const auto status=NativeData::erase_optional_field(payload,parent,slot,budget);
        if(status==Status::Ok && present) ++control_->revision;
        return status;
    }

bool LoanLease::same_token(const LoanToken& a,const LoanToken& b) noexcept {
        return a.storage_id==b.storage_id && a.view_id==b.view_id &&
            a.parent_view_id==b.parent_view_id && a.serial==b.serial && a.serial!=0;
    }

const NativeData::LoanRecord* LoanLease::active() const noexcept {
        if(!NativeData::live(control_) || NativeData::callback_busy(control_) ||
           control_->active_stage_serial || control_->loans.empty() ||
           control_->active_leaf_serial!=token_.serial ||
           token_.storage_id!=control_->storage_id ||
           !same_token(control_->loans.back().token,token_) ||
           !NativeData::record_at(*control_->payload,control_->loans.back().instance)) return nullptr;
        return &control_->loans.back();
    }

const NativeData::LoanRecord* LoanLease::writable() const noexcept {
        const auto* record=active();
        return record && record->mode==LoanMode::ReadWrite?record:nullptr;
    }

void LoanLease::release() noexcept {
        if(NativeData::live(control_) && token_.storage_id==control_->storage_id) {
            auto& loans=control_->loans;
            const auto* record=NativeData::find_loan(*control_,token_.view_id);
            if(record && same_token(record->token,token_)) {
                const auto index=static_cast<std::size_t>(record-loans.data());
                // 폐기된 view와 epoch 예약을 함께 회수한다. serial은 재사용하지 않는다.
                // pop 이후에는 이전 record 포인터를 사용하지 않는다.
                while(loans.size()>index) loans.pop_back();
                auto& reservations=control_->reservations;
                reservations.erase(std::remove_if(reservations.begin(),reservations.end(),
                    [&](const NativeData::MemberReservation& r){
                        return !NativeData::reservation_live(*control_,r.handle);
                    }),reservations.end());
                if(loans.empty()) control_->active_leaf_serial.reset();
                else control_->active_leaf_serial=loans.back().token.serial;
            }
        }
        control_.reset();token_={};
    }

Status LoanLease::mint(const std::shared_ptr<NativeData::StorageState>& control,std::uint64_t base,
                       std::uint64_t parent,const ValueSelector& selector,LoanMode mode,
                       LoanLease& out,OperationBudget& budget) noexcept {
        if(out.control_ || selector.path.empty()) return Status::Precondition;
        if(mode!=LoanMode::ReadOnly && mode!=LoanMode::ReadWrite) return Status::InvalidArgument;
        if(control->loans.size()>=control->limits.max_live_loans ||
           control->next_serial==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        std::uint64_t id=0;std::uint32_t declared=0;
        // 호출자의 view와 실제 base가 동일한 활성 경계인지 재확인한다.
        if(!NativeData::live(control) || NativeData::callback_busy(control) || control->active_stage_serial)
            return Status::Precondition;
        if(parent==0) {
            if(base!=1 || !control->loans.empty() || control->active_leaf_serial) return Status::Precondition;
        } else {
            if(control->loans.empty() || control->loans.back().token.view_id!=parent ||
               control->loans.back().instance!=base ||
               control->active_leaf_serial!=control->loans.back().token.serial ||
               (control->loans.back().mode==LoanMode::ReadOnly && mode==LoanMode::ReadWrite))
                return Status::Precondition;
        }
        const auto found=NativeData::locate_compound(*control->payload,base,selector,id,declared,budget);
        if(found!=Status::Ok) return found;
        const auto* target=NativeData::record_at(*control->payload,id);
        if(!target || id==base) return Status::Precondition;
        // parent chain은 flat registry의 실제 소유 관계로 검증한다.
        auto ancestor=target->parent_id;
        while(ancestor!=base) {
            const auto work=budget.charge(1,0,0);if(work!=Status::Ok) return work;
            const auto* record=NativeData::record_at(*control->payload,ancestor);
            if(!record || record->parent_id>=ancestor) return Status::Error;
            ancestor=record->parent_id;
        }
        const auto debit=budget.charge(1,1,sizeof(NativeData::LoanRecord));
        if(debit!=Status::Ok) return debit;
        try {
            auto& loans=control->loans;
            if(loans.size()==loans.capacity()) {
                const auto cap=loans.capacity();
                const auto max=(std::min)(loans.max_size(),control->limits.max_live_loans);
                if(cap>=max) return Status::LimitExceeded;
                const auto next=cap==0?std::size_t{1}:(cap>max-cap?max:cap*2);
                const auto charged=budget.charge(loans.size(),0,next*sizeof(NativeData::LoanRecord));
                if(charged!=Status::Ok) return charged;
                loans.reserve(next);
            }
            const auto serial=control->next_serial;
            const LoanToken token{control->storage_id,serial,parent,serial};
            loans.push_back({token,id,declared,mode});
            ++control->next_serial;
            control->active_leaf_serial=serial;
            out.control_=control;out.token_=token;
            return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

Status NativeData::loan(const ValueSelector& selector,LoanLease& out,OperationBudget& budget) noexcept {
    return loan(selector,LoanMode::ReadWrite,out,budget);
}

Status NativeData::loan(const ValueSelector& selector,LoanMode mode,LoanLease& out,
                               OperationBudget& budget) noexcept {
    if(!available(state_)) return Status::Precondition;
    return LoanLease::mint(state_,1,0,selector,mode,out,budget);
}

Status NativeData::return_loan(LoanLease& child) noexcept {
    if(!live(state_) || callback_busy(state_) || child.control_!=state_ ||
       child.token_.parent_view_id!=0 || !child.active()) return Status::Precondition;
    child.release();return Status::Ok;
}

StagedWrite::StagedWrite(StagedWrite&& other) noexcept
        : control_(std::move(other.control_)),serial_(other.serial_),revision_(other.revision_),
          purpose_(other.purpose_),phase_(other.phase_),fresh_collection_(other.fresh_collection_) {other.phase_=Phase::Aborted;}

StagedWrite& StagedWrite::operator=(StagedWrite&& other) noexcept {
        if(this!=&other) {
            abort();control_=std::move(other.control_);serial_=other.serial_;revision_=other.revision_;
            purpose_=other.purpose_;phase_=other.phase_;fresh_collection_=other.fresh_collection_;other.phase_=Phase::Aborted;
        }
        return *this;
    }

StagedWrite::~StagedWrite() noexcept {abort();}

Status StagedWrite::write_bitmask_flag(std::uint64_t instance,const ValueSelector& path,std::uint32_t position,
                              bool enabled,OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        return NativeData::set_mask_flag(*control_->staged_payload,instance,path,position,enabled,budget);
    }

Status StagedWrite::write_bitfield(std::uint64_t instance,std::uint32_t position,const ValueInput& input,
                          OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        return NativeData::write_bitfield_at(*control_->staged_payload,instance,position,input,budget);
    }

Status StagedWrite::write_root_value(const ValueInput& input,OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        auto& payload=*control_->staged_payload;
        if(NativeData::record_at(payload,1) || NativeData::block_at(payload,1)) return Status::Unsupported;
        return NativeData::write_value(payload,input,budget);
    }

Status StagedWrite::root_instance(std::uint64_t& out) const noexcept {
        if(!open()) return Status::Precondition;
        const auto& p=*control_->staged_payload;
        if(!NativeData::record_at(p,1) && !NativeData::block_at(p,1)) return Status::Unsupported;
        out=1;return Status::Ok;
    }

Status StagedWrite::write_slot(std::uint64_t instance,LayoutAddress address,const ValueInput& input,
                      OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        auto& p=*control_->staged_payload;
        auto* record=NativeData::record_at(p,instance);
        if(!record) return Status::NotFound;
        if(!NativeData::matches_slot(p,*record,address)) return Status::InvalidArgument;
        const auto debit=budget.charge(1,1,0);
        if(debit!=Status::Ok) return debit;
        return NativeData::write_field(p,*record,address.slot,input,budget);
    }

Status StagedWrite::apply(const WriteIntent& intent,const ValueInput& input,OperationBudget& budget) noexcept {
        if(!open() || purpose_!=Purpose::Edit) return Status::Precondition;
        std::size_t slot=0;
        const auto checked=NativeData::validate_intent(*control_,*control_->staged_payload,intent,budget,slot);
        if(checked!=Status::Ok) return checked;
        if(intent.kind==WriteIntentKind::UnionSelect)
            return select_union(intent.parent_instance_id,input,budget);
        return NativeData::apply_scalar_intent(*control_->staged_payload,intent,input,budget,slot);
    }

Status StagedWrite::write_union_branch(std::uint64_t instance,MemberId member,const ValueInput& discriminator,
                              const ValueInput& input,OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        const auto status=NativeData::write_union_candidate(*control_->staged_payload,instance,member,
            discriminator,input,control_->limits.max_live_instances,control_->account,budget);
        if(status!=Status::Ok) control_->stage_poisoned=true;
        return status;
    }

Status StagedWrite::select_union(std::uint64_t instance,const ValueInput& input,OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        const auto status=NativeData::select_union_candidate(*control_->staged_payload,instance,&input,
            control_->limits.max_live_instances,control_->account,budget,false,true);
        if(status!=Status::Ok) control_->stage_poisoned=true;
        return status;
    }

Status StagedWrite::write_union_scalar(std::uint64_t instance,LayoutAddress address,const ValueInput& input,
                              OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        const auto* record=NativeData::record_at(*control_->staged_payload,instance);
        if(!record || !record->choice) return Status::Unsupported;
        return write_slot(instance,address,input,budget);
    }

Status StagedWrite::prepare_child(std::uint64_t parent,LayoutAddress address,std::uint64_t& out,
                         OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        auto& p=*control_->staged_payload;
        auto* record=NativeData::record_at(p,parent);
        if(!record) return Status::NotFound;
        if(!NativeData::matches_slot(p,*record,address)) return Status::InvalidArgument;
        const auto debit=budget.charge(1,1,0);
        if(debit!=Status::Ok) return debit;
        if(record->choice && record->choice->active!=address.slot) return Status::NotFound;
        auto& field=record->aggregate.fields[address.slot];
        if(!field.value) {
            const auto status=NativeData::create_optional_child(p,parent,address.slot,
                control_->limits.max_live_instances,control_->account,budget,out);
            if(status!=Status::Ok) control_->stage_poisoned=true;
            return status;
        }
        const auto* child=std::get_if<NativeData::ChildInstance>(&*field.value);
        if(!child) return Status::Unsupported;
        out=child->id;return Status::Ok;
    }

Status StagedWrite::prepare_structure_child(std::uint64_t parent,LayoutAddress address,std::uint32_t expected_node,
                                   std::uint64_t& out,OperationBudget& budget,bool create_if_absent) noexcept {
        std::optional<std::uint64_t> existing;
        auto status=inspect_structure_child(parent,address,expected_node,false,budget,existing);
        if(status!=Status::Ok)return status;
        if(existing){out=*existing;return Status::Ok;}
        if(!create_if_absent)return Status::NotFound;
        std::uint64_t id=0;
        status=prepare_child(parent,address,id,budget);
        if(status!=Status::Ok)return status;
        // optional 생성 시 record 주소가 이동할 수 있으므로 실제 자식을 다시 확인한다.
        const auto* child=NativeData::record_at(*control_->staged_payload,id);
        if(!child || id<=parent || child->parent_id!=parent || child->node!=expected_node) {
            control_->stage_poisoned=true;
            return Status::Error;
        }
        out=id;return Status::Ok;
    }

Status StagedWrite::ensure_optional(std::uint64_t parent,LayoutAddress address,OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        auto& payload=*control_->staged_payload;
        const auto* record=NativeData::record_at(payload,parent);
        if(!record) return Status::NotFound;
        if(!NativeData::matches_slot(payload,*record,address)) return Status::InvalidArgument;
        const auto status=NativeData::ensure_optional_candidate(payload,parent,address.slot,
            control_->limits.max_live_instances,control_->account,budget);
        if(status!=Status::Ok) control_->stage_poisoned=true;
        return status;
    }

Status StagedWrite::clear(ClearMode mode,const ValueSelector& selector,OperationBudget& budget) noexcept {
        if(!open() || purpose_!=Purpose::Edit) return Status::Precondition;
        const auto status=NativeData::clear_candidate(*control_->staged_payload,1,mode,selector,
            control_->limits.max_live_instances,control_->account,budget);
        if(status!=Status::Ok) control_->stage_poisoned=true;
        return status;
    }

Status StagedWrite::clear_optional(std::uint64_t parent,LayoutAddress address,OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        auto& p=*control_->staged_payload;
        auto* record=NativeData::record_at(p,parent);
        if(!record) return Status::NotFound;
        if(!NativeData::matches_slot(p,*record,address)) return Status::InvalidArgument;
        return NativeData::erase_optional_field(p,parent,address.slot,budget);
    }

Status StagedWrite::clear_structure_child(std::uint64_t parent,LayoutAddress address,std::uint32_t expected_node,
                                 OperationBudget& budget) noexcept {
        std::optional<std::uint64_t> existing;
        const auto status=inspect_structure_child(parent,address,expected_node,true,budget,existing);
        if(status!=Status::Ok)return status;
        if(!existing)return Status::Ok;
        return clear_optional(parent,address,budget);
    }

Status StagedWrite::prepare_collection(std::uint64_t instance,std::size_t count,OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        auto& payload=*control_->staged_payload;
        if(auto* block=NativeData::block_at(payload,instance)) {
            if(fresh_collection_) return block->prepare_decode_extent(count,budget);
            if(block->size()==count) return budget.charge(1,0,0);
            return block->resize(count,budget);
        }
        auto* record=NativeData::record_at(payload,instance);
        if(record && record->text) {
            if(fresh_collection_) {
                // 빈 owner 문자열 slot만 준비한다. wire가 전부 채우므로 alias default 불필요.
                return NativeData::rebuild_text(payload,*record,count,[](std::size_t,auto& view){
                    view={};return Status::Ok;
                },budget);
            }
            if(record->text->size()==count) return budget.charge(1,0,0);
            return NativeData::resize_text(payload,*record,count,budget);
        }
        if(!record || !record->elements) return Status::NotFound;
        if(record->elements->size()==count) return budget.charge(1,0,0);
        const auto status=NativeData::resize_elements(payload,instance,count,
            control_->limits.max_live_instances,control_->account,budget,fresh_collection_);
        if(status!=Status::Ok) control_->stage_poisoned=true;
        return status;
    }

Status StagedWrite::prepare_map_entry(std::uint64_t instance,const MapKey& key,std::uint64_t& out,
                             OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        const auto status=NativeData::prepare_map_child(*control_->staged_payload,instance,key,
            control_->limits.max_live_instances,control_->account,budget,out);
        if(status!=Status::Ok) control_->stage_poisoned=true;
        return status;
    }

Status StagedWrite::write_map_scalar(std::uint64_t instance,const MapKey& key,const ValueInput& input,
                            OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        return NativeData::write_map_value(*control_->staged_payload,instance,key,input,budget,true);
    }

Status StagedWrite::collection_child(std::uint64_t instance,std::size_t index,std::uint64_t& out,
                            OperationBudget& budget) const noexcept {
        if(!open()) return Status::Precondition;
        return NativeData::lookup_collection_child(*control_->staged_payload,instance,index,out,budget);
    }

Status StagedWrite::write_collection_value(std::uint64_t instance,std::uint64_t index,const ValueInput& input,
                                  OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        return NativeData::write_collection_element(*control_->staged_payload,instance,index,input,budget);
    }

Status StagedWrite::write_collection_block(std::uint64_t instance,BulkRequest request,ByteView input,
                                  OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        auto* block=NativeData::block_at(*control_->staged_payload,instance);
        if(!block) return Status::NotFound;
        return block->write_block(request,input,budget);
    }

Status StagedWrite::fill_collection_block(std::uint64_t instance,BulkRequest request,void* context,
                                 FillBlockFn fill,OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        if(!fill) return Status::InvalidArgument;
        auto control=control_;
        auto candidate=control->staged_payload;
        auto* block=NativeData::block_at(*candidate,instance);
        if(!block) return Status::NotFound;
        const auto serial=serial_;
        const auto revision=revision_;
        control->callback_active=true;
        ++control->scoped_access_count;
        const auto status=block->fill_block(request,context,fill,budget);
        control->callback_active=false;
        --control->scoped_access_count;
        // callback 후 this에 의존하지 않는다. stage 파기/abort는 방어적으로 허용.
        if(!control->root_alive || control->active_stage_serial!=serial ||
           control->revision!=revision || control->staged_payload!=candidate) return Status::Precondition;
        if(status!=Status::Ok) control->stage_poisoned=true;
        return status;
    }

Status StagedWrite::verify(OperationBudget& budget) noexcept {
        return verify_stage(Purpose::Edit,budget);
    }

Status StagedWrite::commit_checked(OperationBudget& budget) noexcept {
        const auto status=verify(budget);return status==Status::Ok?commit():status;
    }

Status StagedWrite::commit() noexcept {
        if(!authority() || control_->stage_poisoned || NativeData::callback_busy(control_))
            return Status::Precondition;
        if((purpose_==Purpose::Edit && phase_!=Phase::Open && phase_!=Phase::Verified) ||
           (purpose_==Purpose::Decode && phase_!=Phase::Verified)) return Status::Precondition;
        if(control_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        control_->payload.swap(control_->staged_payload);
        ++control_->revision;
        control_->staged_payload.reset();
        control_->active_stage_serial.reset();
        control_->stage_poisoned=false;
        phase_=Phase::Committed;
        control_.reset();
        return Status::Ok;
    }

void StagedWrite::abort() noexcept {
        if(control_ && control_->active_stage_serial==serial_) {
            control_->staged_payload.reset();
            control_->active_stage_serial.reset();
            control_->stage_poisoned=false;
        }
        control_.reset();
        phase_=Phase::Aborted;
    }

Status StagedWrite::reset_map_for_decode(std::uint64_t instance,OperationBudget& budget) noexcept {
        if(!open() || purpose_!=Purpose::Decode) return Status::Precondition;
        const auto status=NativeData::clear_map(*control_->staged_payload,instance,budget);
        if(status!=Status::Ok) control_->stage_poisoned=true;
        return status;
    }

Status StagedWrite::insert_map_scalar_for_decode(std::uint64_t instance,const MapKey& key,
                                        const ValueInput& input,OperationBudget& budget) noexcept {
        if(!open() || purpose_!=Purpose::Decode) return Status::Precondition;
        const auto status=NativeData::write_map_value(*control_->staged_payload,instance,key,input,budget,true,true);
        if(status!=Status::Ok) control_->stage_poisoned=true;
        return status;
    }

Status StagedWrite::insert_map_child_for_decode(std::uint64_t instance,const MapKey& key,
                                       std::uint64_t& out,OperationBudget& budget) noexcept {
        if(!open() || purpose_!=Purpose::Decode) return Status::Precondition;
        const auto status=NativeData::prepare_map_child(*control_->staged_payload,instance,key,
            control_->limits.max_live_instances,control_->account,budget,out,false,true);
        if(status!=Status::Ok) control_->stage_poisoned=true;
        return status;
    }

Status StagedWrite::select_union_for_decode(std::uint64_t instance,const ValueInput& input,
                                  std::optional<MemberId>& out,OperationBudget& budget) noexcept {
        if(!open() || purpose_!=Purpose::Decode) return Status::Precondition;
        auto& p=*control_->staged_payload;
        // 공통 선택 함수가 discriminator 검증과 branch 탐색을 한 번 수행한다.
        // scalar branch만 default를 생략하고 compound 초기화 정책은 그대로 유지.
        const auto status=NativeData::select_union_candidate(p,instance,&input,control_->limits.max_live_instances,
            control_->account,budget,false,true,true);
        if(status!=Status::Ok) {control_->stage_poisoned=true;return status;}
        return NativeData::active_union_member(p,instance,out,budget);
    }

Status StagedWrite::inspect_structure_child(std::uint64_t parent,LayoutAddress address,std::uint32_t expected_node,
                                   bool require_optional,OperationBudget& budget,
                                   std::optional<std::uint64_t>& out) noexcept {
        if(!open() || purpose_!=Purpose::Edit)return Status::Precondition;
        const auto& payload=*control_->staged_payload;
        const auto* record=NativeData::record_at(payload,parent);
        if(!record)return Status::NotFound;
        if(!NativeData::matches_slot(payload,*record,address) ||
           address.slot>=record->aggregate.fields.size())return Status::InvalidArgument;
        if(record->choice || record->bits)return Status::Unsupported;
        const auto& field=record->aggregate.fields[address.slot];
        if(field.resolved_node!=expected_node ||
           binding_kind(NativeData::field_spec(payload,field))!=Kind::Structure)return Status::InvalidArgument;
        const bool optional=NativeData::record_slots(payload,*record)[address.slot].optional;
        if(require_optional && !optional)return Status::Precondition;
        const auto debit=budget.charge(1,1,0);if(debit!=Status::Ok)return debit;
        if(!field.value){
            if(!optional){control_->stage_poisoned=true;return Status::Error;}
            out.reset();return Status::Ok;
        }
        const auto* location=std::get_if<NativeData::ChildInstance>(&*field.value);
        const auto* child=location?NativeData::record_at(payload,location->id):nullptr;
        if(!child || location->id<=parent || child->parent_id!=parent || child->node!=expected_node){
            control_->stage_poisoned=true;return Status::Error;
        }
        out=location->id;return Status::Ok;
    }

bool StagedWrite::authority() const noexcept {
        return NativeData::live(control_) && control_->active_stage_serial==serial_ &&
            control_->revision==revision_ && control_->staged_payload && !control_->active_leaf_serial;
    }

bool StagedWrite::open() const noexcept {
        return authority() && phase_==Phase::Open && !control_->stage_poisoned &&
            !NativeData::callback_busy(control_);
    }

Status StagedWrite::verify_stage(Purpose expected,OperationBudget& budget) noexcept {
        if(!open() || purpose_!=expected) return Status::Precondition;
        const auto status=NativeData::validate_candidate(*control_,budget);
        if(status!=Status::Ok) {control_->stage_poisoned=true;return status;}
        phase_=Phase::Verified;return Status::Ok;
    }

Status StagedWrite::seal_verified_decode(OperationBudget& budget) noexcept {
        return verify_stage(Purpose::Decode,budget);
    }

Status NativeData::begin_stage(const ValueLayout& expected,StagedWrite& out,
                                      OperationBudget& budget,bool decode,
                                      std::optional<std::size_t> replacement_count,
                                      const ValueInput* replacement_leaf,bool exact_aggregate) noexcept {
    if(!available(state_) || out.control_) return Status::Precondition;
    if((replacement_count || replacement_leaf || exact_aggregate) && !decode) return Status::InvalidArgument;
    if(!expected || expected.state_!=state_->payload->layout.state_) return Status::InvalidArgument;
    if(state_->next_serial==(std::numeric_limits<std::uint64_t>::max)() ||
       state_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
    std::shared_ptr<PayloadState> candidate;
    bool fresh_collection=false;
    const auto status=prepare_payload_candidate(*state_,budget,candidate,replacement_count,replacement_leaf,
        exact_aggregate,&fresh_collection);
    if(status!=Status::Ok) return replacement_leaf && status==Status::InvalidArgument?Status::Malformed:status;
    const auto serial=state_->next_serial++;
    state_->staged_payload=std::move(candidate);
    state_->active_stage_serial=serial;
    state_->stage_poisoned=false;
    out.control_=state_;out.serial_=serial;out.revision_=state_->revision;
    out.purpose_=decode?StagedWrite::Purpose::Decode:StagedWrite::Purpose::Edit;
    out.phase_=StagedWrite::Phase::Open;out.fresh_collection_=fresh_collection;
    return Status::Ok;
}

Status NativeData::begin_write(const ValueLayout& expected,StagedWrite& out,OperationBudget& budget) noexcept {
    return begin_stage(expected,out,budget,false);
}

Status NativeData::begin_decode(const ValueLayout& expected,StagedWrite& out,OperationBudget& budget) noexcept {
    return begin_stage(expected,out,budget,true,{},nullptr,true);
}

Status NativeData::begin_decode_collection(const ValueLayout& expected,std::size_t count,
                                                   StagedWrite& out,OperationBudget& budget) noexcept {
    return begin_stage(expected,out,budget,true,count);
}

Status NativeData::begin_decode_leaf(const ValueLayout& expected,const ValueInput& value,
                                            StagedWrite& out,OperationBudget& budget) noexcept {
    return begin_stage(expected,out,budget,true,{},&value);
}

Status NativeData::bind_read(const ValueLayout& expected,ConstBoundAccess& out) const noexcept {
    if (!available(state_)) return Status::Precondition;
    if (!expected || expected.state_!=state_->payload->layout.state_) return Status::InvalidArgument;
    ConstBoundAccess next;
    next.control_=state_;
    next.layout_id_=expected.identity();
    next.revision_=state_->revision;
    out=std::move(next);
    return Status::Ok;
}

} // namespace dds::xtypes::detail
