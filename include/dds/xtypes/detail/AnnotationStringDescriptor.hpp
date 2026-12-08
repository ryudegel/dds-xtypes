#pragma once
#include "Annotation.hpp"
#include <charconv>
#include <map>

namespace dds::xtypes::detail {
// Native lexical staging; not the public PSM or attachment round-trip.
enum class AnnotationStringCheck { Consistent, Inconsistent, UnsupportedLiteral };
enum class AnnotationStringComparison { Equal, NotEqual, TypeComparisonRequired };
class UnsupportedAnnotationLiteral : public std::logic_error {
public:
    UnsupportedAnnotationLiteral():std::logic_error("annotation literal form not implemented") {}
};
class AnnotationStringDescriptor final {
public:
    using Declaration=std::shared_ptr<const AnnotationDeclaration>;
    using Values=std::map<std::string,std::string,std::less<>>;
    AnnotationStringDescriptor()=default;
    explicit AnnotationStringDescriptor(Declaration type):type_(std::move(type)) {}
    Declaration type() const noexcept {return type_;}
    void set_type(Declaration type) noexcept {type_=std::move(type);}
    const Values& values() const & noexcept {return values_;}
    const Values& values() const && = delete;
    void set_value(std::string_view name,std::string_view literal) {
        if (name.size()>256 || literal.size()>256) throw std::length_error("annotation descriptor string bound");
        if (!valid_utf8_no_nul(name) || !valid_utf8_no_nul(literal)) throw std::invalid_argument("annotation descriptor UTF-8");
        const auto found=values_.find(name);
        if (found==values_.end()) {
            if (values_.size()>=1024) throw std::length_error("annotation descriptor entry budget");
            values_.emplace(std::string(name),std::string(literal));
        } else {std::string next(literal);found->second.swap(next);}
    }
    bool erase_value(std::string_view name) {
        const auto found=values_.find(name);if (found==values_.end()) return false;
        values_.erase(found);return true;
    }
    void copy_from(const AnnotationStringDescriptor& other) {
        AnnotationStringDescriptor next(other);type_.swap(next.type_);values_.swap(next.values_);
    }
    // Independent declarations require the future normative type comparator.
    AnnotationStringComparison compare(const AnnotationStringDescriptor* other) const {
        if (!other || values_!=other->values_ || bool(type_)!=bool(other->type_)) return AnnotationStringComparison::NotEqual;
        return type_==other->type_?AnnotationStringComparison::Equal:AnnotationStringComparison::TypeComparisonRequired;
    }
    AnnotationStringCheck check(std::size_t steps=1000000) const {
        try {(void)resolve_arguments(steps);return AnnotationStringCheck::Consistent;}
        catch (const UnsupportedAnnotationLiteral&) {return AnnotationStringCheck::UnsupportedLiteral;}
        catch (const std::invalid_argument&) {return AnnotationStringCheck::Inconsistent;}
        catch (const std::out_of_range&) {return AnnotationStringCheck::Inconsistent;}
    }
    // Only explicit arguments are returned; the declaration supplies defaults.
    std::vector<AnnotationArgument> resolve_arguments(std::size_t steps=1000000) const {
        if (!type_) throw std::invalid_argument("nil annotation type");
        std::vector<AnnotationArgument> result;result.reserve(values_.size());
        const auto& params=type_->parameters();bool unsupported=false;
        for (const auto& entry:values_) {
            std::size_t index=0;
            for (;index<params.size();++index) {debit(steps);if (params[index].name==entry.first) break;}
            if (index==params.size()) throw std::invalid_argument("unknown annotation attribute");
            try {
                auto value=parse(params[index].type,entry.second,steps);
                std::size_t bytes=1024*1024;
                AnnotationDeclaration::validate_constant(*type_->arena(),params[index].type,value,bytes,steps);
                result.push_back({index,std::move(value)});
            } catch (const UnsupportedAnnotationLiteral&) {unsupported=true;}
        }
        if (unsupported) throw UnsupportedAnnotationLiteral();
        (void)type_->apply(result,AnnotationOmissionPolicy::XTypes13);return result;
    }
private:
    static void debit(std::size_t& steps) {
        if (!steps) throw std::length_error("annotation descriptor work budget");
        --steps;
    }
    static AnnotationValue integer(std::string_view text,bool signed_value) {
        bool negative=false;
        if (!text.empty() && (text.front()=='-' || text.front()=='+')) {negative=text.front()=='-';text.remove_prefix(1);}
        if (text.empty() || (negative && !signed_value)) throw std::invalid_argument("annotation integer sign");
        int base=10;
        if (text.size()>1 && text.front()=='0') {
            if (text[1]=='x' || text[1]=='X') {base=16;text.remove_prefix(2);} else base=8;
        }
        if (text.empty()) throw std::invalid_argument("annotation integer digits");
        std::uint64_t magnitude=0;
        const auto converted=std::from_chars(text.data(),text.data()+text.size(),magnitude,base);
        if (converted.ec!=std::errc{} || converted.ptr!=text.data()+text.size()) throw std::invalid_argument("annotation integer literal");
        if (!signed_value) return magnitude;
        constexpr auto max=static_cast<std::uint64_t>((std::numeric_limits<std::int64_t>::max)());
        if (magnitude>max+std::uint64_t(negative)) throw std::invalid_argument("annotation signed integer overflow");
        if (negative && magnitude==max+1) return (std::numeric_limits<std::int64_t>::min)();
        const auto value=static_cast<std::int64_t>(magnitude);return negative?-value:value;
    }
    AnnotationValue parse(NodeId id,std::string_view text,std::size_t& steps) const {
        for (;;) {
            debit(steps);const auto& spec=type_->arena()->at(id);
            if (const auto* alias=std::get_if<AliasSpec>(&spec)) {id=alias->base;continue;}
            if (const auto* primitive=std::get_if<PrimitiveSpec>(&spec)) {
                switch (primitive->kind) {
                case Kind::Boolean:
                    if (text=="TRUE") return true;
                    if (text=="FALSE") return false;
                    throw std::invalid_argument("annotation Boolean literal");
                case Kind::Int8:case Kind::Int16:case Kind::Int32:case Kind::Int64:return integer(text,true);
                case Kind::Byte:case Kind::UInt8:case Kind::UInt16:case Kind::UInt32:case Kind::UInt64:return integer(text,false);
                default:throw UnsupportedAnnotationLiteral();
                }
            }
            throw UnsupportedAnnotationLiteral();
        }
    }
    Declaration type_;
    Values values_;
};
} // namespace dds::xtypes::detail
