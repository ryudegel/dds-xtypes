#include "BooleanSequenceXcdr2Binding.hpp"
#include "Int32SequenceXcdr2Binding.hpp"
#include <cstdlib>
#include <stdexcept>

using namespace dds::xtypes::detail;
using dds::cdr::Endianness;

namespace {
void check(bool ok) { if (!ok) std::abort(); }

template<class Error,class Op>
void rejects(Op op) {
    try { op(); } catch (const Error&) { return; }
    std::abort();
}

TypeRef sequence_type(Kind kind) {
    TypeArenaBuilder builder({{4,8},100});
    const auto element=builder.reserve_node();
    const auto sequence=builder.reserve_node();
    builder.define_node(element,PrimitiveSpec{kind});
    builder.define_node(sequence,SequenceSpec{element,2});
    return TypeRef(builder.freeze(),sequence);
}

void int32_publication() {
    Int32SequenceSample sample(sequence_type(Kind::Int32));
    const std::int32_t old=17;
    const std::int32_t candidate=-5;
    sample.append_from(&old,1);
    const Int32SequenceXcdr2Binding binding(sample,Endianness::BIG,32);
    const Int32SequenceXcdr2 codec(Endianness::BIG,2,32);
    const auto wire=codec.encode(&candidate,1);
    const auto stable=binding.encode(sample);

    // 후행 바이트와 활성 대여는 이전 값이나 대여 권한을 변경하지 않는다.
    auto trailing=wire;
    trailing.push_back(0);
    rejects<std::invalid_argument>([&] {binding.decode_exact(trailing.data(),trailing.size(),sample);});
    auto loan=sample.loan_read({0},1);
    rejects<std::logic_error>([&] {binding.decode_exact(wire.data(),wire.size(),sample);});
    check(loan.read_at({0})==old && binding.encode(sample)==stable);
    sample.return_loan(loan);
    binding.decode_exact(wire.data(),wire.size(),sample);
    check(binding.encode(sample)==wire);

    // 같은 타입이라도 다른 snapshot이면 원래 binding으로 발행할 수 없다.
    Int32SequenceSample other(sequence_type(Kind::Int32));
    rejects<std::invalid_argument>([&] {binding.decode_exact(wire.data(),wire.size(),other);});
    check(other.size()==0);
}

void boolean_publication() {
    const auto type=sequence_type(Kind::Boolean);
    BooleanSequenceSample sample(type);
    const bool old=false;
    sample.append_from(&old,1);
    BooleanSequenceXcdr2Binding binding(sample,Endianness::LITTLE,16);
    const BooleanSequenceXcdr2 codec(Endianness::LITTLE,2,16);
    const std::uint8_t candidate[]={1,0};
    const auto wire=codec.encode(candidate,2);
    auto invalid=wire;
    invalid.back()=2;
    const auto stable=binding.encode(sample);

    // 마지막 원소가 잘못되어도 이미 읽은 후보를 발행하지 않는다.
    rejects<std::invalid_argument>([&] {binding.decode_exact(invalid.data(),invalid.size(),sample);});
    check(binding.encode(sample)==stable);
    binding.decode_exact(wire.data(),wire.size(),sample);
    check(binding.encode(sample)==wire);

    // 이전 1바이트와 후보 2바이트가 겹쳐 살아 있으므로 byte cap=2에서 실패한다.
    BooleanSequenceSample capped(type,{2,1000,2});
    capped.append_from(&old,1);
    rejects<std::length_error>([&] {binding.decode_exact(wire.data(),wire.size(),capped);});
    check(binding.encode(capped)==stable);
}
}

int main() {
    int32_publication();
    boolean_publication();
}
