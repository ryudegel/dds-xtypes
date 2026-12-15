#include <dds/xtypes/detail/NativeData.hpp>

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
            : payload_(payload),size_(payload.children.size()),live_(payload.live_children),sequence_(sequence),
              elements_(sequence?record_at(payload,sequence)->elements->size():0) {}

NativeData::AppendJournal::~AppendJournal() noexcept {
            if(committed_) return;
            if(sequence_) {
                auto& values=*record_at(payload_,sequence_)->elements;
                while(values.size()>elements_) values.pop_back();
            }
            while(payload_.children.size()>size_) payload_.children.pop_back();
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
        const auto before=budget.remaining().steps;auto left=before;
        std::optional<std::basic_string_view<Char>> selected;
        try {
            selected=StringSampleStorage<Char>::default_for(declared_type(payload,text.declared),left);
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
            const auto index=element_index(selector);
            if (!index) return selector.path.empty()?Status::Unsupported:Status::NotFound;
            status=block->write(*index,input.kind,input.scalar,budget);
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
                const auto index=element_index(selector);
                if (!block || !index || *index>=block->size()) return Status::NotFound;
                kind=AddressKind::CollectionIndex;
                position=*index;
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
            } else if(const auto* v=std::get_if<std::uint64_t>(&key.value)) {
                char buffer[32];const auto result=std::to_chars(buffer,buffer+sizeof(buffer),*v);
                if(result.ec!=std::errc{}) return Status::Error;
                const auto size=static_cast<std::size_t>(result.ptr-buffer);
                status=budget.charge(size,size,size);if(status!=Status::Ok) return status;
                next.assign(buffer,size);
            } else if(const auto* v=std::get_if<std::string>(&key.value)) {
                status=budget.charge(v->size(),v->size(),v->size());if(status!=Status::Ok) return status;
                next=*v;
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
             live_reservation_count(*state_),state_->loans.size(),state_->account.requested_bytes().value_or(0)};
        return Status::Ok;
    }

ValueLayout NativeData::layout() const noexcept { return live(state_) && !callback_busy(state_)?state_->payload->layout:ValueLayout{}; }

NativeData::operator bool() const noexcept { return live(state_); }

const NativeData::InstanceRecord* NativeData::record_at(const PayloadState& payload,std::uint64_t id) noexcept {
        if (id==1) return std::get_if<InstanceRecord>(&payload.value);
        if (id<2 || id-2>=payload.children.size()) return nullptr;
        const auto& record=payload.children[static_cast<std::size_t>(id-2)];
        return record.alive?&record:nullptr;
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
        return compound || FixedScalarStorage::width(layout.model.arena()->at(layout.model_nodes[resolved]))?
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
                    if constexpr (std::is_integral_v<T>) {
                        if constexpr (std::is_signed_v<T>) next.push_back({kind,std::int64_t{value}});
                        else if (kind==Kind::Boolean) next.push_back({kind,value!=0});
                        else next.push_back({kind,std::uint64_t{value}});
                    } else next.push_back({kind,value});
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
        return payload.layout.state_->model.arena()->at(payload.layout.state_->model_nodes[field.resolved_node]);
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
        return write_field_value(payload,record.aggregate.fields[slot],record.aggregate.fields.get_allocator(),
                                 input.kind,input.scalar,budget);
    }

Status NativeData::write_field_value(PayloadState& payload,AggregateValueSlots::Field& field,
                                   const SampleStorageAllocator<AggregateValueSlots::Field>& owner,
                                   Kind input_kind,const ScalarValue& input,OperationBudget& budget) noexcept {
        const auto& spec=field_spec(payload,field);
        const auto kind=binding_kind(spec);
        if (!FixedScalarStorage::width(spec) && !std::holds_alternative<StringSpec>(spec)) return Status::Unsupported;
        if (input_kind!=kind) return Status::InvalidArgument;
        if (kind==Kind::String8) {
            const auto* text=std::get_if<std::string>(&input);
            if (!text) return Status::InvalidArgument;
            return write_field_text<char>(field,*text,std::get<StringSpec>(spec),owner,budget);
        }
        if (kind==Kind::String16) {
            const auto* text=std::get_if<std::u16string>(&input);
            if (!text) return Status::InvalidArgument;
            return write_field_text<char16_t>(field,*text,std::get<StringSpec>(spec),owner,budget);
        }
        FixedScalarValue candidate;
        const auto status=FixedScalarStorage::prepare(spec,input_kind,input,budget,candidate);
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

const TypeSpec& NativeData::node_spec(const PayloadState& payload,std::uint32_t node) noexcept {
        const auto& l=*payload.layout.state_;
        return l.model.arena()->at(l.model_nodes[node]);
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
        auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        if(!record->map) return Status::Unsupported;
        auto& fields=record->aggregate.fields;
        const auto owner=fields.get_allocator();
        std::size_t index=0,position=0;
        FixedScalarValue prepared;
        const auto found=find_map_entry(payload,*record,key,index,budget,&position,&prepared);
        if(found==Status::Ok) {
            if(unique) return Status::InvalidArgument;
            return write_field_value(payload,fields[2*index+1],owner,input.kind,input.scalar,budget);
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
            status=write_field_value(payload,v,owner,input.kind,input.scalar,budget);
            if(status!=Status::Ok) return status;
            status=reserve_map_pair(payload,*record,budget,position);
            if(status!=Status::Ok) return status;
            static_assert(std::is_nothrow_move_constructible_v<Field>);
            const auto ordinal=fields.size()/2;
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
            for(auto child=first;child-1<=payload.children.size();++child) {
                status=build_record(payload,child,limit,account,budget,defer_initial);
                if(status!=Status::Ok) return status;
            }
            if(!defer_initial) {
                for(auto child=first;child-1<=payload.children.size();++child) {
                    status=initialize_record_defaults(payload,*record_at(payload,child),budget);
                    if(status!=Status::Ok) return status;
                }
            }
            v.value.emplace(std::in_place_type<ChildInstance>,ChildInstance{first});
            auto& fields=record_at(payload,id)->aggregate.fields;
            static_assert(std::is_nothrow_move_constructible_v<Field>);
            const auto ordinal=fields.size()/2;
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
        const auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        std::size_t index=0,position=0;
        const auto found=find_map_entry(payload,*record,key,index,budget,&position);
        if(found!=Status::Ok) return found;
        const auto debit=budget.charge(record->aggregate.fields.size()-2*index,1,0);
        if(debit!=Status::Ok) return debit;
        try {
            auto& fields=record_at(payload,id)->aggregate.fields;
            const auto& value=fields[2*index+1].value;
            if(!value) return Status::Error;
            auto& sorted=*record_at(payload,id)->map_index;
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
        state_->staged_payload.reset();
        state_->payload.reset();
        state_.reset();
    }

Status NativeData::write_value(PayloadState& payload,const ValueInput& input,OperationBudget& budget) noexcept {
        if (input.kind!=payload.kind) return Status::InvalidArgument;
        const auto& spec=payload.resolved_type.spec();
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
        const auto status=FixedScalarStorage::prepare(spec,input.kind,input.scalar,budget,candidate);
        if (status==Status::Ok) std::get<FixedScalarValue>(payload.value)=candidate;
        return status;
    }

Kind NativeData::text_kind(const PayloadState& payload,const TextCollection& text) noexcept {
        return payload.layout.state_->nodes[text.resolved].kind;
    }

const StringSpec& NativeData::text_spec(const PayloadState& payload,const TextCollection& text) noexcept {
        const auto& l=*payload.layout.state_;
        return std::get<StringSpec>(l.model.arena()->at(l.model_nodes[text.resolved]));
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
        for(const auto& r:reservations)
            if(r.handle.view_id==view && r.handle.public_id==id) {out=r.handle;return Status::Ok;}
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
            reservations.push_back({next});++control.next_serial;out=next;return Status::Ok;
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
                const auto& spec=layout.model.arena()->at(site.owner);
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
            if(it==reservations.end() || !same_handle(it->handle,handle) || info.present)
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
        if(!limit || (alive && payload.live_children>=limit-1) || records.size()>=records.max_size() ||
            records.size()>=(std::numeric_limits<std::uint64_t>::max)()-2)
            return Status::LimitExceeded;
        const auto charged=budget.charge(1,1,sizeof(InstanceRecord));
        if(charged!=Status::Ok) return charged;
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
        id=static_cast<std::uint64_t>(records.size())+1;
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
        const auto first=static_cast<std::uint64_t>(payload.children.size())+2;
        status=grow_elements(payload,id,count,element,limit,account,budget);
        if(status!=Status::Ok) return status;
        for(auto child=first;child-1<=payload.children.size();++child) {
            status=build_record(payload,child,limit,account,budget,defer_initial);
            if(status!=Status::Ok) return status;
        }
        if(!defer_initial) {
            for(auto child=first;child-1<=payload.children.size();++child) {
                status=initialize_record_defaults(payload,*record_at(payload,child),budget);
                if(status!=Status::Ok) return status;
            }
        }
        return Status::Ok;
    }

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
            auto status=input?FixedScalarStorage::prepare(spec,input->kind,input->scalar,budget,discriminator):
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
            for(auto child=first;child-1<=payload.children.size();++child) {
                status=build_record(payload,child,limit,account,budget,defer_initial);
                if(status!=Status::Ok) return status;
            }
            if(!defer_initial) {
                for(auto child=first;child-1<=payload.children.size();++child) {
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
        const auto& spec=node_spec(payload,record->choice->resolved);
        const auto prepared=FixedScalarStorage::prepare(spec,discriminator.kind,discriminator.scalar,budget,value);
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
        // 하위 ID는 유지하며 다른 branch 전환에는 기존 전체 후보를 사용한다.
        FixedScalarValue discriminator;
        auto status=FixedScalarStorage::prepare(node_spec(*control.payload,record->choice->resolved),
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
        // 이전 branch에 child가 없으면 새 subtree만 append하고 성공 시 link를 발행한다.
        // compound→compound는 기존 live-instance 한도 의미가 바뀌지 않도록 보류한다.
        if(record->choice->selected && selected) {
            const auto previous=record->choice->active;
            if(previous && *previous>=record->aggregate.fields.size()) return Status::Error;
            const bool old_compound=previous && record->aggregate.fields[*previous].value &&
                std::holds_alternative<ChildInstance>(*record->aggregate.fields[*previous].value);
            if(!old_compound) {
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
                    status=append_record(payload,node,depth+1,control.limits.max_live_instances,
                                         control.account,budget,first,id);
                    if(status!=Status::Ok) return status;
                    for(auto child=first;child-1<=payload.children.size();++child) {
                        status=build_record(payload,child,control.limits.max_live_instances,control.account,budget);
                        if(status!=Status::Ok) return status;
                    }
                    for(auto child=first;child-1<=payload.children.size();++child) {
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
            const auto& spec=layout.model.arena()->at(layout.model_nodes[child]);
            const auto kind=layout.nodes[child].kind;
            const bool compound=kind==Kind::Structure || kind==Kind::Array || kind==Kind::Sequence || kind==Kind::Map || kind==Kind::Union || kind==Kind::Bitset;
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
        if(!add(direct)) return Status::BudgetExceeded;
        for(const auto& item:payload.children) {
            if(!item.alive) continue;
            if(!add(item.aggregate.fields.size()) ||
               (item.block && !add(item.block->size())) ||
               (item.elements && !add(item.elements->size())) ||
               (item.text && !add(item.text->size())) ||
               (item.bits && !add(item.bits->size())) ||
               (item.map_index && !add(item.map_index->size()))) return Status::BudgetExceeded;
        }
        if(work==max) return Status::BudgetExceeded;
        return budget.charge(1+work,work,0);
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
                             OperationBudget& budget) {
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
                if(!task.preserve) {status=block->clear_values(budget);if(status!=Status::Ok) return status;}
                continue;
            }
            if(!record) return Status::NotFound;
            if(record->depth>budget.remaining().depth) return Status::BudgetExceeded;
            const auto debit=budget.charge(1,1,0);if(debit!=Status::Ok) return debit;
            const auto& plan=payload.layout.state_->nodes[record->node];
            if(record->bits) {
                if(!task.preserve) {
                    status=budget.charge(record->bits->size(),0,record->bits->size());if(status!=Status::Ok) return status;
                    std::fill(record->bits->begin(),record->bits->end(),0);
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
                    else status=clear_field(payload,*record,slot,budget);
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
                else if(!preserve) status=clear_field(payload,*record,i,budget);
                else status=Status::Ok;
                if(status!=Status::Ok) return status;
            }
        }
        return Status::Ok;
    }

Status NativeData::clear_candidate(PayloadState& payload,std::uint64_t base,ClearMode mode,const ValueSelector& selector,
                                  std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                  OperationBudget& budget) noexcept {
        try {
            if(mode!=ClearMode::Value && mode!=ClearMode::All && mode!=ClearMode::NonKey) return Status::InvalidArgument;
            if(mode!=ClearMode::Value && !selector.path.empty()) return Status::InvalidArgument;
            if(selector.path.empty()) {
                if(base==1 && !record_at(payload,1) && !block_at(payload,1))
                    return clear_root_scalar(payload,account,budget);
                return clear_tree(payload,base,mode==ClearMode::NonKey,limit,account,budget);
            }
            if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
            std::uint64_t id=0;std::uint32_t declared=0;
            const auto found=locate_instance(payload,selector,id,declared,budget,selector.path.size()-1,base);
            if(found!=Status::Ok) return found;
            auto* record=record_at(payload,id);
            const auto& last=selector.path.back();
            if(std::holds_alternative<DiscriminatorSelector>(last))
                return select_union_candidate(payload,id,nullptr,limit,account,budget,false,true);
            if(const auto* index=std::get_if<IndexSelector>(&last)) {
                if(auto* block=block_at(payload,id)) return block->clear_element(index->index,budget);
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
            const auto status=find_slot(payload,*record,member->id,slot,budget);
            if(status!=Status::Ok) return status;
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
        std::shared_ptr<PayloadState> candidate;
        auto status=prepare_payload_candidate(control,budget,candidate);if(status!=Status::Ok) return status;
        status=clear_candidate(*candidate,base,mode,selector,control.limits.max_live_instances,control.account,budget);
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
            for(auto id=first;id-1<=payload.children.size();++id) {
                status=build_record(payload,id,limit,account,budget,defer_initial);
                if(status!=Status::Ok) return status;
            }
            if(!defer_initial) {
                for(auto id=first;id-1<=payload.children.size();++id) {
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
            fields.push_back({resolved,std::nullopt});
            auto& field=fields.back();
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
            const auto [old_id,new_id]=work[cursor];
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

Status NativeData::replace_root_record(StorageState& control,const PayloadState& source,
                                      OperationBudget& budget) {
        const auto& old=*control.payload;
        const auto* root=record_at(old,1);
        if(!root || !record_at(source,1)) return Status::InvalidArgument;
        if(!budget.remaining().depth) return Status::BudgetExceeded;
        const auto limit=control.limits.max_live_instances;
        if(!limit || source.live_children>=limit) return Status::LimitExceeded;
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
        auto status=reserve_reclaim_work(old,direct,budget);
        if(status!=Status::Ok) return status;
        status=budget.charge(1,0,sizeof(PayloadState));
        if(status!=Status::Ok) return status;
        const auto& account=control.account;
        auto next=std::allocate_shared<PayloadState>(SampleStorageAllocator<PayloadState>(account),
            old.layout,old.resolved_type,old.kind,account);
        next->value.emplace<InstanceRecord>(account,root->node,1);
        // old ID 공간 + 실제 살아 있는 source 후손의 최종 registry 크기를 한 번 확보.
        if(source.live_children>max-old.children.size()) return Status::LimitExceeded;
        const auto count=old.children.size()+source.live_children;
        if(count>next->children.max_size() || count>max/sizeof(InstanceRecord))
            return Status::LimitExceeded;
        status=budget.charge(0,0,count*sizeof(InstanceRecord));
        if(status!=Status::Ok) return status;
        if(count) next->children.reserve(count);
        for(const auto& record:old.children) {
            std::uint64_t dead=0;
            status=append_record(*next,record.node,record.depth,limit,account,budget,dead,record.parent_id,false);
            if(status!=Status::Ok) return status;
        }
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
                                OperationBudget& budget) noexcept {
        try {
            const auto& a=*left.payload;const auto& b=*right.payload;
            const auto initial=budget.charge(1,1,0);if(initial!=Status::Ok) return initial;
            if(!a.layout.model_type().same_snapshot(b.layout.model_type())) {out=false;return Status::Ok;}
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
            std::vector<Pair,SampleStorageAllocator<Pair>> work{SampleStorageAllocator<Pair>(left.account)};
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
            auto status=enqueue({1,1});if(status!=Status::Ok) return status;
            for(std::size_t cursor=0;equal && cursor<work.size();++cursor) {
                const auto [id,other_id]=work[cursor];
                if(const auto* block=block_at(a,id)) {
                    const auto* other=block_at(b,other_id);if(!other) return Status::Error;
                    status=equal_block(*block,*other,equal,budget);if(status!=Status::Ok) return status;
                    continue;
                }
                const auto* x=record_at(a,id);const auto* y=record_at(b,other_id);
                if(!x || !y || x->depth>budget.remaining().depth || y->depth>budget.remaining().depth)
                    return !x || !y?Status::Error:Status::BudgetExceeded;
                if(a.layout.state_->model_nodes[x->node]!=b.layout.state_->model_nodes[y->node])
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
        for(std::uint64_t id=1;id-1<=payload.children.size();++id) {
            const auto debit=budget.charge(1,0,0);
            if(debit!=Status::Ok) return debit;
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
        for(std::uint64_t id=1;id-1<=payload.children.size();++id) {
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
                                 bool decode_shape_only) {
        if(!limit) return Status::LimitExceeded;
        if(!budget.remaining().depth) return Status::BudgetExceeded;
        const auto root=payload.layout.state_->resolved_root;
        payload.value.emplace<InstanceRecord>(account,root,1);
        if(source) {
            if(source->live_children>=limit) return Status::LimitExceeded;
            // clone/stage는 전체 registry 길이를 이미 알고 있다. ID/tombstone 순서는
            // 유지하면서 geometric reserve 및 기존 record relocation만 제거한다.
            const auto count=source->children.size();
            if(count>payload.children.max_size() ||
               count>(std::numeric_limits<std::size_t>::max)()/sizeof(InstanceRecord))
                return Status::LimitExceeded;
            const auto reserved=budget.charge(0,0,count*sizeof(InstanceRecord));
            if(reserved!=Status::Ok) return reserved;
            if(count) payload.children.reserve(count);
            const auto status=clone_record(payload,*record_at(payload,1),*record_at(*source,1),budget);
            if(status!=Status::Ok) return status;
            for(const auto& old:source->children) {
                std::uint64_t id=0;
                const auto added=append_record(payload,old.node,old.depth,limit,account,budget,id,old.parent_id,old.alive);
                if(added!=Status::Ok) return added;
                if(!old.alive) continue;
                const auto copied=clone_record(payload,*record_at(payload,id),old,budget);
                if(copied!=Status::Ok) return copied;
            }
            return Status::Ok;
        }
        const bool defer_initial=decode_shape_only || (initial && !initial->empty());
        for(std::uint64_t id=1;id-1<=payload.children.size();++id) {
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
        for(std::uint64_t id=1;id-1<=payload.children.size();++id) {
            auto* record=record_at(payload,id);
            if(!record) continue;
            const auto status=initialize_record_defaults(payload,*record,budget);
            if(status!=Status::Ok) return status;
        }
        return Status::Ok;
    }

Status NativeData::create_scalar(const ValueLayout& layout_value,const ValueInput* initial,
                                DataAccessLimits limits,OperationBudget& budget,NativeData& out,
                                const PayloadState* source,const InitialValues* aggregate_initial) noexcept {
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
                prepared=initial?FixedScalarStorage::prepare(spec,initial->kind,initial->scalar,budget,sample):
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
            const SampleStorageAllocator<std::byte> account(limits.max_storage_bytes);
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
                if(!record || !owner || child<=parent || child<2 || child-2>=total ||
                   record->parent_id!=parent || record->node!=declared ||
                   owner->depth==(std::numeric_limits<std::size_t>::max)() ||
                   record->depth!=owner->depth+1 ||
                   !mark_once(incoming,static_cast<std::size_t>(child-2)))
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
            for(std::uint64_t id=1;id-1<=total;++id) {
                const auto* r=record_at(p,id);if(!r) continue;
                if(id!=1) {
                    ++live_count;
                    if(!marked(incoming,static_cast<std::size_t>(id-2))) return Status::Error;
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
                   scalar_spec(layout.model.arena()->at(layout.model_nodes[i]))) continue;
                const bool root_union=node.kind==Kind::Union && i==layout.resolved_root;
                if(!root_union && node.kind!=Kind::Structure) return Status::Ok;
                for(std::size_t j=0;j<node.slots.size();++j) {
                    const auto work=budget.charge(1,0,0);if(work!=Status::Ok) return work;
                    if(!root_union) {
                        const auto& site=layout.member_sites[i][j];
                        const auto& owner=std::get<StructSpec>(layout.model.arena()->at(site.owner));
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
                        if(!scalar_spec(layout.model.arena()->at(layout.model_nodes[child]))) return Status::Ok;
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
                                bool* fresh_collection) noexcept {
        const auto& source=*control.payload;
        const auto* old_block=std::get_if<TypedBlock>(&source.value);
        if(replacement_leaf && (replacement_count || old_block ||
            std::holds_alternative<InstanceRecord>(source.value) ||
            !source.children.empty() || source.live_children ||
            replacement_leaf->kind!=source.kind)) return Status::InvalidArgument;
        if(replacement_count && (!old_block || !source.children.empty() || source.live_children))
            return Status::InvalidArgument;
        bool fresh_shape=false;
        if(exact_aggregate) {
            const auto status=exact_replacement_shape(source,budget,fresh_shape);
            if(status!=Status::Ok) return status;
        }
        const auto charged=budget.charge(1,0,sizeof(PayloadState));
        if(charged!=Status::Ok) return charged;
        try {
            const auto& account=control.account;
            auto next=std::allocate_shared<PayloadState>(SampleStorageAllocator<PayloadState>(account),
                source.layout,source.resolved_type,source.kind,account);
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
                    control.limits.max_live_instances,budget,fresh_shape);
            else if(source.kind==Kind::Array || source.kind==Kind::Sequence)
                status=init_block(*next,&source,account,budget);
            else {
                status=budget.charge(1,1,FixedScalarStorage::width(source.resolved_type.spec()));
                if(status==Status::Ok) std::get<FixedScalarValue>(next->value)=std::get<FixedScalarValue>(source.value);
            }
            if(status!=Status::Ok) return status;
            if(fresh_collection) *fresh_collection=fresh_shape &&
                (source.kind==Kind::Array || source.kind==Kind::Sequence || source.kind==Kind::Structure);
            out=std::move(next);
            return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::invalid_argument&) {return Status::InvalidArgument;}
          catch(...) {return Status::Error;}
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
