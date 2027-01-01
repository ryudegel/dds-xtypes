// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
// Linux/glibc benchmark audit only. Keep interposition out of latency runs.
#include <stddef.h>
#include <stdint.h>
extern void *__libc_malloc(size_t);
extern void *__libc_calloc(size_t,size_t);
extern void *__libc_realloc(void*,size_t);
static _Thread_local uint64_t calls __attribute__((tls_model("initial-exec")));
static _Thread_local unsigned active __attribute__((tls_model("initial-exec")));
void xt_alloc_start(void){ calls=0; active=1; }
uint64_t xt_alloc_stop(void){ active=0; return calls; }
void *malloc(size_t n){ calls+=active; return __libc_malloc(n); }
void *calloc(size_t n,size_t size){ calls+=active; return __libc_calloc(n,size); }
void *realloc(void *p,size_t n){ calls+=active; return __libc_realloc(p,n); }
