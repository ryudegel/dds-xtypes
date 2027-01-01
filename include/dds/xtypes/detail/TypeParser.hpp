// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include "NameValidation.hpp"
#include "OperationBudget.hpp"
#include "TypeRef.hpp"

#include <algorithm>
#include <array>
#include <limits>
#include <memory>
#include <new>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

enum class TypeSyntax {Idl,Xml,Xsd,Json};
enum class ParserMemoryPolicy {AccountedPeakRequired,SourceBoundedDom};
enum class IdlInputForm {Preprocessed,RestrictedIncludes};
enum class SourceRequestKind {RootUri,XmlInclude,IdlQuotedInclude,IdlAngleInclude};

struct ParserSourceText {std::string uri,text;};
struct ParserSourceRequest {
    SourceRequestKind kind;
    std::string_view referring_uri,reference;
    const std::vector<std::string>& include_roots;
    std::size_t max_bytes;
};
struct TypeParseLimits {
    std::size_t source_bytes=0,path_bytes=0,include_count=0,type_count=0,include_depth=0;
    std::size_t max_session_bytes=0,syntax_depth=64,syntax_items=65536;
    // Zero bytes disallows nonempty diagnostic text; zero count disables diagnostics.
    std::size_t max_diagnostic_bytes=0,diagnostics=32;
};
struct TypeParseOptions {
    TypeSyntax syntax;
    std::vector<std::string> include_roots;
    TypeParseLimits limits;
    AggregateExt default_ext=AggregateExt::Appendable;
    IdlInputForm idl_input=IdlInputForm::Preprocessed;
    ParserMemoryPolicy memory=ParserMemoryPolicy::AccountedPeakRequired;
};
// Success-only owning diagnostics; failure uses the fixed ParseFailure witness.
struct ParserDiagnostic {
    Status status=Status::Ok;
    std::string uri,message;
    std::size_t line=0,column=0;
};
struct ParsedTypeDocument {
    std::vector<TypeRef> roots;
    std::vector<ParserDiagnostic> diagnostics{};
    void swap(ParsedTypeDocument& other) noexcept {
        roots.swap(other.roots);diagnostics.swap(other.diagnostics);
    }
};

// FRONT_SPI bounded failure witness; zero line/column means unavailable.
// URI is copied while the source is still alive, never a borrowed token.
struct ParseFailure {
    Status status=Status::Ok;
    std::size_t line=0,column=0;
    std::array<char,256> uri{};
    bool uri_truncated=false;
};
// The first failure in the call-local candidate wins. No allocation.
inline void record_parse_failure(ParseFailure& out,Status status,std::string_view uri={},
                                 std::size_t line=0,std::size_t column=0) noexcept {
    if(status==Status::Ok || out.status!=Status::Ok)return;
    out.status=status;out.line=line;out.column=column;
    const auto count=(std::min)(uri.size(),out.uri.size()-1);
    for(std::size_t i=0;i<count;++i)out.uri[i]=uri[i];
    out.uri[count]='\0';out.uri_truncated=uri.size()>count;
}

// The same overflow-safe source admission is used for root and include
// documents. It does not allocate or charge; callers retain their grammar's
// empty-text, UTF-8, traversal and source-cache policies.
inline Status parser_source_extent(const ParserSourceText& source,std::size_t path_limit,
        std::size_t source_limit,std::size_t session_remaining) noexcept {
    if(source.uri.size()>path_limit || source.text.size()>source_limit ||
       source.uri.size()>session_remaining || source.text.size()>session_remaining-source.uri.size())
        return Status::LimitExceeded;
    return Status::Ok;
}
inline std::size_t parser_source_allowance(std::size_t source_limit,std::size_t session_remaining) noexcept {
    return (std::min)(source_limit,session_remaining);
}

// Both grammars reserve the same logical root-vector work before allocation.
// Overflow is a size limit, whereas an insufficient caller budget is distinct.
inline Status charge_parser_root_storage(std::size_t count,OperationBudget& budget) noexcept {
    if(count>(std::numeric_limits<std::size_t>::max)()/sizeof(TypeRef))
        return Status::LimitExceeded;
    return budget.charge(count,count,count*sizeof(TypeRef));
}

class TypeSourceResolver {
protected:
    TypeSourceResolver() noexcept=default;
public:
    TypeSourceResolver(const TypeSourceResolver&)=delete;
    TypeSourceResolver& operator=(const TypeSourceResolver&)=delete;
    virtual ~TypeSourceResolver() noexcept=default;
    // Strict peak is an explicit opt-in contract of the provider and backend.
    // The existing implementations do not advertise it; an injected provider
    // claiming it must enforce its full allocation bound before materializing.
    virtual bool supports_accounted_peak() const noexcept {return false;}
    // Provider는 읽기 또는 할당 전에 max_bytes를 확인한다. request view를 보관하지 않는다.
    virtual Status resolve(const ParserSourceRequest&,OperationBudget&,ParserSourceText&) noexcept=0;
};
// Provider owns the read/materialization accounting. Recheck the returned
// extent before passing the document to a grammar; never expose a rejected
// candidate. A provider cannot use a larger result to bypass max_bytes.
inline Status resolve_parser_source(TypeSourceResolver& resolver,const ParserSourceRequest& request,
        std::size_t path_limit,std::size_t session_remaining,OperationBudget& budget,
        ParserSourceText& out) noexcept {
    // The resolver must observe both source/session and caller materialization
    // limits before I/O. This is a logical bound, not a heap/allocator proof.
    const auto allowance=budget.remaining().bytes;
    if(!allowance)return Status::BudgetExceeded;
    const auto source_cap=(std::min)(request.max_bytes,session_remaining);
    const ParserSourceRequest bounded{request.kind,request.referring_uri,request.reference,
        request.include_roots,(std::min)(source_cap,allowance)};
    ParserSourceText candidate;
    const auto status=resolver.resolve(bounded,budget,candidate);
    if(status!=Status::Ok)return status;
    const auto extent=parser_source_extent(candidate,path_limit,source_cap,session_remaining);
    if(extent!=Status::Ok)return extent;
    // Check the pre-call allowance, since a conforming resolver has already
    // debited its materialization. Do not debit its work twice or refund it.
    if(candidate.uri.size()>allowance || candidate.text.size()>allowance-candidate.uri.size())
        return Status::BudgetExceeded;
    out.uri.swap(candidate.uri);out.text.swap(candidate.text);
    return Status::Ok;
}
class TypeParserBackend {
public:
    virtual ~TypeParserBackend() noexcept=default;
    // Opt in only with an independently bounded allocation implementation.
    virtual bool supports_accounted_peak() const noexcept {return false;}
    // Backend owns diagnostic materialization: enforce count/text caps and charge
    // allocations before producing diagnostics. The facade rechecks content.
    // Failure leaves the entire output document unchanged.
    virtual Status parse(const ParserSourceText&,const TypeParseOptions&,TypeSourceResolver&,
                         OperationBudget&,ParsedTypeDocument&) const noexcept=0;
    // Additive internal preview capability. Existing backend source remains
    // valid; binary compatibility of the backend vtable requires verification.
    // Failure replaces the call-local witness; success leaves it unchanged.
    virtual Status parse_with_failure(const ParserSourceText& source,const TypeParseOptions& options,
                         TypeSourceResolver& resolver,OperationBudget& budget,
                         ParsedTypeDocument& out,ParseFailure* failure) const noexcept {
        const auto st=parse(source,options,resolver,budget,out);
        if(failure && st!=Status::Ok){
            ParseFailure next{};record_parse_failure(next,st);*failure=next;
        }
        return st;
    }
};

// Synchronous semantic validators borrow the authoritative step counter.
// A snapshot settled in a destructor can lose work when nested/direct charges
// consume its allowance. Only decrement through debit_validation_steps;
// do not retain the reference, reset it or escape the operation's lifetime.
class ParserSemanticWork final {
public:
    explicit ParserSemanticWork(OperationBudget& budget) noexcept:budget_(budget) {}
    ParserSemanticWork(const ParserSemanticWork&)=delete;
    ParserSemanticWork& operator=(const ParserSemanticWork&)=delete;
    std::size_t& remaining() noexcept{return budget_.remaining_.steps;}
private:
    OperationBudget& budget_;
};

class TypeParser final {
public:
    TypeParser(std::shared_ptr<TypeSourceResolver> resolver,std::shared_ptr<const TypeParserBackend> idl,
               std::shared_ptr<const TypeParserBackend> xml) noexcept
        :resolver_(std::move(resolver)),idl_(std::move(idl)),xml_(std::move(xml)){}

    Status load_named_uri(std::string_view uri,std::string_view name,const TypeParseOptions& options,
        OperationBudget& budget,TypeRef& out,ParseFailure* failure=nullptr) const noexcept;
    Status load_named_document(const ParserSourceText& source,std::string_view name,const TypeParseOptions& options,
        OperationBudget& budget,TypeRef& out,ParseFailure* failure=nullptr) const noexcept;
    // Admission without reading or parsing a source. Used by owning
    // composition before copying immutable options into its context.
    Status validate_configuration(const TypeParseOptions& options,OperationBudget& budget) const noexcept;

    Status load_document(const ParserSourceText& source,const TypeParseOptions& options,
                         OperationBudget& budget,ParsedTypeDocument& out) const noexcept;

    Status load_uri(std::string_view uri,const TypeParseOptions& options,
                    OperationBudget& budget,ParsedTypeDocument& out) const noexcept;

    Status load_document(const ParserSourceText& source,const TypeParseOptions& options,
                         OperationBudget& budget,ParsedTypeDocument& out,ParseFailure* failure) const noexcept;
    Status load_uri(std::string_view uri,const TypeParseOptions& options,
                    OperationBudget& budget,ParsedTypeDocument& out,ParseFailure* failure) const noexcept;

private:
    const TypeParserBackend* backend(TypeSyntax syntax) const noexcept {
        if(syntax==TypeSyntax::Idl)return idl_.get();
        if(syntax==TypeSyntax::Xml)return xml_.get();
        return nullptr;
    }

    static Status check_text(std::string_view text,std::size_t limit,OperationBudget& budget) noexcept;

    static Status check_options(const TypeParseOptions& options,OperationBudget& budget) noexcept;
    Status check_configuration(const TypeParseOptions& options,OperationBudget& budget) const noexcept;

    Status parse(const TypeParserBackend& parser,const ParserSourceText& source,const TypeParseOptions& options,
                 OperationBudget& budget,ParsedTypeDocument& out,ParseFailure* failure) const noexcept;

    std::shared_ptr<TypeSourceResolver> resolver_;
    std::shared_ptr<const TypeParserBackend> idl_,xml_;
};

} // namespace dds::xtypes::detail
