// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NativeData.hpp>

namespace dds::xtypes::detail {

// Union and sequence structural mutations; same owner, journal and candidate state.
Status NativeData::union_branch_for(const PayloadState& payload,const InstanceRecord& record,
                                   const FixedScalarValue& fixed,std::optional<std::size_t>& out,
                                   OperationBudget& budget) noexcept {
        const auto debit=budget.charge(1,1,0);
        if(debit!=Status::Ok) return debit;
        DiscriminatorValue value;
        if(const auto* boolean=std::get_if<bool>(&fixed)) value=std::uint64_t{*boolean?1u:0u};
        else if(const auto* signed_value=std::get_if<std::int64_t>(&fixed)) value=*signed_value;
        else if(const auto* unsigned_value=std::get_if<std::uint64_t>(&fixed)) value=*unsigned_value;
        else return Status::InvalidArgument;
        try {
            const auto& l=*payload.layout.state_;
            out=l.model.arena()->select_union_branch(l.model_nodes[record.node],value);
            if(out && *out>=record.aggregate.fields.size()) return Status::Error;
            return Status::Ok;
        } catch(const std::invalid_argument&) {return Status::InvalidArgument;}
          catch(...) {return Status::Error;}
    }

Status NativeData::select_union_candidate(PayloadState& payload,std::uint64_t id,const ValueInput* input,
                                         std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                         OperationBudget& budget,bool defer_initial,bool build_descendants,
                                         bool decode_scalar) noexcept {
        try {
            auto* record=record_at(payload,id);
            if(!record || !record->choice) return Status::Unsupported;
            auto& choice=*record->choice;
            const auto& spec=node_spec(payload,choice.resolved);
            FixedScalarValue discriminator;
            auto status=input?prepare_node_scalar(payload,choice.resolved,input->kind,input->scalar,budget,discriminator):
                FixedScalarStorage::default_value(declared_type(payload,choice.declared),spec,budget,discriminator);
            if(status!=Status::Ok) return status;
            std::optional<std::size_t> selected;
            status=union_branch_for(payload,*record,discriminator,selected,budget);
            if(status!=Status::Ok) return status;
            return select_prepared_union_candidate(payload,id,discriminator,selected,limit,account,
                budget,defer_initial,build_descendants,decode_scalar);
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

Status NativeData::select_prepared_union_candidate(PayloadState& payload,std::uint64_t id,
                                         const FixedScalarValue& discriminator,std::optional<std::size_t> selected,
                                         std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                         OperationBudget& budget,bool defer_initial,bool build_descendants,
                                         bool decode_scalar) noexcept {
        try {
            auto* record=record_at(payload,id);
            if(!record || !record->choice) return Status::Unsupported;
            auto& choice=*record->choice;
            if(selected && *selected>=record->aggregate.fields.size()) return Status::Error;
            if(choice.active && *choice.active>=record->aggregate.fields.size()) return Status::Error;
            Status status=Status::Ok;
            if(choice.selected && choice.active==selected) {
                choice.discriminator=discriminator;
                return Status::Ok;
            }
            if(choice.active) {
                auto& previous=record->aggregate.fields[*choice.active];
                if(previous.value) {
                    if(const auto* child=std::get_if<ChildInstance>(&*previous.value)) {
                        auto* removed=record_at(payload,child->id);
                        if(!removed || removed->parent_id!=id) return Status::Error;
                        status=reserve_reclaim_work(payload,1,budget);
                        if(status!=Status::Ok) return status;
                        retire_record(payload,*removed);reclaim_descendants(payload);
                    }
                    previous.value.reset();
                }
            }
            choice.discriminator=discriminator;choice.active=selected;choice.selected=true;
            if(!selected) return Status::Ok; // no matching/default case도 유효
            auto& field=record->aggregate.fields[*selected];
            const auto node=field.resolved_node;
            const auto kind=payload.layout.state_->nodes[node].kind;
            const bool compound=kind==Kind::Structure || kind==Kind::Array || kind==Kind::Sequence ||
                kind==Kind::Map || kind==Kind::Union || kind==Kind::Bitset;
            if(!compound && !FixedScalarStorage::width(node_spec(payload,node)) &&
               !std::holds_alternative<StringSpec>(node_spec(payload,node))) return Status::Unsupported;
            if(!compound)
                return !defer_initial && !decode_scalar && build_descendants?
                    initialize_record_defaults(payload,*record,budget):Status::Ok;
            const auto depth=record->depth;
            if(depth==(std::numeric_limits<std::size_t>::max)()) return Status::BudgetExceeded;
            std::uint64_t first=0;
            status=append_record(payload,node,depth+1,limit,account,budget,first,id);
            if(status!=Status::Ok) return status;
            record_at(payload,id)->aggregate.fields[*selected].value.emplace(
                std::in_place_type<ChildInstance>,ChildInstance{first});
            if(!build_descendants) return Status::Ok;
            for(auto child=first;child<payload.next_child;++child) {
                status=build_record(payload,child,limit,account,budget,defer_initial);
                if(status!=Status::Ok) return status;
            }
            if(!defer_initial) {
                for(auto child=first;child<payload.next_child;++child) {
                    status=initialize_record_defaults(payload,*record_at(payload,child),budget);
                    if(status!=Status::Ok) return status;
                }
            }
            return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

Status NativeData::verify_union_branch(const PayloadState& payload,std::uint64_t id,MemberId member,
                                       const ValueInput& discriminator,std::size_t& slot,
                                       OperationBudget& budget,FixedScalarValue& value) noexcept {
        const auto* record=record_at(payload,id);
        if(!record || !record->choice) return Status::Unsupported;
        const auto found=find_slot(payload,*record,member,slot,budget);
        if(found!=Status::Ok) return found;
        if(!scalar_spec(field_spec(payload,record->aggregate.fields[slot]))) return Status::Unsupported;
        const auto prepared=prepare_node_scalar(payload,record->choice->resolved,discriminator.kind,discriminator.scalar,budget,value);
        if(prepared!=Status::Ok) return prepared;
        std::optional<std::size_t> selected;
        const auto status=union_branch_for(payload,*record,value,selected,budget);
        if(status!=Status::Ok) return status;
        return selected==slot?Status::Ok:Status::InvalidArgument;
    }

Status NativeData::write_union_candidate(PayloadState& payload,std::uint64_t id,MemberId member,
                                        const ValueInput& discriminator,const ValueInput& input,
                                        std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                        OperationBudget& budget) noexcept {
        std::size_t slot=0;
        FixedScalarValue prepared;
        auto status=verify_union_branch(payload,id,member,discriminator,slot,budget,prepared);
        if(status!=Status::Ok) return status;
        status=select_prepared_union_candidate(payload,id,prepared,slot,limit,account,budget,true,true);
        if(status!=Status::Ok) return status;
        return write_field(payload,*record_at(payload,id),slot,input,budget);
    }

Status NativeData::write_union_instance(StorageState& control,std::uint64_t id,MemberId member,
                                       const ValueInput& discriminator,const ValueInput& input,
                                       OperationBudget& budget) noexcept {
        if(control.revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        auto& payload=*control.payload;
        std::size_t slot=0;
        FixedScalarValue next_discriminator;
        auto status=verify_union_branch(payload,id,member,discriminator,slot,budget,next_discriminator);
        if(status!=Status::Ok) return status;
        auto* record=record_at(payload,id);
        auto& choice=*record->choice;
        // 명시 scalar/text branch는 전체 표본 대신 같은 owner의 단일 field 후보를 준비한다.
        // discriminator/값/회수 비용 검증이 끝나기 전에는 공개 슬롯과 revision을 변경하지 않는다.
        if(!choice.selected) return Status::Precondition;
        auto& fields=record->aggregate.fields;
        const auto previous=choice.active;
        if(previous && *previous>=fields.size()) return Status::Error;
        if(previous!=slot && fields[slot].value) return Status::Error;
        AggregateValueSlots::Field candidate{fields[slot].resolved_node,std::nullopt};
        status=write_field_value(payload,candidate,fields.get_allocator(),input.kind,input.scalar,budget);
        if(status!=Status::Ok) return status;
        if(!candidate.value) return Status::Error;
        return publish_union_local(control,id,slot,next_discriminator,candidate.value,budget);
    }

Status NativeData::publish_union_local(StorageState& control,std::uint64_t id,
                                      std::optional<std::size_t> selected,const FixedScalarValue& discriminator,
                                      std::optional<FieldValue>& candidate,OperationBudget& budget) noexcept {
        auto& payload=*control.payload;
        auto* record=record_at(payload,id);
        if(!record || !record->choice || !record->choice->selected) return Status::Precondition;
        auto& choice=*record->choice;
        auto& fields=record->aggregate.fields;
        const auto previous=choice.active;
        if(previous && *previous>=fields.size()) return Status::Error;
        if(selected && *selected>=fields.size()) return Status::Error;
        if(!selected && candidate) return Status::Error;
        if(selected && previous!=selected && fields[*selected].value) return Status::Error;
        InstanceRecord* removed=nullptr;
        if(previous && fields[*previous].value) {
            if(const auto* child=std::get_if<ChildInstance>(&*fields[*previous].value)) {
                if(previous==selected || child->id<=id) return Status::Error;
                removed=record_at(payload,child->id);
                if(!removed || removed->parent_id!=id) return Status::Error;
                const auto status=reserve_reclaim_work(payload,1,budget);
                if(status!=Status::Ok) return status;
            }
        }
        static_assert(std::is_nothrow_move_constructible_v<FieldValue>);
        static_assert(std::is_nothrow_copy_assignable_v<FixedScalarValue>);
        if(removed) {retire_record(payload,*removed);reclaim_descendants(payload);}
        if(previous && previous!=selected) fields[*previous].value.reset();
        if(selected) {
            if(candidate) fields[*selected].value.emplace(std::move(*candidate));
            else fields[*selected].value.reset();
        }
        choice.discriminator=discriminator;choice.active=selected;
        ++control.revision;
        return Status::Ok;
    }

Status NativeData::active_union_member(const PayloadState& payload,std::uint64_t id,
                                      std::optional<MemberId>& out,OperationBudget& budget) noexcept {
        const auto* record=record_at(payload,id);
        if(!record || !record->choice) return Status::Unsupported;
        if(!record->choice->selected) return Status::Precondition;
        const auto debit=budget.charge(1,1,0);if(debit!=Status::Ok) return debit;
        if(record->choice->active) out=record_slots(payload,*record)[*record->choice->active].member;
        else out.reset();
        return Status::Ok;
    }

Status NativeData::select_union_instance(StorageState& control,std::uint64_t id,const ValueInput& input,
                                        OperationBudget& budget) noexcept {
        const auto* record=record_at(*control.payload,id);
        if(!record || !record->choice) return Status::Unsupported;
        if(control.revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        // 같은 branch에서는 discriminator만 검증하고 교체한다. 활성 값과
        // 하위 ID는 유지한다.
        FixedScalarValue discriminator;
        auto status=prepare_node_scalar(*control.payload,record->choice->resolved,
                                                input.kind,input.scalar,budget,discriminator);
        if(status!=Status::Ok) return status;
        std::optional<std::size_t> selected;
        status=union_branch_for(*control.payload,*record,discriminator,selected,budget);
        if(status!=Status::Ok) return status;
        if(record->choice->selected && record->choice->active==selected) {
            record_at(*control.payload,id)->choice->discriminator=discriminator;
            ++control.revision;return Status::Ok;
        }
        // scalar/default 및 no-active 전환은 전체 후보 없이 기존 기본값 계약을 재사용한다.
        if(record->choice->selected && (!selected ||
            scalar_spec(field_spec(*control.payload,record->aggregate.fields[*selected])))) {
            try {
                std::optional<FieldValue> prepared;
                if(selected) {
                    AggregateValueSlots::Field field{record->aggregate.fields[*selected].resolved_node,std::nullopt};
                    if(!record_slots(*control.payload,*record)[*selected].optional) {
                        status=prepare_field_default(*control.payload,*record,*selected,field,budget);
                        if(status!=Status::Ok) return status;
                    }
                    if(field.value) prepared.emplace(std::move(*field.value));
                }
                return publish_union_local(control,id,selected,discriminator,prepared,budget);
            } catch(const std::length_error&) {return Status::LimitExceeded;}
              catch(const std::bad_alloc&) {return Status::NoMemory;}
              catch(...) {return Status::Error;}
        }
        if(record->choice->selected && selected) {
            const auto previous=record->choice->active;
            if(previous && *previous>=record->aggregate.fields.size()) return Status::Error;
            const bool old_compound=previous && record->aggregate.fields[*previous].value &&
                std::holds_alternative<ChildInstance>(*record->aggregate.fields[*previous].value);
            {
                // Only charge retiring descendants against the temporary instance ceiling.
                // The allocator still accounts for both subtrees until publication.
                auto limit=control.limits.max_live_instances;
                if(old_compound){
                    const auto retired=std::get<ChildInstance>(*record->aggregate.fields[*previous].value).id;
                    const auto& source=*control.payload;
                    const auto scan=budget.charge(source.children.size(),0,0);
                    if(scan!=Status::Ok)return scan;
                    for(const auto& entry:source.children){
                        if(!entry.alive || entry.identity<retired)continue;
                        auto cursor=entry.identity;
                        while(cursor>retired){
                            const auto work=budget.charge(1,0,0);
                            if(work!=Status::Ok)return work;
                            const auto* ancestor=record_at(source,cursor);
                            if(!ancestor || ancestor->parent_id>=cursor)return Status::Error;
                            cursor=ancestor->parent_id;
                        }
                        if(cursor==retired && limit<(std::numeric_limits<std::size_t>::max)())++limit;
                    }
                }
                auto& payload=*control.payload;
                const auto node=record->aggregate.fields[*selected].resolved_node;
                const auto kind=payload.layout.state_->nodes[node].kind;
                if(kind!=Kind::Structure && kind!=Kind::Array && kind!=Kind::Sequence &&
                   kind!=Kind::Map && kind!=Kind::Union && kind!=Kind::Bitset) return Status::Unsupported;
                const auto depth=record->depth;
                if(depth==(std::numeric_limits<std::size_t>::max)()) return Status::BudgetExceeded;
                AppendJournal journal(payload);
                try {
                    std::uint64_t first=0;
                    status=append_record(payload,node,depth+1,limit,
                                         control.account,budget,first,id);
                    if(status!=Status::Ok) return status;
                    for(auto child=first;child<payload.next_child;++child) {
                        status=build_record(payload,child,limit,control.account,budget);
                        if(status!=Status::Ok) return status;
                    }
                    for(auto child=first;child<payload.next_child;++child) {
                        status=initialize_record_defaults(payload,*record_at(payload,child),budget);
                        if(status!=Status::Ok) return status;
                    }
                    std::optional<FieldValue> prepared;
                    prepared.emplace(std::in_place_type<ChildInstance>,ChildInstance{first});
                    status=publish_union_local(control,id,selected,discriminator,prepared,budget);
                    if(status!=Status::Ok) return status;
                    journal.commit();return Status::Ok;
                } catch(const std::length_error&) {return Status::LimitExceeded;}
                  catch(const std::bad_alloc&) {return Status::NoMemory;}
                  catch(...) {return Status::Error;}
            }
        }
        std::shared_ptr<PayloadState> candidate;
        status=prepare_payload_candidate(control,budget,candidate);
        if(status!=Status::Ok) return status;
        status=select_prepared_union_candidate(*candidate,id,discriminator,selected,
            control.limits.max_live_instances,control.account,budget,false,true);
        if(status!=Status::Ok) return status;
        control.payload.swap(candidate);++control.revision;return Status::Ok;
    }

Status NativeData::read_discriminator(const PayloadState& payload,std::uint64_t id,ValueInput& out,
                                     OperationBudget& budget) noexcept {
        const auto* record=record_at(payload,id);
        if(!record || !record->choice) return Status::Unsupported;
        const auto& choice=*record->choice;
        if(!choice.selected) return Status::NotFound;
        const auto& spec=node_spec(payload,choice.resolved);
        const auto debit=budget.charge(1,1,FixedScalarStorage::width(spec));
        if(debit!=Status::Ok) return debit;
        ValueInput next{binding_kind(spec),FixedScalarStorage::export_value(choice.discriminator)};
        out=std::move(next);return Status::Ok;
    }

Status NativeData::resize_elements(PayloadState& payload,std::uint64_t id,std::uint64_t count,
                                  std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                  OperationBudget& budget,bool defer_initial) noexcept {
        try {
            auto* record=record_at(payload,id);
            if(!record || !record->elements) return Status::Unsupported;
            const auto& node=payload.layout.state_->nodes[record->node];
            if(node.kind!=Kind::Sequence) return Status::Unsupported;
            const auto cap=node.bound?node.bound:(std::numeric_limits<std::uint32_t>::max)();
            if(count>cap || count>record->elements->max_size()) return Status::LimitExceeded;
            const auto old=record->elements->size();
            if(count==old) return budget.charge(1,0,0);
            if(count>old) return grow_compound(payload,id,count,limit,account,budget,defer_initial);
            // 직접 제거 대상의 provenance와 전체 회수 비용을 먼저 검증한다.
            const auto removed_count=old-static_cast<std::size_t>(count);
            const auto scan=budget.charge(removed_count,0,0);
            if(scan!=Status::Ok) return scan;
            for(std::size_t i=static_cast<std::size_t>(count);i<old;++i) {
                const auto child=(*record->elements)[i];
                const auto* removed=record_at(payload,child);
                if(!removed || removed->parent_id!=id) return Status::Error;
            }
            const auto debit=reserve_reclaim_work(payload,removed_count,budget);
            if(debit!=Status::Ok) return debit;
            for(std::size_t i=static_cast<std::size_t>(count);i<old;++i)
                retire_record(payload,*record_at(payload,(*record->elements)[i]));
            reclaim_descendants(payload);
            record_at(payload,id)->elements->resize(static_cast<std::size_t>(count));
            return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

Status NativeData::resize_instance(StorageState& control,std::uint64_t id,std::uint64_t count,
                                  OperationBudget& budget) noexcept {
        if(control.revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        if(auto* block=block_at(*control.payload,id)) {
            const auto before=block->size();
            const auto status=block->resize(count,budget);
            if(status==Status::Ok && block->size()!=before) ++control.revision;
            return status;
        }
        auto* record=record_at(*control.payload,id);
        if(record && record->text) {
            const auto before=record->text->size();
            const auto status=resize_text(*control.payload,*record,count,budget);
            if(status==Status::Ok && count!=before) ++control.revision;
            return status;
        }
        if(!record || !record->elements) return Status::Unsupported;
        const auto& node=control.payload->layout.state_->nodes[record->node];
        if(node.kind!=Kind::Sequence) return Status::Unsupported;
        const auto cap=node.bound?node.bound:(std::numeric_limits<std::uint32_t>::max)();
        if(count>cap || count>record->elements->max_size()) return Status::LimitExceeded;
        if(count==record->elements->size()) return budget.charge(1,0,0);
        // 성장 실패는 tail과 element links만 되돌린다. 축소는 모든 회수
        // 비용/provenance 검사 이후 no-throw 삭제이므로 후보 복제 불필요.
        AppendJournal journal(*control.payload,id);
        const auto status=resize_elements(*control.payload,id,count,control.limits.max_live_instances,
                                          control.account,budget);
        if(status!=Status::Ok) return status;
        journal.commit();++control.revision;
        return Status::Ok;
    }

} // namespace dds::xtypes::detail
