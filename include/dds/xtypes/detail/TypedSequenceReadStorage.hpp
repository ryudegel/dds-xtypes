#pragma once

#include "TypedCollectionReadStorage.hpp"
#include "TypedSequenceLayout.hpp"

namespace dds::xtypes::detail {

// Retain the existing internal sequence name and its distinct index domain.
template<class Stored,class Value=Stored>
using TypedSequenceReadStorage=TypedCollectionReadStorage<Stored,Value,SampleIndex>;

} // namespace dds::xtypes::detail
