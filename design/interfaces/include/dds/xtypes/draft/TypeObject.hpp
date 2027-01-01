// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "Model.hpp"
#include "Buffer.hpp"

namespace dds::xtypes::draft {
enum class EquivalenceKind { Minimal, Complete };
// Annex B union/sequence 정의의 실제 생성 타입은 구현 단계에서 제공한다.
// opaque handles는 local NodeId나 임의 hash와 동일하지 않다.
class TypeIdentifier final {
public:
    TypeIdentifier() noexcept = default;
    bool equals(const TypeIdentifier&) const;
private:
    friend class TypeObjectConverter;
    class Impl;
    std::shared_ptr<const Impl> impl_;
};
class TypeObject final {
public:
    TypeObject() noexcept = default;
    EquivalenceKind equivalence_kind() const;
private:
    friend class TypeObjectConverter;
    class Impl;
    std::shared_ptr<const Impl> impl_;
};
struct TypeIdentifierPair { TypeIdentifier minimal, complete; };
struct TypeObjectEntry { TypeIdentifier id; TypeObject object; };
struct TypeObjectSet { TypeIdentifier root; std::vector<TypeObjectEntry> dependencies; };
class TypeObjectConverter final {
public:
    static Status export_type(const TypeRef&, EquivalenceKind, TypeObjectSet&, Limits={});
    // Minimal만으로 원본 이름/annotation 등 Complete metadata를 복원한다고 약속하지 않는다.
    static Status import_complete(const TypeObjectSet&, TypeRef&, Limits={});
    static Status encode_identifier(const TypeIdentifier&, Bytes&, Limits={});
    static Status decode_identifier(ByteView, TypeIdentifier&, Limits={});
    static Status encode_object(const TypeObject&, Bytes&, Limits={});
    static Status decode_object(ByteView, TypeObject&, Limits={});
};
} // namespace dds::xtypes::draft
