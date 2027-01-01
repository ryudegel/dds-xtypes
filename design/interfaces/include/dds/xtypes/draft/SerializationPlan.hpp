// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "Model.hpp"

namespace dds::xtypes::draft {
enum class Encoding { Xcdr1, Xcdr2 };
enum class Endian { Little, Big };
enum class Framing { Payload, RtpsEncapsulation, XTypesNonRtps };
enum class Projection { Sample, Key };
enum class MapProfile { NotApplicable, PrintedV13, Counted };
struct WireOptions {
    Encoding encoding;
    Endian endian;
    Framing framing;
    Projection projection;
    MapProfile map_profile;
    // 프로파일/프레이밍을 암묵적으로 선택하지 않는다.
    constexpr WireOptions(Encoding e, Endian b, Framing f, Projection p, MapProfile m) noexcept
        : encoding(e), endian(b), framing(f), projection(p), map_profile(m) {}
};
// Mandatory at lowering and codec entry: check type representation restrictions,
// framing/projection context and map profile applicability. No silent fallback.
// NotApplicable is used only when no profile-sensitive map encoding is needed.
Status validate_wire_options(const TypeRef&, const WireOptions&, Limits={});
// 같은 semantic lowering을 정적 codegen과 동적 plan compile이 공유한다.
// IR의 opcode/handler 표현은 dds-cdr framework 비교 이후 확정한다.
class SerializationIR final {
public:
    static Status lower(const TypeRef&, const WireOptions&, std::shared_ptr<const SerializationIR>&, Limits={});
    TypeRef model_type() const noexcept;
private:
    class Impl;
    std::shared_ptr<const Impl> impl_;
};
// 불변 wire plan facade; CDR byte engine은 dds-cdr만 사용한다.
class WirePlan final {
public:
    static Status compile(std::shared_ptr<const SerializationIR>, std::shared_ptr<const WirePlan>&, Limits={});
    TypeRef model_type() const noexcept;
private:
    class Impl;
    std::shared_ptr<const Impl> impl_;
};
} // namespace dds::xtypes::draft
