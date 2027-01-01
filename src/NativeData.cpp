// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NativeData.hpp>
#include <algorithm>
#include <new>

namespace dds::xtypes::detail {

// Private DAT storage constructors/guards and templates instantiated only here.

NativeData::AggregateValueSlots::AggregateValueSlots(const SampleStorageAllocator<std::byte>& account)
            : fields(SampleStorageAllocator<Field>(account)) {}

NativeData::TextCollection::TextCollection(std::uint32_t d,std::uint32_t r,Kind kind,const SampleStorageAllocator<std::byte>& owner)
            : declared(d),resolved(r),values(std::in_place_type<TextValues<char>>,
                SampleStorageAllocator<Text8>(owner)) {
            if(kind==Kind::String16) values.emplace<TextValues<char16_t>>(SampleStorageAllocator<Text16>(owner));
        }

std::size_t NativeData::TextCollection::size() const noexcept {
            return std::visit([](const auto& v){return v.size();},values);
        }

NativeData::InstanceRecord::InstanceRecord(const SampleStorageAllocator<std::byte>& account,
                                std::uint32_t layout_node,std::size_t logical_depth)
            : node(layout_node),depth(logical_depth),aggregate(account) {}

NativeData::PayloadState::PayloadState(ValueLayout layout_value,TypeRef resolved,Kind scalar_kind,
                     const SampleStorageAllocator<std::byte>& owner)
            : layout(std::move(layout_value)),resolved_type(std::move(resolved)),kind(scalar_kind),
              children(SampleStorageAllocator<InstanceRecord>(owner)) {}

NativeData::StorageState::StorageState(DataAccessLimits configured,SampleStorageAllocator<std::byte> owner,
                     std::shared_ptr<PayloadState> value)
            : limits(configured),account(std::move(owner)),payload(std::move(value)),
              loans(SampleStorageAllocator<LoanRecord>(account)),
              reservations(SampleStorageAllocator<MemberReservation>(account)) {}

NativeData::AppendJournal::AppendJournal(PayloadState& payload,std::uint64_t sequence) noexcept
            : payload_(payload),first_new_(payload.next_child),live_(payload.live_children),sequence_(sequence),
              elements_(sequence?record_at(payload,sequence)->elements->size():0) {}

NativeData::AppendJournal::~AppendJournal() noexcept {
            if(committed_) return;
            if(sequence_) {
                auto& values=*record_at(payload_,sequence_)->elements;
                while(values.size()>elements_) values.pop_back();
            }
            while(!payload_.children.empty() && payload_.children.back().identity>=first_new_)
                payload_.children.pop_back();
            payload_.live_children=live_;
        }

void NativeData::AppendJournal::commit() noexcept {committed_=true;}

template<class Visitor>
Status NativeData::visit_bitfields(const PayloadState& payload,const InstanceRecord& record,
                                  OperationBudget& budget,Visitor visitor) noexcept {
        if(!record.bits) return Status::Unsupported;
        try {
            const auto& layout=*payload.layout.state_;
            const auto arena=layout.model.arena();
            auto node=layout.model_nodes[record.node];
            for(;;) {
                const auto step=budget.charge(1,0,0);
                if(step!=Status::Ok) return step;
                const auto& spec=arena->at(node);
                if(const auto* alias=std::get_if<AliasSpec>(&spec)) {
                    node=alias->base;continue;
                }
                const auto* bits=std::get_if<BitsetSpec>(&spec);
                if(!bits) return Status::Error;
                for(std::size_t i=0;i<bits->fields.size();++i) {
                    const auto debit=budget.charge(1,1,0);
                    if(debit!=Status::Ok) return debit;
                    if(!visitor(bits->fields[i],arena->bitfield_position(node,i))) return Status::Ok;
                }
                if(!bits->base) return Status::Ok;
                node=*bits->base;
            }
        } catch(...) {return Status::Error;}
    }

template<class Char>
Status NativeData::write_field_text(AggregateValueSlots::Field& field,std::basic_string_view<Char> input,
                                   const StringSpec& spec,
                                   const SampleStorageAllocator<AggregateValueSlots::Field>& owner,
                                   OperationBudget& budget,bool validated) noexcept {
        using Storage=typename StringSampleStorage<Char>::Storage;
        try {
            if (field.value)
                return assign_text<Char>(std::get<Storage>(*field.value),input,spec,budget,validated);
            Storage candidate{SampleStorageAllocator<Char>(owner)};
            const auto status=assign_text<Char>(candidate,input,spec,budget,validated);
            if (status!=Status::Ok) return status;
            // allocator를 포함한 move construction만 사용한다. 다른 allocator로의
            // move assignment를 하지 않으며 성공 이후 추가 allocation은 없다.
            static_assert(std::is_nothrow_move_constructible_v<Storage>);
            field.value.emplace(std::in_place_type<Storage>,std::move(candidate));
            return Status::Ok;
        } catch (const std::length_error&) { return Status::LimitExceeded; }
          catch (const std::bad_alloc&) { return Status::NoMemory; }
          catch (...) { return Status::Error; }
    }

template<class Char>
Status NativeData::default_field_text(AggregateValueSlots::Field& field,const StringSpec& spec,
                                     const MemberDefaultSelection& selection,
                                     const SampleStorageAllocator<AggregateValueSlots::Field>& owner,
                                     OperationBudget& budget) noexcept {
        using Ops=StringSampleStorage<Char>;
        typename Ops::View input;
        if (selection.kind==MemberDefaultKind::Unknown || selection.kind==MemberDefaultKind::Absent)
            return Status::InsufficientInformation;
        if (selection.kind==MemberDefaultKind::Explicit || selection.kind==MemberDefaultKind::AliasDefault) {
            if (!selection.value) return Status::Error;
            const auto* text=std::get_if<typename Ops::Value>(selection.value);
            if (!text) return Status::InvalidArgument;
            input=typename Ops::View(*text);
        }
        return write_field_text<Char>(field,input,spec,owner,budget);
    }

template<class Char>
Status NativeData::validate_key_text(const StringSpec& spec,const ScalarValue& value,
                                    OperationBudget& budget) noexcept {
        const auto* str=std::get_if<std::basic_string<Char>>(&value);
        if(!str) return Status::InvalidArgument;
        const auto size=str->size();
        if(spec.bound && size>spec.bound) return Status::LimitExceeded;
        if(size==(std::numeric_limits<std::size_t>::max)()) return Status::BudgetExceeded;
        const auto debit=budget.charge(1+size,size,0);
        if(debit!=Status::Ok) return debit;
        if constexpr(std::is_same_v<Char,char>)
            return valid_utf8_no_nul(*str)?Status::Ok:Status::InvalidArgument;
        else return valid_utf16_no_nul(*str)?Status::Ok:Status::InvalidArgument;
    }

template<class Char>
Status NativeData::compare_key_text(const typename StringSampleStorage<Char>::Storage& saved,
                                  const std::basic_string<Char>& input,int& order,OperationBudget& budget) noexcept {
        const auto count=(std::min)(saved.size(),input.size());
        if(count==(std::numeric_limits<std::size_t>::max)()) return Status::BudgetExceeded;
        const auto debit=budget.charge(1+count,0,0);
        if(debit!=Status::Ok) return debit;
        order=std::basic_string_view<Char>(saved.data(),saved.size()).compare(std::basic_string_view<Char>(input));
        return Status::Ok;
    }

NativeData::ScopedBlockRead::ScopedBlockRead(std::shared_ptr<StorageState> control) noexcept
            : control_(std::move(control)),payload_(control_->payload) {
            // 진입 조건 available()에서 count==0 및 callback_active==false를 보장한다.
            ++control_->scoped_access_count;
            control_->callback_active=true;
        }

NativeData::ScopedBlockRead::~ScopedBlockRead() noexcept {
            payload_.reset();
            control_->callback_active=false;
            --control_->scoped_access_count;
        }

const NativeData::PayloadState& NativeData::ScopedBlockRead::payload() const noexcept { return *payload_; }

bool NativeData::ScopedBlockRead::still_live(std::uint64_t revision) const noexcept {
            return control_->root_alive && control_->payload==payload_ &&
                control_->revision==revision;
        }

template<class Char>
Status NativeData::init_text(PayloadState& payload,const ValueInput* initial,
                            const PayloadState* source,const SampleStorageAllocator<std::byte>& account,
                            OperationBudget& budget) {
        using Ops=StringSampleStorage<Char>;
        using View=typename Ops::View;
        using Storage=typename Ops::Storage;
        View input;
        if (source) {
            const auto& old=std::get<Storage>(source->value);
            input=View(old.data(),old.size());
        } else if (initial) {
            if (initial->kind!=payload.kind) return Status::InvalidArgument;
            const auto* value=std::get_if<typename Ops::Value>(&initial->scalar);
            if (!value) return Status::InvalidArgument;
            input=View(*value);
        } else {
            const auto before=budget.remaining().steps;
            auto remaining=before;
            std::optional<View> selected;
            try {
                selected=Ops::default_for(payload.layout.model_type(),remaining);
            } catch (const std::length_error&) {
                const auto debit=budget.charge(before-remaining,0,0);
                if (debit!=Status::Ok) return debit;
                return Status::BudgetExceeded;
            } catch (...) {
                const auto debit=budget.charge(before-remaining,0,0);
                if (debit!=Status::Ok) return debit;
                throw;
            }
            const auto debit=budget.charge(before-remaining,0,0);
            if (debit!=Status::Ok) return debit;
            if (!selected) return Status::InsufficientInformation;
            input=*selected;
        }
        // 기존 root 문자열은 동일 owner의 assign_text 후보로만 교체한다.
        // 기본값 조회/검증/할당 실패 시 이전 값과 variant 대안은 유지된다.
        const bool validated=source && source->layout.identity()==payload.layout.identity();
        if(auto* existing=std::get_if<Storage>(&payload.value))
            return assign_text<Char>(*existing,input,std::get<StringSpec>(payload.resolved_type.spec()),budget,validated);
        // 새 variant 대안은 아직 공개되지 않은 초기화 후보에서만 생성한다.
        auto& storage=payload.value.template emplace<Storage>(SampleStorageAllocator<Char>(account));
        return assign_text<Char>(storage,input,std::get<StringSpec>(payload.resolved_type.spec()),budget,validated);
    }

template<class Char>
Status NativeData::read_text(const typename StringSampleStorage<Char>::Storage& text,Kind kind,
                            ValueInput& out,OperationBudget& budget) noexcept {
        using Value=typename StringSampleStorage<Char>::Value;
        const auto n=text.size();
        const auto max=(std::numeric_limits<std::size_t>::max)();
        if (n==max || n>max/sizeof(Char)) return Status::BudgetExceeded;
        const auto charged=budget.charge(1+n,n,n*sizeof(Char));
        if (charged!=Status::Ok) return charged;
        try {
            // 출력은 호출자 소유 문자열. owner cap 외부이며 실패 시 기존 out 보존.
            // allocating variant의 복사 생성 대신 최종 대안을 직접 생성한다.
            ValueInput next{kind,ScalarValue(std::in_place_type<Value>,text.data(),text.size())};
            static_assert(std::is_nothrow_move_assignable_v<ValueInput>);
            out=std::move(next);
            return Status::Ok;
        } catch (const std::length_error&) { return Status::LimitExceeded; }
          catch (const std::bad_alloc&) { return Status::NoMemory; }
          catch (...) { return Status::Error; }
    }

template<class Char>
Status NativeData::text_default(const PayloadState& payload,const TextCollection& text,
                               std::basic_string_view<Char>& out,OperationBudget& budget) {
        return declared_text_default(payload,text.declared,out,budget);
    }

template<class Char>
Status NativeData::declared_text_default(const PayloadState& payload,std::uint32_t declared,
                                std::basic_string_view<Char>& out,OperationBudget& budget) {
        const auto before=budget.remaining().steps;auto left=before;
        std::optional<std::basic_string_view<Char>> selected;
        try {
            selected=StringSampleStorage<Char>::default_for(declared_type(payload,declared),left);
        } catch(const std::length_error&) {
            const auto debit=budget.charge(before-left,0,0);
            return debit==Status::Ok?Status::BudgetExceeded:debit;
        } catch(...) {
            const auto debit=budget.charge(before-left,0,0);
            if(debit!=Status::Ok) return debit;
            throw;
        }
        const auto debit=budget.charge(before-left,0,0);
        if(debit!=Status::Ok) return debit;
        if(!selected) return Status::InsufficientInformation;
        out=*selected;return Status::Ok;
    }

template<class Char>
Status NativeData::input_text(const ValueInput& input,std::basic_string_view<Char>& out) noexcept {
        constexpr auto kind=std::is_same_v<Char,char>?Kind::String8:Kind::String16;
        if(input.kind!=kind) return Status::InvalidArgument;
        const auto* value=std::get_if<std::basic_string<Char>>(&input.scalar);
        if(!value) return Status::InvalidArgument;
        out=*value;return Status::Ok;
    }

template<class Make>
Status NativeData::init_block_value(PayloadState& payload,std::uint32_t layout_node,
                                   const TypedBlock* source,const SampleStorageAllocator<std::byte>& account,
                                   OperationBudget& budget,Make&& make,bool defer_initial) {
        const auto& layout=*payload.layout.state_;
        const auto type=layout.model.related(layout.model_nodes[layout_node]);
        const auto& spec=type.spec();
        const auto* array=std::get_if<ArraySpec>(&spec);
        const auto* sequence=std::get_if<SequenceSpec>(&spec);
        if (!array && !sequence) return Status::Error;
        const auto declared=type.related(array?array->element:sequence->element);
        // alias 해소에서 실제 소비된 steps를 예외 경로에도 합산한다.
        const auto before=budget.remaining().steps;
        auto remaining=before;
        NodeId leaf=0;
        try {
            const auto arena=declared.arena();
            leaf=resolve_alias_node(declared.node(),[&](NodeId id)->const TypeSpec& {return arena->at(id);},remaining);
        } catch (const std::length_error&) {
            const auto debit=budget.charge(before-remaining,0,0);
            return debit==Status::Ok?Status::BudgetExceeded:debit;
        } catch (...) {
            const auto debit=budget.charge(before-remaining,0,0);
            if (debit!=Status::Ok) return debit;
            throw;
        }
        const auto debit=budget.charge(before-remaining,0,0);
        if (debit!=Status::Ok) return debit;
        const auto resolved=declared.related(leaf);
        if (!FixedScalarStorage::width(resolved.spec())) return Status::Unsupported;
        // Array extent는 ValueLayout compile에서 checked product로 계산된 값이다.
        const auto& node=layout.nodes[layout_node];
        const std::uint64_t limit=array?node.bound:(sequence->bound?sequence->bound:
            (std::numeric_limits<std::uint32_t>::max)());
        auto& block=make(declared,resolved,array!=nullptr,limit,account);
        if(source) return block.clone_from(*source,budget);
        // 명시 indexed 초기값이 있으면 extent/default 확정을 초기값 처리로 미룬다.
        return defer_initial?Status::Ok:block.initialize(budget);
    }

NativeData::NativeData(NativeData&& other) noexcept : state_(std::move(other.state_)) {}

NativeData& NativeData::operator=(NativeData&& other) noexcept {
        if (this!=&other) { revoke(); state_=std::move(other.state_); }
        return *this;
    }

NativeData::~NativeData() noexcept { revoke(); }

Status NativeData::create(const ValueLayout& layout,const InitialValues& initial,
                         DataAccessLimits limits,OperationBudget& budget,NativeData& out) noexcept {
        if (callback_busy(out.state_)) return Status::Precondition;
        if (!layout) return Status::InvalidArgument;
        const auto kind=layout.state_->nodes[layout.state_->resolved_root].kind;
        if (kind==Kind::Structure || kind==Kind::Array || kind==Kind::Sequence || kind==Kind::Map || kind==Kind::Union || kind==Kind::Bitset)
            return create_scalar(layout,nullptr,limits,budget,out,nullptr,&initial);
        if (initial.size()>1) return Status::InvalidArgument;
        if (!initial.empty() && !initial.front().selector.path.empty()) return Status::Unsupported;
        return create_scalar(layout,initial.empty()?nullptr:&initial.front().value,limits,budget,out);
    }

Status NativeData::create_with_bitfields(const ValueLayout& layout,const InitialValues& initial,
                                         const BitfieldInitialValues& bits,DataAccessLimits limits,
                                         OperationBudget& budget,NativeData& out) noexcept {
        if(live(out.state_) && !available(out.state_)) return Status::Precondition;
        NativeData candidate;
        auto status=create(layout,initial,limits,budget,candidate);
        if(status!=Status::Ok) return status;
        try {
            using Target=std::pair<std::uint64_t,std::uint32_t>;
            if(bits.size()>(std::numeric_limits<std::size_t>::max)()/sizeof(Target)) return Status::LimitExceeded;
            status=budget.charge(bits.size(),bits.size(),bits.size()*sizeof(Target));
            if(status!=Status::Ok) return status;
            auto& state=*candidate.state_;
            std::vector<Target,SampleStorageAllocator<Target>> seen{SampleStorageAllocator<Target>(state.account)};
            seen.reserve(bits.size());
            for(const auto& item:bits) {
                std::uint64_t id=0;std::uint32_t declared=0;
                status=locate_instance(*state.payload,item.selector,id,declared,budget,item.selector.path.size());
                if(status!=Status::Ok) return status;
                status=budget.charge(seen.size(),0,0);if(status!=Status::Ok) return status;
                const Target target{id,item.position};
                if(std::find(seen.begin(),seen.end(),target)!=seen.end()) return Status::InvalidArgument;
                status=write_bitfield_at(*state.payload,id,item.position,item.value,budget);
                if(status!=Status::Ok) return status;
                seen.push_back(target);
            }
            out=std::move(candidate);return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

Status NativeData::read(const ValueSelector& selector,ValueInput& out,OperationBudget& budget) const noexcept {
        if (!available(state_)) return Status::Precondition;
        if (!selector.path.empty()) {
            if(std::holds_alternative<MapKey>(selector.path.back()) || std::holds_alternative<DiscriminatorSelector>(selector.path.back()))
                return read_relative(*state_->payload,1,selector,out,budget);
            if(const auto* index=std::get_if<IndexSelector>(&selector.path.back())) {
                if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
                std::uint64_t id=0;
                std::uint32_t declared=0;
                const auto found=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size()-1);
                if(found!=Status::Ok) return found;
                return read_collection_element(*state_->payload,id,index->index,out,budget);
            }
        }
        if (std::holds_alternative<InstanceRecord>(state_->payload->value)) {
            std::uint64_t instance=0;
            std::size_t slot=0;
            const auto found=locate_member(*state_->payload,selector,instance,slot,budget);
            if (found!=Status::Ok) return found;
            return read_field(*state_->payload,*record_at(*state_->payload,instance),slot,out,budget);
        }
        if (const auto* block=std::get_if<TypedBlock>(&state_->payload->value)) {
            const auto index=element_index(selector);
            if (!index) return selector.path.empty()?Status::Unsupported:Status::NotFound;
            ValueInput next{block->element_kind(),false};
            const auto status=block->read(*index,next.scalar,budget);
            if (status==Status::Ok) out=std::move(next);
            return status;
        }
        if (!selector.path.empty()) return Status::NotFound;
        return read_scalar(*state_,out,budget);
    }

Status NativeData::write(const ValueSelector& selector,const ValueInput& input,OperationBudget& budget) noexcept {
        if (!available(state_)) return Status::Precondition;
        if (state_->revision==(std::numeric_limits<std::uint64_t>::max)())
            return Status::LimitExceeded;
        // A single root member has no parent path to resolve. Keep the
        // ordinary lookup debit, field admission and revision semantics.
        auto& payload=*state_->payload;
        if(selector.path.size()==1 && payload.kind==Kind::Structure){
            if(const auto* member=std::get_if<MemberSelector>(&selector.path.front())){
                if(!budget.remaining().depth)return Status::BudgetExceeded;
                auto* root=record_at(payload,1);
                if(!root)return Status::Unsupported;
                std::size_t slot=0;
                auto st=find_slot(payload,*root,member->id,slot,budget);
                if(st==Status::Ok)st=write_field(payload,*root,slot,input,budget);
                if(st==Status::Ok)++state_->revision;
                return st;
            }
        }
        Status status;
        const auto* index=selector.path.empty()?nullptr:std::get_if<IndexSelector>(&selector.path.back());
        if(!selector.path.empty() && std::holds_alternative<DiscriminatorSelector>(selector.path.back())) {
            if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
            std::uint64_t id=0;std::uint32_t declared=0;
            const auto found=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size()-1);
            if(found!=Status::Ok) return found;
            return select_union_instance(*state_,id,input,budget);
        }
        if(!selector.path.empty() && std::holds_alternative<MapKey>(selector.path.back()))
            status=write_relative(*state_->payload,1,selector,input,budget);
        else if(index) {
            if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
            std::uint64_t id=0;
            std::uint32_t declared=0;
            status=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size()-1);
            if(status==Status::Ok) status=write_collection_element(*state_->payload,id,index->index,input,budget);
        } else if (std::holds_alternative<InstanceRecord>(state_->payload->value)) {
            std::uint64_t instance=0;
            std::size_t slot=0;
            status=locate_member(*state_->payload,selector,instance,slot,budget);
            if (status==Status::Ok) status=write_field(*state_->payload,*record_at(*state_->payload,instance),slot,input,budget);
        } else if (auto* block=std::get_if<TypedBlock>(&state_->payload->value)) {
            const auto offsetIndex=element_index(selector);
            if (!offsetIndex) return selector.path.empty()?Status::Unsupported:Status::NotFound;
            status=block->write(*offsetIndex,input.kind,input.scalar,budget);
        } else {
            if (!selector.path.empty()) return Status::NotFound;
            status=write_value(*state_->payload,input,budget);
        }
        if (status!=Status::Ok) return status;
        ++state_->revision;
        return Status::Ok;
    }

Status NativeData::resolve_existing(const ValueSelector& selector,ValueAddress& out,
                            OperationBudget& budget) const noexcept {
        if (!available(state_)) return Status::Precondition;
        const auto* block=std::get_if<TypedBlock>(&state_->payload->value);
        const auto* record=std::get_if<InstanceRecord>(&state_->payload->value);
        auto instance=(block || record)?std::uint64_t{1}:std::uint64_t{0};
        auto kind=AddressKind::Root;
        std::uint64_t position=0;
        if (!selector.path.empty()) {
            if(std::holds_alternative<DiscriminatorSelector>(selector.path.back())) {
                if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
                std::uint32_t declared=0;
                const auto status=locate_instance(*state_->payload,selector,instance,declared,budget,selector.path.size()-1);
                if(status!=Status::Ok) return status;
                const auto* target=record_at(*state_->payload,instance);
                if(!target || !target->choice || !target->choice->selected) return Status::NotFound;
                kind=AddressKind::Discriminator;
            } else if(const auto* key=std::get_if<MapKey>(&selector.path.back())) {
                if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
                std::uint32_t declared=0;std::size_t entry=0;
                const auto found=locate_instance(*state_->payload,selector,instance,declared,budget,selector.path.size()-1);
                if(found!=Status::Ok) return found;
                const auto* target=record_at(*state_->payload,instance);
                if(!target) return Status::NotFound;
                const auto lookup=find_map_entry(*state_->payload,*target,*key,entry,budget);
                if(lookup!=Status::Ok) return lookup;
                kind=AddressKind::MapEntry;position=entry;
            } else if (const auto* index=std::get_if<IndexSelector>(&selector.path.back())) {
                if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
                std::uint32_t declared=0;
                const auto status=locate_instance(*state_->payload,selector,instance,declared,budget,selector.path.size()-1);
                if(status!=Status::Ok) return status;
                const auto* parent=record_at(*state_->payload,instance);
                if(parent && parent->map) return Status::Unsupported;
                const auto count=collection_size(*state_->payload,instance);
                if(!count) return Status::Unsupported;
                if(index->index>=*count) return Status::NotFound;
                kind=AddressKind::CollectionIndex;
                position=index->index;
            } else if (record) {
                std::size_t slot=0;
                const auto found=locate_member(*state_->payload,selector,instance,slot,budget);
                if (found!=Status::Ok) return found;
                const auto* target=record_at(*state_->payload,instance);
                if (!target || !target->aggregate.fields[slot].value) return Status::NotFound;
                kind=target->choice?AddressKind::UnionBranch:AddressKind::MemberSlot;
                position=slot;
            } else {
                const auto elementIndex=element_index(selector);
                if (!block || !elementIndex || *elementIndex>=block->size()) return Status::NotFound;
                kind=AddressKind::CollectionIndex;
                position=*elementIndex;
            }
        }
        const auto charged=budget.charge(1,1,0);
        if (charged!=Status::Ok) return charged;
        out={state_->storage_id,instance,kind,position,state_->revision};
        return Status::Ok;
    }

Status NativeData::resolve_for_write(const ValueSelector& selector,WriteIntent& out,
                             OperationBudget& budget) const noexcept {
        if(!available(state_)) return Status::Precondition;
        WriteIntentKind kind{};std::uint64_t parent=0;
        const auto status=classify_write(*state_->payload,selector,kind,parent,budget);
        if(status!=Status::Ok) return status;
        const auto debit=charge_selector_copy(selector,budget);
        if(debit!=Status::Ok) return debit;
        try {
            WriteIntent next{kind,state_->storage_id,parent,state_->revision,selector};
            out=std::move(next);return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

Status NativeData::apply_write(const WriteIntent& intent,const ValueInput& input,OperationBudget& budget) noexcept {
        if(!available(state_)) return Status::Precondition;
        if(state_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        std::size_t slot=0;
        const auto checked=validate_intent(*state_,*state_->payload,intent,budget,slot);
        if(checked!=Status::Ok) return checked;
        if(intent.kind==WriteIntentKind::UnionSelect)
            return select_union_instance(*state_,intent.parent_instance_id,input,budget);
        const auto status=apply_scalar_intent(*state_->payload,intent,input,budget,slot);
        if(status==Status::Ok) ++state_->revision;
        return status;
    }

Status NativeData::member_by_index(std::uint64_t index,MemberLookupMode mode,OperationBudget& budget,DataMemberHandle& out) noexcept {
        if(!available(state_)) return Status::Precondition;
        return member_index(*state_,1,0,index,mode,true,out,budget);
    }

Status NativeData::member_by_name(std::string_view name,MemberLookupMode mode,OperationBudget& budget,DataMemberHandle& out) noexcept {
        if(!available(state_)) return Status::Precondition;
        return member_name(*state_,1,0,name,mode,true,out,budget);
    }

Status NativeData::describe_member(const DataMemberHandle& handle,OperationBudget& budget,RuntimeMemberInfo& out) const noexcept {
        if(!available(state_)) return Status::Precondition;
        return describe_handle(*state_,1,0,handle,out,budget);
    }

Status NativeData::resolve_member(const DataMemberHandle& handle,OperationBudget& budget,ValueSelector& out) const noexcept {
        if(!available(state_)) return Status::Precondition;
        return handle_selector(*state_,1,0,handle,out,budget);
    }

Status NativeData::write_member(const DataMemberHandle& handle,const ValueInput& input,OperationBudget& budget) noexcept {
        if(!available(state_)) return Status::Precondition;
        return write_handle(*state_,1,0,handle,input,budget);
    }

Status NativeData::validate_map_key(const TypeRef& type,const MapKey& key,OperationBudget& budget) noexcept {
        TypeRef resolved;
        const auto status=resolve_key_type(type,resolved,budget);
        if(status!=Status::Ok) return status;
        return validate_key(resolved.spec(),key,budget);
    }

Status NativeData::parse_map_key(const TypeRef& type,std::string_view text,OperationBudget& budget,MapKey& out) noexcept {
        TypeRef resolved;auto status=resolve_key_type(type,resolved,budget);
        if(status!=Status::Ok) return status;
        return parse_key_spec(resolved.spec(),text,budget,out);
    }

Status NativeData::format_map_key(const TypeRef& type,const MapKey& key,OperationBudget& budget,std::string& out) noexcept {
        TypeRef resolved;auto status=resolve_key_type(type,resolved,budget);
        if(status!=Status::Ok) return status;
        status=validate_key(resolved.spec(),key,budget);
        if(status!=Status::Ok) return status;
        try {
            std::string next;
            if(const auto* v=std::get_if<std::int64_t>(&key.value)) {
                char buffer[32];const auto result=std::to_chars(buffer,buffer+sizeof(buffer),*v);
                if(result.ec!=std::errc{}) return Status::Error;
                const auto size=static_cast<std::size_t>(result.ptr-buffer);
                status=budget.charge(size,size,size);if(status!=Status::Ok) return status;
                next.assign(buffer,size);
            } else if(const auto* unsignedValue=std::get_if<std::uint64_t>(&key.value)) {
                char buffer[32];const auto result=std::to_chars(buffer,buffer+sizeof(buffer),*unsignedValue);
                if(result.ec!=std::errc{}) return Status::Error;
                const auto size=static_cast<std::size_t>(result.ptr-buffer);
                status=budget.charge(size,size,size);if(status!=Status::Ok) return status;
                next.assign(buffer,size);
            } else if(const auto* textKey=std::get_if<std::string>(&key.value)) {
                status=budget.charge(textKey->size(),textKey->size(),textKey->size());if(status!=Status::Ok) return status;
                next=*textKey;
            } else {
                const auto& wide=std::get<std::u16string>(key.value);
                if(wide.size()>(std::numeric_limits<std::size_t>::max)()/3) return Status::BudgetExceeded;
                status=budget.charge(wide.size(),wide.size(),wide.size()*3);if(status!=Status::Ok) return status;
                next.reserve(wide.size()*3);
                // validate_key에서 surrogate pair를 검증한 이후의 변환.
                for(std::size_t i=0;i<wide.size();++i) {
                    std::uint32_t cp=wide[i];
                    if(cp>=0xd800 && cp<=0xdbff) {cp=0x10000+((cp-0xd800)<<10)+(wide[++i]-0xdc00);}
                    if(cp<0x80) next.push_back(static_cast<char>(cp));
                    else {
                        unsigned tail=cp<0x800?1:cp<0x10000?2:3;
                        const unsigned prefix=tail==1?0xc0:tail==2?0xe0:0xf0;
                        next.push_back(static_cast<char>(prefix|(cp>>(6*tail))));
                        while(tail) {--tail;next.push_back(static_cast<char>(0x80|((cp>>(6*tail))&0x3f)));}
                    }
                }
            }
            out.swap(next);return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

Status NativeData::clone(OperationBudget& budget,NativeData& out) const noexcept {
        if (!available(state_)) return Status::Precondition;
        // caller-owned 문자열로 내보낸 뒤 다시 복사하지 않고 원본 payload에서
        // 새 owner로 직접 복제한다. 자기 자신을 out으로 넘겨도 발행 전까지 원본 유지.
        const auto layout_copy=state_->payload->layout;
        const auto limits=state_->limits;
        return create_scalar(layout_copy,nullptr,limits,budget,out,state_->payload.get());
    }

Status NativeData::copy_same_layout(const NativeData& source,OperationBudget& budget) noexcept {
        if(this==&source)return Status::InvalidArgument;
        if(!available(state_) || !available(source.state_))return Status::Precondition;
        const auto& payload=*source.state_->payload;
        if(state_->payload->layout.identity()!=payload.layout.identity())return Status::InvalidArgument;
        if(std::holds_alternative<InstanceRecord>(payload.value) || std::holds_alternative<TypedBlock>(payload.value))
            return write_complex_copy({},source,budget);
        if(payload.kind==Kind::String8 || payload.kind==Kind::String16) {
            if(state_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
            auto& target=*state_->payload;
            const auto& spec=std::get<StringSpec>(target.resolved_type.spec());
            Status status;
            if(payload.kind==Kind::String8) {
                const auto& old=std::get<Text8>(payload.value);
                status=assign_text<char>(std::get<Text8>(target.value),{old.data(),old.size()},spec,budget,true);
            } else {
                const auto& old=std::get<Text16>(payload.value);
                status=assign_text<char16_t>(std::get<Text16>(target.value),{old.data(),old.size()},spec,budget,true);
            }
            if(status==Status::Ok) ++state_->revision;
            return status;
        }
        // 동일 immutable layout의 발행된 fixed scalar는 이미 도메인 검증을 통과했다.
        // 외부 ValueInput 변환 및 재검증 없이 대상 owner/revision을 유지한다.
        if(state_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        const auto debit=budget.charge(1,1,FixedScalarStorage::width(payload.resolved_type.spec()));
        if(debit!=Status::Ok) return debit;
        static_assert(std::is_nothrow_copy_assignable_v<FixedScalarValue>);
        std::get<FixedScalarValue>(state_->payload->value)=std::get<FixedScalarValue>(payload.value);
        ++state_->revision;return Status::Ok;
    }

Status NativeData::read_complex_copy(const ValueSelector& selector,OperationBudget& budget,NativeData& out) const noexcept {
        if(!available(state_)) return Status::Precondition;
        return read_complex(*state_,1,state_->payload->layout.model_type(),selector,budget,out);
    }

Status NativeData::write_complex_copy(const ValueSelector& selector,const NativeData& source,OperationBudget& budget) noexcept {
        if(!available(state_) || !available(source.state_)) return Status::Precondition;
        return write_complex(*state_,1,state_->payload->layout.model_type(),selector,*source.state_,budget);
    }

Status NativeData::equals(const NativeData& other,bool& out,OperationBudget& budget) const noexcept {
        if(!available(state_) || !available(other.state_)) return Status::Precondition;
        return equal_payload(*state_,*other.state_,out,budget);
    }

Status NativeData::item_count(const ValueSelector& selector,std::size_t& out,OperationBudget& budget) const noexcept {
        if(!available(state_)) return Status::Precondition;
        if(selector.path.empty() && state_->payload->kind==Kind::Bitmask)
            return mask_count(*state_->payload,1,selector,out,budget);
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto status=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size());
        if(status!=Status::Ok) return status;
        return count_instance(*state_->payload,id,out,budget);
    }

Status NativeData::resize(const ValueSelector& selector,std::uint64_t count,OperationBudget& budget) noexcept {
        if(!available(state_)) return Status::Precondition;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size());
        if(found!=Status::Ok) return found;
        return resize_instance(*state_,id,count,budget);
    }

Status NativeData::measure_bulk(const ValueSelector& selector,BulkRequest request,std::size_t& out,
                        OperationBudget& budget) const noexcept {
        if (!available(state_)) return Status::Precondition;
        std::uint64_t id=0;
        const auto found=locate_block(*state_->payload,selector,id,budget);
        if(found!=Status::Ok) return found;
        const auto* block=block_at(*state_->payload,id);
        if (request.kind!=block->element_kind()) return Status::InvalidArgument;
        const auto charged=validate_bulk_request(request,block->size(),request.count,budget);
        if (charged!=Status::Ok) return charged;
        out=request.count;
        return Status::Ok;
    }

Status NativeData::read_collection_as(const ValueSelector& selector,Kind kind,OperationBudget& budget,
                              std::vector<ValueInput>& out) const noexcept {
        if (!available(state_)) return Status::Precondition;
        std::uint64_t id=0;
        std::uint32_t declared=0;
        const auto found=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size());
        if(found!=Status::Ok) return found;
        return read_owned_collection(*state_->payload,id,kind,budget,out);
    }

Status NativeData::replace_collection(const ValueSelector& selector,const std::vector<ValueInput>& input,
                              OperationBudget& budget) noexcept {
        if (!available(state_)) return Status::Precondition;
        std::uint64_t id=0;
        std::uint32_t declared=0;
        const auto found=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size());
        if(found!=Status::Ok) return found;
        if (state_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        const auto status=replace_owned_collection(*state_->payload,id,input,budget);
        if (status==Status::Ok) ++state_->revision;
        return status;
    }

Status NativeData::read_collection_block(const ValueSelector& selector,BulkRequest request,
                                 MutableByteView output,BulkResult& result,OperationBudget& budget) const noexcept {
        if (!available(state_)) return Status::Precondition;
        std::uint64_t id=0;
        const auto found=locate_block(*state_->payload,selector,id,budget);
        if(found!=Status::Ok) return found;
        const auto* block=block_at(*state_->payload,id);
        return block->read_block(request,output,result,budget);
    }

Status NativeData::write_collection_block(const ValueSelector& selector,BulkRequest request,
                                  ByteView input,OperationBudget& budget) noexcept {
        if (!available(state_)) return Status::Precondition;
        std::uint64_t id=0;
        const auto found=locate_block(*state_->payload,selector,id,budget);
        if(found!=Status::Ok) return found;
        auto* block=block_at(*state_->payload,id);
        if (request.count && state_->revision==(std::numeric_limits<std::uint64_t>::max)())
            return Status::LimitExceeded;
        const auto status=block->write_block(request,input,budget);
        if (status==Status::Ok && request.count) ++state_->revision;
        return status;
    }

Status NativeData::insert_map(const ValueSelector& selector,const MapKey& key,const ValueInput& input,
                      OperationBudget& budget) noexcept {
        if(!available(state_)) return Status::Precondition;
        if(state_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size());
        if(found!=Status::Ok) return found;
        const auto status=write_map_value(*state_->payload,id,key,input,budget,true,true);
        if(status==Status::Ok) ++state_->revision;
        return status;
    }

Status NativeData::union_active_member(const ValueSelector& selector,std::optional<MemberId>& out,
                               OperationBudget& budget) const noexcept {
        if(!available(state_)) return Status::Precondition;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size());
        if(found!=Status::Ok) return found;
        return active_union_member(*state_->payload,id,out,budget);
    }

Status NativeData::write_union_branch(const ValueSelector& selector,MemberId member,
                              const ValueInput& discriminator,const ValueInput& input,
                              OperationBudget& budget) noexcept {
        if(!available(state_)) return Status::Precondition;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size());
        if(found!=Status::Ok) return found;
        return write_union_instance(*state_,id,member,discriminator,input,budget);
    }

Status NativeData::select_union(const ValueSelector& selector,const ValueInput& input,
                        OperationBudget& budget) noexcept {
        if(!available(state_)) return Status::Precondition;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size());
        if(found!=Status::Ok) return found;
        return select_union_instance(*state_,id,input,budget);
    }

Status NativeData::insert_map_child(const ValueSelector& selector,const MapKey& key,
                            OperationBudget& budget) noexcept {
        if(!available(state_)) return Status::Precondition;
        if(state_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size());
        if(found!=Status::Ok) return found;
        return insert_map_child_instance(*state_,id,key,budget);
    }

Status NativeData::optional_present(const ValueSelector& selector,bool& out,OperationBudget& budget) const noexcept {
        if(!available(state_)) return Status::Precondition;
        std::uint64_t parent=0;std::size_t slot=0;bool present=false;
        const auto status=optional_slot(*state_->payload,1,selector,parent,slot,present,budget);
        if(status==Status::Ok) out=present;
        return status;
    }

Status NativeData::ensure_optional(const ValueSelector& selector,OperationBudget& budget) noexcept {
        if(!available(state_)) return Status::Precondition;
        return ensure_optional_instance(*state_,1,selector,budget);
    }

Status NativeData::clear(ClearMode mode,const ValueSelector& selector,OperationBudget& budget) noexcept {
        if(!available(state_)) return Status::Precondition;
        return clear_instance(*state_,1,mode,selector,budget);
    }

Status NativeData::erase(const ValueSelector& selector,OperationBudget& budget) noexcept {
        if (!available(state_)) return Status::Precondition;
        if(!selector.path.empty()) {
            if(const auto* key=std::get_if<MapKey>(&selector.path.back())) {
                if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
                if(state_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
                std::uint64_t id=0;std::uint32_t declared=0;
                const auto found=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size()-1);
                if(found!=Status::Ok) return found;
                return erase_map_value(*state_,id,*key,budget);
            }
        }
        if (!std::holds_alternative<InstanceRecord>(state_->payload->value)) return Status::Unsupported;
        std::uint64_t instance=0;
        std::size_t slot=0;
        const auto found=locate_member(*state_->payload,selector,instance,slot,budget);
        if (found!=Status::Ok) return found;
        auto* record=record_at(*state_->payload,instance);
        const auto& definition=record_slots(*state_->payload,*record)[slot];
        if (!definition.optional) return Status::Precondition;
        auto& field=record->aggregate.fields[slot];
        if (!field.value) return Status::Ok;
        if (state_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        const auto status=erase_optional_field(*state_->payload,instance,slot,budget);
        if(status==Status::Ok) ++state_->revision;
        return status;
    }

Status NativeData::read_bitmask_flag(const ValueSelector& path,std::uint32_t position,bool& out,OperationBudget& budget) const noexcept {
        if(!available(state_)) return Status::Precondition;
        return mask_flag(*state_->payload,1,path,position,out,budget);
    }

Status NativeData::bitmask_flag_by_name(const ValueSelector& path,std::string_view name,std::uint32_t& out,OperationBudget& budget) const noexcept {
        if(!available(state_)) return Status::Precondition;
        return mask_flag_name(*state_->payload,1,path,name,out,budget);
    }

Status NativeData::bitmask_item_count(const ValueSelector& path,std::size_t& out,OperationBudget& budget) const noexcept {
        if(!available(state_)) return Status::Precondition;
        return mask_count(*state_->payload,1,path,out,budget);
    }

Status NativeData::write_bitmask_flag(const ValueSelector& path,std::uint32_t position,bool enabled,OperationBudget& budget) noexcept {
        if(!available(state_)) return Status::Precondition;
        if(state_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        const auto status=set_mask_flag(*state_->payload,1,path,position,enabled,budget);
        if(status==Status::Ok) ++state_->revision;
        return status;
    }

Status NativeData::read_bitfield(const ValueSelector& path,std::uint32_t position,ValueInput& out,
                         OperationBudget& budget) const noexcept {
        if(!available(state_)) return Status::Precondition;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=locate_instance(*state_->payload,path,id,declared,budget,path.path.size());
        if(found!=Status::Ok) return found;
        return read_bitfield_at(*state_->payload,id,position,out,budget);
    }

Status NativeData::write_bitfield(const ValueSelector& path,std::uint32_t position,const ValueInput& input,
                          OperationBudget& budget) noexcept {
        if(!available(state_)) return Status::Precondition;
        if(state_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=locate_instance(*state_->payload,path,id,declared,budget,path.path.size());
        if(found!=Status::Ok) return found;
        const auto status=write_bitfield_at(*state_->payload,id,position,input,budget);
        if(status==Status::Ok) ++state_->revision;
        return status;
    }

Status NativeData::storage_usage(DataStorageUsage& out) const noexcept {
        if (!live(state_) || callback_busy(state_)) return Status::Precondition;
        out={(std::holds_alternative<TypedBlock>(state_->payload->value) ||
              std::holds_alternative<InstanceRecord>(state_->payload->value))?
                 std::size_t{1}+state_->payload->live_children:std::size_t{0},
             live_reservation_count(*state_),state_->loans.size(),state_->account.requested_bytes().value_or(0),
             state_->account.peak_requested_bytes().value_or(0)};
        return Status::Ok;
    }

ValueLayout NativeData::layout() const noexcept { return live(state_) && !callback_busy(state_)?state_->payload->layout:ValueLayout{}; }

NativeData::operator bool() const noexcept { return live(state_); }

const NativeData::InstanceRecord* NativeData::record_at(const PayloadState& payload,std::uint64_t id) noexcept {
        if (id==1) return std::get_if<InstanceRecord>(&payload.value);
        if(id<2 || id>=payload.next_child) return nullptr;
        const auto& records=payload.children;
        // A new decode stage inherits next_child, not the previous rows.
        // Compaction can leave holes, so still verify the predicted identity.
        if(records.empty() || id<records.front().identity)return nullptr;
        const auto offset=id-records.front().identity;
        if(offset<records.size()){
            const auto& direct=records[static_cast<std::size_t>(offset)];
            if(direct.identity==id)return direct.alive?&direct:nullptr;
        }
        const auto found=std::lower_bound(records.begin(),records.end(),id,
            [](const InstanceRecord& record,std::uint64_t key){return record.identity<key;});
        return found!=records.end() && found->identity==id && found->alive?std::addressof(*found):nullptr;
    }

NativeData::InstanceRecord* NativeData::record_at(PayloadState& payload,std::uint64_t id) noexcept {
        return const_cast<InstanceRecord*>(record_at(static_cast<const PayloadState&>(payload),id));
    }

const TypedBlock* NativeData::block_at(const PayloadState& payload,std::uint64_t id) noexcept {
        if(id==1) return std::get_if<TypedBlock>(&payload.value);
        const auto* record=record_at(payload,id);
        return record && record->block?&*record->block:nullptr;
    }

TypedBlock* NativeData::block_at(PayloadState& payload,std::uint64_t id) noexcept {
        return const_cast<TypedBlock*>(block_at(static_cast<const PayloadState&>(payload),id));
    }

Status NativeData::lookup_collection_child(const PayloadState& payload,std::uint64_t instance,
                                          std::uint64_t index,std::uint64_t& out,
                                          OperationBudget& budget) noexcept {
        const auto* record=record_at(payload,instance);
        if(!record) return Status::NotFound;
        if(!record->elements) return Status::Unsupported;
        if(index>=record->elements->size()) return Status::NotFound;
        const auto child=(*record->elements)[static_cast<std::size_t>(index)];
        const auto* item=record_at(payload,child);
        if(!item || item->parent_id!=instance) return Status::Error;
        const auto debit=budget.charge(1,1,0);
        if(debit==Status::Ok) out=child;
        return debit;
    }

std::optional<std::size_t> NativeData::collection_size(const PayloadState& payload,std::uint64_t id) noexcept {
        if(id==1) {
            if(const auto* block=std::get_if<TypedBlock>(&payload.value)) return block->size();
        }
        const auto* record=record_at(payload,id);
        if(id!=1 && record && record->block) return record->block->size();
        if(record && record->elements) return record->elements->size();
        if(record && record->text) return record->text->size();
        if(record && record->map) return record->aggregate.fields.size()/2;
        return {};
    }

Status NativeData::collection_shape(const PayloadState& payload,std::uint32_t node,
                                   std::uint32_t& declared,std::uint32_t& resolved,
                                   bool& compound,OperationBudget& budget) noexcept {
        const auto& layout=*payload.layout.state_;
        const auto& plan=layout.nodes[node];
        if(!plan.element || (plan.kind!=Kind::Array && plan.kind!=Kind::Sequence))
            return Status::Unsupported;
        declared=resolved=*plan.element;
        while(layout.nodes[resolved].related) {
            const auto debit=budget.charge(1,0,0);
            if(debit!=Status::Ok) return debit;
            resolved=*layout.nodes[resolved].related;
        }
        const auto kind=layout.nodes[resolved].kind;
        compound=kind==Kind::Structure || kind==Kind::Array || kind==Kind::Sequence || kind==Kind::Map || kind==Kind::Union || kind==Kind::Bitset ||
            kind==Kind::String8 || kind==Kind::String16; // record-backed, text는 scalar element
        return compound || FixedScalarStorage::width(layout.model.spec_at(layout.model_nodes[resolved]))?
            Status::Ok:Status::Unsupported;
    }

Status NativeData::count_instance(const PayloadState& payload,std::uint64_t id,std::size_t& out,
                                 OperationBudget& budget) noexcept {
        if(const auto count=collection_size(payload,id)) {
            const auto debit=budget.charge(1,0,0);
            if(debit==Status::Ok) out=*count;
            return debit;
        }
        const auto* record=record_at(payload,id);
        if(!record) return Status::Unsupported;
        if(record->bits) return bitfield_count(payload,*record,out,budget);
        if(record->choice) {
            const auto debit=budget.charge(1,0,0);
            if(debit!=Status::Ok) return debit;
            if(!record->choice->selected) return Status::Precondition;
            out=record->choice->active?2:1;return Status::Ok;
        }
        const auto count=record->aggregate.fields.size();
        const auto debit=budget.charge(count,count,0);
        if(debit!=Status::Ok) return debit;
        std::size_t present=0;
        for(const auto& field:record->aggregate.fields) if(field.value) ++present;
        out=present;return Status::Ok;
    }

Status NativeData::mask_value(const PayloadState& payload,std::uint64_t base,const ValueSelector& path,
                             const BitmaskSpec*& out,std::uint64_t& bits,OperationBudget& budget) noexcept {
        const TypeSpec* spec=nullptr;
        const auto& steps=path.path;
        if(steps.empty()) {
            if(base!=1 || payload.kind!=Kind::Bitmask) return Status::Unsupported;
            spec=&payload.resolved_type.spec();
        } else {
            if(steps.size()>budget.remaining().depth) return Status::BudgetExceeded;
            std::uint64_t id=0;std::uint32_t declared=0;
            const auto found=locate_instance(payload,path,id,declared,budget,steps.size()-1,base);
            if(found!=Status::Ok) return found;
            const auto* record=record_at(payload,id);
            if(const auto* member=std::get_if<MemberSelector>(&steps.back())) {
                if(!record || record->block || record->map || record->elements || record->text || record->bits)
                    return Status::Unsupported;
                std::size_t slot=0;
                const auto status=find_slot(payload,*record,member->id,slot,budget);
                if(status!=Status::Ok) return status;
                if(record->choice && record->choice->active!=slot) return Status::NotFound;
                spec=&field_spec(payload,record->aggregate.fields[slot]);
            } else if(std::holds_alternative<IndexSelector>(steps.back())) {
                const auto* block=block_at(payload,id);
                if(!block) return Status::Unsupported;
                spec=&block->resolved_.spec();
            } else if(const auto* key=std::get_if<MapKey>(&steps.back())) {
                if(!record || !record->map) return Status::Unsupported;
                std::size_t ordinal=0;
                const auto status=find_map_entry(payload,*record,*key,ordinal,budget);
                if(status!=Status::Ok) return status;
                spec=&field_spec(payload,record->aggregate.fields[2*ordinal+1]);
            } else return Status::Unsupported;
        }
        const auto* mask=std::get_if<BitmaskSpec>(spec);
        if(!mask) return Status::Unsupported;
        ValueInput value{};
        Status status;
        if(steps.empty()) {
            status=budget.charge(1,1,FixedScalarStorage::width(*spec));
            if(status==Status::Ok) value={Kind::Bitmask,FixedScalarStorage::export_value(std::get<FixedScalarValue>(payload.value))};
        } else status=read_relative(payload,base,path,value,budget);
        if(status!=Status::Ok) return status;
        const auto* v=std::get_if<std::uint64_t>(&value.scalar);
        if(!v || value.kind!=Kind::Bitmask) return Status::Error;
        out=mask;bits=*v;return Status::Ok;
    }

Status NativeData::mask_flag(const PayloadState& payload,std::uint64_t base,const ValueSelector& path,
                            std::uint32_t position,bool& out,OperationBudget& budget) noexcept {
        const BitmaskSpec* mask=nullptr;std::uint64_t bits=0;
        const auto status=mask_value(payload,base,path,mask,bits,budget);
        if(status!=Status::Ok) return status;
        if(position>=mask->bound || position>=64) return Status::NotFound;
        out=(bits&(std::uint64_t{1}<<position))!=0;return Status::Ok;
    }

Status NativeData::mask_flag_name(const PayloadState& payload,std::uint64_t base,const ValueSelector& path,
                                 std::string_view name,std::uint32_t& out,OperationBudget& budget) noexcept {
        const BitmaskSpec* mask=nullptr;std::uint64_t bits=0;
        const auto status=mask_value(payload,base,path,mask,bits,budget);
        if(status!=Status::Ok) return status;
        for(const auto& flag:mask->flags) {
            const auto debit=budget.charge(1,1,(std::min)(name.size(),flag.name.size()));
            if(debit!=Status::Ok) return debit;
            if(name==flag.name) {out=flag.position;return Status::Ok;}
        }
        return Status::NotFound;
    }

Status NativeData::mask_count(const PayloadState& payload,std::uint64_t base,const ValueSelector& path,
                             std::size_t& out,OperationBudget& budget) noexcept {
        const BitmaskSpec* mask=nullptr;std::uint64_t bits=0;
        const auto status=mask_value(payload,base,path,mask,bits,budget);
        if(status!=Status::Ok) return status;
        const auto debit=budget.charge(mask->flags.size(),mask->flags.size(),0);if(debit!=Status::Ok) return debit;
        std::size_t count=0;
        for(const auto& flag:mask->flags) if(bits&(std::uint64_t{1}<<flag.position)) ++count;
        out=count;return Status::Ok;
    }

Status NativeData::set_mask_flag(PayloadState& payload,std::uint64_t base,const ValueSelector& path,
                                std::uint32_t position,bool enabled,OperationBudget& budget) noexcept {
        const BitmaskSpec* mask=nullptr;std::uint64_t bits=0;
        const auto status=mask_value(payload,base,path,mask,bits,budget);
        if(status!=Status::Ok) return status;
        if(position>=mask->bound || position>=64) return Status::NotFound;
        const auto bit=std::uint64_t{1}<<position;
        const ValueInput value{Kind::Bitmask,enabled?bits|bit:bits&~bit};
        return path.path.empty()?write_value(payload,value,budget):write_relative(payload,base,path,value,budget);
    }

Status NativeData::bitfield_count(const PayloadState& payload,const InstanceRecord& record,
                                 std::size_t& out,OperationBudget& budget) noexcept {
        std::size_t count=0;
        const auto status=visit_bitfields(payload,record,budget,[&](const BitfieldSpec&,std::uint32_t){
            ++count;return true;
        });
        if(status==Status::Ok) out=count;
        return status;
    }

Status NativeData::bitfield_by_name(const PayloadState& payload,const InstanceRecord& record,
        std::string_view name,std::uint32_t& out,OperationBudget& budget) noexcept {
        std::optional<std::uint32_t> found;
        bool exhausted=false;
        const auto st=visit_bitfields(payload,record,budget,[&](const BitfieldSpec& field,std::uint32_t position){
            if(budget.charge((std::min)(name.size(),field.name.size()),0,0)!=Status::Ok){
                exhausted=true;return false;
            }
            if(field.name==name){found=position;return false;}
            return true;
        });
        if(st!=Status::Ok)return st;
        if(exhausted)return Status::BudgetExceeded;
        if(!found)return Status::NotFound;
        out=*found;return Status::Ok;
    }

Status NativeData::bitfield_by_index(const PayloadState& payload,const InstanceRecord& record,
        std::uint64_t index,std::uint32_t& out,OperationBudget& budget) noexcept {
        std::optional<std::uint32_t> found;
        std::uint64_t ordinal=0;
        const auto st=visit_bitfields(payload,record,budget,[&](const BitfieldSpec&,std::uint32_t position){
            if(ordinal++==index){found=position;return false;}
            return true;
        });
        if(st!=Status::Ok)return st;
        if(!found)return Status::NotFound;
        out=*found;return Status::Ok;
    }

Status NativeData::locate_bitfield(const PayloadState& payload,const InstanceRecord& record,
                                  std::uint32_t position,const BitfieldSpec*& out,
                                  OperationBudget& budget) noexcept {
        const BitfieldSpec* found=nullptr;
        const auto status=visit_bitfields(payload,record,budget,[&](const BitfieldSpec& field,std::uint32_t offset){
            if(offset!=position) return true;
            found=&field;return false;
        });
        if(status!=Status::Ok) return status;
        if(!found) return Status::NotFound;
        out=found;return Status::Ok;
    }

bool NativeData::signed_holder(Kind kind) noexcept {
        return kind==Kind::Int8 || kind==Kind::Int16 || kind==Kind::Int32 || kind==Kind::Int64;
    }

std::uint64_t NativeData::field_mask(std::uint32_t width) noexcept {
        return width==64?(std::numeric_limits<std::uint64_t>::max)():((std::uint64_t{1}<<width)-1);
    }

std::int64_t NativeData::signed_bits(std::uint64_t value,std::uint32_t width) noexcept {
        if(!(value & (std::uint64_t{1}<<(width-1)))) return static_cast<std::int64_t>(value);
        const auto magnitude=(field_mask(width)-value)+1;
        if(magnitude==(std::uint64_t{1}<<63)) return (std::numeric_limits<std::int64_t>::min)();
        return -static_cast<std::int64_t>(magnitude);
    }

Status NativeData::read_bitfield_at(const PayloadState& payload,std::uint64_t id,std::uint32_t position,
                                   ValueInput& out,OperationBudget& budget) noexcept {
        const auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        const BitfieldSpec* field=nullptr;
        const auto found=locate_bitfield(payload,*record,position,field,budget);
        if(found!=Status::Ok) return found;
        const auto debit=budget.charge(field->width,1,sizeof(std::uint64_t));
        if(debit!=Status::Ok) return debit;
        std::uint64_t value=0;
        for(std::uint32_t i=0;i<field->width;++i) {
            const auto bit=static_cast<std::uint64_t>(position)+i;
            if((*record->bits)[static_cast<std::size_t>(bit/8)] & (1u<<(bit%8)))
                value|=std::uint64_t{1}<<i;
        }
        ScalarValue result=value;
        if(field->holder==Kind::Boolean) result=bool(value);
        else if(signed_holder(field->holder)) result=signed_bits(value,field->width);
        out={field->holder,std::move(result)};
        return Status::Ok;
    }

Status NativeData::write_bitfield_at(PayloadState& payload,std::uint64_t id,std::uint32_t position,
                                    const ValueInput& input,OperationBudget& budget) noexcept {
        auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        const BitfieldSpec* field=nullptr;
        const auto found=locate_bitfield(payload,*record,position,field,budget);
        if(found!=Status::Ok) return found;
        FixedScalarValue fixed;
        const auto prepared=FixedScalarStorage::prepare(PrimitiveSpec{field->holder},input.kind,input.scalar,budget,fixed);
        if(prepared!=Status::Ok) return prepared;
        const auto mask=field_mask(field->width);
        std::uint64_t value=0;
        if(const auto* b=std::get_if<bool>(&fixed)) value=*b?1:0;
        else if(const auto* s=std::get_if<std::int64_t>(&fixed)) {
            value=static_cast<std::uint64_t>(*s)&mask;
            if(signed_bits(value,field->width)!=*s) return Status::InvalidArgument;
        } else if(const auto* u=std::get_if<std::uint64_t>(&fixed)) {
            if(*u>mask) return Status::InvalidArgument;
            value=*u;
        } else return Status::InvalidArgument;
        const auto debit=budget.charge(field->width,1,sizeof(std::uint64_t));
        if(debit!=Status::Ok) return debit;
        for(std::uint32_t i=0;i<field->width;++i) {
            const auto bit=static_cast<std::uint64_t>(position)+i;
            auto& byte=(*record->bits)[static_cast<std::size_t>(bit/8)];
            const auto bitmask=static_cast<std::uint8_t>(1u<<(bit%8));
            if(value&(std::uint64_t{1}<<i)) byte|=bitmask;
            else byte=static_cast<std::uint8_t>(byte & ~bitmask);
        }
        return Status::Ok;
    }

const std::vector<LayoutSlot>& NativeData::record_slots(const PayloadState& payload,
                                                        const InstanceRecord& record) noexcept {
        return payload.layout.state_->nodes[record.node].slots;
    }

Status NativeData::find_slot(const PayloadState& payload,const InstanceRecord& record,
                            MemberId id,std::size_t& out,OperationBudget& budget) noexcept {
        return payload.layout.find_member_slot(record.node,id,out,&budget);
    }

Status NativeData::member_child(const PayloadState& payload,const InstanceRecord& record,
                               std::size_t slot,std::uint64_t& child) noexcept {
        const auto& field=record.aggregate.fields[slot];
        if(!field.value) return Status::NotFound;
        const auto* value=std::get_if<ChildInstance>(&*field.value);
        if(!value) return Status::Unsupported;
        if(!record_at(payload,value->id)) return Status::Error;
        child=value->id;return Status::Ok;
    }

Status NativeData::follow_child(const PayloadState& payload,std::uint64_t current,
                               const SelectorStep& step,std::uint64_t& child,
                               std::uint32_t& declared,OperationBudget& budget) noexcept {
        const auto* record=record_at(payload,current);
        if(!record) return Status::Unsupported;
        if(const auto* index=std::get_if<IndexSelector>(&step)) {
            if(!record->elements) return Status::Unsupported;
            const auto& node=payload.layout.state_->nodes[record->node];
            if(!node.element) return Status::Error;
            const auto found=lookup_collection_child(payload,current,index->index,child,budget);
            if(found!=Status::Ok) return found;
            declared=*node.element;
            return Status::Ok; // collection child helper에서 alive/parent 검사 완료
        } else if(const auto* key=std::get_if<MapKey>(&step)) {
            if(!record->map) return Status::Unsupported;
            std::size_t entry=0;
            const auto found=find_map_entry(payload,*record,*key,entry,budget);
            if(found!=Status::Ok) return found;
            const auto& field=record->aggregate.fields[2*entry+1];
            if(!field.value) return Status::Error;
            const auto* value=std::get_if<ChildInstance>(&*field.value);
            if(!value) return Status::Unsupported;
            const auto& node=payload.layout.state_->nodes[record->node];
            if(!node.element) return Status::Error;
            child=value->id;declared=*node.element;
            const auto* next=record_at(payload,child);
            if(!next || next->parent_id!=current) return Status::Error;
            return Status::Ok;
        } else if(const auto* member=std::get_if<MemberSelector>(&step)) {
            if(record->block || record->elements || record->text || record->map) return Status::Unsupported;
            std::size_t slot=0;
            const auto status=find_slot(payload,*record,member->id,slot,budget);
            if(status!=Status::Ok) return status;
            const auto found=member_child(payload,*record,slot,child);
            if(found!=Status::Ok) return found;
            declared=record_slots(payload,*record)[slot].child;
            return Status::Ok;
        } else return Status::Unsupported;
    }

Status NativeData::locate_instance(const PayloadState& payload,const ValueSelector& selector,
                                  std::uint64_t& out,std::uint32_t& declared,OperationBudget& budget,
                                  std::size_t length,std::uint64_t base) noexcept {
        length=(std::min)(length,selector.path.size());
        if(length>budget.remaining().depth) return Status::BudgetExceeded;
        auto current=base;
        std::uint32_t node=0;
        for(std::size_t i=0;i<length;++i) {
            std::uint64_t next=0;
            const auto status=follow_child(payload,current,selector.path[i],next,node,budget);
            if(status!=Status::Ok) return status;
            current=next;
        }
        out=current;declared=node;return Status::Ok;
    }

Status NativeData::locate_member(const PayloadState& payload,const ValueSelector& selector,
                                std::uint64_t& instance,std::size_t& out,OperationBudget& budget,
                                std::size_t length,
                                std::uint64_t base_instance) noexcept {
        length=(std::min)(length,selector.path.size());
        if(!length) return Status::Unsupported;
        if(length>budget.remaining().depth) return Status::BudgetExceeded;
        const auto* member=std::get_if<MemberSelector>(&selector.path[length-1]);
        if(!member) return Status::Unsupported;
        std::uint64_t current=0;std::uint32_t declared=0;
        const auto status=locate_instance(payload,selector,current,declared,budget,length-1,base_instance);
        if(status!=Status::Ok) return status;
        const auto* record=record_at(payload,current);
        if(!record || record->block || record->elements || record->text || record->map) return Status::Unsupported;
        const auto found=find_slot(payload,*record,member->id,out,budget);
        if(found==Status::Ok) instance=current;
        return found;
    }

Status NativeData::locate_block(const PayloadState& payload,const ValueSelector& selector,
                               std::uint64_t& id,OperationBudget& budget,
                               std::size_t length,
                               std::uint64_t base_instance) noexcept {
        std::uint64_t next=0;std::uint32_t declared=0;
        const auto status=locate_instance(payload,selector,next,declared,budget,length,base_instance);
        if(status!=Status::Ok) return status;
        if(!block_at(payload,next)) return Status::Unsupported;
        id=next;return Status::Ok;
    }

TypeRef NativeData::declared_type(const PayloadState& payload,std::uint32_t node) {
        return payload.layout.state_->model.related(payload.layout.state_->model_nodes[node]);
    }

Status NativeData::locate_compound(const PayloadState& payload,std::uint64_t base_instance,
                                  const ValueSelector& selector,std::uint64_t& id,
                                  std::uint32_t& declared,OperationBudget& budget) noexcept {
        if(selector.path.empty()) return Status::Unsupported;
        return locate_instance(payload,selector,id,declared,budget,selector.path.size(),base_instance);
    }

Status NativeData::read_owned_block(const TypedBlock& block_ref,Kind kind,OperationBudget& budget,
                                   std::vector<ValueInput>& out) noexcept {
        const auto* block=&block_ref;
        if (kind!=block->element_kind()) return Status::Unsupported;
        const auto count=block->size();
        const auto max=(std::numeric_limits<std::size_t>::max)();
        if (count>max/(sizeof(ValueInput)+block->width())) return Status::BudgetExceeded;
        // 원소 방문/복사 및 owning 결과의 논리 저장 크기를 일괄 차감한다.
        const auto charged=budget.charge(1+count,count,count*(sizeof(ValueInput)+block->width()));
        if (charged!=Status::Ok) return charged;
        try {
            std::vector<ValueInput> next;
            next.reserve(count);
            // vector 종류를 한 번만 분기하고 연속 저장을 순회한다.
            block->visit_values<void>([&](const auto& values) {
                using T=typename std::decay_t<decltype(values)>::value_type;
                for (const auto& value:values) {
                    auto& entry=next.emplace_back();
                    entry.kind=kind;
                    if constexpr (std::is_integral_v<T>) {
                        if constexpr (std::is_signed_v<T>) entry.scalar=std::int64_t{value};
                        else if (kind==Kind::Boolean) entry.scalar=value!=0;
                        else entry.scalar=std::uint64_t{value};
                    } else entry.scalar=value;
                }
            });
            out.swap(next);
            return Status::Ok;
        } catch (const std::length_error&) { return Status::LimitExceeded; }
          catch (const std::bad_alloc&) { return Status::NoMemory; }
          catch (...) { return Status::Error; }
    }

Status NativeData::read_native_block(const TypedBlock& block,BulkRequest request,MutableByteView output,
                                    BulkResult& result,OperationBudget& budget) noexcept {
        return block.read_block(request,output,result,budget);
    }

Status NativeData::write_native_block(TypedBlock& block,BulkRequest request,ByteView input,
                                     OperationBudget& budget) noexcept {
        return block.write_block(request,input,budget);
    }

Status NativeData::read_element(const TypedBlock& block,std::uint64_t index,ValueInput& out,
                               OperationBudget& budget) noexcept {
        ValueInput next{block.element_kind(),false};
        const auto status=block.read(index,next.scalar,budget);
        if(status==Status::Ok) out=std::move(next);
        return status;
    }

bool NativeData::matches_slot(const PayloadState& payload,const InstanceRecord& record,
                             LayoutAddress address) noexcept {
        return address.layout_id==payload.layout.identity() &&
            !record.block && !record.elements && !record.text && !record.map && address.node==record.node && address.slot<record_slots(payload,record).size();
    }

const TypeSpec& NativeData::field_spec(const PayloadState& payload,const AggregateValueSlots::Field& field) noexcept {
        return node_spec(payload,field.resolved_node);
    }

Status NativeData::read_field(const PayloadState& payload,const InstanceRecord& record,std::size_t slot,
                             ValueInput& out,OperationBudget& budget) noexcept {
        if (slot>=record.aggregate.fields.size() || (record.choice && record.choice->active!=slot)) return Status::NotFound;
        return read_field_value(payload,record.aggregate.fields[slot],out,budget);
    }

Status NativeData::read_field_value(const PayloadState& payload,const AggregateValueSlots::Field& field,
                                   ValueInput& out,OperationBudget& budget) noexcept {
        if (!field.value) return Status::NotFound;
        if (std::holds_alternative<ChildInstance>(*field.value)) return Status::Unsupported;
        const auto& spec=field_spec(payload,field);
        const auto kind=binding_kind(spec);
        if (kind==Kind::String8)
            return read_text<char>(std::get<Text8>(*field.value),kind,out,budget);
        if (kind==Kind::String16)
            return read_text<char16_t>(std::get<Text16>(*field.value),kind,out,budget);
        const auto charged=budget.charge(1,1,FixedScalarStorage::width(spec));
        if (charged!=Status::Ok) return charged;
        ValueInput next{kind,FixedScalarStorage::export_value(std::get<FixedScalarValue>(*field.value))};
        out=std::move(next);
        return Status::Ok;
    }

Status NativeData::write_field(PayloadState& payload,InstanceRecord& record,std::size_t slot,
                              const ValueInput& input,OperationBudget& budget) noexcept {
        if (slot>=record.aggregate.fields.size() || (record.choice && record.choice->active!=slot)) return Status::NotFound;
        // get_allocator() copies the shared storage account. Only text can allocate.
        auto& field=record.aggregate.fields[slot];
        const auto& spec=field_spec(payload,field);
        if(!std::holds_alternative<StringSpec>(spec))
            return write_fixed_field(payload,field,spec,input.kind,input.scalar,budget);
        return write_field_value(payload,field,record.aggregate.fields.get_allocator(),
                                 input.kind,input.scalar,budget);
    }

Status NativeData::write_field_value(PayloadState& payload,AggregateValueSlots::Field& field,
                                   const SampleStorageAllocator<AggregateValueSlots::Field>& owner,
                                   Kind input_kind,const ScalarValue& input,OperationBudget& budget) noexcept {
        const auto& spec=field_spec(payload,field);
        const auto* text_spec=std::get_if<StringSpec>(&spec);
        if (text_spec && input_kind!=text_spec->kind) return Status::InvalidArgument;
        if (text_spec && input_kind==Kind::String8) {
            const auto* text=std::get_if<std::string>(&input);
            if (!text) return Status::InvalidArgument;
            return write_field_text<char>(field,*text,*text_spec,owner,budget);
        }
        if (text_spec) {
            const auto* text=std::get_if<std::u16string>(&input);
            if (!text) return Status::InvalidArgument;
            return write_field_text<char16_t>(field,*text,*text_spec,owner,budget);
        }
        return write_fixed_field(payload,field,spec,input_kind,input,budget);
    }

Status NativeData::write_fixed_field(PayloadState& payload,AggregateValueSlots::Field& field,
                                    const TypeSpec& spec,Kind input_kind,const ScalarValue& input,
                                    OperationBudget& budget) noexcept {
        // prepare changes its output only after kind, carrier, range and
        // budget checks succeed. Reuse a present primitive's active storage.
        if(field.value && std::holds_alternative<PrimitiveSpec>(spec)){
            if(auto* current=std::get_if<FixedScalarValue>(&*field.value))
                return FixedScalarStorage::prepare(spec,input_kind,input,budget,*current);
        }
        FixedScalarValue candidate;
        // Only declared enums need the arena's sorted literal index.
        const auto status=std::holds_alternative<EnumSpec>(spec) && input_kind==Kind::Enum
            ?prepare_node_scalar(payload,field.resolved_node,input_kind,input,budget,candidate)
            :FixedScalarStorage::prepare(spec,input_kind,input,budget,candidate);
        // 고정 값 후보 검증 후에만 optional presence를 생성한다.
        if (status==Status::Ok) field.value.emplace(std::in_place_type<FixedScalarValue>,candidate);
        return status;
    }

bool NativeData::map_key_kind(Kind kind) noexcept {
        switch(kind) {
        case Kind::Int8: case Kind::UInt8: case Kind::Int16: case Kind::UInt16:
        case Kind::Int32: case Kind::UInt32: case Kind::Int64: case Kind::UInt64:
        case Kind::String8: case Kind::String16:return true;
        default:return false;
        }
    }

Status NativeData::prepare_node_scalar(const PayloadState& payload,std::uint32_t node,Kind kind,
                                     const ScalarValue& input,OperationBudget& budget,FixedScalarValue& out) noexcept {
        if(kind!=Kind::Enum)return FixedScalarStorage::prepare(node_spec(payload,node),kind,input,budget,out);
        try {
            return FixedScalarStorage::prepare_resolved(declared_type(payload,node),kind,input,budget,out);
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(...){return Status::Error;}
    }

const TypeSpec& NativeData::node_spec(const PayloadState& payload,std::uint32_t node) noexcept {
        const auto& l=*payload.layout.state_;
        return l.model.spec_at(l.model_nodes[node]);
    }

Status NativeData::validate_key(const TypeSpec& spec,const MapKey& key,OperationBudget& budget,
                               FixedScalarValue* prepared) noexcept {
        const auto kind=binding_kind(spec);
        if(!map_key_kind(kind)) return Status::Unsupported;
        if(key.kind!=kind) return Status::InvalidArgument;
        if(kind==Kind::String8) return validate_key_text<char>(std::get<StringSpec>(spec),key.value,budget);
        if(kind==Kind::String16) return validate_key_text<char16_t>(std::get<StringSpec>(spec),key.value,budget);
        FixedScalarValue checked;
        const auto status=FixedScalarStorage::prepare(spec,key.kind,key.value,budget,checked);
        if(status==Status::Ok && prepared) *prepared=checked;
        return status;
    }

Status NativeData::resolve_key_type(const TypeRef& input,TypeRef& out,OperationBudget& budget) noexcept {
        if(!input) return Status::InvalidArgument;
        try {
            auto type=input;
            while(const auto* alias=std::get_if<AliasSpec>(&type.spec())) {
                const auto debit=budget.charge(1,0,0);if(debit!=Status::Ok) return debit;
                type=type.related(alias->base);
            }
            out=std::move(type);return Status::Ok;
        } catch(...) {return Status::Error;}
    }

Status NativeData::parse_key_spec(const TypeSpec& spec,std::string_view text,OperationBudget& budget,MapKey& out) noexcept {
        const auto kind=binding_kind(spec);
        if(!map_key_kind(kind)) return Status::Unsupported;
        const auto size=text.size(),max=(std::numeric_limits<std::size_t>::max)();
        if(size>max/sizeof(char16_t) || size==max) return Status::BudgetExceeded;
        const auto debit=budget.charge(1+size,size,kind==Kind::String16?size*sizeof(char16_t):kind==Kind::String8?size:0);
        if(debit!=Status::Ok) return debit;
        try {
            MapKey next{kind,false};
            if(kind==Kind::String8 || kind==Kind::String16) {
                if(!valid_utf8_no_nul(text)) return Status::InvalidArgument;
                if(kind==Kind::String8) next.value=std::string(text);
                else {
                    std::u16string units;units.reserve(size);
                    // 유효 UTF-8에서 scalar 값을 복원하며 supplementary pair를 생성.
                    for(std::size_t i=0;i<size;) {
                        const auto first=static_cast<std::uint8_t>(text[i++]);
                        std::uint32_t cp=first;unsigned tail=0;
                        if(first>=0xf0){cp=first&7u;tail=3;}
                        else if(first>=0xe0){cp=first&15u;tail=2;}
                        else if(first>=0xc0){cp=first&31u;tail=1;}
                        while(tail--){cp=(cp<<6)|(static_cast<std::uint8_t>(text[i++])&63u);}
                        if(cp<0x10000) units.push_back(static_cast<char16_t>(cp));
                        else {cp-=0x10000;units.push_back(static_cast<char16_t>(0xd800|(cp>>10)));units.push_back(static_cast<char16_t>(0xdc00|(cp&0x3ff)));}
                    }
                    next.value=std::move(units);
                }
            } else {
                if(text.empty() || text.front()=='+' || (size>1 && text.front()=='0') ||
                   (text.front()=='-' && (size<2 || text[1]=='0'))) return Status::InvalidArgument;
                const auto signed_kind=signed_holder(kind);
                if(signed_kind) {
                    std::int64_t value=0;const auto read=std::from_chars(text.data(),text.data()+size,value);
                    if(read.ec!=std::errc{} || read.ptr!=text.data()+size) return Status::InvalidArgument;
                    next.value=value;
                } else {
                    std::uint64_t value=0;const auto read=std::from_chars(text.data(),text.data()+size,value);
                    if(read.ec!=std::errc{} || read.ptr!=text.data()+size) return Status::InvalidArgument;
                    next.value=value;
                }
            }
            const auto status=validate_key(spec,next,budget);
            if(status!=Status::Ok) return status;
            out=std::move(next);return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

Status NativeData::compare_map_key(const AggregateValueSlots::Field& field,const MapKey& key,
                                  int& order,OperationBudget& budget) noexcept {
        const auto debit=budget.charge(1,1,0);if(debit!=Status::Ok) return debit;
        if(!field.value) return Status::Error;
        try {
            const auto& value=*field.value;
            if(key.kind==Kind::String8)
                return compare_key_text<char>(std::get<Text8>(value),std::get<std::string>(key.value),order,budget);
            if(key.kind==Kind::String16)
                return compare_key_text<char16_t>(std::get<Text16>(value),std::get<std::u16string>(key.value),order,budget);
            const auto& fixed=std::get<FixedScalarValue>(value);
            if(const auto* v=std::get_if<std::int64_t>(&key.value)) {
                const auto saved=std::get<std::int64_t>(fixed);order=saved<*v?-1:saved>*v?1:0;
            } else {
                const auto unsigned_value=std::get<std::uint64_t>(key.value),saved=std::get<std::uint64_t>(fixed);
                order=saved<unsigned_value?-1:saved>unsigned_value?1:0;
            }
            return Status::Ok;
        } catch(...) {return Status::Error;}
    }

Status NativeData::find_map_entry(const PayloadState& payload,const InstanceRecord& record,const MapKey& key,
                                 std::size_t& out,OperationBudget& budget,std::size_t* insertion,
                                 FixedScalarValue* prepared) noexcept {
        if(!record.map || !record.map_index) return Status::Unsupported;
        const auto valid=validate_key(node_spec(payload,record.map->key),key,budget,prepared);
        if(valid!=Status::Ok) return valid;
        const auto& fields=record.aggregate.fields;
        const auto& sorted=*record.map_index;
        if(sorted.size()!=fields.size()/2) return Status::Error;
        std::size_t lo=0,hi=sorted.size();
        while(lo<hi) {
            const auto mid=lo+(hi-lo)/2,ordinal=sorted[mid];
            if(ordinal>=fields.size()/2) return Status::Error;
            int order=0;
            const auto status=compare_map_key(fields[2*ordinal],key,order,budget);
            if(status!=Status::Ok) return status;
            if(order==0) {out=ordinal;if(insertion) *insertion=mid;return Status::Ok;}
            if(order<0) lo=mid+1;else hi=mid;
        }
        if(insertion) *insertion=lo;
        return Status::NotFound;
    }

Status NativeData::read_map_value(const PayloadState& payload,std::uint64_t id,const MapKey& key,
                                 ValueInput& out,OperationBudget& budget) noexcept {
        const auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        std::size_t index=0;
        const auto found=find_map_entry(payload,*record,key,index,budget);
        if(found!=Status::Ok) return found;
        return read_field_value(payload,record->aggregate.fields[2*index+1],out,budget);
    }

Status NativeData::store_validated_map_key(PayloadState& payload,AggregateValueSlots::Field& field,const MapKey& key,
            const FixedScalarValue& prepared,
            const SampleStorageAllocator<AggregateValueSlots::Field>& owner,
            OperationBudget& budget) {
        if(key.kind==Kind::String8 || key.kind==Kind::String16) {
            const auto& spec=std::get<StringSpec>(field_spec(payload,field));
            return key.kind==Kind::String8?
                write_field_text<char>(field,std::get<std::string>(key.value),spec,owner,budget,true):
                write_field_text<char16_t>(field,std::get<std::u16string>(key.value),spec,owner,budget,true);
        }
        field.value.emplace(std::in_place_type<FixedScalarValue>,prepared);
        return Status::Ok;
    }

Status NativeData::reserve_map_pair(PayloadState& payload,InstanceRecord& record,OperationBudget& budget,std::size_t sorted_position) {
        auto& fields=record.aggregate.fields;
        if(payload.next_map_id==native_self_id)return Status::LimitExceeded;
        const auto& node=payload.layout.state_->nodes[record.node];
        const auto cap=node.bound?node.bound:(std::numeric_limits<std::uint32_t>::max)();
        if(fields.size()/2>=cap || fields.max_size()-fields.size()<2) return Status::LimitExceeded;
        const auto debit=budget.charge(2,2,0);
        if(debit!=Status::Ok) return debit;
        if(fields.capacity()-fields.size()<2) {
            using Field=AggregateValueSlots::Field;
            const auto old=fields.capacity(),max=fields.max_size();
            const auto doubled=old>max-old?max:old*2;
            const auto next=(std::max)(fields.size()+2,doubled);
            if(next>(std::numeric_limits<std::size_t>::max)()/sizeof(Field)) return Status::LimitExceeded;
            const auto charged=budget.charge(fields.size(),0,next*sizeof(Field));
            if(charged!=Status::Ok) return charged;
            fields.reserve(next);
        }
        if(!record.map_index || sorted_position>record.map_index->size()) return Status::Error;
        auto& sorted=*record.map_index;
        const auto steps=budget.charge(sorted.size()-sorted_position,0,0);
        if(steps!=Status::Ok) return steps;
        if(sorted.size()==sorted.capacity()) {
            const auto old=sorted.capacity(),max=sorted.max_size();
            if(old==max) return Status::LimitExceeded;
            const auto next=old?(old>max-old?max:old*2):std::size_t{1};
            if(next>(std::numeric_limits<std::size_t>::max)()/sizeof(std::size_t)) return Status::LimitExceeded;
            const auto work=budget.charge(old,0,next*sizeof(std::size_t));
            if(work!=Status::Ok) return work;
            sorted.reserve(next);
        }
        return Status::Ok;
    }

Status NativeData::write_map_value(PayloadState& payload,std::uint64_t id,const MapKey& key,
                                  const ValueInput& input,OperationBudget& budget,
                                  bool insert,bool unique) noexcept {
        return write_map_scalar_candidate(payload,id,key,&input,budget,insert,unique);
    }

Status NativeData::write_map_scalar_candidate(PayloadState& payload,std::uint64_t id,const MapKey& key,
                                  const ValueInput* input,OperationBudget& budget,
                                  bool insert,bool unique) noexcept {
        auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        if(!record->map) return Status::Unsupported;
        // nullptr은 conversion 전용 신규 값이다. 기존 key 수정이나 key 재해석은 금지한다.
        if(!input && (!insert || !unique))return Status::InvalidArgument;
        auto& fields=record->aggregate.fields;
        const auto owner=fields.get_allocator();
        std::size_t index=0,position=0;
        FixedScalarValue prepared;
        const auto found=find_map_entry(payload,*record,key,index,budget,&position,&prepared);
        if(found==Status::Ok) {
            if(unique) return Status::InvalidArgument;
            return write_field_value(payload,fields[2*index+1],owner,input->kind,input->scalar,budget);
        }
        if(found!=Status::NotFound || !insert) return found;
        const auto& node=payload.layout.state_->nodes[record->node];
        const auto cap=node.bound?node.bound:(std::numeric_limits<std::uint32_t>::max)();
        if(fields.size()/2>=cap || fields.max_size()-fields.size()<2) return Status::LimitExceeded;
        try {
            using Field=AggregateValueSlots::Field;
            Field k{record->map->key,std::nullopt},v{record->map->value,std::nullopt};
            auto status=store_validated_map_key(payload,k,key,prepared,owner,budget);
            if(status!=Status::Ok) return status;
            if(input)status=write_field_value(payload,v,owner,input->kind,input->scalar,budget);
            else{
                if(!node.element)return Status::Error;
                const auto& spec=field_spec(payload,v);
                const auto kind=binding_kind(spec);
                if(kind==Kind::String8){
                    std::string_view view;
                    status=declared_text_default(payload,*node.element,view,budget);
                    if(status==Status::Ok)status=write_field_text<char>(v,view,std::get<StringSpec>(spec),owner,budget);
                }else if(kind==Kind::String16){
                    std::u16string_view view;
                    status=declared_text_default(payload,*node.element,view,budget);
                    if(status==Status::Ok)status=write_field_text<char16_t>(v,view,std::get<StringSpec>(spec),owner,budget);
                }else if(kind==Kind::Enum){
                    FixedScalarValue initial;
                    status=FixedScalarStorage::default_value(declared_type(payload,*node.element),spec,budget,initial);
                    if(status==Status::Ok)v.value.emplace(std::in_place_type<FixedScalarValue>,initial);
                }else return Status::Unsupported;
            }
            if(status!=Status::Ok) return status;
            status=reserve_map_pair(payload,*record,budget,position);
            if(status!=Status::Ok) return status;
            static_assert(std::is_nothrow_move_constructible_v<Field>);
            const auto ordinal=fields.size()/2;
            k.map_id=payload.next_map_id++;
            fields.push_back(std::move(k));fields.push_back(std::move(v));
            auto& sorted=*record->map_index;
            sorted.insert(sorted.begin()+static_cast<typename InstanceRecord::MapIndex::difference_type>(position),ordinal);
            return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

Status NativeData::prepare_map_child(PayloadState& payload,std::uint64_t id,const MapKey& key,
                                    std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                    OperationBudget& budget,std::uint64_t& out,
                                    bool defer_initial,bool unique) noexcept {
        try {
            auto* record=record_at(payload,id);
            if(!record) return Status::NotFound;
            if(!record->map) return Status::Unsupported;
            const auto value_node=record->map->value;
            const auto kind=payload.layout.state_->nodes[value_node].kind;
            if(kind!=Kind::Structure && kind!=Kind::Array && kind!=Kind::Sequence && kind!=Kind::Map && kind!=Kind::Union && kind!=Kind::Bitset)
                return Status::Unsupported;
            std::size_t entry=0,position=0;
            FixedScalarValue prepared;
            const auto found=find_map_entry(payload,*record,key,entry,budget,&position,&prepared);
            if(found==Status::Ok) {
                if(unique) return Status::InvalidArgument;
                const auto& field=record->aggregate.fields[2*entry+1];
                if(!field.value) return Status::Error;
                const auto* child=std::get_if<ChildInstance>(&*field.value);
                const auto* next=child?record_at(payload,child->id):nullptr;
                if(!next || next->parent_id!=id) return Status::Error;
                out=child->id;return Status::Ok;
            }
            if(found!=Status::NotFound) return found;
            using Field=AggregateValueSlots::Field;
            Field k{record->map->key,std::nullopt},v{value_node,std::nullopt};
            const auto owner=record->aggregate.fields.get_allocator();
            auto status=store_validated_map_key(payload,k,key,prepared,owner,budget);
            if(status!=Status::Ok) return status;
            status=reserve_map_pair(payload,*record,budget,position);
            if(status!=Status::Ok) return status;
            const auto depth=record->depth;
            if(depth==(std::numeric_limits<std::size_t>::max)()) return Status::BudgetExceeded;
            std::uint64_t first=0;
            status=append_record(payload,value_node,depth+1,limit,account,budget,first,id);
            if(status!=Status::Ok) return status;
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
            v.value.emplace(std::in_place_type<ChildInstance>,ChildInstance{first});
            auto& fields=record_at(payload,id)->aggregate.fields;
            static_assert(std::is_nothrow_move_constructible_v<Field>);
            const auto ordinal=fields.size()/2;
            k.map_id=payload.next_map_id++;
            fields.push_back(std::move(k));fields.push_back(std::move(v));
            auto& sorted=*record_at(payload,id)->map_index;
            sorted.insert(sorted.begin()+static_cast<typename InstanceRecord::MapIndex::difference_type>(position),ordinal);
            out=first;return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

Status NativeData::insert_map_child_instance(StorageState& control,std::uint64_t id,const MapKey& key,
                                            OperationBudget& budget) noexcept {
        const auto* record=record_at(*control.payload,id);
        if(!record || !record->map) return Status::Unsupported;
        if(control.revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        // prepare_map_child의 unique lookup이 key 검증과 중복 검사를 모두 수행.
        // key/value/index는 reserve 및 신규 subtree 준비가 끝난 후 한 번에 발행된다.
        AppendJournal journal(*control.payload);
        std::uint64_t child=0;
        const auto status=prepare_map_child(*control.payload,id,key,control.limits.max_live_instances,
                                            control.account,budget,child,false,true);
        if(status!=Status::Ok) return status;
        journal.commit();++control.revision;return Status::Ok;
    }

Status NativeData::erase_map_candidate(PayloadState& payload,std::uint64_t id,const MapKey& key,
                                  OperationBudget& budget) noexcept {
        auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        std::size_t index=0,position=0;
        const auto found=find_map_entry(payload,*record,key,index,budget,&position);
        if(found!=Status::Ok) return found;
        const auto debit=budget.charge(record->aggregate.fields.size()-2*index,1,0);
        if(debit!=Status::Ok) return debit;
        try {
            auto& fields=record->aggregate.fields;
            const auto& value=fields[2*index+1].value;
            if(!value) return Status::Error;
            auto& sorted=*record->map_index;
            const auto work=budget.charge(sorted.size(),0,0);if(work!=Status::Ok) return work;
            InstanceRecord* removed=nullptr;
            if(const auto* child=std::get_if<ChildInstance>(&*value)) {
                removed=record_at(payload,child->id);
                if(!removed || removed->parent_id!=id) return Status::Error;
                const auto reclaim=reserve_reclaim_work(payload,1,budget);
                if(reclaim!=Status::Ok) return reclaim;
            }
            // 모든 실패 가능 검사/차감은 위에서 완료. Field move construction은
            // no-throw이고 allocator가 동일하다. throwing move assignment 대신
            // 동일 타입 객체를 제자리에서 재생성하여 삽입 ordinal을 유지한다.
            using Field=AggregateValueSlots::Field;
            static_assert(std::is_nothrow_move_constructible_v<Field>);
            static_assert(std::is_nothrow_destructible_v<Field>);
            if(removed) {retire_record(payload,*removed);reclaim_descendants(payload);}
            for(std::size_t i=2*index;i+2<fields.size();++i) {
                auto* destination=std::addressof(fields[i]);
                destination->~Field();
                ::new (static_cast<void*>(destination)) Field(std::move(fields[i+2]));
            }
            fields.pop_back();fields.pop_back();
            sorted.erase(sorted.begin()+static_cast<typename InstanceRecord::MapIndex::difference_type>(position));
            for(auto& ordinal:sorted) if(ordinal>index) --ordinal;
            return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

Status NativeData::erase_map_value(StorageState& control,std::uint64_t id,const MapKey& key,
                                  OperationBudget& budget) noexcept {
        if(control.revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        const auto status=erase_map_candidate(*control.payload,id,key,budget);
        if(status!=Status::Ok) return status;
        ++control.revision;return Status::Ok;
    }

Status NativeData::map_scalar_entry_at(const PayloadState& payload,std::uint64_t id,std::size_t index,
                                      MapKey& key,ValueInput& out,OperationBudget& budget) noexcept {
        const auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        if(!record->map) return Status::Unsupported;
        const auto& fields=record->aggregate.fields;
        if(index>=fields.size()/2) return Status::NotFound;
        ValueInput k{},v{};
        auto status=read_field_value(payload,fields[2*index],k,budget);
        if(status!=Status::Ok) return status;
        status=read_field_value(payload,fields[2*index+1],v,budget);
        if(status!=Status::Ok) return status;
        key={k.kind,std::move(k.scalar)};out=std::move(v);return Status::Ok;
    }

Status NativeData::map_child_entry_at(const PayloadState& payload,std::uint64_t id,std::size_t index,
                                    MapKey& key,std::uint64_t& out,OperationBudget& budget) noexcept {
        const auto* record=record_at(payload,id);
        if(!record || !record->map) return Status::Unsupported;
        const auto& fields=record->aggregate.fields;
        if(index>=fields.size()/2) return Status::NotFound;
        const auto& value=fields[2*index+1].value;
        if(!value) return Status::Error;
        const auto* child=std::get_if<ChildInstance>(&*value);
        if(!child) return Status::Unsupported;
        const auto* next=record_at(payload,child->id);
        if(!next || next->parent_id!=id) return Status::Error;
        ValueInput k{};
        const auto status=read_field_value(payload,fields[2*index],k,budget);
        if(status!=Status::Ok) return status;
        key={k.kind,std::move(k.scalar)};out=child->id;return Status::Ok;
    }

std::optional<std::uint64_t> NativeData::element_index(const ValueSelector& selector) noexcept {
        if (selector.path.size()!=1) return {};
        const auto* index=std::get_if<IndexSelector>(&selector.path.front());
        return index?std::optional<std::uint64_t>{index->index}:std::nullopt;
    }

bool NativeData::live(const std::shared_ptr<StorageState>& state) noexcept {
        return state && state->root_alive && state->payload;
    }

bool NativeData::callback_busy(const std::shared_ptr<StorageState>& state) noexcept {
        return state && (state->callback_active || state->scoped_access_count!=0);
    }

bool NativeData::available(const std::shared_ptr<StorageState>& state) noexcept {
        return live(state) && !state->active_leaf_serial && !state->active_stage_serial &&
            !state->callback_active && state->scoped_access_count==0;
    }

void NativeData::revoke() noexcept {
        if (!state_) return;
        state_->root_alive=false;
        state_->active_leaf_serial.reset();
        decltype(state_->loans) empty(state_->loans.get_allocator());
        state_->loans.swap(empty);
        decltype(state_->reservations) no_reservations(state_->reservations.get_allocator());
        state_->reservations.swap(no_reservations);
        state_->active_stage_serial.reset();
        state_->edited_block.reset();
        state_->edits.reset();
        state_->staged_payload.reset();
        state_->payload.reset();
        state_.reset();
    }

Status NativeData::write_value(PayloadState& payload,const ValueInput& input,OperationBudget& budget) noexcept {
        if (input.kind!=payload.kind) return Status::InvalidArgument;

        if (payload.kind==Kind::String8) {
            const auto* text=std::get_if<std::string>(&input.scalar);
            if (!text) return Status::InvalidArgument;
            return write_text_value(payload,std::string_view(*text),budget);
        }
        if (payload.kind==Kind::String16) {
            const auto* text=std::get_if<std::u16string>(&input.scalar);
            if (!text) return Status::InvalidArgument;
            return write_text_value(payload,std::u16string_view(*text),budget);
        }
        FixedScalarValue candidate;
        const auto status=FixedScalarStorage::prepare_resolved(payload.resolved_type,input.kind,input.scalar,budget,candidate);
        if (status==Status::Ok) std::get<FixedScalarValue>(payload.value)=candidate;
        return status;
    }

Kind NativeData::text_kind(const PayloadState& payload,const TextCollection& text) noexcept {
        return payload.layout.state_->nodes[text.resolved].kind;
    }

const StringSpec& NativeData::text_spec(const PayloadState& payload,const TextCollection& text) noexcept {
        const auto& l=*payload.layout.state_;
        return std::get<StringSpec>(l.model.spec_at(l.model_nodes[text.resolved]));
    }

Status NativeData::check_text_extent(const PayloadState& payload,const InstanceRecord& record,
                                    std::uint64_t count) noexcept {
        const auto& node=payload.layout.state_->nodes[record.node];
        if(node.kind==Kind::Array) return count==node.bound?Status::Ok:Status::LimitExceeded;
        if(node.kind!=Kind::Sequence) return Status::Unsupported;
        const auto limit=node.bound?node.bound:(std::numeric_limits<std::uint32_t>::max)();
        return count<=limit?Status::Ok:Status::LimitExceeded;
    }

Status NativeData::read_collection_element(const PayloadState& payload,std::uint64_t id,
                                          std::uint64_t index,ValueInput& out,OperationBudget& budget) noexcept {
        if(const auto* block=block_at(payload,id)) return read_element(*block,index,out,budget);
        const auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        if(!record->text) return Status::Unsupported;
        const auto& text=*record->text;
        if(index>=text.size()) return Status::NotFound;
        return std::visit([&](const auto& v)->Status {
            using Char=typename std::decay_t<decltype(v)>::value_type::value_type;
            return read_text<Char>(v[static_cast<std::size_t>(index)],text_kind(payload,text),out,budget);
        },text.values);
    }

Status NativeData::write_collection_element(PayloadState& payload,std::uint64_t id,std::uint64_t index,
                                           const ValueInput& input,OperationBudget& budget) noexcept {
        if(auto* block=block_at(payload,id)) return block->write(index,input.kind,input.scalar,budget);
        auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        if(!record->text) return Status::Unsupported;
        auto& text=*record->text;
        if(index>=text.size()) return Status::NotFound;
        return std::visit([&](auto& v)->Status {
            using Char=typename std::decay_t<decltype(v)>::value_type::value_type;
            std::basic_string_view<Char> value;
            const auto valid=input_text(input,value);
            if(valid!=Status::Ok) return valid;
            return assign_text<Char>(v[static_cast<std::size_t>(index)],value,text_spec(payload,text),budget);
        },text.values);
    }

Status NativeData::resize_text(PayloadState& payload,InstanceRecord& record,std::uint64_t count,
                              OperationBudget& budget,bool initial) noexcept {
        auto& text=*record.text;
        const auto old=text.size();
        if(!initial && payload.layout.state_->nodes[record.node].kind!=Kind::Sequence) return Status::Unsupported;
        if(!initial && count==old) return budget.charge(1,0,0);
        return rebuild_text(payload,record,count,[&](std::size_t i,auto& view)->Status {
            using Char=typename std::decay_t<decltype(view)>::value_type;
            const auto& v=std::get<TextValues<Char>>(text.values);
            if(i<old) {view={v[i].data(),v[i].size()};return Status::Ok;}
            return text_default(payload,text,view,budget);
        },budget);
    }

Status NativeData::read_owned_collection(const PayloadState& payload,std::uint64_t id,Kind kind,
                                        OperationBudget& budget,std::vector<ValueInput>& out) noexcept {
        if(const auto* block=block_at(payload,id)) return read_owned_block(*block,kind,budget,out);
        const auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        if(!record->text) return Status::Unsupported;
        if(kind!=text_kind(payload,*record->text)) return Status::InvalidArgument;
        const auto count=record->text->size();
        if(count>(std::numeric_limits<std::size_t>::max)()/sizeof(ValueInput)) return Status::LimitExceeded;
        const auto debit=budget.charge(count,count,count*sizeof(ValueInput));
        if(debit!=Status::Ok) return debit;
        try {
            std::vector<ValueInput> next;next.reserve(count);
            for(std::size_t i=0;i<count;++i) {
                ValueInput value{};
                const auto status=read_collection_element(payload,id,i,value,budget);
                if(status!=Status::Ok) return status;
                next.push_back(std::move(value));
            }
            out.swap(next);return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

Status NativeData::replace_owned_collection(PayloadState& payload,std::uint64_t id,
                                           const std::vector<ValueInput>& input,OperationBudget& budget) noexcept {
        if(auto* block=block_at(payload,id))
            return block->replace(input.size(),[&](std::size_t i)->const ValueInput& {return input[i];},budget);
        auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        if(!record->text) return Status::Unsupported;
        return rebuild_text(payload,*record,input.size(),[&](std::size_t i,auto& view) {
            return input_text(input[i],view);
        },budget);
    }

Status NativeData::read_relative(const PayloadState& payload,std::uint64_t base,const ValueSelector& selector,
                                ValueInput& out,OperationBudget& budget) noexcept {
        if(selector.path.empty()) return Status::Unsupported;
        if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
        if(std::holds_alternative<DiscriminatorSelector>(selector.path.back())) {
            std::uint64_t id=0;std::uint32_t declared=0;
            const auto found=locate_instance(payload,selector,id,declared,budget,selector.path.size()-1,base);
            if(found!=Status::Ok) return found;
            return read_discriminator(payload,id,out,budget);
        }
        if(const auto* key=std::get_if<MapKey>(&selector.path.back())) {
            std::uint64_t id=0;std::uint32_t declared=0;
            const auto found=locate_instance(payload,selector,id,declared,budget,selector.path.size()-1,base);
            if(found!=Status::Ok) return found;
            return read_map_value(payload,id,*key,out,budget);
        }
        if(const auto* index=std::get_if<IndexSelector>(&selector.path.back())) {
            std::uint64_t id=0;
            std::uint32_t declared=0;
            const auto found=locate_instance(payload,selector,id,declared,budget,selector.path.size()-1,base);
            if(found!=Status::Ok) return found;
            return read_collection_element(payload,id,index->index,out,budget);
        }
        std::uint64_t parent=0;
        std::size_t slot=0;
        const auto found=locate_member(payload,selector,parent,slot,budget,selector.path.size(),base);
        if(found!=Status::Ok) return found;
        return read_field(payload,*record_at(payload,parent),slot,out,budget);
    }

Status NativeData::write_relative(PayloadState& payload,std::uint64_t base,const ValueSelector& selector,
                                 const ValueInput& input,OperationBudget& budget) noexcept {
        if(selector.path.empty()) return Status::Unsupported;
        if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
        if(const auto* key=std::get_if<MapKey>(&selector.path.back())) {
            std::uint64_t id=0;std::uint32_t declared=0;
            const auto found=locate_instance(payload,selector,id,declared,budget,selector.path.size()-1,base);
            if(found!=Status::Ok) return found;
            return write_map_value(payload,id,*key,input,budget,false);
        }
        if(const auto* index=std::get_if<IndexSelector>(&selector.path.back())) {
            std::uint64_t id=0;
            std::uint32_t declared=0;
            const auto found=locate_instance(payload,selector,id,declared,budget,selector.path.size()-1,base);
            if(found!=Status::Ok) return found;
            return write_collection_element(payload,id,index->index,input,budget);
        }
        std::uint64_t parent=0;
        std::size_t slot=0;
        const auto found=locate_member(payload,selector,parent,slot,budget,selector.path.size(),base);
        if(found!=Status::Ok) return found;
        return write_field(payload,*record_at(payload,parent),slot,input,budget);
    }

Status NativeData::charge_selector_copy(const ValueSelector& selector,OperationBudget& budget) noexcept {
        const auto max=(std::numeric_limits<std::size_t>::max)();
        const auto count=selector.path.size();
        if(count>max/sizeof(SelectorStep)) return Status::BudgetExceeded;
        auto status=budget.charge(count,count,count*sizeof(SelectorStep));
        if(status!=Status::Ok) return status;
        for(const auto& step:selector.path) if(const auto* key=std::get_if<MapKey>(&step)) {
            if(const auto* str=std::get_if<std::string>(&key->value))
                status=budget.charge(str->size(),str->size(),str->size());
            else if(const auto* wide=std::get_if<std::u16string>(&key->value)) {
                if(wide->size()>max/sizeof(char16_t)) return Status::BudgetExceeded;
                status=budget.charge(wide->size(),wide->size(),wide->size()*sizeof(char16_t));
            }
            if(status!=Status::Ok) return status;
        }
        return Status::Ok;
    }

bool NativeData::scalar_spec(const TypeSpec& spec) noexcept {
        return FixedScalarStorage::width(spec)!=0 || std::holds_alternative<StringSpec>(spec);
    }

Status NativeData::classify_write(const PayloadState& payload,const ValueSelector& selector,
                                 WriteIntentKind& kind,std::uint64_t& parent,OperationBudget& budget,
                                 std::size_t* resolved_slot) noexcept {
        const auto& path=selector.path;
        if(path.empty()) {
            if(!scalar_spec(payload.resolved_type.spec())) return Status::Unsupported;
            const auto debit=budget.charge(1,1,0);
            if(debit==Status::Ok) {kind=WriteIntentKind::Existing;parent=0;}
            return debit;
        }
        if(path.size()>budget.remaining().depth) return Status::BudgetExceeded;
        std::uint32_t declared=0;
        auto status=locate_instance(payload,selector,parent,declared,budget,path.size()-1);
        if(status!=Status::Ok) return status;
        const auto* record=record_at(payload,parent);
        if(std::holds_alternative<DiscriminatorSelector>(path.back())) {
            if(!record || !record->choice || !record->choice->selected) return Status::NotFound;
            kind=WriteIntentKind::UnionSelect;return budget.charge(1,1,0);
        }
        if(const auto* key=std::get_if<MapKey>(&path.back())) {
            if(!record || !record->map) return Status::Unsupported;
            if(!scalar_spec(node_spec(payload,record->map->value))) return Status::Unsupported;
            std::size_t entry=0;
            status=find_map_entry(payload,*record,*key,entry,budget);
            if(status==Status::Ok) {
                if(resolved_slot) *resolved_slot=entry;
                kind=WriteIntentKind::Existing;return Status::Ok;
            }
            if(status!=Status::NotFound) return status;
            const auto bound=payload.layout.state_->nodes[record->node].bound;
            const auto cap=bound?bound:(std::numeric_limits<std::uint32_t>::max)();
            if(record->aggregate.fields.size()/2>=cap) return Status::LimitExceeded;
            kind=WriteIntentKind::MapInsert;return Status::Ok;
        }
        if(const auto* index=std::get_if<IndexSelector>(&path.back())) {
            const auto* block=block_at(payload,parent);
            if(!block && !(record && record->text)) return Status::Unsupported;
            const auto count=block?block->size():record->text->size();
            if(index->index<count) {kind=WriteIntentKind::Existing;return budget.charge(1,1,0);}
            if(index->index!=count) return Status::NotFound;
            const auto node=record?record->node:payload.layout.state_->resolved_root;
            const auto& plan=payload.layout.state_->nodes[node];
            if(plan.kind!=Kind::Sequence) return Status::NotFound;
            const auto cap=plan.bound?plan.bound:(std::numeric_limits<std::uint32_t>::max)();
            if(index->index>=cap) return Status::LimitExceeded;
            kind=WriteIntentKind::Append;return budget.charge(1,1,0);
        }
        if(!record || record->block || record->elements || record->text || record->map || record->bits)
            return Status::Unsupported;
        const auto* member=std::get_if<MemberSelector>(&path.back());
        if(!member) return Status::Unsupported;
        std::size_t slot=0;
        status=find_slot(payload,*record,member->id,slot,budget);
        if(status!=Status::Ok) return status;
        if(record->choice && record->choice->active!=slot) return Status::NotFound;
        const auto& field=record->aggregate.fields[slot];
        if(!scalar_spec(field_spec(payload,field))) return Status::Unsupported;
        if(field.value) kind=WriteIntentKind::Existing;
        else if(record_slots(payload,*record)[slot].optional) kind=WriteIntentKind::OptionalCreate;
        else return Status::NotFound;
        if(resolved_slot) *resolved_slot=slot;
        return Status::Ok;
    }

Status NativeData::validate_intent(const StorageState& state,const PayloadState& payload,
                                  const WriteIntent& intent,OperationBudget& budget,std::size_t& slot) noexcept {
        if(intent.storage_id!=state.storage_id || intent.epoch!=state.revision) return Status::Precondition;
        WriteIntentKind kind{};std::uint64_t parent=0;
        const auto status=classify_write(payload,intent.selector,kind,parent,budget,&slot);
        if(status!=Status::Ok) return status;
        return kind==intent.kind && parent==intent.parent_instance_id?Status::Ok:Status::Precondition;
    }

Status NativeData::append_scalar(PayloadState& payload,std::uint64_t id,
                                const ValueInput& input,OperationBudget& budget) noexcept {
        if(auto* block=block_at(payload,id)) return block->append(input.kind,input.scalar,budget);
        auto* record=record_at(payload,id);
        if(!record || !record->text) return Status::Unsupported;
        const auto count=record->text->size();
        if(count==(std::numeric_limits<std::size_t>::max)()) return Status::LimitExceeded;
        return rebuild_text(payload,*record,count+1,[&](std::size_t i,auto& view)->Status {
            using Char=typename std::decay_t<decltype(view)>::value_type;
            if(i==count) return input_text(input,view);
            const auto& old=std::get<TextValues<Char>>(record->text->values);
            view={old[i].data(),old[i].size()};return Status::Ok;
        },budget);
    }

Status NativeData::apply_scalar_intent(PayloadState& payload,const WriteIntent& intent,
                                      const ValueInput& input,OperationBudget& budget,std::size_t slot) noexcept {
        const auto id=intent.parent_instance_id;
        switch(intent.kind) {
        case WriteIntentKind::Existing:
        case WriteIntentKind::OptionalCreate: {
            if(intent.selector.path.empty()) return write_value(payload,input,budget);
            const auto& last=intent.selector.path.back();
            if(const auto* index=std::get_if<IndexSelector>(&last))
                return write_collection_element(payload,id,index->index,input,budget);
            auto* record=record_at(payload,id);
            if(!record) return Status::Error;
            if(std::holds_alternative<MapKey>(last)) {
                auto& fields=record->aggregate.fields;
                if(slot>=fields.size()/2) return Status::Error;
                return write_field_value(payload,fields[2*slot+1],fields.get_allocator(),
                    input.kind,input.scalar,budget);
            }
            return write_field(payload,*record,slot,input,budget);
        }
        case WriteIntentKind::MapInsert:
            return write_map_value(payload,id,std::get<MapKey>(intent.selector.path.back()),input,budget,true,true);
        case WriteIntentKind::Append:return append_scalar(payload,id,input,budget);
        case WriteIntentKind::UnionSelect:return Status::Unsupported;
        }
        return Status::InvalidArgument;
    }

Status NativeData::read_scalar(const StorageState& state,ValueInput& out,
                              OperationBudget& budget) noexcept {
        const auto& payload=*state.payload;
        if (std::holds_alternative<TypedBlock>(payload.value) ||
            std::holds_alternative<InstanceRecord>(payload.value)) return Status::Unsupported;
        if (payload.kind==Kind::String8)
            return read_text<char>(std::get<Text8>(payload.value),payload.kind,out,budget);
        if (payload.kind==Kind::String16)
            return read_text<char16_t>(std::get<Text16>(payload.value),payload.kind,out,budget);
        const auto charged=budget.charge(1,1,FixedScalarStorage::width(payload.resolved_type.spec()));
        if (charged!=Status::Ok) return charged;
        ValueInput next{payload.kind,FixedScalarStorage::export_value(std::get<FixedScalarValue>(payload.value))};
        static_assert(std::is_nothrow_move_assignable_v<ValueInput>);
        out=std::move(next);
        return Status::Ok;
    }

std::optional<std::uint64_t> NativeData::next_storage_id() noexcept {
        static std::atomic<std::uint64_t> next{1};
        auto current=next.load(std::memory_order_relaxed);
        for (;;) {
            if (current==(std::numeric_limits<std::uint64_t>::max)()) return {};
            if (next.compare_exchange_weak(current,current+1,std::memory_order_relaxed))
                return current;
        }
    }

Status NativeData::init_block(PayloadState& payload,const PayloadState* source,
                             const SampleStorageAllocator<std::byte>& account,OperationBudget& budget,
                             bool defer_initial) {
        return init_block_value(payload,payload.layout.state_->resolved_root,
            source?std::get_if<TypedBlock>(&source->value):nullptr,account,budget,
            [&](const TypeRef& declared,const TypeRef& resolved,bool fixed,std::uint64_t limit,
                const SampleStorageAllocator<std::byte>& owner)->TypedBlock& {
                return payload.value.emplace<TypedBlock>(declared,resolved,fixed,limit,owner);
            },defer_initial);
    }

Status NativeData::init_child_block(PayloadState& payload,InstanceRecord& record,const TypedBlock* source,
                                   const SampleStorageAllocator<std::byte>& account,OperationBudget& budget,
                                   bool defer_initial) {
        return init_block_value(payload,record.node,source,account,budget,
            [&](const TypeRef& declared,const TypeRef& resolved,bool fixed,std::uint64_t limit,
                const SampleStorageAllocator<std::byte>& owner)->TypedBlock& {
                return record.block.emplace(declared,resolved,fixed,limit,owner);
            },defer_initial);
    }

Status NativeData::append_record(PayloadState& payload,std::uint32_t node,std::size_t depth,
                                std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                OperationBudget& budget,std::uint64_t& id,
                                std::uint64_t parent,bool alive) {
        auto& records=payload.children;
        if(alive && depth>budget.remaining().depth) return Status::BudgetExceeded;
        if(!limit || (alive && payload.live_children>=limit-1) ||
            payload.next_child==(std::numeric_limits<std::uint64_t>::max)())
            return Status::LimitExceeded;
        const auto charged=budget.charge(1,1,sizeof(InstanceRecord));
        if(charged!=Status::Ok) return charged;
        // Appending can already relocate records. Compact only at this boundary,
        // after reserving work and without allocating a second registry.
        if(records.size()==records.capacity() && records.size()>payload.live_children){
            const auto scan=budget.charge(records.size(),0,0);
            if(scan!=Status::Ok)return scan;
            static_assert(std::is_nothrow_move_constructible_v<InstanceRecord>);
            static_assert(std::is_nothrow_destructible_v<InstanceRecord>);
            std::size_t write=0;
            for(std::size_t read=0;read<records.size();++read){
                if(!records[read].alive)continue;
                if(write!=read){
                    auto* slot=std::addressof(records[write]);
                    slot->~InstanceRecord();
                    ::new(static_cast<void*>(slot)) InstanceRecord(std::move(records[read]));
                }
                ++write;
            }
            while(records.size()>write)records.pop_back();
        }
        if(records.size()>=records.max_size())return Status::LimitExceeded;
        if(records.size()==records.capacity()) {
            const auto cap=records.capacity();
            const auto max=records.max_size();
            const auto next=cap==0?std::size_t{1}:(cap>max-cap?max:cap*2);
            const auto target=next; // tombstone도 실제 할당량으로 제한된다.
            if(target>(std::numeric_limits<std::size_t>::max)()/sizeof(InstanceRecord))
                return Status::LimitExceeded;
            const auto bytes=target*sizeof(InstanceRecord);
            const auto debit=budget.charge(records.size(),0,bytes);
            if(debit!=Status::Ok) return debit;
            records.reserve(target);
        }
        static_assert(std::is_nothrow_move_constructible_v<InstanceRecord>);
        records.emplace_back(account,node,depth);
        records.back().parent_id=parent;
        records.back().alive=alive;
        if(alive) ++payload.live_children;
        id=payload.next_child++;
        records.back().identity=id;
        return Status::Ok;
    }

Status NativeData::grow_elements(PayloadState& payload,std::uint64_t id,std::uint64_t count,
                                std::uint32_t element,std::size_t limit,
                                const SampleStorageAllocator<std::byte>& account,OperationBudget& budget) {
        auto* record=record_at(payload,id);
        const auto old=record->elements->size();
        if(count<old || count>record->elements->max_size() ||
           !limit || payload.live_children>=limit || count-old>limit-1-payload.live_children)
            return Status::LimitExceeded;
        const auto n=static_cast<std::size_t>(count);
        if(n>(std::numeric_limits<std::size_t>::max)()/sizeof(std::uint64_t)) return Status::LimitExceeded;
        const auto debit=budget.charge(n,n-old,n*sizeof(std::uint64_t));
        if(debit!=Status::Ok) return debit;
        const auto depth=record->depth;
        if(n!=old && depth==(std::numeric_limits<std::size_t>::max)()) return Status::BudgetExceeded;
        record->elements->reserve(n);
        for(std::size_t i=old;i<n;++i) {
            std::uint64_t child=0;
            const auto status=append_record(payload,element,depth+1,limit,account,budget,child,id);
            if(status!=Status::Ok) return status;
            record_at(payload,id)->elements->push_back(child);
        }
        return Status::Ok;
    }

Status NativeData::grow_compound(PayloadState& payload,std::uint64_t id,std::uint64_t count,
                                std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                OperationBudget& budget,bool defer_initial) {
        const auto* record=record_at(payload,id);
        if(!record || !record->elements) return Status::Unsupported;
        const auto& node=payload.layout.state_->nodes[record->node];
        if(node.kind!=Kind::Sequence) return Status::Unsupported;
        const auto cap=node.bound?node.bound:(std::numeric_limits<std::uint32_t>::max)();
        if(count>cap || count>record->elements->max_size()) return Status::LimitExceeded;
        if(count<=record->elements->size()) return Status::InvalidArgument;
        std::uint32_t declared=0,element=0;bool compound=false;
        auto status=collection_shape(payload,record->node,declared,element,compound,budget);
        if(status!=Status::Ok) return status;
        if(!compound) return Status::Error;
        const auto first=payload.next_child;
        status=grow_elements(payload,id,count,element,limit,account,budget);
        if(status!=Status::Ok) return status;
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
    }

Status NativeData::build_record(PayloadState& payload,std::uint64_t id,std::size_t limit,
                               const SampleStorageAllocator<std::byte>& account,OperationBudget& budget,
                               bool defer_initial) {
        const auto& layout=*payload.layout.state_;
        const auto node=record_at(payload,id)->node;
        const auto depth=record_at(payload,id)->depth;
        const auto kind=layout.nodes[node].kind;
        if(kind==Kind::Bitset) {
            const auto extent=layout.nodes[node].bound;
            const auto bytes=extent/8+(extent%8!=0);
            if(bytes>(std::numeric_limits<std::size_t>::max)()) return Status::LimitExceeded;
            const auto count=static_cast<std::size_t>(bytes);
            const auto debit=budget.charge(count,count,count);
            if(debit!=Status::Ok) return debit;
            auto& bits=record_at(payload,id)->bits;
            bits.emplace(SampleStorageAllocator<std::uint8_t>(account));
            bits->resize(count,0);
            return Status::Ok;
        }
        if(kind==Kind::Map) {
            const auto& plan=layout.nodes[node];
            if(!plan.key || !plan.element) return Status::Error;
            auto key=*plan.key,value=*plan.element;
            for(auto* resolved:{&key,&value}) {
                while(layout.nodes[*resolved].related) {
                    const auto debit=budget.charge(1,0,0);
                    if(debit!=Status::Ok) return debit;
                    *resolved=*layout.nodes[*resolved].related;
                }
            }
            if(!map_key_kind(layout.nodes[key].kind)) return Status::Unsupported;
            const auto& spec=node_spec(payload,value);
            const auto vkind=layout.nodes[value].kind;
            if(!FixedScalarStorage::width(spec) && !std::holds_alternative<StringSpec>(spec) &&
               vkind!=Kind::Structure && vkind!=Kind::Array && vkind!=Kind::Sequence && vkind!=Kind::Map && vkind!=Kind::Union && vkind!=Kind::Bitset)
                return Status::Unsupported;
            record_at(payload,id)->map.emplace(InstanceRecord::MapShape{key,value});
            record_at(payload,id)->map_index.emplace(SampleStorageAllocator<std::size_t>(account));
            return Status::Ok;
        }
        if(kind==Kind::Array || kind==Kind::Sequence) {
            std::uint32_t declared=0,element=0;bool compound=false;
            const auto status=collection_shape(payload,node,declared,element,compound,budget);
            if(status!=Status::Ok) return status;
            if(!compound) return init_child_block(payload,*record_at(payload,id),nullptr,account,budget,defer_initial);
            const auto element_kind=layout.nodes[element].kind;
            if(element_kind==Kind::String8 || element_kind==Kind::String16) {
                auto* record=record_at(payload,id);
                record->text.emplace(declared,element,element_kind,account);
                return !defer_initial && kind==Kind::Array?
                    resize_text(payload,*record,layout.nodes[node].bound,budget,true):Status::Ok;
            }
            record_at(payload,id)->elements.emplace(SampleStorageAllocator<std::uint64_t>(account));
            // 배열은 모든 필수 원소를 생성, sequence는 빈 상태에서 시작.
            return kind==Kind::Array?grow_elements(payload,id,layout.nodes[node].bound,element,limit,account,budget):Status::Ok;
        }
        const auto& slots=layout.nodes[node].slots;
        using Field=AggregateValueSlots::Field;
        if(slots.size()>(std::numeric_limits<std::size_t>::max)()/sizeof(Field)) return Status::LimitExceeded;
        const auto charged=budget.charge(slots.size(),slots.size(),slots.size()*sizeof(Field));
        if(charged!=Status::Ok) return charged;
        record_at(payload,id)->aggregate.fields.reserve(slots.size());
        for(const auto& slot:slots) {
            auto child=slot.child;
            while(layout.nodes[child].related) {
                const auto debit=budget.charge(1,0,0);
                if(debit!=Status::Ok) return debit;
                child=*layout.nodes[child].related;
            }
            const auto& spec=layout.model.spec_at(layout.model_nodes[child]);
            const auto childKind=layout.nodes[child].kind;
            const bool compound=childKind==Kind::Structure || childKind==Kind::Array || childKind==Kind::Sequence || childKind==Kind::Map || childKind==Kind::Union || childKind==Kind::Bitset;
            if(layout.nodes[node].kind!=Kind::Union && !compound && !FixedScalarStorage::width(spec) &&
               !std::holds_alternative<StringSpec>(spec)) return Status::Unsupported;
            record_at(payload,id)->aggregate.fields.push_back({child,std::nullopt});
            if(layout.nodes[node].kind!=Kind::Union && compound && !slot.optional) {
                if(depth==(std::numeric_limits<std::size_t>::max)()) return Status::BudgetExceeded;
                std::uint64_t child_id=0;
                const auto status=append_record(payload,child,depth+1,limit,account,budget,child_id,id);
                if(status!=Status::Ok) return status;
                // append_record가 registry를 이동했을 수 있으므로 ID로 다시 접근한다.
                record_at(payload,id)->aggregate.fields.back().value.emplace(
                    std::in_place_type<ChildInstance>,ChildInstance{child_id});
            }
        }
        if(kind==Kind::Union) {
            const auto& plan=layout.nodes[node];
            if(!plan.discriminator) return Status::Error;
            const auto declared=*plan.discriminator;
            auto resolved=declared;
            while(layout.nodes[resolved].related) {
                const auto debit=budget.charge(1,0,0);
                if(debit!=Status::Ok) return debit;
                resolved=*layout.nodes[resolved].related;
            }
            record_at(payload,id)->choice.emplace(InstanceRecord::UnionShape{declared,resolved,FixedScalarValue{},std::nullopt,false,false});
            if(!defer_initial) return select_union_candidate(payload,id,nullptr,limit,account,budget,false,false);
        }
        return Status::Ok;
    }

Status NativeData::prepare_field_default(PayloadState& payload,const InstanceRecord& record,std::size_t i,
                                        AggregateValueSlots::Field& candidate,OperationBudget& budget,
                                        bool engage_optional) {
        const auto& layout=*payload.layout.state_;
        const auto& slots=record_slots(payload,record);
        const auto& fields=record.aggregate.fields;
        if(i>=slots.size() || i>=fields.size()) return Status::NotFound;
        const auto declared=layout.model.related(layout.model_nodes[slots[i].child]);
        MemberDefaultSelection selection{MemberDefaultKind::TypeDefault,declared.node(),nullptr};
        const auto metadata=layout.model.metadata();
        if(metadata && metadata->parts().defaults) {
            const auto before=budget.remaining().steps;auto remaining=before;
            try {
                if(engage_optional && slots[i].optional) {
                    if(std::holds_alternative<AliasSpec>(declared.spec()))
                        selection=metadata->parts().defaults->lookup_alias_with_budget(declared.node(),remaining);
                } else selection=metadata->parts().defaults->lookup_with_budget(layout.member_sites[record.node][i],remaining);
            } catch(const std::length_error&) {
                const auto debit=budget.charge(before-remaining,0,0);
                return debit==Status::Ok?Status::BudgetExceeded:debit;
            } catch(...) {
                const auto debit=budget.charge(before-remaining,0,0);if(debit!=Status::Ok) return debit;
                throw;
            }
            const auto debit=budget.charge(before-remaining,0,0);if(debit!=Status::Ok) return debit;
        }
        const auto& spec=field_spec(payload,candidate);const auto kind=binding_kind(spec);
        if(kind==Kind::String8)
            return default_field_text<char>(candidate,std::get<StringSpec>(spec),selection,fields.get_allocator(),budget);
        if(kind==Kind::String16)
            return default_field_text<char16_t>(candidate,std::get<StringSpec>(spec),selection,fields.get_allocator(),budget);
        FixedScalarValue value;
        const auto status=FixedScalarStorage::default_value(declared,spec,budget,value,&selection);
        if(status==Status::Ok) candidate.value.emplace(std::in_place_type<FixedScalarValue>,value);
        return status;
    }

Status NativeData::initialize_field_default(PayloadState& payload,InstanceRecord& record,std::size_t i,
                                            OperationBudget& budget,bool engage_optional) {
        if(i>=record.aggregate.fields.size()) return Status::NotFound;
        return prepare_field_default(payload,record,i,record.aggregate.fields[i],budget,engage_optional);
    }

Status NativeData::initialize_record_defaults(PayloadState& payload,InstanceRecord& record,
                                             OperationBudget& budget) {
        if(record.map || record.bits) return Status::Ok;
        if(record.choice && !record.choice->selected) return Status::Precondition;
        const auto& slots=record_slots(payload,record);
        auto& fields=record.aggregate.fields;
        for(std::size_t i=0;i<fields.size();++i) {
            if(fields[i].value || slots[i].optional || (record.choice && record.choice->active!=i)) continue;
            const auto status=initialize_field_default(payload,record,i,budget);
            if(status!=Status::Ok) return status;
        }
        return Status::Ok;
    }

Status NativeData::reserve_reclaim_work(const PayloadState& payload,std::size_t direct,
                                       OperationBudget& budget) noexcept {
        const auto scan=budget.charge(payload.children.size(),0,0);
        if(scan!=Status::Ok) return scan;
        const auto max=(std::numeric_limits<std::size_t>::max)();
        auto work=payload.children.size();
        const auto add=[&](std::size_t count) noexcept {
            if(count>max-work) return false;
            work+=count;return true;
        };
        // 후손 판정 뒤 연속된 미사용 꼬리를 제거할 작업도 변경 전에 예약한다.
        if(!add(direct) || !add(payload.children.size())) return Status::BudgetExceeded;
        const auto& records=payload.children;
        std::size_t lookup_limit=1;
        for(auto span=records.size();span;span/=2)++lookup_limit;
        std::size_t parent_steps=0;
        for(const auto& item:records) {
            if(!item.alive) continue;
            // retire 후에도 registry의 ID와 정렬은 유지된다. 간격이 있으면
            // reclaim_descendants의 parent 조회에 이진 탐색 비용이 든다.
            if(item.parent_id){
                std::size_t lookup=1;
                if(item.parent_id>1){
                    const auto slot=item.parent_id-2;
                    if(slot>=records.size() || records[static_cast<std::size_t>(slot)].identity!=item.parent_id)
                        lookup=lookup_limit;
                }
                if(lookup>max-parent_steps)return Status::BudgetExceeded;
                parent_steps+=lookup;
            }
            if(!add(item.aggregate.fields.size()) ||
               (item.block && !add(item.block->size())) ||
               (item.elements && !add(item.elements->size())) ||
               (item.text && !add(item.text->size())) ||
               (item.bits && !add(item.bits->size())) ||
               (item.map_index && !add(item.map_index->size()))) return Status::BudgetExceeded;
        }
        if(work==max || parent_steps>max-work-1)return Status::BudgetExceeded;
        return budget.charge(1+work+parent_steps,work,0);
    }

void NativeData::clear_record_storage(InstanceRecord& item) noexcept {
        item.block.reset();item.elements.reset();item.text.reset();item.map.reset();item.map_index.reset();item.choice.reset();item.bits.reset();
        typename AggregateValueSlots::Fields empty(item.aggregate.fields.get_allocator());
        item.aggregate.fields.swap(empty);
    }

void NativeData::retire_record(PayloadState& payload,InstanceRecord& item) noexcept {
        clear_record_storage(item);
        item.alive=false;--payload.live_children;
    }

void NativeData::reclaim_descendants(PayloadState& payload) noexcept {
        for(auto& item:payload.children)
            if(item.alive && item.parent_id && !record_at(payload,item.parent_id))
                retire_record(payload,item);
        // 살아 있는 record/field 참조를 이동하지 않는다. 중간 구멍은 append에서 압축한다.
        // vector의 용량은 다음 삽입에 재사용하며 논리 ID 발급선은 되감지 않는다.
        while(!payload.children.empty() && !payload.children.back().alive)
            payload.children.pop_back();
    }

Status NativeData::erase_optional_field(PayloadState& payload,std::uint64_t parent,std::size_t slot,
                                       OperationBudget& budget) noexcept {
        auto* record=record_at(payload,parent);
        if(!record || record->block || record->map || record->choice || slot>=record->aggregate.fields.size()) return Status::NotFound;
        if(!record_slots(payload,*record)[slot].optional) return Status::Precondition;
        auto& field=record->aggregate.fields[slot];
        if(!field.value) return Status::Ok;
        const auto* child=std::get_if<ChildInstance>(&*field.value);
        if(!child) {
            const auto debit=budget.charge(1,1,0);
            if(debit!=Status::Ok) return debit;
            field.value.reset();return Status::Ok;
        }
        const auto first=child->id;
        if(first<=parent || !record_at(payload,first)) return Status::Error;
        auto* removed=record_at(payload,first);
        if(removed->parent_id!=parent) return Status::Error;
        const auto debit=reserve_reclaim_work(payload,1,budget);
        if(debit!=Status::Ok) return debit;
        retire_record(payload,*removed);
        reclaim_descendants(payload);
        field.value.reset();
        return Status::Ok;
    }

Status NativeData::optional_slot(const PayloadState& payload,std::uint64_t base,const ValueSelector& path,
                                std::uint64_t& parent,std::size_t& slot,bool& present,
                                OperationBudget& budget) noexcept {
        const auto found=locate_member(payload,path,parent,slot,budget,path.path.size(),base);
        if(found!=Status::Ok) return found;
        const auto* record=record_at(payload,parent);
        if(!record || record->choice || record->bits) return Status::Unsupported;
        const auto& declaration=record_slots(payload,*record)[slot];
        if(!declaration.optional) return Status::Precondition;
        present=bool(record->aggregate.fields[slot].value);return Status::Ok;
    }

Status NativeData::ensure_optional_candidate(PayloadState& payload,std::uint64_t parent,std::size_t slot,
                                           std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                           OperationBudget& budget) noexcept {
        try {
            auto* record=record_at(payload,parent);
            if(!record || record->choice || record->map || record->bits || slot>=record->aggregate.fields.size())
                return Status::NotFound;
            if(!record_slots(payload,*record)[slot].optional) return Status::Precondition;
            if(record->aggregate.fields[slot].value) return Status::Ok;
            if(scalar_spec(field_spec(payload,record->aggregate.fields[slot])))
                return initialize_field_default(payload,*record,slot,budget,true);
            std::uint64_t child=0;
            return create_optional_child(payload,parent,slot,limit,account,budget,child);
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

Status NativeData::ensure_optional_instance(StorageState& control,std::uint64_t base,const ValueSelector& path,
                                           OperationBudget& budget) noexcept {
        std::uint64_t parent=0;std::size_t slot=0;bool present=false;
        const auto found=optional_slot(*control.payload,base,path,parent,slot,present,budget);
        if(found!=Status::Ok || present) return found;
        if(control.revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        auto* record=record_at(*control.payload,parent);
        if(scalar_spec(field_spec(*control.payload,record->aggregate.fields[slot]))) {
            const auto status=ensure_optional_candidate(*control.payload,parent,slot,control.limits.max_live_instances,control.account,budget);
            if(status==Status::Ok) ++control.revision;
            return status;
        }
        // create_optional_child는 신규 subtree가 완성된 후에만 부모 slot을 연결한다.
        AppendJournal journal(*control.payload);
        const auto status=ensure_optional_candidate(*control.payload,parent,slot,control.limits.max_live_instances,
                                                     control.account,budget);
        if(status!=Status::Ok) return status;
        journal.commit();++control.revision;return Status::Ok;
    }

Status NativeData::clear_field(PayloadState& payload,InstanceRecord& record,std::size_t slot,
                              OperationBudget& budget) {
        auto& field=record.aggregate.fields[slot];
        const auto& spec=field_spec(payload,field);
        if(const auto* enumeration=std::get_if<EnumSpec>(&spec)) {
            if(enumeration->literals.empty()) return Status::InsufficientInformation;
            return write_field(payload,record,slot,{Kind::Enum,std::int64_t{enumeration->literals.front().value}},budget);
        }
        return initialize_field_default(payload,record,slot,budget);
    }

Status NativeData::clear_root_scalar(PayloadState& payload,const SampleStorageAllocator<std::byte>& account,
                                    OperationBudget& budget) {
        if(payload.kind==Kind::String8) return init_text<char>(payload,nullptr,nullptr,account,budget);
        if(payload.kind==Kind::String16) return init_text<char16_t>(payload,nullptr,nullptr,account,budget);
        FixedScalarValue value;
        const auto status=FixedScalarStorage::clear_value(payload.layout.model_type(),payload.resolved_type.spec(),budget,value);
        if(status==Status::Ok) std::get<FixedScalarValue>(payload.value)=value;
        return status;
    }

Status NativeData::clear_text_element(PayloadState& payload,InstanceRecord& record,std::uint64_t index,
                                     OperationBudget& budget) {
        auto& text=*record.text;
        if(index>=text.size()) return Status::NotFound;
        return std::visit([&](auto& values)->Status {
            using Char=typename std::decay_t<decltype(values)>::value_type::value_type;
            std::basic_string_view<Char> view;
            const auto status=text_default(payload,text,view,budget);
            if(status!=Status::Ok) return status;
            return assign_text<Char>(values[static_cast<std::size_t>(index)],view,text_spec(payload,text),budget);
        },text.values);
    }

Status NativeData::clear_map(PayloadState& payload,std::uint64_t id,OperationBudget& budget) noexcept {
        auto* record=record_at(payload,id);
        if(!record || !record->map || !record->map_index) return Status::Unsupported;
        auto& fields=record->aggregate.fields;
        const auto debit=budget.charge(fields.size(),fields.size()/2,0);if(debit!=Status::Ok) return debit;
        bool compound=false;
        for(std::size_t i=1;i<fields.size();i+=2) {
            if(!fields[i].value) return Status::Error;
            if(const auto* child=std::get_if<ChildInstance>(&*fields[i].value)) {
                const auto* next=record_at(payload,child->id);
                if(!next || next->parent_id!=id) return Status::Error;
                compound=true;
            }
        }
        if(compound) {
            const auto work=reserve_reclaim_work(payload,fields.size()/2,budget);if(work!=Status::Ok) return work;
            for(std::size_t i=1;i<fields.size();i+=2)
                if(const auto* child=std::get_if<ChildInstance>(&*fields[i].value))
                    retire_record(payload,*record_at(payload,child->id));
            reclaim_descendants(payload);
        }
        fields.clear();record->map_index->clear();return Status::Ok;
    }

Status NativeData::clear_tree(PayloadState& payload,std::uint64_t first,bool root_nonkey,
                             std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                             OperationBudget& budget,bool declaration_defaults) {
        if(declaration_defaults && root_nonkey)return Status::InvalidArgument;
        struct Task {std::uint64_t id;bool preserve;bool root_nonkey;};
        std::vector<Task,SampleStorageAllocator<Task>> pending{SampleStorageAllocator<Task>(account)};
        const auto push=[&](Task task)->Status {
            if(pending.size()==pending.max_size()) return Status::LimitExceeded;
            const auto debit=budget.charge(1,1,sizeof(Task));if(debit!=Status::Ok) return debit;
            if(pending.size()==pending.capacity()) {
                const auto old=pending.capacity(),max=pending.max_size();
                const auto cap=old?(old>max-old?max:old*2):std::size_t{1};
                if(cap>(std::numeric_limits<std::size_t>::max)()/sizeof(Task)) return Status::LimitExceeded;
                const auto work=budget.charge(pending.size(),0,cap*sizeof(Task));if(work!=Status::Ok) return work;
                pending.reserve(cap);
            }
            pending.push_back(task);return Status::Ok;
        };
        auto status=push({first,false,root_nonkey});if(status!=Status::Ok) return status;
        for(std::size_t cursor=0;cursor<pending.size();++cursor) {
            const auto task=pending[cursor];
            auto* record=record_at(payload,task.id);
            if(auto* block=block_at(payload,task.id)) {
                if(!task.preserve) {status=block->reset_values(budget,declaration_defaults);if(status!=Status::Ok) return status;}
                continue;
            }
            if(!record) return Status::NotFound;
            if(record->depth>budget.remaining().depth) return Status::BudgetExceeded;
            const auto debit=budget.charge(1,1,0);if(debit!=Status::Ok) return debit;
            const auto& plan=payload.layout.state_->nodes[record->node];
            if(record->bits) {
                if(!task.preserve) {
                    status=budget.charge(record->bits->size(),0,record->bits->size());if(status!=Status::Ok) return status;
                    std::fill(record->bits->begin(),record->bits->end(),std::uint8_t{0});
                }
                continue;
            }
            if(record->map) {
                if(!task.preserve) {status=clear_map(payload,task.id,budget);if(status!=Status::Ok) return status;}
                continue;
            }
            if(record->text) {
                if(!task.preserve) {
                    if(plan.kind==Kind::Sequence) status=resize_text(payload,*record,0,budget);
                    else status=rebuild_text(payload,*record,record->text->size(),[&](std::size_t,auto& view) {
                        return text_default(payload,*record->text,view,budget);
                    },budget);
                    if(status!=Status::Ok) return status;
                }
                continue;
            }
            if(record->elements) {
                if(!task.preserve && plan.kind==Kind::Sequence) {
                    status=resize_elements(payload,task.id,0,limit,account,budget);if(status!=Status::Ok) return status;
                } else {
                    for(auto child:*record->elements) {status=push({child,task.preserve,false});if(status!=Status::Ok) return status;}
                }
                continue;
            }
            if(record->choice) {
                const auto& layout=*payload.layout.state_;
                const bool keyed=layout.model.arena()->union_discriminator_is_key(layout.model_nodes[record->node]);
                // key projection은 discriminator를 보존하고 branch 값은 clear한다.
                if(!task.preserve && !(task.root_nonkey && keyed)) {
                    status=select_union_candidate(payload,task.id,nullptr,limit,account,budget,false,true);
                    if(status!=Status::Ok) return status;
                    record=record_at(payload,task.id);
                }
                if(record->choice->active) {
                    const auto slot=*record->choice->active;
                    auto& field=record->aggregate.fields[slot];
                    if(!field.value) return Status::Error;
                    if(const auto* child=std::get_if<ChildInstance>(&*field.value))
                        status=push({child->id,false,false});
                    else status=declaration_defaults?initialize_field_default(payload,*record,slot,budget):
                        clear_field(payload,*record,slot,budget);
                    if(status!=Status::Ok) return status;
                }
                continue;
            }
            const auto& slots=record_slots(payload,*record);
            status=budget.charge(slots.size(),slots.size(),0);if(status!=Status::Ok) return status;
            bool keyed=false;
            for(const auto& slot:slots) keyed|=slot.key;
            // 선택된 keyless structure는 모든 직렬화 멤버가 key projection에 포함된다.
            // 비직렬화 멤버의 세부 projection은 후속 표준 검토에서 정교화한다.
            for(std::size_t i=0;i<slots.size();++i) {
                auto& field=record->aggregate.fields[i];
                const bool preserve=(task.preserve && (!keyed || slots[i].key)) ||
                    (task.root_nonkey && slots[i].key);
                if(slots[i].optional && !preserve) {
                    status=erase_optional_field(payload,task.id,i,budget);if(status!=Status::Ok) return status;
                    continue;
                }
                if(!field.value) {if(slots[i].optional) continue;return Status::Error;}
                if(const auto* child=std::get_if<ChildInstance>(&*field.value))
                    status=push({child->id,preserve,false});
                else if(!preserve) status=declaration_defaults?initialize_field_default(payload,*record,i,budget):
                    clear_field(payload,*record,i,budget);
                else status=Status::Ok;
                if(status!=Status::Ok) return status;
            }
        }
        return Status::Ok;
    }

Status NativeData::clear_candidate(PayloadState& payload,std::uint64_t base,ClearMode mode,const ValueSelector& selector,
                                  std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                  OperationBudget& budget,
                                  const std::pair<std::uint64_t,std::size_t>* resolved_member) noexcept {
        try {
            if(mode!=ClearMode::Value && mode!=ClearMode::All && mode!=ClearMode::NonKey) return Status::InvalidArgument;
            if(mode!=ClearMode::Value && !selector.path.empty()) return Status::InvalidArgument;
            if(selector.path.empty()) {
                if(base==1 && !record_at(payload,1) && !block_at(payload,1))
                    return clear_root_scalar(payload,account,budget);
                return clear_tree(payload,base,mode==ClearMode::NonKey,limit,account,budget);
            }
            if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
            std::uint64_t id=0;
            if(resolved_member)id=resolved_member->first;
            else {
                std::uint32_t declared=0;
                const auto found=locate_instance(payload,selector,id,declared,budget,selector.path.size()-1,base);
                if(found!=Status::Ok) return found;
            }
            auto* record=record_at(payload,id);
            const auto& last=selector.path.back();
            if(std::holds_alternative<DiscriminatorSelector>(last))
                return select_union_candidate(payload,id,nullptr,limit,account,budget,false,true);
            if(const auto* index=std::get_if<IndexSelector>(&last)) {
                // XTypes 1.3 §7.5.2.11.3: 가변 길이 collection은 제거한다.
                // fixed array는 이전처럼 해당 값만 기본값으로 복원한다.
                if(auto* block=block_at(payload,id))
                    return block->fixed_?block->clear_element(index->index,budget):block->erase_element(index->index,budget);
                if(record && payload.layout.state_->nodes[record->node].kind==Kind::Sequence){
                    const auto count=collection_size(payload,id);
                    if(!count || index->index>=*count)return Status::NotFound;
                    const auto offset=static_cast<std::size_t>(index->index);
                    const auto work=budget.charge(*count-offset,0,0);if(work!=Status::Ok)return work;
                    if(record->text){
                        std::visit([&](auto& values){
                            using Diff=typename std::decay_t<decltype(values)>::difference_type;
                            values.erase(values.begin()+static_cast<Diff>(offset));
                        },record->text->values);
                        return Status::Ok;
                    }
                    if(!record->elements)return Status::Error;
                    auto* removed=record_at(payload,(*record->elements)[offset]);
                    if(!removed || removed->parent_id!=id)return Status::Error;
                    const auto reclaim=reserve_reclaim_work(payload,1,budget);if(reclaim!=Status::Ok)return reclaim;
                    auto& elements=*record->elements;
                    elements.erase(elements.begin()+static_cast<InstanceRecord::Elements::difference_type>(offset));
                    retire_record(payload,*removed);reclaim_descendants(payload);
                    return Status::Ok;
                }
                if(record && record->text) return clear_text_element(payload,*record,index->index,budget);
                std::uint64_t child=0;
                const auto status=lookup_collection_child(payload,id,index->index,child,budget);
                return status==Status::Ok?clear_tree(payload,child,false,limit,account,budget):status;
            }
            if(const auto* key=std::get_if<MapKey>(&last))
                return erase_map_candidate(payload,id,*key,budget);
            const auto* member=std::get_if<MemberSelector>(&last);
            if(!member || !record || record->map || record->bits || record->elements || record->block || record->text)
                return Status::Unsupported;
            std::size_t slot=0;
            if(resolved_member)slot=resolved_member->second;
            else {
                const auto status=find_slot(payload,*record,member->id,slot,budget);
                if(status!=Status::Ok) return status;
            }
            if(record->choice && record->choice->active!=slot) return Status::NotFound;
            if(record_slots(payload,*record)[slot].optional) return erase_optional_field(payload,id,slot,budget);
            auto& field=record->aggregate.fields[slot];
            if(!field.value) return Status::NotFound;
            if(const auto* child=std::get_if<ChildInstance>(&*field.value))
                return clear_tree(payload,child->id,false,limit,account,budget);
            return clear_field(payload,*record,slot,budget);
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

Status NativeData::clear_instance(StorageState& control,std::uint64_t base,ClearMode mode,const ValueSelector& selector,
                                 OperationBudget& budget) noexcept {
        if(control.revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        if(mode!=ClearMode::Value && mode!=ClearMode::All && mode!=ClearMode::NonKey) return Status::InvalidArgument;
        if(mode!=ClearMode::Value && !selector.path.empty()) return Status::InvalidArgument;
        // root 단순 값은 기존 공통 clear의 지역 후보만 사용한다.
        // 표본 전체 clone 없이 scalar/default 또는 동일 owner 문자열 후보를 발행하며
        // 실패 시 값·revision을 유지한다. 복합 값은 기존 원자적 전체 후보 경로를 유지한다.
        auto& payload=*control.payload;
        if(base==1 && selector.path.empty() && !record_at(payload,1) && !block_at(payload,1)) {
            try {
                const auto status=clear_root_scalar(payload,control.account,budget);
                if(status==Status::Ok) ++control.revision;
                return status;
            } catch(const std::length_error&) {return Status::LimitExceeded;}
              catch(const std::bad_alloc&) {return Status::NoMemory;}
              catch(...) {return Status::Error;}
        }
        // 복제 후보에도 instance ID와 슬롯 순서가 보존된다. 경로 비용은 한 번만 차감한다.
        std::pair<std::uint64_t,std::size_t> resolved{base,0};
        const decltype(resolved)* cached=nullptr;
        if(mode==ClearMode::Value && !selector.path.empty() &&
           std::holds_alternative<MemberSelector>(selector.path.back())){
            if(selector.path.size()>budget.remaining().depth)return Status::BudgetExceeded;
            std::uint32_t declared=0;
            const auto located=locate_instance(payload,selector,resolved.first,declared,budget,selector.path.size()-1,base);
            if(located!=Status::Ok)return located;
            auto* record=record_at(payload,resolved.first);
            if(record && !record->map && !record->bits && !record->elements && !record->block && !record->text){
                auto& slot=resolved.second;
                const auto found=find_slot(payload,*record,std::get<MemberSelector>(selector.path.back()).id,slot,budget);
                if(found!=Status::Ok)return found;
                cached=&resolved;
                auto& field=record->aggregate.fields[slot];
                const auto& spec=field_spec(payload,field);
                if(payload.layout.state_->nodes[record->node].kind==Kind::Structure && scalar_spec(spec)){
                    try {
                        AggregateValueSlots::Field next{field.resolved_node,std::nullopt};
                        auto st=budget.charge(1,1,sizeof(next));if(st!=Status::Ok)return st;
                        if(!record_slots(payload,*record)[slot].optional){
                            if(const auto* enumeration=std::get_if<EnumSpec>(&spec)){
                                if(enumeration->literals.empty())return Status::InsufficientInformation;
                                st=write_field_value(payload,next,record->aggregate.fields.get_allocator(),
                                    Kind::Enum,std::int64_t{enumeration->literals.front().value},budget);
                            }else st=prepare_field_default(payload,*record,slot,next,budget,false);
                            if(st!=Status::Ok)return st;
                        }
                        static_assert(std::is_nothrow_move_constructible_v<FieldValue>);
                        if(next.value)field.value.emplace(std::move(*next.value));
                        else field.value.reset();
                        ++control.revision;
                        return Status::Ok;
                    } catch(const std::length_error&){return Status::LimitExceeded;}
                      catch(const std::bad_alloc&){return Status::NoMemory;}
                      catch(...){return Status::Error;}
                }
            }
        }
        std::shared_ptr<PayloadState> candidate;
        auto status=prepare_payload_candidate(control,budget,candidate);if(status!=Status::Ok) return status;
        status=clear_candidate(*candidate,base,mode,selector,control.limits.max_live_instances,control.account,budget,cached);
        if(status!=Status::Ok) return status;
        control.payload.swap(candidate);++control.revision;return Status::Ok;
    }

Status NativeData::create_optional_child(PayloadState& payload,std::uint64_t parent,std::size_t slot,
                                       std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                       OperationBudget& budget,std::uint64_t& out,bool defer_initial) noexcept {
        try {
            auto* record=record_at(payload,parent);
            if(!record || record->block || record->map || slot>=record->aggregate.fields.size()) return Status::NotFound;
            if(!record_slots(payload,*record)[slot].optional || record->aggregate.fields[slot].value)
                return Status::Precondition;
            const auto node=record->aggregate.fields[slot].resolved_node;
            const auto kind=payload.layout.state_->nodes[node].kind;
            if(kind!=Kind::Structure && kind!=Kind::Array && kind!=Kind::Sequence && kind!=Kind::Map && kind!=Kind::Union && kind!=Kind::Bitset) return Status::Unsupported;
            const auto depth=record->depth;
            if(depth==(std::numeric_limits<std::size_t>::max)()) return Status::BudgetExceeded;
            std::uint64_t first=0;
            auto status=append_record(payload,node,depth+1,limit,account,budget,first,parent);
            if(status!=Status::Ok) return status;
            // append 이후 부모의 참조를 다시 구한다.
            for(auto id=first;id<payload.next_child;++id) {
                status=build_record(payload,id,limit,account,budget,defer_initial);
                if(status!=Status::Ok) return status;
            }
            if(!defer_initial) {
                for(auto id=first;id<payload.next_child;++id) {
                    status=initialize_record_defaults(payload,*record_at(payload,id),budget);
                    if(status!=Status::Ok) return status;
                }
            }
            record_at(payload,parent)->aggregate.fields[slot].value.emplace(
                std::in_place_type<ChildInstance>,ChildInstance{first});
            out=first;
            return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::invalid_argument&) {return Status::InvalidArgument;}
          catch(...) {return Status::Error;}
    }

Status NativeData::remap_layout_node(const PayloadState& target,const PayloadState* source,
                                    std::uint32_t input,std::uint32_t& out,OperationBudget& budget) noexcept {
        if(!source || source->layout.state_==target.layout.state_) {out=input;return Status::Ok;}
        const auto& old=*source->layout.state_;const auto& next=*target.layout.state_;
        if(input>=old.model_nodes.size() || old.model.arena()!=next.model.arena() ||
           old.model.metadata()!=next.model.metadata()) return Status::InvalidArgument;
        return target.layout.find_model_node(old.model_nodes[input],out,budget);
    }

Status NativeData::clone_record(PayloadState& payload,InstanceRecord& record,
                               const InstanceRecord& source,OperationBudget& budget,
                               const PayloadState* origin) {
        record.map=source.map;record.choice=source.choice;
        if(record.map) {
            auto status=remap_layout_node(payload,origin,source.map->key,record.map->key,budget);
            if(status!=Status::Ok) return status;
            status=remap_layout_node(payload,origin,source.map->value,record.map->value,budget);
            if(status!=Status::Ok) return status;
        }
        if(record.choice) {
            auto status=remap_layout_node(payload,origin,source.choice->declared,record.choice->declared,budget);
            if(status!=Status::Ok) return status;
            status=remap_layout_node(payload,origin,source.choice->resolved,record.choice->resolved,budget);
            if(status!=Status::Ok) return status;
        }
        if(source.map_index) {
            const auto size=source.map_index->size();
            if(size>(std::numeric_limits<std::size_t>::max)()/sizeof(std::size_t)) return Status::LimitExceeded;
            const auto debit=budget.charge(size,size,size*sizeof(std::size_t));if(debit!=Status::Ok) return debit;
            record.map_index.emplace(SampleStorageAllocator<std::size_t>(record.aggregate.fields.get_allocator()));
            record.map_index->assign(source.map_index->begin(),source.map_index->end());
        }
        if(source.bits) {
            const auto count=source.bits->size();
            const auto debit=budget.charge(count,count,count);
            if(debit!=Status::Ok) return debit;
            record.bits.emplace(SampleStorageAllocator<std::uint8_t>(record.aggregate.fields.get_allocator()));
            record.bits->assign(source.bits->begin(),source.bits->end());
            return Status::Ok;
        }
        if(source.block) {
            const SampleStorageAllocator<std::byte> account(record.aggregate.fields.get_allocator());
            return init_child_block(payload,record,&*source.block,account,budget);
        }
        if(source.text) {
            const auto& old=*source.text;
            std::uint32_t declared=0,resolved=0;
            auto status=remap_layout_node(payload,origin,old.declared,declared,budget);
            if(status!=Status::Ok) return status;
            status=remap_layout_node(payload,origin,old.resolved,resolved,budget);
            if(status!=Status::Ok) return status;
            record.text.emplace(declared,resolved,payload.layout.state_->nodes[resolved].kind,
                SampleStorageAllocator<std::byte>(record.aggregate.fields.get_allocator()));
            return rebuild_text(payload,record,old.size(),[&](std::size_t i,auto& view)->Status {
                using Char=typename std::decay_t<decltype(view)>::value_type;
                const auto& v=std::get<TextValues<Char>>(old.values);
                view={v[i].data(),v[i].size()};return Status::Ok;
            },budget,!origin || origin->layout.identity()==payload.layout.identity());
        }
        if(source.elements) {
            const auto count=source.elements->size();
            if(count>(std::numeric_limits<std::size_t>::max)()/sizeof(std::uint64_t)) return Status::LimitExceeded;
            const auto debit=budget.charge(count,count,count*sizeof(std::uint64_t));
            if(debit!=Status::Ok) return debit;
            record.elements.emplace(SampleStorageAllocator<std::uint64_t>(record.aggregate.fields.get_allocator()));
            record.elements->assign(source.elements->begin(),source.elements->end());
            return Status::Ok;
        }
        auto& fields=record.aggregate.fields;
        const auto count=source.aggregate.fields.size();
        using Field=AggregateValueSlots::Field;
        if(count>(std::numeric_limits<std::size_t>::max)()/sizeof(Field)) return Status::LimitExceeded;
        const auto debit=budget.charge(count,count,count*sizeof(Field));
        if(debit!=Status::Ok) return debit;
        fields.reserve(count);
        for(const auto& item:source.aggregate.fields) {
            std::uint32_t resolved=0;
            const auto mapped=remap_layout_node(payload,origin,item.resolved_node,resolved,budget);
            if(mapped!=Status::Ok) return mapped;
            if(record.map && origin && fields.size()%2==0 && payload.next_map_id==native_self_id)
                return Status::LimitExceeded;
            fields.push_back({resolved,std::nullopt});
            auto& field=fields.back();
            if(record.map && fields.size()%2==1)
                field.map_id=origin?payload.next_map_id++:item.map_id;
            if(!item.value) continue;
            const auto& spec=field_spec(payload,field);
            Status status=Status::Ok;
            if(const auto* narrow=std::get_if<Text8>(&*item.value))
                status=write_field_text<char>(field,{narrow->data(),narrow->size()},
                    std::get<StringSpec>(spec),fields.get_allocator(),budget,
                    !origin || origin->layout.identity()==payload.layout.identity());
            else if(const auto* wide=std::get_if<Text16>(&*item.value))
                status=write_field_text<char16_t>(field,{wide->data(),wide->size()},
                    std::get<StringSpec>(spec),fields.get_allocator(),budget,
                    !origin || origin->layout.identity()==payload.layout.identity());
            else if(const auto* child=std::get_if<ChildInstance>(&*item.value))
                field.value.emplace(std::in_place_type<ChildInstance>,*child);
            else field.value.emplace(std::in_place_type<FixedScalarValue>,std::get<FixedScalarValue>(*item.value));
            if(status!=Status::Ok) return status;
        }
        return Status::Ok;
    }

Status NativeData::reset_copy_target(PayloadState& target,std::uint64_t id,OperationBudget& budget) noexcept {
        auto* record=record_at(target,id);
        if(!record) return Status::NotFound;
        const auto debit=reserve_reclaim_work(target,0,budget);if(debit!=Status::Ok) return debit;
        for(auto& item:target.children)
            if(item.alive && item.parent_id==id) retire_record(target,item);
        reclaim_descendants(target);
        record=record_at(target,id);
        clear_record_storage(*record);return Status::Ok;
    }

Status NativeData::copy_record_tree(PayloadState& target,std::uint64_t target_id,
                                   const PayloadState& source,std::uint64_t source_id,
                                   std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                   OperationBudget& budget) {
        using Pair=std::pair<std::uint64_t,std::uint64_t>;
        std::vector<Pair,SampleStorageAllocator<Pair>> work{SampleStorageAllocator<Pair>(account)};
        const auto enqueue=[&](Pair item)->Status {
            const auto debit=budget.charge(1,1,sizeof(Pair));if(debit!=Status::Ok) return debit;
            if(work.size()==work.capacity()) {
                const auto old=work.capacity(),max=work.max_size();
                if(old==max) return Status::LimitExceeded;
                const auto next=old?(old>max-old?max:old*2):std::size_t{1};
                if(next>(std::numeric_limits<std::size_t>::max)()/sizeof(Pair)) return Status::LimitExceeded;
                const auto charged=budget.charge(work.size(),0,next*sizeof(Pair));if(charged!=Status::Ok) return charged;
                work.reserve(next);
            }
            work.push_back(item);return Status::Ok;
        };
        auto status=enqueue({source_id,target_id});if(status!=Status::Ok) return status;
        for(std::size_t cursor=0;cursor<work.size();++cursor) {
            // C++17 람다에서 사용할 두 ID를 복사해 enqueue()의 work 재할당에도 보존한다.
            const auto old_id=work[cursor].first;
            const auto new_id=work[cursor].second;
            auto* record=record_at(target,new_id);
            if(!record) return Status::Error;
            if(record->depth>budget.remaining().depth) return Status::BudgetExceeded;
            if(const auto* block=block_at(source,old_id)) {
                status=init_child_block(target,*record,block,account,budget);
                if(status!=Status::Ok) return status;
                continue;
            }
            const auto* old=record_at(source,old_id);
            if(!old) return Status::Error;
            std::uint32_t mapped=0;
            status=remap_layout_node(target,&source,old->node,mapped,budget);
            if(status!=Status::Ok || mapped!=record->node) return status==Status::Ok?Status::InvalidArgument:status;
            status=clone_record(target,*record,*old,budget,&source);
            if(status!=Status::Ok) return status;
            const auto depth=record->depth;
            const auto add_child=[&](std::uint64_t child,std::uint64_t& out)->Status {
                const auto* original=record_at(source,child);
                if(!original || original->parent_id!=old_id || child<=old_id) return Status::Error;
                if(depth==(std::numeric_limits<std::size_t>::max)()) return Status::BudgetExceeded;
                std::uint32_t node=0;
                auto s=remap_layout_node(target,&source,original->node,node,budget);if(s!=Status::Ok) return s;
                s=append_record(target,node,depth+1,limit,account,budget,out,new_id);if(s!=Status::Ok) return s;
                return enqueue({child,out});
            };
            if(old->elements) {
                for(std::size_t i=0;i<old->elements->size();++i) {
                    std::uint64_t id=0;status=add_child((*old->elements)[i],id);if(status!=Status::Ok) return status;
                    (*record_at(target,new_id)->elements)[i]=id;
                }
            } else {
                for(std::size_t i=0;i<old->aggregate.fields.size();++i) {
                    const auto& field=old->aggregate.fields[i];
                    if(!field.value) continue;
                    if(const auto* child=std::get_if<ChildInstance>(&*field.value)) {
                        std::uint64_t id=0;status=add_child(child->id,id);if(status!=Status::Ok) return status;
                        std::get<ChildInstance>(*record_at(target,new_id)->aggregate.fields[i].value).id=id;
                    }
                }
            }
        }
        return Status::Ok;
    }

Status NativeData::copy_new_root(const PayloadState& source,std::uint64_t source_id,const TypeRef& declared,
                                DataAccessLimits limits,OperationBudget& budget,NativeData& out) noexcept {
        if(live(out.state_) && !available(out.state_)) return Status::Precondition;
        if(!limits.max_live_instances) return Status::LimitExceeded;
        try {
            ValueLayout layout;
            auto status=ValueLayout::compile(declared,budget,layout);if(status!=Status::Ok) return status;
            const auto node=layout.state_->resolved_root;
            auto resolved=declared.related(layout.state_->model_nodes[node]);
            const auto kind=binding_kind(resolved.spec());
            const auto debit=budget.charge(2,0,sizeof(PayloadState)+sizeof(StorageState));if(debit!=Status::Ok) return debit;
            const SampleStorageAllocator<std::byte> account(limits.max_storage_bytes);
            auto payload=std::allocate_shared<PayloadState>(SampleStorageAllocator<PayloadState>(account),layout,resolved,kind,account);
            if(const auto* block=block_at(source,source_id)) {
                status=init_block_value(*payload,node,block,account,budget,
                    [&](const TypeRef& element,const TypeRef& resolved_element,bool fixed,std::uint64_t bound,
                        const SampleStorageAllocator<std::byte>& owner)->TypedBlock& {
                        return payload->value.emplace<TypedBlock>(element,resolved_element,fixed,bound,owner);
                    });
            } else {
                if(!record_at(source,source_id)) return Status::Unsupported;
                payload->value.emplace<InstanceRecord>(account,node,1);
                status=copy_record_tree(*payload,1,source,source_id,limits.max_live_instances,account,budget);
            }
            if(status!=Status::Ok) return status;
            auto control=std::allocate_shared<StorageState>(SampleStorageAllocator<StorageState>(account),limits,account,std::move(payload));
            const auto id=next_storage_id();if(!id) return Status::LimitExceeded;
            control->storage_id=*id;NativeData next;next.state_=std::move(control);out=std::move(next);return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::invalid_argument&) {return Status::InvalidArgument;}
          catch(...) {return Status::Error;}
    }

Status NativeData::read_complex(const StorageState& control,std::uint64_t base,const TypeRef& base_type,
                               const ValueSelector& selector,OperationBudget& budget,NativeData& out) noexcept {
        try {
            std::uint64_t id=base;std::uint32_t node=0;TypeRef type=base_type;
            if(!selector.path.empty()) {
                const auto status=locate_compound(*control.payload,base,selector,id,node,budget);
                if(status!=Status::Ok) return status;
                type=declared_type(*control.payload,node);
            }
            if(!record_at(*control.payload,id) && !block_at(*control.payload,id)) return Status::Unsupported;
            return copy_new_root(*control.payload,id,type,control.limits,budget,out);
        } catch(...) {return Status::Error;}
    }

Status NativeData::reserve_root_release(const PayloadState& old,OperationBudget& budget) noexcept {
        const auto* root=record_at(old,1);if(!root)return Status::Error;
        // 기존 공개 payload 소멸 작업을 사전 차감한다. 동적 값 복사는 하지 않는다.
        const auto max=(std::numeric_limits<std::size_t>::max)();
        std::size_t direct=root->aggregate.fields.size();
        const auto add=[&](std::size_t count) noexcept {
            if(count>max-direct) return false;
            direct+=count;return true;
        };
        if((root->elements && !add(root->elements->size())) ||
           (root->text && !add(root->text->size())) ||
           (root->bits && !add(root->bits->size())) ||
           (root->map_index && !add(root->map_index->size()))) return Status::BudgetExceeded;
        return reserve_reclaim_work(old,direct,budget);
    }

Status NativeData::replace_root_record(StorageState& control,const PayloadState& source,
                                      OperationBudget& budget) {
        const auto& old=*control.payload;
        const auto* root=record_at(old,1);
        if(!root || !record_at(source,1)) return Status::InvalidArgument;
        if(!budget.remaining().depth) return Status::BudgetExceeded;
        const auto limit=control.limits.max_live_instances;
        if(!limit || source.live_children>=limit) return Status::LimitExceeded;
        const auto max=(std::numeric_limits<std::size_t>::max)();
        auto status=reserve_root_release(old,budget);if(status!=Status::Ok)return status;
        status=budget.charge(1,0,sizeof(PayloadState));
        if(status!=Status::Ok) return status;
        const auto& account=control.account;
        auto next=std::allocate_shared<PayloadState>(SampleStorageAllocator<PayloadState>(account),
            old.layout,old.resolved_type,old.kind,account);
        next->value.emplace<InstanceRecord>(account,root->node,1);
        next->next_child=old.next_child;
        next->next_map_id=old.next_map_id;
        const auto count=source.live_children;
        if(count>next->children.max_size() || count>max/sizeof(InstanceRecord))
            return Status::LimitExceeded;
        status=budget.charge(0,0,count*sizeof(InstanceRecord));
        if(status!=Status::Ok) return status;
        if(count) next->children.reserve(count);
        status=copy_record_tree(*next,1,source,1,limit,account,budget);
        if(status!=Status::Ok) return status;
        control.payload.swap(next);
        ++control.revision;
        return Status::Ok;
    }

Status NativeData::write_complex(StorageState& control,std::uint64_t base,const TypeRef& base_type,
                                const ValueSelector& selector,const StorageState& from,OperationBudget& budget) noexcept {
        try {
            if(control.revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
            const auto& source=*from.payload;
            if(!record_at(source,1) && !block_at(source,1)) return Status::Unsupported;
            std::uint64_t id=base,parent=0;std::uint32_t node=0;
            std::size_t slot=0;bool absent=false;
            TypeRef target_type=base_type;
            if(!selector.path.empty()) {
                auto status=locate_compound(*control.payload,base,selector,id,node,budget);
                if(status==Status::NotFound && std::holds_alternative<MemberSelector>(selector.path.back())) {
                    bool present=false;
                    status=optional_slot(*control.payload,base,selector,parent,slot,present,budget);
                    if(status!=Status::Ok) return status;
                    if(present) return Status::NotFound;
                    const auto* record=record_at(*control.payload,parent);
                    node=record_slots(*control.payload,*record)[slot].child;absent=true;
                } else if(status!=Status::Ok) return status;
                target_type=declared_type(*control.payload,node);
            }
            if(!target_type.same_snapshot(source.layout.model_type())) return Status::InvalidArgument;
            // root primitive block 전체 교체는 기존 payload를 복제할 이유가 없다.
            // 동일 owner에 새 block만 완성하고 noexcept move로 한 번 발행한다.
            if(id==1) {
                auto* old=std::get_if<TypedBlock>(&control.payload->value);
                if(old) {
                    const auto* input=std::get_if<TypedBlock>(&source.value);
                    if(!input) return Status::InvalidArgument;
                    TypedBlock replacement(old->declared_,old->resolved_,old->fixed_,old->limit_,control.account);
                    const auto copied=replacement.clone_from(*input,budget);
                    if(copied!=Status::Ok) return copied;
                    static_assert(std::is_nothrow_move_constructible_v<TypedBlock>);
                    control.payload->value.emplace<TypedBlock>(std::move(replacement));
                    ++control.revision;return Status::Ok;
                }
            }
            // 부재 optional 해소는 id가 아직 root일 수 있으므로 반드시 빈 root selector로 제한.
            // loan/subtree 교체는 기존 후보에서 다른 형제와 ID를 유지해야 한다.
            if(base==1 && selector.path.empty() && !absent && record_at(*control.payload,1))
                return replace_root_record(control,source,budget);
            std::shared_ptr<PayloadState> candidate;
            auto status=prepare_payload_candidate(control,budget,candidate);if(status!=Status::Ok) return status;
            if(absent) {
                auto* record=record_at(*candidate,parent);
                const auto resolved=record->aggregate.fields[slot].resolved_node;
                const auto depth=record->depth;
                if(depth==(std::numeric_limits<std::size_t>::max)()) return Status::BudgetExceeded;
                status=append_record(*candidate,resolved,depth+1,control.limits.max_live_instances,control.account,budget,id,parent);
                if(status!=Status::Ok) return status;
                record_at(*candidate,parent)->aggregate.fields[slot].value.emplace(std::in_place_type<ChildInstance>,ChildInstance{id});
            }
            if(!absent) {status=reset_copy_target(*candidate,id,budget);if(status!=Status::Ok) return status;}
            status=copy_record_tree(*candidate,id,source,1,control.limits.max_live_instances,control.account,budget);
            if(status!=Status::Ok) return status;
            control.payload.swap(candidate);++control.revision;return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::invalid_argument&) {return Status::InvalidArgument;}
          catch(...) {return Status::Error;}
    }

Status NativeData::expand_initial_prefixes(PayloadState& payload,const InitialValues& initial,
                                          std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                          OperationBudget& budget) {
        using Entry=const InitialValue*;
        std::size_t count=0;
        for(const auto& item:initial) {
            const auto& path=item.selector.path;
            if(path.empty()) return Status::Unsupported;
            if(path.size()>budget.remaining().depth) return Status::BudgetExceeded;
            const auto debit=budget.charge(path.size(),path.size(),0);
            if(debit!=Status::Ok) return debit;
            for(std::size_t i=0;i<path.size();++i) {
                const auto& step=path[i];
                if(!std::holds_alternative<IndexSelector>(step) && !std::holds_alternative<MemberSelector>(step) &&
                   !std::holds_alternative<MapKey>(step) &&
                   !(i+1==path.size() && std::holds_alternative<DiscriminatorSelector>(step))) return Status::Unsupported;
            }
            ++count;
        }
        if(!count) return Status::Ok;
        const auto max=(std::numeric_limits<std::size_t>::max)();
        if(count>max/sizeof(Entry)) return Status::BudgetExceeded;
        const auto debit=budget.charge(initial.size(),count,count*sizeof(Entry));
        if(debit!=Status::Ok) return debit;
        std::vector<Entry,SampleStorageAllocator<Entry>> paths{SampleStorageAllocator<Entry>(account)};
        paths.reserve(count);
        for(const auto& item:initial) {
            const auto& path=item.selector.path;
            const auto scan=budget.charge(path.size(),0,0);
            if(scan!=Status::Ok) return scan;
            paths.push_back(&item);
        }
        // 엄격 약순서: selector 종류, MemberId 오름차순, Index 내림차순, 짧은 prefix 먼저.
        try {
            std::sort(paths.begin(),paths.end(),[&](Entry a,Entry b) {
                if(budget.charge(1,0,2*sizeof(Entry))!=Status::Ok) throw InitialSortBudgetExceeded{};
                const auto& x=a->selector.path;const auto& y=b->selector.path;
                const auto size=(std::min)(x.size(),y.size());
                for(std::size_t i=0;i<size;++i) {
                    if(budget.charge(1,0,0)!=Status::Ok) throw InitialSortBudgetExceeded{};
                    const bool xd=std::holds_alternative<DiscriminatorSelector>(x[i]);
                    const bool yd=std::holds_alternative<DiscriminatorSelector>(y[i]);
                    if(xd!=yd) return xd;
                    if(x[i].index()!=y[i].index()) return x[i].index()<y[i].index();
                    if(const auto* member=std::get_if<MemberSelector>(&x[i])) {
                        const auto other=std::get<MemberSelector>(y[i]).id;
                        if(member->id!=other) return member->id<other;
                    } else if(std::holds_alternative<IndexSelector>(x[i])) {
                        const auto index=std::get<IndexSelector>(x[i]).index;
                        const auto other=std::get<IndexSelector>(y[i]).index;
                        if(index!=other) return index>other;
                    }
                }
                return x.size()<y.size();
            });
        } catch(const InitialSortBudgetExceeded&) {return Status::BudgetExceeded;}
        for(const auto* item:paths) {
            const auto& path=item->selector.path;
            std::uint64_t current=1;
            for(std::size_t i=0;i+1<path.size();++i) {
                if(const auto* index=std::get_if<IndexSelector>(&path[i])) {
                    const auto* record=record_at(payload,current);
                    if(!record || !record->elements) return Status::Unsupported;
                    if(index->index>=record->elements->size()) {
                        const auto& node=payload.layout.state_->nodes[record->node];
                        if(node.kind!=Kind::Sequence) return Status::LimitExceeded;
                        const auto cap=node.bound?node.bound:(std::numeric_limits<std::uint32_t>::max)();
                        if(index->index>=cap) return Status::LimitExceeded;
                        const auto grown=grow_compound(payload,current,index->index+1,limit,account,budget,true);
                        if(grown!=Status::Ok) return grown;
                    }
                }
                // 명시 하위 경로의 optional compound와 map value만 생성한다.
                // leaf default는 모든 초기값의 적용 이후에 처리한다.
                if(const auto* member=std::get_if<MemberSelector>(&path[i])) {
                    auto* record=record_at(payload,current);
                    if(!record || record->block || record->elements || record->text || record->map)
                        return Status::Unsupported;
                    if(record->choice && !record->choice->selected) {
                        const auto status=select_union_candidate(payload,current,nullptr,limit,account,budget,true,true);
                        if(status!=Status::Ok) return status;
                        record=record_at(payload,current);
                    }
                    std::size_t slot=0;
                    const auto found=find_slot(payload,*record,member->id,slot,budget);
                    if(found!=Status::Ok) return found;
                    if(record->choice && record->choice->active!=slot) return Status::NotFound;
                    std::uint64_t child=0;
                    if(!record->aggregate.fields[slot].value) {
                        const auto status=create_optional_child(payload,current,slot,limit,account,budget,child,true);
                        if(status!=Status::Ok) return status;
                        // append로 record pointer가 무효화될 수 있어 생성된 ID만 사용한다.
                        if(!record_at(payload,child)) return Status::Error;
                    } else {
                        const auto status=member_child(payload,*record,slot,child);
                        if(status!=Status::Ok) return status;
                    }
                    current=child;continue;
                } else if(const auto* key=std::get_if<MapKey>(&path[i])) {
                    std::uint64_t child=0;
                    const auto status=prepare_map_child(payload,current,*key,limit,account,budget,child,true);
                    if(status!=Status::Ok) return status;
                    // existing/new key는 prepare_map_child가 검증하고 child ID를 반환한다.
                    current=child;continue;
                }
                std::uint64_t child=0;std::uint32_t declared=0;
                const auto found=follow_child(payload,current,path[i],child,declared,budget);
                if(found!=Status::Ok) return found;
                current=child;
            }
            auto* target=record_at(payload,current);
            if(std::holds_alternative<DiscriminatorSelector>(path.back())) {
                if(!target || !target->choice) return Status::Unsupported;
                if(target->choice->explicit_initial) return Status::InvalidArgument;
                const auto status=select_union_candidate(payload,current,&item->value,limit,account,budget,true,true);
                if(status!=Status::Ok) return status;
                record_at(payload,current)->choice->explicit_initial=true;
            } else if(target && target->choice && !target->choice->selected) {
                const auto status=select_union_candidate(payload,current,nullptr,limit,account,budget,true,true);
                if(status!=Status::Ok) return status;
            }
        }
        // 명시 초기값과 무관한 union도 자신의 discriminator 기본값으로 선택한다.
        // 새로 추가된 기본 branch의 후손도 append-only 순회에 포함한다.
        for(std::size_t registry_index=0;registry_index<=payload.children.size();++registry_index) {
            const auto id=registry_index?payload.children[registry_index-1].identity:std::uint64_t{1};
            const auto scanCost=budget.charge(1,0,0);
            if(scanCost!=Status::Ok) return scanCost;
            const auto* record=record_at(payload,id);
            if(record && record->choice && !record->choice->selected) {
                const auto status=select_union_candidate(payload,id,nullptr,limit,account,budget,true,true);
                if(status!=Status::Ok) return status;
            }
        }
        return Status::Ok;
    }

Status NativeData::apply_initial_values(PayloadState& payload,const InitialValues& initial,
                                       const SampleStorageAllocator<std::byte>& account,
                                       OperationBudget& budget) {
        const auto scan=budget.charge(initial.size(),initial.size(),0);
        if(scan!=Status::Ok) return scan;
        std::size_t indexed_count=0;
        for(const auto& item:initial)
            if(!item.selector.path.empty() && std::holds_alternative<IndexSelector>(item.selector.path.back()))
                ++indexed_count;
        const auto max=(std::numeric_limits<std::size_t>::max)();
        if(indexed_count>max/sizeof(IndexedInitial)) return Status::BudgetExceeded;
        const auto scratch=budget.charge(indexed_count,indexed_count,indexed_count*sizeof(IndexedInitial));
        if(scratch!=Status::Ok) return scratch;
        std::vector<IndexedInitial,SampleStorageAllocator<IndexedInitial>> indexed{
            SampleStorageAllocator<IndexedInitial>(account)};
        indexed.reserve(indexed_count);
        for(const auto& item:initial) {
            const auto& path=item.selector.path;
            if(path.empty()) return Status::Unsupported;
            if(path.size()>budget.remaining().depth) return Status::BudgetExceeded;
            if(std::holds_alternative<DiscriminatorSelector>(path.back())) continue; // prefix 단계에서 적용 완료
            if(const auto* key=std::get_if<MapKey>(&path.back())) {
                std::uint64_t id=0;std::uint32_t declared=0;
                const auto found=locate_instance(payload,item.selector,id,declared,budget,path.size()-1);
                if(found!=Status::Ok) return found;
                const auto status=write_map_value(payload,id,*key,item.value,budget,true,true);
                if(status!=Status::Ok) return status;
            } else if(const auto* element=std::get_if<IndexSelector>(&path.back())) {
                std::uint64_t instance=0;
                std::uint32_t declared=0;
                const auto found=locate_instance(payload,item.selector,instance,declared,budget,path.size()-1);
                if(found!=Status::Ok) return found;
                const auto* record=record_at(payload,instance);
                if(!block_at(payload,instance) && !(record && record->text)) return Status::Unsupported;
                const auto debit=budget.charge(1,1,0);
                if(debit!=Status::Ok) return debit;
                indexed.push_back({instance,element->index,&item.value});
            } else {
                if(!record_at(payload,1)) return Status::Unsupported;
                std::uint64_t instance=0;std::size_t slot=0;
                const auto found=locate_member(payload,item.selector,instance,slot,budget);
                if(found!=Status::Ok) return found;
                auto* record=record_at(payload,instance);
                if(record->aggregate.fields[slot].value) return Status::InvalidArgument;
                const auto status=write_field(payload,*record,slot,item.value,budget);
                if(status!=Status::Ok) return status;
            }
        }
        // 비교마다 작업량을 차감한다. 예산 부족은 미발행 scratch에만 영향을 준다.
        // 정렬 relocation 자체는 고정 entry의 논리 비용으로 보수적으로 차감한다.
        try {
            std::sort(indexed.begin(),indexed.end(),[&](const IndexedInitial& a,const IndexedInitial& b) {
                if(budget.charge(1,0,2*sizeof(IndexedInitial))!=Status::Ok)
                    throw InitialSortBudgetExceeded{};
                return a.instance<b.instance || (a.instance==b.instance && a.index<b.index);
            });
        } catch(const InitialSortBudgetExceeded&) {return Status::BudgetExceeded;}
        const auto duplicates=budget.charge(indexed.size(),indexed.size(),0);
        if(duplicates!=Status::Ok) return duplicates;
        for(std::size_t i=1;i<indexed.size();++i)
            if(indexed[i-1].instance==indexed[i].instance && indexed[i-1].index==indexed[i].index)
                return Status::InvalidArgument;
        std::size_t pos=0;
        // root ID=1 및 append-only child ID 순으로 순회하여 초기값 그룹을 한 번만 소비.
        for(std::size_t registry_index=0;registry_index<=payload.children.size();++registry_index) {
            const auto id=registry_index?payload.children[registry_index-1].identity:std::uint64_t{1};
            const auto debit=budget.charge(1,0,0);
            if(debit!=Status::Ok) return debit;
            auto* block=block_at(payload,id);
            auto* record=record_at(payload,id);
            if(!block && !(record && record->text)) continue;
            const auto begin=pos;
            while(pos<indexed.size() && indexed[pos].instance==id) {
                const auto group_debit=budget.charge(1,0,0);
                if(group_debit!=Status::Ok) return group_debit;
                ++pos;
            }
            Status status;
            if(block) status=pos==begin?block->initialize(budget):
                block->initialize_indexed(pos-begin,[&](std::size_t i)->const IndexedInitial& {
                    return indexed[begin+i];
                },budget);
            else {
                const auto& node=payload.layout.state_->nodes[record->node];
                const auto cap=node.kind==Kind::Array?node.bound:
                    (node.bound?node.bound:(std::numeric_limits<std::uint32_t>::max)());
                if(pos!=begin && indexed[pos-1].index>=cap) return Status::LimitExceeded;
                const auto extent=node.kind==Kind::Array?node.bound:(pos==begin?0:indexed[pos-1].index+1);
                auto cursor=begin;
                status=rebuild_text(payload,*record,extent,[&](std::size_t i,auto& view)->Status {
                    if(cursor<pos && indexed[cursor].index==i) return input_text(*indexed[cursor++].value,view);
                    return text_default(payload,*record->text,view,budget);
                },budget);
            }
            if(status!=Status::Ok) return status;
        }
        return pos==indexed.size()?Status::Ok:Status::Error;
    }

Status NativeData::init_structure(PayloadState& payload,const InitialValues* initial,
                                 const PayloadState* source,const SampleStorageAllocator<std::byte>& account,
                                 std::size_t limit,OperationBudget& budget,
                                 bool decode_shape_only,bool overlay) {
        if(!limit) return Status::LimitExceeded;
        if(!budget.remaining().depth) return Status::BudgetExceeded;
        const auto root=payload.layout.state_->resolved_root;
        payload.value.emplace<InstanceRecord>(account,root,1);
        if(source) {
            if(source->live_children>=limit) return Status::LimitExceeded;
            payload.next_map_id=source->next_map_id;
            // Copy only live records. Logical IDs, including gaps, survive staging.
            const auto count=source->live_children;
            const auto scan=budget.charge(source->children.size(),0,0);
            if(scan!=Status::Ok)return scan;
            if(count>payload.children.max_size() ||
               count>(std::numeric_limits<std::size_t>::max)()/sizeof(InstanceRecord))
                return Status::LimitExceeded;
            const auto reserved=budget.charge(0,0,count*sizeof(InstanceRecord));
            if(reserved!=Status::Ok) return reserved;
            if(count) payload.children.reserve(count);
            const auto status=clone_record(payload,*record_at(payload,1),*record_at(*source,1),budget);
            if(status!=Status::Ok) return status;
            payload.overlay=overlay;
            if(overlay){
                const auto work=budget.charge(count,count,0);if(work!=Status::Ok)return work;
            }
            for(const auto& old:source->children) {
                if(!old.alive)continue;
                payload.next_child=old.identity;
                std::uint64_t id=0;
                const auto added=append_record(payload,old.node,old.depth,limit,account,budget,id,old.parent_id);
                if(added!=Status::Ok) return added;
                if(overlay){
                    payload.children.back().origin_slot=static_cast<std::size_t>(&old-source->children.data())+1;
                    continue;
                }
                const auto copied=clone_record(payload,*record_at(payload,id),old,budget);
                if(copied!=Status::Ok) return copied;
            }
            payload.next_child=source->next_child;
            return Status::Ok;
        }
        const bool defer_initial=decode_shape_only || (initial && !initial->empty());
        for(std::size_t registry_index=0;registry_index<=payload.children.size();++registry_index) {
            const auto id=registry_index?payload.children[registry_index-1].identity:std::uint64_t{1};
            const auto status=build_record(payload,id,limit,account,budget,defer_initial);
            if(status!=Status::Ok) return status;
        }
        // exact decoder가 모든 필수 값과 union discriminator를 채우며
        // 기존 seal 검증 전에는 이 후보를 외부로 발행하지 않는다.
        if(decode_shape_only) return Status::Ok;
        if(defer_initial) {
            const auto expanded=expand_initial_prefixes(payload,*initial,limit,account,budget);
            if(expanded!=Status::Ok) return expanded;
            const auto status=apply_initial_values(payload,*initial,account,budget);
            if(status!=Status::Ok) return status;
        }
        for(std::size_t registry_index=0;registry_index<=payload.children.size();++registry_index) {
            const auto id=registry_index?payload.children[registry_index-1].identity:std::uint64_t{1};
            auto* record=record_at(payload,id);
            if(!record) continue;
            const auto status=initialize_record_defaults(payload,*record,budget);
            if(status!=Status::Ok) return status;
        }
        return Status::Ok;
    }

Status NativeData::create_scalar(const ValueLayout& layout_value,const ValueInput* initial,
                                DataAccessLimits limits,OperationBudget& budget,NativeData& out,
                                const PayloadState* source,const InitialValues* aggregate_initial,
                                const SampleStorageAllocator<std::byte>* scratch_owner) noexcept {
        if (live(out.state_) && !available(out.state_)) return Status::Precondition;
        if (!layout_value) return Status::InvalidArgument;
        // compile에서 확정한 provenance로 실제 선언을 조회한다.
        // TypeRef는 layout과 동일한 Arena/metadata를 보유한다.
        TypeRef resolved;
        try {
            resolved=layout_value.model_type().related(
                layout_value.state_->model_nodes[layout_value.state_->resolved_root]);
        } catch (...) { return Status::Error; }
        const auto& spec=resolved.spec();
        const auto kind=binding_kind(spec);
        const bool text=kind==Kind::String8 || kind==Kind::String16;
        const bool collection=kind==Kind::Array || kind==Kind::Sequence;
        const bool structure=kind==Kind::Structure || kind==Kind::Map || kind==Kind::Union || kind==Kind::Bitset;
        if (structure && limits.max_live_instances==0) return Status::LimitExceeded;
        if (collection) {
            if (initial) return Status::Unsupported; // scalar 입력과 indexed 입력을 구별
            if (limits.max_live_instances==0) return Status::LimitExceeded;
        }
        if (!text && !collection && !structure && !FixedScalarStorage::width(spec)) return Status::Unsupported;
        FixedScalarValue sample;
        if (!text && !collection && !structure) {
            Status prepared=Status::Ok;
            if (source) {
                prepared=budget.charge(1,1,FixedScalarStorage::width(spec));
                if (prepared==Status::Ok) sample=std::get<FixedScalarValue>(source->value);
            } else {
                prepared=initial?FixedScalarStorage::prepare_resolved(resolved,initial->kind,initial->scalar,budget,sample):
                    FixedScalarStorage::default_value(layout_value.model_type(),spec,budget,sample);
            }
            if (prepared!=Status::Ok) return prepared;
        }

        // logical work와 실제 owner quota를 분리한다.
        // allocate_shared rebind는 제어 블록을 포함한 실제 allocator 요청을 같은 장부에 청구한다.
        // 장부 자체와 공유 ValueLayout은 owner cap에서 제외한다.
        const auto charged=budget.charge(2,0,sizeof(PayloadState)+sizeof(StorageState));
        if (charged!=Status::Ok) return charged;
        try {
            const auto account=scratch_owner?scratch_owner->scratch(limits.max_storage_bytes):
                SampleStorageAllocator<std::byte>(limits.max_storage_bytes);
            auto payload=std::allocate_shared<PayloadState>(SampleStorageAllocator<PayloadState>(account),
                layout_value,std::move(resolved),kind,account);
            // 문자 버퍼도 제어 블록과 같은 장부를 사용한다. 실패하면 후보 전체 해제.
            Status prepared=Status::Ok;
            if (kind==Kind::String8) prepared=init_text<char>(*payload,initial,source,account,budget);
            else if (kind==Kind::String16) prepared=init_text<char16_t>(*payload,initial,source,account,budget);
            else if (collection) {
                std::uint32_t declared=0,element=0;bool compound=false;
                prepared=collection_shape(*payload,layout_value.state_->resolved_root,declared,element,compound,budget);
                if(prepared==Status::Ok && compound)
                    prepared=init_structure(*payload,aggregate_initial,source,account,limits.max_live_instances,budget);
                else if(prepared==Status::Ok) {
                    const bool defer_initial=!source && aggregate_initial && !aggregate_initial->empty();
                    prepared=init_block(*payload,source,account,budget,defer_initial);
                    if(prepared==Status::Ok && defer_initial)
                        prepared=apply_initial_values(*payload,*aggregate_initial,account,budget);
                }
            }
            else if (structure) prepared=init_structure(*payload,aggregate_initial,source,account,limits.max_live_instances,budget);
            else std::get<FixedScalarValue>(payload->value)=sample;
            if (prepared!=Status::Ok) return prepared;
            auto candidate=std::allocate_shared<StorageState>(SampleStorageAllocator<StorageState>(account),
                limits,account,std::move(payload));
            const auto id=next_storage_id();
            if (!id) return Status::LimitExceeded;
            candidate->storage_id=*id;
            // 모든 실패 가능한 준비가 끝난 후 이전 root의 권한을 회수한다.
            NativeData next;
            next.state_=std::move(candidate);
            out=std::move(next);
            return Status::Ok;
        } catch (const std::length_error&) { return Status::LimitExceeded; }
          catch (const std::bad_alloc&) { return Status::NoMemory; }
          catch (const std::invalid_argument&) { return Status::InvalidArgument; }
          catch (...) { return Status::Error; }
    }

Status NativeData::validate_candidate(const StorageState& control,OperationBudget& budget) noexcept {
        try {
            if(!control.staged_payload) return Status::Precondition;
            const auto& p=*control.staged_payload;const auto& layout=*p.layout.state_;
            const auto total=p.children.size();
            if(total==(std::numeric_limits<std::size_t>::max)()) return Status::LimitExceeded;
            // 단일 incoming edge와 Map ordinal 중복 검사는 boolean 상태만 필요하다.
            // 8개 상태/byte로 압축하되 각 검사/원소 작업량은 기존과 동일하게 차감한다.
            const auto bitmap_bytes=[](std::size_t count) noexcept {return count/8+(count%8!=0);};
            const auto mark_once=[](auto& bits,std::size_t index) noexcept {
                auto& byte=bits[index/8];
                const auto mask=static_cast<std::uint8_t>(1u<<(index%8));
                if(byte&mask) return false;
                byte=static_cast<std::uint8_t>(byte|mask);return true;
            };
            const auto marked=[](const auto& bits,std::size_t index) noexcept {
                return (bits[index/8]&(1u<<(index%8)))!=0;
            };
            const auto charged=budget.charge(total+1,total+1,bitmap_bytes(total));
            if(charged!=Status::Ok) return charged;
            std::vector<std::uint8_t,SampleStorageAllocator<std::uint8_t>> incoming(
                bitmap_bytes(total),0,SampleStorageAllocator<std::uint8_t>(control.account));
            const auto edge=[&](std::uint64_t parent,std::uint64_t child,std::uint32_t declared)->Status {
                const auto debit=budget.charge(1,1,0);if(debit!=Status::Ok) return debit;
                while(declared<layout.nodes.size() && layout.nodes[declared].related) {
                    const auto work=budget.charge(1,0,0);if(work!=Status::Ok) return work;
                    declared=*layout.nodes[declared].related;
                }
                const auto* record=record_at(p,child);const auto* owner=record_at(p,parent);
                if(!record || !owner || child<=parent || child<2 ||
                   record->parent_id!=parent || record->node!=declared ||
                   owner->depth==(std::numeric_limits<std::size_t>::max)() ||
                   record->depth!=owner->depth+1 ||
                   !mark_once(incoming,static_cast<std::size_t>(record-p.children.data())))
                    return Status::Error;
                return Status::Ok;
            };
            const auto extent=[&](const LayoutNode& node,std::size_t count)->bool {
                if(node.kind==Kind::Array) return count==node.bound;
                return node.kind==Kind::Sequence && count<=(node.bound?node.bound:
                    (std::numeric_limits<std::uint32_t>::max)());
            };
            if(const auto* block=std::get_if<TypedBlock>(&p.value)) {
                if(total || p.live_children || !extent(layout.nodes[layout.resolved_root],block->size())) return Status::Error;
                return Status::Ok;
            }
            if(!record_at(p,1)) return total || p.live_children?Status::Error:Status::Ok;
            std::size_t live_count=0;
            for(std::size_t registry_index=0;registry_index<=total;++registry_index) {
                const auto id=registry_index?p.children[registry_index-1].identity:std::uint64_t{1};
                const auto* r=record_at(p,id);if(!r) continue;
                if(r->origin_slot){
                    if(!p.overlay || r->origin_slot>control.payload->children.size())return Status::Error;
                    const auto& original=control.payload->children[r->origin_slot-1];
                    if(!original.alive || original.identity!=id || original.parent_id!=r->parent_id ||
                       original.node!=r->node || original.depth!=r->depth)return Status::Error;
                    r=&original;
                }
                if(id!=1) {
                    ++live_count;
                    if(!marked(incoming,registry_index-1)) return Status::Error;
                } else if(r->parent_id || r->depth!=1 || r->node!=layout.resolved_root) return Status::Error;
                if(r->depth>budget.remaining().depth) return Status::BudgetExceeded;
                if(r->node>=layout.nodes.size()) return Status::Error;
                const auto& node=layout.nodes[r->node];
                if(r->block) {if(!extent(node,r->block->size())) return Status::Error;continue;}
                if(r->text) {if(!extent(node,r->text->size())) return Status::Error;continue;}
                if(r->bits) {
                    if(node.kind!=Kind::Bitset || r->bits->size()!=node.bound/8+(node.bound%8!=0))
                        return Status::Error;
                    continue;
                }
                if(r->elements) {
                    if(!node.element || !extent(node,r->elements->size())) return Status::Error;
                    for(auto child:*r->elements) {
                        const auto status=edge(id,child,*node.element);if(status!=Status::Ok) return status;
                    }
                    continue;
                }
                const auto& fields=r->aggregate.fields;
                if(r->map) {
                    if(node.kind!=Kind::Map || !r->map_index || fields.size()%2 ||
                       r->map_index->size()!=fields.size()/2 ||
                       fields.size()/2>(node.bound?node.bound:(std::numeric_limits<std::uint32_t>::max)()))
                        return Status::Error;
                    // 정렬 인덱스의 permutation 및 ordinal 중복 불변조건.
                    const auto pairs=fields.size()/2;
                    const auto debit=budget.charge(pairs,pairs,bitmap_bytes(pairs));if(debit!=Status::Ok) return debit;
                    std::vector<std::uint8_t,SampleStorageAllocator<std::uint8_t>> seen(
                        bitmap_bytes(pairs),0,SampleStorageAllocator<std::uint8_t>(control.account));
                    for(auto ordinal:*r->map_index) {
                        if(ordinal>=pairs || !mark_once(seen,ordinal)) return Status::Error;
                        if(fields[ordinal*2].map_id>=p.next_map_id ||
                           (ordinal && fields[ordinal*2-2].map_id>=fields[ordinal*2].map_id))return Status::Error;
                        if(!fields[ordinal*2].value || !fields[ordinal*2+1].value ||
                           fields[ordinal*2].resolved_node!=r->map->key ||
                           fields[ordinal*2+1].resolved_node!=r->map->value ||
                           std::holds_alternative<ChildInstance>(*fields[ordinal*2].value)) return Status::Error;
                    }
                } else {
                    if(fields.size()!=node.slots.size()) return Status::Error;
                    if(r->choice) {
                        if(node.kind!=Kind::Union || !r->choice->selected) return Status::Error;
                        std::optional<std::size_t> selected;
                        const auto status=union_branch_for(p,*r,r->choice->discriminator,selected,budget);
                        if(status!=Status::Ok || selected!=r->choice->active)
                            return status==Status::Ok?Status::Error:status;
                    } else if(node.kind!=Kind::Structure) return Status::Error;
                }
                for(std::size_t i=0;i<fields.size();++i) {
                    const auto debit=budget.charge(1,1,0);if(debit!=Status::Ok) return debit;
                    const auto& field=fields[i];
                    if(!r->map) {
                        if(r->choice && r->choice->active!=i) {if(field.value) return Status::Error;continue;}
                        if(!field.value && !node.slots[i].optional) return Status::InsufficientInformation;
                    }
                    if(!field.value) continue;
                    if(const auto* child=std::get_if<ChildInstance>(&*field.value)) {
                        const auto status=edge(id,child->id,r->map?r->map->value:node.slots[i].child);
                        if(status!=Status::Ok) return status;
                    }
                }
            }
            return live_count==p.live_children && live_count<control.limits.max_live_instances?Status::Ok:Status::Error;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

Status NativeData::exact_replacement_shape(const PayloadState& source,OperationBudget& budget,
                                          bool& eligible) noexcept {
        eligible=false;
        if(!std::holds_alternative<InstanceRecord>(source.value)) return Status::Ok;
        const auto* root=record_at(source,1);
        if(!root) return Status::Error;
        // Map RX는 기존 모든 entry를 제거한 뒤 unique insert한다. compound
        // value는 기존 신규 entry 초기화 정책으로 처리한다.
        if(source.kind==Kind::Map) {
            if(!root->map || !root->map_index) return Status::Error;
            eligible=true;return budget.charge(1,0,0);
        }
        if(source.kind!=Kind::Structure && source.kind!=Kind::Union &&
           source.kind!=Kind::Array && source.kind!=Kind::Sequence) return Status::Ok;
        if((source.kind==Kind::Array || source.kind==Kind::Sequence) &&
           !root->text && !root->elements) return Status::Error;
        try {
            const auto& layout=*source.layout.state_;
            for(std::size_t i=0;i<layout.nodes.size();++i) {
                const auto debit=budget.charge(1,0,0);if(debit!=Status::Ok) return debit;
                const auto& node=layout.nodes[i];
                if(node.related || node.kind==Kind::Array || node.kind==Kind::Sequence ||
                   scalar_spec(layout.model.spec_at(layout.model_nodes[i]))) continue;
                const bool root_union=node.kind==Kind::Union && i==layout.resolved_root;
                if(!root_union && node.kind!=Kind::Structure) return Status::Ok;
                for(std::size_t j=0;j<node.slots.size();++j) {
                    const auto work=budget.charge(1,0,0);if(work!=Status::Ok) return work;
                    if(!root_union) {
                        const auto& site=layout.member_sites[i][j];
                        const auto& owner=std::get<StructSpec>(layout.model.spec_at(site.owner));
                        // 원본 선언(상속 포함)의 nonserialized는 wire가 덮어쓰지 않는다.
                        if(owner.members.at(site.index).non_serialized) return Status::Ok;
                    }
                    // optional compound/compound Union branch는 기존 default/presence
                    // 정책을 보존하기 위해 이 범위에서는 clone으로 fallback한다.
                    if(root_union || node.slots[j].optional) {
                        auto child=node.slots[j].child;
                        while(layout.nodes[child].related) {
                            const auto step=budget.charge(1,0,0);if(step!=Status::Ok) return step;
                            child=*layout.nodes[child].related;
                        }
                        if(!scalar_spec(layout.model.spec_at(layout.model_nodes[child]))) return Status::Ok;
                    }
                }
            }
            eligible=true;return Status::Ok;
        } catch(...) {return Status::Error;}
    }

Status NativeData::prepare_payload_candidate(const StorageState& control,OperationBudget& budget,
                                std::shared_ptr<PayloadState>& out,
                                std::optional<std::size_t> replacement_count,
                                const ValueInput* replacement_leaf,
                                bool exact_aggregate,
                                bool* fresh_collection,bool conversion,bool overlay) noexcept {
        const auto& source=*control.payload;
        const auto* old_block=std::get_if<TypedBlock>(&source.value);
        if(replacement_leaf && (replacement_count || old_block ||
            std::holds_alternative<InstanceRecord>(source.value) ||
            !source.children.empty() || source.live_children ||
            replacement_leaf->kind!=source.kind)) return Status::InvalidArgument;
        if(replacement_count && (!old_block || !source.children.empty() || source.live_children))
            return Status::InvalidArgument;
        try {
            bool fresh_shape=false;
            auto structure_steps=source.exact_structure_steps;
            if(conversion && std::holds_alternative<InstanceRecord>(source.value)){
                // A complete conversion initializes reader defaults, unlike a wire decoder.
                // Preserve the old tree when a reachable local-only field might survive.
                const auto& layout=*source.layout.state_;
                fresh_shape=true;
                for(std::size_t i=0;i<layout.nodes.size() && fresh_shape;++i){
                    auto st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
                    const auto& node=layout.nodes[i];
                    if(node.related || node.kind!=Kind::Structure)continue;
                    st=budget.charge(node.slots.size(),0,0);if(st!=Status::Ok)return st;
                    if(i>=layout.member_sites.size() || layout.member_sites[i].size()!=node.slots.size())
                        return Status::Error;
                    for(const auto& site:layout.member_sites[i]){
                        const auto* owner=std::get_if<StructSpec>(&layout.model.spec_at(site.owner));
                        if(!owner || site.index>=owner->members.size())return Status::Error;
                        if(owner->members[site.index].non_serialized){fresh_shape=false;break;}
                    }
                }
                if(fresh_shape){
                    const auto st=reserve_root_release(source,budget);if(st!=Status::Ok)return st;
                }
            }else if(exact_aggregate) {
                const auto before=budget.remaining().steps;
                if(structure_steps && before>=structure_steps){
                    const auto status=budget.charge(structure_steps,0,0);
                    if(status!=Status::Ok)return status;
                    fresh_shape=true;
                }else{
                    // Under tight budgets retain the incremental failure boundary.
                    const auto status=exact_replacement_shape(source,budget,fresh_shape);
                    if(status!=Status::Ok)return status;
                    if(fresh_shape && source.kind==Kind::Structure)
                        structure_steps=before-budget.remaining().steps;
                }
            }
            const auto charged=budget.charge(1,0,sizeof(PayloadState));
            if(charged!=Status::Ok) return charged;
            const auto& account=control.account;
            auto next=std::allocate_shared<PayloadState>(SampleStorageAllocator<PayloadState>(account),
                source.layout,source.resolved_type,source.kind,account);
            next->next_child=source.next_child;
            next->next_map_id=source.next_map_id;
            next->exact_structure_steps=structure_steps;
            Status status=Status::Ok;
            if(replacement_count) {
                // 기존 immutable element metadata만 재사용한다. old vector/기본값 복사 금지.
                auto& block=next->value.emplace<TypedBlock>(old_block->declared_,old_block->resolved_,
                    old_block->fixed_,old_block->limit_,account);
                status=block.prepare_decode_extent(*replacement_count,budget);
            } else if(replacement_leaf) {
                // 신규 leaf는 기존 값/default를 읽지 않고 공통 kind/domain/Unicode 검증으로 초기화한다.
                if(source.kind==Kind::String8) status=init_text<char>(*next,replacement_leaf,nullptr,account,budget);
                else if(source.kind==Kind::String16) status=init_text<char16_t>(*next,replacement_leaf,nullptr,account,budget);
                else status=write_value(*next,*replacement_leaf,budget);
            } else if(source.kind==Kind::String8) status=init_text<char>(*next,nullptr,&source,account,budget);
            else if(source.kind==Kind::String16) status=init_text<char16_t>(*next,nullptr,&source,account,budget);
            else if(std::holds_alternative<InstanceRecord>(source.value))
                status=init_structure(*next,nullptr,fresh_shape?nullptr:&source,account,
                    control.limits.max_live_instances,budget,fresh_shape && !conversion,overlay);
            else if(source.kind==Kind::Array || source.kind==Kind::Sequence)
                status=init_block(*next,&source,account,budget);
            else {
                status=budget.charge(1,1,FixedScalarStorage::width(source.resolved_type.spec()));
                if(status==Status::Ok) std::get<FixedScalarValue>(next->value)=std::get<FixedScalarValue>(source.value);
            }
            if(status!=Status::Ok) return status;
            if(fresh_collection) *fresh_collection=fresh_shape && !conversion &&
                (source.kind==Kind::Array || source.kind==Kind::Sequence || source.kind==Kind::Structure);
            out=std::move(next);
            return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::invalid_argument&) {return Status::InvalidArgument;}
          catch(...) {return Status::Error;}
    }

Status validate_map_key(const TypeRef& type,const MapKey& key,OperationBudget& budget) noexcept {
    return NativeData::validate_map_key(type,key,budget);
}

Status parse_map_key(const TypeRef& type,std::string_view text,OperationBudget& budget,MapKey& out) noexcept {
    return NativeData::parse_map_key(type,text,budget,out);
}

Status format_map_key(const TypeRef& type,const MapKey& key,OperationBudget& budget,std::string& out) noexcept {
    return NativeData::format_map_key(type,key,budget,out);
}

} // namespace dds::xtypes::detail
