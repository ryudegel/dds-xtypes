#pragma once

#include "NameValidation.hpp"
#include "OperationBudget.hpp"
#include "TypeRef.hpp"

#include <algorithm>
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
};
struct TypeParseOptions {
    TypeSyntax syntax;
    std::vector<std::string> include_roots;
    TypeParseLimits limits;
    AggregateExt default_ext=AggregateExt::Appendable;
    IdlInputForm idl_input=IdlInputForm::Preprocessed;
    ParserMemoryPolicy memory=ParserMemoryPolicy::AccountedPeakRequired;
};
struct ParsedTypeDocument {std::vector<TypeRef> roots;};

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
public:
    virtual ~TypeSourceResolver() noexcept=default;
    // Provider는 읽기 또는 할당 전에 max_bytes를 확인한다. request view를 보관하지 않는다.
    virtual Status resolve(const ParserSourceRequest&,OperationBudget&,ParserSourceText&) noexcept=0;
};
// Provider owns the read/materialization accounting. Recheck the returned
// extent before passing the document to a grammar; never expose a rejected
// candidate. A provider cannot use a larger result to bypass max_bytes.
inline Status resolve_parser_source(TypeSourceResolver& resolver,const ParserSourceRequest& request,
        std::size_t path_limit,std::size_t session_remaining,OperationBudget& budget,
        ParserSourceText& out) noexcept {
    ParserSourceText candidate;
    const auto status=resolver.resolve(request,budget,candidate);
    if(status!=Status::Ok)return status;
    const auto extent=parser_source_extent(candidate,path_limit,request.max_bytes,session_remaining);
    if(extent!=Status::Ok)return extent;
    out.uri.swap(candidate.uri);out.text.swap(candidate.text);
    return Status::Ok;
}
class TypeParserBackend {
public:
    virtual ~TypeParserBackend() noexcept=default;
    virtual Status parse(const ParserSourceText&,const TypeParseOptions&,TypeSourceResolver&,
                         OperationBudget&,ParsedTypeDocument&) const noexcept=0;
};

// 기존 builder가 size_t 참조로 돌려준 순수 semantic work를 같은
// OperationBudget에 반영한다. 실패 경로의 소비도 되돌리지 않는다.
class ParserSemanticWork final {
public:
    explicit ParserSemanticWork(OperationBudget& budget) noexcept
        :budget_(budget),initial_(budget.remaining().steps),remaining_(initial_) {}
    ParserSemanticWork(const ParserSemanticWork&)=delete;
    ParserSemanticWork& operator=(const ParserSemanticWork&)=delete;
    ~ParserSemanticWork() noexcept {(void)budget_.charge(initial_-remaining_,0,0);}
    std::size_t& remaining() noexcept{return remaining_;}
private:
    OperationBudget& budget_;
    std::size_t initial_,remaining_;
};

class TypeParser final {
public:
    TypeParser(std::shared_ptr<TypeSourceResolver> resolver,std::shared_ptr<const TypeParserBackend> idl,
               std::shared_ptr<const TypeParserBackend> xml) noexcept
        :resolver_(std::move(resolver)),idl_(std::move(idl)),xml_(std::move(xml)){}

    Status load_document(const ParserSourceText& source,const TypeParseOptions& options,
                         OperationBudget& budget,ParsedTypeDocument& out) const noexcept {
        const auto* parser=backend(options.syntax);
        if(!parser)return Status::Unsupported;
        if(!resolver_)return Status::Precondition;
        const auto st=check_options(options,budget);
        return st==Status::Ok?parse(*parser,source,options,budget,out):st;
    }

    Status load_uri(std::string_view uri,const TypeParseOptions& options,
                    OperationBudget& budget,ParsedTypeDocument& out) const noexcept {
        const auto* parser=backend(options.syntax);
        if(!parser)return Status::Unsupported;
        if(!resolver_)return Status::Precondition;
        auto st=check_options(options,budget);if(st!=Status::Ok)return st;
        st=check_text(uri,options.limits.path_bytes,budget);if(st!=Status::Ok)return st;
        ParserSourceText source;
        const auto cap=parser_source_allowance(options.limits.source_bytes,options.limits.max_session_bytes);
        st=resolve_parser_source(*resolver_,{SourceRequestKind::RootUri,{},uri,options.include_roots,cap},
            options.limits.path_bytes,options.limits.max_session_bytes,budget,source);
        return st==Status::Ok?parse(*parser,source,options,budget,out):st;
    }

private:
    const TypeParserBackend* backend(TypeSyntax syntax) const noexcept {
        if(syntax==TypeSyntax::Idl)return idl_.get();
        if(syntax==TypeSyntax::Xml)return xml_.get();
        return nullptr;
    }

    static Status check_text(std::string_view text,std::size_t limit,OperationBudget& budget) noexcept {
        if(text.size()>limit)return Status::LimitExceeded;
        const auto st=budget.charge(text.size(),0,0);if(st!=Status::Ok)return st;
        return !text.empty() && valid_utf8_no_nul(text)?Status::Ok:Status::InvalidArgument;
    }

    static Status check_options(const TypeParseOptions& options,OperationBudget& budget) noexcept {
        const auto& l=options.limits;
        if(!l.source_bytes || !l.path_bytes || !l.type_count || !l.max_session_bytes ||
           !l.syntax_depth || !l.syntax_items)return Status::InvalidArgument;
        if(options.include_roots.size()>l.include_count)return Status::LimitExceeded;
        for(const auto& path:options.include_roots){
            const auto st=check_text(path,l.path_bytes,budget);if(st!=Status::Ok)return st;
        }
        return Status::Ok;
    }

    Status parse(const TypeParserBackend& parser,const ParserSourceText& source,const TypeParseOptions& options,
                 OperationBudget& budget,ParsedTypeDocument& out) const noexcept {
        const auto& l=options.limits;
        auto st=parser_source_extent(source,l.path_bytes,l.source_bytes,l.max_session_bytes);
        if(st!=Status::Ok)return st;
        st=check_text(source.uri,l.path_bytes,budget);if(st!=Status::Ok)return st;
        st=check_text(source.text,l.source_bytes,budget);if(st!=Status::Ok)return st;

        // Provider와 parser가 완성한 임시 문서만 받는다. 전체 root의 provenance를
        // 확인한 뒤 caller의 결과를 교체한다.
        ParsedTypeDocument next;
        st=parser.parse(source,options,*resolver_,budget,next);if(st!=Status::Ok)return st;
        if(next.roots.size()>l.type_count)return Status::LimitExceeded;
        if(!next.roots.empty()) {
            const auto& first=next.roots.front();
            if(!first)return Status::Malformed;
            const auto arena=first.arena();
            const auto metadata=first.metadata();
            for(const auto& root:next.roots){
                st=budget.charge(1,1,0);if(st!=Status::Ok)return st;
                if(!root || root.arena()!=arena || root.metadata()!=metadata)
                    return Status::Malformed;
            }
        }
        out.roots.swap(next.roots);return Status::Ok;
    }

    std::shared_ptr<TypeSourceResolver> resolver_;
    std::shared_ptr<const TypeParserBackend> idl_,xml_;
};

} // namespace dds::xtypes::detail
