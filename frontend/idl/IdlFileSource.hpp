// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <dds/xtypes/frontend/LocalTypeImport.hpp>
namespace dds::xtypes::frontend {
// One resolver per root import. The parser opens each included document
// separately, so diagnostics keep their original file and line coordinates.
class IdlFileSource final:public detail::TypeSourceResolver {
    using Status=detail::Status;
    using Path=std::filesystem::path;
    Path root_;
    import_detail::Guards state_;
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
            st=state_.guards(text,budget);
            if(st==Status::Ok)out={std::move(uri),std::move(text)};
            return st;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(...){return Status::Error;}
    }
};
}
