// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include "ValueLayout.hpp"
#include "WireSchema.hpp"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>
#include <variant>

namespace dds::xtypes::detail {

class SerializationIR final {
public:
    enum class Op : std::uint8_t {
        Primitive, String, Enum, Bitmask, Bitset, Structure, Union, Array, Sequence, Map, Alias
    };

    struct Entry {
        Op op;
        std::uint32_t resolved;
    };

    // 기존 DYN/KEY preview 이행 경로. 실제 layout 주소의 권한은 변경하지 않는다.
    static Status lower_native(const ValueLayout& layout, OperationBudget& budget,
                               SerializationIR& out) noexcept {
        return lower_snapshot(layout, budget, out);
    }

    // WP07 첫 이행 범위: layout/NativeData 없이 full-sample wire graph의
    // node kind/alias 해소와 원본 semantic snapshot을 보존한다.
    // KeyHolder/KeyErased/CanonicalKeyHash 및 실행 plan admission은 별도 후속 범위.
    static Status lower_full_sample(const WireSchema& schema, OperationBudget& budget,
                                    SerializationIR& out) noexcept {
        return lower_snapshot(schema, budget, out);
    }

    explicit operator bool() const noexcept { return bool(state_); }
    bool same_snapshot(const SerializationIR& other) const noexcept {
        return state_ && state_ == other.state_;
    }
    ValueLayout layout() const noexcept {
        if (state_) {
            if (const auto* value = std::get_if<ValueLayout>(&state_->source)) return *value;
        }
        return {};
    }
    WireSchema schema() const noexcept {
        if (state_) {
            if (const auto* value = std::get_if<WireSchema>(&state_->source)) return *value;
        }
        return {};
    }
    std::uint32_t root() const noexcept { return state_ ? state_->root : 0; }
    enum class Projection {FullSample};
    Projection projection() const noexcept {return Projection::FullSample;}
    const std::vector<Entry>* nodes() const & noexcept {return state_?&state_->entries:nullptr;}
    const std::vector<Entry>* nodes() const && =delete;
    std::size_t entry_count() const noexcept { return state_ ? state_->entries.size() : 0; }
    std::optional<Entry> entry(std::uint32_t index) const noexcept {
        if (!state_ || index >= state_->entries.size()) return std::nullopt;
        return state_->entries[index];
    }

private:
    static constexpr auto unresolved = (std::numeric_limits<std::uint32_t>::max)();
    struct State {
        // 한 번에 정확히 한 immutable source만 보유한다.
        std::variant<ValueLayout, WireSchema> source;
        std::vector<Entry> entries;
        std::uint32_t root = 0;
    };

    template<class Snapshot>
    static Status lower_snapshot(const Snapshot& snapshot, OperationBudget& budget,
                                 SerializationIR& out) noexcept {
        const auto* nodes = snapshot.nodes();
        if (!nodes || snapshot.root() >= nodes->size()) return Status::InvalidArgument;
        const auto count = nodes->size();
        const auto max = (std::numeric_limits<std::size_t>::max)();
        if (count > unresolved || count > (max - sizeof(State)) / sizeof(Entry))
            return Status::LimitExceeded;

        try {
            auto status = budget.charge(count, count, sizeof(State) + count * sizeof(Entry));
            if (status != Status::Ok) return status;
            auto state = std::make_shared<State>();
            state->source = snapshot;
            auto& entries = state->entries;
            entries.reserve(count);

            for (std::size_t i = 0; i < count; ++i) {
                const auto& node = (*nodes)[i];
                const auto op = opcode(node.kind);
                if (!op) return Status::Unsupported;
                const auto index = static_cast<std::uint32_t>(i);
                if (*op == Op::Alias) {
                    if (!node.related || *node.related >= count) return Status::Error;
                    entries.push_back({*op, unresolved});
                } else {
                    if (node.related) return Status::Error;
                    entries.push_back({*op, index});
                }
            }

            for (std::size_t i = 0; i < count; ++i) {
                auto cursor = static_cast<std::uint32_t>(i);
                if (entries[cursor].resolved != unresolved) continue;

                // Alias만 따라간다. 구조체/collection의 자기 참조는 별도
                // 실행 edge로 남고, alias 순환은 유효한 IR로 발행하지 않는다.
                std::size_t hops = 0;
                while (entries[cursor].resolved == unresolved) {
                    status = budget.charge(1, 0, 0);
                    if (status != Status::Ok) return status;
                    if (++hops >= count) return Status::Malformed;
                    cursor = *(*nodes)[cursor].related;
                }

                const auto target = entries[cursor].resolved;
                cursor = static_cast<std::uint32_t>(i);
                while (entries[cursor].resolved == unresolved) {
                    status = budget.charge(1, 0, 0);
                    if (status != Status::Ok) return status;
                    entries[cursor].resolved = target;
                    cursor = *(*nodes)[cursor].related;
                }
            }

            state->root = entries[snapshot.root()].resolved;
            out.state_ = std::move(state);
            return Status::Ok;
        } catch (const std::bad_alloc&) {
            return Status::NoMemory;
        } catch (const std::length_error&) {
            return Status::LimitExceeded;
        } catch (...) {
            return Status::Error;
        }
    }

    static std::optional<Op> opcode(Kind kind) noexcept {
        if (is_primitive(kind)) return Op::Primitive;
        switch (kind) {
        case Kind::String8: case Kind::String16: return Op::String;
        case Kind::Enum: return Op::Enum;
        case Kind::Bitmask: return Op::Bitmask;
        case Kind::Bitset: return Op::Bitset;
        case Kind::Structure: return Op::Structure;
        case Kind::Union: return Op::Union;
        case Kind::Array: return Op::Array;
        case Kind::Sequence: return Op::Sequence;
        case Kind::Map: return Op::Map;
        case Kind::Alias: return Op::Alias;
        default: return std::nullopt;
        }
    }

    std::shared_ptr<const State> state_;
};

} // namespace dds::xtypes::detail
