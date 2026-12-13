#pragma once

#include "IdlLexer.hpp"
#include "ScopeArena.hpp"
#include "TypeParser.hpp"

#include <array>
#include <optional>

namespace dds::xtypes::detail {

class IdlTypeParser final : public TypeParserBackend {
public:
    Status parse(const ParserSourceText& source,const TypeParseOptions& options,TypeSourceResolver&,
                 OperationBudget& budget,ParsedTypeDocument& out) const noexcept override {
        if(options.syntax!=TypeSyntax::Idl || options.idl_input!=IdlInputForm::Preprocessed ||
           options.memory!=ParserMemoryPolicy::SourceBoundedDom)return Status::Unsupported;
        if(source.text.size()>options.limits.source_bytes || source.text.size()>options.limits.max_session_bytes)
            return Status::LimitExceeded;
        try{
            Session session(source.text,options.limits,budget);
            auto parsed=session.document();
            out.roots.swap(parsed.roots);return Status::Ok;
        }catch(const Failure& e){return e.status;}
         catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(const std::logic_error&){return Status::Malformed;}
         catch(...){return Status::Error;}
    }

private:
    struct Failure {Status status;};
    static void check(Status st){if(st!=Status::Ok)throw Failure{st};}
    static void require(bool condition){if(!condition)throw Failure{Status::Malformed};}

    class Session {
    public:
        Session(std::string_view source,const TypeParseLimits& limits,OperationBudget& budget)
            :lexer_(source,limits.syntax_items),
             builder_({{limits.syntax_items,limits.syntax_items},budget.remaining().steps,limits.syntax_items,
                        limits.max_session_bytes},
                      {limits.syntax_items,limits.max_session_bytes,limits.path_bytes,budget.remaining().steps},
                      limits.syntax_depth,budget.remaining().steps),
             limits_(limits),budget_(budget) {}

        ParsedTypeDocument document() {
            advance();
            while(token_.kind!=IdlTokenKind::End){
                if(!accept("typedef"))throw Failure{Status::Unsupported};
                const auto type=parse_type();
                require(token_.kind==IdlTokenKind::Identifier);
                const auto name=token_.lexeme;
                advance();expect(";");
                if(roots_.size()>=limits_.type_count)throw Failure{Status::LimitExceeded};
                check(budget_.charge(name.size()+1,1,name.size()+sizeof(SourceTypeRef)));
                const auto id=builder_.reserve_node();
                builder_.declare_type(name,ScopeSymbolKind::Alias,id);
                builder_.define_node(id,AliasSpec{idl_identifier(name),builder_.local_id(type)},{type});
                roots_.push_back(id);
            }
            require(!roots_.empty());
            // 모든 이름/의존성이 닫힌 뒤 기존 ScopeArena에서 한 번 freeze한다.
            const auto model=builder_.freeze();
            check(budget_.charge(roots_.size(),roots_.size(),roots_.size()*sizeof(TypeRef)));
            ParsedTypeDocument result;
            result.roots.reserve(roots_.size());
            for(const auto& root:roots_)result.roots.emplace_back(model->arena_ref(),model->local_id(root));
            return result;
        }

    private:
        void advance(){check(lexer_.next(budget_,token_));}
        bool accept(std::string_view value){
            if(token_.lexeme!=value)return false;
            advance();return true;
        }
        void expect(std::string_view value){require(accept(value));}

        SourceTypeRef primitive(Kind kind) {
            auto& existing=primitives_[static_cast<std::size_t>(kind)];
            if(!existing){
                check(budget_.charge(1,1,sizeof(TypeSpec)));
                const auto id=builder_.reserve_node();
                builder_.define_node(id,PrimitiveSpec{kind});
                existing=id;
            }
            return *existing;
        }

        SourceTypeRef parse_type() {
            require(token_.kind==IdlTokenKind::Identifier);
            const auto keyword=token_.lexeme;
            advance();
            if(keyword=="short")return primitive(Kind::Int16);
            if(keyword=="long"){
                if(accept("long"))return primitive(Kind::Int64);
                if(accept("double"))return primitive(Kind::Float128);
                return primitive(Kind::Int32);
            }
            if(keyword=="unsigned"){
                if(accept("short"))return primitive(Kind::UInt16);
                expect("long");
                return primitive(accept("long")?Kind::UInt64:Kind::UInt32);
            }
            static constexpr std::array<std::pair<std::string_view,Kind>,7> primitives{{
                {"float",Kind::Float32},{"double",Kind::Float64},{"boolean",Kind::Boolean},
                {"octet",Kind::Byte},{"char",Kind::Char8},{"wchar",Kind::Char16},{"int8",Kind::Int8}
            }};
            for(const auto& entry:primitives)if(keyword==entry.first)return primitive(entry.second);
            if(keyword=="uint8")return primitive(Kind::UInt8);
            return builder_.resolve_type(keyword);
        }

        IdlLexer lexer_;
        ScopeArenaBuilder builder_;
        const TypeParseLimits& limits_;
        OperationBudget& budget_;
        IdlToken token_;
        std::array<std::optional<SourceTypeRef>,0x12> primitives_{};
        std::vector<SourceTypeRef> roots_;
    };
};

} // namespace dds::xtypes::detail
