#include <dds/xtypes/detail/BindingDataReference.hpp>

namespace dds::xtypes::detail {

// 복합/소유/대여/조회 경로는 기존 NativeData와 LoanLease의 단일 권한과 budget을 유지한다.
// 작은 scalar read/write, selector validation, 템플릿 경로는 HPP에 남긴다.
Status BindingDataReference::create(const TypeRef& type,DataAccessLimits limits,OperationBudget& budget,
                         BindingDataReference& out) noexcept {
        ValueLayout layout;auto status=ValueLayout::compile(type,budget,layout);
        if(status!=Status::Ok) return status;
        NativeData root;status=NativeData::create(layout,{},limits,budget,root);
        return status==Status::Ok?make_root(std::move(root),budget,out):status;
    }

Status BindingDataReference::member_by_name(std::string_view name,MemberId& out,OperationBudget& budget) const noexcept {
        View view{};auto status=inspect(view);
        if(status!=Status::Ok) return status;
        if(view.kind==Kind::Bitmask)return NativeData::mask_flag_name(*view.payload,view.id,{},name,out,budget);
        if(view.kind==Kind::Bitset){
            const auto* record=NativeData::record_at(*view.payload,view.id);
            if(!record)return Status::Error;
            return NativeData::bitfield_by_name(*view.payload,*record,name,out,budget);
        }
        if(view.kind==Kind::Map){
            const auto* record=NativeData::record_at(*view.payload,view.id);
            if(!record || !record->map)return Status::Error;
            MapKey key{};
            status=NativeData::parse_key_spec(NativeData::node_spec(*view.payload,record->map->key),name,budget,key);
            if(status!=Status::Ok)return status;
            std::size_t ordinal=0;
            status=NativeData::find_map_entry(*view.payload,*record,key,ordinal,budget);
            if(status!=Status::Ok)return status;
            if(ordinal>=self_id)return Status::LimitExceeded;
            out=static_cast<MemberId>(ordinal);return Status::Ok;
        }
        if(view.kind!=Kind::Structure && view.kind!=Kind::Union)return Status::Unsupported;
        const auto& payload=*view.payload;
        const auto* record=NativeData::record_at(payload,view.id);
        if(!record) return Status::Error;
        if(view.kind==Kind::Union && name=="discriminator"){
            if(std::get<UnionSpec>(NativeData::node_spec(payload,record->node)).id_policy!=UnionIdPolicy::ReserveZero)
                return Status::Unsupported;
            out=0;return Status::Ok;
        }
        std::size_t slot=0;
        status=NativeData::find_named_slot(payload,*record,name,slot,budget);
        if(status==Status::Ok) out=NativeData::record_slots(payload,*record)[slot].member;
        return status;
    }

Status BindingDataReference::describe(MemberId id,std::optional<MemberView>& out,OperationBudget& budget) const noexcept {
        View view{};auto status=inspect(view);
        if(status!=Status::Ok) return status;
        if(view.kind!=Kind::Structure && view.kind!=Kind::Union)return Status::Unsupported;
        const auto& payload=*view.payload;
        const auto* record=NativeData::record_at(payload,view.id);
        if(!record) return Status::Error;
        try {
            const auto& layout=*payload.layout.state_;
            if(view.kind==Kind::Union && id==0 &&
               std::get<UnionSpec>(NativeData::node_spec(payload,record->node)).id_policy==UnionIdPolicy::ReserveZero){
                status=budget.charge(1,1,0);if(status!=Status::Ok)return status;
                out=MemberView(NativeData::declared_type(payload,record->node),AnnotationSiteKind::Discriminator,0,0);
                return Status::Ok;
            }
            std::size_t slot=0;status=NativeData::find_slot(payload,*record,id,slot,budget);
            if(status!=Status::Ok)return status;
            const auto& site=layout.member_sites[record->node][slot];
            const auto& declared=NativeData::record_slots(payload,*record)[slot];
            MemberView next(layout.model.related(site.owner),view.kind==Kind::Union?
                            AnnotationSiteKind::UnionBranch:AnnotationSiteKind::StructMember,
                            site.index,declared.declaration_index);
            out=std::move(next);return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

Status BindingDataReference::member_by_index(std::uint64_t index,MemberId& out,OperationBudget& budget) const noexcept {
        View view{};auto status=inspect(view);
        if(status!=Status::Ok) return status;
        if(view.kind==Kind::Structure) {
            const auto* record=NativeData::record_at(*view.payload,view.id);
            if(!record) return Status::Error;
            std::size_t slot=0;
            status=NativeData::find_present_slot(*view.payload,*record,index,slot,budget);
            if(status==Status::Ok) out=NativeData::record_slots(*view.payload,*record)[slot].member;
            return status;
        }
        if(view.kind==Kind::Union){
            const auto* record=NativeData::record_at(*view.payload,view.id);
            if(!record)return Status::Error;
            if(index==0){
                if(std::get<UnionSpec>(NativeData::node_spec(*view.payload,record->node)).id_policy!=UnionIdPolicy::ReserveZero)
                    return Status::Unsupported;
                out=0;return Status::Ok;
            }
            if(index!=1)return Status::NotFound;
            std::optional<MemberId> active;
            status=NativeData::active_union_member(*view.payload,view.id,active,budget);
            if(status!=Status::Ok)return status;
            if(!active)return Status::NotFound;
            out=*active;return Status::Ok;
        }
        if(view.kind==Kind::Bitmask){
            const BitmaskSpec* mask=nullptr;std::uint64_t bits=0;
            status=NativeData::mask_value(*view.payload,view.id,{},mask,bits,budget);
            if(status!=Status::Ok)return status;
            if(index>=mask->bound)return Status::NotFound;
            out=static_cast<MemberId>(index);return Status::Ok;
        }
        if(view.kind==Kind::Bitset){
            const auto* record=NativeData::record_at(*view.payload,view.id);
            if(!record)return Status::Error;
            return NativeData::bitfield_by_index(*view.payload,*record,index,out,budget);
        }
        if(view.kind==Kind::String8 || view.kind==Kind::String16){
            std::size_t size=0;status=item_count(size,budget);if(status!=Status::Ok)return status;
            if(index>=size)return Status::NotFound;
            if(index>=self_id)return Status::LimitExceeded;
            out=static_cast<MemberId>(index);return Status::Ok;
        }
        if(view.kind==Kind::Sequence || view.kind==Kind::Array || view.kind==Kind::Map) {
            status=budget.charge(1,1,0);if(status!=Status::Ok) return status;
            const auto count=NativeData::collection_size(*view.payload,view.id);
            if(!count || index>=*count) return Status::NotFound;
            if(index>=self_id) return Status::LimitExceeded;
            out=static_cast<MemberId>(index);return Status::Ok;
        }
        if(is_primitive(view.kind)||view.kind==Kind::Enum){
            status=budget.charge(1,1,0);if(status!=Status::Ok) return status;
            if(index) return Status::NotFound;
            out=self_id;return Status::Ok;
        }
        return Status::Unsupported;
    }

Status BindingDataReference::item_count(std::size_t& out,OperationBudget& budget) const noexcept {
        View view{};auto status=inspect(view);
        if(status!=Status::Ok) return status;
        if(is_primitive(view.kind)||view.kind==Kind::Enum){
            status=budget.charge(1,1,0);if(status!=Status::Ok) return status;
            out=1;return Status::Ok;
        }
        if(view.kind==Kind::String8 || view.kind==Kind::String16){
            status=budget.charge(1,0,0);if(status!=Status::Ok)return status;
            out=view.kind==Kind::String8?std::get<NativeData::Text8>(view.payload->value).size():
                std::get<NativeData::Text16>(view.payload->value).size();
            return Status::Ok;
        }
        if(const auto* root=std::get_if<Root>(&owner_)) return (*root)->item_count({},out,budget);
        return std::get<Lease>(owner_)->item_count({},out,budget);
    }

Status BindingDataReference::read_values(MemberId id,Kind kind,OperationBudget& budget,
                       std::vector<ValueInput>& out) const noexcept {
        ValueSelector path;const auto status=collection_selector(id,path,budget);
        if(status!=Status::Ok) return status;
        if(const auto* root=std::get_if<Root>(&owner_)) return (*root)->read_collection_as(path,kind,budget,out);
        return std::get<Lease>(owner_)->read_collection_as(path,kind,budget,out);
    }

Status BindingDataReference::write_values(MemberId id,const std::vector<ValueInput>& input,OperationBudget& budget) noexcept {
        ValueSelector path;const auto status=collection_selector(id,path,budget);
        if(status!=Status::Ok) return status;
        if(auto* root=std::get_if<Root>(&owner_)) return (*root)->replace_collection(path,input,budget);
        return std::get<Lease>(owner_)->replace_collection(path,input,budget);
    }

Status BindingDataReference::measure_bulk(MemberId id,BulkRequest request,std::size_t& needed,OperationBudget& budget) const noexcept {
        ValueSelector path;const auto status=collection_selector(id,path,budget);
        if(status!=Status::Ok) return status;
        if(const auto* root=std::get_if<Root>(&owner_)) return (*root)->measure_bulk(path,request,needed,budget);
        return std::get<Lease>(owner_)->measure_bulk(path,request,needed,budget);
    }

Status BindingDataReference::read_collection_block(MemberId id,BulkRequest request,MutableByteView output,
                                 BulkResult& result,OperationBudget& budget) const noexcept {
        ValueSelector path;const auto status=collection_selector(id,path,budget);
        if(status!=Status::Ok) return status;
        if(const auto* root=std::get_if<Root>(&owner_)) return (*root)->read_collection_block(path,request,output,result,budget);
        return std::get<Lease>(owner_)->read_collection_block(path,request,output,result,budget);
    }

Status BindingDataReference::write_collection_block(MemberId id,BulkRequest request,ByteView input,
                                  OperationBudget& budget) noexcept {
        ValueSelector path;const auto status=collection_selector(id,path,budget);
        if(status!=Status::Ok) return status;
        if(auto* root=std::get_if<Root>(&owner_)) return (*root)->write_collection_block(path,request,input,budget);
        return std::get<Lease>(owner_)->write_collection_block(path,request,input,budget);
    }

Status BindingDataReference::loan(MemberId id,LoanMode mode,BindingDataReference& out,OperationBudget& budget) noexcept {
        ValueSelector path;auto status=selector(id,path,budget);
        if(status!=Status::Ok) return status;
        if(path.path.empty() || out) return Status::Precondition;
        status=budget.charge(1,1,sizeof(LoanLease));
        if(status!=Status::Ok) return status;
        try {
            auto next=std::make_shared<LoanLease>();
            if(auto* root=std::get_if<Root>(&owner_)) status=(*root)->loan(path,mode,*next,budget);
            else status=std::get<Lease>(owner_)->loan(path,mode,*next,budget);
            if(status==Status::Ok) out.owner_=std::move(next);
            return status;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

Status BindingDataReference::return_loan(BindingDataReference& child) noexcept {
        auto* lease=std::get_if<Lease>(&child.owner_);
        if(!lease) return Status::Precondition;
        Status status=Status::Precondition;
        if(auto* root=std::get_if<Root>(&owner_)) status=(*root)->return_loan(**lease);
        else if(auto* parent=std::get_if<Lease>(&owner_)) status=(*parent)->return_loan(**lease);
        if(status==Status::Ok) child.owner_=std::monostate{};
        return status;
    }

Status BindingDataReference::read_complex_copy(MemberId id,OperationBudget& budget,BindingDataReference& out) const noexcept {
        ValueSelector path;const auto selected=selector(id,path,budget);
        if(selected!=Status::Ok) return selected;
        NativeData candidate;
        const auto* root=std::get_if<Root>(&owner_);
        const auto status=root?(*root)->read_complex_copy(path,budget,candidate):
            std::get<Lease>(owner_)->read_complex_copy(path,budget,candidate);
        return status==Status::Ok?make_root(std::move(candidate),budget,out):status;
    }

Status BindingDataReference::write_complex_copy(MemberId id,const BindingDataReference& source,OperationBudget& budget) noexcept {
        const auto* owning_source=std::get_if<Root>(&source.owner_);
        const auto* leased_source=std::get_if<Lease>(&source.owner_);
        if((!owning_source || !*owning_source) && (!leased_source || !*leased_source))return Status::Precondition;
        ValueSelector path;
        const auto selected=selector(id,path,budget);
        if(selected!=Status::Ok)return selected;
        NativeData detached;
        const NativeData* input=owning_source?owning_source->get():nullptr;
        if(!input){
            // 활성 loan은 먼저 독립 사본을 만든다. 입력 lease 또는 권한을 대상에 이전하지 않는다.
            const auto copied=(*leased_source)->clone(budget,detached);
            if(copied!=Status::Ok)return copied;
            input=&detached;
        }
        // 대상의 기존 allocator/loan 및 동일 schema 규칙으로 완성 후보를 발행한다.
        if(auto* root=std::get_if<Root>(&owner_))return (*root)->write_complex_copy(path,*input,budget);
        return std::get<Lease>(owner_)->write_complex_copy(path,*input,budget);
    }

Status BindingDataReference::clone(OperationBudget& budget,BindingDataReference& out) const noexcept {
        NativeData copy;
        Status status=Status::Precondition;
        if(const auto* root=std::get_if<Root>(&owner_))status=(*root)->clone(budget,copy);
        else if(const auto* lease=std::get_if<Lease>(&owner_)){
            // 활성 복합 loan을 같은 권한으로 읽고 새 독립 root에만 발행한다.
            // 읽기 전용 loan 자체는 계속 읽기 전용이며 만료 loan에서 복사하지 않는다.
            status=(*lease)->clone(budget,copy);
        }
        return status==Status::Ok?make_root(std::move(copy),budget,out):status;
    }

Status BindingDataReference::insert_map(const MapKey& key,const ValueInput& value,OperationBudget& budget) noexcept {
    if(auto* root=std::get_if<Root>(&owner_))return (*root)->insert_map({},key,value,budget);
    if(auto* loan=std::get_if<Lease>(&owner_))return (*loan)->insert_map({},key,value,budget);
    return Status::Precondition;
}

Status BindingDataReference::edit_text_unit(MemberId id,const ValueInput* value,OperationBudget& budget) noexcept {
    auto* state=writable_state();if(!state)return Status::Precondition;
    if(state->revision==(std::numeric_limits<std::uint64_t>::max)())return Status::LimitExceeded;
    auto& payload=*state->payload;
    const auto edit=[&](auto& text)->Status {
        using Storage=std::decay_t<decltype(text)>;
        using Char=typename Storage::value_type;
        constexpr bool narrow=std::is_same_v<Char,char>;
        if(id>=text.size())return Status::NotFound;
        Char replacement{};
        if(value){
            const auto* raw=std::get_if<std::uint64_t>(&value->scalar);
            if(!raw || *raw>(narrow?255u:65535u) || !*raw ||
               value->kind!=(narrow?Kind::Char8:Kind::Char16))return Status::InvalidArgument;
            replacement=static_cast<Char>(*raw);
        }
        const auto n=text.size();
        if(n>((std::numeric_limits<std::size_t>::max)()-1)/(3*sizeof(Char)))return Status::LimitExceeded;
        const auto st=budget.charge(1+3*n,n,n*sizeof(Char));if(st!=Status::Ok)return st;
        Storage candidate(text,text.get_allocator());
        if(value)candidate[id]=replacement;
        else candidate.erase(id,1);
        const std::basic_string_view<Char> view(candidate.data(),candidate.size());
        if constexpr(narrow){
            if(!valid_utf8_no_nul(view))return Status::InvalidArgument;
        }else if(!valid_utf16_no_nul(view))return Status::InvalidArgument;
        text.swap(candidate);++state->revision;return Status::Ok;
    };
    try{
        if(payload.kind==Kind::String8)return edit(std::get<NativeData::Text8>(payload.value));
        if(payload.kind==Kind::String16)return edit(std::get<NativeData::Text16>(payload.value));
        return Status::Unsupported;
    }catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(const std::length_error&){return Status::LimitExceeded;}
     catch(...){return Status::Error;}
}

Status BindingDataReference::clear(ClearMode mode,MemberId id,OperationBudget& budget) noexcept {
    ValueSelector path;
    if(mode==ClearMode::Value){
        View view{};
        auto st=inspect(view);if(st!=Status::Ok)return st;
        if((view.kind==Kind::String8 || view.kind==Kind::String16) && id!=self_id)
            return edit_text_unit(id,nullptr,budget);
        if(view.kind==Kind::Bitmask && id!=self_id)return write(id,{Kind::Boolean,false},budget);
        if(view.kind==Kind::Bitset){
            ValueInput old{};
            st=read(id,old,budget);if(st!=Status::Ok)return st;
            if(std::holds_alternative<bool>(old.scalar))old.scalar=false;
            else if(std::holds_alternative<std::int64_t>(old.scalar))old.scalar=std::int64_t{0};
            else if(std::holds_alternative<std::uint64_t>(old.scalar))old.scalar=std::uint64_t{0};
            else return Status::Error;
            return write(id,old,budget);
        }
        st=make_selector(view,id,path,budget);if(st!=Status::Ok)return st;
    }else if(id!=self_id)return Status::InvalidArgument;
    if(auto* root=std::get_if<Root>(&owner_))return (*root)->clear(mode,path,budget);
    if(auto* loan=std::get_if<Lease>(&owner_))return (*loan)->clear(mode,path,budget);
    return Status::Precondition;
}

Status BindingDataReference::equals(const BindingDataReference& other,bool& out,OperationBudget& budget) const noexcept {
    const auto resolve=[](const BindingDataReference& ref,const NativeData::StorageState*& state,
                          const NativeData::LoanRecord*& active){
        if(const auto* root=std::get_if<Root>(&ref.owner_)){
            if(!*root || !NativeData::available((*root)->state_))return Status::Precondition;
            state=(*root)->state_.get();return Status::Ok;
        }
        const auto* lease=std::get_if<Lease>(&ref.owner_);
        if(!lease || !*lease || !(active=(*lease)->active()))return Status::Precondition;
        state=(*lease)->control_.get();return Status::Ok;
    };
    const NativeData::StorageState *left=nullptr,*right=nullptr;
    const NativeData::LoanRecord *lhs=nullptr,*rhs=nullptr;
    auto st=resolve(*this,left,lhs);if(st!=Status::Ok)return st;
    st=resolve(other,right,rhs);if(st!=Status::Ok)return st;
    return NativeData::equal_payload(*left,*right,out,budget,lhs,rhs);
}

Status BindingDataReference::erase_optional(MemberId id,OperationBudget& budget) noexcept {
        ValueSelector path;const auto status=selector(id,path,budget);
        if(status!=Status::Ok) return status;
        if(auto* root=std::get_if<Root>(&owner_)) return (*root)->erase(path,budget);
        return std::get<Lease>(owner_)->erase(path,budget);
    }

Status BindingDataReference::resize(std::size_t count,OperationBudget& budget) noexcept {
        if(auto* root=std::get_if<Root>(&owner_)) return (*root)->resize({},count,budget);
        if(auto* loan=std::get_if<Lease>(&owner_)) return (*loan)->resize({},count,budget);
        return Status::Precondition;
    }

} // namespace dds::xtypes::detail
