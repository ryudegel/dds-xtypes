#include <dds/xtypes/detail/NativeData.hpp>
#include <dds/xtypes/detail/TypeEquality.hpp>
#include <dds/xtypes/detail/NameValidation.hpp>
#include <charconv>
#include <cmath>
#include <type_traits>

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
        if(!child_record || child->id<=parent || child_record->parent_id!=parent ||
           child_record->node!=field.resolved_node)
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

Status ConstBoundAccess::map_key_units(std::uint64_t instance,std::size_t index,Kind kind,
                                       std::size_t& units,OperationBudget& budget) const noexcept {
        if(!valid())return Status::Precondition;
        const auto& payload=*control_->payload;
        const auto* record=NativeData::record_at(payload,instance);
        if(!record || !record->map)return Status::Unsupported;
        const auto& fields=record->aggregate.fields;
        if(index>=fields.size()/2)return Status::NotFound;
        return field_measure_units(payload,fields[2*index],kind,units,budget);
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
        if(const auto ready=isolate_path(instance,path,budget,false);ready!=Status::Ok)return ready;
        return NativeData::set_mask_flag(*control_->staged_payload,instance,path,position,enabled,budget);
    }

Status StagedWrite::write_bitfield(std::uint64_t instance,std::uint32_t position,const ValueInput& input,
                          OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        if(const auto ready=materialize(budget,instance);ready!=Status::Ok)return ready;
        return NativeData::write_bitfield_at(*control_->staged_payload,instance,position,input,budget);
    }

Status StagedWrite::write_root_value(const ValueInput& input,OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        if(const auto ready=materialize(budget);ready!=Status::Ok)return ready;
        auto& payload=*control_->staged_payload;
        if(NativeData::record_at(payload,1) || NativeData::block_at(payload,1)) return Status::Unsupported;
        return NativeData::write_value(payload,input,budget);
    }

Status StagedWrite::root_instance(std::uint64_t& out) const noexcept {
        if(!open()) return Status::Precondition;
        const auto& p=control_->edits?*control_->payload:*control_->staged_payload;
        if(!NativeData::record_at(p,1) && !NativeData::block_at(p,1)) return Status::Unsupported;
        out=1;return Status::Ok;
    }

Status StagedWrite::write_slot(std::uint64_t instance,LayoutAddress address,const ValueInput& input,
                      OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        if(!control_->edits){
            const auto ready=isolate(*control_->staged_payload,instance,budget);
            if(ready!=Status::Ok)return ready;
        }
        auto& p=control_->edits?*control_->payload:*control_->staged_payload;
        auto* record=NativeData::record_at(p,instance);
        if(!record) return Status::NotFound;
        if(!NativeData::matches_slot(p,*record,address)) return Status::InvalidArgument;
        const auto debit=budget.charge(1,1,0);
        if(debit!=Status::Ok) return debit;
        if(!control_->edits)return NativeData::write_field(p,*record,address.slot,input,budget);
        if(record->choice && record->choice->active!=address.slot)return Status::NotFound;
        if(address.slot>=record->aggregate.fields.size())return Status::InvalidArgument;
        auto& edits=*control_->edits;
        auto status=budget.charge(edits.size(),0,0);if(status!=Status::Ok)return status;
        for(auto& entry:edits)if(entry.instance==instance && entry.slot==address.slot)
            return NativeData::write_field_value(p,entry.replacement,record->aggregate.fields.get_allocator(),
                input.kind,input.scalar,budget);
        NativeData::SlotChange change{instance,address.slot,{record->aggregate.fields[address.slot].resolved_node,std::nullopt}};
        status=NativeData::write_field_value(p,change.replacement,record->aggregate.fields.get_allocator(),
            input.kind,input.scalar,budget);
        if(status!=Status::Ok)return status;
        return append_edit(std::move(change),budget);
    }

Status StagedWrite::append_edit(NativeData::SlotChange&& change,OperationBudget& budget) noexcept {
        auto& edits=*control_->edits;
        try {
            if(edits.size()==edits.capacity()){
                const auto cap=edits.capacity();
                if(cap>edits.max_size()/2)return Status::LimitExceeded;
                const auto next=cap?2*cap:1;
                const auto status=budget.charge(cap,0,next*sizeof(NativeData::SlotChange));if(status!=Status::Ok)return status;
                edits.reserve(next);
            }
            edits.push_back(std::move(change));return Status::Ok;
        } catch(const std::bad_alloc&){return Status::NoMemory;}
          catch(const std::length_error&){return Status::LimitExceeded;}
          catch(...){return Status::Error;}
    }

Status StagedWrite::journal_default(std::uint64_t parent,std::size_t slot,bool ensure,
                                    OperationBudget& budget) noexcept {
        auto& p=*control_->payload;
        const auto* record=NativeData::record_at(p,parent);
        if(!record || slot>=record->aggregate.fields.size())return Status::NotFound;
        const auto& field=record->aggregate.fields[slot];
        if(!NativeData::scalar_spec(NativeData::field_spec(p,field)))return Status::Unsupported;
        const auto optional=NativeData::record_slots(p,*record)[slot].optional;
        auto& edits=*control_->edits;
        auto st=budget.charge(1+edits.size(),1,0);if(st!=Status::Ok)return st;
        auto it=std::find_if(edits.begin(),edits.end(),[&](const auto& e){
            return e.instance==parent && e.slot==slot;
        });
        const bool present=it==edits.end()?bool(field.value):bool(it->replacement.value);
        if(optional && present==ensure)return Status::Ok;
        NativeData::SlotChange change{parent,slot,{field.resolved_node,std::nullopt}};
        try{
            if(!optional || ensure){
                st=NativeData::prepare_field_default(p,*record,slot,change.replacement,budget,ensure);
                if(st!=Status::Ok)return st;
            }
            if(it==edits.end())return append_edit(std::move(change),budget);
            if(change.replacement.value)it->replacement.value.emplace(std::move(*change.replacement.value));
            else it->replacement.value.reset();
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

Status StagedWrite::apply(const WriteIntent& intent,const ValueInput& input,OperationBudget& budget) noexcept {
        if(!open() || purpose_!=Purpose::Edit) return Status::Precondition;
        std::size_t slot=0;
        if(control_->edits && intent.kind==WriteIntentKind::Existing && !intent.selector.path.empty() &&
           std::holds_alternative<MemberSelector>(intent.selector.path.back())){
            const auto& payload=*control_->payload;
            const auto checked=NativeData::validate_intent(*control_,payload,intent,budget,slot);
            if(checked==Status::Ok){
                const auto* record=NativeData::record_at(payload,intent.parent_instance_id);
                if(!record || slot>(std::numeric_limits<std::uint32_t>::max)())return Status::Error;
                const auto debit=budget.charge(control_->edits->size(),0,0);if(debit!=Status::Ok)return debit;
                for(const auto& edit:*control_->edits)
                    if(edit.instance==intent.parent_instance_id && edit.slot==slot && !edit.replacement.value)
                        return Status::Precondition;
                return write_slot(intent.parent_instance_id,
                    {payload.layout.identity(),record->node,static_cast<std::uint32_t>(slot)},input,budget);
            }
            if(checked!=Status::Precondition || control_->edits->empty())return checked;
        }
        if(const auto ready=isolate_path(1,intent.selector,budget,false);ready!=Status::Ok)return ready;
        const auto checked=NativeData::validate_intent(*control_,*control_->staged_payload,intent,budget,slot);
        if(checked!=Status::Ok) return checked;
        if(intent.kind==WriteIntentKind::UnionSelect)
            return select_union(intent.parent_instance_id,input,budget);
        return NativeData::apply_scalar_intent(*control_->staged_payload,intent,input,budget,slot);
    }

Status StagedWrite::write_union_branch(std::uint64_t instance,MemberId member,const ValueInput& discriminator,
                              const ValueInput& input,OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        if(const auto ready=materialize(budget,instance);ready!=Status::Ok)return ready;
        const auto status=NativeData::write_union_candidate(*control_->staged_payload,instance,member,
            discriminator,input,control_->limits.max_live_instances,control_->account,budget);
        if(status!=Status::Ok) control_->stage_poisoned=true;
        return status;
    }

Status StagedWrite::default_discriminator(std::uint64_t instance,ValueInput& out,OperationBudget& budget) const noexcept {
        if(!open() || purpose_!=Purpose::Edit)return Status::Precondition;
        const auto& p=view_payload(instance);
        const auto* record=NativeData::record_at(p,instance);
        if(!record || !record->choice)return Status::Unsupported;
        const auto& choice=*record->choice;
        try {
            const auto& spec=NativeData::node_spec(p,choice.resolved);
            FixedScalarValue initial;
            const auto st=FixedScalarStorage::default_value(NativeData::declared_type(p,choice.declared),spec,budget,initial);
            if(st!=Status::Ok)return st;
            out={binding_kind(spec),FixedScalarStorage::export_value(initial)};
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(...){return Status::Error;}
    }

Status StagedWrite::projected_union_member(std::uint64_t instance,const ValueInput& input,
                                  std::optional<MemberId>& out,OperationBudget& budget) const noexcept {
        if(!open() || purpose_!=Purpose::Edit)return Status::Precondition;
        const auto& p=view_payload(instance);
        const auto* record=NativeData::record_at(p,instance);
        if(!record || !record->choice)return Status::Unsupported;
        FixedScalarValue value;
        auto st=NativeData::prepare_node_scalar(p,record->choice->resolved,
            input.kind,input.scalar,budget,value);
        if(st!=Status::Ok)return st;
        std::optional<std::size_t> slot;
        st=NativeData::union_branch_for(p,*record,value,slot,budget);
        if(st!=Status::Ok)return st;
        if(slot)out=NativeData::record_slots(p,*record)[*slot].member;
        else out.reset();
        return Status::Ok;
    }

Status StagedWrite::select_union(std::uint64_t instance,const ValueInput& input,OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        if(const auto ready=materialize(budget,instance);ready!=Status::Ok)return ready;
        const auto status=NativeData::select_union_candidate(*control_->staged_payload,instance,&input,
            control_->limits.max_live_instances,control_->account,budget,false,true);
        if(status!=Status::Ok) control_->stage_poisoned=true;
        return status;
    }

Status StagedWrite::write_union_scalar(std::uint64_t instance,LayoutAddress address,const ValueInput& input,
                              OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        const auto* record=NativeData::record_at(view_payload(instance),instance);
        if(!record || !record->choice) return Status::Unsupported;
        return write_slot(instance,address,input,budget);
    }

Status StagedWrite::prepare_child(std::uint64_t parent,LayoutAddress address,std::uint64_t& out,
                         OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        auto& p=view_payload(parent);
        auto* record=NativeData::record_at(p,parent);
        if(!record) return Status::NotFound;
        if(!NativeData::matches_slot(p,*record,address)) return Status::InvalidArgument;
        const auto debit=budget.charge(1,1,0);
        if(debit!=Status::Ok) return debit;
        if(record->choice && record->choice->active!=address.slot) return Status::NotFound;
        auto& field=record->aggregate.fields[address.slot];
        if(!field.value) {
            if(const auto ready=materialize(budget,parent);ready!=Status::Ok)return ready;
            const auto status=NativeData::create_optional_child(*control_->staged_payload,parent,address.slot,
                control_->limits.max_live_instances,control_->account,budget,out);
            if(status!=Status::Ok) control_->stage_poisoned=true;
            return status;
        }
        const auto* child=std::get_if<NativeData::ChildInstance>(&*field.value);
        if(!child) return Status::Unsupported;
        const auto* child_record=NativeData::record_at(p,child->id);
        if(!child_record || child->id<=parent || child_record->parent_id!=parent ||
           child_record->node!=field.resolved_node){
            control_->stage_poisoned=true;
            return Status::Error;
        }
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
        const auto* child=NativeData::record_at(control_->edits?*control_->payload:*control_->staged_payload,id);
        if(!child || id<=parent || child->parent_id!=parent || child->node!=expected_node) {
            control_->stage_poisoned=true;
            return Status::Error;
        }
        out=id;return Status::Ok;
    }

Status StagedWrite::ensure_optional(std::uint64_t parent,LayoutAddress address,OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        if(control_->edits){
            const auto& p=*control_->payload;
            const auto* record=NativeData::record_at(p,parent);
            if(!record)return Status::NotFound;
            if(!NativeData::matches_slot(p,*record,address))return Status::InvalidArgument;
            if(record->choice || !NativeData::record_slots(p,*record)[address.slot].optional)
                return Status::Precondition;
            const auto st=journal_default(parent,address.slot,true,budget);
            if(st!=Status::Unsupported)return st;
        }
        if(const auto ready=materialize(budget,parent);ready!=Status::Ok)return ready;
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
        if(const auto ready=isolate_path(1,selector,budget,true);ready!=Status::Ok)return ready;
        const auto status=NativeData::clear_candidate(*control_->staged_payload,1,mode,selector,
            control_->limits.max_live_instances,control_->account,budget);
        if(status!=Status::Ok) control_->stage_poisoned=true;
        return status;
    }

Status StagedWrite::clear_member_value(std::uint64_t parent,MemberId member,OperationBudget& budget) noexcept {
        if(!open() || purpose_!=Purpose::Edit)return Status::Precondition;
        if(control_->edits){
            const auto& p=*control_->payload;
            const auto* record=NativeData::record_at(p,parent);if(!record)return Status::NotFound;
            std::size_t slot=0;
            auto st=NativeData::find_slot(p,*record,member,slot,budget);if(st!=Status::Ok)return st;
            if(record->choice && record->choice->active!=slot)return Status::NotFound;
            st=journal_default(parent,slot,false,budget);
            if(st!=Status::Unsupported){
                if(st!=Status::Ok)control_->stage_poisoned=true;
                return st;
            }
        }
        if(const auto ready=materialize(budget,parent);ready!=Status::Ok)return ready;
        try {
            auto& payload=*control_->staged_payload;
            auto* record=NativeData::record_at(payload,parent);
            if(!record)return Status::NotFound;
            std::size_t slot=0;
            auto status=NativeData::find_slot(payload,*record,member,slot,budget);
            if(status!=Status::Ok)return status;
            if(record->choice && record->choice->active!=slot)return Status::NotFound;
            const auto& slots=NativeData::record_slots(payload,*record);
            if(slot>=slots.size() || slot>=record->aggregate.fields.size())return Status::Error;
            const auto& field=record->aggregate.fields[slot];
            if(slots[slot].optional)status=NativeData::erase_optional_field(payload,parent,slot,budget);
            else if(!field.value)status=Status::Error;
            else if(const auto* child=std::get_if<NativeData::ChildInstance>(&*field.value)){
                const auto* next=NativeData::record_at(payload,child->id);
                if(!next || child->id<=parent || next->parent_id!=parent || next->node!=field.resolved_node)
                    status=Status::Error;
                else if((status=isolate_tree(child->id,budget))==Status::Ok)
                    status=NativeData::clear_tree(payload,child->id,false,control_->limits.max_live_instances,
                    control_->account,budget,true);
            }else status=NativeData::initialize_field_default(payload,*record,slot,budget);
            if(status!=Status::Ok)control_->stage_poisoned=true;
            return status;
        } catch(const std::bad_alloc&) {control_->stage_poisoned=true;return Status::NoMemory;}
          catch(const std::length_error&) {control_->stage_poisoned=true;return Status::LimitExceeded;}
          catch(...) {control_->stage_poisoned=true;return Status::Error;}
    }

Status StagedWrite::clear_optional(std::uint64_t parent,LayoutAddress address,OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        if(control_->edits){
            const auto& p=*control_->payload;
            const auto* record=NativeData::record_at(p,parent);
            if(!record)return Status::NotFound;
            if(!NativeData::matches_slot(p,*record,address))return Status::InvalidArgument;
            if(record->choice || !NativeData::record_slots(p,*record)[address.slot].optional)
                return Status::Precondition;
            const auto st=journal_default(parent,address.slot,false,budget);
            if(st!=Status::Unsupported)return st;
        }
        if(const auto ready=materialize(budget,parent);ready!=Status::Ok)return ready;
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
        if(const auto ready=materialize(budget,instance);ready!=Status::Ok)return ready;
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
        if(const auto ready=materialize(budget,instance);ready!=Status::Ok)return ready;
        const auto status=NativeData::prepare_map_child(*control_->staged_payload,instance,key,
            control_->limits.max_live_instances,control_->account,budget,out);
        if(status!=Status::Ok) control_->stage_poisoned=true;
        return status;
    }

Status StagedWrite::write_map_scalar(std::uint64_t instance,const MapKey& key,const ValueInput& input,
                            OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        if(const auto ready=materialize(budget,instance);ready!=Status::Ok)return ready;
        return NativeData::write_map_value(*control_->staged_payload,instance,key,input,budget,true);
    }

Status StagedWrite::collection_child(std::uint64_t instance,std::size_t index,std::uint64_t& out,
                            OperationBudget& budget) const noexcept {
        if(!open()) return Status::Precondition;
        return NativeData::lookup_collection_child(view_payload(instance),instance,index,out,budget);
    }

// Isolate one typed collection without cloning unrelated siblings. Promotion
// transfers this block together with pending slot writes before structural edits.
Status StagedWrite::edit_block(std::uint64_t instance,TypedBlock*& out,OperationBudget& budget) noexcept {
        if(control_->edits){
            if(control_->edited_block && control_->edited_instance==instance){
                out=&*control_->edited_block;return Status::Ok;
            }
            auto* source=NativeData::block_at(*control_->payload,instance);
            if(source && !control_->edited_block){
                try {
                    TypedBlock copy(source->declared_,source->resolved_,source->fixed_,source->limit_,control_->account);
                    const auto status=copy.clone_from(*source,budget);
                    if(status!=Status::Ok)return status;
                    control_->edited_block.emplace(std::move(copy));
                    control_->edited_instance=instance;
                    out=&*control_->edited_block;return Status::Ok;
                }catch(const std::bad_alloc&){return Status::NoMemory;}
                 catch(const std::length_error&){return Status::LimitExceeded;}
                 catch(...){return Status::Error;}
            }
            if(const auto ready=materialize(budget,instance);ready!=Status::Ok)return ready;
        }
        if(const auto ready=isolate(*control_->staged_payload,instance,budget);ready!=Status::Ok)return ready;
        out=NativeData::block_at(*control_->staged_payload,instance);
        return Status::Ok;
    }

Status StagedWrite::write_collection_value(std::uint64_t instance,std::uint64_t index,const ValueInput& input,
                                  OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        TypedBlock* block=nullptr;
        if(const auto ready=edit_block(instance,block,budget);ready!=Status::Ok)return ready;
        if(block)return block->write(index,input.kind,input.scalar,budget);
        return NativeData::write_collection_element(*control_->staged_payload,instance,index,input,budget);
    }

Status StagedWrite::write_collection_block(std::uint64_t instance,BulkRequest request,ByteView input,
                                  OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        TypedBlock* block=nullptr;
        if(const auto ready=edit_block(instance,block,budget);ready!=Status::Ok)return ready;
        if(!block) return Status::NotFound;
        return block->write_block(request,input,budget);
    }

Status StagedWrite::fill_collection_block(std::uint64_t instance,BulkRequest request,void* context,
                                 FillBlockFn fill,OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        if(const auto ready=materialize(budget,instance);ready!=Status::Ok)return ready;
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

// Journal entries are validated before the first noexcept move. A structural edit
// promotes the entire journal to an isolated payload without touching the source.
Status StagedWrite::publish_edits(NativeData::PayloadState& target,bool apply) noexcept {
        auto& edits=*control_->edits;
        for(const auto& edit:edits){
            const auto* record=NativeData::record_at(target,edit.instance);
            if(!record || edit.slot>=record->aggregate.fields.size() ||
               (record->choice && record->choice->active!=edit.slot) ||
               record->aggregate.fields[edit.slot].resolved_node!=edit.replacement.resolved_node ||
               (!edit.replacement.value && !NativeData::record_slots(target,*record)[edit.slot].optional))
                return Status::Error;
        }
        const auto id=control_->edited_instance;
        auto& block=control_->edited_block;
        if(block){
            const auto* old=NativeData::block_at(target,id);
            if(!old || old->element_kind()!=block->element_kind() || old->size()!=block->size())
                return Status::Error;
        }
        if(!apply)return Status::Ok;
        if(block){
            static_assert(std::is_nothrow_move_constructible_v<TypedBlock>);
            if(id==1)target.value.emplace<TypedBlock>(std::move(*block));
            else NativeData::record_at(target,id)->block.emplace(std::move(*block));
            block.reset();
        }
        static_assert(std::is_nothrow_move_constructible_v<NativeData::FieldValue>);
        for(auto& edit:edits){
            auto* record=NativeData::record_at(target,edit.instance);
            auto& value=record->aggregate.fields[edit.slot].value;
            if(edit.replacement.value)value.emplace(std::move(*edit.replacement.value));
            else value.reset();
        }
        control_->edits.reset();
        return Status::Ok;
    }

const NativeData::PayloadState& StagedWrite::view_payload(std::uint64_t instance) const noexcept {
        if(control_->edits)return *control_->payload;
        const auto& next=*control_->staged_payload;
        const auto* record=NativeData::record_at(next,instance);
        return record && record->origin_slot?*control_->payload:next;
    }

// The source registry is immutable while the stage owns write authority.
// A failed clone leaves the placeholder intact and can be retried or aborted.
Status StagedWrite::isolate(NativeData::PayloadState& next,std::uint64_t instance,OperationBudget& budget) noexcept {
        if(!next.overlay)return Status::Ok;
        using Record=NativeData::InstanceRecord;
        const auto copy=[&](Record& slot)->Status {
            if(!slot.alive || !slot.origin_slot)return Status::Ok;
            const auto& source=control_->payload->children;
            if(slot.origin_slot>source.size())return Status::Error;
            const auto& old=source[slot.origin_slot-1];
            if(!old.alive || old.identity!=slot.identity || old.parent_id!=slot.parent_id ||
               old.depth!=slot.depth || old.node!=slot.node)return Status::Error;
            Record replacement(control_->account,old.node,old.depth);
            replacement.parent_id=old.parent_id;replacement.identity=old.identity;
            const auto st=NativeData::clone_record(next,replacement,old,budget);
            if(st!=Status::Ok)return st;
            static_assert(std::is_nothrow_move_constructible_v<Record>);
            slot.~Record();
            ::new(static_cast<void*>(&slot)) Record(std::move(replacement));
            return Status::Ok;
        };
        try {
            if(instance){
                auto* slot=NativeData::record_at(next,instance);
                return slot?copy(*slot):Status::Ok;
            }
            const auto work=budget.charge(next.children.size(),0,0);if(work!=Status::Ok)return work;
            for(auto& slot:next.children){
                const auto st=copy(slot);if(st!=Status::Ok)return st;
            }
            next.overlay=false;
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

Status StagedWrite::isolate_tree(std::uint64_t root,OperationBudget& budget) noexcept {
        auto& next=*control_->staged_payload;
        if(!next.overlay)return Status::Ok;
        if(root==1)return isolate(next,0,budget);
        auto st=budget.charge(next.children.size(),0,0);if(st!=Status::Ok)return st;
        for(const auto& slot:next.children){
            if(!slot.alive || !slot.origin_slot || slot.identity<root)continue;
            auto cursor=slot.identity;
            while(cursor>root){
                st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
                const auto* current=NativeData::record_at(next,cursor);
                if(!current || !current->parent_id || current->parent_id>=cursor)return Status::Error;
                cursor=current->parent_id;
            }
            if(cursor==root){
                st=isolate(next,slot.identity,budget);if(st!=Status::Ok)return st;
            }
        }
        return Status::Ok;
    }

Status StagedWrite::isolate_path(std::uint64_t base,const ValueSelector& path,OperationBudget& budget,bool clear) noexcept {
        auto st=materialize(budget,base);if(st!=Status::Ok)return st;
        auto& next=*control_->staged_payload;
        if(!next.overlay)return Status::Ok;
        if(path.path.empty())return clear?isolate_tree(base,budget):Status::Ok;
        if(path.path.size()>budget.remaining().depth)return Status::BudgetExceeded;
        auto id=base;
        for(std::size_t i=1;i<path.path.size();++i){
            std::uint32_t declared=0;
            std::uint64_t child=0;
            st=NativeData::follow_child(next,id,path.path[i-1],child,declared,budget);
            id=child;
            if(st!=Status::Ok)return st;
            st=isolate(next,id,budget);if(st!=Status::Ok)return st;
        }
        if(!clear)return Status::Ok;
        const auto* record=NativeData::record_at(next,id);
        if(!record)return Status::Ok;
        const auto& last=path.path.back();
        if(const auto* member=std::get_if<MemberSelector>(&last)){
            if(record->map || record->elements || record->bits || record->text || record->block)return Status::Ok;
            std::size_t slot=0;
            st=NativeData::find_slot(next,*record,member->id,slot,budget);if(st!=Status::Ok)return st;
            if(NativeData::record_slots(next,*record)[slot].optional)return Status::Ok;
            const auto& field=record->aggregate.fields[slot];
            if(field.value)if(const auto* child=std::get_if<NativeData::ChildInstance>(&*field.value))
                return isolate_tree(child->id,budget);
        }else if(const auto* index=std::get_if<IndexSelector>(&last)){
            if(record->elements && binding_kind(NativeData::node_spec(next,record->node))==Kind::Array &&
               index->index<record->elements->size())return isolate_tree((*record->elements)[index->index],budget);
        }
        return Status::Ok;
    }

Status StagedWrite::materialize(OperationBudget& budget,std::uint64_t instance) noexcept {
        if(!control_->edits)return isolate(*control_->staged_payload,instance,budget);
        auto status=budget.charge(control_->edits->size(),0,0);if(status!=Status::Ok)return status;
        std::shared_ptr<NativeData::PayloadState> next;
        status=NativeData::prepare_payload_candidate(*control_,budget,next,{},nullptr,false,nullptr,false,instance!=0);
        if(status!=Status::Ok)return status;
        for(const auto& edit:*control_->edits){
            status=isolate(*next,edit.instance,budget);if(status!=Status::Ok)return status;
        }
        if(control_->edited_block){
            status=isolate(*next,control_->edited_instance,budget);if(status!=Status::Ok)return status;
        }
        status=isolate(*next,instance,budget);if(status!=Status::Ok)return status;
        status=publish_edits(*next,true);if(status!=Status::Ok)return status;
        control_->staged_payload=std::move(next);
        return Status::Ok;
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
        if(control_->edits){
            const auto status=publish_edits(*control_->payload,true);
            if(status!=Status::Ok){control_->stage_poisoned=true;return status;}
            ++control_->revision;
            control_->active_stage_serial.reset();
            phase_=Phase::Committed;control_.reset();return Status::Ok;
        }
        // candidate가 이전에 발급된 ID를 다시 사용하도록 허용하지 않는다.
        if(control_->staged_payload->next_child<control_->payload->next_child ||
           control_->staged_payload->next_child<control_->child_floor){
            control_->stage_poisoned=true;
            return Status::Error;
        }
        auto& next=*control_->staged_payload;
        if(next.overlay){
            auto& old=control_->payload->children;
            for(const auto& slot:next.children){
                if(!slot.alive || !slot.origin_slot)continue;
                if(slot.origin_slot>old.size() || !old[slot.origin_slot-1].alive ||
                   old[slot.origin_slot-1].identity!=slot.identity){
                    control_->stage_poisoned=true;return Status::Error;
                }
            }
            // All fallible work precedes ownership transfer. No allocations or callbacks.
            using Record=NativeData::InstanceRecord;
            static_assert(std::is_nothrow_move_constructible_v<Record>);
            for(auto& slot:next.children){
                if(!slot.alive || !slot.origin_slot)continue;
                auto& source=old[slot.origin_slot-1];
                slot.~Record();
                ::new(static_cast<void*>(&slot)) Record(std::move(source));
            }
            next.overlay=false;
        }
        control_->child_floor=control_->staged_payload->next_child;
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
            // A caller may have observed staged IDs even when the value never commits.
            if(control_->staged_payload && control_->child_floor<control_->staged_payload->next_child)
                control_->child_floor=control_->staged_payload->next_child;
            if(control_->payload && control_->payload->next_child<control_->child_floor)
                control_->payload->next_child=control_->child_floor;
            control_->edited_block.reset();
            control_->edits.reset();
            control_->staged_payload.reset();
            control_->active_stage_serial.reset();
            control_->stage_poisoned=false;
        }
        control_.reset();
        phase_=Phase::Aborted;
    }

Status StagedWrite::reset_subtree_for_conversion(std::uint64_t instance,OperationBudget& budget) noexcept {
        if(!open() || purpose_!=Purpose::Edit)return Status::Precondition;
        if(const auto ready=materialize(budget,instance);ready!=Status::Ok)return ready;
        if(const auto ready=isolate_tree(instance,budget);ready!=Status::Ok)return ready;
        Status status=Status::Error;
        try {
            status=NativeData::clear_tree(*control_->staged_payload,instance,false,
                control_->limits.max_live_instances,control_->account,budget,true);
        }catch(const std::bad_alloc&){status=Status::NoMemory;}
         catch(const std::length_error&){status=Status::LimitExceeded;}
         catch(...){status=Status::Error;}
        if(status!=Status::Ok)control_->stage_poisoned=true;
        return status;
    }

Status StagedWrite::reset_map_for_conversion(std::uint64_t instance,OperationBudget& budget) noexcept {
        if(!open() || purpose_!=Purpose::Edit)return Status::Precondition;
        if(const auto ready=materialize(budget,instance);ready!=Status::Ok)return ready;
        const auto status=NativeData::clear_map(*control_->staged_payload,instance,budget);
        if(status!=Status::Ok)control_->stage_poisoned=true;
        return status;
    }

Status StagedWrite::reset_text_element(std::uint64_t instance,std::size_t index,OperationBudget& budget) noexcept {
        if(!open() || purpose_!=Purpose::Edit)return Status::Precondition;
        if(const auto ready=materialize(budget,instance);ready!=Status::Ok)return ready;
        auto& payload=*control_->staged_payload;
        auto* record=NativeData::record_at(payload,instance);
        if(!record || !record->text)return Status::InvalidArgument;
        try {return NativeData::clear_text_element(payload,*record,index,budget);}
        catch(const std::length_error&){return Status::LimitExceeded;}
        catch(const std::bad_alloc&){return Status::NoMemory;}
        catch(...){return Status::Error;}
    }

Status StagedWrite::reset_collection_element_for_conversion(std::uint64_t instance,std::size_t index,
                              OperationBudget& budget) noexcept {
        if(!open() || purpose_!=Purpose::Edit)return Status::Precondition;
        if(const auto ready=materialize(budget,instance);ready!=Status::Ok)return ready;
        auto& payload=*control_->staged_payload;
        auto* block=NativeData::block_at(payload,instance);
        Status status=Status::Ok;
        if(block){
            if(block->kind_!=Kind::Enum)return Status::Unsupported;
            if(index>=block->size())return Status::NotFound;
            FixedScalarValue initial;
            status=FixedScalarStorage::default_value(block->declared_,block->resolved_.spec(),budget,initial);
            if(status==Status::Ok)
                status=block->write(index,Kind::Enum,FixedScalarStorage::export_value(initial),budget);
        }else status=reset_text_element(instance,index,budget);
        if(status!=Status::Ok)control_->stage_poisoned=true;
        return status;
    }

Status StagedWrite::insert_default_map_value_for_conversion(std::uint64_t instance,const MapKey& key,
                              OperationBudget& budget) noexcept {
        if(!open() || purpose_!=Purpose::Edit)return Status::Precondition;
        if(const auto ready=materialize(budget,instance);ready!=Status::Ok)return ready;
        const auto status=NativeData::write_map_scalar_candidate(*control_->staged_payload,instance,key,
            nullptr,budget,true,true);
        if(status!=Status::Ok)control_->stage_poisoned=true;
        return status;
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
        const auto& payload=view_payload(parent);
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
            control_->revision==revision_ && (control_->staged_payload || control_->edits) && !control_->active_leaf_serial;
    }

bool StagedWrite::open() const noexcept {
        return authority() && phase_==Phase::Open && !control_->stage_poisoned &&
            !NativeData::callback_busy(control_);
    }

Status StagedWrite::verify_stage(Purpose expected,OperationBudget& budget) noexcept {
        if(!open() || purpose_!=expected) return Status::Precondition;
        auto status=Status::Ok;
        if(control_->edits){
            status=budget.charge(1+control_->edits->size(),control_->edits->size(),0);
            if(status==Status::Ok)status=publish_edits(*control_->payload,false);
        }else status=NativeData::validate_candidate(*control_,budget);
        if(status!=Status::Ok) {control_->stage_poisoned=true;return status;}
        phase_=Phase::Verified;return Status::Ok;
    }

Status StagedWrite::seal_verified_decode(OperationBudget& budget) noexcept {
        return verify_stage(Purpose::Decode,budget);
    }

Status NativeData::begin_stage(const ValueLayout& expected,StagedWrite& out,
                                      OperationBudget& budget,bool decode,
                                      std::optional<std::size_t> replacement_count,
                                      const ValueInput* replacement_leaf,bool exact_aggregate,bool conversion) noexcept {
    if(!available(state_) || out.control_) return Status::Precondition;
    if((replacement_leaf || exact_aggregate) && !decode) return Status::InvalidArgument;
    if(!expected || expected.state_!=state_->payload->layout.state_) return Status::InvalidArgument;
    if(state_->next_serial==(std::numeric_limits<std::uint64_t>::max)() ||
       state_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
    std::shared_ptr<PayloadState> candidate;
    bool fresh_collection=false;
    if(decode && conversion)return Status::InvalidArgument;
    if(!decode && !conversion && !replacement_count){
        const auto charge=budget.charge(1,0,0);if(charge!=Status::Ok)return charge;
        state_->edits.emplace(SampleStorageAllocator<SlotChange>(state_->account));
    }else{
    const auto status=prepare_payload_candidate(*state_,budget,candidate,replacement_count,replacement_leaf,
        exact_aggregate,&fresh_collection,conversion);
    if(status!=Status::Ok) return replacement_leaf && status==Status::InvalidArgument?Status::Malformed:status;
    if(!candidate || candidate->next_child<state_->payload->next_child ||
       candidate->next_child<state_->child_floor)return Status::Error;
    }
    state_->child_floor=state_->payload->next_child;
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

// Member-handle lookup and authority validation.
bool NativeData::same_handle(const DataMemberHandle& a,const DataMemberHandle& b) noexcept {
        return a.storage_id==b.storage_id && a.view_id==b.view_id && a.serial==b.serial &&
            a.epoch==b.epoch && a.public_id==b.public_id;
    }

const NativeData::LoanRecord* NativeData::find_loan(const StorageState& control,std::uint64_t view) noexcept {
        const auto& loans=control.loans;
        if(loans.empty()) return nullptr;
        if(loans.back().token.view_id==view) return &loans.back();
        const auto it=std::lower_bound(loans.begin(),loans.end(),view,
            [](const LoanRecord& r,std::uint64_t id){return r.token.view_id<id;});
        return it!=loans.end() && it->token.view_id==view?&*it:nullptr;
    }

bool NativeData::reservation_live(const StorageState& control,const DataMemberHandle& handle) noexcept {
        if(handle.epoch!=control.revision) return false;
        if(handle.view_id==0) return true;
        return find_loan(control,handle.view_id)!=nullptr;
    }

std::size_t NativeData::live_reservation_count(const StorageState& control) noexcept {
        std::size_t count=0;
        for(const auto& r:control.reservations) if(reservation_live(control,r.handle)) ++count;
        return count;
    }

Status NativeData::describe_id(const PayloadState& payload,std::uint64_t base,MemberId id,
                              RuntimeMemberInfo& info,OperationBudget& budget,
                              std::optional<std::size_t> known_slot,std::size_t* resolved_slot) noexcept {
        try {
            const auto* record=record_at(payload,base);
            const auto node=record?record->node:payload.layout.state_->resolved_root;
            const auto& plan=payload.layout.state_->nodes[node];
            if(plan.kind==Kind::Array || plan.kind==Kind::Sequence) {
                if(id==native_self_id || !plan.element) return Status::NotFound;
                const auto count=collection_size(payload,base);
                if(!count) return Status::Error;
                const auto cap=plan.bound?plan.bound:(std::numeric_limits<std::uint32_t>::max)();
                if(id>=*count && (plan.kind!=Kind::Sequence || id!=*count || id>=cap)) return Status::NotFound;
                const auto debit=budget.charge(1,1,0);
                if(debit!=Status::Ok) return debit;
                info.declared_type=declared_type(payload,*plan.element);
                info.declaration_id.reset();info.present=id<*count;info.key=false;info.optional=false;
                return Status::Ok;
            }
            if(plan.kind==Kind::Structure || plan.kind==Kind::Union) {
                if(!record) return Status::Error;
                std::size_t slot=0;
                if(known_slot) {
                    slot=*known_slot;
                    const auto& slots=record_slots(payload,*record);
                    if(slot>=slots.size() || slots[slot].member!=id) return Status::Error;
                } else {
                    const auto status=find_slot(payload,*record,id,slot,budget);
                    if(status!=Status::Ok) return status;
                }
                const auto& declared=record_slots(payload,*record)[slot];
                if(record->choice && record->choice->active!=slot) return Status::NotFound;
                info.declared_type=declared_type(payload,declared.child);
                info.declaration_id=declared.member;info.present=bool(record->aggregate.fields[slot].value);
                info.key=declared.key;info.optional=declared.optional;
                if(resolved_slot) *resolved_slot=slot;
                return Status::Ok;
            }
            if(base==1 && id==native_self_id && scalar_spec(payload.resolved_type.spec())) {
                const auto debit=budget.charge(1,1,0);
                if(debit!=Status::Ok) return debit;
                info.declared_type=payload.layout.model_type();
                info.declaration_id.reset();info.present=true;info.key=false;info.optional=false;
                return Status::Ok;
            }
            return Status::Unsupported;
        } catch(...) {return Status::Error;}
    }

Status NativeData::mint_member(StorageState& control,std::uint64_t base,std::uint64_t view,
                              MemberId id,MemberLookupMode mode,bool writable_view,
                              DataMemberHandle& out,OperationBudget& budget,
                              std::optional<std::size_t> known_slot) noexcept {
        RuntimeMemberInfo info{};
        const auto found=describe_id(*control.payload,base,id,info,budget,known_slot);
        if(found!=Status::Ok) return found;
        DataMemberHandle next{control.storage_id,view,0,control.revision,id};
        if(info.present) {out=next;return Status::Ok;}
        if(mode!=MemberLookupMode::AllowInsertReservation || !writable_view) return Status::NotFound;
        return reserve_member(control,next,out,budget);
    }

Status NativeData::reserve_member(StorageState& control,DataMemberHandle next,
                                  DataMemberHandle& out,OperationBudget& budget,
                                  const MapKey* key,const InstanceRecord* record,
                                  const FixedScalarValue* prepared) noexcept {
        auto& reservations=control.reservations;
        // revision 변화/대여 회수에 따른 무효 항목 제거; 살아 있는 예약은 동일 ID로 재사용.
        const auto max=(std::numeric_limits<std::size_t>::max)();
        // prune의 view lookup 및 stable compaction, 이어지는 동일 예약 탐색 상한.
        const auto per=binary_lookup_steps(control.loans.size())+3;
        if(reservations.size()>max/per) return Status::BudgetExceeded;
        const auto work=budget.charge(reservations.size()*per,0,0);
        if(work!=Status::Ok) return work;
        reservations.erase(std::remove_if(reservations.begin(),reservations.end(),
            [&](const auto& r){return !reservation_live(control,r.handle);}),reservations.end());
        for(const auto& r:reservations){
            if(r.handle.view_id!=next.view_id)continue;
            if(key && r.map_key){
                int order=0;
                const auto st=compare_map_key(*r.map_key,*key,order,budget);
                if(st!=Status::Ok)return st;
                if(order)continue;
            }else if(key || r.map_key || r.handle.public_id!=next.public_id)continue;
            out=r.handle;return Status::Ok;
        }
        if(reservations.size()>=control.limits.max_lookup_tokens ||
           control.next_serial==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        try {
            if(reservations.size()==reservations.capacity()) {
                const auto cap=reservations.capacity();
                const auto limit=(std::min)(reservations.max_size(),control.limits.max_lookup_tokens);
                if(cap>=limit) return Status::LimitExceeded;
                const auto size=cap?(cap>limit-cap?limit:2*cap):std::size_t{1};
                if(size>max/sizeof(MemberReservation)) return Status::LimitExceeded;
                const auto debit=budget.charge(reservations.size(),1,size*sizeof(MemberReservation));
                if(debit!=Status::Ok) return debit;
                reservations.reserve(size);
            } else {
                const auto debit=budget.charge(1,1,0);
                if(debit!=Status::Ok) return debit;
            }
            next.serial=control.next_serial;
            MemberReservation pending{next};
            if(key){
                if(!record || !record->map || !prepared)return Status::Error;
                pending.map_key.emplace();
                pending.map_key->resolved_node=record->map->key;
                const auto st=store_validated_map_key(*control.payload,*pending.map_key,*key,*prepared,
                    record->aggregate.fields.get_allocator(),budget);
                if(st!=Status::Ok)return st;
            }
            reservations.push_back(std::move(pending));++control.next_serial;out=next;return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

Status NativeData::member_index(StorageState& control,std::uint64_t base,std::uint64_t view,
                               std::uint64_t index,MemberLookupMode mode,bool writable_view,
                               DataMemberHandle& out,OperationBudget& budget) noexcept {
        const auto& payload=*control.payload;
        const auto* record=record_at(payload,base);
        const auto node=record?record->node:payload.layout.state_->resolved_root;
        const auto kind=payload.layout.state_->nodes[node].kind;
        if(kind==Kind::Array || kind==Kind::Sequence) {
            if(index>=native_self_id) return Status::LimitExceeded;
            return mint_member(control,base,view,static_cast<MemberId>(index),mode,writable_view,out,budget);
        }
        if(kind==Kind::Structure || kind==Kind::Union) {
            if(!record) return Status::Error;
            std::size_t slot=0;
            const auto status=find_present_slot(payload,*record,index,slot,budget);
            if(status!=Status::Ok) return status;
            return mint_member(control,base,view,record_slots(payload,*record)[slot].member,mode,writable_view,out,budget,slot);
        }
        if(index) return Status::NotFound;
        return mint_member(control,base,view,native_self_id,mode,writable_view,out,budget);
    }

Status NativeData::member_name(StorageState& control,std::uint64_t base,std::uint64_t view,
                              std::string_view name,MemberLookupMode mode,bool writable_view,
                              DataMemberHandle& out,OperationBudget& budget) noexcept {
        const auto& payload=*control.payload;
        const auto* record=record_at(payload,base);
        if(!record) return Status::Unsupported;
        const auto& layout=*payload.layout.state_;
        const auto kind=layout.nodes[record->node].kind;
        if(kind!=Kind::Structure && kind!=Kind::Union) return Status::Unsupported;
        std::size_t slot=0;
        const auto status=find_named_slot(payload,*record,name,slot,budget);
        if(status!=Status::Ok) return status;
        return mint_member(control,base,view,record_slots(payload,*record)[slot].member,mode,writable_view,out,budget,slot);
    }

Status NativeData::find_present_slot(const PayloadState& payload,const InstanceRecord& record,
                                    std::uint64_t index,std::size_t& out,OperationBudget& budget) noexcept {
        const auto& slots=record_slots(payload,record);
        for(std::size_t i=0;i<slots.size();++i) {
            const auto debit=budget.charge(1,1,0);if(debit!=Status::Ok) return debit;
            if(!record.aggregate.fields[i].value) continue;
            if(!index) {out=i;return Status::Ok;}
            --index;
        }
        return Status::NotFound;
    }

Status NativeData::find_named_slot(const PayloadState& payload,const InstanceRecord& record,
                                  std::string_view name,std::size_t& out,OperationBudget& budget) noexcept {
        try {
            const auto& layout=*payload.layout.state_;
            const auto& slots=record_slots(payload,record);
            const auto& sites=layout.member_sites[record.node];
            for(std::size_t i=0;i<slots.size();++i) {
                const auto& site=sites[i];
                const auto& spec=layout.model.spec_at(site.owner);
                const auto& declared=std::holds_alternative<StructSpec>(spec)?
                    std::get<StructSpec>(spec).members.at(site.index).name:
                    std::get<UnionSpec>(spec).branches.at(site.index).name;
                const auto debit=budget.charge(1,1,(std::min)(name.size(),declared.size()));
                if(debit!=Status::Ok) return debit;
                if(name==declared) {out=i;return Status::Ok;}
            }
            return Status::NotFound;
        } catch(...) {return Status::Error;}
    }

Status NativeData::describe_handle(const StorageState& control,std::uint64_t base,std::uint64_t view,
                                  const DataMemberHandle& handle,RuntimeMemberInfo& out,
                                  OperationBudget& budget,std::size_t* resolved_slot) noexcept {
        if(handle.storage_id!=control.storage_id || handle.view_id!=view || handle.epoch!=control.revision)
            return Status::Precondition;
        RuntimeMemberInfo info{};
        std::size_t slot=0;
        const auto status=describe_id(*control.payload,base,handle.public_id,info,budget,{},&slot);
        if(status!=Status::Ok) return status;
        if(!handle.serial) {
            if(!info.present) return Status::NotFound;
        } else {
            // 예약 serial도 증가 순서로 append되며 erase는 상대 순서를 보존한다.
            const auto& reservations=control.reservations;
            const auto debit=budget.charge(binary_lookup_steps(reservations.size()),0,0);
            if(debit!=Status::Ok) return debit;
            const auto it=std::lower_bound(reservations.begin(),reservations.end(),handle.serial,
                [](const MemberReservation& r,std::uint64_t serial){return r.handle.serial<serial;});
            if(it==reservations.end() || it->map_key || !same_handle(it->handle,handle) || info.present)
                return Status::Precondition;
        }
        if(resolved_slot && info.declaration_id) *resolved_slot=slot;
        info.handle=handle;out=std::move(info);return Status::Ok;
    }

Status NativeData::handle_selector(const StorageState& control,std::uint64_t base,std::uint64_t view,
                                   const DataMemberHandle& handle,ValueSelector& out,OperationBudget& budget) noexcept {
        RuntimeMemberInfo info{};
        const auto status=describe_handle(control,base,view,handle,info,budget);
        if(status!=Status::Ok) return status;
        if(!info.present) return Status::NotFound;
        if(handle.public_id==native_self_id) {out.path.clear();return Status::Ok;}
        const auto debit=budget.charge(1,1,sizeof(SelectorStep));
        if(debit!=Status::Ok) return debit;
        try {
            ValueSelector next;
            if(info.declaration_id) next.path.emplace_back(MemberSelector{*info.declaration_id});
            else next.path.emplace_back(IndexSelector{handle.public_id});
            out=std::move(next);return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

Status NativeData::write_handle(StorageState& control,std::uint64_t base,std::uint64_t view,
                               const DataMemberHandle& handle,const ValueInput& input,
                               OperationBudget& budget) noexcept {
        if(control.revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        RuntimeMemberInfo info{};
        std::size_t slot=0;
        const auto status=describe_handle(control,base,view,handle,info,budget,&slot);
        if(status!=Status::Ok) return status;
        auto& payload=*control.payload;
        Status changed;
        if(handle.public_id==native_self_id) changed=write_value(payload,input,budget);
        else if(handle.serial && !info.declaration_id) {
            // 예약된 sequence append는 기존 scalar append 구현을 직접 재사용한다.
            changed=append_scalar(payload,base,input,budget);
        } else {
            if(budget.remaining().depth<1) return Status::BudgetExceeded;
            if(info.declaration_id) {
                auto* record=record_at(payload,base);
                if(!record) return Status::Error;
                changed=write_field(payload,*record,slot,input,budget);
            } else changed=write_collection_element(payload,base,handle.public_id,input,budget);
        }
        if(changed==Status::Ok) ++control.revision;
        return changed;
    }

// Read-only value comparison uses the same live payload and budget.
template<class T>
bool NativeData::equal_atom(const T& a,const T& b) noexcept {
        if constexpr(std::is_same_v<T,Binary128>) {
            const auto classify=[](const Binary128& value) {
                const auto& bits=value.bits;
                bool fraction=false;
                for(std::size_t i=2;i<bits.size();++i) fraction|=bits[i]!=0;
                const auto exponent=((static_cast<unsigned>(bits[0])&0x7fu)<<8)|bits[1];
                return std::pair<bool,bool>{exponent==0x7fffu && fraction,exponent==0 && !fraction};
            };
            const auto x=classify(a),y=classify(b);
            return !x.first && !y.first && ((x.second && y.second) || a.bits==b.bits);
        } else return a==b;
    }

template<class V>
bool NativeData::equal_scalar_variant(const V& a,const V& b) noexcept {
        return std::visit([&](const auto& value) {
            using T=std::decay_t<decltype(value)>;
            const auto* other=std::get_if<T>(&b);
            return other && equal_atom(value,*other);
        },a);
    }

template<class S>
Status NativeData::equal_text(const S& a,const S& b,bool& equal,OperationBudget& budget) noexcept {
        if(a.size()!=b.size()) {equal=false;return budget.charge(1,0,0);}
        if(a.size()>(std::numeric_limits<std::size_t>::max)()/sizeof(typename S::value_type))
            return Status::BudgetExceeded;
        const auto debit=budget.charge(a.size(),0,a.size()*sizeof(typename S::value_type));
        if(debit!=Status::Ok) return debit;
        equal=a==b;return Status::Ok;
    }


Status NativeData::equal_block(const TypedBlock& a,const TypedBlock& b,bool& equal,
                              OperationBudget& budget) noexcept {
        if(a.kind_!=b.kind_ || a.size()!=b.size()) {equal=false;return budget.charge(1,0,0);}
        const auto debit=a.charge_elements(a.size(),0,budget);if(debit!=Status::Ok) return debit;
        return a.visit_values<Status>([&](const auto& values) {
            using V=std::decay_t<decltype(values)>;
            const auto* other=std::get_if<V>(&b.values_);
            if(!other) return Status::Error;
            equal=std::equal(values.begin(),values.end(),other->begin(),
                [](const auto& x,const auto& y){return equal_atom(x,y);});
            return Status::Ok;
        });
    }

Status NativeData::equal_payload(const StorageState& left,const StorageState& right,bool& out,
                                OperationBudget& budget,const LoanRecord* lhs,const LoanRecord* rhs) noexcept {
        try {
            const auto& a=*left.payload;const auto& b=*right.payload;
            const auto initial=budget.charge(1,1,0);if(initial!=Status::Ok) return initial;
            const auto type_a=lhs?declared_type(a,lhs->declared_node):a.layout.model_type();
            const auto type_b=rhs?declared_type(b,rhs->declared_node):b.layout.model_type();
            const bool shared=type_a.same_snapshot(type_b);
            if(!shared){
                // 서로 다른 arena의 숫자 NodeId는 의미가 없다. 선언 및 metadata부터 비교한다.
                ResolvedTypeComparison comparison(budget.remaining().steps,&budget);
                bool equivalent=false;
                try {equivalent=comparison.compare(type_a,type_b);}
                catch(const ValidationStepsExceeded&){return Status::BudgetExceeded;}
                if(!equivalent){out=false;return Status::Ok;}
            }
            bool equal=true;
            if(const auto* value=std::get_if<FixedScalarValue>(&a.value)) {
                const auto* other=std::get_if<FixedScalarValue>(&b.value);
                const auto debit=budget.charge(1,1,FixedScalarStorage::width(a.resolved_type.spec()));
                if(debit!=Status::Ok) return debit;
                out=other && equal_scalar_variant(*value,*other);return Status::Ok;
            }
            if(const auto* value=std::get_if<Text8>(&a.value)) {
                const auto* other=std::get_if<Text8>(&b.value);if(!other) return Status::Error;
                const auto status=equal_text(*value,*other,equal,budget);
                if(status==Status::Ok) out=equal;return status;
            }
            if(const auto* value=std::get_if<Text16>(&a.value)) {
                const auto* other=std::get_if<Text16>(&b.value);if(!other) return Status::Error;
                const auto status=equal_text(*value,*other,equal,budget);
                if(status==Status::Ok) out=equal;return status;
            }
            using Pair=std::pair<std::uint64_t,std::uint64_t>;
            // Comparison scratch belongs to this operation, never either sample.
            // enqueue precharges every growth before reserve, including relocation.
            std::vector<Pair> work;
            const auto enqueue=[&](Pair item)->Status {
                const auto debit=budget.charge(1,1,sizeof(Pair));if(debit!=Status::Ok) return debit;
                if(work.size()==work.capacity()) {
                    const auto old=work.capacity(),max=work.max_size();if(old==max) return Status::LimitExceeded;
                    const auto next=old?(old>max-old?max:old*2):std::size_t{1};
                    if(next>(std::numeric_limits<std::size_t>::max)()/sizeof(Pair)) return Status::LimitExceeded;
                    const auto charged=budget.charge(work.size(),0,next*sizeof(Pair));if(charged!=Status::Ok) return charged;
                    work.reserve(next);
                }
                work.push_back(item);return Status::Ok;
            };
            const auto first_a=lhs?lhs->instance:std::uint64_t{1};
            const auto first_b=rhs?rhs->instance:std::uint64_t{1};
            const auto* anchor_a=record_at(a,first_a);
            const auto* anchor_b=record_at(b,first_b);
            const auto offset_a=anchor_a && anchor_a->depth?anchor_a->depth-1:0;
            const auto offset_b=anchor_b && anchor_b->depth?anchor_b->depth-1:0;
            auto status=enqueue({first_a,first_b});if(status!=Status::Ok) return status;
            for(std::size_t cursor=0;equal && cursor<work.size();++cursor) {
                const auto [id,other_id]=work[cursor];
                if(const auto* block=block_at(a,id)) {
                    const auto* other=block_at(b,other_id);if(!other) return Status::Error;
                    status=equal_block(*block,*other,equal,budget);if(status!=Status::Ok) return status;
                    continue;
                }
                const auto* x=record_at(a,id);const auto* y=record_at(b,other_id);
                if(!x || !y || x->depth<=offset_a || y->depth<=offset_b)return Status::Error;
                if(x->depth-offset_a>budget.remaining().depth || y->depth-offset_b>budget.remaining().depth)
                    return Status::BudgetExceeded;
                if(shared && a.layout.state_->model_nodes[x->node]!=b.layout.state_->model_nodes[y->node])
                    return Status::Error;
                if(bool(x->choice)!=bool(y->choice) || bool(x->bits)!=bool(y->bits) ||
                   bool(x->elements)!=bool(y->elements) || bool(x->text)!=bool(y->text) ||
                   bool(x->map)!=bool(y->map)) return Status::Error;
                if(x->choice) {
                    if(!x->choice->selected || !y->choice->selected) return Status::Error;
                    status=budget.charge(1,1,FixedScalarStorage::width(node_spec(a,x->choice->resolved)));
                    if(status!=Status::Ok) return status;
                    equal=x->choice->active==y->choice->active &&
                        equal_scalar_variant(x->choice->discriminator,y->choice->discriminator);
                    if(!equal) break;
                }
                if(x->bits) {
                    status=equal_text(*x->bits,*y->bits,equal,budget);
                    if(status!=Status::Ok) return status;
                    continue;
                }
                if(x->elements) {
                    if(x->elements->size()!=y->elements->size()) {equal=false;break;}
                    for(std::size_t i=0;i<x->elements->size();++i) {
                        status=enqueue({(*x->elements)[i],(*y->elements)[i]});if(status!=Status::Ok) return status;
                    }
                    continue;
                }
                if(x->text) {
                    status=std::visit([&](const auto& values)->Status {
                        using V=std::decay_t<decltype(values)>;
                        const auto* other=std::get_if<V>(&y->text->values);if(!other) return Status::Error;
                        if(values.size()!=other->size()) {equal=false;return Status::Ok;}
                        for(std::size_t i=0;equal && i<values.size();++i) {
                            const auto debit=budget.charge(1,1,0);if(debit!=Status::Ok) return debit;
                            const auto result=equal_text(values[i],(*other)[i],equal,budget);
                            if(result!=Status::Ok) return result;
                        }
                        return Status::Ok;
                    },x->text->values);
                    if(status!=Status::Ok) return status;
                    continue;
                }
                const auto& xf=x->aggregate.fields;const auto& yf=y->aggregate.fields;
                if(xf.size()!=yf.size()) {equal=false;break;}
                if(x->map && (!x->map_index || !y->map_index ||
                   x->map_index->size()!=xf.size()/2 || y->map_index->size()!=yf.size()/2)) return Status::Error;
                for(std::size_t i=0;equal && i<xf.size();++i) {
                    const auto debit=budget.charge(1,1,0);if(debit!=Status::Ok) return debit;
                    const auto xi=x->map?2*(*x->map_index)[i/2]+i%2:i;
                    const auto yi=y->map?2*(*y->map_index)[i/2]+i%2:i;
                    if(xi>=xf.size() || yi>=yf.size()) return Status::Error;
                    const auto& u=xf[xi].value;const auto& v=yf[yi].value;
                    if(bool(u)!=bool(v)) {equal=false;break;}
                    if(!u) continue; // 정상 발행 표본에서는 required 활성 값이 항상 존재.
                    status=std::visit([&](const auto& value)->Status {
                        using T=std::decay_t<decltype(value)>;
                        const auto* other=std::get_if<T>(&*v);if(!other) return Status::Error;
                        if constexpr(std::is_same_v<T,ChildInstance>) return enqueue({value.id,other->id});
                        else if constexpr(std::is_same_v<T,FixedScalarValue>) {
                            const auto charge=budget.charge(1,1,FixedScalarStorage::width(field_spec(a,xf[xi])));
                            if(charge!=Status::Ok) return charge;
                            equal=equal_scalar_variant(value,*other);return Status::Ok;
                        } else return equal_text(value,*other,equal,budget);
                    },*u);
                    if(status!=Status::Ok) return status;
                }
            }
            out=equal;return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

namespace {
Status scalar_text_kind(const NativeData& sample,OperationBudget& budget,Kind& kind) noexcept {
    if(!sample)return Status::Precondition;
    const auto layout=sample.layout();
    if(!layout)return Status::Precondition;
    auto root=layout.root();
    const auto st=layout.resolve_alias(root,budget);if(st!=Status::Ok)return st;
    kind=(*layout.nodes())[root].kind;
    switch(kind){
    case Kind::Boolean:case Kind::Byte:
    case Kind::Int8:case Kind::Int16:case Kind::Int32:case Kind::Int64:
    case Kind::UInt8:case Kind::UInt16:case Kind::UInt32:case Kind::UInt64:
    case Kind::Float32:case Kind::Float64:
    case Kind::String8:case Kind::String16:return Status::Ok;
    default:return Status::Unsupported;
    }
}
bool xml_character(std::uint32_t cp) noexcept {
    return cp==9 || cp==10 || cp==13 || (cp>=32 && cp<=0xd7ff) ||
           (cp>=0xe000 && cp<=0xfffd) || (cp>=0x10000 && cp<=0x10ffff);
}

bool json_escape(std::string_view input,std::size_t& pos,std::uint32_t& cp) noexcept {
    if(pos>=input.size())return false;
    const auto digit4=[&](std::uint32_t& n){
        if(input.size()-pos<4)return false;
        const auto* begin=input.data()+pos;
        const auto result=std::from_chars(begin,begin+4,n,16);
        pos+=4;
        return result.ec==std::errc{} && result.ptr==begin+4;
    };
    const auto c=input[pos++];
    switch(c){
    case '"':case '\\':case '/':cp=static_cast<unsigned char>(c);return true;
    case 'b':cp=8;return true;
    case 'f':cp=12;return true;
    case 'n':cp=10;return true;
    case 'r':cp=13;return true;
    case 't':cp=9;return true;
    case 'u':break;
    default:return false;
    }
    if(!digit4(cp) || !cp)return false;
    if(cp<0xd800 || cp>0xdfff)return true;
    if(cp>0xdbff || input.substr(pos,2)!="\\u")return false;
    pos+=2;
    std::uint32_t low=0;
    if(!digit4(low) || low<0xdc00 || low>0xdfff)return false;
    cp=0x10000+((cp-0xd800)<<10)+(low-0xdc00);
    return true;
}

bool xml_reference(std::string_view input,std::size_t& pos,std::uint32_t& cp) noexcept {
    const auto end=input.find(';',pos);
    if(end==std::string_view::npos)return false;
    auto name=input.substr(pos,end-pos);
    pos=end+1;
    if(name=="amp")cp='&';
    else if(name=="lt")cp='<';
    else if(name=="gt")cp='>';
    else if(name=="apos")cp='\'';
    else if(name=="quot")cp='"';
    else{
        if(name.empty() || name.front()!='#')return false;
        name.remove_prefix(1);
        const bool hex=!name.empty() && name.front()=='x';
        if(hex)name.remove_prefix(1);
        if(name.empty())return false;
        const auto* last=name.data()+name.size();
        const auto result=std::from_chars(name.data(),last,cp,hex?16:10);
        if(result.ec!=std::errc{} || result.ptr!=last)return false;
    }
    return xml_character(cp);
}

Status read_string_token(DataSyntax syntax,std::string_view input,Kind kind,
                         NativeData& sample,OperationBudget& budget) noexcept {
    const bool json=syntax==DataSyntax::Json;
    if(json){
        if(input.size()<2 || input.front()!='"' || input.back()!='"')return Status::Malformed;
        input.remove_prefix(1);
        input.remove_suffix(1);
    }else if(input.find("]]>")!=std::string_view::npos)return Status::Malformed;
    const bool wide=kind==Kind::String16;
    const auto width=wide?sizeof(char16_t):sizeof(char);
    if(input.size()>(std::numeric_limits<std::size_t>::max)()/width)return Status::LimitExceeded;
    const auto st=budget.charge(input.size(),1,input.size()*width);if(st!=Status::Ok)return st;
    try{
        std::string narrow;
        std::u16string units;
        if(wide)units.reserve(input.size());else narrow.reserve(input.size());
        for(std::size_t i=0;i<input.size();){
            std::uint32_t cp=0;
            if(!next_utf8_no_nul(input,i,cp))return Status::Malformed;
            if(json){
                if(cp=='"' || cp<32)return Status::Malformed;
                if(cp=='\\' && !json_escape(input,i,cp))return Status::Malformed;
            }else{
                if(cp=='<' || !xml_character(cp))return Status::Malformed;
                if(cp=='\r'){
                    if(i<input.size() && input[i]=='\n')++i;
                    cp='\n';
                }else if(cp=='&' && !xml_reference(input,i,cp))return Status::Malformed;
            }
            if(!wide)append_utf8_scalar(narrow,cp);
            else if(cp<=0xffff)units.push_back(static_cast<char16_t>(cp));
            else{
                cp-=0x10000;
                units.push_back(static_cast<char16_t>(0xd800+(cp>>10)));
                units.push_back(static_cast<char16_t>(0xdc00+(cp&1023)));
            }
        }
        if(wide)return sample.write({},{kind,std::move(units)},budget);
        return sample.write({},{kind,std::move(narrow)},budget);
    }catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(const std::length_error&){return Status::LimitExceeded;}
     catch(...){return Status::Error;}
}

Status write_string_token(DataSyntax syntax,const ValueInput& value,OperationBudget& budget,std::string& out) {
    const auto* narrow=std::get_if<std::string>(&value.scalar);
    const auto* wide=std::get_if<std::u16string>(&value.scalar);
    if((value.kind==Kind::String8 && !narrow) || (value.kind==Kind::String16 && !wide))return Status::Error;
    const bool json=syntax==DataSyntax::Json;
    const auto size=narrow?narrow->size():wide->size();
    auto st=budget.charge(size,1,0);if(st!=Status::Ok)return st;
    if(wide && !valid_utf16_no_nul(*wide))return Status::Malformed;
    std::string next;
    if(json){
        st=budget.charge(1,0,2);if(st!=Status::Ok)return st;
        next.push_back('"');
    }
    for(std::size_t i=0;i<size;){
        std::uint32_t cp=0;
        if(narrow){
            if(!next_utf8_no_nul(*narrow,i,cp))return Status::Malformed;
        }else{
            cp=(*wide)[i++];
            if(cp>=0xd800 && cp<=0xdbff)cp=0x10000+((cp-0xd800)<<10)+((*wide)[i++]-0xdc00);
        }
        std::string_view escaped;
        char control[]="\\u0000";
        if(json){
            if(cp=='"')escaped="\\\"";
            else if(cp=='\\')escaped="\\\\";
            else if(cp<32){
                constexpr char hex[]="0123456789abcdef";
                control[4]=hex[cp>>4];control[5]=hex[cp&15];escaped={control,6};
            }
        }else{
            if(!xml_character(cp))return Status::Unsupported;
            if(cp=='&')escaped="&amp;";
            else if(cp=='<')escaped="&lt;";
            else if(cp=='>')escaped="&gt;";
            else if(cp=='\r')escaped="&#13;";
        }
        const auto bytes=escaped.empty()?(cp<128?1u:cp<2048?2u:cp<65536?3u:4u):escaped.size();
        st=budget.charge(1,0,bytes);if(st!=Status::Ok)return st;
        if(escaped.empty())append_utf8_scalar(next,cp);else next.append(escaped);
    }
    if(json)next.push_back('"');
    out.swap(next);
    return Status::Ok;
}

bool json_number(std::string_view input) noexcept {
    std::size_t pos=0;
    const auto take=[&](char ch){
        if(pos==input.size() || input[pos]!=ch)return false;
        ++pos;return true;
    };
    const auto digits=[&](){
        const auto start=pos;
        while(pos<input.size() && input[pos]>='0' && input[pos]<='9')++pos;
        return pos!=start;
    };
    take('-');
    if(!take('0') && !digits())return false;
    if(take('.') && !digits())return false;
    if(take('e') || take('E')){
        if(!take('+'))take('-');
        if(!digits())return false;
    }
    return pos==input.size();
}
}

Status read_text(DataSyntax syntax,std::string_view input,NativeData& sample,OperationBudget& budget) noexcept {
    if(syntax!=DataSyntax::Json && syntax!=DataSyntax::Xml)return Status::Unsupported;
    auto st=budget.charge(input.size(),1,input.size());if(st!=Status::Ok)return st;
    ValueInput value{};
    st=scalar_text_kind(sample,budget,value.kind);if(st!=Status::Ok)return st;
    if(syntax==DataSyntax::Xml && (value.kind==Kind::String8 || value.kind==Kind::String16))
        return read_string_token(syntax,input,value.kind,sample,budget);
    const auto first=input.find_first_not_of(" \t\r\n");
    if(first==std::string_view::npos)return Status::Malformed;
    input=input.substr(first,input.find_last_not_of(" \t\r\n")-first+1);
    if(value.kind==Kind::String8 || value.kind==Kind::String16)
        return read_string_token(syntax,input,value.kind,sample,budget);
    if(value.kind==Kind::Boolean){
        if(input=="true" || (syntax==DataSyntax::Xml && input=="1"))value.scalar=true;
        else if(input=="false" || (syntax==DataSyntax::Xml && input=="0"))value.scalar=false;
        else return Status::Malformed;
    }else{
        if(syntax==DataSyntax::Json && !json_number(input))return Status::Malformed;
        if(syntax==DataSyntax::Xml && input.front()=='+'){
            input.remove_prefix(1);
            if(input.empty() || input.front()=='-')return Status::Malformed;
        }
        const auto parse=[&](auto number){
            const auto end=input.data()+input.size();
            const auto result=std::from_chars(input.data(),end,number);
            if(result.ec!=std::errc{} || result.ptr!=end)return false;
            if constexpr(std::is_floating_point_v<decltype(number)>)
                if(!std::isfinite(number))return false;
            value.scalar=number;
            return true;
        };
        bool ok=false;
        switch(value.kind){
        case Kind::Float32:ok=parse(float{});break;
        case Kind::Float64:ok=parse(double{});break;
        case Kind::Int8:case Kind::Int16:case Kind::Int32:case Kind::Int64:ok=parse(std::int64_t{});break;
        default:ok=parse(std::uint64_t{});break;
        }
        if(!ok)return Status::Malformed;
    }
    return sample.write({},value,budget);
}

Status write_text(DataSyntax syntax,const NativeData& sample,OperationBudget& budget,std::string& out) noexcept {
    if(syntax!=DataSyntax::Json && syntax!=DataSyntax::Xml)return Status::Unsupported;
    Kind kind{};
    auto st=scalar_text_kind(sample,budget,kind);if(st!=Status::Ok)return st;
    ValueInput value{};
    st=sample.read({},value,budget);if(st!=Status::Ok)return st;
    if(value.kind!=kind)return Status::Precondition;
    try{
        if(kind==Kind::String8 || kind==Kind::String16)return write_string_token(syntax,value,budget,out);
        char buffer[64];
        std::string_view token;
        std::visit([&](const auto& number){
            using V=std::decay_t<decltype(number)>;
            if constexpr(std::is_same_v<V,bool>)token=number?"true":"false";
            else if constexpr(std::is_arithmetic_v<V>){
                if constexpr(std::is_floating_point_v<V>)if(!std::isfinite(number))return;
                const auto result=std::to_chars(buffer,buffer+sizeof(buffer),number);
                if(result.ec==std::errc{})token={buffer,static_cast<std::size_t>(result.ptr-buffer)};
            }
        },value.scalar);
        if(token.empty())return Status::Unsupported;
        st=budget.charge(token.size(),1,token.size());if(st!=Status::Ok)return st;
        std::string next(token);
        out.swap(next);
        return Status::Ok;
    }catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(const std::length_error&){return Status::LimitExceeded;}
     catch(...){return Status::Error;}
}
} // namespace dds::xtypes::detail
