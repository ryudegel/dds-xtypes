// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "BindingCore.hpp"
namespace dds::xtypes::detail::binding_candidate {
namespace traditional {
template<class F> ReturnCode invoke(F&& operation) noexcept {
    return return_code(boundary(std::forward<F>(operation)));
}
}
namespace modern {
template<class T,class F> T result(F&& f,bool member_lookup=false) {
    T out{};Status status;
    try {status=f(out);}
    catch (const Error&) {throw;}
    catch (...) {status=classify_active_exception();}
    require(status,member_lookup);return out;
}
template<class T,class F> T value(F&& f) {
    return result<T>([&](T& out){out=f();return Status::Ok;});
}
}
} // namespace dds::xtypes::detail::binding_candidate
