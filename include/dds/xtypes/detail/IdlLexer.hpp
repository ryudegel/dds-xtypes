// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include "OperationBudget.hpp"

#include <cstddef>
#include <string_view>

namespace dds::xtypes::detail {

enum class IdlTokenKind {End,Identifier,Number,StringLiteral,CharacterLiteral,Symbol};
struct IdlToken {
    IdlTokenKind kind=IdlTokenKind::End;
    std::string_view lexeme;
    std::size_t offset=0,line=1,column=1;
    bool first_on_line=false;
};

class IdlLexer final {
public:
    // source는 lexer와 반환한 token을 사용하는 동안 유지되어야 한다.
    explicit IdlLexer(std::string_view source,std::size_t max_tokens) noexcept
        :source_(source),remaining_(max_tokens){}

    Status next(OperationBudget& budget,IdlToken& out) noexcept {
        auto st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
        auto next=cursor_;
        st=skip(next,budget);if(st!=Status::Ok)return st;
        const auto start=next;
        if(at(next)=='\0' && next.offset==source_.size()){
            cursor_=next;out={IdlTokenKind::End,{},start.offset,start.line,start.column};return Status::Ok;
        }
        if(!remaining_)return Status::LimitExceeded;
        auto kind=IdlTokenKind::Symbol;
        const auto c=at(next),after=at(next,1);
        if(c=='"' || c=='\'' || (c=='L' && (after=='"' || after=='\''))){
            const auto quote=c=='L'?after:c;
            kind=quote=='"'?IdlTokenKind::StringLiteral:IdlTokenKind::CharacterLiteral;
            if(c=='L'){st=advance(next,budget);if(st!=Status::Ok)return st;}
            st=quoted(next,quote,budget);if(st!=Status::Ok)return st;
        }else if(identifier_start(c)){
            kind=IdlTokenKind::Identifier;
            do{st=advance(next,budget);if(st!=Status::Ok)return st;}
            while(identifier_start(at(next)) || digit(at(next)));
        }else if(digit(c) || (c=='.' && digit(after))){
            kind=IdlTokenKind::Number;
            const bool hex=c=='0' && (after=='x' || after=='X');
            // 원본 숫자 표기를 보존한다. 유효한 진법·suffix·range는 parser가 판단한다.
            char previous=0;
            while(identifier_start(at(next)) || digit(at(next)) || at(next)=='.' ||
                  (!hex && (previous=='e' || previous=='E') && (at(next)=='+' || at(next)=='-'))){
                previous=at(next);st=advance(next,budget);if(st!=Status::Ok)return st;
            }
        }else{
            if(std::string_view("{}[]()<>,;:=+-*/%&|^~!?@.#").find(c)==std::string_view::npos)
                return Status::Malformed;
            st=advance(next,budget);if(st!=Status::Ok)return st;
            if(c==':' && after==':'){st=advance(next,budget);if(st!=Status::Ok)return st;}
        }
        st=budget.charge(0,1,0);if(st!=Status::Ok)return st;
        --remaining_;cursor_=next;
        // 공백과 주석을 제외한 첫 토큰을 기록한다. 실패 시 이전 위치를 유지한다.
        out={kind,source_.substr(start.offset,next.offset-start.offset),start.offset,start.line,start.column,
             start.line!=last_token_line_};
        last_token_line_=start.line;
        return Status::Ok;
    }

private:
    struct Cursor {std::size_t offset=0,line=1,column=1;};
    static bool identifier_start(char c) noexcept {
        return (c>='A' && c<='Z') || (c>='a' && c<='z') || c=='_';
    }
    static bool digit(char c) noexcept {return c>='0' && c<='9';}
    static bool whitespace(char c) noexcept {
        return c==' ' || c=='\t' || c=='\r' || c=='\n' || c=='\f' || c=='\v';
    }

    char at(const Cursor& position,std::size_t lookahead=0) const noexcept {
        return lookahead<source_.size()-position.offset?source_[position.offset+lookahead]:'\0';
    }

    Status advance(Cursor& position,OperationBudget& budget) const noexcept {
        if(position.offset==source_.size())return Status::Malformed;
        const auto st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
        const auto offset=position.offset++;
        const auto ch=source_[offset];
        if(ch=='\r' || (ch=='\n' && (!offset || source_[offset-1]!='\r'))){
            ++position.line;position.column=1;
        }else if(ch!='\n')++position.column;
        return Status::Ok;
    }

    Status skip(Cursor& position,OperationBudget& budget) const noexcept {
        for(;;){
            if(whitespace(at(position))){
                const auto st=advance(position,budget);if(st!=Status::Ok)return st;
                continue;
            }
            const auto next=at(position,1);
            if(at(position)!='/' || (next!='/' && next!='*'))return Status::Ok;
            auto st=advance(position,budget);if(st!=Status::Ok)return st;
            st=advance(position,budget);if(st!=Status::Ok)return st;
            if(next=='/'){
                while(at(position) && at(position)!='\n' && at(position)!='\r'){
                    st=advance(position,budget);if(st!=Status::Ok)return st;
                }
            }else{
                while(at(position)!='*' || at(position,1)!='/'){
                    if(!at(position))return Status::Malformed;
                    st=advance(position,budget);if(st!=Status::Ok)return st;
                }
                st=advance(position,budget);if(st!=Status::Ok)return st;
                st=advance(position,budget);if(st!=Status::Ok)return st;
            }
        }
    }

    Status quoted(Cursor& position,char quote,OperationBudget& budget) const noexcept {
        auto st=advance(position,budget);if(st!=Status::Ok)return st;
        while(at(position)!=quote){
            if(!at(position) || at(position)=='\r' || at(position)=='\n')return Status::Malformed;
            if(at(position)=='\\'){
                st=advance(position,budget);if(st!=Status::Ok)return st;
                if(!at(position) || at(position)=='\r' || at(position)=='\n')return Status::Malformed;
            }
            st=advance(position,budget);if(st!=Status::Ok)return st;
        }
        return advance(position,budget);
    }

    std::string_view source_;
    std::size_t remaining_;
    std::size_t last_token_line_=0;
    Cursor cursor_;
};

} // namespace dds::xtypes::detail
