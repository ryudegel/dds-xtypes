// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "TypeRef.hpp"
#include "OperationBudget.hpp"
#include <cstring>
#include <functional>
#include <set>
#include <tuple>

namespace dds::xtypes::detail {
// Exact resolved declaration comparison, not wire identity or assignability.
// Retained order, explicit values and local policy are intentionally significant.
class ResolvedTypeComparison final {
public:
    explicit ResolvedTypeComparison(std::size_t steps,OperationBudget* budget=nullptr,bool semantic=false):remaining_(steps),budget_(budget),semantic_(semantic) {}
    bool compare(const TypeRef& a,const TypeRef& b) {
        seen_.clear();work_.clear();
        if (!enqueue(a,b)) return false;
        for (std::size_t i=0;i<work_.size();++i) {
            const auto pair=work_[i]; // enqueue may reallocate the work list
            if (!node(pair.first,pair.second)) return false;
        }
        return true;
    }
    std::size_t remaining_steps() const noexcept {return remaining_;}
private:
    // 작업 목록의 TypeRef가 각 snapshot을 소유한다. 방문 집합은 같은
    // snapshot을 추가 소유하지 않고 주소/NodeId만 비교한다.
    // std::less는 서로 다른 객체의 포인터에도 엄격한 전순서를 제공한다.
    struct Key {
        const TypeArena* arena;
        const DeclarationMetadata* metadata;
        NodeId node;
        bool operator<(const Key& other) const noexcept {
            if (arena!=other.arena) return std::less<const TypeArena*>{}(arena,other.arena);
            if (metadata!=other.metadata)
                return std::less<const DeclarationMetadata*>{}(metadata,other.metadata);
            return node<other.node;
        }
    };
    static Key key(const TypeRef& t) {return {t.arena().get(),t.metadata().get(),t.node()};}
    void debit(std::size_t n=1) {
        if(budget_ && budget_->charge(n,0,0)!=Status::Ok)throw ValidationStepsExceeded("type comparison steps");
        debit_validation_steps(remaining_,n,"type comparison budget");
    }
    bool enqueue(const TypeRef& a,const TypeRef& b) {
        debit();
        if (!a || !b) return bool(a)==bool(b);
        if (a.same_snapshot(b)) return true;
        if(budget_){
            // 논리 비교 pair의 공간과 탐색 비용을 선차감한다. allocator 실측은 별도이다.
            debit(binary_lookup_steps(seen_.size()));
            if(budget_->charge(0,1,sizeof(std::pair<Key,Key>)+sizeof(std::pair<TypeRef,TypeRef>))!=Status::Ok)
                throw ValidationStepsExceeded("type comparison storage");
        }
        if (seen_.emplace(key(a),key(b)).second) work_.emplace_back(a,b);
        return true;
    }
    template<class S> bool text(const S& a,const S& b) {
        debit(); if (a.size()!=b.size()) return false;
        debit(a.size()); return a==b;
    }
    bool value(const AnnotationValue& a,const AnnotationValue& b) {
        debit(); if (a.index()!=b.index()) return false;
        return std::visit([&](const auto& x) {
            using T=std::decay_t<decltype(x)>;
            const auto& y=std::get<T>(b);
            if constexpr (std::is_same_v<T,std::string> || std::is_same_v<T,std::u16string>) return text(x,y);
            else if constexpr (std::is_floating_point_v<T>) return std::memcmp(&x,&y,sizeof(T))==0;
            else return x==y;
        },a);
    }
    bool optional_value(const AnnotationValue* a,const AnnotationValue* b) {
        return bool(a)==bool(b) && (!a || value(*a,*b));
    }
    bool optional_value(const std::optional<AnnotationValue>& a,const std::optional<AnnotationValue>& b) {
        return optional_value(a?&*a:nullptr,b?&*b:nullptr);
    }
    static const DeclarationMetadataParts& parts(const TypeRef& t) {
        static const DeclarationMetadataParts empty{};
        const auto metadata=t.metadata(); return metadata?metadata->parts():empty;
    }
    // A legacy schema has no schema-local sidecars. Its conversion may add
    // an arena node but must not change native retained declaration semantics.
    bool empty_schema_sidecars(const TypeRef& schema) {
        if (!schema) return true;
        const auto& p=parts(schema);
        const auto empty_site=[&](AnnotationSiteKind kind,std::size_t index) {
            debit();const AnnotationSite site{schema.node(),kind,index};
            return schema.custom_annotations(site).empty() && schema.builtin_occurrences(site).empty() && (!p.builtin || !p.builtin->text_at(site));
        };
        if (!empty_site(AnnotationSiteKind::Type,0)) return false;
        if (p.usage) {
            const auto& u=p.usage->at(schema.node());
            if (u.topic || u.representations.declared || u.representations.enclosing!=all_representations) return false;
        }
        for (std::size_t i=0;i<std::get<AnnotationSpec>(schema.spec()).parameters.size();++i)
            if (!empty_site(AnnotationSiteKind::AnnotationParameter,i)) return false;
        return true;
    }
    static TypeRef parameter_ref(const AnnotationDeclaration& declaration,const TypeRef& owner,NodeId node) {
        return declaration.arena()==owner.arena()?owner.related(node):TypeRef(declaration.arena(),node);
    }
    bool site(const TypeRef& a,const TypeRef& b,AnnotationSiteKind kind,std::size_t index=0) {
        debit(); const AnnotationSite sa{a.node(),kind,index},sb{b.node(),kind,index};
        const auto& x=a.custom_annotations(sa); const auto& y=b.custom_annotations(sb);
        if (x.size()!=y.size()) return false;
        for (std::size_t i=0;i<x.size();++i) {
            debit(); const auto& l=*x[i].declaration;const auto& r=*y[i].declaration;
            if (!text(l.name(),r.name()) || l.parameters().size()!=r.parameters().size() || x[i].values.size()!=y[i].values.size()) return false;
            const auto lt=annotation_type_ref(l,a),rt=annotation_type_ref(r,b);
            if (lt && rt) {if (!enqueue(lt,rt)) return false;}
            else {
                if (!empty_schema_sidecars(lt) || !empty_schema_sidecars(rt)) return false;
                for (std::size_t j=0;j<l.parameters().size();++j) {
                    debit(); const auto& p=l.parameters()[j];const auto& q=r.parameters()[j];
                    if (!text(p.name,q.name) || p.member_id!=q.member_id || !optional_value(p.default_value,q.default_value) ||
                        !enqueue(parameter_ref(l,a,p.type),parameter_ref(r,b,q.type))) return false;
                }
            }
            for (std::size_t j=0;j<x[i].values.size();++j) if (!value(x[i].values[j],y[i].values[j])) return false;
            // Parameter schemas and typed values have already been compared.
            if(semantic_)continue;
            const auto& ox=x[i].decoded_origin;const auto& oy=y[i].decoded_origin;
            if (bool(ox)!=bool(oy)) return false;
            if (ox && ox!=oy) {
                debit();
                if (ox->type_hash!=oy->type_hash || bool(ox->parameter_indices)!=bool(oy->parameter_indices)) return false;
                if (ox->parameter_indices) {
                    const auto& oi=*ox->parameter_indices;const auto& oj=*oy->parameter_indices;
                    if (oi.size()!=oj.size()) return false;
                    for (std::size_t k=0;k<oi.size();++k) {debit();if (oi[k]!=oj[k]) return false;}
                }
            }
            const auto& lx=x[i].lexical;const auto& ly=y[i].lexical;
            if (x[i].order!=y[i].order || bool(lx)!=bool(ly)) return false;
            if (lx && lx!=ly) {
                if (lx->size()!=ly->size()) return false;
                auto j=ly->begin();for (const auto& item:*lx) {
                    if (!text(item.first,j->first) || !text(item.second,j->second)) return false;
                    ++j;
                }
            }
        }
        const auto& ax=a.builtin_occurrences(sa);const auto& bx=b.builtin_occurrences(sb);
        if (ax.size()!=bx.size()) return false;
        for (std::size_t i=0;i<ax.size();++i) {
            debit();const auto& l=*ax[i];const auto& r=*bx[i];
            if ((!semantic_ && l.order!=r.order) || !text(l.name,r.name) || bool(l.lexical)!=bool(r.lexical)) return false;
            if (l.lexical) {
                if (l.lexical->size()!=r.lexical->size()) return false;
                auto it=r.lexical->begin();for (const auto& entry:*l.lexical) {
                    if (!text(entry.first,it->first) || !text(entry.second,it->second)) return false;
                    ++it;
                }
            }
        }
        const auto& ap=parts(a);const auto& bp=parts(b);
        const auto* tx=ap.builtin?ap.builtin->text_at(sa):nullptr;
        const auto* ty=bp.builtin?bp.builtin->text_at(sb):nullptr;
        if (bool(tx)!=bool(ty)) return false;
        if (tx) {
            if (bool(tx->unit())!=bool(ty->unit()) || (tx->unit() && !text(*tx->unit(),*ty->unit())) || tx->verbatim().size()!=ty->verbatim().size()) return false;
            if (bool(tx->decoded_hash_id())!=bool(ty->decoded_hash_id()) ||
                (tx->decoded_hash_id() && !text(*tx->decoded_hash_id(),*ty->decoded_hash_id()))) return false;
            for (std::size_t i=0;i<tx->verbatim().size();++i) {
                const auto& l=tx->verbatim()[i];const auto& r=ty->verbatim()[i];
                if (l.placement!=r.placement || !text(l.language,r.language) || !text(l.text,r.text)) return false;
            }
        }
        if (kind==AnnotationSiteKind::CollectionElement || kind==AnnotationSiteKind::MapKey) {
            if (!range(ap.ranges?ap.ranges->declared_collection(sa):nullptr,bp.ranges?bp.ranges->declared_collection(sb):nullptr)) return false;
        }
        if (kind==AnnotationSiteKind::StructMember || kind==AnnotationSiteKind::UnionBranch) {
            const MemberDefaultSite ma{a.node(),index},mb{b.node(),index};
            if (bool(ap.defaults && ap.defaults->unknown_member(ma))!=bool(bp.defaults && bp.defaults->unknown_member(mb))) return false;
            if (!optional_value(ap.defaults?ap.defaults->explicit_at(ma):nullptr,bp.defaults?bp.defaults->explicit_at(mb):nullptr)) return false;
            if (!range(ap.ranges?ap.ranges->declared_member(ma):nullptr,bp.ranges?bp.ranges->declared_member(mb):nullptr)) return false;
        }
        return true;
    }
    bool range(const NumericRange* a,const NumericRange* b) {
        debit();return bool(a)==bool(b) && (!a || (optional_value(a->min,b->min) && optional_value(a->max,b->max)));
    }
    static bool flags(CollectionFlags a,CollectionFlags b) {return a.external==b.external && a.try_construct==b.try_construct;}
    bool node(const TypeRef& a,const TypeRef& b) {
        debit();const auto& l=a.spec();const auto& r=b.spec();
        if (l.index()!=r.index() || !text(binding_name(l),binding_name(r))) return false;
        const auto left_collection=a.collection_identity_record(),right_collection=b.collection_identity_record();
        if (bool(left_collection)!=bool(right_collection)) return false;
        if (left_collection && !text(*left_collection,*right_collection)) return false;
        if (!site(a,b,AnnotationSiteKind::Type)) return false;
        const auto& ap=parts(a);const auto& bp=parts(b);
        const auto& u=ap.usage?ap.usage->at(a.node()):empty_usage_;
        const auto& v=bp.usage?bp.usage->at(b.node()):empty_usage_;
        if (u.representations.enclosing!=v.representations.enclosing || u.representations.declared!=v.representations.declared || bool(u.topic)!=bool(v.topic) ||
            (u.topic && (!text(u.topic->name,v.topic->name) || !text(u.topic->platform,v.topic->platform)))) return false;
        const auto ref=[&](NodeId x,NodeId y){return enqueue(a.related(x),b.related(y));};
        const auto base=[&](std::optional<NodeId> x,std::optional<NodeId> y){return bool(x)==bool(y) && (!x || ref(*x,*y));};
        return std::visit([&](const auto& x)->bool {
            using T=std::decay_t<decltype(x)>;const auto& y=std::get<T>(r);
            if constexpr (std::is_same_v<T,PrimitiveSpec>) return x.kind==y.kind;
            else if constexpr (std::is_same_v<T,StringSpec>) return x.kind==y.kind && x.bound==y.bound;
            else if constexpr (std::is_same_v<T,AliasSpec>) return ref(x.base,y.base) && site(a,b,AnnotationSiteKind::AliasBase) &&
                bool(ap.defaults && ap.defaults->unknown_alias(a.node()))==bool(bp.defaults && bp.defaults->unknown_alias(b.node())) &&
                optional_value(ap.defaults?ap.defaults->explicit_alias(a.node()):nullptr,bp.defaults?bp.defaults->explicit_alias(b.node()):nullptr) &&
                range(ap.ranges?ap.ranges->declared_alias(a.node()):nullptr,bp.ranges?bp.ranges->declared_alias(b.node()):nullptr);
            else if constexpr (std::is_same_v<T,SequenceSpec> || std::is_same_v<T,ArraySpec> || std::is_same_v<T,MapSpec>) {
                if (!flags(x.element_flags,y.element_flags) || !ref(x.element,y.element) || !site(a,b,AnnotationSiteKind::CollectionElement)) return false;
                if constexpr (std::is_same_v<T,ArraySpec>) {debit(x.dimensions.size());return x.dimensions==y.dimensions;}
                else if constexpr (std::is_same_v<T,MapSpec>) return x.bound==y.bound && flags(x.key_flags,y.key_flags) && ref(x.key,y.key) && site(a,b,AnnotationSiteKind::MapKey);
                else return x.bound==y.bound;
            } else if constexpr (std::is_same_v<T,StructSpec>) {
                if (x.ext!=y.ext || x.nested!=y.nested || x.autoid!=y.autoid || !base(x.base,y.base) || x.members.size()!=y.members.size()) return false;
                for (std::size_t i=0;i<x.members.size();++i) {
                    const auto& p=x.members[i];const auto& q=y.members[i];
                    if (std::tie(p.id,p.key,p.optional,p.must_understand,p.external,p.try_construct,p.non_serialized)!=std::tie(q.id,q.key,q.optional,q.must_understand,q.external,q.try_construct,q.non_serialized) || !text(p.name,q.name) || !ref(p.type,q.type) || !site(a,b,AnnotationSiteKind::StructMember,i)) return false;
                }return true;
            } else if constexpr (std::is_same_v<T,UnionSpec>) {
                if (std::tie(x.ext,x.discriminator_key,x.nested,x.autoid,x.discriminator_try_construct,x.id_policy)!=std::tie(y.ext,y.discriminator_key,y.nested,y.autoid,y.discriminator_try_construct,y.id_policy) || !ref(x.discriminator,y.discriminator) || !base(x.base,y.base) || !site(a,b,AnnotationSiteKind::Discriminator) || x.branches.size()!=y.branches.size()) return false;
                for (std::size_t i=0;i<x.branches.size();++i) {
                    const auto& p=x.branches[i];const auto& q=y.branches[i];debit(p.cases.labels.size());
                    if (std::tie(p.id,p.external,p.must_understand,p.try_construct,p.cases.is_default)!=std::tie(q.id,q.external,q.must_understand,q.try_construct,q.cases.is_default) || p.cases.labels!=q.cases.labels || !text(p.name,q.name) || !ref(p.type,q.type) || !site(a,b,AnnotationSiteKind::UnionBranch,i)) return false;
                }return true;
            } else if constexpr (std::is_same_v<T,EnumSpec>) {
                const auto ep=ap.builtin?ap.builtin->enum_setting(a.node()):AnnotationSetting<bool>{};
                const auto eq=bp.builtin?bp.builtin->enum_setting(b.node()):AnnotationSetting<bool>{};
                if (x.bound!=y.bound || x.ext!=y.ext || ep.present()!=eq.present() || ep.argument()!=eq.argument() || x.literals.size()!=y.literals.size()) return false;
                for (std::size_t i=0;i<x.literals.size();++i) {const auto& p=x.literals[i];const auto& q=y.literals[i];if (p.value!=q.value || p.is_default!=q.is_default || !text(p.name,q.name) || !site(a,b,AnnotationSiteKind::EnumLiteral,i)) return false;}return true;
            } else if constexpr (std::is_same_v<T,BitmaskSpec>) {
                if (x.bound!=y.bound || x.ext!=y.ext || x.flags.size()!=y.flags.size()) return false;
                for (std::size_t i=0;i<x.flags.size();++i) if (x.flags[i].position!=y.flags[i].position || !text(x.flags[i].name,y.flags[i].name) || !site(a,b,AnnotationSiteKind::BitFlag,i)) return false;
                return true;
            } else if constexpr (std::is_same_v<T,AnnotationSpec>) {
                if (x.parameters.size()!=y.parameters.size()) return false;
                for (std::size_t i=0;i<x.parameters.size();++i) {
                    const auto& p=x.parameters[i];const auto& q=y.parameters[i];
                    if (p.member_id!=q.member_id || !text(p.name,q.name) || !ref(p.type,q.type) ||
                        !optional_value(p.default_value,q.default_value) || !site(a,b,AnnotationSiteKind::AnnotationParameter,i)) return false;
                }
                return true;
            } else {
                static_assert(std::is_same_v<T,BitsetSpec>);
                if (x.local_extent!=y.local_extent || !base(x.base,y.base) || x.fields.size()!=y.fields.size()) return false;
                for (std::size_t i=0;i<x.fields.size();++i) {const auto& p=x.fields[i];const auto& q=y.fields[i];if (std::tie(p.position,p.width,p.holder)!=std::tie(q.position,q.width,q.holder) || !text(p.name,q.name) || !site(a,b,AnnotationSiteKind::Bitfield,i)) return false;}return true;
            }
        },l);
    }
    std::size_t remaining_;
    OperationBudget* budget_;
    bool semantic_;
    std::set<std::pair<Key,Key>> seen_;
    std::vector<std::pair<TypeRef,TypeRef>> work_;
    const TypeUsageMetadata empty_usage_{};
};
inline bool same_binding_schema(const TypeRef& a,const TypeRef& b,std::size_t steps=1000000) {
    return ResolvedTypeComparison(steps,nullptr,true).compare(a,b);
}
inline bool same_resolved_declaration(const TypeRef& a,const TypeRef& b,std::size_t steps=1000000) {
    return ResolvedTypeComparison(steps).compare(a,b);
}
} // namespace dds::xtypes::detail
