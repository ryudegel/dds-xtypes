#pragma once
// R2 DESIGN ONLY: Traditional explicit provider/import composition; backend injected
#include "API_TRAD.hpp"
#include "TOBJ_IMPORT.hpp"
#include "FRONT_SPI.hpp"
namespace dds::xtypes::design_r2 {
class TraditionalFullContext final {
public:
    static Status create(std::shared_ptr<FactoryContext>, std::shared_ptr<const ExternalTypeSource>, std::shared_ptr<SourceResolver>, const ParseOptions&, OperationBudget&, TraditionalFullContext&) noexcept;
    Status load_uri(std::string_view, OperationBudget&, ModelDocument&, ParseFailure* = nullptr) const noexcept;
    Status load_document(const SourceText&, OperationBudget&, ModelDocument&, ParseFailure* = nullptr) const noexcept;
    Status import_type(const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, TypeRef&) const noexcept;
private:
    // Both full facades delegate to one private composition implementation, without cross-PSM dependency.
    struct State;
    std::shared_ptr<const State> state_;
};
}
