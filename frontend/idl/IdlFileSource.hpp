#pragma once
#include <dds/xtypes/detail/IdlLexer.hpp>
#include <dds/xtypes/detail/TypeParser.hpp>
#include <filesystem>
#include <fstream>
#include <set>

namespace dds::xtypes::frontend {
// One resolver per root import. The parser opens each included document
// separately, so diagnostics keep their original file and line coordinates.
class IdlFileSource final:public detail::TypeSourceResolver {
    using Status=detail::Status;
    using Path=std::filesystem::path;
    Path root_;
    std::set<std::string> defined_;

    // Only canonical #ifndef NAME / #define NAME / #endif guards.
    // Preserve includes for RestrictedIncludes. Never run a shell/preprocessor.
    Status guards(std::string& text,detail::OperationBudget& budget){
        detail::IdlLexer lex(text,1000000);
        detail::IdlToken token;
        auto next=[&]{return lex.next(budget,token);};
        bool inside=false,skip=false;
        std::size_t start=0;
        auto erase=[&](std::size_t first,std::size_t last){
            for(auto i=first;i<last;++i)
                if(text[i]!='\n' && text[i]!='\r')text[i]=' ';
        };
        for(;;){
            auto st=next();
            if(st!=Status::Ok)return st;
            if(token.kind==detail::IdlTokenKind::End)break;
            if(token.lexeme!="#" || !token.first_on_line)continue;
            const auto pos=token.offset,line=token.line;
            if((st=next())!=Status::Ok)return st;
            if(token.line!=line)return Status::Malformed;
            if(token.lexeme=="include")continue;
            if(token.lexeme=="endif" && inside){
                erase(skip?start:pos,token.offset+token.lexeme.size());
                inside=false;
                continue;
            }
            if(token.lexeme!="ifndef" || inside)return Status::Unsupported;
            if((st=next())!=Status::Ok)return st;
            if(token.line!=line || token.kind!=detail::IdlTokenKind::Identifier)return Status::Malformed;
            const auto guard=token.lexeme;
            if((st=next())!=Status::Ok)return st;
            if(!token.first_on_line || token.lexeme!="#")return Status::Unsupported;
            const auto define_line=token.line;
            if((st=next())!=Status::Ok)return st;
            if(token.line!=define_line || token.lexeme!="define")return Status::Unsupported;
            if((st=next())!=Status::Ok)return st;
            if(token.line!=define_line || token.lexeme!=guard)return Status::Malformed;
            if((st=budget.charge(guard.size(),1,guard.size()))!=Status::Ok)return st;
            skip=!defined_.emplace(guard).second;
            inside=true;
            start=pos;
            erase(pos,token.offset+guard.size());
        }
        return inside?Status::Malformed:Status::Ok;
    }
public:
    explicit IdlFileSource(const Path& root):root_(std::filesystem::canonical(root)){}
    Status resolve(const detail::ParserSourceRequest& req,detail::OperationBudget& budget,
                   detail::ParserSourceText& out) noexcept override {
        try{
            using K=detail::SourceRequestKind;
            if(req.kind==K::XmlInclude || req.reference.empty() ||
               req.reference.find('\0')!=std::string_view::npos)return Status::InvalidArgument;
            const Path ref{std::string(req.reference)};
            if(ref.has_root_path() || ref.extension()!=".idl")return Status::InvalidArgument;
            for(const auto& part:ref)if(part=="..")return Status::InvalidArgument;
            auto path=root_/ref;
            if(req.kind==K::IdlQuotedInclude){
                auto local=root_/Path(std::string(req.referring_uri)).parent_path()/ref;
                if(std::filesystem::is_regular_file(local))path=local;
            }
            if(!std::filesystem::is_regular_file(path))return Status::NotFound;
            path=std::filesystem::canonical(path);
            const auto relative=path.lexically_relative(root_);
            if(relative.empty() || *relative.begin()=="..")return Status::InvalidArgument;
            auto uri=relative.generic_string();
            const auto size=std::filesystem::file_size(path);
            if(uri.size()>req.max_bytes || size>req.max_bytes-uri.size())return Status::LimitExceeded;
            auto st=budget.charge(1,1,uri.size()+size);
            if(st!=Status::Ok)return st;
            std::ifstream in(path,std::ios::binary);
            std::string text(size,'\0');
            if(!in.read(text.data(),static_cast<std::streamsize>(size)))return Status::Error;
            st=guards(text,budget);
            if(st==Status::Ok)out={std::move(uri),std::move(text)};
            return st;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(...){return Status::Error;}
    }
};
}
