// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <dds/xtypes/detail/IdlLexer.hpp>
#include <dds/xtypes/detail/TypeParser.hpp>
#include <dds/xtypes/detail/ExternalTypeSource.hpp>
#include <dds/xtypes/detail/IdlTypeParser.hpp>
#include <filesystem>
#include <fstream>
#include <set>

namespace dds::xtypes::frontend {
namespace import_detail {
namespace fs=std::filesystem;
using Status=detail::Status;
using Path=fs::path;
class Guards {
    std::set<std::string> defined_;

public:
    void clear() noexcept {defined_.clear();}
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
};

inline Path decode(std::string_view uri){
    if(uri.substr(0,8)!="file:///" || uri.find_first_of("?#\\")!=uri.npos)
        throw std::invalid_argument("expected local file URI");
    auto hex=[](char c){
        if(c>='0' && c<='9')return c-'0';
        if(c>='A' && c<='F')return c-'A'+10;
        if(c>='a' && c<='f')return c-'a'+10;
        throw std::invalid_argument("invalid URI escape");
    };
    std::string bytes;
    for(std::size_t i=7;i<uri.size();++i){
        if(uri[i]!='%'){bytes+=uri[i];continue;}
        if(uri.size()-i<3)throw std::invalid_argument("short URI escape");
        bytes+=static_cast<char>(16*hex(uri[i+1])+hex(uri[i+2]));
        i+=2;
    }
    if(!detail::valid_utf8_no_nul(bytes)||bytes.find('\\')!=bytes.npos||bytes.substr(0,2)=="//")
        throw std::invalid_argument("invalid local path");
#ifdef _WIN32
    if(bytes.size()<4 || bytes[2]!=':' || bytes[3]!='/')throw std::invalid_argument("drive URI");
    bytes.erase(0,1);
#endif
    auto p=fs::u8path(bytes);
    if(!p.is_absolute())throw std::invalid_argument("relative file URI");
    return p;
}
inline Path under_root(const Path& root,const Path& input){
    auto path=fs::canonical(input).lexically_relative(root);
    if(path.empty()||path.has_root_path()||*path.begin()=="..")
        throw std::invalid_argument("source outside import root");
    return path;
}

class Files final: public detail::TypeSourceResolver {
    Path root_;
    bool idl_;
public:
    Guards state;
    Files(Path root,bool idl):root_(std::move(root)),idl_(idl){}
    Status resolve(const detail::ParserSourceRequest& r,detail::OperationBudget& b,
                   detail::ParserSourceText& out) noexcept override {
        try{
            using K=detail::SourceRequestKind;
            // A reused resolver starts a fresh translation unit at each root.
            // Nested includes still share guard definitions within that unit.
            if(idl_ && r.kind==K::RootUri)state.clear();
            if(r.reference.empty()||!detail::valid_utf8_no_nul(r.reference))return Status::InvalidArgument;
            auto ref=fs::u8path(r.reference);
            if(ref.has_root_path())return Status::InvalidArgument;
            // Only an explicitly selected XML root may be extensionless
            // or use a mixed-case suffix. Keep IDL and include rules intact.
            const auto suffix=ref.extension();
            if(!idl_ && r.kind==K::RootUri){
                if(!suffix.empty()&&!detail::ascii_iequals(suffix.generic_u8string(),".xml"))
                    return Status::InvalidArgument;
            }else if(suffix!=(idl_?".idl":".xml"))return Status::InvalidArgument;
            for(const auto& part:ref)if(part=="..")return Status::InvalidArgument;
            Path file;
            if(r.kind==K::RootUri)file=root_/ref;
            else {
                if((r.kind==K::XmlInclude)==idl_)return Status::InvalidArgument;
                if(r.kind!=K::IdlAngleInclude)
                    file=root_/fs::u8path(r.referring_uri).parent_path()/ref;
                for(const auto& dir:r.include_roots){
                    if(!file.empty() && fs::is_regular_file(file))break;
                    file=root_/fs::u8path(dir)/ref;
                }
            }
            if((file.empty()||!fs::is_regular_file(file)) && r.kind!=K::RootUri)file=root_/ref;
            if(!fs::is_regular_file(file))return Status::NotFound;
            auto rel=under_root(root_,file);
            auto uri=rel.generic_u8string();
            const auto path=root_/rel;
            const auto size=fs::file_size(path);
            if(uri.size()>r.max_bytes || size>r.max_bytes-uri.size())return Status::LimitExceeded;
            auto status=b.charge(1,1,uri.size()+size);
            if(status!=Status::Ok)return status;
            std::ifstream stream(path,std::ios::binary);
            std::string text(size,'\0');
            if(!stream.read(text.data(),static_cast<std::streamsize>(size))||
               stream.peek()!=std::char_traits<char>::eof())return Status::Error;
            if(idl_ && (status=state.guards(text,b))!=Status::Ok)return status;
            out={std::move(uri),std::move(text)};
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(...){return Status::Error;}
    }
};

// Memory documents must work without a current directory. The parser
// requires a resolver even when the include policy is disabled.
struct NoFiles final:detail::TypeSourceResolver {
    Status resolve(const detail::ParserSourceRequest&,detail::OperationBudget&,
                   detail::ParserSourceText&) noexcept override {return Status::Unsupported;}
};

class Source final: public detail::ExternalTypeSource {
    Path root_;
    std::shared_ptr<const detail::TypeParserBackend> xml_;
    bool includes_;
    std::vector<detail::TypeRef> read(std::string_view input,bool memory,
            const std::vector<std::string>& dirs,const detail::ExternalTypeLimits& limits) const {
        const bool idl=!xml_;
        std::shared_ptr<detail::TypeSourceResolver> resolver;
        Files* files=nullptr;
        if(root_.empty()){
            if(!memory || !dirs.empty())throw std::invalid_argument("document-only XML source");
            resolver=std::make_shared<NoFiles>();
        }else{
            auto local=std::make_shared<Files>(root_,idl);
            files=local.get();
            resolver=std::move(local);
        }
        detail::TypeParser parser(std::move(resolver),idl?std::make_shared<detail::IdlTypeParser>():nullptr,xml_);
        detail::TypeParseOptions opt{idl?detail::TypeSyntax::Idl:detail::TypeSyntax::Xml,{},
            {(std::min)(limits.source_bytes,std::size_t{8u<<20}),limits.path_bytes,limits.include_count,
             limits.type_count,64,256u<<20,128,1000000}};
        for(const auto& d:dirs){
            const auto path=decode(d);
            if(!fs::is_directory(path))throw std::invalid_argument("include directory");
            opt.include_roots.push_back(under_root(root_,path).generic_u8string());
        }
        if(!includes_){
            opt.include_roots.clear();
            opt.limits.include_count=0;
            opt.limits.include_depth=0;
        }
        if(idl)opt.idl_input=detail::IdlInputForm::RestrictedIncludes;
        opt.memory=detail::ParserMemoryPolicy::SourceBoundedDom;
        detail::OperationBudget budget({500000000,50000000,128,512u*1024*1024});
        detail::ParsedTypeDocument doc;
        Status status;
        if(memory){
            if(input.size()>opt.limits.source_bytes || budget.charge(1,1,input.size())!=Status::Ok)
                throw std::length_error("document size");
            detail::ParserSourceText source{idl?"memory.idl":"memory.xml",std::string(input)};
            if(idl && files->state.guards(source.text,budget)!=Status::Ok)
                throw std::invalid_argument("invalid IDL guard");
            status=parser.load_document(source,opt,budget,doc);
        }else{
            const auto path=under_root(root_,decode(input));
            status=parser.load_uri(path.generic_u8string(),opt,budget,doc);
        }
        if(status!=Status::Ok)throw std::invalid_argument("type import failed: "+std::to_string(int(status)));
        return std::move(doc.roots);
    }
public:
    explicit Source(std::shared_ptr<const detail::TypeParserBackend> xml)
        :xml_(std::move(xml)),includes_(false){
        if(!xml_)throw std::invalid_argument("document-only XML backend");
    }
    Source(const Path& root,std::shared_ptr<const detail::TypeParserBackend> xml,bool includes=true)
        :root_(fs::canonical(root)),xml_(std::move(xml)),includes_(includes){
        if(!fs::is_directory(root_))throw std::invalid_argument("import directory");
    }
    std::vector<detail::TypeRef> load_uri(std::string_view uri,const std::vector<std::string>& dirs,
            const detail::ExternalTypeLimits& limits) const override{return read(uri,false,dirs,limits);}
    std::vector<detail::TypeRef> load_document(std::string_view text,const std::vector<std::string>& dirs,
            const detail::ExternalTypeLimits& limits) const override{return read(text,true,dirs,limits);}
};
} // namespace import_detail

// Use automatic storage on the calling thread. Nested imports restore the outer source.
class ScopedIdlImport final:private detail::ExternalTypeLoading::ScopedSource {
public:
    explicit ScopedIdlImport(const std::filesystem::path& root)
        :ScopedSource(std::make_shared<import_detail::Source>(root,nullptr)){}
};

inline std::string file_url(const std::filesystem::path& path){
    std::string url="file://";
#ifdef _WIN32
    url+='/';
#endif
    for(unsigned char c:std::filesystem::absolute(path).generic_u8string()){
        if((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||
           c=='/'||c==':'||c=='-'||c=='_'||c=='.'||c=='~')url+=static_cast<char>(c);
        else{
            constexpr char digits[]="0123456789ABCDEF";
            url+='%';url+=digits[c>>4];url+=digits[c&15];
        }
    }
    return url;
}
} // namespace dds::xtypes::frontend
