// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "TypeDiscoveryXcdr2.hpp"
#include <dds/xtypes/detail/TypeRegistry.hpp>
#include <dds/xtypes/detail/TypeLookupStore.hpp>
#include <mutex>
#include <cstdint>
#include <new>
#include <stdexcept>
#include <utility>
#include <map>
#include <memory>
#include <optional>
#include <vector>

namespace dds::xtypes::type_object_preview {

// One service per store incarnation. RPC transport supplies the authenticated
// peer and increasing request serials. The clock is owned by the store.
struct LookupLimits {
    std::size_t sessions,assemblies,per_peer,reply_items,assembly_items,retained_bytes;
    std::uint64_t ttl;
    std::size_t pinned_snapshots=64;
};
struct LookupUsage {
    std::size_t records=0,retained_bytes=0,pinned_snapshots=0,sessions=0,assemblies=0;
};
struct AssemblyTicket {std::uint64_t incarnation=0,serial=0;};
struct AssemblyRequest {std::uint64_t serial=0;detail::TypeObjectQuery query;};
struct AssemblyProgress {
    std::vector<TypeIdentifier> missing;
    bool awaiting_reply=false,ready_to_verify=false;
};
class LookupAdvertisementLease final {
    friend class TypeLookupService;
    detail::TypeLookupStore::RecordLease records_;
    std::shared_ptr<const NativePublication> publication_;
    std::shared_ptr<const detail::TypeLookupStore> store_;
public:
    LookupAdvertisementLease() noexcept=default;
    LookupAdvertisementLease(const LookupAdvertisementLease&) noexcept=default;
    LookupAdvertisementLease& operator=(const LookupAdvertisementLease&) noexcept=default;
    LookupAdvertisementLease(LookupAdvertisementLease&&) noexcept=default;
    LookupAdvertisementLease& operator=(LookupAdvertisementLease&&) noexcept=default;
    ~LookupAdvertisementLease() noexcept=default;
    explicit operator bool() const noexcept {return publication_ && store_ && records_;}
    const NativePublication* get() const & noexcept {return publication_.get();}
    const NativePublication* get() const && =delete;
};

class PairedEndpointLease final {
    friend class TypeLookupService;
    std::optional<detail::EndpointSupportLease> endpoint_;
    LookupAdvertisementLease advertisement_;
public:
    explicit operator bool() const noexcept {return endpoint_ && advertisement_;}
    const detail::EndpointSupportLease* endpoint() const & noexcept {return endpoint_?&*endpoint_:nullptr;}
    const detail::EndpointSupportLease* endpoint() const && =delete;
    const LookupAdvertisementLease& advertisement() const & noexcept {return advertisement_;}
    const LookupAdvertisementLease& advertisement() const && =delete;
};

class TypeLookupService final {
    using Status=detail::Status;
    using Budget=detail::OperationBudget;
    using Peer=detail::LookupPeer;
    using Record=detail::ObjectRecord;
    using Deadline=detail::LookupDeadline;
    using Entry=detail::TypeIdentifierWithSize;
    using Continuation=detail::WireContinuation;
    struct Key {
        bool first;
        EquivalenceHash second;
        std::int32_t length=0;
        bool operator==(const Key& other) const noexcept {
            return first==other.first && second==other.second && length==other.length;
        }
    };
    struct Cursor {
        Peer peer;
        Deadline deadline;
        std::vector<std::weak_ptr<const NativePublication>> leases;
        std::vector<Key> roots;
        std::vector<Entry> entries;
        std::size_t offset,bytes;
    };
    struct Assembly {
        Peer peer;
        Deadline deadline;
        std::uint64_t request=0;
        std::vector<Key> expected,pending;
        detail::MixedLookupReply reply;
        std::size_t bytes=0;
    };
    std::shared_ptr<detail::TypeLookupStore> store_;
    LookupLimits limits_;
    mutable std::mutex mutex_;
    std::vector<std::weak_ptr<const NativePublication>> pins_;
    std::map<std::uint64_t,Cursor> sessions_;
    std::map<std::uint64_t,Assembly> assemblies_;
    std::uint64_t next_=1;
    std::size_t retained_=0;
    static bool same(const Peer& a,const Peer& b) noexcept;
    static bool key(const TypeIdentifier& id,Key& out) noexcept;
    static TypeIdentifier identifier(const Key& k);
    static bool contains(const std::vector<Key>& keys,const Key& k);
    static bool received(const Assembly& a,const Key& k);
    Status keys(const std::vector<TypeIdentifier>& ids,std::size_t cap,Budget& budget,
                std::vector<Key>& out) const;
    template<class Table> Status admit(const Table& table,const Peer& peer,std::size_t cap,Budget& b) const {
        if(!store_ || !peer.incarnation || !limits_.ttl || !limits_.reply_items)return Status::InvalidArgument;
        if(table.size()>=cap || next_==UINT64_MAX)return Status::LimitExceeded;
        auto st=b.charge(table.size(),0,0);if(st!=Status::Ok)return st;
        std::size_t n=0;for(const auto& item:table)if(same(item.second.peer,peer))++n;
        return n<limits_.per_peer?Status::Ok:Status::LimitExceeded;
    }
    template<class F> Status locked(F f) noexcept {
        try{std::lock_guard<std::mutex> lock(mutex_);return f();}
        catch(const std::bad_alloc&){return Status::NoMemory;}
        catch(const std::length_error&){return Status::LimitExceeded;}
        catch(...){return Status::Error;}
    }
    Status find(AssemblyTicket t,const Peer& p,Assembly*& out);
    Status issue(Assembly& a,const AssemblyRequest& request,Budget& budget);
    Status token(std::uint64_t serial,std::optional<Continuation>& out) const noexcept;
public:
    TypeLookupService(std::shared_ptr<detail::TypeLookupStore> store,LookupLimits limits)
        :store_(std::move(store)),limits_(limits){}
    Status usage(LookupUsage& out) const noexcept;
    Status pin_paired_endpoint(const detail::TypeRegistry& registry,detail::RegistrationToken token,
            const LookupAdvertisementLease& advertisement,Budget& budget,PairedEndpointLease& out) const noexcept;
    // Explicit local convention: group size is the resolved TypeObjectSeq extent.
    Status pin_component_sequence(const detail::TypeRef&,detail::ArenaLimits,cdr::Endianness,
            AdvertisementLimits,std::size_t,std::size_t,Budget&,LookupAdvertisementLease&) noexcept;
    Status pin_advertisement(const detail::TypeRef& type,cdr::Endianness endian,AdvertisementLimits policy,
            std::size_t bytes,std::size_t steps,Budget& budget,LookupAdvertisementLease& out) noexcept;
    Status get_types(const detail::TypeObjectQuery& query,Deadline deadline,Budget& budget,
                     detail::TypeObjectReply& out) const noexcept;
    // Local group sequences are not individual getTypes TypeObject bodies.
    Status get_snapshot(const detail::TypeObjectQuery& query,Deadline deadline,Budget& budget,
                        detail::MixedLookupReply& out) const noexcept;
    Status get_dependencies(const Peer& peer,const LookupAdvertisementLease& lease,
            const detail::DependencyQuery& q,Budget& budget,detail::DependencyPage& out) noexcept;
    Status get_dependencies(const Peer& peer,const std::vector<LookupAdvertisementLease>& leases,
            const detail::DependencyQuery& q,Budget& budget,detail::DependencyPage& out) noexcept;
private:
    Status page(const Peer& peer,const LookupAdvertisementLease* leases,std::size_t size,
            const detail::DependencyQuery& q,Budget& budget,detail::DependencyPage& out) noexcept;
public:
    // expected is the deduplicated union of the roots and all dependency pages.
    Status begin_assembly(const Peer& peer,const std::vector<TypeIdentifier>& expected,
            const AssemblyRequest& first,Budget& budget,AssemblyTicket& out) noexcept;
    Status expect_reply(AssemblyTicket t,const Peer& peer,const AssemblyRequest& r,Budget& b) noexcept;
    Status stage_reply(AssemblyTicket t,const Peer& peer,const AssemblyRequest& r,
                       const detail::TypeObjectReply& reply,Budget& b) noexcept;
    Status stage_snapshot(AssemblyTicket t,const Peer& peer,const AssemblyRequest& r,
                          const detail::MixedLookupReply& reply,Budget& b) noexcept;
private:
    Status stage(AssemblyTicket t,const Peer& peer,const AssemblyRequest& r,
                 const std::vector<Record>& objects,bool groups,Budget& b) noexcept;
public:
    Status progress(AssemblyTicket t,const Peer& peer,Budget& b,AssemblyProgress& out) noexcept;
    Status verify_and_publish(AssemblyTicket t,const Peer& peer,const TypeInformationAdvertisement& ad,
            const CompleteToMinimalIds& mapping,std::size_t bytes,std::size_t steps,Budget& budget,
            std::optional<VerifiedOrdinaryLookupSnapshot>& out) noexcept;
    Status publish_snapshot(AssemblyTicket t,const Peer& peer,const Entry& complete,const Entry& minimal,
            const CompleteToMinimalIds& mapping,detail::ArenaLimits limits,std::size_t bytes,
            std::size_t steps,Budget& b) noexcept;
    // Pass both roots and the completed dependency pages, including hidden totals.
    Status publish_component_sequence(AssemblyTicket,const Peer&,const TypeInformationAdvertisement&,
            const CompleteToMinimalIds&,detail::ArenaLimits,std::size_t,std::size_t,Budget&) noexcept;
    Status cancel(AssemblyTicket t) noexcept;
    Status cancel_peer(const Peer& peer,Budget& b) noexcept;
    Status expire(Budget& b) noexcept;
private:
    Status publish_checked(AssemblyTicket,const Peer&,const Entry&,const Entry&,const CompleteToMinimalIds&,
            detail::ArenaLimits,std::size_t,std::size_t,Budget&,const TypeInformationAdvertisement*) noexcept;
    Status cleanup(const Peer* peer,Budget& b) noexcept;
};

} // namespace dds::xtypes::type_object_preview
