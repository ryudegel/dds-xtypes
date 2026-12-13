#pragma once
#include <dds/xtypes/detail/IntegerExpression.hpp>

namespace dds::xtypes::frontend::xml_detail {
// 기존 XML 호출과 fixture가 공용 evaluator를 그대로 사용한다.
using detail::IntegerExpression;
using detail::IntegerValue;
}
