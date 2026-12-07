#pragma once
#include "DynamicData.hpp"
#include "TextSource.hpp"

namespace dds::xtypes::draft {
enum class DataSyntax { Xml, Json };
class TextDataCodec final {
public:
    static Status read(DataSyntax, const SourceText&, DynamicData&, std::vector<Diagnostic>&, Limits={});
    static Status write(DataSyntax, const DynamicData&, std::string&, Limits={});
};
} // namespace dds::xtypes::draft
