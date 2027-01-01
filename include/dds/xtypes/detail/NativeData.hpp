// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "ValueLayout.hpp"
#include "ScalarValue.hpp"
#include "FixedScalarStorage.hpp"
#include "TypeView.hpp"
#include "TypedBlock.hpp"
#include <string>
#include <string_view>
#include "SampleStorageAllocator.hpp"
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <charconv>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace dds::xtypes::detail {

enum class AddressKind { Root, MemberSlot, CollectionIndex, MapEntry, UnionBranch, Discriminator };
// 표본 내부 주소이며 DDS instance handle과 다르다. epoch는 root revision으로 검증한다.
struct ValueAddress { std::uint64_t storage_id,instance_id; AddressKind kind; std::uint64_t selector,epoch; };
struct MemberSelector { MemberId id; };
struct IndexSelector { std::uint64_t index; };
struct MapKey { Kind kind; ScalarValue value; };
struct DiscriminatorSelector {};
using SelectorStep=std::variant<MemberSelector,IndexSelector,MapKey,DiscriminatorSelector>;
struct ValueSelector { std::vector<SelectorStep> path; };
struct ValueInput { Kind kind; ScalarValue scalar; };
enum class WriteIntentKind { Existing,OptionalCreate,Append,MapInsert,UnionSelect };
enum class ClearMode { Value,All,NonKey };
// 값 변경 권한 자체가 아니라 revision에 묶인 검증 가능한 쓰기 계획.
struct WriteIntent {
    WriteIntentKind kind;
    std::uint64_t storage_id,parent_instance_id,epoch;
    ValueSelector selector;
};
enum class MemberLookupMode { ExistingOnly,AllowInsertReservation };
// native handle은 public MemberId 단독으로 재사용할 수 없다. serial=0은 무저장 기존 handle.
struct DataMemberHandle { std::uint64_t storage_id,view_id,serial,epoch; MemberId public_id; };
struct RuntimeMemberInfo {
    DataMemberHandle handle;TypeRef declared_type;
    std::optional<MemberId> declaration_id;
    bool present,key,optional;
};
struct InitialValue { ValueSelector selector; ValueInput value; };
using InitialValues=std::vector<InitialValue>;
// native 확장: 위치와 MemberId를 혼동하지 않도록 일반 InitialValues와 분리한다.
struct BitfieldInitialValue {ValueSelector selector;std::uint32_t position;ValueInput value;};
using BitfieldInitialValues=std::vector<BitfieldInitialValue>;
struct DataAccessLimits { std::size_t max_live_instances,max_lookup_tokens,max_live_loans,max_storage_bytes; };
struct DataStorageUsage { std::size_t live_instances,lookup_tokens,live_loans,charged_bytes; std::size_t peak_charged_bytes=0; };
enum class LoanMode { ReadOnly,ReadWrite };
enum class LoanPhase { Active,Suspended,Revoked,Returned };
struct LoanToken { std::uint64_t storage_id,view_id,parent_view_id,serial; };

class ConstBoundAccess;
class LoanLease;
class StagedWrite;
class DynamicDecoder;

/**
 * @brief 불변 ValueLayout과 실제 표본 값 및 접근 권한을 연결하는 root.
 * @note scalar/text, compound/collection, loan 및 stage의 현재 구현 경계는 동일 root authority를 사용한다.
 *       전체 표준 적합성과 실행 검증은 별도 게이트에서 확인한다.
 *       동일 authority의 읽기/쓰기/이동/소멸은 외부에서 직렬화해야 한다.
 */
class NativeData final {
public:
    NativeData() noexcept=default;
    NativeData(const NativeData&)=delete;
    NativeData& operator=(const NativeData&)=delete;
    // root 이동은 권한을 이전한다. 대상의 이전 권한은 회수한다.
    NativeData(NativeData&& other) noexcept;
    NativeData& operator=(NativeData&& other) noexcept;
    ~NativeData() noexcept;

    /**
     * @brief 기본값 또는 명시 초기값으로 표본을 생성한다.
     * @param layout 검증된 불변 layout
     * @param initial 스칼라는 빈 selector의 단일 값, 구조체는 선언 MemberId 경로,
     *                컬렉션 원소는 IndexSelector, 복합 원소의 하위 멤버는 혼합 경로.
     * @note 시퀀스 초기 extent는 최대 명시 인덱스+1, 배열은 선언 extent 유지.
     *       누락 원소는 선언 기본값; 중복/잘못된 경로는 실패. 명시 하위 경로의 optional compound는 생성.
     * @param limits 소유자 자원 제한
     * @param budget 누적 작업량
     * @param out 성공 시에만 교체되는 root
     * @return 실패 시 기존 root와 접근 권한을 보존한다.
     */
    static Status create(const ValueLayout& layout,const InitialValues& initial,
                         DataAccessLimits limits,OperationBudget& budget,NativeData& out) noexcept;

    // 기본 표본을 비공개 root로 만든 뒤 명시 bitfield 초기값을 모두 적용한다.
    // duplicate는 실제 instance/position으로 검증; 실패 시 기존 out 및 authority 보존.
    static Status create_with_bitfields(const ValueLayout& layout,const InitialValues& initial,
                                         const BitfieldInitialValues& bits,DataAccessLimits limits,
                                         OperationBudget& budget,NativeData& out) noexcept;
    // 빈 selector는 scalar 자체이며 합성 MemberId를 만들지 않는다.
    Status read(const ValueSelector& selector,ValueInput& out,OperationBudget& budget) const noexcept;

    // 검증된 후보만 발행하며 실패 시 값과 revision을 변경하지 않는다.
    Status write(const ValueSelector& selector,const ValueInput& input,OperationBudget& budget) noexcept;

    // root text의 동기 view 입력을 같은 소유 계정의 checked 후보에 복사한다.
    // view를 보존하지 않으며 예산·문자 검증·revision 실패 시 현재 값을 유지한다.
    template<class Char>
    Status write_root_text(std::basic_string_view<Char> input,OperationBudget& budget) noexcept {
        static_assert(std::is_same_v<Char,char> || std::is_same_v<Char,char16_t>);
        if(!available(state_))return Status::Precondition;
        if(state_->revision==(std::numeric_limits<std::uint64_t>::max)())return Status::LimitExceeded;
        const auto status=write_text_value(*state_->payload,input,budget);
        if(status==Status::Ok)++state_->revision;
        return status;
    }

    // scalar root는 0, 현재 단일 collection root는 1을 instance ID로 사용한다.
    // 원소 selector와 instance ID는 DDS MemberId 및 DDS instance handle과 다르다.
    Status resolve_existing(const ValueSelector& selector,ValueAddress& out,
                            OperationBudget& budget) const noexcept;

    /**
     * @brief 현재 표본을 변경하지 않고 scalar 쓰기 의도를 해소한다.
     * @note append는 정확히 sequence 끝, map 삽입은 존재하지 않는 유효 key만.
     *       후보 selector 복제는 누적 budget을 차감한 후 발행한다.
     */
    Status resolve_for_write(const ValueSelector& selector,WriteIntent& out,
                             OperationBudget& budget) const noexcept;
    // 발행 직전 storage/revision/경로/의도를 모두 재검사한다.
    Status apply_write(const WriteIntent& intent,const ValueInput& input,OperationBudget& budget) noexcept;

    // 기존 member handle과 명시 예약을 같은 storage/revision에서 검증한다.
    Status member_by_index(std::uint64_t index,MemberLookupMode mode,OperationBudget& budget,DataMemberHandle& out) noexcept;
    Status member_by_name(std::string_view name,MemberLookupMode mode,OperationBudget& budget,DataMemberHandle& out) noexcept;
    Status describe_member(const DataMemberHandle& handle,OperationBudget& budget,RuntimeMemberInfo& out) const noexcept;
    Status resolve_member(const DataMemberHandle& handle,OperationBudget& budget,ValueSelector& out) const noexcept;
    Status write_member(const DataMemberHandle& handle,const ValueInput& input,OperationBudget& budget) noexcept;

    // native Map name 문법: canonical decimal, UTF-8 및 UTF-16 무손실 변환.
    // locale, whitespace, leading zero, '+' 및 '-0'을 허용하지 않는다.
    static Status validate_map_key(const TypeRef& type,const MapKey& key,OperationBudget& budget) noexcept;
    static Status parse_map_key(const TypeRef& type,std::string_view text,OperationBudget& budget,MapKey& out) noexcept;
    static Status format_map_key(const TypeRef& type,const MapKey& key,OperationBudget& budget,std::string& out) noexcept;

    // 복제는 layout을 공유하지만 독립된 값/owner 장부/storage ID를 갖는다.
    Status clone(OperationBudget& budget,NativeData& out) const noexcept;

    // 동일 layout의 값 복사는 root 및 대상 allocator를 교체하지 않는다.
    // leaf는 기존 checked read/write, compound는 기존 단일 후보 발행을 사용한다.
    Status copy_same_layout(const NativeData& source,OperationBudget& budget) noexcept;

    // 복합 copy는 동일 선언 snapshot에서만 허용한다. assignability 변환은 WP06.
    Status read_complex_copy(const ValueSelector& selector,OperationBudget& budget,NativeData& out) const noexcept;
    Status write_complex_copy(const ValueSelector& selector,const NativeData& source,OperationBudget& budget) noexcept;

    // 동일 선언 snapshot의 실제 값만 비교한다. 내부 ID/registry tombstone은 비교하지 않는다.
    Status equals(const NativeData& other,bool& out,OperationBudget& budget) const noexcept;

    // root/중첩 구조체/컬렉션의 실제 원소 수를 공통 해소한다.
    Status item_count(const ValueSelector& selector,std::size_t& out,OperationBudget& budget) const noexcept;
    Status resize(const ValueSelector& selector,std::uint64_t count,OperationBudget& budget) noexcept;

    /**
     * @brief 현재 존재하는 typed block의 지정 범위에 필요한 원소 수를 계산한다.
     * @note exact kind만 지원한다. 바이트 크기가 아닌 원소 수이며 실패 시 out을 유지한다.
     */
    Status measure_bulk(const ValueSelector& selector,BulkRequest request,std::size_t& out,
                        OperationBudget& budget) const noexcept;

    /**
     * @brief 전체 컬렉션을 caller-owned 값 목록으로 반환한다.
     * @note 현재 exact-kind 고정 스칼라만 지원한다. 출력 allocation은 owner cap 외부이며
     *       논리적 처리량으로 제한한다. 전체 후보 준비 후 swap하여 실패 시 기존 out을 보존한다.
     */
    Status read_collection_as(const ValueSelector& selector,Kind kind,OperationBudget& budget,
                              std::vector<ValueInput>& out) const noexcept;

    /**
     * @brief 같은 owner 장부에서 전체 typed block 교체 후보를 구성한다.
     * @note 고정 배열은 동일 extent, sequence는 선언 bound를 유지한다.
     *       오류 시 값/크기/revision 및 기존 접근자 권한을 변경하지 않는다.
     */
    Status replace_collection(const ValueSelector& selector,const std::vector<ValueInput>& input,
                              OperationBudget& budget) noexcept;

    /**
     * @brief 현재 root typed collection의 native bytes를 호출자 버퍼에 복사한다.
     * @param output 실제 유효한 외부 바이트 버퍼 (capacity는 bytes)
     * @note 결과 원소 수는 성공 시에만 변경. 출력 범위와 result/budget/authority
     *       객체는 서로 겹치지 않아야 한다. CDR 또는 endian 변환 API가 아니다.
     */
    Status read_collection_block(const ValueSelector& selector,BulkRequest request,
                                 MutableByteView output,BulkResult& result,OperationBudget& budget) const noexcept;

    /**
     * @brief 이미 존재하는 원소 범위를 정확한 native holder bytes로 교체한다.
     * @note 입력 크기는 count*holder width와 동일해야 한다. 크기 변경은 resize/replace.
     *       실패 시 원본 및 revision 보존. 빈 범위 성공은 revision을 변경하지 않는다.
     */
    Status write_collection_block(const ValueSelector& selector,BulkRequest request,
                                  ByteView input,OperationBudget& budget) noexcept;

    // Optional 멤버 제거. 부재 상태는 멱등 성공이며 revision을 변경하지 않는다.
    // 명시적 insert preview. 일반 write는 이미 존재하는 key만 수정한다.
    Status insert_map(const ValueSelector& selector,const MapKey& key,const ValueInput& input,
                      OperationBudget& budget) noexcept;
    // 복합 값의 기본 subtree 생성은 same-owner 미발행 후보에서 완료한다.
    // native discriminator와 branch ID를 독립 전달하여 PSM 숫자 충돌을 피한다.
    Status union_active_member(const ValueSelector& selector,std::optional<MemberId>& out,
                               OperationBudget& budget) const noexcept;
    Status write_union_branch(const ValueSelector& selector,MemberId member,
                              const ValueInput& discriminator,const ValueInput& input,
                              OperationBudget& budget) noexcept;
    Status select_union(const ValueSelector& selector,const ValueInput& input,
                        OperationBudget& budget) noexcept;
    Status insert_map_child(const ValueSelector& selector,const MapKey& key,
                            OperationBudget& budget) noexcept;
    // Optional 존재 여부는 변경 없이 검사하고 명시 ensure만 기본값을 생성한다.
    Status optional_present(const ValueSelector& selector,bool& out,OperationBudget& budget) const noexcept;
    Status ensure_optional(const ValueSelector& selector,OperationBudget& budget) noexcept;
    // Clear는 성공한 same-owner 후보만 발행한다.
    Status clear(ClearMode mode,const ValueSelector& selector,OperationBudget& budget) noexcept;
    Status erase(const ValueSelector& selector,OperationBudget& budget) noexcept;

    // Native 전용: 절대 bitfield 위치 접근. PSM MemberId 계약과 독립적이다.
    // Bitmask flag와 holder 값은 동일 scalar 저장을 사용한다.
    Status read_bitmask_flag(const ValueSelector& path,std::uint32_t position,bool& out,OperationBudget& budget) const noexcept;
    Status bitmask_flag_by_name(const ValueSelector& path,std::string_view name,std::uint32_t& out,OperationBudget& budget) const noexcept;
    Status bitmask_item_count(const ValueSelector& path,std::size_t& out,OperationBudget& budget) const noexcept;
    Status write_bitmask_flag(const ValueSelector& path,std::uint32_t position,bool enabled,OperationBudget& budget) noexcept;
    Status read_bitfield(const ValueSelector& path,std::uint32_t position,ValueInput& out,
                         OperationBudget& budget) const noexcept;
    Status write_bitfield(const ValueSelector& path,std::uint32_t position,const ValueInput& input,
                          OperationBudget& budget) noexcept;
    Status bind_read(const ValueLayout&,ConstBoundAccess&) const noexcept;
    Status begin_write(const ValueLayout&,StagedWrite&,OperationBudget&) noexcept;
    Status loan(const ValueSelector&,LoanLease&,OperationBudget&) noexcept;
    Status loan(const ValueSelector&,LoanMode,LoanLease&,OperationBudget&) noexcept;
    Status return_loan(LoanLease&) noexcept;

    // 실제 allocator 요청 바이트의 순간값. scalar에는 compound instance가 없다.
    Status storage_usage(DataStorageUsage& out) const noexcept;
    ValueLayout layout() const noexcept;
    explicit operator bool() const noexcept;

private:
    friend class BindingDataReference;
    friend class ConstBoundAccess;
    friend class LoanLease;
    friend class StagedWrite;
    friend class NativeConversion;
    friend class DynamicDecoder;
    friend class GraphReader;
    static constexpr std::size_t inline_decode_fields=8;
    template<class T>
    Status commit_native_scalars(const ValueLayout&,const T*,std::size_t,std::size_t,OperationBudget&) noexcept;
    Status commit_octet_array(const ValueLayout&,ByteView,OperationBudget&) noexcept;
    Status commit_decoded_scalars(const ValueLayout&,const ValueInput*,std::size_t,OperationBudget&) noexcept;
    Status begin_decode(const ValueLayout&,StagedWrite&,OperationBudget&) noexcept;
    // 완전 교체 primitive root decode만 count를 전달한다. 일반 Edit/Graph는 복제 경로 유지.
    Status begin_decode_collection(const ValueLayout&,std::size_t count,StagedWrite&,OperationBudget&) noexcept;
    // exact leaf decode의 완전히 검증된 wire extent를 가진 새 값만 전달한다.
    Status begin_decode_leaf(const ValueLayout&,const ValueInput&,StagedWrite&,OperationBudget&) noexcept;
    Status begin_stage(const ValueLayout&,StagedWrite&,OperationBudget&,bool decode,
                       std::optional<std::size_t> replacement_count={},
                       const ValueInput* replacement_leaf=nullptr,
                       bool exact_aggregate=false,bool conversion=false) noexcept;

    // String8/16, 문자열 collection 및 map key의 공통 native 저장 연산.
    // 같은 owner의 지역 후보를 검증한 후 교체하며 CDR 바이트 처리는 하지 않는다.
    template<class Char>
    struct StringSampleStorage {
        static_assert(std::is_same_v<Char,char> || std::is_same_v<Char,char16_t>);
        using View=std::basic_string_view<Char>;
        using Value=std::basic_string<Char>;
        using Storage=std::basic_string<Char,std::char_traits<Char>,SampleStorageAllocator<Char>>;

        // 기본값 view는 원본 불변 TypeRef가 보유한 metadata에 귀속된다.
        // ref steps를 사용해 상위 누적 작업량에도 소비를 반영할 수 있게 한다.
        static std::optional<View> default_for(const TypeRef& type,std::size_t& steps) {
            const auto metadata=type.metadata();
            if (std::holds_alternative<AliasSpec>(type.spec()) && metadata && metadata->parts().defaults) {
                const auto selected=metadata->parts().defaults->lookup_alias_with_budget(type.node(),steps);
                if (selected.kind==MemberDefaultKind::Unknown) return std::nullopt;
                if (selected.kind==MemberDefaultKind::AliasDefault)
                    return View(std::get<Value>(*selected.value));
            }
            return View{};
        }
    };

    using Text8=StringSampleStorage<char>::Storage;
    using Text16=StringSampleStorage<char16_t>::Storage;
    // root Structure는 fixed scalar/text 필드를 조밀하게 저장한다.
    // 문자열 객체 자체는 슬롯에 위치하며 동적 문자 버퍼만 같은 owner 장부에서 할당한다.
    // immutable layout 및 공통 root authority를 유지한다.
    struct ChildInstance { std::uint64_t id; };
    using FieldValue=std::variant<FixedScalarValue,Text8,Text16,ChildInstance>;
    struct AggregateValueSlots {
        struct Field {
            std::uint32_t resolved_node=0;
            std::optional<FieldValue> value;
            MemberId map_id=0; // only meaningful on a Map key, never serialized
        };
        using Fields=std::vector<Field,SampleStorageAllocator<Field>>;
        explicit AggregateValueSlots(const SampleStorageAllocator<std::byte>& account);
        Fields fields;
    };
    // 문자열 컬렉션은 원소별 variant/child ID가 아닌 하나의 정확한 문자열 vector.
    // vector 및 각 문자열의 동적 buffer는 동일 owner allocator에 귀속된다.
    template<class Char> using TextValues=std::vector<typename StringSampleStorage<Char>::Storage,
        SampleStorageAllocator<typename StringSampleStorage<Char>::Storage>>;
    struct TextCollection {
        std::uint32_t declared,resolved;
        std::variant<TextValues<char>,TextValues<char16_t>> values;
        TextCollection(std::uint32_t d,std::uint32_t r,Kind kind,const SampleStorageAllocator<std::byte>& owner);
        std::size_t size() const noexcept;
    };
    struct InstanceRecord {
        explicit InstanceRecord(const SampleStorageAllocator<std::byte>& account,
                                std::uint32_t layout_node=0,std::size_t logical_depth=1);
        std::uint32_t node;
        std::size_t depth;
        std::uint64_t parent_id=0;
        std::uint64_t identity=1;
        bool alive=true;
        // Edit-stage only. One-based index into the immutable original registry.
        std::size_t origin_slot=0;
        AggregateValueSlots aggregate;
        // collection record에는 aggregate 필드가 없으며 동일 owner typed block만 활성화한다.
        std::optional<TypedBlock> block;
        // 복합 원소는 동일 flat registry의 ID만 저장. 빈 sequence도 활성 optional로 구별.
        using Elements=std::vector<std::uint64_t,SampleStorageAllocator<std::uint64_t>>;
        std::optional<Elements> elements;
        std::optional<TextCollection> text;
        // Map은 기존 owner 필드 vector를 [key,value] 쌍으로 재사용한다.
        // 명시적인 map shape tag로 선언 멤버 slot과 혼동하지 않는다.
        struct MapShape {std::uint32_t key,value;};
        std::optional<MapShape> map;
        // 정렬된 key 순서 → 삽입 순서 ordinal. key 값은 중복 보유하지 않는다.
        using MapIndex=std::vector<std::size_t,SampleStorageAllocator<std::size_t>>;
        std::optional<MapIndex> map_index;
        // discriminator와 활성 선언 slot은 하나의 후보에서만 변경한다.
        // selected=false는 아직 공개되지 않은 초기화 후보에서만 허용된다.
        struct UnionShape {
            std::uint32_t declared,resolved;
            FixedScalarValue discriminator;
            std::optional<std::size_t> active;
            bool selected=false;
            bool explicit_initial=false;
        };
        std::optional<UnionShape> choice;
        // 논리 비트 위치 저장; CDR 및 C++ bit-field ABI가 아니다.
        using BitBytes=std::vector<std::uint8_t,SampleStorageAllocator<std::uint8_t>>;
        std::optional<BitBytes> bits;
    };
    // 원본 선언을 참조하고 한 가지 값만 보유한다. text의 allocator는 root 장부와 동일하다.
    struct PayloadState {
        PayloadState(ValueLayout layout_value,TypeRef resolved,Kind scalar_kind,
                     const SampleStorageAllocator<std::byte>& owner);
        ValueLayout layout;
        TypeRef resolved_type;
        Kind kind;
        std::variant<FixedScalarValue,Text8,Text16,TypedBlock,InstanceRecord> value;
        // The root is 1. Children remain sorted by monotonically issued ID.
        // Compaction changes physical positions only. UINT64_MAX is the exhausted sentinel.
        std::uint64_t next_child=2;
        MemberId next_map_id=0; // monotonic across erase, clear and payload replacement
        std::vector<InstanceRecord,SampleStorageAllocator<InstanceRecord>> children;
        std::size_t live_children=0;
        // Positive proof for this immutable structure layout, never a sample address.
        std::size_t exact_structure_steps=0;
        bool overlay=false;
    };
    // control은 root 소멸 이후 남을 수 있지만 payload를 보유하지 않는다.
    // 대여/단계/콜백의 실행 경계는 이후에도 동일 authority를 사용한다.
    struct LoanRecord {
        LoanToken token;
        std::uint64_t instance;
        std::uint32_t declared_node;
        LoanMode mode;
    };
    // Only a pending map insert owns a key. The normal slot allocator charges its text.
    struct MemberReservation {
        DataMemberHandle handle;
        std::optional<AggregateValueSlots::Field> map_key{};
    };
    struct SlotChange {
        std::uint64_t instance;
        std::size_t slot;
        AggregateValueSlots::Field replacement;
    };
    using SlotJournal=std::vector<SlotChange,SampleStorageAllocator<SlotChange>>;
    struct StorageState {
        StorageState(DataAccessLimits configured,SampleStorageAllocator<std::byte> owner,
                     std::shared_ptr<PayloadState> value);
        std::uint64_t storage_id=0,revision=1,next_serial=1;
        bool root_alive=true;
        std::optional<std::uint64_t> active_leaf_serial,active_stage_serial;
        std::size_t scoped_access_count=0;
        bool callback_active=false;
        DataAccessLimits limits;
        SampleStorageAllocator<std::byte> account;
        std::shared_ptr<PayloadState> payload;
        // stage handle은 control만 보유. revoke 시 후보도 즉시 회수한다.
        std::shared_ptr<PayloadState> staged_payload;
        std::optional<SlotJournal> edits;
        std::optional<TypedBlock> edited_block;
        std::uint64_t edited_instance=0;
        // stage에서 노출된 자식 ID는 abort 이후에도 재발급하지 않는다.
        std::uint64_t child_floor=2;
        bool stage_poisoned=false;
        // 활성 대여 경로만 보유한다. 뒤쪽이 active leaf, 앞쪽은 suspended.
        std::vector<LoanRecord,SampleStorageAllocator<LoanRecord>> loans;
        // Released shells only. No active control, token or public facade.
        static constexpr std::size_t cached_depth=4;
        std::shared_ptr<LoanLease> returned[cached_depth];
        std::vector<MemberReservation,SampleStorageAllocator<MemberReservation>> reservations;
    };

    // 국소 append journal. 공개된 기존 ID는 그대로 보존한다. 실패한 신규
    // record는 아직 외부에 노출되지 않았으므로 tail을 제거한다.
    // reserve로 증가한 capacity는 owner 장부에 남고 실제 allocation으로 계속 계산된다.
    // 호출자는 단일 authority를 독점하며 callback/loan 재진입을 허용하지 않는다.
    class AppendJournal final {
    public:
        explicit AppendJournal(PayloadState& payload,std::uint64_t sequence=0) noexcept;
        AppendJournal(const AppendJournal&)=delete;
        AppendJournal& operator=(const AppendJournal&)=delete;
        ~AppendJournal() noexcept;
        void commit() noexcept;
    private:
        PayloadState& payload_;
        std::uint64_t first_new_;
        std::size_t live_;
        std::uint64_t sequence_;
        std::size_t elements_;
        bool committed_=false;
    };

    // Flat registry: 자식의 destructor가 다른 자식 소유권을 재귀 해제하지 않는다.
    // ID는 이 root의 storage_id 안에서만 해석되며 registry 이동 후에도 안정적이다.
    static const InstanceRecord* record_at(const PayloadState& payload,std::uint64_t id) noexcept;
    static InstanceRecord* record_at(PayloadState& payload,std::uint64_t id) noexcept;
    static const TypedBlock* block_at(const PayloadState& payload,std::uint64_t id) noexcept;
    static TypedBlock* block_at(PayloadState& payload,std::uint64_t id) noexcept;
    // bound reader와 stage는 같은 child lookup을 사용한다. 삭제된 ID는 반환하지 않는다.
    static Status lookup_collection_child(const PayloadState& payload,std::uint64_t instance,
                                          std::uint64_t index,std::uint64_t& out,
                                          OperationBudget& budget) noexcept;
    // 기본 typed block과 복합 ID 배열은 동일 count 조회를 사용한다.
    static std::optional<std::size_t> collection_size(const PayloadState& payload,std::uint64_t id) noexcept;
    // 기존 불변 layout에서 원소 선언 및 alias 해소된 노드를 가져온다.
    // 구조체/배열/시퀀스 원소만 이번 범위; 문자열 원소/Map/Union은 후속.
    static Status collection_shape(const PayloadState& payload,std::uint32_t node,
                                   std::uint32_t& declared,std::uint32_t& resolved,
                                   bool& compound,OperationBudget& budget) noexcept;
    static Status count_instance(const PayloadState& payload,std::uint64_t id,std::size_t& out,
                                 OperationBudget& budget) noexcept;

    // Bitmask의 실제 holder를 찾아 read/write가 동일한 선언 bound를 사용하게 한다.
    static Status mask_value(const PayloadState& payload,std::uint64_t base,const ValueSelector& path,
                             const BitmaskSpec*& out,std::uint64_t& bits,OperationBudget& budget) noexcept;
    static Status mask_flag(const PayloadState& payload,std::uint64_t base,const ValueSelector& path,
                            std::uint32_t position,bool& out,OperationBudget& budget) noexcept;
    static Status mask_flag_name(const PayloadState& payload,std::uint64_t base,const ValueSelector& path,
                                 std::string_view name,std::uint32_t& out,OperationBudget& budget) noexcept;
    static Status mask_count(const PayloadState& payload,std::uint64_t base,const ValueSelector& path,
                             std::size_t& out,OperationBudget& budget) noexcept;
    // unnamed bit도 선언 bound 내에서는 보존한다. named set count와 별개이다.
    static Status set_mask_flag(PayloadState& payload,std::uint64_t base,const ValueSelector& path,
                                std::uint32_t position,bool enabled,OperationBudget& budget) noexcept;

    // 원본 Arena의 상속 chain을 budget 내에서 방문한다. 위치는 MemberId가 아니다.
    template<class Visitor>
    static Status visit_bitfields(const PayloadState& payload,const InstanceRecord& record,
                                  OperationBudget& budget,Visitor visitor) noexcept;
    // 명명된 선언 필드 수만 반환한다. 예약 gap은 포함하지 않는다.
    static Status bitfield_count(const PayloadState& payload,const InstanceRecord& record,
                                 std::size_t& out,OperationBudget& budget) noexcept;
    static Status bitfield_by_name(const PayloadState& payload,const InstanceRecord& record,
                                   std::string_view name,std::uint32_t& out,OperationBudget& budget) noexcept;
    static Status bitfield_by_index(const PayloadState& payload,const InstanceRecord& record,
                                    std::uint64_t index,std::uint32_t& out,OperationBudget& budget) noexcept;
    // 절대 논리 위치가 필드 시작점과 일치해야 한다.
    static Status locate_bitfield(const PayloadState& payload,const InstanceRecord& record,
                                  std::uint32_t position,const BitfieldSpec*& out,
                                  OperationBudget& budget) noexcept;
    static bool signed_holder(Kind kind) noexcept;
    static std::uint64_t field_mask(std::uint32_t width) noexcept;
    // 내장 정수 변환의 implementation-defined signed overflow를 피한다.
    static std::int64_t signed_bits(std::uint64_t value,std::uint32_t width) noexcept;
    // 읽기는 원본 holder Kind를 유지하고 output은 성공 시에만 변경한다.
    static Status read_bitfield_at(const PayloadState& payload,std::uint64_t id,std::uint32_t position,
                                   ValueInput& out,OperationBudget& budget) noexcept;
    // 정확한 holder와 실제 bit width를 모두 검사하고 차감 완료 후에만 저장한다.
    static Status write_bitfield_at(PayloadState& payload,std::uint64_t id,std::uint32_t position,
                                    const ValueInput& input,OperationBudget& budget) noexcept;

    static const std::vector<LayoutSlot>& record_slots(const PayloadState& payload,
                                                        const InstanceRecord& record) noexcept;
    // root/child의 동일 immutable layout 역색인을 사용한다.
    static Status find_slot(const PayloadState& payload,const InstanceRecord& record,
                            MemberId id,std::size_t& out,OperationBudget& budget) noexcept;
    // 이미 찾은 slot은 재검색하지 않는다. 초기 후보 및 일반 selector가 공유한다.
    static Status member_child(const PayloadState& payload,const InstanceRecord& record,
                               std::size_t slot,std::uint64_t& child) noexcept;
    // MemberSelector/IndexSelector가 섞인 경로를 실제 child ID로 반복 해소.
    // 선언 alias는 마지막 이동 시 원래 layout node를 유지한다.
    static Status follow_child(const PayloadState& payload,std::uint64_t current,
                               const SelectorStep& step,std::uint64_t& child,
                               std::uint32_t& declared,OperationBudget& budget) noexcept;
    static Status locate_instance(const PayloadState& payload,const ValueSelector& selector,
                                  std::uint64_t& out,std::uint32_t& declared,OperationBudget& budget,
                                  std::size_t length,std::uint64_t base=1) noexcept;
    static Status locate_member(const PayloadState& payload,const ValueSelector& selector,
                                std::uint64_t& instance,std::size_t& out,OperationBudget& budget,
                                std::size_t length=(std::numeric_limits<std::size_t>::max)(),
                                std::uint64_t base_instance=1) noexcept;
    // typed block API는 복합 원소 ID 배열을 raw bytes로 노출하지 않는다.
    static Status locate_block(const PayloadState& payload,const ValueSelector& selector,
                               std::uint64_t& id,OperationBudget& budget,
                               std::size_t length=(std::numeric_limits<std::size_t>::max)(),
                               std::uint64_t base_instance=1) noexcept;
    static TypeRef declared_type(const PayloadState& payload,std::uint32_t node);
    static Status locate_compound(const PayloadState& payload,std::uint64_t base_instance,
                                  const ValueSelector& selector,std::uint64_t& id,
                                  std::uint32_t& declared,OperationBudget& budget) noexcept;
    // root와 active loan은 동일한 typed vector를 읽는다. 후보 전체가 준비된 후에만
    // 호출자 소유 결과를 교체하며 작업량은 동일 누적 budget에서 차감한다.
    static Status read_owned_block(const TypedBlock& block_ref,Kind kind,OperationBudget& budget,
                                   std::vector<ValueInput>& out) noexcept;

    // PSM의 고정 원소 owning vector는 원본 typed holder에서 직접 복사한다.
    // Boolean의 vector<bool> 및 Char의 표현 차이는 값 단위 변환으로 처리한다.
    // 중간 ValueInput 배열 없이 호출자 결과 후보만 만들고 성공 시 swap한다.
    template<class T>
    static Status read_typed_block(const TypedBlock& block,Kind kind,OperationBudget& budget,
                                   std::vector<T>& out) noexcept {
        if(block.element_kind()!=kind) return Status::InvalidArgument;
        using Holder=std::conditional_t<std::is_same_v<T,bool> || std::is_same_v<T,char>,std::uint8_t,
                     std::conditional_t<std::is_same_v<T,char16_t>,std::uint16_t,T>>;
        const auto* values=std::get_if<TypedBlock::Values<Holder>>(&block.values_);
        if(!values) return Status::Error;
        const auto count=values->size();
        constexpr auto unit=sizeof(Holder)+sizeof(T);
        const auto max=(std::numeric_limits<std::size_t>::max)();
        if(count==max || count>max/unit) return Status::BudgetExceeded;
        const auto debit=budget.charge(1+count,count,count*unit);
        if(debit!=Status::Ok) return debit;
        try {
            std::vector<T> next;
            if constexpr(std::is_same_v<T,Holder>) next.assign(values->begin(),values->end());
            else {
                next.reserve(count);
                for(const auto& value:*values) next.push_back(static_cast<T>(value));
            }
            out.swap(next);return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

    // 동일 owner의 기존 replace 경로를 재사용한다. 원소마다 지역 전달값만
    // 구성하므로 전체 variant 목록을 만들지 않는다. 빈 입력도 Kind가 일치해야 한다.
    template<class T,Kind K>
    static Status replace_typed_block(TypedBlock& block,const std::vector<T>& input,
                                      OperationBudget& budget) noexcept {
        if(block.element_kind()!=K) return Status::InvalidArgument;
        // All octet patterns are valid. Fixed storage has its final extent
        // already. Keep the existing bulk and scalar budgets before publishing.
        if constexpr(K==Kind::Byte && std::is_same_v<T,std::uint8_t>){
            if(block.fixed_){
                const auto count=input.size();
                if(count!=block.limit_)return Status::LimitExceeded;
                auto* values=std::get_if<TypedBlock::Values<T>>(&block.values_);
                if(!values || values->size()!=count)return Status::Error;
                auto status=block.charge_elements(count,0,budget);
                if(status!=Status::Ok)return status;
                status=budget.charge(count,count,count);
                if(status!=Status::Ok)return status;
                std::copy(input.begin(),input.end(),values->begin());
                return Status::Ok;
            }
        }
        return block.replace(input.size(),[&](std::size_t i)->ValueInput {
            const T value=input[i];
            if constexpr(std::is_same_v<T,char>) return {K,std::uint64_t{static_cast<unsigned char>(value)}};
            else if constexpr(std::is_same_v<T,char16_t>) return {K,std::uint64_t{value}};
            else if constexpr(std::is_same_v<T,bool> || std::is_floating_point_v<T> || std::is_same_v<T,Binary128>) return {K,value};
            else if constexpr(std::is_signed_v<T>) return {K,static_cast<std::int64_t>(value)};
            else return {K,static_cast<std::uint64_t>(value)};
        },budget);
    }

    static Status read_native_block(const TypedBlock& block,BulkRequest request,MutableByteView output,
                                    BulkResult& result,OperationBudget& budget) noexcept;
    static Status write_native_block(TypedBlock& block,BulkRequest request,ByteView input,
                                     OperationBudget& budget) noexcept;
    static Status read_element(const TypedBlock& block,std::uint64_t index,ValueInput& out,
                               OperationBudget& budget) noexcept;
    static bool matches_slot(const PayloadState& payload,const InstanceRecord& record,
                             LayoutAddress address) noexcept;
    static const TypeSpec& field_spec(const PayloadState& payload,const AggregateValueSlots::Field& field) noexcept;
    static Status read_field(const PayloadState& payload,const InstanceRecord& record,std::size_t slot,
                             ValueInput& out,OperationBudget& budget) noexcept;
    static Status read_field_value(const PayloadState& payload,const AggregateValueSlots::Field& field,
                                   ValueInput& out,OperationBudget& budget) noexcept;
    static Status write_field(PayloadState& payload,InstanceRecord& record,std::size_t slot,
                              const ValueInput& input,OperationBudget& budget) noexcept;
    // 기존 구조체/문자열 저장 검증을 map의 key/value에도 적용한다.
    static Status write_fixed_field(PayloadState&,AggregateValueSlots::Field&,const TypeSpec&,
                                    Kind,const ScalarValue&,OperationBudget&) noexcept;
    static Status write_field_value(PayloadState& payload,AggregateValueSlots::Field& field,
                                   const SampleStorageAllocator<AggregateValueSlots::Field>& owner,
                                   Kind input_kind,const ScalarValue& input,OperationBudget& budget) noexcept;

    // 이미 존재하는 문자열은 기존 same-allocator 교체 helper를 사용한다.
    // 부재 문자열은 지역 후보에 모든 검증/할당을 끝낸 뒤에만 presence를 발행한다.
    template<class Char>
    static Status write_field_text(AggregateValueSlots::Field& field,std::basic_string_view<Char> input,
                                   const StringSpec& spec,
                                   const SampleStorageAllocator<AggregateValueSlots::Field>& owner,
                                   OperationBudget& budget,bool validated=false) noexcept;

    // 원본 선언에서 이미 선택한 기본값을 owning 중간 문자열 없이 사용한다.
    template<class Char>
    static Status default_field_text(AggregateValueSlots::Field& field,const StringSpec& spec,
                                     const MemberDefaultSelection& selection,
                                     const SampleStorageAllocator<AggregateValueSlots::Field>& owner,
                                     OperationBudget& budget) noexcept;

    // DCR-009: portable exact key domain. 문자열 키 조회 시 owner 할당 없음.
    static bool map_key_kind(Kind kind) noexcept;
    static Status prepare_node_scalar(const PayloadState& payload,std::uint32_t node,Kind kind,
                                      const ScalarValue& input,OperationBudget& budget,FixedScalarValue& out) noexcept;
    static const TypeSpec& node_spec(const PayloadState& payload,std::uint32_t node) noexcept;
    template<class Char>
    static Status validate_key_text(const StringSpec& spec,const ScalarValue& value,
                                    OperationBudget& budget) noexcept;
    static Status validate_key(const TypeSpec& spec,const MapKey& key,OperationBudget& budget,
                               FixedScalarValue* prepared=nullptr) noexcept;
    static Status resolve_key_type(const TypeRef& input,TypeRef& out,OperationBudget& budget) noexcept;
    static Status parse_key_spec(const TypeSpec& spec,std::string_view text,OperationBudget& budget,MapKey& out) noexcept;
    // 저장된 key와 입력 key의 정확한 순서 비교. UTF normalization/locale 변환 없음.
    template<class Char>
    static Status compare_key_text(const typename StringSampleStorage<Char>::Storage& saved,
                                  const std::basic_string<Char>& input,int& order,OperationBudget& budget) noexcept;
    static Status compare_map_key(const AggregateValueSlots::Field& field,const MapKey& key,
                                  int& order,OperationBudget& budget) noexcept;
    // 삽입 순서 저장을 보존하며 별도 ordinal index에서 O(log n) 비교한다.
    static Status find_map_entry(const PayloadState& payload,const InstanceRecord& record,const MapKey& key,
                                 std::size_t& out,OperationBudget& budget,std::size_t* insertion=nullptr,
                                 FixedScalarValue* prepared=nullptr) noexcept;
    static Status read_map_value(const PayloadState& payload,std::uint64_t id,const MapKey& key,
                                 ValueInput& out,OperationBudget& budget) noexcept;
    // find_map_entry가 동일 호출에서 검증한 key만 새 local slot에 보관한다.
    // lookup 이후 key/spec 변경이나 사용자 callback은 없으며 owner copy는 별도 차감.
    static Status store_validated_map_key(PayloadState& payload,AggregateValueSlots::Field& field,const MapKey& key,
            const FixedScalarValue& prepared,
            const SampleStorageAllocator<AggregateValueSlots::Field>& owner,
            OperationBudget& budget);
    // 삽입 전 pair vector의 실제 할당 상한 및 bound를 확인한다.
    // 실패 이후 공개 entry 수는 변경되지 않는다. registry 이동 전 호출한다.
    static Status reserve_map_pair(PayloadState& payload,InstanceRecord& record,OperationBudget& budget,std::size_t sorted_position);
    // key/value 모두 검증된 지역 후보를 구성한 후 2개 slot을 한 번에 발행한다.
    static Status write_map_value(PayloadState& payload,std::uint64_t id,const MapKey& key,
                                  const ValueInput& input,OperationBudget& budget,
                                  bool insert,bool unique=false) noexcept;
    static Status write_map_scalar_candidate(PayloadState& payload,std::uint64_t id,const MapKey& key,
                                  const ValueInput* input,OperationBudget& budget,bool insert,bool unique) noexcept;
    /**
     * @brief 미발행 후보에 compound Map value subtree를 준비한다.
     * @note 기존 키는 같은 child ID, 새 키는 append-only registry ID를 사용한다.
     *       부분 실패 후보는 폐기하거나 stage poison해야 한다. 기본값 지연은
     *       최초 명시 초기값의 prefix 전개에서만 허용한다.
     */
    static Status prepare_map_child(PayloadState& payload,std::uint64_t id,const MapKey& key,
                                    std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                    OperationBudget& budget,std::uint64_t& out,
                                    bool defer_initial=false,bool unique=false) noexcept;
    // root 및 active writable loan에서 새 복합 값을 생성하는 동일 후보 발행 경로.
    static Status insert_map_child_instance(StorageState& control,std::uint64_t id,const MapKey& key,
                                            OperationBudget& budget) noexcept;
    // Map 삭제는 변경 대상 fields/index와 실제 제거 subtree만 변경한다.
    static Status erase_map_candidate(PayloadState& payload,std::uint64_t id,const MapKey& key,
                                  OperationBudget& budget) noexcept;
    static Status erase_map_value(StorageState& control,std::uint64_t id,const MapKey& key,
                                  OperationBudget& budget) noexcept;
    static Status map_scalar_entry_at(const PayloadState& payload,std::uint64_t id,std::size_t index,
                                      MapKey& key,ValueInput& out,OperationBudget& budget) noexcept;
    // bound 접근의 compound map key와 child ID를 함께 발행한다.
    static Status map_child_entry_at(const PayloadState& payload,std::uint64_t id,std::size_t index,
                                    MapKey& key,std::uint64_t& out,OperationBudget& budget) noexcept;
    static std::optional<std::uint64_t> element_index(const ValueSelector& selector) noexcept;

    static bool live(const std::shared_ptr<StorageState>& state) noexcept;
    static bool callback_busy(const std::shared_ptr<StorageState>& state) noexcept;

    // 한 번의 내부 동기 callback 동안 control과 payload만 임시 pin한다.
    // 모든 root/bound 접근은 available 검사에서 차단된다. root 파기는 권한 회수 후
    // 자신의 payload를 분리하되 이 guard가 마지막 실제 할당을 안전하게 보유한다.
    class ScopedBlockRead final {
    public:
        explicit ScopedBlockRead(std::shared_ptr<StorageState> control) noexcept;
        ScopedBlockRead(const ScopedBlockRead&)=delete;
        ScopedBlockRead& operator=(const ScopedBlockRead&)=delete;
        ~ScopedBlockRead() noexcept;
        const PayloadState& payload() const noexcept;
        bool still_live(std::uint64_t revision) const noexcept;
    private:
        std::shared_ptr<StorageState> control_;
        std::shared_ptr<PayloadState> payload_;
    };

    static bool available(const std::shared_ptr<StorageState>& state) noexcept;
    // 원본 파기 시 접근 권한을 먼저 회수하고 실제 payload를 반환한다.
    void revoke() noexcept;
    // 단위 수와 바이트 수를 별도로 검사한다. 공개 입력/default는 UTF 검사와
    // 복사를 차감하고, 동일 layout의 유효한 native 값 또는 직전 검증 key만
    // validated=true로 전달한다. 실제 할당량은 동일 owner 장부가 관리한다.
    template<class Char>
    static Status assign_text(typename StringSampleStorage<Char>::Storage& target,
                              std::basic_string_view<Char> input,const StringSpec& spec,
                              OperationBudget& budget,bool validated=false) noexcept {
        const auto n=input.size();
        if ((spec.bound && n>spec.bound) || n>target.max_size()) return Status::LimitExceeded;
        const auto max=(std::numeric_limits<std::size_t>::max)();
        const std::size_t passes=validated?1:2;
        if (n>(max-1)/passes || n>max/(passes*sizeof(Char))) return Status::BudgetExceeded;
        const auto debit=budget.charge(1+passes*n,n,passes*n*sizeof(Char));
        if (debit!=Status::Ok) return debit;
        try {
            if(!validated) {
                if constexpr(std::is_same_v<Char,char>) {
                    if(!valid_utf8_no_nul(input)) return Status::InvalidArgument;
                } else if(!valid_utf16_no_nul(input)) return Status::InvalidArgument;
            }
            // 별도 allocator 또는 중간 std::string 없이 same-owner 후보로 교체.
            typename StringSampleStorage<Char>::Storage candidate(target.get_allocator());
            if(!input.empty()) candidate.assign(input.data(),n);
            target.swap(candidate);
            return Status::Ok;
        } catch (const std::length_error&) { return Status::LimitExceeded; }
          catch (const std::bad_alloc&) { return Status::NoMemory; }
          catch (const std::invalid_argument&) { return Status::InvalidArgument; }
          catch (...) { return Status::Error; }
    }

    template<class Char>
    static Status init_text(PayloadState& payload,const ValueInput* initial,
                            const PayloadState* source,const SampleStorageAllocator<std::byte>& account,
                            OperationBudget& budget);

    // 기존 ValueInput과 borrowed root view에 동일한 kind/arena 검사 및 allocator를 적용한다.
    template<class Char>
    static Status write_text_value(PayloadState& payload,std::basic_string_view<Char> input,
                                   OperationBudget& budget) noexcept {
        constexpr auto kind=std::is_same_v<Char,char>?Kind::String8:Kind::String16;
        if(payload.kind!=kind)return Status::InvalidArgument;
        auto& value=std::get<typename StringSampleStorage<Char>::Storage>(payload.value);
        return assign_text<Char>(value,input,std::get<StringSpec>(payload.resolved_type.spec()),budget);
    }

    static Status write_value(PayloadState& payload,const ValueInput& input,OperationBudget& budget) noexcept;

    template<class Char>
    static Status read_text(const typename StringSampleStorage<Char>::Storage& text,Kind kind,
                            ValueInput& out,OperationBudget& budget) noexcept;

    // 문자열 컬렉션의 원소 형식 및 bound는 기존 layout의 원소 선언에서 얻는다.
    static Kind text_kind(const PayloadState& payload,const TextCollection& text) noexcept;
    static const StringSpec& text_spec(const PayloadState& payload,const TextCollection& text) noexcept;
    template<class Char>
    static Status text_default(const PayloadState& payload,const TextCollection& text,
                               std::basic_string_view<Char>& out,OperationBudget& budget);
    template<class Char>
    static Status declared_text_default(const PayloadState& payload,std::uint32_t declared,
                               std::basic_string_view<Char>& out,OperationBudget& budget);
    static Status check_text_extent(const PayloadState& payload,const InstanceRecord& record,
                                    std::uint64_t count) noexcept;
    // caller get은 명시 값/기존 값/default 중 하나의 borrow view만 제공한다.
    // 성공 후 동일 allocator vector swap; 실패 시 기존 전체 값과 extent 유지.
    template<class Get>
    static Status rebuild_text(PayloadState& payload,InstanceRecord& record,std::uint64_t extent,
                               Get&& get,OperationBudget& budget,bool validated=false) noexcept {
        const auto valid=check_text_extent(payload,record,extent);
        if(valid!=Status::Ok) return valid;
        if(extent>(std::numeric_limits<std::size_t>::max)()) return Status::LimitExceeded;
        const auto count=static_cast<std::size_t>(extent);
        try {
            auto& text=*record.text;
            const auto& spec=text_spec(payload,text);
            return std::visit([&](auto& old)->Status {
                using Vec=std::decay_t<decltype(old)>;
                using Storage=typename Vec::value_type;
                using Char=typename Storage::value_type;
                if(count>old.max_size() || count>(std::numeric_limits<std::size_t>::max)()/sizeof(Storage))
                    return Status::LimitExceeded;
                const auto debit=budget.charge(count,count,count*sizeof(Storage));
                if(debit!=Status::Ok) return debit;
                Vec candidate(old.get_allocator());candidate.reserve(count);
                for(std::size_t i=0;i<count;++i) {
                    std::basic_string_view<Char> input;
                    const auto found=get(i,input);
                    if(found!=Status::Ok) return found;
                    candidate.emplace_back(SampleStorageAllocator<Char>(old.get_allocator()));
                    const auto status=assign_text<Char>(candidate.back(),input,spec,budget,validated);
                    if(status!=Status::Ok) return status;
                }
                old.swap(candidate);return Status::Ok;
            },text.values);
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    template<class Char>
    static Status input_text(const ValueInput& input,std::basic_string_view<Char>& out) noexcept;
    // root/loan/stage에서 동일 scalar collection 접근. 복합 ID는 scalar로 반환하지 않는다.
    static Status read_collection_element(const PayloadState& payload,std::uint64_t id,
                                          std::uint64_t index,ValueInput& out,OperationBudget& budget) noexcept;
    static Status write_collection_element(PayloadState& payload,std::uint64_t id,std::uint64_t index,
                                           const ValueInput& input,OperationBudget& budget) noexcept;
    // 초기화/resize: 누락 원소가 있을 때만 alias 기본값을 조회하고 기존 원소는 보존.
    static Status resize_text(PayloadState& payload,InstanceRecord& record,std::uint64_t count,
                              OperationBudget& budget,bool initial=false) noexcept;
    template<class T>
    static Status read_text_values(const PayloadState& payload,std::uint64_t id,Kind kind,
                                   std::vector<T>& out,OperationBudget& budget) noexcept {
        using Char=typename T::value_type;
        const auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        if(!record->text) return Status::Unsupported;
        if(text_kind(payload,*record->text)!=kind) return Status::InvalidArgument;
        const auto* source=std::get_if<TextValues<Char>>(&record->text->values);
        if(!source) return Status::InvalidArgument;
        const auto count=source->size();
        const auto max=(std::numeric_limits<std::size_t>::max)();
        if(count>max/sizeof(T)) return Status::LimitExceeded;
        const auto debit=budget.charge(count,count,count*sizeof(T));
        if(debit!=Status::Ok) return debit;
        try {
            std::vector<T> next;next.reserve(count);
            for(const auto& str:*source) {
                const auto size=str.size();
                if(size==max || size>max/sizeof(Char)) return Status::BudgetExceeded;
                const auto charged=budget.charge(1+size,size,size*sizeof(Char));
                if(charged!=Status::Ok) return charged;
                next.emplace_back(str.data(),size);
            }
            out.swap(next);return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    template<class T>
    static Status replace_text_values(PayloadState& payload,std::uint64_t id,Kind kind,
                                      const std::vector<T>& input,OperationBudget& budget) noexcept {
        auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        if(!record->text) return Status::Unsupported;
        if(text_kind(payload,*record->text)!=kind) return Status::InvalidArgument;
        return rebuild_text(payload,*record,input.size(),[&](std::size_t i,auto& view)->Status {
            using Char=typename std::decay_t<decltype(view)>::value_type;
            if constexpr(std::is_same_v<Char,typename T::value_type>) {
                view=input[i];return Status::Ok;
            } else return Status::InvalidArgument;
        },budget);
    }
    // owning bulk는 외부 출력 vector에만 복제. raw byte API와 분리한다.
    static Status read_owned_collection(const PayloadState& payload,std::uint64_t id,Kind kind,
                                        OperationBudget& budget,std::vector<ValueInput>& out) noexcept;
    static Status replace_owned_collection(PayloadState& payload,std::uint64_t id,
                                           const std::vector<ValueInput>& input,OperationBudget& budget) noexcept;
    // loan의 relative selector에서 root와 같은 실제 저장/검증 함수를 사용한다.
    static Status read_relative(const PayloadState& payload,std::uint64_t base,const ValueSelector& selector,
                                ValueInput& out,OperationBudget& budget) noexcept;
    static Status write_relative(PayloadState& payload,std::uint64_t base,const ValueSelector& selector,
                                 const ValueInput& input,OperationBudget& budget) noexcept;

    // native 단일 view의 member provenance. public ID의 PSM 매핑은 별도 gate.
    static constexpr MemberId native_self_id=0xffffffffu;
    static bool same_handle(const DataMemberHandle& a,const DataMemberHandle& b) noexcept;
    // Loan은 증가하는 view_id/serial 순서로 append하고 suffix만 제거한다.
    // 별도 mutable index 없이 기존 owner vector에서 검색한다.
    static const LoanRecord* find_loan(const StorageState& control,std::uint64_t view) noexcept;
    static bool reservation_live(const StorageState& control,const DataMemberHandle& handle) noexcept;
    static std::size_t live_reservation_count(const StorageState& control) noexcept;
    // 실제 선언 타입 및 현재 존재 여부. collection index와 선언 MemberId는 분리한다.
    static Status describe_id(const PayloadState& payload,std::uint64_t base,MemberId id,
                              RuntimeMemberInfo& info,OperationBudget& budget,
                              std::optional<std::size_t> known_slot={},std::size_t* resolved_slot=nullptr) noexcept;
    // ExistingOnly은 존재하는 값만 반환한다. 예약은 owner 장부의 bounded vector.
    static Status reserve_member(StorageState& control,DataMemberHandle next,
                                 DataMemberHandle& out,OperationBudget& budget,
                                 const MapKey* key=nullptr,const InstanceRecord* record=nullptr,
                                 const FixedScalarValue* prepared=nullptr) noexcept;
    static Status mint_member(StorageState& control,std::uint64_t base,std::uint64_t view,
                              MemberId id,MemberLookupMode mode,bool writable_view,
                              DataMemberHandle& out,OperationBudget& budget,
                              std::optional<std::size_t> known_slot={}) noexcept;
    static Status member_index(StorageState& control,std::uint64_t base,std::uint64_t view,
                               std::uint64_t index,MemberLookupMode mode,bool writable_view,
                               DataMemberHandle& out,OperationBudget& budget) noexcept;
    static Status member_name(StorageState& control,std::uint64_t base,std::uint64_t view,
                              std::string_view name,MemberLookupMode mode,bool writable_view,
                              DataMemberHandle& out,OperationBudget& budget) noexcept;
    // 선언 이름 및 현재 present 순번은 native/PSM 공통 탐색을 사용한다.
    static Status find_present_slot(const PayloadState& payload,const InstanceRecord& record,
                                    std::uint64_t index,std::size_t& out,OperationBudget& budget) noexcept;
    static Status find_named_slot(const PayloadState& payload,const InstanceRecord& record,
                                  std::string_view name,std::size_t& out,OperationBudget& budget) noexcept;
    static Status describe_handle(const StorageState& control,std::uint64_t base,std::uint64_t view,
                                  const DataMemberHandle& handle,RuntimeMemberInfo& out,
                                  OperationBudget& budget,std::size_t* resolved_slot=nullptr) noexcept;
    // 예약 handle은 read/loan의 실제 selector로 해소되지 않는다.
    static Status handle_selector(const StorageState& control,std::uint64_t base,std::uint64_t view,
                                   const DataMemberHandle& handle,ValueSelector& out,OperationBudget& budget) noexcept;
    // scalar reserved append는 root/loan의 실제 parent에서 수행한다.
    static Status write_handle(StorageState& control,std::uint64_t base,std::uint64_t view,
                               const DataMemberHandle& handle,const ValueInput& input,
                               OperationBudget& budget) noexcept;

    // 경로 복제 비용: selector 객체와 owning key 문자열의 실제 길이를 차감한다.
    static Status charge_selector_copy(const ValueSelector& selector,OperationBudget& budget) noexcept;
    static bool scalar_spec(const TypeSpec& spec) noexcept;
    // 해소는 어떤 값도 생성하지 않는다. 모든 parent는 현재 실제 instance이다.
    static Status classify_write(const PayloadState& payload,const ValueSelector& selector,
                                 WriteIntentKind& kind,std::uint64_t& parent,OperationBudget& budget,
                                 std::size_t* resolved_slot=nullptr) noexcept;
    static Status validate_intent(const StorageState& state,const PayloadState& payload,
                                  const WriteIntent& intent,OperationBudget& budget,std::size_t& slot) noexcept;
    // 명시 입력 append의 공통 구현. handle/intent/stage의 기존 mutation 책임을 공유한다.
    static Status append_scalar(PayloadState& payload,std::uint64_t id,
                                const ValueInput& input,OperationBudget& budget) noexcept;
    // 동일 호출에서 validate_intent가 해소한 parent/slot만 사용한다.
    // 공개 WriteIntent 자체는 신뢰하지 않으며 stage에서도 현재 후보의 shape를 재검사한다.
    static Status apply_scalar_intent(PayloadState& payload,const WriteIntent& intent,
                                      const ValueInput& input,OperationBudget& budget,std::size_t slot) noexcept;

    static Status read_scalar(const StorageState& state,ValueInput& out,
                              OperationBudget& budget) noexcept;
    // 단일 제품의 process-local root ID. wire ID가 아니며 overflow 시 재사용하지 않는다.
    static std::optional<std::uint64_t> next_storage_id() noexcept;

    // Layout provenance의 collection element 선언을 재사용한다. 별도 type graph는 없다.
    // root/child 모두 같은 typed block 구성 경로 및 원소 alias 해소를 사용한다.
    template<class Make>
    static Status init_block_value(PayloadState& payload,std::uint32_t layout_node,
                                   const TypedBlock* source,const SampleStorageAllocator<std::byte>& account,
                                   OperationBudget& budget,Make&& make,bool defer_initial=false);
    static Status init_block(PayloadState& payload,const PayloadState* source,
                             const SampleStorageAllocator<std::byte>& account,OperationBudget& budget,
                             bool defer_initial=false);
    static Status init_child_block(PayloadState& payload,InstanceRecord& record,const TypedBlock* source,
                                   const SampleStorageAllocator<std::byte>& account,OperationBudget& budget,
                                   bool defer_initial=false);

    // 공개 전 후보 root의 선언 슬롯과 기본값을 초기화한다. 상속 선언 위치는
    // ValueLayout provenance에서 가져오며 기존 MemberDefaults 우선순위를 재사용한다.
    // Registry의 실제 vector reserve 요청과 relocation 논리 비용을 사전 차감한다.
    // reserve 이후 참조는 모두 ID로 다시 얻는다.
    static Status append_record(PayloadState& payload,std::uint32_t node,std::size_t depth,
                                std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                OperationBudget& budget,std::uint64_t& id,
                                std::uint64_t parent=0,bool alive=true);

    // 동일 owner의 ID 목록에 새 원소를 붙인다. registry 이동 후에는 ID로 재조회.
    // 호출자는 미발행 후보를 소유하며 실패한 부분 후보는 외부에 발행하지 않는다.
    static Status grow_elements(PayloadState& payload,std::uint64_t id,std::uint64_t count,
                                std::uint32_t element,std::size_t limit,
                                const SampleStorageAllocator<std::byte>& account,OperationBudget& budget);
    // 복합 sequence의 신규 자식 생성과 BFS 전개를 초기화 및 resize가 공유한다.
    // defer_initial=true이면 명시 초기값 적용까지 모든 leaf default를 미룬다.
    static Status grow_compound(PayloadState& payload,std::uint64_t id,std::uint64_t count,
                                std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                OperationBudget& budget,bool defer_initial);
    // 기존 TypeArena의 immutable UnionCases를 사용한다. 별도 label table을 만들지 않는다.
    static Status union_branch_for(const PayloadState& payload,const InstanceRecord& record,
                                   const FixedScalarValue& fixed,std::optional<std::size_t>& out,
                                   OperationBudget& budget) noexcept;
    // 미발행 후보에서만 discriminator와 branch를 변경한다.
    // 같은 branch면 값 유지; 변경되면 기존 subtree를 폐기하고 새 subtree를 생성한다.
    // build_descendants=false는 기존 BFS에서 후속 레코드를 전개할 때만 사용한다.
    static Status select_union_candidate(PayloadState& payload,std::uint64_t id,const ValueInput* input,
                                         std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                         OperationBudget& budget,bool defer_initial,bool build_descendants,
                                         bool decode_scalar=false) noexcept;
    // 검증된 discriminator/branch는 동일 호출의 미발행 후보에서만 재사용한다.
    static Status select_prepared_union_candidate(PayloadState& payload,std::uint64_t id,
                                         const FixedScalarValue& discriminator,std::optional<std::size_t> selected,
                                         std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                         OperationBudget& budget,bool defer_initial,bool build_descendants,
                                         bool decode_scalar=false) noexcept;
    // discriminator와 지정 branch의 일치 여부를 먼저 확인한다.
    static Status verify_union_branch(const PayloadState& payload,std::uint64_t id,MemberId member,
                                       const ValueInput& discriminator,std::size_t& slot,
                                       OperationBudget& budget,FixedScalarValue& value) noexcept;
    // 명시 branch 값을 제공하면 Unknown branch default를 요구하지 않는다.
    // 이 helper는 미발행 candidate에서만 실행. 실패 시 caller가 폐기/poison한다.
    static Status write_union_candidate(PayloadState& payload,std::uint64_t id,MemberId member,
                                        const ValueInput& discriminator,const ValueInput& input,
                                        std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                        OperationBudget& budget) noexcept;
    static Status write_union_instance(StorageState& control,std::uint64_t id,MemberId member,
                                       const ValueInput& discriminator,const ValueInput& input,
                                       OperationBudget& budget) noexcept;
    // 지역 후보 발행 공통 경계: 이전 branch 회수는 모든 검증 이후에만 실행한다.
    static Status publish_union_local(StorageState& control,std::uint64_t id,
                                      std::optional<std::size_t> selected,const FixedScalarValue& discriminator,
                                      std::optional<FieldValue>& candidate,OperationBudget& budget) noexcept;
    static Status active_union_member(const PayloadState& payload,std::uint64_t id,
                                      std::optional<MemberId>& out,OperationBudget& budget) noexcept;
    // root/active writable loan의 union 전환은 기존 same-owner 후보 발행으로 원자화.
    static Status select_union_instance(StorageState& control,std::uint64_t id,const ValueInput& input,
                                        OperationBudget& budget) noexcept;
    static Status read_discriminator(const PayloadState& payload,std::uint64_t id,ValueInput& out,
                                     OperationBudget& budget) noexcept;
    // 원본 immutable layout의 slot과 실제 선언 위치를 공유한다.
    // 필수 자식만 미발행 후보에 생성. optional compound는 absent이며 동적 생성은 후속.
    static Status build_record(PayloadState& payload,std::uint64_t id,std::size_t limit,
                               const SampleStorageAllocator<std::byte>& account,OperationBudget& budget,
                               bool defer_initial=false);

    // 단일 선언 field의 기본값 복원. optional presence를 명시 생성하는 경우
    // 멤버의 Absent 정책이 아니라 underlying 선언 타입/alias 기본값을 사용한다.
    static Status prepare_field_default(PayloadState& payload,const InstanceRecord& record,std::size_t i,
                                        AggregateValueSlots::Field& candidate,OperationBudget& budget,
                                        bool engage_optional=false);
    // 기존 초기화와 국소 후보 모두 동일 선언/default 선택을 사용한다.
    static Status initialize_field_default(PayloadState& payload,InstanceRecord& record,std::size_t i,
                                            OperationBudget& budget,bool engage_optional=false);
    static Status initialize_record_defaults(PayloadState& payload,InstanceRecord& record,
                                             OperationBudget& budget);

    // optional subtree 제거: 부모 ID < 자식 ID 불변조건으로 순차 scan만 필요하다.
    // 전량 작업량을 사전 차감하고 이후에는 allocation 없이 동적 저장을 반환한다.
    // 보수적 registry 회수 상한: 살아 있는 레코드의 slot, typed 원소 및 ID 목록.
    // budget 실패는 실제 삭제보다 먼저 발생한다.
    static Status reserve_reclaim_work(const PayloadState& payload,std::size_t direct,
                                       OperationBudget& budget) noexcept;
    // 동적 저장만 회수하고 node/depth/parent/ID 메타데이터를 유지한다.
    // subtree replacement와 tombstone retirement가 동일 정리 경로를 사용한다.
    static void clear_record_storage(InstanceRecord& item) noexcept;
    // 부모가 먼저 발급된 flat registry 순서에서 직접 제거 및 모든 후손을 회수한다.
    static void retire_record(PayloadState& payload,InstanceRecord& item) noexcept;
    static void reclaim_descendants(PayloadState& payload) noexcept;
    static Status erase_optional_field(PayloadState& payload,std::uint64_t parent,std::size_t slot,
                                       OperationBudget& budget) noexcept;

    // Optional 조회는 값/instance를 생성하지 않는다.
    static Status optional_slot(const PayloadState& payload,std::uint64_t base,const ValueSelector& path,
                                std::uint64_t& parent,std::size_t& slot,bool& present,
                                OperationBudget& budget) noexcept;
    // 미발행 후보의 optional 단일 field를 명시 생성. 부재와 기본값을 구별한다.
    static Status ensure_optional_candidate(PayloadState& payload,std::uint64_t parent,std::size_t slot,
                                           std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                           OperationBudget& budget) noexcept;
    // 공개 authority는 compound 생성에 국소 append journal을 사용한다.
    // scalar는 기존 field helper의 성공 전 불변 보장으로 직접 처리한다.
    static Status ensure_optional_instance(StorageState& control,std::uint64_t base,const ValueSelector& path,
                                           OperationBudget& budget) noexcept;

    // Clear의 단일 scalar member default. Enum만 생성 기본값과 별도 규칙.
    static Status clear_field(PayloadState& payload,InstanceRecord& record,std::size_t slot,
                              OperationBudget& budget);
    static Status clear_root_scalar(PayloadState& payload,const SampleStorageAllocator<std::byte>& account,
                                    OperationBudget& budget);
    static Status clear_text_element(PayloadState& payload,InstanceRecord& record,std::uint64_t index,
                                     OperationBudget& budget);
    // 전체 map 삭제는 child provenance/회수 작업을 먼저 검사하고 후보만 변경한다.
    static Status clear_map(PayloadState& payload,std::uint64_t id,OperationBudget& budget) noexcept;
    // clear subtree를 반복 작업 목록으로 처리한다. preserve=true는 상위 key
    // projection에 포함된 값, root_nonkey=true는 clear_nonkey의 시작점이다.
    static Status clear_tree(PayloadState& payload,std::uint64_t first,bool root_nonkey,
                             std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                             OperationBudget& budget,bool declaration_defaults=false);
    // 한 번의 candidate에서 ClearMode를 해소한다. 단일 map key clear는 erase.
    static Status clear_candidate(PayloadState& payload,std::uint64_t base,ClearMode mode,const ValueSelector& selector,
                                  std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                  OperationBudget& budget,
                                  const std::pair<std::uint64_t,std::size_t>* resolved_member=nullptr) noexcept;
    static Status clear_instance(StorageState& control,std::uint64_t base,ClearMode mode,const ValueSelector& selector,
                                 OperationBudget& budget) noexcept;

    // 미발행 stage candidate에서만 optional compound subtree를 생성한다.
    // 오류 후 부분 후보는 poison되어 commit할 수 없다.
    static Status create_optional_child(PayloadState& payload,std::uint64_t parent,std::size_t slot,
                                       std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                       OperationBudget& budget,std::uint64_t& out,bool defer_initial=false) noexcept;

    // 동일 Arena의 별도 layout은 node 번호가 다를 수 있다. 원본 NodeId로 재해소.
    static Status remap_layout_node(const PayloadState& target,const PayloadState* source,
                                    std::uint32_t input,std::uint32_t& out,OperationBudget& budget) noexcept;
    // 기존 clone helper를 독립 subtree copy도 재사용한다. child ID는 후속 BFS에서 재매핑.
    static Status clone_record(PayloadState& payload,InstanceRecord& record,
                               const InstanceRecord& source,OperationBudget& budget,
                               const PayloadState* origin=nullptr);

    // 대상 record 자체 ID는 유지하고 기존 후손만 tombstone으로 회수한다.
    // 호출자는 미발행 candidate를 소유한다.
    static Status reset_copy_target(PayloadState& target,std::uint64_t id,OperationBudget& budget) noexcept;
    // 실제 source/target record ID pair를 순회하며 모든 child link를 재발급한다.
    static Status copy_record_tree(PayloadState& target,std::uint64_t target_id,
                                   const PayloadState& source,std::uint64_t source_id,
                                   std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                   OperationBudget& budget);
    // 새 독립 root 생성: default를 거치지 않고 실제 복제된 값으로만 발행한다.
    static Status copy_new_root(const PayloadState& source,std::uint64_t source_id,const TypeRef& declared,
                                DataAccessLimits limits,OperationBudget& budget,NativeData& out) noexcept;
    // root/loan 상대 경로의 실제 compound를 독립 표본으로 읽는다.
    static Status read_complex(const StorageState& control,std::uint64_t base,const TypeRef& base_type,
                               const ValueSelector& selector,OperationBudget& budget,NativeData& out) noexcept;
    // 전체 root 복합 교체는 이전 동적 값을 복제하지 않는다.
    // 교체 전 마지막 발급 번호 이후부터 새 후손 ID를 부여한다.
    // 새 root/후손은 기존 copy_record_tree로 동일 owner의 미발행 후보에 구축한다.
    static Status replace_root_record(StorageState& control,const PayloadState& source,
                                      OperationBudget& budget);
    // exact snapshot 대상의 복합 copy. 부재 Optional은 기본값 없이 새 record만 마련한다.
    static Status write_complex(StorageState& control,std::uint64_t base,const TypeRef& base_type,
                                const ValueSelector& selector,const StorageState& from,OperationBudget& budget) noexcept;

    // Binary128의 numeric equality: NaN은 unequal, signed zero는 equal.
    // 일반 유한값 및 infinity는 canonical MSB-first 표현을 비교한다.
    template<class T> static bool equal_atom(const T& a,const T& b) noexcept;
    template<class V> static bool equal_scalar_variant(const V& a,const V& b) noexcept;
    // 문자열은 복제하지 않고 논리 길이/내용만 비교한다.
    template<class S>
    static Status equal_text(const S& a,const S& b,bool& equal,OperationBudget& budget) noexcept;
    // TypedBlock 비교는 holder vector에서 직접 수행하며 임시 scalar vector가 없다.
    static Status equal_block(const TypedBlock& a,const TypedBlock& b,bool& equal,
                              OperationBudget& budget) noexcept;
    // 두 registry의 독립 ID를 pair로 순회한다. map은 sorted ordinal을 사용하여
    // 삽입 순서와 무관하게 동일 key/value를 비교한다.
    static Status equal_payload(const StorageState& left,const StorageState& right,bool& out,
                                OperationBudget& budget,const LoanRecord* lhs=nullptr,
                                const LoanRecord* rhs=nullptr) noexcept;

    // 초기값의 정렬용 entry는 원본 입력을 빌린다. 별도 ScalarValue/문자열 복제 없이
    // 실제 instance ID와 flat index만 기록하고, scratch도 후보 owner 장부에 청구한다.
    struct IndexedInitial {
        std::uint64_t instance,index;
        const ValueInput* value;
    };
    struct InitialSortBudgetExceeded {};

    /**
     * @brief 복합 원소 경로의 초기 extent를 leaf 기본값보다 먼저 확정한다.
     * @note 같은 prefix에서 큰 인덱스가 먼저 오도록 경로를 정렬한다. 각 sequence는
     *       필요한 최대 extent로 한 번만 성장한다. 정렬은 원본 포인터만 이동.
     *       마지막 scalar IndexSelector는 기존 typed 초기화가 처리한다.
     */
    static Status expand_initial_prefixes(PayloadState& payload,const InitialValues& initial,
                                          std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                          OperationBudget& budget);

    /**
     * @brief 미발행 root/Structure의 초기값을 실제 typed block과 scalar slot에 적용.
     * @note 각 컬렉션은 최대 한 번 초기화한다. 입력 순서와 무관하게 중복 인덱스
     *       거부, 누락 default, 동일 owner quota 적용. 실패한 전체 후보는 폐기된다.
     *       명시 경로의 compound prefix는 expand_initial_prefixes에서 먼저 준비한다.
     */
    static Status apply_initial_values(PayloadState& payload,const InitialValues& initial,
                                       const SampleStorageAllocator<std::byte>& account,
                                       OperationBudget& budget);

    // BFS work list 자체가 owner registry이다. 깊이 cap을 논리 nesting에 적용한다.
    // 전체 후보에 초기값을 먼저 적용한 후 누락된 scalar 기본값을 채운다.
    static Status init_structure(PayloadState& payload,const InitialValues* initial,
                                 const PayloadState* source,const SampleStorageAllocator<std::byte>& account,
                                 std::size_t limit,OperationBudget& budget,
                                 bool decode_shape_only=false,bool overlay=false);

    static Status create_scalar(const ValueLayout& layout_value,const ValueInput* initial,
                                DataAccessLimits limits,OperationBudget& budget,NativeData& out,
                                const PayloadState* source=nullptr,const InitialValues* aggregate_initial=nullptr,
                                const SampleStorageAllocator<std::byte>* scratch_owner=nullptr) noexcept;
    // 같은 owner에 비공개 후보를 복제한다. 공개 NativeData clone과 달리 새
    // storage ID/control/allocator 장부를 만들지 않는다. Edit overlay는 변경 전까지 자식 저장소를 복제하지 않는다.
    // 발행 후보의 구조 불변조건을 별도 순회한다. 필수 값, union 활성 branch,
    // collection extent 및 child 단일 소유권을 검증한다. scalar 도메인은 write 경로가 검증한다.
    static Status validate_candidate(const StorageState& control,OperationBudget& budget) noexcept;

    // exact RX의 전체 교체가 입증되는 경우만 동일 owner의 빈 shape를 허용한다.
    // 이전 값/원소 수가 아니라 도달 가능한 immutable schema를 한 번 순회한다.
    static Status exact_replacement_shape(const PayloadState& source,OperationBudget& budget,
                                          bool& eligible) noexcept;

    static Status prepare_payload_candidate(const StorageState& control,OperationBudget& budget,
                                std::shared_ptr<PayloadState>& out,
                                std::optional<std::size_t> replacement_count={},
                                const ValueInput* replacement_leaf=nullptr,
                                bool exact_aggregate=false,
                                bool* fresh_collection=nullptr,bool conversion=false,bool overlay=false) noexcept;
    static Status reserve_root_release(const PayloadState& old,OperationBudget& budget) noexcept;
    /**
     * @brief 미발행 compound sequence 후보의 길이를 바꾼다.
     * @note grow는 기존 BFS 생성, shrink는 parent-before-child tombstone 순회.
     *       원소 ID는 재사용하지 않으며 실패 후보는 호출자가 폐기/poison한다.
     */
    static Status resize_elements(PayloadState& payload,std::uint64_t id,std::uint64_t count,
                                  std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                  OperationBudget& budget,bool defer_initial=false) noexcept;
    // root/active writable loan의 국소 collection journal. 전체 payload 복제하지 않는다.
    static Status resize_instance(StorageState& control,std::uint64_t id,std::uint64_t count,
                                  OperationBudget& budget) noexcept;
    std::shared_ptr<StorageState> state_;
};

/**
 * @brief 동일 root revision에 묶인 내부 읽기 접근자.
 * @note payload를 직접 소유하지 않는다. root 파기/교체/변경 시 무효화된다.
 *       현재 scalar 및 root typed collection 읽기만 구현하며 raw pointer 및 사용자 콜백은 노출하지 않는다.
 */
class ConstBoundAccess final {
public:
    // Native 위치 기반 bound read; revision/authority를 먼저 검증한다.
    Status read_bitfield(std::uint64_t instance,std::uint32_t position,ValueInput& out,
                         OperationBudget& budget) const noexcept;
    Status read_root_value(ValueInput& out,OperationBudget& budget) const noexcept;
    // Structure root의 layout address를 검증하고 현재 존재 상태/값을 조회한다.
    Status slot_present(std::uint64_t instance,LayoutAddress address,bool& out,OperationBudget& budget) const noexcept;
    Status read_slot(std::uint64_t instance,LayoutAddress address,ValueInput& out,OperationBudget& budget) const noexcept;
    // Union discriminator 및 선택 branch의 scalar 읽기는 동일 revision으로 보호.
    Status union_active_member(std::uint64_t instance,std::optional<MemberId>& out,OperationBudget& budget) const noexcept;
    Status union_discriminator(std::uint64_t instance,ValueInput& out,OperationBudget& budget) const noexcept;
    Status read_union_scalar(std::uint64_t instance,LayoutAddress address,ValueInput& out,
                             OperationBudget& budget) const noexcept;
    struct ChildLocation {std::uint64_t instance;std::uint32_t node;};

    // 동일 bound revision에서 실제 자식 instance와 layout node를 함께 확인한다.
    // scalar slot 및 부재 optional은 구분하고, 구조체의 선언 child와 실제 node가 달라지면 발행하지 않는다.
    Status resolve_child_location(std::uint64_t parent,LayoutAddress address,std::optional<ChildLocation>& out,
                                  OperationBudget& budget) const noexcept;

    // 기존 codec에는 같은 결과의 instance ID만 전달한다.
    Status resolve_child(std::uint64_t parent,LayoutAddress address,std::optional<std::uint64_t>& out,
                         OperationBudget& budget) const noexcept;

    // root compound instance의 codec 내부 읽기 경계.
    Status root_instance(std::uint64_t& out) const noexcept;
    Status collection_count(std::uint64_t instance,std::size_t& out,OperationBudget& budget) const noexcept;
    // 내부 codec 후보: 복합 컬렉션의 실제 child instance를 얻는다.
    Status collection_child(std::uint64_t instance,std::size_t index,std::uint64_t& out,
                            OperationBudget& budget) const noexcept;
    Status collection_value(std::uint64_t instance,std::uint64_t index,ValueInput& out,OperationBudget& budget) const noexcept;
    // scalar key/value owning 출력은 둘 다 준비한 뒤 교체한다.
    Status map_key_units(std::uint64_t instance,std::size_t index,Kind kind,
                         std::size_t& units,OperationBudget& budget) const noexcept;
    Status map_scalar_entry(std::uint64_t instance,std::size_t index,MapKey& key,ValueInput& out,
                            OperationBudget& budget) const noexcept;
    // compound entry의 key와 실제 child ID는 revision에 묶인다.
    Status map_entry(std::uint64_t instance,std::size_t index,MapKey& key,std::uint64_t& out,
                     OperationBudget& budget) const noexcept;
    // 기존 bound revision/authority를 검사한 뒤 같은 typed block copy 경로를 사용한다.
    Status read_collection_block(std::uint64_t instance,BulkRequest request,MutableByteView output,
                                 BulkResult& result,OperationBudget& budget) const noexcept;
    /**
     * @brief 신뢰된 내부 codec에 현재 collection의 연속 typed block을 일시 제공한다.
     * @param instance 현재 root collection instance ID
     * @param request 정확한 Kind 및 원소 범위
     * @param context 내부 호출자가 소유한 동기 callback context
     * @param read noexcept 내부 읽기 함수
     * @param budget 동일 연산의 누적 작업량
     * @note 외부 동기화 필수. 임의 사용자 함수, pointer 저장, const 제거,
     *       동일 authority 재진입/이동/파기는 계약상 금지된다.
     *       방어적으로 root revoke가 발생해도 callback 동안 메모리만 pin하고,
     *       성공으로 반환하지 않는다. callback 자체의 외부 side effect는 rollback하지 않는다.
     */
    Status with_collection_block(std::uint64_t instance,BulkRequest request,void* context,
                                 ReadBlockFn read,OperationBudget& budget) const noexcept;
private:
    // Called only with a plan bound to a dense FINAL sequence element.
    // Resolve one child per row, keeping parent, node and revision checks.
    template<class Sink>
    Status visit_fixed_element(std::uint64_t parent,std::size_t index,std::uint32_t node,
                               std::size_t fields,Sink&& sink) const {
        if(!valid())return Status::Precondition;
        const auto& payload=*control_->payload;
        const auto* collection=NativeData::record_at(payload,parent);
        if(!collection || !collection->elements || index>=collection->elements->size())return Status::NotFound;
        const auto* row=NativeData::record_at(payload,(*collection->elements)[index]);
        if(!row || row->parent_id!=parent || row->node!=node ||
           row->aggregate.fields.size()!=fields)return Status::Error;
        for(std::size_t i=0;i<fields;++i){
            const auto& field=row->aggregate.fields[i];
            if(!field.value)return Status::Error;
            const auto* scalar=std::get_if<FixedScalarValue>(&*field.value);
            if(!scalar || !sink(i,*scalar))return Status::Error;
        }
        return Status::Ok;
    }

    // Read one fixed field of a mixed record without exporting a ScalarValue.
    template<class Sink>
    Status visit_fixed_slot(std::uint64_t instance,LayoutAddress address,Kind expected,
                            OperationBudget& budget,Sink&& sink) const {
        if(!valid())return Status::Precondition;
        const auto& p=*control_->payload;
        const auto* record=NativeData::record_at(p,instance);
        if(!record)return Status::NotFound;
        if(!NativeData::matches_slot(p,*record,address))return Status::InvalidArgument;
        if(address.slot>=record->aggregate.fields.size() ||
           (record->choice && record->choice->active!=address.slot))return Status::NotFound;
        const auto& field=record->aggregate.fields[address.slot];
        if(!field.value)return Status::NotFound;
        const auto* scalar=std::get_if<FixedScalarValue>(&*field.value);
        if(!scalar)return Status::Unsupported;
        const auto& spec=NativeData::field_spec(p,field);
        const auto st=budget.charge(1,1,FixedScalarStorage::width(spec));
        if(st!=Status::Ok)return st;
        const auto* primitive=std::get_if<PrimitiveSpec>(&spec);
        return primitive && primitive->kind==expected?sink(*scalar):Status::Error;
    }

    // Bound root or a resolved child with a dense required primitive layout.
    // The internal sink cannot retain a field or invoke user code.
    template<class Sink>
    Status visit_fixed_record(std::size_t count,Sink&& sink,std::uint64_t instance=1) const {
        if(!valid())return Status::Precondition;
        const auto* root=NativeData::record_at(*control_->payload,instance);
        if(!root || root->aggregate.fields.size()!=count)return Status::Error;
        for(std::size_t i=0;i<count;++i){
            const auto& field=root->aggregate.fields[i];
            if(!field.value)return Status::NotFound;
            const auto* scalar=std::get_if<FixedScalarValue>(&*field.value);
            if(!scalar || !sink(i,*scalar))return Status::Error;
        }
        return Status::Ok;
    }

    // TX 크기 계산 전용: owner 문자열을 복제하거나 raw view를 노출하지 않는다.
    // 외부 동기화 및 현재 revision은 기존 bound access 계약을 그대로 적용한다.
    template<class Variant>
    static Status text_units(const Variant& value,Kind kind,std::size_t& out,
                             OperationBudget& budget) noexcept;
    Status root_text_units(Kind kind,std::size_t& out,OperationBudget& budget) const noexcept;
    Status slot_text_units(std::uint64_t instance,LayoutAddress address,Kind kind,
                           std::size_t& out,OperationBudget& budget) const noexcept;
    Status collection_text_units(std::uint64_t instance,std::size_t index,Kind kind,
                                 std::size_t& out,OperationBudget& budget) const noexcept;
    // Map sizing은 key/value의 owning export 없이 실제 native slot과 child
    // provenance를 확인한다. Core의 alignment/extent 계산은 호출자가 담당.
    static Status field_measure_units(const NativeData::PayloadState& payload,
                                      const NativeData::AggregateValueSlots::Field& field,
                                      Kind kind,std::size_t& out,OperationBudget& budget) noexcept;
    Status map_measure_entry(std::uint64_t instance,std::size_t index,Kind key_kind,
                             std::optional<Kind> value_kind,std::size_t& key_units,
                             std::size_t& value_units,std::uint64_t& child,
                             OperationBudget& budget) const noexcept;
    bool valid() const noexcept;
    friend class NativeData;
    friend class DynamicEncoder;
    friend class GraphSizer;
    friend class GraphWriter;
    std::shared_ptr<NativeData::StorageState> control_;
    std::uint64_t layout_id_=0,revision_=0;
};

/**
 * @brief 단일 root authority의 복합 값 대여.
 * @note 실제 값은 control의 live payload만 소유한다. 핸들은 payload를 pin하지 않는다.
 *       strict descendant 대여 시 부모는 suspended, leaf만 읽기/쓰기 가능.
 *       동일 authority의 모든 접근/이동/소멸은 외부 동기화가 필요하다.
 *       현재 기존 Structure 및 고정 원소 collection의 접근/반환 범위.
 */
class LoanLease final {
public:
    LoanLease() noexcept=default;
    LoanLease(const LoanLease&)=delete;
    LoanLease& operator=(const LoanLease&)=delete;
    LoanLease(LoanLease&& other) noexcept;
    LoanLease& operator=(LoanLease&& other) noexcept;
    ~LoanLease() noexcept;

    // phase 조회는 값을 빌리지 않으며 root/ancestor 회수와 정상 반환을 구별한다.
    LoanPhase phase() const noexcept;

    // 대여 범위의 상대 경로에 대해 위치 기반 bitfield 접근을 제공한다.
    // active loan에서 상대 경로의 flag를 읽고 ReadWrite에서만 변경한다.
    Status read_bitmask_flag(const ValueSelector& path,std::uint32_t position,bool& out,OperationBudget& budget) const noexcept;
    Status bitmask_flag_by_name(const ValueSelector& path,std::string_view name,std::uint32_t& out,OperationBudget& budget) const noexcept;
    Status bitmask_item_count(const ValueSelector& path,std::size_t& out,OperationBudget& budget) const noexcept;
    Status write_bitmask_flag(const ValueSelector& path,std::uint32_t position,bool enabled,OperationBudget& budget) noexcept;
    Status read_bitfield(const ValueSelector& path,std::uint32_t position,ValueInput& out,
                         OperationBudget& budget) const noexcept;
    Status write_bitfield(const ValueSelector& path,std::uint32_t position,const ValueInput& input,
                          OperationBudget& budget) noexcept;
    Status read(const ValueSelector& selector,ValueInput& out,OperationBudget& budget) const noexcept;
    Status write(const ValueSelector& selector,const ValueInput& input,OperationBudget& budget) noexcept;
    // 기본 mode는 부모 권한을 상속한다. explicit mode는 권한 확대 금지.
    Status loan(const ValueSelector& selector,LoanLease& out,OperationBudget& budget) noexcept;
    Status loan(const ValueSelector& selector,LoanMode mode,LoanLease& out,OperationBudget& budget) noexcept;
    // 직계 자식 leaf만 명시 반환할 수 있다. 부모가 suspended이어도 반환은 가능하다.
    Status return_loan(LoanLease& child) noexcept;
    // 현재 active leaf view만 member 조회/예약/쓰기 권한을 갖는다.
    Status member_by_index(std::uint64_t index,MemberLookupMode mode,OperationBudget& budget,DataMemberHandle& out) noexcept;
    Status member_by_name(std::string_view name,MemberLookupMode mode,OperationBudget& budget,DataMemberHandle& out) noexcept;
    Status describe_member(const DataMemberHandle& handle,OperationBudget& budget,RuntimeMemberInfo& out) const noexcept;
    Status resolve_member(const DataMemberHandle& handle,OperationBudget& budget,ValueSelector& out) const noexcept;
    Status write_member(const DataMemberHandle& handle,const ValueInput& input,OperationBudget& budget) noexcept;
    // active loan의 clone은 그 view만 새 owner로 복사하며 원래 대여는 유지한다.
    Status read_complex_copy(const ValueSelector& selector,OperationBudget& budget,NativeData& out) const noexcept;
    Status clone(OperationBudget& budget,NativeData& out) const noexcept;
    Status write_complex_copy(const ValueSelector& selector,const NativeData& source,OperationBudget& budget) noexcept;
    Status view_type(TypeRef& out) const noexcept;
    Status item_count(const ValueSelector& selector,std::size_t& out,OperationBudget& budget) const noexcept;
    Status resize(const ValueSelector& selector,std::uint64_t count,OperationBudget& budget) noexcept;
    /**
     * @brief 대여 중인 컬렉션 또는 그 하위 컬렉션 전체를 독립 소유 값으로 복사한다.
     * @param selector 현재 loan 기준 상대 경로 (빈 경로는 대여 컬렉션 자체)
     * @param kind 요청한 원소의 정확한 Kind
     * @param budget 호출 전체의 누적 작업량
     * @param out 성공 시에만 교체되는 호출자 소유 목록
     * @return 권한/경로/형식/자원 오류 시 기존 out 유지.
     */
    Status read_collection_as(const ValueSelector& selector,Kind kind,OperationBudget& budget,
                              std::vector<ValueInput>& out) const noexcept;

    /**
     * @brief ReadWrite loan의 컬렉션 전체를 같은 owner 장부의 후보로 교체한다.
     * @param selector 현재 loan 기준 상대 경로
     * @param input 정확한 Kind의 원소 목록
     * @param budget 누적 작업량
     * @return 읽기 전용/중단된 loan, extent/bound/원소 오류는 발행하지 않는다.
     * @note 성공 후에만 revision 증가. 기존 TypedBlock의 검증 및 swap 경로 재사용.
     */
    Status replace_collection(const ValueSelector& selector,const std::vector<ValueInput>& input,
                              OperationBudget& budget) noexcept;

    Status measure_bulk(const ValueSelector& selector,BulkRequest request,std::size_t& out,
                        OperationBudget& budget) const noexcept;
    Status read_collection_block(const ValueSelector& selector,BulkRequest request,MutableByteView output,
                                 BulkResult& result,OperationBudget& budget) const noexcept;
    Status write_collection_block(const ValueSelector& selector,BulkRequest request,ByteView input,
                                  OperationBudget& budget) noexcept;
    // 활성 ReadWrite 대여를 통해 명시 map entry 삽입을 수행한다.
    Status insert_map(const ValueSelector& selector,const MapKey& key,const ValueInput& input,
                      OperationBudget& budget) noexcept;
    // ReadWrite 대여의 상대 경로에서 compound map entry를 삽입한다.
    // 대여 view 내부의 union에 대해서만 explicit branch write를 허용한다.
    Status union_active_member(const ValueSelector& selector,std::optional<MemberId>& out,
                               OperationBudget& budget) const noexcept;
    Status write_union_branch(const ValueSelector& selector,MemberId member,
                              const ValueInput& discriminator,const ValueInput& input,
                              OperationBudget& budget) noexcept;
    Status select_union(const ValueSelector& selector,const ValueInput& input,
                        OperationBudget& budget) noexcept;
    Status insert_map_child(const ValueSelector& selector,const MapKey& key,
                            OperationBudget& budget) noexcept;
    // 대여 view의 optional을 상대 경로로 조회/생성한다. 읽기 대여는 생성 금지.
    Status optional_present(const ValueSelector& selector,bool& out,OperationBudget& budget) const noexcept;
    Status ensure_optional(const ValueSelector& selector,OperationBudget& budget) noexcept;
    Status clear(ClearMode mode,const ValueSelector& selector,OperationBudget& budget) noexcept;
    Status erase(const ValueSelector& selector,OperationBudget& budget) noexcept;
private:
    friend class NativeData;
    friend class BindingDataReference;
    static bool same_token(const LoanToken& a,const LoanToken& b) noexcept;
    const NativeData::LoanRecord* active() const noexcept;
    const NativeData::LoanRecord* active_record(NativeData::InstanceRecord*&) const noexcept;
    const NativeData::LoanRecord* writable() const noexcept;
    // 소멸은 자신 및 하위 대여를 회수한다. 폐기된 핸들은 control만 유지.
    void release() noexcept;
    static Status mint(const std::shared_ptr<NativeData::StorageState>& control,std::uint64_t base,
                       std::uint64_t parent,const ValueSelector& selector,LoanMode mode,
                       LoanLease& out,OperationBudget& budget,const SelectorStep* single=nullptr) noexcept;
    std::shared_ptr<NativeData::StorageState> control_;
    LoanToken token_{};
};


/**
 * @brief 동일 NativeData owner의 비공개 수정 후보.
 * @note 첫 실행 범위는 기존 구현된 scalar/text/structure/typed collection이다.
 *       Edit는 Open, Decode는 신뢰된 DynamicDecoder가 seal한 Verified에서만 commit.
 *       후보 전체 복제는 초기 구현 상세이며 affected-container journal은 미완료.
 */
class StagedWrite final {
public:
    StagedWrite() noexcept=default;
    StagedWrite(const StagedWrite&)=delete;
    StagedWrite& operator=(const StagedWrite&)=delete;
    StagedWrite(StagedWrite&& other) noexcept;
    StagedWrite& operator=(StagedWrite&& other) noexcept;
    ~StagedWrite() noexcept;

    // stage의 미발행 후보만 변경한다. 유효 범위 실패는 값에 영향을 주지 않는다.
    Status write_bitmask_flag(std::uint64_t instance,const ValueSelector& path,std::uint32_t position,
                              bool enabled,OperationBudget& budget) noexcept;
    Status write_bitfield(std::uint64_t instance,std::uint32_t position,const ValueInput& input,
                          OperationBudget& budget) noexcept;
    Status write_root_value(const ValueInput& input,OperationBudget& budget) noexcept;
    Status root_instance(std::uint64_t& out) const noexcept;
    Status write_slot(std::uint64_t instance,LayoutAddress address,const ValueInput& input,
                      OperationBudget& budget) noexcept;
    // Edit stage의 의도는 현재 후보의 shape를 다시 검사한다. Decode에는 별도 권한만 허용.
    Status apply(const WriteIntent& intent,const ValueInput& input,OperationBudget& budget) noexcept;
    // stage 내부에서 discriminator와 branch를 원자적 후보로 전환한다.
    // 선택과 명시 값을 하나의 stage 연산으로 처리한다. 실패는 후보 발행을 금지한다.
    Status write_union_branch(std::uint64_t instance,MemberId member,const ValueInput& discriminator,
                              const ValueInput& input,OperationBudget& budget) noexcept;
    Status default_discriminator(std::uint64_t instance,ValueInput& out,OperationBudget& budget) const noexcept;
    Status projected_union_member(std::uint64_t instance,const ValueInput& input,
                                  std::optional<MemberId>& out,OperationBudget& budget) const noexcept;
    Status select_union(std::uint64_t instance,const ValueInput& input,OperationBudget& budget) noexcept;
    Status write_union_scalar(std::uint64_t instance,LayoutAddress address,const ValueInput& input,
                              OperationBudget& budget) noexcept;
    // 존재하는 자식은 동일 ID, 부재 optional compound는 candidate에만 생성한다.
    Status prepare_child(std::uint64_t parent,LayoutAddress address,std::uint64_t& out,
                         OperationBudget& budget) noexcept;
    // 선택한 구조체 자식의 실제 candidate 소유권과 layout node를 검증한다.
    // 선언 node가 일치하고 호출자가 허용할 때만 기존 prepare_child로 부재 optional을 생성한다.
    // create_if_absent=false는 중간 경로 탐색용이며 부재를 NotFound로 반환한다.
    // 생성 뒤 검증에 실패하면 해당 stage는 발행할 수 없으며 out은 유지한다.
    Status prepare_structure_child(std::uint64_t parent,LayoutAddress address,std::uint32_t expected_node,
                                   std::uint64_t& out,OperationBudget& budget,bool create_if_absent=true) noexcept;
    // stage에서도 optional scalar/compound에 동일 초기화 정책을 적용한다.
    Status ensure_optional(std::uint64_t parent,LayoutAddress address,OperationBudget& budget) noexcept;
    // Clear 실패 후보는 commit할 수 없다.
    Status clear(ClearMode mode,const ValueSelector& selector,OperationBudget& budget) noexcept;
    // 변환 전용 reader 선언 기본값: 하위 enum도 PSM clear의 첫 literal로 바꾸지 않는다.
    Status clear_member_value(std::uint64_t parent,MemberId member,OperationBudget& budget) noexcept;
    Status clear_optional(std::uint64_t parent,LayoutAddress address,OperationBudget& budget) noexcept;
    // 명시된 optional 구조체 자식만 제거한다. 부재를 생성하거나 기본값으로 바꾸지 않는다.
    // stage 내 실제 child 출처 검증 후 기존 subtree reclaim 경로를 사용한다.
    Status clear_structure_child(std::uint64_t parent,LayoutAddress address,std::uint32_t expected_node,
                                 OperationBudget& budget) noexcept;

    Status reset_map_for_conversion(std::uint64_t instance,OperationBudget& budget) noexcept;
    Status reset_subtree_for_conversion(std::uint64_t instance,OperationBudget& budget) noexcept;
    Status reset_text_element(std::uint64_t instance,std::size_t index,OperationBudget& budget) noexcept;
    // TryConstruct의 선언 기본값은 PSM clear의 enum 첫 literal/sequence 원소 삭제와 다르다.
    Status reset_collection_element_for_conversion(std::uint64_t instance,std::size_t index,OperationBudget& budget) noexcept;
    Status insert_default_map_value_for_conversion(std::uint64_t instance,const MapKey& key,OperationBudget& budget) noexcept;
    Status prepare_collection(std::uint64_t instance,std::size_t count,OperationBudget& budget) noexcept;
    // Insert once into an edit candidate. Supply either a scalar or a child destination.
    Status insert_unique_map_entry(std::uint64_t instance,const MapKey& key,const ValueInput* scalar,
                                   std::uint64_t* child,OperationBudget& budget) noexcept;
    // 미발행 compound map entry를 준비한다. 실패한 stage는 발행 금지.
    Status prepare_map_entry(std::uint64_t instance,const MapKey& key,std::uint64_t& out,
                             OperationBudget& budget) noexcept;
    // stage 내부의 scalar map upsert; decoder duplicate 정책은 별도 wire에서 검사.
    Status write_map_scalar(std::uint64_t instance,const MapKey& key,const ValueInput& input,
                            OperationBudget& budget) noexcept;
    // stage candidate의 현재 child ID만 제공. abort/poison/commit 이후 사용 불가.
    Status collection_child(std::uint64_t instance,std::size_t index,std::uint64_t& out,
                            OperationBudget& budget) const noexcept;
    Status write_collection_value(std::uint64_t instance,std::uint64_t index,const ValueInput& input,
                                  OperationBudget& budget) noexcept;
    Status write_collection_block(std::uint64_t instance,BulkRequest request,ByteView input,
                                  OperationBudget& budget) noexcept;
    // 신뢰된 동기 fill. callback 도중 stage/root 재진입은 금지한다.
    // 실패 또는 revoke 시 후보는 commit 불가. root payload에는 쓰지 않는다.
    Status fill_collection_block(std::uint64_t instance,BulkRequest request,void* context,
                                 FillBlockFn fill,OperationBudget& budget) noexcept;
    // 명시 검증은 누적 budget을 사용한다. 성공 이후 mutation을 금지하고 commit만 허용.
    Status verify(OperationBudget& budget) noexcept;
    Status commit_checked(OperationBudget& budget) noexcept;
    // 발행 전 재검사. swap/reset은 할당하지 않으며 root storage ID는 유지한다.
    Status commit() noexcept;
    // 본 stage만 해제한다. 이미 회수된 stage는 다른 authority에 영향을 주지 않는다.
    void abort() noexcept;
private:
    friend class NativeData;
    friend class DynamicDecoder;
    friend class GraphReader;
    // Only GraphReader supplies a complete, ordered FINAL primitive layout.
    // This synchronous source has no user callbacks and cannot retain a slot.
    template<class Source>
    Status decode_fixed_record(std::uint64_t instance,LayoutAddress first,std::size_t count,
                               OperationBudget& budget,Source&& source) {
        if(!open() || purpose_!=Purpose::Decode)return Status::Precondition;
        auto& payload=*control_->staged_payload;
        const auto ready=isolate(payload,instance,budget);
        if(ready!=Status::Ok)return ready;
        auto* record=NativeData::record_at(payload,instance);
        if(!record || !NativeData::matches_slot(payload,*record,first) ||
           record->aggregate.fields.size()!=count)return Status::Error;
        for(std::size_t i=0;i<count;++i){
            FixedScalarValue value;
            const auto status=source(i,value);
            if(status!=Status::Ok)return status;
            record->aggregate.fields[i].value.emplace(std::in_place_type<FixedScalarValue>,value);
        }
        return Status::Ok;
    }

    // Decode 목적의 Map은 기존 target entries를 먼저 후보에서 제거하고
    // 모든 새 key를 unique insert한다. 일반 Edit의 upsert 경로와 구별.
    Status reset_map_for_decode(std::uint64_t instance,OperationBudget& budget) noexcept;
    Status insert_map_scalar_for_decode(std::uint64_t instance,const MapKey& key,
                                        const ValueInput& input,OperationBudget& budget) noexcept;
    Status insert_map_child_for_decode(std::uint64_t instance,const MapKey& key,
                                       std::uint64_t& out,OperationBudget& budget) noexcept;
    // decoder는 명시 scalar branch를 읽을 예정이므로 Unknown default를 먼저
    // 합성할 필요가 없다. compound subtree는 기존 정상 생성 경로를 유지한다.
    Status select_union_for_decode(std::uint64_t instance,const ValueInput& input,
                                  std::optional<MemberId>& out,OperationBudget& budget) noexcept;
    // 읽기/제거를 포함한 Edit candidate의 실제 구조체 자식 출처를 공통 검사한다.
    // 부재 optional은 값 생성 없이 표현하며 필수 자식 부재/잘못된 소유권은 후보 결함이다.
    Status inspect_structure_child(std::uint64_t parent,LayoutAddress address,std::uint32_t expected_node,
                                   bool require_optional,OperationBudget& budget,
                                   std::optional<std::uint64_t>& out) noexcept;

    enum class Purpose {Edit,Decode};
    // poison은 StorageState::stage_poisoned의 단일 권한 상태로 관리한다.
    enum class Phase {Open,Verified,Committed,Aborted};
    Status append_edit(NativeData::SlotChange&& change,OperationBudget& budget) noexcept;
    Status journal_default(std::uint64_t parent,std::size_t slot,bool ensure,OperationBudget& budget) noexcept;
    const NativeData::PayloadState& view_payload(std::uint64_t instance) const noexcept;
    Status isolate_tree(std::uint64_t root,OperationBudget& budget) noexcept;
    Status isolate_path(std::uint64_t base,const ValueSelector& path,OperationBudget& budget,bool clear) noexcept;
    Status isolate(NativeData::PayloadState& candidate,std::uint64_t instance,OperationBudget& budget) noexcept;
    Status materialize(OperationBudget& budget,std::uint64_t instance=0) noexcept;
    Status edit_block(std::uint64_t instance,TypedBlock*& out,OperationBudget& budget) noexcept;
    Status publish_edits(NativeData::PayloadState& target,bool apply) noexcept;
    bool authority() const noexcept;
    bool open() const noexcept;
    // Edit verify와 Decode seal은 동일 구조 검증/poison 경계를 공유한다.
    Status verify_stage(Purpose expected,OperationBudget& budget) noexcept;
    Status seal_verified_decode(OperationBudget& budget) noexcept;
    std::shared_ptr<NativeData::StorageState> control_;
    std::uint64_t serial_=0,revision_=0;
    Purpose purpose_=Purpose::Edit;
    Phase phase_=Phase::Aborted;
    // decode 전용 신규 collection shape에서만 default 없는 extent 준비를 허용.
    bool fresh_collection_=false;
};


// DAT의 내부 공통 key 변환 entry; NativeData와 동일 검증 경로를 사용한다.
Status validate_map_key(const TypeRef& type,const MapKey& key,OperationBudget& budget) noexcept;
Status parse_map_key(const TypeRef& type,std::string_view text,OperationBudget& budget,MapKey& out) noexcept;
Status format_map_key(const TypeRef& type,const MapKey& key,OperationBudget& budget,std::string& out) noexcept;
// Typed JSON, XML simple content and unqualified structure documents.
// JSON maps are arrays of [key,value] pairs. Structural writes use a DAT stage.
enum class DataSyntax {Json,Xml,XmlQualified};
Status read_text(DataSyntax,std::string_view,NativeData&,OperationBudget&) noexcept;
Status write_text(DataSyntax,const NativeData&,OperationBudget&,std::string&) noexcept;
} // namespace dds::xtypes::detail
