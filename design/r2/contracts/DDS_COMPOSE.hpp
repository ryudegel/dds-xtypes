#pragma once
// R2 DESIGN ONLY: DDS product wiring; optional built-in types registration
#include "SUP_STATIC.hpp"
#include "SUP_DYNAMIC.hpp"
#include "MATCH.hpp"
#include "REGISTRY.hpp"
#include "TOBJ_IMPORT.hpp"
#include "SUP_CONVERT.hpp"
namespace dds::xtypes::design_r2 {
// Compose owns the optional TypeObject/registration dependencies, not native codecs.
// A prepared value is not registration authority; registry revalidates native-root correspondence.
struct TypeAdvertisement {
    TypeRef native;
    TypeIdentifier complete_root, minimal_root;
    VerifiedTypeEvidence complete, minimal;
    VerifiedOrdinaryMapping ordinary_mapping;
    TypeInformation information;
};
Status prepare_type_advertisement(const TypeRef&, const IdentityPolicy&, std::size_t max_advertised_dependencies, OperationBudget&, TypeAdvertisement&) noexcept;
// Static codec correspondence is supplied by a reviewed local product adapter,
// not inferred from a hash, name, sizeof(T), or untrusted metadata.
// Metadata preparation only; standalone typed correspondence proof and registration remain S05-A/D.
struct StaticTypeAdvertisement {
    VerifiedOrdinaryMapping mapping;
    TypeInformation information;
};
Status prepare_static_advertisement(const VerifiedOrdinaryMapping&, std::size_t max_advertised_dependencies, OperationBudget&, StaticTypeAdvertisement&) noexcept;
// Standard get_type() projection for a static type is explicit/lazy, never a codec prerequisite.
// Adapter must first validate correspondence with its local typed metadata.
Status project_static_type(const VerifiedOrdinaryMapping&, OperationBudget&, TypeRef&) noexcept;
// Standalone public PSM logical contracts; exact self-owned ref/ReturnCode and seam remain S05-A/B/D.
// Actual external product ABI is deferred S05-F.
// These names are design-only to avoid collisions with the neutral execution classes.
// Narrow composition boundary, not a new DDS participant, registry or history cache.
// Composition only; registry owns participant identity, generation, names and execution pins.
// Private copy of concrete final support prevents rebinding through a mutable external alias.
class ParticipantRegistration final {
public:
    static Status create(std::shared_ptr<TypeRegistry>, OperationBudget&, ParticipantRegistration&) noexcept;
    Status register_dynamic(std::string_view, const DynamicTypeSupport&, const TypeAdvertisement&, OperationBudget&, RegistrationToken&) noexcept;
    template<class T> Status register_static(std::string_view, const StaticTypeSupport<T>&, const StaticTypeAdvertisement&, OperationBudget&, RegistrationToken&) noexcept;
    // Both methods validate exact typed/native correspondence, then submit trusted immutable copies.
    Status unregister_type(RegistrationToken, OperationBudget&) noexcept;
    Status pin_endpoint(RegistrationToken, OperationBudget&, EndpointSupportLease&) noexcept;
private:
    std::shared_ptr<TypeRegistry> registry_;
};
class PublicSupportContext; // explicit factory configuration; no global provider or transport
class PublicTypeSupport {
public:
    virtual ~PublicTypeSupport() noexcept = default;
protected:
    PublicTypeSupport() noexcept = default;
    PublicTypeSupport(const PublicTypeSupport&) = delete;
    PublicTypeSupport& operator=(const PublicTypeSupport&) = delete;
public:
    virtual Status register_type(ParticipantRegistration&, std::string_view, OperationBudget&) noexcept = 0;
    virtual std::string_view get_type_name() const noexcept = 0;
    virtual Status get_type(OperationBudget&, TypeRef&) const noexcept = 0;
    virtual std::shared_ptr<const TypeSupport> execution() const noexcept = 0;
    Status print_data(const ConstSampleRef&, const PrintOptions&, PrintSink&, OperationBudget&) const noexcept;
};
template<class T> class PublicFooTypeSupport : public PublicTypeSupport {
public:
    // T publication follows the concrete typed strong-guarantee contract; NativeData specialization uses DAT authority.
    virtual Status create_sample(const NativeData& src, OperationBudget&, T& out) const noexcept = 0;
    virtual Status create_dynamic_sample(const T& src, OperationBudget&, NativeData& out) const noexcept = 0;
};
class PublicDynamicTypeSupport : public PublicFooTypeSupport<NativeData> {
public:
    static Status create_type_support(const TypeRef&, PublicSupportContext&, OperationBudget&, std::shared_ptr<PublicDynamicTypeSupport>&) noexcept;
    static Status delete_type_support(std::shared_ptr<PublicDynamicTypeSupport>&) noexcept;
};
// A09 adapter-only attachment. No NativeData representation change or extra history cache.
// Immutable snapshot owns both bytes and exact profile plus one retained-capacity reservation.
struct AttachmentLimits { std::size_t max_retained_bytes, max_live_snapshots; };
struct AttachmentAccount;
struct AttachmentSnapshot;
class CdrBufferLease final {
public:
    CdrBufferLease() noexcept = default;
    explicit operator bool() const noexcept;
    ByteView view() const & noexcept; // immutable bytes, valid only while this lease is retained
    ByteView view() const && = delete;
    Status get_profile(ValidatedProfile&) const noexcept; // from the same immutable snapshot
private:
    friend class CdrSampleAttachment;
    std::shared_ptr<const AttachmentSnapshot> snapshot_;
};
class CdrSampleAttachment final {
public:
    CdrSampleAttachment() noexcept = default;
    CdrSampleAttachment(CdrSampleAttachment&&) noexcept;
    CdrSampleAttachment& operator=(CdrSampleAttachment&&) noexcept;
    CdrSampleAttachment(const CdrSampleAttachment&) = delete;
    CdrSampleAttachment& operator=(const CdrSampleAttachment&) = delete;
    static Status create(AttachmentLimits, OperationBudget&, CdrSampleAttachment&) noexcept;
    // Reserve peak old pinned + new capacity before copy; profile/extent validated, payload unverified.
    Status set_cdr_buffer(ByteView, const ValidatedProfile&, OperationBudget&) noexcept;
    Status get_cdr_buffer(CdrBufferLease&) const noexcept; // both bytes and profile captured by lease
    void clear() noexcept; // old leases remain valid and charged until last release
private:
    std::shared_ptr<AttachmentAccount> account_;
    std::shared_ptr<const AttachmentSnapshot> current_;
};
// CDR conversion is not attachment. Existing TypeSupport execution methods are the authority.
Status to_cdr_buffer(const TypeSupport&, const ConstSampleRef&, OperationBudget&, Bytes&) noexcept;
Status from_cdr_buffer(const TypeSupport&, ByteView, const SampleRef&, OperationBudget&) noexcept;
enum class BuiltinTypeKind { String, KeyedString, Bytes, KeyedBytes };
struct BuiltinTypeDefinition { BuiltinTypeKind kind; std::string physical_name; TypeRef native; TypeIdentifier root; VerifiedTypeEvidence evidence; };
struct BuiltinTypeSet { std::array<BuiltinTypeDefinition,4> types; };
// Metadata-only historic path; not sufficient evidence for an executable DDS built-in registration.
Status register_builtin_types(TypeRegistry&, const BuiltinTypeSet&, OperationBudget&, std::vector<RegistrationToken>&) noexcept;
// DDS participant enable is the owning lifecycle boundary; no partial publication.
}
