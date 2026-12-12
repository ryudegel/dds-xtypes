#pragma once
// R2 DESIGN ONLY: Canonical TypeObject and TypeObjectSeq bytes via CDR
#include "TOBJ_DTO.hpp"
#include "CDR.hpp"
#include "COMMON.hpp"
namespace dds::xtypes::design_r2 {
Status encode_object(const TypeObject&, TypeObjectIdlEdition, OperationBudget&, Bytes&) noexcept;
Status encode_object_seq(const std::vector<TypeObject>&, TypeObjectIdlEdition, OperationBudget&, Bytes&) noexcept;
Status decode_object_exact(ByteView, TypeObjectIdlEdition, OperationBudget&, TypeObject&) noexcept;
Status decode_object_prefix(ByteView, TypeObjectIdlEdition, OperationBudget&, TypeObject&, std::size_t& consumed) noexcept;
Status decode_object_seq_exact(ByteView, TypeObjectIdlEdition, OperationBudget&, std::vector<TypeObject>&) noexcept;
Status decode_object_seq_prefix(ByteView, TypeObjectIdlEdition, OperationBudget&, std::vector<TypeObject>&, std::size_t& consumed) noexcept;
}
