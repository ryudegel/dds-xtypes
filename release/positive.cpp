// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <cstdlib>
void* volatile owner;
int main(){
    owner=std::malloc(137);
    owner=nullptr;
}
