# Deferred independent host contract

Existing GEN contract retained for trace; not active runtime dependency or implementation approval. Header body matched at basis `1eaf3d2a62c90a266e13f57cf403e81594e6b32e`.

```cpp
enum class CppMapping { Traditional, Modern };
enum class GenerationMode { CodecOnly, WithTypeMetadata };
struct GeneratorLimits { std::size_t types, files, output_bytes, identifier_bytes, path_bytes; };
struct GeneratorOptions {
    CppMapping mapping;
    std::string namespace_prefix;
    IdentityPolicy identity;
    std::vector<SampleProfile> profiles; // explicit, per root validated; no implicit map/header edition
    GenerationMode mode;
    GeneratorLimits limits;
};
enum class GeneratedFileKind { Types, Traits, Codec, RegistrationMetadata, Manifest };
struct GeneratedFile { std::string path, text; GeneratedFileKind kind; }; // normalized relative path, owned text
// The plan owns immutable model snapshots; host-only, never linked by generated code.
class GenerationPlan final {
public:
    GenerationPlan() noexcept = default;
    explicit operator bool() const noexcept;
    static Status compile(const ModelDocument&, const GeneratorOptions&, OperationBudget&, GenerationPlan&) noexcept;
    Status emit(OperationBudget&, std::vector<GeneratedFile>&) const noexcept;
private:
    struct State;
    std::shared_ptr<const State> state_;
};
Status generate_type(const TypeRef&, const GeneratorOptions&, OperationBudget&, std::vector<GeneratedFile>&) noexcept;
Status generate(const ModelDocument&, const GeneratorOptions&, OperationBudget&, std::vector<GeneratedFile>&) noexcept;
```
