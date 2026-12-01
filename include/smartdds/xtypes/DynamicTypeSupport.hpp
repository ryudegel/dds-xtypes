#pragma once

#include "TypeAssignability.hpp"
#include "TypeObject.hpp"
#include "TypeRegistry.hpp"

namespace smartdds::xtypes {

class IDomainParticipantRegistry {
public:
    virtual ~IDomainParticipantRegistry() = default;
    virtual ReturnCode_t register_dynamic_type(const ObjectName& type_name,
                                               const DynamicTypePtr& type,
                                               const TypeInformation& type_info) = 0;
};

class DynamicTypeSupport {
public:
    explicit DynamicTypeSupport(DynamicTypePtr type) : type_(std::move(type)) {}

    static std::shared_ptr<DynamicTypeSupport> create_type_support(const DynamicTypePtr& type) {
        if (!type || (type->get_kind() != TK_STRUCTURE && type->get_kind() != TK_UNION)) {
            return nullptr;
        }
        return std::make_shared<DynamicTypeSupport>(type);
    }

    ReturnCode_t register_type(IDomainParticipantRegistry& participant,
                               const ObjectName& type_name = "") const {
        if (!type_) return ReturnCode_t::RETCODE_PRECONDITION_NOT_MET;
        const ObjectName final_name = type_name.empty() ? type_->get_name() : type_name;

        TypeRegistry tmp_reg;
        TypeInformation info = tmp_reg.register_type(type_);
        return participant.register_dynamic_type(final_name, type_, info);
    }

    ObjectName get_type_name() const { return type_ ? type_->get_name() : ""; }
    DynamicTypePtr get_type() const { return type_; }

private:
    DynamicTypePtr type_;
};

} // namespace smartdds::xtypes
