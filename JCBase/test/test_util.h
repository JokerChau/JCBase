#pragma once
#include <stdio.h>

static int g_fail = 0;

#define CHECK(expr) do { \
    if (!(expr)) { \
        printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #expr); \
        ++g_fail; \
    } \
} while (0)

#define CHECK_EQ_INT(a, b) do { \
    long long _a = (long long)(a), _b = (long long)(b); \
    if (_a != _b) { \
        printf("FAIL %s:%d  %s == %s  (%lld != %lld)\n", \
               __FILE__, __LINE__, #a, #b, _a, _b); \
        ++g_fail; \
    } \
} while (0)
