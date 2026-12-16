#include <dds/xtypes/detail/TypeParser.hpp>
#include <dds/xtypes/detail/ExternalTypeSource.hpp>
#include <dds/xtypes/detail/NameValidation.hpp>
#include <set>

namespace dds::xtypes::detail {

Status TypeParser::load_document(const ParserSourceText& source,const TypeParseOptions& options,
                         OperationBudget& budget,ParsedTypeDocument& out) const noexcept {
        const auto* parser=backend(options.syntax);
        if(!parser)return Status::Unsupported;
        if(!resolver_)return Status::Precondition;
        const auto st=check_options(options,budget);
        return st==Status::Ok?parse(*parser,source,options,budget,out):st;
    }

Status TypeParser::load_uri(std::string_view uri,const TypeParseOptions& options,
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

Status TypeParser::check_text(std::string_view text,std::size_t limit,OperationBudget& budget) noexcept {
        if(text.size()>limit)return Status::LimitExceeded;
        const auto st=budget.charge(text.size(),0,0);if(st!=Status::Ok)return st;
        return !text.empty() && valid_utf8_no_nul(text)?Status::Ok:Status::InvalidArgument;
    }

Status TypeParser::check_options(const TypeParseOptions& options,OperationBudget& budget) noexcept {
        const auto& l=options.limits;
        if(!l.source_bytes || !l.path_bytes || !l.type_count || !l.max_session_bytes ||
           !l.syntax_depth || !l.syntax_items)return Status::InvalidArgument;
        if(options.include_roots.size()>l.include_count)return Status::LimitExceeded;
        for(const auto& path:options.include_roots){
            const auto st=check_text(path,l.path_bytes,budget);if(st!=Status::Ok)return st;
        }
        return Status::Ok;
    }

Status TypeParser::parse(const TypeParserBackend& parser,const ParserSourceText& source,const TypeParseOptions& options,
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

std::size_t ExternalTypeLoading::find_named(const std::vector<TypeRef>& types,std::string_view name) {
    const auto requested=canonical_name(name);
    for (std::size_t i=0;i<types.size();++i)
        if (canonical_name(binding_name(types[i].spec()))==requested) return i;
    throw std::out_of_range("type not found in document");
}

} // namespace dds::xtypes::detail
