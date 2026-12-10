#define DC_IMPL 1
#include "double_check.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------------------------------------------------------------- 真实分配器 */
void* __real_malloc(size_t n);
void* __real_calloc(size_t nmemb, size_t size);
void* __real_realloc(void* p, size_t n);
void  __real_free(void* p);

/* ---------------------------------------------------------------- 记录表 */
#define DC_CAP (1u << 16)

typedef struct {
    void*  ptr;
    size_t size;
} dc_slot;

static dc_slot dc_tab[DC_CAP];
static size_t  dc_blocks;
static size_t  dc_bytes;
static size_t  dc_peak;
static size_t  dc_unknown;
static int     dc_active;

static size_t dc_hash(const void* p) {
    size_t x = (size_t)p;
    x ^= x >> 7;
    x *= (size_t)0x9E3779B97F4A7C15ULL;
    x ^= x >> 29;
    return x & (DC_CAP - 1);
}

static void dc_add(void* p, size_t n) {
    if (!dc_active || !p) return;
    size_t i = dc_hash(p);
    for (size_t k = 0; k < DC_CAP; ++k) {
        dc_slot* s = &dc_tab[(i + k) & (DC_CAP - 1)];
        if (s->ptr == NULL) {
            s->ptr = p;
            s->size = n;
            dc_blocks++;
            dc_bytes += n;
            if (dc_bytes > dc_peak) dc_peak = dc_bytes;
            return;
        }
    }
    /* 表满：不记录，但计数不可靠时宁可报错 */
    fprintf(stderr, "dc: tracking table full\n");
}

static int dc_take(void* p, size_t* out_size) {
    if (!p) return 0;
    size_t i = dc_hash(p);
    for (size_t k = 0; k < DC_CAP; ++k) {
        dc_slot* s = &dc_tab[(i + k) & (DC_CAP - 1)];
        if (s->ptr == NULL) return 0;
        if (s->ptr == p) {
            if (out_size) *out_size = s->size;
            dc_blocks--;
            dc_bytes -= s->size;
            s->ptr = NULL;
            s->size = 0;
            return 1;
        }
    }
    return 0;
}

/* ---------------------------------------------------------------- 包装函数 */
void* __wrap_malloc(size_t n) {
    void* p = __real_malloc(n);
    dc_add(p, n);
    return p;
}

void* __wrap_calloc(size_t nmemb, size_t size) {
    void* p = __real_calloc(nmemb, size);
    dc_add(p, nmemb * size);
    return p;
}

void* __wrap_realloc(void* p, size_t n) {
    size_t old = 0;
    int tracked = dc_take(p, &old);
    void* q = __real_realloc(p, n);
    if (q == NULL) {
        /* 失败时原块仍然有效 */
        if (tracked) dc_add(p, old);
        return NULL;
    }
    dc_add(q, n);
    return q;
}

void __wrap_free(void* p) {
    if (p && dc_active && !dc_take(p, NULL)) {
        /* 释放了不在表里的块：要么是 dc_start 之前的分配（正常），
           要么是野指针 / 重复释放（错误）。这里只计数，不判错。 */
        dc_unknown++;
    }
    __real_free(p);
}

/* ---------------------------------------------------------------- 对外接口 */
void dc_start(void) { dc_active = 1; }

size_t dc_live_blocks(void)     { return dc_blocks; }
size_t dc_live_bytes(void)      { return dc_bytes; }
size_t dc_peak_bytes(void)      { return dc_peak; }
size_t dc_unknown_frees(void)   { return dc_unknown; }

int dc_report(const char* module) {
    dc_active = 0;

    printf("\n[%s] 分配统计：未释放 %zu 块 / %zu 字节，峰值 %zu 字节，未知释放 %zu 次\n",
           module, dc_blocks, dc_bytes, dc_peak, dc_unknown);

    int bad = 0;
    if (dc_blocks != 0) {
        printf("LEAK [%s]：%zu 块未释放，共 %zu 字节\n", module, dc_blocks, dc_bytes);
        bad = 1;
    }
    if (dc_unknown != 0) {
        printf("WARN [%s]：%zu 次释放了未被跟踪的指针（需人工确认是否野指针/重复释放）\n",
               module, dc_unknown);
    }
    if (bad == 0) {
        printf("PASS [%s]：无内存泄漏\n", module);
    }
    return bad;
}
