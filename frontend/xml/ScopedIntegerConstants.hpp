#pragma once
#include "IntegerExpression.hpp"
#include <dds/xtypes/detail/ScopeRegistry.hpp>

namespace dds::xtypes::frontend::xml_detail {
// Source-session state only: constants participate in the existing lexical
// namespace and are evaluated before a declaration is published. Values
// never become TypeArena nodes. The enclosing XML session must be discarded
// on a failed parse; introduced-name guards belong to that same session.
class ScopedIntegerConstants {
    detail::ScopeRegistry& scope_;
    std::map<detail::ScopeSymbolId,IntegerValue> values_;
    std::size_t steps_;
    static unsigned width(detail::Kind kind) {
        using K=detail::Kind;
        switch(kind) {
        case K::Int8:case K::UInt8:case K::Byte:case K::Int16:case K::UInt16:case K::Int32:case K::UInt32:return 32;
        case K::Int64:case K::UInt64:return 64;
        default:throw std::invalid_argument("unsupported integer constant type");
        }
    }
    static void validate(detail::Kind kind,IntegerValue value) {
        using K=detail::Kind;using E=IntegerExpression;
        switch(kind) {
        case K::Int8:(void)E::narrow<std::int8_t>(value);break;
        case K::Byte:case K::UInt8:(void)E::narrow<std::uint8_t>(value);break;
        case K::Int16:(void)E::narrow<std::int16_t>(value);break;
        case K::UInt16:(void)E::narrow<std::uint16_t>(value);break;
        case K::Int32:(void)E::narrow<std::int32_t>(value);break;
        case K::UInt32:(void)E::narrow<std::uint32_t>(value);break;
        case K::Int64:(void)E::narrow<std::int64_t>(value);break;
        case K::UInt64:(void)E::narrow<std::uint64_t>(value);break;
        default:throw std::invalid_argument("unsupported integer constant type");
        }
    }
public:
    explicit ScopedIntegerConstants(detail::ScopeRegistry& scope,std::size_t steps=4000000):scope_(scope),steps_(steps) {}
    ScopedIntegerConstants(const ScopedIntegerConstants&)=delete;
    ScopedIntegerConstants& operator=(const ScopedIntegerConstants&)=delete;
    IntegerValue evaluate(detail::ScopeSymbolId owner,std::string_view text,unsigned bits=64) {
        return IntegerExpression(text,bits,steps_).evaluate([&](std::string_view name){
            const auto id=scope_.resolve(owner,name);
            const auto it=values_.find(id);
            if(it==values_.end())throw std::invalid_argument("name is not an evaluated integer constant");
            return it->second;
        });
    }
    void declare(detail::ScopeSymbolId owner,std::string_view name,detail::Kind kind,std::string_view text) {
        const auto value=evaluate(owner,text,width(kind));validate(kind,value);
        const auto prospective=scope_.size();
        const auto inserted=values_.emplace(prospective,value);
        if(!inserted.second)throw std::logic_error("constant symbol collision");
        try {
            // Constant declarations always append one symbol; the registry
            // rejects duplicates, type-name collisions and wrong case.
            (void)scope_.declare(owner,name,detail::ScopeSymbolKind::Constant);
        } catch (...) {values_.erase(inserted.first);throw;}
    }
};
} // namespace dds::xtypes::frontend::xml_detail
