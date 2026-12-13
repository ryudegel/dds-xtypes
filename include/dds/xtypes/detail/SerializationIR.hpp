#pragma once

#include "ValueLayout.hpp"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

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

    // Native sample projection의 arena/layout을 한 번 보유한다. 멤버, bound,
    // discriminator 및 재귀 edge는 동일 immutable layout의 index로 참조한다.
    static Status lower_native(const ValueLayout& layout, OperationBudget& budget,
                               SerializationIR& out) noexcept {
        const auto* nodes = layout.nodes();
        if (!nodes || layout.root() >= nodes->size()) return Status::InvalidArgument;
        const auto count = nodes->size();
        const auto max = (std::numeric_limits<std::size_t>::max)();
        if (count > unresolved || count > (max - sizeof(State)) / sizeof(Entry))
            return Status::LimitExceeded;

        try {
            auto status = budget.charge(count, count, sizeof(State) + count * sizeof(Entry));
            if (status != Status::Ok) return status;
            auto state = std::make_shared<State>();
            state->layout = layout;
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

            state->root = entries[layout.root()].resolved;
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

    explicit operator bool() const noexcept { return bool(state_); }
    ValueLayout layout() const noexcept { return state_ ? state_->layout : ValueLayout{}; }
    std::uint32_t root() const noexcept { return state_ ? state_->root : 0; }
    std::size_t entry_count() const noexcept { return state_ ? state_->entries.size() : 0; }
    std::optional<Entry> entry(std::uint32_t index) const noexcept {
        if (!state_ || index >= state_->entries.size()) return std::nullopt;
        return state_->entries[index];
    }

private:
    static constexpr auto unresolved = (std::numeric_limits<std::uint32_t>::max)();
    struct State {
        ValueLayout layout;
        std::vector<Entry> entries;
        std::uint32_t root = 0;
    };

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
