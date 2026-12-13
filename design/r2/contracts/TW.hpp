#pragma once
// R2 DESIGN ONLY: Canonical TypeObject and TypeObjectSeq bytes via CDR
#include "TOBJ_DTO.hpp"
#include "CDR.hpp"
#include "COMMON.hpp"
namespace dds::xtypes::design_r2 {
// Reuse existing CompleteXcdr2/MinimalXcdr2 identifier codecs; exact vs prefix explicit.
Status encode_identifier(const TypeIdentifier&, TypeObjectIdlEdition, OperationBudget&, Bytes&) noexcept;
Status decode_identifier_exact(ByteView, TypeObjectIdlEdition, OperationBudget&, TypeIdentifier&) noexcept;
Status decode_identifier_prefix(ByteView, TypeObjectIdlEdition, OperationBudget&, TypeIdentifier&, std::size_t& consumed) noexcept;
Status encode_object(const TypeObject&, TypeObjectIdlEdition, OperationBudget&, Bytes&) noexcept;
Status encode_object_seq(const std::vector<TypeObject>&, TypeObjectIdlEdition, OperationBudget&, Bytes&) noexcept;
Status decode_object_exact(ByteView, TypeObjectIdlEdition, OperationBudget&, TypeObject&) noexcept;
Status decode_object_prefix(ByteView, TypeObjectIdlEdition, OperationBudget&, TypeObject&, std::size_t& consumed) noexcept;
Status decode_object_seq_exact(ByteView, TypeObjectIdlEdition, OperationBudget&, std::vector<TypeObject>&) noexcept;
Status decode_object_seq_prefix(ByteView, TypeObjectIdlEdition, OperationBudget&, std::vector<TypeObject>&, std::size_t& consumed) noexcept;
// TypeInformation is a wire DTO here, never verified identity or registry admission.
// Enable only profiles with independently established canonical size/framing rules.
Status encode_information(const TypeInformation&, TypeObjectIdlEdition, OperationBudget&, Bytes&) noexcept;
Status decode_information_exact(ByteView, TypeObjectIdlEdition, OperationBudget&, TypeInformation&) noexcept;
// The transport supplies the precise object extent; trailing input is not guessed.
Status decode_information_prefix(ByteView, std::size_t transport_extent, TypeObjectIdlEdition, OperationBudget&, TypeInformation&, std::size_t& consumed) noexcept;
}
