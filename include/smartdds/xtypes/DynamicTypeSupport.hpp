#pragma once

#include "DynamicData.hpp"
#include "TypeAssignability.hpp"
#include "TypeObject.hpp"
#include "TypeRegistry.hpp"
#include <memory>
#include <optional>

namespace smartdds::xtypes {

class IDomainParticipantRegistry {
public:
    virtual ~IDomainParticipantRegistry() = default;
    virtual ReturnCode_t register_dynamic_type(const ObjectName& type_name,
                                               const DynamicTypePtr& type,
                                               const TypeInformation& type_info) = 0;
};

// -----------------------------------------------------------------------------
// Clause 7.6.6.1.1: TypeSupport Base Interface
// -----------------------------------------------------------------------------
class TypeSupport {
public:
    virtual ~TypeSupport() = default;
    virtual ReturnCode_t register_type(IDomainParticipantRegistry& participant,
                                       const ObjectName& type_name = "") const = 0;
    virtual ObjectName get_type_name() const = 0;
    virtual DynamicTypePtr get_type() const = 0;
};

// -----------------------------------------------------------------------------
// Clause 7.6.6.1.2: Static-to-Dynamic Traits & FooTypeSupport<Foo>
// Specialize StaticTypeAdapter<Foo> for any compile-time C++ topic type Foo.
// -----------------------------------------------------------------------------
template <typename Foo>
struct StaticTypeAdapter {
    // Specializations must implement:
    //   static DynamicTypePtr get_type();
    //   static bool to_dynamic(const Foo& src, DynamicData& dst);
    //   static bool from_dynamic(const DynamicData& src, Foo& dst);
    static constexpr bool is_specialized = false;
};

template <typename Foo>
class FooTypeSupport : public TypeSupport {
public:
    static_assert(StaticTypeAdapter<Foo>::is_specialized,
                  "Specialize smartdds::xtypes::StaticTypeAdapter<Foo> before using FooTypeSupport<Foo>");

    FooTypeSupport() : type_(StaticTypeAdapter<Foo>::get_type()) {}

    ReturnCode_t register_type(IDomainParticipantRegistry& participant,
                               const ObjectName& type_name = "") const override {
        if (!type_) return ReturnCode_t::RETCODE_PRECONDITION_NOT_MET;
        const ObjectName final_name = type_name.empty() ? type_->get_name() : type_name;
        TypeRegistry tmp_reg;
        TypeInformation info = tmp_reg.register_type(type_);
        return participant.register_dynamic_type(final_name, type_, info);
    }

    ObjectName get_type_name() const override { return type_ ? type_->get_name() : ""; }
    DynamicTypePtr get_type() const override { return type_; }

    // Clause 7.6.6.1.2.1: DynamicData -> static Foo (checks TypeAssignability)
    std::optional<Foo> create_sample(const DynamicDataPtr& src,
                                     const TypeConsistencyEnforcementQosPolicy& qos = {}) const {
        if (!src || !type_) return std::nullopt;
        if (!TypeAssignability::is_assignable_from(type_, src->type(), qos)) {
            return std::nullopt;
        }
        Foo out{};
        if (!StaticTypeAdapter<Foo>::from_dynamic(*src, out)) {
            return std::nullopt;
        }
        return out;
    }

    // Clause 7.6.6.1.2.2: static Foo -> DynamicData
    DynamicDataPtr create_dynamic_sample(const Foo& src) const {
        if (!type_) return nullptr;
        auto dst = DynamicDataFactory::get_instance().create_data(type_);
        if (!dst || !StaticTypeAdapter<Foo>::to_dynamic(src, *dst)) {
            return nullptr;
        }
        return dst;
    }

private:
    DynamicTypePtr type_;
};

// -----------------------------------------------------------------------------
// Clause 7.6.6.1.3: DynamicTypeSupport
// -----------------------------------------------------------------------------
class DynamicTypeSupport : public TypeSupport {
public:
    explicit DynamicTypeSupport(DynamicTypePtr type) : type_(std::move(type)) {}

    // Clause 7.6.6.1.5: Creates an isolated copy of the given DynamicType
    static std::shared_ptr<DynamicTypeSupport> create_type_support(const DynamicTypePtr& type) {
        if (!type || (type->get_kind() != TK_STRUCTURE && type->get_kind() != TK_UNION)) {
            return nullptr;
        }
        auto copy_builder = DynamicTypeBuilderFactory::get_instance().create_type_copy(type);
        if (!copy_builder) return nullptr;
        return std::make_shared<DynamicTypeSupport>(copy_builder->build());
    }

    static ReturnCode_t delete_type_support(std::shared_ptr<DynamicTypeSupport>& support) {
        support.reset();
        return ReturnCode_t::RETCODE_OK;
    }

    ReturnCode_t register_type(IDomainParticipantRegistry& participant,
                               const ObjectName& type_name = "") const override {
        if (!type_) return ReturnCode_t::RETCODE_PRECONDITION_NOT_MET;
        const ObjectName final_name = type_name.empty() ? type_->get_name() : type_name;

        TypeRegistry tmp_reg;
        TypeInformation info = tmp_reg.register_type(type_);
        return participant.register_dynamic_type(final_name, type_, info);
    }

    ObjectName get_type_name() const override { return type_ ? type_->get_name() : ""; }
    DynamicTypePtr get_type() const override { return type_; }

private:
    DynamicTypePtr type_;
};

} // namespace smartdds::xtypes
