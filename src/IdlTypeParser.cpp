// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NameValidation.hpp>
#include <dds/xtypes/detail/IdlTypeParser.hpp>
#include <dds/xtypes/detail/IdlLexer.hpp>
#include <dds/xtypes/detail/EnumeratedResolver.hpp>
#include <dds/xtypes/detail/IntegerExpression.hpp>
#include <dds/xtypes/detail/ScopedAggregateResolver.hpp>
#include <dds/xtypes/detail/ScopedTypeUsage.hpp>
#include <dds/xtypes/detail/AnnotationStringDescriptor.hpp>
#include <dds/xtypes/detail/ScopedAnnotationDeclarations.hpp>
#include <algorithm>
#include <array>
#include <charconv>
#include <map>
#include <optional>
#include <limits>
#include <new>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

namespace {
struct IdlParseFailure {Status status;};
void idl_check(Status st){if(st!=Status::Ok)throw IdlParseFailure{st};}
void idl_require(bool condition){if(!condition)throw IdlParseFailure{Status::Malformed};}
} // namespace

// IDL 전용 세션: 호출 동안만 lexer, scope builder, 예산 및 source view를 소유한다.
class IdlTypeParser::Session {
    public:
        Session(const ParserSourceText& source,const TypeParseOptions& options,
                TypeSourceResolver& resolver,OperationBudget& budget,ParseFailure* failure)
            : Session(source,options,options.limits,resolver,budget,failure) {}

    private:
        Session(const ParserSourceText& source,const TypeParseOptions& options,const TypeParseLimits& limits,
                TypeSourceResolver& resolver,OperationBudget& budget,ParseFailure* failure)
            :lexer_(source.text,limits.syntax_items),
             builder_({{limits.syntax_items,limits.syntax_items},budget.remaining().steps,limits.syntax_items,
                        limits.max_session_bytes},
                      {limits.syntax_items,limits.max_session_bytes,limits.path_bytes,budget.remaining().steps},
                      limits.syntax_depth,budget.remaining().steps),
             limits_(limits),budget_(budget),default_ext_(options.default_ext),options_(options),resolver_(resolver),
             source_(source.text),uri_(source.uri),session_bytes_(source.text.size()+source.uri.size()),failure_(failure) {}

    public:
        ParsedTypeDocument document() {
            active_uris_[0]=uri_;
            parse_current_document(0);
            idl_require(!roots_.empty());
            // 모든 이름/의존성이 닫힌 뒤 기존 ScopeArena에서 한 번 freeze한다.
            const auto model=[&] {
                ParserSemanticWork work(budget_);
                try {return builder_.freeze_with_budget(work.remaining());}
                catch(const ValidationStepsExceeded&) {throw IdlParseFailure{Status::BudgetExceeded};}
            }();
            idl_check(charge_parser_root_storage(roots_.size(),budget_));
            // 모든 root는 같은 arena와 검증된 선언 metadata를 공유한다.
            const auto metadata=declaration_metadata(*model);
            ParsedTypeDocument result;
            result.roots.reserve(roots_.size());
            for(const auto& root:roots_)result.roots.emplace_back(model->arena_ref(),model->local_id(root),metadata);
            return result;
        }

    private:
        // Catch before an included document's owning source is destroyed.
        void parse_current_document(std::size_t module_depth) {
            try {
                advance();
                while(token_.kind!=IdlTokenKind::End)declaration(module_depth);
            }catch(const IdlParseFailure& e){
                if(failure_ && failure_->status==Status::Ok)record_parse_failure(*failure_,e.status,uri_,
                    token_position_known_?token_.line:0,token_position_known_?token_.column:0);
                throw;
            }catch(const std::bad_alloc&){
                if(failure_ && failure_->status==Status::Ok)record_parse_failure(*failure_,Status::NoMemory,uri_);
                throw;
            }catch(const ValidationStepsExceeded&){
                if(failure_ && failure_->status==Status::Ok)record_parse_failure(*failure_,Status::BudgetExceeded,uri_);
                throw;
            }catch(const std::length_error&){
                if(failure_ && failure_->status==Status::Ok)record_parse_failure(*failure_,Status::LimitExceeded,uri_);
                throw;
            }catch(const std::logic_error&){
                if(failure_ && failure_->status==Status::Ok)record_parse_failure(*failure_,Status::Malformed,uri_,
                    token_position_known_?token_.line:0,token_position_known_?token_.column:0);
                throw;
            }catch(...){
                if(failure_ && failure_->status==Status::Ok)record_parse_failure(*failure_,Status::Error,uri_);
                throw;
            }
        }

        void advance(){
            token_position_known_=false;
            idl_check(lexer_.next(budget_,token_));
            token_position_known_=true;
            if(token_.kind!=IdlTokenKind::End){
                if(tokens_>=limits_.syntax_items)throw IdlParseFailure{Status::LimitExceeded};
                ++tokens_;
            }
        }
        bool accept(std::string_view value){
            if(token_.lexeme!=value)return false;
            advance();return true;
        }
        void expect(std::string_view value){idl_require(accept(value));}

        std::string_view name() {
            idl_require(token_.kind==IdlTokenKind::Identifier);
            const auto value=token_.lexeme;
            advance();return value;
        }

        // 해석된 declaration handle과 이미 평가된 scalar 인자만 저장한다.
        struct CustomApplication {
            SourceAnnotationRef annotation;
            std::optional<AnnotationValue> positional;
            std::vector<AnnotationArgument> named;
            AnnotationOrder order;
            AnnotationLexicalValues lexical;
            bool lexical_complete=true;
            std::size_t binary128_replay_work=0;
        };

        struct EnumDefaultSource {NodeId declaration;std::int64_t value;};

        struct SourceBuiltin {
            std::string_view name;
            AnnotationOrder order;
            bool bare;
            std::optional<std::string> explicit_value;
            AnnotationSetting<bool> enum_names;
            std::optional<std::string> range_max={};
            std::shared_ptr<const AnnotationLexicalValues> arguments={};
            IdlTokenKind literal_kind=IdlTokenKind::Number;
            bool wide=false;
            bool evaluated=false;
            std::optional<EnumDefaultSource> enum_default={};
        };
        struct EnumSourceAnnotations {
            std::optional<std::uint32_t> bit_bound;
            AnnotationSetting<bool> ignore_literal_names;
        };
        struct PendingBuiltin {AnnotationSite site;SourceBuiltin occurrence;};

        void queue_builtin(AnnotationSite site,const std::vector<SourceBuiltin>& occurrences){
            for(const auto& occurrence:occurrences){
                idl_check(budget_.charge(1,1,sizeof(PendingBuiltin)+occurrence.name.size()));
                if(occurrence.explicit_value)idl_check(budget_.charge(0,0,occurrence.explicit_value->size()));
                if(occurrence.range_max)idl_check(budget_.charge(0,0,occurrence.range_max->size()));
                builtins_.push_back({site,occurrence});
            }
        }
        // source name은 parsing 동안 살아 있지만 include 종료 후 사라질 수 있다.
        // occurrence name은 catalog의 정적 storage만 참조한다.
        void record_builtin(std::vector<SourceBuiltin>& out,std::string_view name,
                            AnnotationOrder order,bool bare,std::optional<std::string_view> value={},
                            AnnotationSetting<bool> enum_names={}){
            const auto* entry=find_builtin_annotation(name);
            idl_require(entry!=nullptr);
            idl_check(budget_.charge(1,1,sizeof(SourceBuiltin)+(value?value->size():0)));
            // 검증한 source token을 복제해 include 문서가 닫힌 뒤에도 보존한다.
            // 명시 빈 문자열은 bare/원문 불명과 다르므로 optional 값의 유무를 사용한다.
            std::optional<std::string> literal;
            if(value)literal.emplace(*value);
            out.push_back({entry->name,order,bare,std::move(literal),enum_names});
        }

        // Explicit parameters only. Defaults belong to the typed projection.
        std::string read_text_parameter(AnnotationLexicalValues& args,std::string_view key) {
            const auto token=token_.lexeme;
            auto value=string_constant(StringSpec{Kind::String8,0});
            idl_check(budget_.charge(1,1,sizeof(AnnotationLexicalValues::value_type)+key.size()+token.size()));
            idl_require(args.emplace(std::string(key),std::string(token.substr(1,token.size()-2))).second);
            return std::get<std::string>(std::move(value));
        }

        static VerbatimPlacement placement(std::string_view token) {
            static constexpr std::array<std::string_view,6> values{{
                "BEGIN_FILE","BEFORE_DECLARATION","BEGIN_DECLARATION",
                "END_DECLARATION","AFTER_DECLARATION","END_FILE"}};
            for(std::size_t i=0;i<values.size();++i)
                if(token==values[i])return static_cast<VerbatimPlacement>(i);
            throw IdlParseFailure{Status::Malformed};
        }

        void record_parameters(std::vector<SourceBuiltin>& out,std::string_view kind,
                               AnnotationOrder order,SourceUsageSettings& usage) {
            idl_check(budget_.charge(1,1,sizeof(AnnotationLexicalValues)));
            auto args=std::make_shared<AnnotationLexicalValues>();
            const bool bare=token_.lexeme!="(";
            if(kind=="data_representation"){
                idl_require(!usage.representations);
                expect("(");
                if(accept("allowed_kinds"))expect("=");
                RepresentationMask mask=0;
                const auto first=token_.lexeme;
                bool combined=false;
                do{
                    idl_require(token_.kind==IdlTokenKind::Identifier || token_.kind==IdlTokenKind::Number);
                    ParserSemanticWork work(budget_);
                    const auto token=token_.lexeme;
                    // XTypes 1.3 §7.3.1.2.1.15 uses XCDR in the example and XCDR1 in the IDL.
                    const auto value=AnnotationLiteral::parse_representation_mask(token=="XCDR"?"XCDR1":token,work.remaining());
                    mask|=static_cast<RepresentationMask>(std::get<std::uint64_t>(value));
                    advance();
                    if(!accept("|"))break;
                    combined=true;
                }while(true);
                expect(")");
                usage.representations=mask;
                idl_check(budget_.charge(1,1,sizeof(AnnotationLexicalValues::value_type)+first.size()+24));
                args->emplace("allowed_kinds",combined || first=="XCDR"?std::to_string(mask):std::string(first));
            }else{
                const bool topic=kind=="topic";
                TopicAnnotation settings;
                if(topic)idl_require(!usage.topic);
                if(!bare){
                    expect("(");
                    do{
                        const auto key=name();expect("=");
                        if(topic && key=="name")settings.name=read_text_parameter(*args,key);
                        else if(topic && key=="platform")settings.platform=read_text_parameter(*args,key);
                        else if(!topic && (key=="language" || key=="text"))(void)read_text_parameter(*args,key);
                        else if(!topic && key=="placement"){
                            const auto value=name();(void)placement(value);
                            idl_check(budget_.charge(1,1,sizeof(AnnotationLexicalValues::value_type)+key.size()+value.size()));
                            idl_require(args->emplace(std::string(key),std::string(value)).second);
                        }else throw IdlParseFailure{Status::Malformed};
                    }while(accept(","));
                    expect(")");
                }
                if(topic){
                    validate_topic_annotation(settings);
                    usage.topic=std::move(settings);
                }else idl_require(args->count("text")==1);
            }
            record_builtin(out,kind,order,bare);
            out.back().arguments=std::move(args);
        }

        void declaration(std::size_t module_depth) {
            if(token_.lexeme=="#"){include_document(module_depth);return;}
            const bool annotated=accept("@");
            if(annotated && accept("annotation")){
                if(const auto root=annotation_type())publish_root(*root);
                return;
            }
            EnumSourceAnnotations enumerated;
            std::vector<CustomApplication> custom;
            std::vector<SourceBuiltin> builtin;
            AnnotationSetting<bool> default_nested;
            SourceDefinitionOptions definition;
            const auto annotations=aggregate_annotations(enumerated,default_nested,annotated,custom,builtin,definition.usage);
            if(!definition.usage.empty()){
                usage_present_=true;
                if(token_.lexeme!="struct" && token_.lexeme!="union" &&
                   (definition.usage.topic || (token_.lexeme!="module" && token_.lexeme!="typedef" &&
                    token_.lexeme!="enum" && token_.lexeme!="bitmask" && token_.lexeme!="bitset")))
                    throw IdlParseFailure{Status::Unsupported};
            }
            for(const auto& item:builtin)
                if(item.name=="verbatim" && (token_.lexeme=="module" || token_.lexeme=="const"))
                    throw IdlParseFailure{Status::Unsupported};
            for(const auto& item:builtin)
                if((item.name=="unit" || value_annotation(item.name)) && token_.lexeme!="typedef")throw IdlParseFailure{Status::Unsupported};
            // 지원된 실제 정의 site에만 custom application을 발행한다.
            if(!custom.empty() && token_.lexeme!="struct" && token_.lexeme!="union" &&
               token_.lexeme!="enum" && token_.lexeme!="bitmask" && token_.lexeme!="typedef")
                throw IdlParseFailure{Status::Unsupported};
            // enum/bitmask의 선언 bound를 다른 종류의 metadata로 오인하지 않는다.
            if(enumerated.bit_bound && token_.lexeme!="enum" && token_.lexeme!="bitmask")
                throw IdlParseFailure{Status::Unsupported};
            if(enumerated.ignore_literal_names.present() && token_.lexeme!="enum")
                throw IdlParseFailure{Status::Unsupported};
            if(default_nested.present() && token_.lexeme!="module")throw IdlParseFailure{Status::Unsupported};
            if(accept("module")){
                if(annotations.extensibility || annotations.nested.present())throw IdlParseFailure{Status::Unsupported};
                if(module_depth>=64 || module_depth>=limits_.syntax_depth)throw IdlParseFailure{Status::BudgetExceeded};
                DepthGuard depth(budget_);idl_check(depth.status());
                const auto token=name();expect("{");
                idl_check(budget_.charge(token.size()+1,1,token.size()));
                ModuleDefaultSettings defaults;
                defaults.autoid=annotations.autoid;
                defaults.default_nested=default_nested;
                defaults.representations=definition.usage.representations;
                // DDS-XTypes 1.3 §7.3.1.2.1.7의 lexical 상속과 선언 형태를 기존 scope owner에 전달한다.
                // 재개방 충돌은 기존 ScopeRegistry가 처리하며 type occurrence로 바꾸지 않는다.
                const auto scope=builder_.enter_module(token,defaults);
                while(!accept("}")){
                    idl_require(token_.kind!=IdlTokenKind::End);
                    declaration(module_depth+1);
                }
                expect(";");builder_.leave(scope);
                return;
            }
            if(!annotations.extensibility && !annotations.autoid.present() && !annotations.nested.present() &&
               accept("const")){constant();return;}
            if(accept("struct")){
                if(const auto root=structure(annotations,definition)){
                    queue_custom({builder_.local_id(*root),AnnotationSiteKind::Type,0},custom);
                    queue_builtin({builder_.local_id(*root),AnnotationSiteKind::Type,0},builtin);
                    publish_root(*root);
                }else if(!custom.empty() || !builtin.empty())throw IdlParseFailure{Status::Unsupported};
            }
            else if(accept("union")){
                if(const auto root=union_type(annotations,definition)){
                    queue_custom({builder_.local_id(*root),AnnotationSiteKind::Type,0},custom);
                    queue_builtin({builder_.local_id(*root),AnnotationSiteKind::Type,0},builtin);
                    publish_root(*root);
                }else if(!custom.empty() || !builtin.empty())throw IdlParseFailure{Status::Unsupported};
            }
            else{
                if(roots_.size()>=limits_.type_count)throw IdlParseFailure{Status::LimitExceeded};
                if(annotations.autoid.present() || annotations.nested.present())
                    throw IdlParseFailure{Status::Unsupported};
                // Extensibility는 enum/bitmask에만 전달한다. 기존 비열거 site 정책은 유지한다.
                if(annotations.extensibility && token_.lexeme!="enum" && token_.lexeme!="bitmask")
                    throw IdlParseFailure{Status::Unsupported};
                if(accept("typedef"))aliases(custom,builtin,definition);
                else if(accept("enum")){
                    const auto root=enumeration(enumerated.bit_bound.value_or(32),enumerated_extensibility(annotations.extensibility),definition);
                    queue_custom({builder_.local_id(root),AnnotationSiteKind::Type,0},custom);
                    queue_builtin({builder_.local_id(root),AnnotationSiteKind::Type,0},builtin);
                    publish_root(root);
                }
                else if(accept("bitmask")){
                    const auto root=bitmask(enumerated.bit_bound.value_or(32),enumerated_extensibility(annotations.extensibility),definition);
                    queue_custom({builder_.local_id(root),AnnotationSiteKind::Type,0},custom);
                    queue_builtin({builder_.local_id(root),AnnotationSiteKind::Type,0},builtin);
                    publish_root(root);
                }
                else if(accept("bitset")){
                    const auto root=bitset(definition);
                    queue_builtin({builder_.local_id(root),AnnotationSiteKind::Type,0},builtin);
                    publish_root(root);
                }
                else throw IdlParseFailure{Status::Unsupported};
            }
        }

        void include_document(std::size_t module_depth) {
            if(options_.idl_input!=IdlInputForm::RestrictedIncludes)throw IdlParseFailure{Status::Unsupported};
            // 제한된 include도 행의 첫 preprocessing token에서만 허용한다.
            idl_require(token_.first_on_line);
            const auto directive=token_.line;
            advance();
            if(token_.line!=directive || !accept("include"))throw IdlParseFailure{Status::Unsupported};
            idl_require(token_.line==directive);
            auto kind=SourceRequestKind::IdlQuotedInclude;
            std::string_view name;
            if(token_.kind==IdlTokenKind::StringLiteral && token_.lexeme.front()=='"'){
                name=token_.lexeme.substr(1,token_.lexeme.size()-2);
                advance();
            }else{
                kind=SourceRequestKind::IdlAngleInclude;
                idl_require(token_.lexeme=="<");
                const auto start=token_.offset+1;
                advance();
                while(token_.lexeme!=">"){
                    idl_require(token_.line==directive && token_.kind!=IdlTokenKind::End);
                    advance();
                }
                idl_require(token_.line==directive);
                name=source_.substr(start,token_.offset-start);
                advance();
            }
            idl_require(token_.kind==IdlTokenKind::End || token_.line>directive);
            idl_require(!name.empty() && name.find_first_of(" \t\r\n\\\"<>") == std::string_view::npos);
            if(name.size()>limits_.path_bytes || include_count_>=limits_.include_count ||
               include_depth_>=limits_.include_depth || include_depth_+1>=active_uris_.size())
                throw IdlParseFailure{Status::LimitExceeded};
            DepthGuard nesting(budget_);idl_check(nesting.status());
            ++include_count_;
            const auto remaining=limits_.max_session_bytes-session_bytes_;
            const auto cap=parser_source_allowance(limits_.source_bytes,remaining);
            if(!cap)throw IdlParseFailure{Status::LimitExceeded};
            ParserSourceText included;
            idl_check(resolve_parser_source(resolver_,{kind,uri_,name,options_.include_roots,cap},
                limits_.path_bytes,remaining,budget_,included));
            idl_check(budget_.charge(included.uri.size()+included.text.size(),0,0));
            idl_require(!included.uri.empty() && valid_utf8_no_nul(included.uri) && valid_utf8_no_nul(included.text));
            const auto active_end=active_uris_.begin()+include_depth_+1;
            idl_require(std::find(active_uris_.begin(),active_end,included.uri)==active_end);
            session_bytes_+=included.uri.size()+included.text.size();
            active_uris_[++include_depth_]=included.uri;

            // 자식의 문자열은 해당 호출 동안 소유하고, 원래 lexeme와 URI는
            // 그대로 복구한다. 모든 선언은 동일 lexical scope와 후보 arena에 기록한다.
            const auto saved_lexer=lexer_;
            const auto saved_token=token_;
            const auto saved_source=source_,saved_uri=uri_;
            lexer_=IdlLexer(included.text,limits_.syntax_items);source_=included.text;uri_=included.uri;
            parse_current_document(module_depth);
            lexer_=saved_lexer;token_=saved_token;source_=saved_source;uri_=saved_uri;
            token_position_known_=true;
            active_uris_[include_depth_--]={};
        }

        std::string scoped_identifier(std::string_view first,bool absolute=false) {
            std::string result;
            const auto append=[&](std::string_view part){
                if(result.size()>limits_.path_bytes || part.size()>limits_.path_bytes-result.size())
                    throw IdlParseFailure{Status::LimitExceeded};
                idl_check(budget_.charge(part.size(),0,part.size()));
                result.append(part);
            };
            if(absolute)append("::");
            append(first);
            while(accept("::")){append("::");append(name());}
            return result;
        }

        IntegerValue lookup_constant(std::string_view token,std::size_t& remaining) {
            debit_validation_steps(remaining,token.size());
            debit_validation_steps(remaining,1);
            const auto id=builder_.resolve_constant(token,remaining);
            debit_validation_steps(remaining,binary_lookup_steps(constants_.size()));
            const auto value=constants_.find(id);
            idl_require(value!=constants_.end());return value->second;
        }
        IntegerValue lookup_constant(std::string_view token) {
            ParserSemanticWork work(budget_);
            try{return lookup_constant(token,work.remaining());}
            catch(const ValidationStepsExceeded&){throw IdlParseFailure{Status::BudgetExceeded};}
        }

        IntegerValue integer_expression(Kind kind,std::string_view delimiter,bool allow_named_value=false,
                                        bool* more_arguments=nullptr,
                                        std::optional<std::string_view>* descriptor_value=nullptr,
                                        bool leave_terminator=false) {
            const auto width=integer_expression_width(kind);
            std::string expression;
            IdlToken previous;
            if(allow_named_value && token_.lexeme=="value"){
                previous=token_;
                advance();
                // '='가 없으면 value는 named parameter가 아니라 원래 상수 참조이다.
                if(!accept("=")){
                    idl_check(budget_.charge(previous.lexeme.size(),0,previous.lexeme.size()));
                    expression=previous.lexeme;
                }
            }
            const auto first=token_;
            const auto first_ordinal=tokens_;
            const bool starts_expression=expression.empty();
            std::size_t parentheses=0;
            while((token_.lexeme!=delimiter && !((more_arguments || (leave_terminator && delimiter==">")) && token_.lexeme==",")) || parentheses){
                idl_require(token_.kind!=IdlTokenKind::End);
                const auto text=token_.lexeme;
                // annotation의 닫는 괄호와 표현식 안쪽 괄호를 구분한다.
                if(text=="(")++parentheses;
                else if(text==")"){idl_require(parentheses!=0);--parentheses;}
                const bool adjacent=previous.offset+previous.lexeme.size()==token_.offset;
                const bool shift=adjacent && ((text=="<" && previous.lexeme=="<") ||
                    (text==">" && previous.lexeme==">"));
                const bool separate=!expression.empty() && !shift && text!="::" && previous.lexeme!="::";
                const auto piece=text.size()+static_cast<std::size_t>(separate);
                if(piece>4096-expression.size())throw IdlParseFailure{Status::LimitExceeded};
                idl_check(budget_.charge(piece,0,piece));
                if(separate)expression.push_back(' ');
                expression.append(text);previous=token_;advance();
            }
            // descriptor의 숫자 문법으로 같은 값을 해석할 수 있는 원본 slice만 보존한다.
            // named prefix는 값에서 제외하고 scoped 상수/복합식은 기존 typed 결과만 유지한다.
            if(descriptor_value && starts_expression && previous.kind==IdlTokenKind::Number){
                if(tokens_-first_ordinal==1)*descriptor_value=first.lexeme;
                else if(tokens_-first_ordinal==2 && (first.lexeme=="+" || first.lexeme=="-") &&
                        first.offset+first.lexeme.size()==previous.offset)
                    *descriptor_value=source_.substr(first.offset,first.lexeme.size()+previous.lexeme.size());
            }
            // 다중 named 인자의 쉼표는 괄호 밖에서만 종료자로 인정한다.
            if(more_arguments)*more_arguments=accept(",");
            if(!leave_terminator && (!more_arguments || !*more_arguments))expect(delimiter);
            // One live step counter for arithmetic and nested name lookups.
            // No overlapping debit from the enclosing OperationBudget.
            ParserSemanticWork work(budget_);
            try {
                auto& remaining=work.remaining();
                const auto value=IntegerExpression(expression,width,remaining,&budget_,limits_.syntax_depth).evaluate(
                    [&](std::string_view ref){return lookup_constant(ref,remaining);});
                validate_integer_constant(kind,value);
                return value;
            }catch(const ValidationStepsExceeded&){throw IdlParseFailure{Status::BudgetExceeded};}
        }

        // Boolean 상수는 정수 evaluator와 다른 값 도메인을 사용한다.
        bool boolean_constant_value() {
            if(accept("TRUE"))return true;
            if(accept("FALSE"))return false;
            const bool absolute=accept("::");
            const auto spelling=scoped_identifier(name(),absolute);
            idl_check(budget_.charge(spelling.size()+1,0,0));
            ParserSemanticWork work(budget_);
            const auto id=builder_.resolve_constant(spelling,work.remaining());
            debit_validation_steps(work.remaining(),binary_lookup_steps(boolean_constants_.size()));
            const auto found=boolean_constants_.find(id);
            idl_require(found!=boolean_constants_.end());
            return found->second;
        }

        void constant() {
            const auto& declared=builder_.defined_at(resolved_type(parse_type()));
            const auto kind=binding_kind(declared);
            const auto token=name();
            expect("=");
            if(kind==Kind::Boolean){
                const auto value=boolean_constant_value();expect(";");
                idl_check(budget_.charge(token.size()+1,1,token.size()+sizeof(bool)));
                boolean_constants_.emplace(builder_.declare_other(token,ScopeSymbolKind::Constant),value);
                return;
            }
            // Reserve names in the declaring scope even for metadata constants
            // that are not integer expressions or DynamicData members.
            if(floating_kind(kind) || std::holds_alternative<StringSpec>(declared)){
                auto value=[&]() -> AnnotationValue {
                    if(token_.kind!=IdlTokenKind::Identifier && token_.lexeme!="::")
                        return floating_kind(kind)?floating_constant(kind):string_constant(std::get<StringSpec>(declared));
                    const bool absolute=accept("::");
                    const auto spelling=scoped_identifier(name(),absolute);
                    idl_check(budget_.charge(spelling.size()+1,0,0));
                    const auto& saved=[&]() -> const AnnotationValue& {
                        ParserSemanticWork work(budget_);
                        const auto id=builder_.resolve_constant(spelling,work.remaining());
                        debit_validation_steps(work.remaining(),binary_lookup_steps(literal_constants_.size()));
                        const auto found=literal_constants_.find(id);
                        idl_require(found!=literal_constants_.end() && found->second.first==kind);
                        if(const auto* spec=std::get_if<StringSpec>(&declared))
                            AnnotationConstant::validate(*spec,found->second.second,work.remaining());
                        return found->second.second;
                    }();
                    charge_value_copy(saved);
                    return saved;
                }();
                expect(";");
                idl_check(budget_.charge(token.size()+1,1,token.size()+sizeof(AnnotationValue)));
                literal_constants_.emplace(builder_.declare_other(token,ScopeSymbolKind::Constant),
                                           std::make_pair(kind,std::move(value)));
                return;
            }
            const auto value=integer_expression(kind,";");
            idl_check(budget_.charge(token.size()+1,1,token.size()+sizeof(IntegerValue)));
            constants_.emplace(builder_.declare_other(token,ScopeSymbolKind::Constant),value);
        }

        // 실제 collection/alias declaration edge의 custom annotation만 받는다.
        // 아직 lowering을 연결하지 않은 builtin은 custom으로 잘못 분류하지 않는다.
        std::vector<CustomApplication> edge_annotations(){
            std::vector<CustomApplication> custom;
            while(accept("@")){
                const bool absolute=accept("::");
                const auto spelling=name();
                if(!absolute && token_.lexeme!="::" && find_builtin_annotation(spelling))
                    throw IdlParseFailure{Status::Unsupported};
                parse_custom(scoped_identifier(spelling,absolute),custom);
            }
            return custom;
        }
        void aliases(const std::vector<CustomApplication>& custom,const std::vector<SourceBuiltin>& builtin,const SourceDefinitionOptions& definition) {
            const auto base_custom=edge_annotations();
            const auto base=parse_type();
            do {
                if(roots_.size()>=limits_.type_count)throw IdlParseFailure{Status::LimitExceeded};
                const auto token=name();
                // 각 선언자의 배열 차원은 공유 base에 독립적으로 적용한다.
                const auto type=declarator_array(base);
                idl_check(budget_.charge(token.size()+1,1,token.size()+sizeof(SourceTypeRef)));
                const auto id=builder_.reserve_node();
                builder_.declare_type(token,ScopeSymbolKind::Alias,id);
                builder_.define_node(id,AliasSpec{builder_.type_name_in_current_scope(token),builder_.local_id(type)},{type},definition);
                // typedef 자체의 annotation은 공유 base가 아닌 각 alias 선언에 붙인다.
                queue_custom({builder_.local_id(id),AnnotationSiteKind::Type,0},custom);
                queue_builtin({builder_.local_id(id),AnnotationSiteKind::Type,0},builtin);
                // 배열 declarator는 alias의 직접 base가 anonymous array가 되므로 그 element site에 부착한다.
                if(builder_.local_id(type)==builder_.local_id(base))
                    queue_custom({builder_.local_id(id),AnnotationSiteKind::AliasBase,0},base_custom);
                else queue_custom({builder_.local_id(type),AnnotationSiteKind::CollectionElement,0},base_custom);
                publish_root(id);
            }while(accept(","));
            expect(";");
        }

        static AggregateExt extensibility(std::string_view v) {
            if(v=="final" || v=="FINAL")return AggregateExt::Final;
            if(v=="appendable" || v=="APPENDABLE")return AggregateExt::Appendable;
            if(v=="mutable" || v=="MUTABLE")return AggregateExt::Mutable;
            throw IdlParseFailure{Status::Malformed};
        }

        // Catalog의 단일 인자 spelling은 positional 또는 value= 형태다.
        void builtin_value_prefix() {
            if(accept("value"))expect("=");
        }

        AnnotationSetting<bool> boolean_annotation(std::optional<std::string_view>* descriptor_value=nullptr) {
            if(!accept("("))return AnnotationSetting<bool>::bare();
            builtin_value_prefix();
            const bool value=accept("TRUE");
            if(!value)expect("FALSE");
            expect(")");
            if(descriptor_value)*descriptor_value=value?"TRUE":"FALSE";
            return AnnotationSetting<bool>::explicit_value(value);
        }

        // 스코프 해석은 적용 시점에 수행한다. freeze 후 이름을 다시 탐색하지 않는다.
        struct PendingCustom {AnnotationSite site;CustomApplication application;};

        // 한 IDL 멤버 선언의 여러 declarator에도 각각의 local site를 결속한다.
        // 가변 길이 인자도 복제 전에 실제 논리 바이트를 확인한다.
        std::size_t value_cost(const AnnotationValue& value) const {
            auto remaining=limits_.max_session_bytes;
            AnnotationConstant::charge_value(value,remaining);
            return limits_.max_session_bytes-remaining;
        }
        void charge_value_copy(const AnnotationValue& value) {
            const auto bytes=value_cost(value);
            idl_check(budget_.charge(bytes,0,bytes));
        }
        void queue_custom(AnnotationSite site,const std::vector<CustomApplication>& applications) {
            for(const auto& application:applications){
                const auto count=application.named.size();
                if(count>((std::numeric_limits<std::size_t>::max)()-sizeof(PendingCustom))/sizeof(AnnotationArgument))
                    throw IdlParseFailure{Status::LimitExceeded};
                idl_check(budget_.charge(1+count,1+count,sizeof(PendingCustom)+count*sizeof(AnnotationArgument)));
                CustomApplication copy{application.annotation,{},{},application.order,{}};
                copy.lexical_complete=application.lexical_complete;
                copy.binary128_replay_work=application.binary128_replay_work;
                for(const auto& arg:application.lexical){
                    idl_check(budget_.charge(arg.first.size()+arg.second.size(),1,
                        sizeof(AnnotationLexicalValues::value_type)+arg.first.size()+arg.second.size()));
                    copy.lexical.emplace(arg.first,arg.second);
                }
                if(application.positional){
                    charge_value_copy(*application.positional);
                    copy.positional.emplace(clone_annotation_value(*application.positional));
                }
                copy.named.reserve(count);
                for(const auto& arg:application.named){
                    charge_value_copy(arg.value);
                    copy.named.push_back({arg.index,clone_annotation_value(arg.value)});
                }
                custom_.push_back({site,std::move(copy)});
            }
        }

        // 단일 quoted literal만 지원한다. 기존 descriptor escape/Unicode decoder와 bound 검증을 공유한다.
        AnnotationValue string_constant(const StringSpec& spec) {
            idl_require(token_.kind==IdlTokenKind::StringLiteral);
            const auto token=token_.lexeme;
            const bool wide=spec.kind==Kind::String16;
            idl_require(token.size()>=(wide?3u:2u) && (wide?token.substr(0,2)=="L\"":token.front()=='"'));
            const auto text=token.substr(wide?2:1,token.size()-(wide?3:2));
            if(text.size()>(std::numeric_limits<std::size_t>::max)()/8)throw IdlParseFailure{Status::LimitExceeded};
            idl_check(budget_.charge(text.size(),0,text.size()*8));
            AnnotationValue value;
            {
                ParserSemanticWork work(budget_);
                value=AnnotationLiteral::parse_string_content(spec.kind,text,work.remaining());
                AnnotationConstant::validate(spec,value,work.remaining());
            }
            advance();return value;
        }

        static bool floating_kind(Kind kind) noexcept {
            return kind==Kind::Float32 || kind==Kind::Float64 || kind==Kind::Float128;
        }

        // IDL 4.2 §7.2.6.4의 십진 literal 부분을 기존 descriptor converter로 읽는다.
        // lexer의 별도 unary sign은 유한 변환 후 적용해 signed zero도 유지한다.
        AnnotationValue floating_constant(Kind kind) {
            const bool negative=accept("-");
            if(!negative)(void)accept("+");
            idl_require(token_.kind==IdlTokenKind::Number);
            auto value=[&]{
                ParserSemanticWork work(budget_);
                return AnnotationLiteral::parse_floating(kind,token_.lexeme,work.remaining());
            }();
            if(negative){
                if(kind==Kind::Float32)std::get<float>(value)=-std::get<float>(value);
                else if(kind==Kind::Float64)std::get<double>(value)=-std::get<double>(value);
                // Binary128은 host long double 대신 MSB-first 16바이트의 sign bit를 설정한다.
                else std::get<Binary128Literal::Bits>(value)[0]|=0x80u;
            }
            advance();
            return value;
        }

        // IDL 4.2 §7.2.6.2의 narrow/wide quote를 확인하고 단일 native 문자 값만 허용한다.
        AnnotationValue character_constant(Kind kind) {
            idl_require(token_.kind==IdlTokenKind::CharacterLiteral);
            const auto spelling=token_.lexeme;
            const bool wide=kind==Kind::Char16;
            const auto prefix=wide?2u:1u;
            idl_require(spelling.size()>prefix && (wide?spelling.substr(0,2)=="L'":spelling.front()=='\''));
            auto value=[&]{
                ParserSemanticWork work(budget_);
                return AnnotationLiteral::parse_character_content(kind,
                    spelling.substr(prefix,spelling.size()-prefix-1),work.remaining());
            }();
            advance();
            return value;
        }

        // 실제 선언 parameter의 kind로 값을 읽는다. 기존 bounded expression을 공유한다.
        AnnotationValue custom_value(const AnnotationParameter& parameter,bool* more=nullptr) {
            const auto id=resolved_type_id(parameter.type);
            const auto& type=builder_.defined_at(id);
            const auto kind=binding_kind(type);
            if(kind==Kind::Enum){
                const auto value=enum_constant(id);
                if(more)*more=accept(",");
                if(!more || !*more)expect(")");
                return value;
            }
            if(const auto* str=std::get_if<StringSpec>(&type)){
                auto value=string_constant(*str);
                if(more)*more=accept(",");
                if(!more || !*more)expect(")");
                return value;
            }
            if(kind==Kind::Boolean){
                const bool value=boolean_constant_value();
                if(more)*more=accept(",");
                if(!more || !*more)expect(")");
                return value;
            }
            if(floating_kind(kind)){
                auto value=floating_constant(kind);
                if(more)*more=accept(",");
                if(!more || !*more)expect(")");
                return value;
            }
            if(kind==Kind::Char8 || kind==Kind::Char16){
                auto value=character_constant(kind);
                if(more)*more=accept(",");
                if(!more || !*more)expect(")");
                return value;
            }
            const auto value=integer_expression(kind,")",false,more);
            if(AnnotationScalarConstant::signed_kind(kind))return IntegerExpression::narrow<std::int64_t>(value);
            return value.magnitude;
        }
        // 보존 가능한 단일 token만 descriptor literal 후보로 저장한다.
        // scope 상수/표현식은 typed 값으로만 유지하며 임의로 원문을 복원하지 않는다.
        AnnotationValue captured_custom_value(const AnnotationParameter& parameter,CustomApplication& application,
                                               bool* more=nullptr){
            const auto first=token_;
            const auto begin=tokens_;
            auto probe=lexer_;
            const auto before=budget_.remaining().steps;
            auto value=custom_value(parameter,more);
            const auto source_work=before-budget_.remaining().steps;
            if(!application.lexical_complete)return value;
            auto literal=first.lexeme;
            const bool single=tokens_>=begin && tokens_-begin==2;
            const auto id=resolved_type_id(parameter.type);
            const auto kind=binding_kind(builder_.defined_at(id));
            bool supported=single && (first.kind==IdlTokenKind::Number ||
                (kind==Kind::Boolean && (literal=="TRUE" || literal=="FALSE")) ||
                (kind==Kind::Enum && first.kind==IdlTokenKind::Identifier));
            const bool text=first.kind==IdlTokenKind::StringLiteral &&
                (kind==Kind::String8 || kind==Kind::String16);
            const bool character=first.kind==IdlTokenKind::CharacterLiteral &&
                (kind==Kind::Char8 || kind==Kind::Char16);
            if(single && (text || character)){
                const auto prefix=kind==Kind::String16 || kind==Kind::Char16?2u:1u;
                literal=literal.substr(prefix,literal.size()-prefix-1);
                supported=true;
            }
            // 원본에서 붙어 있는 unary sign+number 두 토큰만 복원하지 않고 그대로 재사용한다.
            // 공백·주석을 사이에 둔 표기나 여러 토큰 식은 기존 typed-only 정책을 유지한다.
            if(!supported && tokens_-begin==3 && (literal=="+" || literal=="-")){
                IdlToken number;
                idl_check(probe.next(budget_,number));
                if(number.kind==IdlTokenKind::Number && number.offset==first.offset+first.lexeme.size()){
                    literal=source_.substr(first.offset,first.lexeme.size()+number.lexeme.size());
                    supported=true;
                }
            }
            if(!supported || literal.size()>max_annotation_literal_bytes || parameter.name.size()>max_name_bytes || application.lexical.size()>=max_annotation_descriptor_entries){
                application.lexical_complete=false;application.lexical.clear();return value;
            }
            idl_check(budget_.charge(literal.size()+parameter.name.size(),1,
                sizeof(AnnotationLexicalValues::value_type)+literal.size()+parameter.name.size()));
            application.lexical.emplace(parameter.name,std::string(literal));
            // 원본 변환에서 실제로 사용한 Binary128 work를 이후 descriptor 재평가에 예약한다.
            // 합은 같은 OperationBudget에서 이미 차감된 단조 누적 작업량 이하다.
            if(kind==Kind::Float128)application.binary128_replay_work+=source_work;
            return value;
        }
        void parse_custom(std::string annotation_name,std::vector<CustomApplication>& out) {
            idl_check(budget_.charge(annotation_name.size()+1,1,sizeof(CustomApplication)));
            // IDL 4.2와 XTypes 1.3의 공통 spelling만 승인한다. 대소문자 완화는 별도 정책 결정 전 보류.
            // 단조 token ordinal은 include 복귀 후에도 custom 적용 순서를 보존한다.
            ParserSemanticWork lookup_work(budget_);
            CustomApplication application{builder_.resolve_annotation(annotation_name,AnnotationNameCase::Exact,lookup_work.remaining()),{},{},tokens_,{}};
            if(accept("(")){
                const auto& spec=builder_.annotation_spec(application.annotation);
                // 이름 뒤 '='가 있을 때만 named로 분류한다. 상수 이름은 positional일 수 있다.
                bool named=false;
                if(token_.kind==IdlTokenKind::Identifier){
                    auto probe=lexer_;
                    IdlToken following;
                    idl_check(probe.next(budget_,following));
                    named=following.lexeme=="=";
                }
                if(named){
                    bool more=false;
                    do{
                        const auto parameter=idl_identifier(name());
                        expect("=");
                        std::size_t index=0;
                        for(;index<spec.parameters.size();++index){
                            idl_check(budget_.charge(1,0,0));
                            // 두 omission/spelling profile에 공통인 정확한 선언 이름만 인정한다.
                            if(spec.parameters[index].name==parameter)break;
                        }
                        idl_require(index<spec.parameters.size());
                        for(const auto& prior:application.named){
                            idl_check(budget_.charge(1,0,0));
                            idl_require(prior.index!=index);
                        }
                        idl_check(budget_.charge(1,1,sizeof(AnnotationArgument)));
                        application.named.push_back({index,captured_custom_value(spec.parameters[index],application,&more)});
                    }while(more);
                }else{
                    idl_require(spec.parameters.size()==1);
                    application.positional.emplace(captured_custom_value(spec.parameters[0],application));
                }
            }
            out.push_back(std::move(application));
        }

        // IDL 4.2 §8.3.3.5. Keep the escaped spelling until the frozen
        // arena is available. record_builtin owns it across include exits.
        std::string_view unit_argument() {
            expect("(");builtin_value_prefix();
            const auto token=token_.lexeme;
            idl_require(token_.kind==IdlTokenKind::StringLiteral && token.size()>=2 && token.front()=='"');
            advance();expect(")");
            return token.substr(1,token.size()-2);
        }

        static bool value_annotation(std::string_view name) {
            return name=="min" || name=="max" || name=="range" || name=="default";
        }

        // Capture named constants while the lexical scope is active, but
        // postpone arithmetic until the actual target width is known.
        std::string numeric_operand(bool& expression,bool& symbolic,
                                    std::optional<EnumDefaultSource>* enum_default=nullptr) {
            std::string result;
            std::size_t depth=0;
            IdlToken previous;
            const auto append=[&](std::string_view piece){
                if(piece.size()>4096-result.size())throw IdlParseFailure{Status::LimitExceeded};
                idl_check(budget_.charge(piece.size(),0,piece.size()));
                result.append(piece);
            };
            while(depth || (token_.lexeme!=")" && token_.lexeme!=",")){
                const auto current=token_;
                const auto token=current.lexeme;
                idl_require(current.kind!=IdlTokenKind::End);
                if(token=="("){
                    if(++depth>limits_.syntax_depth)throw IdlParseFailure{Status::BudgetExceeded};
                }else if(token==")")--depth;
                if(current.kind==IdlTokenKind::Identifier || token=="::"){
                    const bool absolute=accept("::");
                    const auto spelling=scoped_identifier(name(),absolute);
                    if(result.empty() && token_.lexeme==")" && symbolic){
                        if(spelling=="TRUE" || spelling=="FALSE")return spelling;
                        // Boolean 상수를 먼저 찾고, ENUM은 적용 스코프에서 실제 선언을 고정한다.
                        try{
                            ParserSemanticWork work(budget_);
                            const auto id=builder_.resolve_constant(spelling,work.remaining());
                            debit_validation_steps(work.remaining(),binary_lookup_steps(boolean_constants_.size()));
                            const auto found=boolean_constants_.find(id);
                            if(found!=boolean_constants_.end()){
                                expression=true;
                                return found->second?"TRUE":"FALSE";
                            }
                        }catch(const std::invalid_argument&){
                            idl_require(enum_default!=nullptr);
                            ParserSemanticWork work(budget_);
                            const auto literal=builder_.resolve_enumerator(spelling,work.remaining());
                            *enum_default=EnumDefaultSource{builder_.local_id(literal.enumeration),
                                builder_.enumerator_at(literal).value};
                            return spelling;
                        }
                    }
                    const auto value=lookup_constant(spelling);
                    expression=true;
                    append(" (");if(value.negative)append("-");
                    append(std::to_string(value.magnitude));append(") ");
                }else{
                    const bool sign=result.empty() && (token=="+" || token=="-");
                    const bool signed_number=(result=="+" || result=="-") && current.kind==IdlTokenKind::Number;
                    const bool shift=(token=="<" || token==">") && previous.lexeme==token &&
                        previous.offset+previous.lexeme.size()==current.offset;
                    if(!result.empty() && !signed_number && !shift)append(" ");
                    if(!sign && !signed_number && (!result.empty() || current.kind!=IdlTokenKind::Number))
                        expression=true;
                    append(token);advance();
                }
                previous=current;
            }
            symbolic=false;
            idl_require(!result.empty());
            return result;
        }

        void record_value(std::vector<SourceBuiltin>& out,std::string_view kind,AnnotationOrder order) {
            expect("(");
            bool expression=false,symbolic=kind=="default";
            if(kind=="range"){
                const bool reversed=token_.lexeme=="max";
                expect(reversed?"max":"min");expect("=");auto first=numeric_operand(expression,symbolic);
                expect(",");expect(reversed?"min":"max");expect("=");auto second=numeric_operand(expression,symbolic);
                expect(")");
                if(reversed)first.swap(second);
                record_builtin(out,kind,order,false,std::string_view(first));
                out.back().range_max=std::move(second);
            }else{
                builtin_value_prefix();
                const auto category=token_.kind;
                if(kind=="default" && (category==IdlTokenKind::StringLiteral || category==IdlTokenKind::CharacterLiteral)){
                    auto literal=token_.lexeme;
                    const bool wide=literal.front()=='L';
                    idl_require(literal.size()>=(wide?3u:2u));
                    literal=literal.substr(wide?2:1,literal.size()-(wide?3:2));
                    advance();expect(")");
                    record_builtin(out,kind,order,false,literal);
                    out.back().literal_kind=category;
                    out.back().wide=wide;
                    return;
                }
                std::optional<EnumDefaultSource> enum_default;
                const auto value=numeric_operand(expression,symbolic,&enum_default);expect(")");
                record_builtin(out,kind,order,false,std::string_view(value));
                if(symbolic)out.back().literal_kind=IdlTokenKind::Identifier;
                out.back().enum_default=enum_default;
            }
            out.back().evaluated=expression;
        }

        NodeId annotation_target(const TypeArena& arena,const PendingBuiltin& item) {
            const auto site=item.site;
            NodeId target;
            if(site.kind==AnnotationSiteKind::Type){
                const auto* alias=std::get_if<AliasSpec>(&arena.at(site.node));
                if(!alias)throw IdlParseFailure{Status::Unsupported};
                target=alias->base;
            }else if(site.kind==AnnotationSiteKind::StructMember || site.kind==AnnotationSiteKind::UnionBranch){
                target=member_default_target(arena,{site.node,site.index}).type;
            }else throw IdlParseFailure{Status::Unsupported};
            ParserSemanticWork work(budget_);
            return resolve_alias_node(target,[&](NodeId id)->const TypeSpec&{
                return arena.at(id);
            },work.remaining());
        }

        void attach_unit(const TypeArena& arena,BuiltinTextBuilder& text,const PendingBuiltin& item) {
            const auto kind=binding_kind(arena.at(annotation_target(arena,item)));
            ParserSemanticWork work(budget_);
            if(!is_primitive(kind) && kind!=Kind::String8 && kind!=Kind::String16 && kind!=Kind::Enum)
                throw IdlParseFailure{Status::Unsupported};
            idl_require(item.occurrence.explicit_value.has_value());
            const auto& literal=*item.occurrence.explicit_value;
            if(literal.size()>(std::numeric_limits<std::size_t>::max)()/8)
                throw IdlParseFailure{Status::LimitExceeded};
            idl_check(budget_.charge(literal.size(),1,literal.size()*8));
            auto decoded=AnnotationLiteral::parse_string_content(Kind::String8,literal,work.remaining());
            idl_check(budget_.charge(1,1,sizeof(BuiltinTextDetails)));
            text.set_unit(std::get<std::string>(decoded));
        }

        void attach_verbatim(BuiltinTextBuilder& text,const AnnotationLexicalValues& args) {
            const auto decode=[&](const std::string& literal){
                if(literal.size()>(std::numeric_limits<std::size_t>::max)()/8)
                    throw IdlParseFailure{Status::LimitExceeded};
                idl_check(budget_.charge(literal.size(),1,literal.size()*8));
                ParserSemanticWork work(budget_);
                return std::get<std::string>(AnnotationLiteral::parse_string_content(Kind::String8,literal,work.remaining()));
            };
            const auto language=args.find("language"),where=args.find("placement");
            text.add_verbatim(decode(args.at("text")),language==args.end()?"*":decode(language->second),
                where==args.end()?VerbatimPlacement::BeforeDeclaration:placement(where->second));
        }

        DeclarationMetadata::Ref declaration_metadata(const ScopedTypeModel& model) {
            if(custom_.empty() && builtins_.empty() && !usage_present_)return {};
            const auto& arena=model.arena_ref();
            AnnotationAttachmentBuilder attachments(arena,{limits_.syntax_items,limits_.syntax_items,
                limits_.max_session_bytes});
            for(const auto& item:custom_){
                const auto schema=model.annotation_node(item.application.annotation);
                idl_require(schema.has_value());
                const auto& spec=std::get<AnnotationSpec>(arena->at(*schema));
                // IDL 4.2와 XTypes 1.3에서 공통으로 허용되는 bare subset만 발행한다.
                // 생략 정책이 다른 형태, lexical provenance 및 다른 site는 후속 계약이다.
                if(!item.application.positional && item.application.named.empty() &&
                   (spec.parameters.size()>1 || (!spec.parameters.empty() && !spec.parameters[0].default_value)))
                    throw IdlParseFailure{Status::Unsupported};
                // named 생략도 두 표준의 공통 영역으로 제한한다. 암시 기본값을 임의로 합성하지 않는다.
                if(!item.application.named.empty()){
                    for(std::size_t i=0;i<spec.parameters.size();++i){
                        idl_check(budget_.charge(1,0,0));
                        if(spec.parameters[i].default_value)continue;
                        bool supplied=false;
                        for(const auto& arg:item.application.named){
                            idl_check(budget_.charge(1,0,0));
                            if(arg.index==i){supplied=true;break;}
                        }
                        if(!supplied)throw IdlParseFailure{Status::Unsupported};
                    }
                }
                const auto n=arena->size();
                if(n>((std::numeric_limits<std::size_t>::max)()-32)/4)throw IdlParseFailure{Status::LimitExceeded};
                const auto unit_work=4*n+32;
                const auto count=spec.parameters.size();
                constexpr auto max=(std::numeric_limits<std::size_t>::max)();
                constexpr auto unit_bytes=4*sizeof(AnnotationValue)+sizeof(NodeId)+sizeof(const AnnotationValue*);
                constexpr auto base_bytes=sizeof(AnnotationDeclaration)+2*sizeof(AppliedAnnotation);
                if(count>limits_.syntax_items || count>(max-base_bytes)/unit_bytes ||
                   count>max/16 || count>max/unit_work)throw IdlParseFailure{Status::LimitExceeded};
                // 선언 default와 explicit 가변 값의 논리 저장량을 모두 사전 예약한다.
                std::size_t value_bytes=16*count;
                const auto add_value=[&](const AnnotationValue& value){
                    const auto cost=value_cost(value);
                    if(cost>max-value_bytes)throw IdlParseFailure{Status::LimitExceeded};
                    value_bytes+=cost;
                };
                for(const auto& parameter:spec.parameters)if(parameter.default_value)add_value(*parameter.default_value);
                if(item.application.positional)add_value(*item.application.positional);
                for(const auto& arg:item.application.named)add_value(arg.value);
                auto work=unit_work*(std::max)(count,std::size_t{1});
                // enum implicit/explicit 기본값 검증 및 application의 literal 탐색 비용을 별도 계상한다.
                for(const auto& parameter:spec.parameters){
                    ParserSemanticWork alias_work(budget_);
                    const auto id=resolve_alias_node(parameter.type,[&](NodeId aliasNode)->const TypeSpec&{
                        return arena->at(aliasNode);
                    },alias_work.remaining());
                    if(const auto* e=std::get_if<EnumSpec>(&arena->at(id))){
                        if(e->literals.size()>(max-work)/4)throw IdlParseFailure{Status::LimitExceeded};
                        work+=4*e->literals.size();
                    }
                }
                idl_check(budget_.charge(work,1+count,base_bytes+count*unit_bytes));
                if(value_bytes>max/8)throw IdlParseFailure{Status::LimitExceeded};
                idl_check(budget_.charge(value_bytes*8,0,value_bytes*8));
                auto declaration=std::make_shared<const AnnotationDeclaration>(arena,*schema,
                    AnnotationLimits{count,value_bytes,work});
                const auto site=item.site;
                // lexical 후보는 기존 descriptor에서 재평가한 indexed 값이 모두 일치할 때만 발행한다.
                // 생략 정책은 위에서 공통 영역을 이미 확인했다.
                if(item.application.lexical_complete){
                    const auto& entries=item.application.lexical;
                    std::size_t lexical_bytes=0;
                    for(const auto& arg:entries){
                        const auto bytes=arg.first.size()+arg.second.size()+sizeof(AnnotationLexicalValues::value_type);
                        if(bytes>max-lexical_bytes)throw IdlParseFailure{Status::LimitExceeded};
                        lexical_bytes+=bytes;
                    }
                    if(item.application.binary128_replay_work>max-work)
                        throw IdlParseFailure{Status::LimitExceeded};
                    const auto replay_work=work+item.application.binary128_replay_work;
                    if(replay_work>max/3 || lexical_bytes>max/3)throw IdlParseFailure{Status::LimitExceeded};
                    idl_check(budget_.charge(replay_work*3,entries.size(),lexical_bytes*3));
                    std::optional<ResolvedLexicalAnnotation> verified;
                    try{
                        AnnotationStringDescriptor lexical(declaration);
                        for(const auto& arg:entries)lexical.set_value(arg.first,arg.second);
                        const auto explicit_values=lexical.resolve_arguments(replay_work);
                        bool matches=explicit_values.size()==(item.application.positional?1:item.application.named.size());
                        for(const auto& actual:explicit_values){
                            const AnnotationValue* expected=nullptr;
                            if(item.application.positional && actual.index==0)expected=&*item.application.positional;
                            else for(const auto& arg:item.application.named){
                                idl_check(budget_.charge(1,0,0));
                                if(arg.index==actual.index){expected=&arg.value;break;}
                            }
                            if(!expected || actual.value!=*expected)matches=false;
                        }
                        if(matches)verified.emplace(lexical.resolve_application(replay_work));
                    }catch(const std::length_error&){
                        // 재평가만 실패하면 이미 검증한 typed 값으로 진행한다.
                        // 실제 parser budget과 attachment 발행 오류는 이 fallback 바깥에서 전파한다.
                    }catch(const UnsupportedAnnotationLiteral&){
                        // descriptor가 표현하지 못하는 source form은 검증된 typed 값만 보존한다.
                    }catch(const std::invalid_argument&){
                        // descriptor 문법과 source 문법이 다를 수 있으므로 원문 provenance만 생략한다.
                    }
                    if(verified){
                        attachments.add_lexical(site,*verified,item.application.order);
                        continue;
                    }
                }
                if(item.application.positional)
                    attachments.add_custom_positional(site,std::move(declaration),*item.application.positional,
                        AnnotationOmissionPolicy::Idl42,item.application.order);
                else if(!item.application.named.empty())
                    attachments.add_custom(site,std::move(declaration),item.application.named,AnnotationOmissionPolicy::Idl42,item.application.order);
                else attachments.add_custom_bare(site,std::move(declaration),AnnotationOmissionPolicy::Idl42,item.application.order);
            }
            DeclarationMetadataParts parts;
            if(usage_present_){
                ParserSemanticWork scan(budget_);
                idl_check(budget_.charge(1,1,sizeof(TypeUsage)));
                parts.usage=build_scoped_type_usage_with_budget(model,
                    {limits_.syntax_items,limits_.max_session_bytes},scan.remaining());
            }
            if(!custom_.empty())parts.custom=attachments.freeze();
            if(!builtins_.empty()){
                BuiltinSiteBuilder builtin(arena,{limits_.syntax_items,limits_.syntax_items,limits_.max_session_bytes});
                ParserSemanticWork work(budget_);
                MemberDefaultBuilder defaults(arena,{limits_.syntax_items,limits_.max_session_bytes,work.remaining()});
                std::map<AnnotationSite,NumericRange> constraints;
                std::map<AnnotationSite,BuiltinTextBuilder> texts;
                bool have_defaults=false;
                for(const auto& item:builtins_){
                    idl_check(budget_.charge(2,1,sizeof(BuiltinOccurrence)+item.occurrence.name.size()));
                    // DDS-XTypes 1.3 §7.3.1.2.1.11 정책은 enum의 semantic sidecar에 보존한다.
                    // 적용의 source order와 explicit spelling은 기존 occurrence 경로가 소유한다.
                    if(item.occurrence.enum_names.present()){
                        idl_check(budget_.charge(1,1,sizeof(NodeId)+sizeof(AnnotationSetting<bool>)));
                        builtin.add_enum_setting(item.site.node,item.occurrence.enum_names);
                    }
                    if(item.occurrence.name=="unit" || item.occurrence.name=="verbatim"){
                        idl_check(budget_.charge(1,1,sizeof(BuiltinTextBuilder)+sizeof(AnnotationSite)));
                        auto& text=texts.try_emplace(item.site,TextAnnotationLimits{
                            limits_.syntax_items,limits_.max_session_bytes}).first->second;
                        if(item.occurrence.name=="unit")attach_unit(*arena,text,item);
                        else attach_verbatim(text,*item.occurrence.arguments);
                    }
                    std::optional<AnnotationLexicalValues> lexical;
                    if(item.occurrence.arguments){
                        for(const auto& arg:*item.occurrence.arguments)
                            idl_check(budget_.charge(1,1,sizeof(AnnotationLexicalValues::value_type)+arg.first.size()+arg.second.size()));
                        lexical=*item.occurrence.arguments;
                    }else if(value_annotation(item.occurrence.name)){
                        const auto site=item.site;
                        const auto name=item.occurrence.name;
                        const auto target=annotation_target(*arena,item);
                        const auto kind=binding_kind(arena->at(target));
                        switch(item.occurrence.literal_kind){
                        case IdlTokenKind::Number:
                            if(!is_primitive(kind) || kind==Kind::Char8 || kind==Kind::Char16 || kind==Kind::Boolean)
                                throw IdlParseFailure{Status::Unsupported};
                            break;
                        case IdlTokenKind::StringLiteral:
                            idl_require(kind==(item.occurrence.wide?Kind::String16:Kind::String8));break;
                        case IdlTokenKind::CharacterLiteral:
                            idl_require(kind==(item.occurrence.wide?Kind::Char16:Kind::Char8));break;
                        case IdlTokenKind::Identifier:
                            if(kind!=Kind::Boolean && kind!=Kind::Enum)throw IdlParseFailure{Status::Unsupported};
                            break;
                        default:throw IdlParseFailure{Status::Malformed};
                        }
                        idl_check(budget_.charge(1,1,sizeof(AnnotationLexicalValues)+sizeof(AnnotationValue)));
                        lexical.emplace();
                        const auto read=[&](const char* key,const std::string& value){
                            idl_check(budget_.charge(1,1,sizeof(AnnotationLexicalValues::value_type)+5+value.size()));
                            if(!item.occurrence.evaluated)lexical->emplace(key,value);
                            if(item.occurrence.evaluated && kind!=Kind::Boolean){
                                const auto width=integer_expression_width(kind);
                                const auto integer=IntegerExpression(value,width,work.remaining(),&budget_,limits_.syntax_depth)
                                    .evaluate([](std::string_view)->IntegerValue{throw IdlParseFailure{Status::Malformed};});
                                validate_integer_constant(kind,integer);
                                if(kind==Kind::Int8 || kind==Kind::Int16 || kind==Kind::Int32 || kind==Kind::Int64)
                                    return AnnotationValue{IntegerExpression::narrow<std::int64_t>(integer)};
                                return AnnotationValue{integer.magnitude};
                            }
                            return AnnotationLiteral::parse(*arena,target,value,work.remaining());
                        };
                        idl_require(item.occurrence.explicit_value.has_value());
                        const auto& value=*item.occurrence.explicit_value;
                        if(name=="default"){
                            AnnotationValue parsed;
                            if(item.occurrence.enum_default){
                                // 값이 같더라도 다른 ENUM의 literal은 기본값이 될 수 없다.
                                const auto& source=*item.occurrence.enum_default;
                                idl_require(kind==Kind::Enum && source.declaration==target);
                                parsed=source.value;
                                const auto& enum_name=std::get<EnumSpec>(arena->at(target)).name;
                                const auto name_end=enum_name.rfind("::");
                                auto spelling=std::string_view(value);
                                if(spelling.substr(0,2)=="::")spelling.remove_prefix(2);
                                const auto spelling_end=spelling.rfind("::");
                                // 상대 경로가 descriptor 범위와 일치할 때만 원문 값으로 보존한다.
                                if(spelling_end==std::string_view::npos ||
                                   (name_end!=std::string::npos &&
                                    spelling.substr(0,spelling_end)==std::string_view(enum_name).substr(0,name_end))){
                                    idl_check(budget_.charge(1,1,sizeof(AnnotationLexicalValues::value_type)+5+value.size()));
                                    lexical->emplace("value",value);
                                }else lexical.reset();
                            }else parsed=read("value",value);
                            if(site.kind==AnnotationSiteKind::Type)
                                defaults.add_alias_with_budget(site.node,parsed,work.remaining());
                            else defaults.add_with_budget({site.node,site.index},parsed,work.remaining());
                            have_defaults=true;
                        }else{
                            idl_check(budget_.charge(1,1,sizeof(NumericRange)+sizeof(AnnotationSite)));
                            auto& range=constraints[site];
                            if(name=="range"){
                                idl_require(!range.min && !range.max && item.occurrence.range_max.has_value());
                                range.min=read("min",value);
                                range.max=read("max",*item.occurrence.range_max);
                            }else{
                                auto& bound=name=="min"?range.min:range.max;
                                idl_require(!bound);
                                bound=read("value",value);
                            }
                        }
                        if(item.occurrence.evaluated)lexical.reset();
                    }else if(item.occurrence.bare)lexical.emplace();
                    else if(item.occurrence.explicit_value){
                        const auto& value=*item.occurrence.explicit_value;
                        idl_check(budget_.charge(1,0,sizeof(AnnotationLexicalValues::value_type)+5+value.size()));
                        lexical.emplace().emplace("value",value);
                    }
                    builtin.add_occurrence(item.site,std::make_shared<const BuiltinOccurrence>(
                        std::string(item.occurrence.name),std::move(lexical),item.occurrence.order));
                }
                if(have_defaults)parts.defaults=defaults.freeze();
                if(!constraints.empty()){
                    NumericRangeBuilder ranges(arena,limits_.syntax_items,work.remaining());
                    for(const auto& entry:constraints){
                        const auto site=entry.first;
                        if(site.kind==AnnotationSiteKind::Type)
                            ranges.add_alias_with_budget(site.node,entry.second,work.remaining());
                        else ranges.add_member_with_budget({site.node,site.index},entry.second,work.remaining());
                    }
                    parts.ranges=ranges.freeze_with_budget(work.remaining());
                }
                for(const auto& entry:texts)builtin.add_text(entry.first,entry.second.freeze());
                parts.builtin=builtin.freeze();
            }
            // Default/range intersections and annotation order share the parser counter.
            ParserSemanticWork consistency(budget_);
            return std::make_shared<const DeclarationMetadata>(arena,std::move(parts),consistency.remaining(),
                DeclarationMetadata::CumulativeBudgetTag{});
        }

        AggregateAnnotations aggregate_annotations(EnumSourceAnnotations& enumerated,
                AnnotationSetting<bool>& default_nested,bool first,
                std::vector<CustomApplication>& custom,std::vector<SourceBuiltin>& builtin,SourceUsageSettings& usage) {
            AggregateAnnotations out;
            while(first || accept("@")){
                first=false;
                const bool absolute=accept("::");
                const auto kind=name();
                if(absolute || token_.lexeme=="::"){
                    parse_custom(scoped_identifier(kind,absolute),custom);
                    continue;
                }
                const auto order=tokens_;
                const bool bare=token_.lexeme!="(";
                std::optional<std::string_view> descriptor_value;
                if(kind=="topic" || kind=="data_representation" || kind=="verbatim"){
                    record_parameters(builtin,kind,order,usage);continue;
                }
                if(value_annotation(kind)){record_value(builtin,kind,order);continue;}
                if(kind=="unit")descriptor_value=unit_argument();
                else if(kind=="final" || kind=="appendable" || kind=="mutable" || kind=="extensibility"){
                    idl_require(!out.extensibility);
                    if(kind=="extensibility"){
                        expect("(");
                        builtin_value_prefix();
                        const auto value=name();
                        out.extensibility=extensibility(value);
                        expect(")");
                        // lowercase legacy 별칭은 descriptor enum의 정확한 literal이 아니다.
                        if(value=="FINAL" || value=="APPENDABLE" || value=="MUTABLE")descriptor_value=value;
                    }else{
                        // 인자가 없는 marker는 bare와 빈 괄호를 같은 적용으로 보존한다.
                        if(accept("("))expect(")");
                        out.extensibility=extensibility(kind);
                        record_builtin(builtin,kind,order,true);
                        continue;
                    }
                }else if(kind=="autoid"){
                    idl_require(!out.autoid.present());
                    if(!accept("("))out.autoid=AnnotationSetting<AutoId>::bare();
                    else{
                        builtin_value_prefix();
                        const auto value=name();
                        idl_require(value=="HASH" || value=="SEQUENTIAL");
                        descriptor_value=value;
                        out.autoid=AnnotationSetting<AutoId>::explicit_value(value=="HASH"?AutoId::Hash:AutoId::Sequential);
                        expect(")");
                    }
                }else if(kind=="nested"){
                    idl_require(!out.nested.present());
                    out.nested=boolean_annotation(&descriptor_value);
                }else if(kind=="default_nested"){
                    idl_require(!default_nested.present());
                    default_nested=boolean_annotation();
                    continue;
                }else if(kind=="ignore_literal_names"){
                    idl_require(!enumerated.ignore_literal_names.present());
                    enumerated.ignore_literal_names=boolean_annotation(&descriptor_value);
                    record_builtin(builtin,kind,order,bare,descriptor_value,enumerated.ignore_literal_names);
                    continue;
                }else if(kind=="bit_bound"){
                    idl_require(!enumerated.bit_bound);expect("(");
                    const auto value=integer_expression(Kind::UInt32,")",true,nullptr,&descriptor_value);
                    idl_require(value.magnitude!=0);
                    enumerated.bit_bound=static_cast<std::uint32_t>(value.magnitude);
                }
                else {parse_custom(scoped_identifier(kind),custom);continue;}
                record_builtin(builtin,kind,order,bare,descriptor_value);
            }
            return out;
        }

        // 단일 positional ID는 기존 literal 오류 분류와 spelling을 유지한다.
        // named/복합 식은 기존 scoped UInt32 evaluator에 전달하고 member ID 범위는 선언 resolver가 검사한다.
        std::uint32_t member_id_argument(std::optional<std::string_view>& descriptor_value) {
            expect("(");
            if(token_.kind==IdlTokenKind::Number){
                auto probe=lexer_;
                IdlToken following;
                idl_check(probe.next(budget_,following));
                if(following.lexeme==")"){
                    descriptor_value=token_.lexeme;
                    const auto value=unsigned_literal();
                    expect(")");
                    if(value>(std::numeric_limits<std::uint32_t>::max)())throw IdlParseFailure{Status::LimitExceeded};
                    return static_cast<std::uint32_t>(value);
                }
            }
            return static_cast<std::uint32_t>(integer_expression(Kind::UInt32,")",true,nullptr,&descriptor_value).magnitude);
        }

        StructMemberDeclaration member_annotations(std::vector<CustomApplication>* custom=nullptr,
                                                   std::vector<SourceBuiltin>* builtin=nullptr) {
            StructMemberDeclaration out{};
            while(accept("@")){
                const bool absolute=accept("::");
                const auto kind=name();
                if(absolute || token_.lexeme=="::"){
                    if(!custom)throw IdlParseFailure{Status::Unsupported};
                    parse_custom(scoped_identifier(kind,absolute),*custom);
                    continue;
                }
                const auto order=tokens_;
                const bool bare=token_.lexeme!="(";
                std::optional<std::string_view> descriptor_value;
                if(kind=="verbatim"){
                    if(!builtin)throw IdlParseFailure{Status::Unsupported};
                    SourceUsageSettings unused;
                    record_parameters(*builtin,kind,order,unused);continue;
                }
                if(value_annotation(kind)){
                    if(!builtin)throw IdlParseFailure{Status::Unsupported};
                    record_value(*builtin,kind,order);continue;
                }
                if(kind=="unit")descriptor_value=unit_argument();
                else if(kind=="id"){
                    idl_require(!out.id);
                    out.id=member_id_argument(descriptor_value);
                }else if(kind=="try_construct"){
                    idl_require(!out.try_construct.present());
                    if(!accept("("))out.try_construct=AnnotationSetting<TryConstruct>::bare();
                    else{
                        builtin_value_prefix();
                        const auto value=name();
                        idl_require(value=="DISCARD" || value=="USE_DEFAULT" || value=="TRIM");
                        descriptor_value=value;
                        out.try_construct=AnnotationSetting<TryConstruct>::explicit_value(value=="DISCARD"?
                            TryConstruct::Discard:value=="USE_DEFAULT"?TryConstruct::UseDefault:TryConstruct::Trim);
                        expect(")");
                    }
                }else if(kind=="hashid"){
                    idl_require(!out.hashid.present());
                    if(!accept("("))out.hashid=AnnotationSetting<std::string>::bare();
                    else{
                        builtin_value_prefix();
                        const auto spelling=token_.lexeme;
                        // 기존 IDL/descriptor decoder로 escape를 판정한 값만 hash seed로 전달한다.
                        auto value=string_constant(StringSpec{Kind::String8,0});
                        expect(")");
                        descriptor_value=spelling.substr(1,spelling.size()-2);
                        out.hashid=AnnotationSetting<std::string>::explicit_value(std::get<std::string>(std::move(value)));
                    }
                }else{
                    auto* flag=kind=="key"?&out.key:kind=="optional"?&out.optional:
                        kind=="must_understand"?&out.must_understand:kind=="external"?&out.external:
                        kind=="non_serialized"?&out.non_serialized:nullptr;
                    if(!flag){
                        if(!custom)throw IdlParseFailure{Status::Unsupported};
                        parse_custom(scoped_identifier(kind),*custom);
                        continue;
                    }else{
                        idl_require(!flag->present());*flag=boolean_annotation(&descriptor_value);
                    }
                }
                if(builtin)record_builtin(*builtin,kind,order,bare,descriptor_value);
            }
            return out;
        }

        void publish_root(const SourceTypeRef& root) {
            if(roots_.size()>=limits_.type_count)throw IdlParseFailure{Status::LimitExceeded};
            roots_.push_back(root);
        }
        bool forward_declaration(std::string_view token,ScopeSymbolKind kind,const SourceTypeRef& owner,
                                 const AggregateAnnotations& annotations) {
            if(!accept(";"))return false;
            if(annotations.extensibility || annotations.autoid.present() || annotations.nested.present())
                throw IdlParseFailure{Status::Unsupported};
            builder_.forward(token,kind,owner);
            return true;
        }
        // Keep lexical spellings only for aggregates that actually use escapes.
        // The resolver still sees canonical names for IDs, hashes and descriptors.
        template<class Declarations>
        void remember_spelling(SourceDefinitionOptions& options,const Declarations& prior,std::string_view token) {
            auto& tokens=options.member_tokens;
            if(tokens.empty() && token.front()!='_')return;
            const auto append=[&](std::string_view spelling){
                idl_check(budget_.charge(spelling.size()+1,1,sizeof(std::string)+spelling.size()+1));
                tokens.emplace_back(spelling);
            };
            if(tokens.empty())for(const auto& member:prior)append(member.name);
            append(token);
        }
        std::optional<SourceTypeRef> structure(const AggregateAnnotations& annotations,SourceDefinitionOptions& definition) {
            const auto token=name();
            idl_check(budget_.charge(token.size()+1,1,token.size()+sizeof(SourceTypeRef)));
            const auto owner=builder_.reserve_aggregate(token,ScopeSymbolKind::Structure);
            if(forward_declaration(token,ScopeSymbolKind::Structure,owner,annotations))return std::nullopt;
            std::optional<SourceTypeRef> base;
            if(accept(":"))base=parse_type();
            expect("{");
            const auto scope=builder_.begin_aggregate(token,ScopeSymbolKind::Structure,owner);
            std::vector<StructMemberDeclaration> members;
            std::vector<SourceTypeRef> member_types;
            while(!accept("}")){
                std::vector<CustomApplication> custom;
                std::vector<SourceBuiltin> builtin;
                const auto settings=member_annotations(&custom,&builtin);
                const auto declared=parse_type();
                do{
                    const auto member_token=name();
                    const auto type=declarator_array(declared);
                    idl_check(budget_.charge(member_token.size()+1,1,member_token.size()+
                        sizeof(StructMemberDeclaration)+sizeof(SourceTypeRef)));
                    builder_.declare_member(owner,member_token);
                    remember_spelling(definition,members,member_token);
                    auto member=settings;
                    member.name=idl_identifier(member_token);member.type=builder_.local_id(type);
                    queue_custom({builder_.local_id(owner),AnnotationSiteKind::StructMember,members.size()},custom);
                    queue_builtin({builder_.local_id(owner),AnnotationSiteKind::StructMember,members.size()},builtin);
                    members.push_back(std::move(member));member_types.push_back(type);
                }while(accept(","));
                expect(";");
            }
            expect(";");
            // 기존 IDL 선행 멤버 ID와 유효 base의 metadata를 resolver에서 재사용한다.
            define_scoped_struct(builder_,owner,base,members,member_types,annotations,default_ext_,budget_.remaining().steps,definition);
            builder_.leave(scope);
            return owner;
        }

        NodeId resolved_type(const SourceTypeRef& type) {
            return resolved_type_id(builder_.local_id(type));
        }
        // annotation parameter는 이미 builder 내부 NodeId를 갖는다.
        NodeId resolved_type_id(NodeId id) {
            for(;;){
                idl_check(budget_.charge(1,0,0));
                const auto& spec=builder_.defined_at(id);
                if(const auto* alias=std::get_if<AliasSpec>(&spec)){id=alias->base;continue;}
                return id;
            }
        }

        // enum의 값이 같아도 선언 identity가 다른 literal은 사용할 수 없다.
        std::int64_t enum_constant(NodeId enumeration) {
            const bool absolute=accept("::");
            const auto spelling=scoped_identifier(name(),absolute);
            ParserSemanticWork work(budget_);
            const auto literal=builder_.resolve_enumerator(spelling,work.remaining());
            idl_require(builder_.local_id(literal.enumeration)==enumeration);
            return builder_.enumerator_at(literal).value;
        }
        DiscriminatorValue case_value(Kind kind,NodeId discriminator) {
            if(kind==Kind::Enum)return enum_constant(discriminator);
            if(kind==Kind::Boolean)return std::uint64_t{boolean_constant_value()};
            if(kind==Kind::Char8 || kind==Kind::Char16)
                return std::get<std::uint64_t>(character_constant(kind));
            // Leave ':' for the common case/default loop. Preserve the discriminator width.
            const auto literal=integer_expression(kind,":",false,nullptr,nullptr,true);
            const auto value=literal.magnitude;
            if(!literal.negative)return value;
            constexpr auto lo=(std::numeric_limits<std::int64_t>::min)();
            constexpr auto magnitude=std::uint64_t{1}<<63;
            if(value>magnitude)throw IdlParseFailure{Status::LimitExceeded};
            return value==magnitude?lo:-static_cast<std::int64_t>(value);
        }

        std::optional<SourceTypeRef> union_type(const AggregateAnnotations& annotations,SourceDefinitionOptions& definition) {
            const auto token=name();
            idl_check(budget_.charge(token.size()+1,1,token.size()+sizeof(SourceTypeRef)));
            const auto owner=builder_.reserve_aggregate(token,ScopeSymbolKind::Union);
            if(forward_declaration(token,ScopeSymbolKind::Union,owner,annotations))return std::nullopt;
            expect("switch");expect("(");
            // discriminator는 branch와 별도의 site다. 기존 builtin lowering 계약도 그대로 사용한다.
            std::vector<CustomApplication> discriminator_custom;
            std::vector<SourceBuiltin> discriminator_builtin;
            const auto settings=member_annotations(&discriminator_custom,&discriminator_builtin);
            if(settings.id || settings.hashid.present() || settings.optional.present() ||
               settings.must_understand.present() || settings.external.present() || settings.non_serialized.present())
                throw IdlParseFailure{Status::Unsupported};
            const DiscriminatorAnnotations disc{settings.key,settings.try_construct};
            const auto discriminator=parse_type();
            const auto disc_node=resolved_type(discriminator);
            const auto kind=binding_kind(builder_.defined_at(disc_node));
            if(kind!=Kind::Enum)(void)DiscriminatorDomain::primitive(kind);
            expect(")");expect("{");
            const auto scope=builder_.begin_aggregate(token,ScopeSymbolKind::Union,owner);
            queue_custom({builder_.local_id(owner),AnnotationSiteKind::Discriminator,0},discriminator_custom);
            queue_builtin({builder_.local_id(owner),AnnotationSiteKind::Discriminator,0},discriminator_builtin);
            std::vector<UnionBranchDeclaration> branches;
            std::vector<SourceTypeRef> branch_types;
            while(!accept("}")){
                UnionCaseLabels cases;
                while(token_.lexeme=="case" || token_.lexeme=="default"){
                    if(accept("case")){
                        idl_check(budget_.charge(1,1,sizeof(DiscriminatorValue)));
                        cases.labels.push_back(case_value(kind,disc_node));
                    }else{
                        expect("default");idl_require(!cases.is_default);cases.is_default=true;
                    }
                    expect(":");
                }
                idl_require(cases.is_default || !cases.labels.empty());
                std::vector<CustomApplication> custom;
                std::vector<SourceBuiltin> builtin;
                const auto branchSettings=member_annotations(&custom,&builtin);
                if(branchSettings.key.present() || branchSettings.optional.present() || branchSettings.must_understand.present() ||
                   branchSettings.non_serialized.present())throw IdlParseFailure{Status::Unsupported};
                auto type=parse_type();
                const auto member_token=name();
                type=declarator_array(type);expect(";");
                idl_check(budget_.charge(member_token.size()+1,1,member_token.size()+
                    sizeof(UnionBranchDeclaration)+sizeof(SourceTypeRef)));
                builder_.declare_member(owner,member_token);
                remember_spelling(definition,branches,member_token);
                // label 개수가 아니라 실제 선언 branch 순서로 site를 결속한다.
                queue_custom({builder_.local_id(owner),AnnotationSiteKind::UnionBranch,branches.size()},custom);
                queue_builtin({builder_.local_id(owner),AnnotationSiteKind::UnionBranch,branches.size()},builtin);
                branches.push_back({idl_identifier(member_token),builder_.local_id(type),std::move(cases),
                    branchSettings.id,branchSettings.hashid,branchSettings.external,branchSettings.try_construct});
                branch_types.push_back(type);
            }
            expect(";");
            define_scoped_union(builder_,owner,UnionIdPolicy::SeparateDiscriminator,discriminator,std::nullopt,
                branches,branch_types,annotations,disc,default_ext_,budget_.remaining().steps,definition);
            builder_.leave(scope);
            return owner;
        }

        std::optional<SourceTypeRef> annotation_type() {
            const auto token=name();
            expect("{");
            std::vector<AnnotationParameter> params;
            std::vector<SourceTypeRef> dependencies;
            // parameter의 local index와 custom occurrence를 실제 annotation node에 결속한다.
            std::vector<std::pair<std::size_t,std::vector<CustomApplication>>> parameter_custom;
            while(!accept("}")){
                auto custom=edge_annotations();
                if(!custom.empty()){
                    idl_check(budget_.charge(1,1,sizeof(decltype(parameter_custom)::value_type)));
                    parameter_custom.emplace_back(params.size(),std::move(custom));
                }
                const auto type=parse_type();
                const auto parameter_id=resolved_type(type);
                const auto& parameter_type=builder_.defined_at(parameter_id);
                const auto kind=binding_kind(parameter_type);
                const bool signed_integer=kind==Kind::Int8 || kind==Kind::Int16 || kind==Kind::Int32 || kind==Kind::Int64;
                const bool unsigned_integer=kind==Kind::Byte || kind==Kind::UInt8 || kind==Kind::UInt16 ||
                                            kind==Kind::UInt32 || kind==Kind::UInt64;
                if(!signed_integer && !unsigned_integer && kind!=Kind::Boolean &&
                   kind!=Kind::String8 && kind!=Kind::String16 && kind!=Kind::Enum &&
                   !floating_kind(kind) &&
                   kind!=Kind::Char8 && kind!=Kind::Char16)throw IdlParseFailure{Status::Unsupported};
                const auto parameter=name();
                std::optional<AnnotationValue> value;
                if(accept("default")){
                    if(kind==Kind::Enum){
                        value.emplace(enum_constant(parameter_id));expect(";");
                    }else if(const auto* str=std::get_if<StringSpec>(&parameter_type)){
                        value.emplace(string_constant(*str));expect(";");
                    }else if(kind==Kind::Boolean){
                        const bool enabled=boolean_constant_value();
                        value.emplace(enabled);
                        expect(";");
                    }else if(floating_kind(kind)){
                        value.emplace(floating_constant(kind));expect(";");
                    }else if(kind==Kind::Char8 || kind==Kind::Char16){
                        value.emplace(character_constant(kind));expect(";");
                    }else{
                        const auto literal=integer_expression(kind,";");
                        if(signed_integer)value.emplace(IntegerExpression::narrow<std::int64_t>(literal));
                        else value.emplace(literal.magnitude);
                    }
                }else expect(";");
                idl_check(budget_.charge(parameter.size()+1,1,parameter.size()+
                    sizeof(AnnotationParameter)+sizeof(SourceTypeRef)));
                if(value)charge_value_copy(*value);
                params.emplace_back(idl_identifier(parameter),builder_.local_id(type),value);
                dependencies.push_back(type);
            }
            expect(";");
            idl_check(budget_.charge(token.size()+1,1,token.size()+sizeof(AnnotationSpec)));
            const auto definition=builder_.declare_annotation_definition(token);
            const auto& ref=definition.annotation();
            if(definition.ordinal()!=0){
                // annotation 자체가 붙은 parameter의 재정의 동등성 계약은 아직 확정되지 않았다.
                // 양쪽 어느 한쪽에 occurrence가 있으면 무시하거나 합치지 않고 거부한다.
                if(!parameter_custom.empty())throw IdlParseFailure{Status::Unsupported};
                const auto node=builder_.annotation_node_id(ref);
                for(const auto& item:custom_){
                    idl_check(budget_.charge(1,0,0));
                    if(item.site.node==node && item.site.kind==AnnotationSiteKind::AnnotationParameter)
                        throw IdlParseFailure{Status::Unsupported};
                }
                // 동일 lexical symbol의 재정의는 canonical schema와 비교만 하고 root/node를 중복 생성하지 않는다.
                ParserSemanticWork work(budget_);
                idl_require(ScopedAnnotationDeclarationBuilder::consistent_parameters(
                    builder_.annotation_spec(ref).parameters,params,
                    [&](NodeId id)->const TypeSpec&{return builder_.defined_at(id);},work.remaining()));
                return std::nullopt;
            }
            if(roots_.size()>=limits_.type_count)throw IdlParseFailure{Status::LimitExceeded};
            const auto node=builder_.reserve_node();
            // 기존 annotation symbol과 검증된 선언 노드를 하나의 source arena에 결속한다.
            builder_.define_annotation_node(ref,node,AnnotationSpec{
                source_model_name(builder_.qualified_annotation_name(ref)),std::move(params)},dependencies);
            for(const auto& entry:parameter_custom)
                queue_custom({builder_.local_id(node),AnnotationSiteKind::AnnotationParameter,entry.first},entry.second);
            return node;
        }

        // DDS-XTypes 1.3 §7.2.2.4.1 및 기존 native enumerated 정책의 두 값만 허용한다.
        static Extensibility enumerated_extensibility(std::optional<AggregateExt> ext) {
            if(!ext || *ext==AggregateExt::Appendable)return Extensibility::Appendable;
            if(*ext==AggregateExt::Final)return Extensibility::Final;
            throw IdlParseFailure{Status::Malformed};
        }

        SourceTypeRef enumeration(std::uint32_t bound,Extensibility ext,const SourceDefinitionOptions& definition) {
            const auto token=name();expect("{");
            // literal site가 가리킬 실제 enum NodeId를 선예약한다.
            const auto owner=builder_.reserve_node();
            std::vector<EnumLiteralDeclaration> declarations;
            std::vector<std::string_view> source_names;
            do{
                EnumLiteralDeclaration declaration;
                std::vector<CustomApplication> custom;
                std::vector<SourceBuiltin> builtin;
                while(accept("@")){
                    const bool absolute=accept("::");
                    const auto annotation=name();
                    if(absolute || token_.lexeme=="::"){
                        parse_custom(scoped_identifier(annotation,absolute),custom);
                        continue;
                    }
                    const auto order=tokens_;
                    const bool bare=token_.lexeme!="(";
                    std::optional<std::string_view> descriptor_value;
                    if(annotation=="default_literal"){
                        idl_require(!declaration.default_literal);
                        if(accept("("))expect(")");
                        declaration.default_literal=true;
                    }else if(annotation=="value"){
                        idl_require(!declaration.value);
                        expect("(");
                        const auto value=integer_expression(Kind::Int32,")",true,nullptr,&descriptor_value);
                        const auto magnitude=static_cast<std::int64_t>(value.magnitude);
                        declaration.value=value.negative?-magnitude:magnitude;
                    }else {parse_custom(scoped_identifier(annotation),custom);continue;}
                    record_builtin(builtin,annotation,order,bare || annotation=="default_literal",descriptor_value);
                }
                const auto literal=name();
                idl_check(budget_.charge(literal.size()+1,1,literal.size()+sizeof(EnumLiteralDeclaration)+sizeof(std::string_view)));
                // native enum resolver가 명시값 이후 진행, 중복 및 기본 literal 의미를 검증한다.
                declaration.name=idl_identifier(literal);
                // 원본 선언 순서를 site index로 사용하며 값/이름의 wire 정렬을 사용하지 않는다.
                queue_custom({builder_.local_id(owner),AnnotationSiteKind::EnumLiteral,declarations.size()},custom);
                queue_builtin({builder_.local_id(owner),AnnotationSiteKind::EnumLiteral,declarations.size()},builtin);
                declarations.push_back(std::move(declaration));
                source_names.push_back(literal);
            }while(accept(","));
            expect("}");expect(";");
            idl_check(budget_.charge(token.size()+1,1,token.size()+sizeof(TypeSpec)));
            auto spec=resolve_enum(builder_.type_name_in_current_scope(token),declarations,bound,ext);
            builder_.define_enumeration(token,owner,std::move(spec),source_names,definition.usage);
            return owner;
        }

        SourceTypeRef bitmask(std::uint32_t bound,Extensibility ext,const SourceDefinitionOptions& definition) {
            const auto token=name();expect("{");
            const auto owner=builder_.reserve_node();
            std::vector<BitFlagDeclaration> flags;
            do{
                std::optional<std::uint64_t> position;
                std::vector<CustomApplication> custom;
                std::vector<SourceBuiltin> builtin;
                while(accept("@")){
                    const bool absolute=accept("::");
                    const auto annotation=name();
                    if(!absolute && token_.lexeme!="::" && annotation=="position"){
                        const auto order=tokens_;
                        idl_require(!position);
                        expect("(");
                        // @position도 같은 lexical 상수와 unsigned 범위 규칙을 사용한다.
                        std::optional<std::string_view> descriptor_value;
                        position=integer_expression(Kind::UInt32,")",true,nullptr,&descriptor_value).magnitude;
                        record_builtin(builtin,annotation,order,false,descriptor_value);
                    }else parse_custom(scoped_identifier(annotation,absolute),custom);
                }
                const auto flag=name();
                idl_check(budget_.charge(flag.size()+1,1,flag.size()+sizeof(BitFlagDeclaration)));
                // @position 이후 암시 진행과 중복·범위는 기존 bitmask resolver가 검사한다.
                // 실제 flag 선언 위치를 보존한다. explicit bit position은 site index가 아니다.
                queue_custom({builder_.local_id(owner),AnnotationSiteKind::BitFlag,flags.size()},custom);
                queue_builtin({builder_.local_id(owner),AnnotationSiteKind::BitFlag,flags.size()},builtin);
                flags.push_back({idl_identifier(flag),position});
            }while(accept(","));
            expect("}");expect(";");
            idl_check(budget_.charge(token.size()+1,1,token.size()+sizeof(TypeSpec)));
            builder_.declare_type(token,ScopeSymbolKind::Bitmask,owner);
            builder_.define_node(owner,resolve_bitmask(builder_.type_name_in_current_scope(token),flags,bound,ext),{},definition);
            return owner;
        }

        SourceTypeRef bitset(const SourceDefinitionOptions& definition) {
            const auto token=name();
            std::optional<SourceTypeRef> base;
            if(accept(":"))base=parse_type();
            expect("{");
            std::vector<BitfieldSpec> fields;
            std::uint32_t extent=0;
            while(!accept("}")){
                expect("bitfield");expect("<");
                const auto width=positive_bound();
                const auto holder=accept(",")?binding_kind(builder_.defined_at(resolved_type(parse_type()))):
                    default_bitfield_holder(width);
                idl_require(width<=bitfield_holder_width(holder));
                expect(">");
                // 이름 없는 필드는 extent를 늘리지만 storage slot으로 발행하지 않는다.
                do{
                    if(width>(std::numeric_limits<std::uint32_t>::max)()-extent)throw IdlParseFailure{Status::LimitExceeded};
                    if(token_.lexeme!=";"){
                        const auto field=name();
                        idl_check(budget_.charge(field.size()+1,1,field.size()+sizeof(BitfieldSpec)));
                        fields.push_back({idl_identifier(field),extent,width,holder});
                    }
                    extent+=width;
                }while(accept(","));
                expect(";");
            }
            expect(";");
            idl_require(extent!=0);
            idl_check(budget_.charge(token.size()+1,1,token.size()+sizeof(TypeSpec)));
            const auto owner=builder_.reserve_node();
            builder_.declare_type(token,ScopeSymbolKind::Bitset,owner);
            const auto base_id=base?std::optional<NodeId>{builder_.local_id(*base)}:std::nullopt;
            const auto witnesses=base?std::vector<SourceTypeRef>{*base}:std::vector<SourceTypeRef>{};
            builder_.define_node(owner,BitsetSpec{builder_.type_name_in_current_scope(token),extent,std::move(fields),base_id},witnesses,definition);
            return owner;
        }

        SourceTypeRef primitive(Kind kind) {
            auto& existing=primitives_[static_cast<std::size_t>(kind)];
            if(!existing){
                idl_check(budget_.charge(1,1,sizeof(TypeSpec)));
                const auto id=builder_.reserve_node();
                builder_.define_node(id,PrimitiveSpec{kind});
                existing=id;
            }
            return *existing;
        }

        SourceTypeRef anonymous(TypeSpec spec,const std::vector<SourceTypeRef>& dependencies={}) {
            idl_check(budget_.charge(1+dependencies.size(),1,sizeof(TypeSpec)+dependencies.size()*sizeof(SourceTypeRef)));
            const auto id=builder_.reserve_node();
            builder_.define_node(id,std::move(spec),dependencies);
            return id;
        }

        std::uint64_t unsigned_literal() {
            idl_require(token_.kind==IdlTokenKind::Number);
            auto text=token_.lexeme;
            auto base=10;
            if(text.size()>2 && (text.substr(0,2)=="0x" || text.substr(0,2)=="0X")){
                text.remove_prefix(2);base=16;
            }else if(text.size()>1 && text.front()=='0')base=8;
            std::uint64_t value=0;
            const auto parsed=std::from_chars(text.data(),text.data()+text.size(),value,base);
            if(parsed.ec==std::errc::result_out_of_range)throw IdlParseFailure{Status::LimitExceeded};
            idl_require(parsed.ec==std::errc{} && parsed.ptr==text.data()+text.size());
            advance();return value;
        }

        std::uint32_t positive_bound(std::string_view end=">") {
            // Keep the closing token for the enclosing declarator, including bitfield<N,T>.
            // Keep single positive literals allocation-free, including nested sequence<T,N>>.
            if(token_.kind==IdlTokenKind::Number){
                auto probe=lexer_;
                IdlToken next;
                idl_check(probe.next(budget_,next));
                if(next.lexeme==end || (end==">" && next.lexeme==",")){
                    const auto single=unsigned_literal();
                    if(single>(std::numeric_limits<std::uint32_t>::max)())throw IdlParseFailure{Status::LimitExceeded};
                    idl_require(single!=0);
                    return static_cast<std::uint32_t>(single);
                }
            }
            const auto value=integer_expression(Kind::UInt32,end,false,nullptr,nullptr,true).magnitude;
            if(value>(std::numeric_limits<std::uint32_t>::max)())throw IdlParseFailure{Status::LimitExceeded};
            idl_require(value!=0);return static_cast<std::uint32_t>(value);
        }

        SourceTypeRef declarator_array(SourceTypeRef element) {
            if(token_.lexeme!="[")return element;
            std::vector<std::uint32_t> bounds;
            while(accept("[")){
                if(bounds.size()>=32)throw IdlParseFailure{Status::LimitExceeded};
                const auto count=positive_bound("]");expect("]");
                idl_check(budget_.charge(1,1,sizeof(count)));
                bounds.push_back(count);
            }
            return anonymous(ArraySpec{builder_.local_id(element),std::move(bounds)},{element});
        }

        SourceTypeRef parse_type() {
            DepthGuard nesting(budget_);idl_check(nesting.status());
            if(options_depth_>=64 || options_depth_>=limits_.syntax_depth)throw IdlParseFailure{Status::BudgetExceeded};
            struct Depth {std::size_t& count;explicit Depth(std::size_t& v):count(v){++count;} ~Depth(){--count;}};
            const Depth depth(options_depth_);
            ParserSemanticWork work(budget_);
            if(accept("::"))return builder_.resolve_type(scoped_identifier(name(),true),work.remaining());
            idl_require(token_.kind==IdlTokenKind::Identifier);
            const auto keyword=token_.lexeme;
            advance();
            // 생략된 제한의 0과 IDL의 명시 positive bound를 구분한다.
            if(keyword=="string" || keyword=="wstring"){
                std::uint32_t bound=0;
                if(accept("<")){bound=positive_bound();expect(">");}
                return anonymous(StringSpec{keyword=="string"?Kind::String8:Kind::String16,bound});
            }
            if(keyword=="sequence"){
                expect("<");const auto custom=edge_annotations();const auto element=parse_type();
                const auto bound=accept(",")?positive_bound():0u;expect(">");
                const auto owner=anonymous(SequenceSpec{builder_.local_id(element),bound},{element});
                queue_custom({builder_.local_id(owner),AnnotationSiteKind::CollectionElement,0},custom);
                return owner;
            }
            if(keyword=="map"){
                expect("<");const auto key_custom=edge_annotations();const auto key=parse_type();expect(",");
                const auto value_custom=edge_annotations();const auto value=parse_type();
                const auto bound=accept(",")?positive_bound():0u;expect(">");
                const auto owner=anonymous(MapSpec{builder_.local_id(key),builder_.local_id(value),bound},{key,value});
                queue_custom({builder_.local_id(owner),AnnotationSiteKind::MapKey,0},key_custom);
                queue_custom({builder_.local_id(owner),AnnotationSiteKind::CollectionElement,0},value_custom);
                return owner;
            }
            if(keyword=="short")return primitive(Kind::Int16);
            if(keyword=="long"){
                if(accept("long"))return primitive(Kind::Int64);
                if(accept("double"))return primitive(Kind::Float128);
                return primitive(Kind::Int32);
            }
            if(keyword=="unsigned"){
                if(accept("short"))return primitive(Kind::UInt16);
                expect("long");
                return primitive(accept("long")?Kind::UInt64:Kind::UInt32);
            }
            static constexpr std::array<std::pair<std::string_view,Kind>,14> primitives{{
                {"float",Kind::Float32},{"double",Kind::Float64},{"boolean",Kind::Boolean},
                {"octet",Kind::Byte},{"char",Kind::Char8},{"wchar",Kind::Char16},
                {"int8",Kind::Int8},{"uint8",Kind::UInt8},
                {"int16",Kind::Int16},{"uint16",Kind::UInt16},
                {"int32",Kind::Int32},{"uint32",Kind::UInt32},
                {"int64",Kind::Int64},{"uint64",Kind::UInt64}
            }};
            for(const auto& entry:primitives)if(keyword==entry.first)return primitive(entry.second);
            // 구분자 주변 공백을 제거한 source spelling을 기존 lookup에 넘긴다.
            return builder_.resolve_type(scoped_identifier(keyword),work.remaining());
        }

        IdlLexer lexer_;
        ScopeArenaBuilder builder_;
        const TypeParseLimits& limits_;
        OperationBudget& budget_;
        AggregateExt default_ext_;
        const TypeParseOptions& options_;
        TypeSourceResolver& resolver_;
        std::string_view source_,uri_;
        std::size_t session_bytes_,include_depth_=0,include_count_=0,tokens_=0;
        ParseFailure* failure_=nullptr;
        bool usage_present_=false;
        bool token_position_known_=false;
        std::array<std::string_view,65> active_uris_{};
        IdlToken token_;
        std::size_t options_depth_=0;
        std::array<std::optional<SourceTypeRef>,0x12> primitives_{};
        std::vector<SourceTypeRef> roots_;
        std::vector<PendingCustom> custom_;
        std::vector<PendingBuiltin> builtins_;
        std::map<ScopeSymbolId,IntegerValue> constants_;
        std::map<ScopeSymbolId,bool> boolean_constants_;
        std::map<ScopeSymbolId,std::pair<Kind,AnnotationValue>> literal_constants_;
    };

// 기존 grammar/admission과 성공 시에만 root 발행하는 경계를 그대로 유지한다.
Status IdlTypeParser::parse(const ParserSourceText& source,const TypeParseOptions& options,TypeSourceResolver& resolver,
                 OperationBudget& budget,ParsedTypeDocument& out) const noexcept {
        return parse_with_failure(source,options,resolver,budget,out,nullptr);
    }

Status IdlTypeParser::parse_with_failure(const ParserSourceText& source,const TypeParseOptions& options,
                 TypeSourceResolver& resolver,OperationBudget& budget,ParsedTypeDocument& out,
                 ParseFailure* failure) const noexcept {
        ParseFailure witness{};
        const auto fail=[&](Status st,std::string_view uri={}) noexcept {
            if(failure){record_parse_failure(witness,st,uri);*failure=witness;}
            return st;
        };
        if(options.syntax!=TypeSyntax::Idl || options.memory!=ParserMemoryPolicy::SourceBoundedDom ||
           (options.idl_input!=IdlInputForm::Preprocessed && options.idl_input!=IdlInputForm::RestrictedIncludes))
            return fail(Status::Unsupported);
        const auto extent=parser_source_extent(source,options.limits.path_bytes,
            options.limits.source_bytes,options.limits.max_session_bytes);
        if(extent!=Status::Ok)return fail(extent,source.uri);
        try{
            Session session(source,options,resolver,budget,failure?&witness:nullptr);
            auto parsed=session.document();
            out.swap(parsed);return Status::Ok;
        }catch(const IdlParseFailure& e){return fail(e.status);}
         catch(const std::bad_alloc&){return fail(Status::NoMemory);}
         catch(const ValidationStepsExceeded&){return fail(Status::BudgetExceeded);}
         catch(const std::length_error&){return fail(Status::LimitExceeded);}
         catch(const std::logic_error&){return fail(Status::Malformed);}
         catch(...){return fail(Status::Error);}
    }

} // namespace dds::xtypes::detail
