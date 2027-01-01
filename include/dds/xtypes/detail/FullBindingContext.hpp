// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include "BindingDataReference.hpp"
#include "TypeParser.hpp"
#include <atomic>
#include <cstdint>
#include <memory>
#include <utility>

namespace dds::xtypes::type_object_preview {struct TypeIdentifier;}
namespace dds::xtypes::detail {
class VerifiedTypeEvidence;

// Optional full composition, separate from type-only, parser-only and DAT
// authorities. Context retirement never retires an already published model.
struct BindingContext {
    Limits limits;
    DataAccessLimits data_limits;
};
struct FactoryEpoch {
    std::uint64_t context=0,generation=0;
};
enum class FactoryState {Active,Retired};

class FactoryContext final {
public:
    static Status create(const BindingContext&,OperationBudget&,std::shared_ptr<FactoryContext>&) noexcept;
    ~FactoryContext() noexcept=default;
    FactoryContext(const FactoryContext&)=delete;
    FactoryContext& operator=(const FactoryContext&)=delete;

    FactoryEpoch epoch() const noexcept;
    FactoryState state() const noexcept;
    Status retire() noexcept;
    Status admit(FactoryEpoch expected,BindingContext& out) const noexcept;
private:
    FactoryContext(std::uint64_t id,const BindingContext& context) noexcept
        :id_(id),context_(context) {}
    const std::uint64_t id_;
    const BindingContext context_;
    std::atomic<bool> active_{true};
};

// One owning parser composition for both PSMs. TypeParser already owns its
// resolver and backend; do not create another resolver or global provider.
// Wire evidence import deliberately does not accept an unverified DTO.
class FullBindingContext final {
public:
    FullBindingContext() noexcept=default;
    static Status create(std::shared_ptr<FactoryContext>,std::shared_ptr<const TypeParser>,
                         const TypeParseOptions&,OperationBudget&,FullBindingContext&) noexcept;
    Status load_uri(std::string_view,OperationBudget&,ParsedTypeDocument&,ParseFailure* = nullptr) const noexcept;
    Status load_document(const ParserSourceText&,OperationBudget&,ParsedTypeDocument&,ParseFailure* = nullptr) const noexcept;
    // Same native DAT authority, with the admitted factory's storage cap.
    // Retiring the factory prevents new samples, not access to old samples.
    Status create_data(const TypeRef&,OperationBudget&,BindingDataReference&) const noexcept;
    // Optional native wire adapter implementation; parser/DAT-only consumers
    // need not link the verified import translation unit.
    Status import_type(const VerifiedTypeEvidence&,const type_object_preview::TypeIdentifier&,
                       OperationBudget&,TypeRef&) const noexcept;
private:
    struct State;
    std::shared_ptr<const State> state_;
    Status admit(BindingContext&,OperationBudget&,ParseFailure*) const noexcept;
};

// Distinct facade tags over the same private implementation; no dependence
// on the opposite PSM's classes. Import requires the optional native wire
// adapter and is limited to the evidence scopes it actually admits.
struct TraditionalFullContextTag;
struct ModernFullContextTag;
template<class Tag> class FullParserContext final {
public:
    static Status create(std::shared_ptr<FactoryContext> factory,std::shared_ptr<const TypeParser> parser,
            const TypeParseOptions& options,OperationBudget& budget,FullParserContext& out) noexcept {
        return FullBindingContext::create(std::move(factory),std::move(parser),options,budget,out.context_);
    }
    Status load_uri(std::string_view uri,OperationBudget& budget,ParsedTypeDocument& out,
                    ParseFailure* failure=nullptr) const noexcept {
        return context_.load_uri(uri,budget,out,failure);
    }
    Status load_document(const ParserSourceText& source,OperationBudget& budget,ParsedTypeDocument& out,
                         ParseFailure* failure=nullptr) const noexcept {
        return context_.load_document(source,budget,out,failure);
    }
    Status create_data(const TypeRef& type,OperationBudget& budget,BindingDataReference& out) const noexcept {
        return context_.create_data(type,budget,out);
    }
    Status import_type(const VerifiedTypeEvidence& proof,const type_object_preview::TypeIdentifier& root,
                       OperationBudget& budget,TypeRef& out) const noexcept {
        return context_.import_type(proof,root,budget,out);
    }
private:
    FullBindingContext context_;
};
using TraditionalFullContext=FullParserContext<TraditionalFullContextTag>;
using ModernFullContext=FullParserContext<ModernFullContextTag>;

} // namespace dds::xtypes::detail
