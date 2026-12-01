#pragma once

#include "IdlTypeParser.hpp"
#include "XmlTypeParser.hpp"
#include <cctype>
#include <fstream>
#include <sstream>
#include <string>

namespace smartdds::xtypes {

// -----------------------------------------------------------------------------
// Clause 7.5.2.2 & Annex C:
//   - create_type_w_document(document, type_name, include_paths)
//   - create_type_w_uri(document_url, type_name, include_paths)  (file:// support)
// Auto-detects XML Type Representation vs OMG IDL 4.2
// -----------------------------------------------------------------------------
class TypeDocumentLoader {
public:
    static DynamicTypeBuilderPtr create_type_w_document(
        const std::string& document,
        const std::string& type_name,
        const IncludePathSeq& include_paths = {}) {
        DynamicTypePtr found;
        if (looks_like_xml(document)) {
            auto res = XmlTypeParser::parse(document, include_paths);
            if (!res.ok) return nullptr;
            found = res.find(type_name);
        } else {
            auto res = IdlTypeParser::parse(document, include_paths);
            if (!res.ok) return nullptr;
            found = res.find(type_name);
        }
        if (!found) return nullptr;
        return DynamicTypeBuilderFactory::get_instance().create_type_copy(found);
    }

    static DynamicTypeBuilderPtr create_type_w_uri(
        const std::string& document_url,
        const std::string& type_name,
        const IncludePathSeq& include_paths = {}) {
        std::string path = document_url;
        constexpr const char* kFilePrefix = "file://";
        if (path.compare(0, 7, kFilePrefix) == 0) {
            path = path.substr(7);
        }

        std::ifstream ifs(path);
        if (!ifs.good()) return nullptr;
        std::ostringstream oss;
        oss << ifs.rdbuf();

        // Add parent directory of the document to include search paths
        IncludePathSeq paths = include_paths;
        const size_t slash = path.find_last_of("/\\");
        if (slash != std::string::npos) {
            paths.insert(paths.begin(), path.substr(0, slash));
        }
        return create_type_w_document(oss.str(), type_name, paths);
    }

private:
    static bool looks_like_xml(const std::string& doc) {
        for (char c : doc) {
            if (std::isspace(static_cast<unsigned char>(c))) continue;
            return c == '<';
        }
        return false;
    }
};

} // namespace smartdds::xtypes
