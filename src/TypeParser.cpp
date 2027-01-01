// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/TypeParser.hpp>
#include <dds/xtypes/detail/ExternalTypeSource.hpp>
#include <dds/xtypes/detail/NameValidation.hpp>
#include <set>

namespace dds::xtypes::detail {

namespace {
// Only a final failure is recorded; no allocation or extra budget charge.
Status parser_failure(Status status,OperationBudget& budget,ParseFailure* failure,
                      std::string_view uri={},ErrorStage stage=ErrorStage::Validation) noexcept {
    if(status!=Status::Ok){
        ErrorContext error{};error.code=status;error.stage=stage;
        budget.record_failure(error);
        if(failure){ParseFailure next{};record_parse_failure(next,status,uri);*failure=next;}
    }
    return status;
}
// Count and cumulative text bytes are distinct from backend allocation work.
Status validate_diagnostics(const ParsedTypeDocument& doc,const TypeParseLimits& limits,
                            OperationBudget& budget) noexcept {
    if(doc.diagnostics.size()>limits.diagnostics)return Status::LimitExceeded;
    auto remaining=limits.max_diagnostic_bytes;
    for(const auto& diagnostic:doc.diagnostics){
        if(diagnostic.uri.size()>limits.path_bytes || diagnostic.uri.size()>remaining)
            return Status::LimitExceeded;
        remaining-=diagnostic.uri.size();
        if(diagnostic.message.size()>remaining)return Status::LimitExceeded;
        remaining-=diagnostic.message.size();
        auto st=budget.charge(1,1,0);if(st!=Status::Ok)return st;
        st=budget.charge(diagnostic.uri.size(),0,0);if(st!=Status::Ok)return st;
        st=budget.charge(diagnostic.message.size(),0,0);if(st!=Status::Ok)return st;
        if((!diagnostic.uri.empty() && !valid_utf8_no_nul(diagnostic.uri)) ||
           (!diagnostic.message.empty() && !valid_utf8_no_nul(diagnostic.message)))
            return Status::Malformed;
    }
    return Status::Ok;
}
} // namespace

Status TypeParser::check_configuration(const TypeParseOptions& options,OperationBudget& budget) const noexcept {
    const auto* parser=backend(options.syntax);
    if(!parser)return Status::Unsupported;
    if(!resolver_)return Status::Precondition;
    const auto status=check_options(options,budget);
    if(status!=Status::Ok)return status;
    // A custom injected implementation must explicitly attest its strict
    // capability on both boundaries. The facade is not an allocator and
    // cannot turn SourceBoundedDom into an accounted-peak implementation.
    if(options.memory==ParserMemoryPolicy::AccountedPeakRequired &&
       (!resolver_->supports_accounted_peak() || !parser->supports_accounted_peak()))
        return Status::Unsupported;
    return Status::Ok;
}
Status TypeParser::validate_configuration(const TypeParseOptions& options,OperationBudget& budget) const noexcept {
    const auto status=check_configuration(options,budget);
    return status==Status::Ok?status:parser_failure(status,budget,nullptr);
}

Status TypeParser::load_document(const ParserSourceText& source,const TypeParseOptions& options,
                         OperationBudget& budget,ParsedTypeDocument& out) const noexcept {
    return load_document(source,options,budget,out,nullptr);
}

Status TypeParser::load_document(const ParserSourceText& source,const TypeParseOptions& options,
                         OperationBudget& budget,ParsedTypeDocument& out,ParseFailure* failure) const noexcept {
        const auto st=check_configuration(options,budget);
        return st==Status::Ok?parse(*backend(options.syntax),source,options,budget,out,failure):parser_failure(st,budget,failure);
    }

Status TypeParser::load_uri(std::string_view uri,const TypeParseOptions& options,
                    OperationBudget& budget,ParsedTypeDocument& out) const noexcept {
    return load_uri(uri,options,budget,out,nullptr);
}

Status TypeParser::load_uri(std::string_view uri,const TypeParseOptions& options,
                    OperationBudget& budget,ParsedTypeDocument& out,ParseFailure* failure) const noexcept {
        auto st=check_configuration(options,budget);if(st!=Status::Ok)return parser_failure(st,budget,failure);
        const auto* parser=backend(options.syntax);
        st=check_text(uri,options.limits.path_bytes,budget);if(st!=Status::Ok)return parser_failure(st,budget,failure);
        ParserSourceText source;
        const auto cap=parser_source_allowance(options.limits.source_bytes,options.limits.max_session_bytes);
        st=resolve_parser_source(*resolver_,{SourceRequestKind::RootUri,{},uri,options.include_roots,cap},
            options.limits.path_bytes,options.limits.max_session_bytes,budget,source);
        return st==Status::Ok?parse(*parser,source,options,budget,out,failure):parser_failure(st,budget,failure);
    }

Status TypeParser::check_text(std::string_view text,std::size_t limit,OperationBudget& budget) noexcept {
        if(text.size()>limit)return Status::LimitExceeded;
        const auto st=budget.charge(text.size(),0,0);if(st!=Status::Ok)return st;
        return !text.empty() && valid_utf8_no_nul(text)?Status::Ok:Status::InvalidArgument;
    }

Status TypeParser::check_options(const TypeParseOptions& options,OperationBudget& budget) noexcept {
        const auto& l=options.limits;
        if(options.memory!=ParserMemoryPolicy::AccountedPeakRequired && options.memory!=ParserMemoryPolicy::SourceBoundedDom)
            return Status::InvalidArgument;
        if(options.default_ext!=AggregateExt::Final && options.default_ext!=AggregateExt::Appendable &&
           options.default_ext!=AggregateExt::Mutable)return Status::InvalidArgument;
        if(options.syntax==TypeSyntax::Idl && options.idl_input!=IdlInputForm::Preprocessed &&
           options.idl_input!=IdlInputForm::RestrictedIncludes)return Status::InvalidArgument;
        if(!l.source_bytes || !l.path_bytes || !l.type_count || !l.max_session_bytes ||
           !l.syntax_depth || !l.syntax_items)return Status::InvalidArgument;
        if(options.include_roots.size()>l.include_count)return Status::LimitExceeded;
        for(const auto& path:options.include_roots){
            const auto st=check_text(path,l.path_bytes,budget);if(st!=Status::Ok)return st;
        }
        return Status::Ok;
    }

Status TypeParser::parse(const TypeParserBackend& parser,const ParserSourceText& source,const TypeParseOptions& options,
                 OperationBudget& budget,ParsedTypeDocument& out,ParseFailure* failure) const noexcept {
        const auto& l=options.limits;
        auto st=parser_source_extent(source,l.path_bytes,l.source_bytes,l.max_session_bytes);
        if(st!=Status::Ok)return parser_failure(st,budget,failure,source.uri);
        st=check_text(source.uri,l.path_bytes,budget);if(st!=Status::Ok)return parser_failure(st,budget,failure,source.uri);
        st=check_text(source.text,l.source_bytes,budget);if(st!=Status::Ok)return parser_failure(st,budget,failure,source.uri);

        // Provider와 parser가 완성한 임시 문서만 받는다. 전체 root의 provenance를
        // 확인한 뒤 caller의 결과를 교체한다.
        ParsedTypeDocument next;
        if(failure){
            ParseFailure witness{};
            st=parser.parse_with_failure(source,options,*resolver_,budget,next,&witness);
            if(st!=Status::Ok){
                // An injected backend may not know the failing source. Do
                // not fabricate a root URI or token location for includes.
                if(witness.status!=st){witness=ParseFailure{};record_parse_failure(witness,st);}
                *failure=witness;
                return parser_failure(st,budget,nullptr);
            }
        }else{
            st=parser.parse(source,options,*resolver_,budget,next);
            if(st!=Status::Ok)return parser_failure(st,budget,nullptr);
        }
        if(next.roots.size()>l.type_count)return parser_failure(Status::LimitExceeded,budget,failure,{},ErrorStage::Publication);
        if(!next.roots.empty()) {
            const auto& first=next.roots.front();
            if(!first)return parser_failure(Status::Malformed,budget,failure,{},ErrorStage::Publication);
            // Compare owning snapshot identity without reference-count traffic.
            for(const auto& root:next.roots){
                st=budget.charge(1,1,0);if(st!=Status::Ok)return parser_failure(st,budget,failure,{},ErrorStage::Publication);
                if(!root.same_model(first))
                    return parser_failure(Status::Malformed,budget,failure,{},ErrorStage::Publication);
            }
        }
        st=validate_diagnostics(next,l,budget);
        if(st!=Status::Ok)return parser_failure(st,budget,failure,{},ErrorStage::Publication);
        out.swap(next);return Status::Ok;
    }

void ExternalTypeLoading::validate_loaded_types(const std::vector<TypeRef>& result) {
    // Borrow names from owning immutable handles. Validate the full
    // document before exposing even its first declaration.
    std::set<std::string_view> names;
    for (const auto& type:result) {
        if (!type) throw std::invalid_argument("nil loaded type");
        if (!names.insert(canonical_name(binding_name(type.spec()))).second)
            throw std::invalid_argument("duplicate loaded type name");
    }
}

namespace {
struct NamedLookupBudgetFailure {};
void charge_named_lookup(OperationBudget* budget,std::size_t steps,std::size_t items=0) {
    if(budget && budget->charge(steps,items,0)!=Status::Ok)throw NamedLookupBudgetFailure{};
}
} // namespace

std::size_t ExternalTypeLoading::find_named(const std::vector<TypeRef>& types,std::string_view name) {
    return find_named(types,name,nullptr);
}

std::size_t ExternalTypeLoading::find_named(const std::vector<TypeRef>& types,std::string_view name,
                                           OperationBudget* budget) {
    charge_named_lookup(budget,name.size());
    const auto requested=canonical_name(name);
    for (std::size_t i=0;i<types.size();++i){
        charge_named_lookup(budget,1,1);
        const auto raw=binding_name(types[i].spec());
        charge_named_lookup(budget,raw.size());
        const auto candidate=canonical_name(raw);
        charge_named_lookup(budget,(std::min)(requested.size(),candidate.size()));
        if(candidate==requested)return i;
    }
    throw std::out_of_range("type not found in document");
}

Status TypeParser::load_named_uri(std::string_view uri,std::string_view name,const TypeParseOptions& options,
        OperationBudget& budget,TypeRef& out,ParseFailure* failure) const noexcept {
    ParsedTypeDocument result;
    const auto status=load_uri(uri,options,budget,result,failure);
    if(status!=Status::Ok)return status;
    const auto selected=ExternalTypeLoading::take_named(std::move(result.roots),name,budget,out);
    if(selected!=Status::Ok && failure){
        *failure=ParseFailure{};
        record_parse_failure(*failure,selected,uri);
    }
    return selected;
}

Status TypeParser::load_named_document(const ParserSourceText& source,std::string_view name,const TypeParseOptions& options,
        OperationBudget& budget,TypeRef& out,ParseFailure* failure) const noexcept {
    ParsedTypeDocument result;
    const auto status=load_document(source,options,budget,result,failure);
    if(status!=Status::Ok)return status;
    const auto selected=ExternalTypeLoading::take_named(std::move(result.roots),name,budget,out);
    if(selected!=Status::Ok && failure){
        *failure=ParseFailure{};
        record_parse_failure(*failure,selected,source.uri);
    }
    return selected;
}

Status ExternalTypeLoading::take_named(std::vector<TypeRef>&& types,std::string_view name,
                                     OperationBudget& budget,TypeRef& out) noexcept {
    Status status=Status::Ok;
    try {
        const auto index=find_named(types,name,&budget);
        auto next=std::move(types[index]);
        out=std::move(next);return Status::Ok;
    }catch(const NamedLookupBudgetFailure&){status=Status::BudgetExceeded;}
     catch(const std::bad_alloc&){status=Status::NoMemory;}
     catch(const std::out_of_range&){status=Status::NotFound;}
     catch(const std::invalid_argument&){status=Status::InvalidArgument;}
     catch(...){status=Status::Error;}
    ErrorContext error{};error.code=status;error.stage=ErrorStage::Binding;
    budget.record_failure(error);return status;
}

} // namespace dds::xtypes::detail
