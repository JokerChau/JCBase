#pragma once

/*
 * double 测试套件的公共设施：
 *   1. 复用 test_util.h 的 CHECK / CHECK_EQ_INT；
 *   2. 用 --wrap 包装 malloc/calloc/realloc/free，统计未释放的块。
 *
 * 用法：
 *     #include "double_check.h"
 *     int main(void) {
 *         dc_start();
 *         ... CHECK(...) ...
 *         return dc_report("String");
 *     }
 *
 * 链接时必须带：
 *     -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=realloc -Wl,--wrap=free
 */

#include "../test_util.h"
#include <stddef.h>

void   dc_start(void);
size_t dc_live_blocks(void);
size_t dc_live_bytes(void);
size_t dc_peak_bytes(void);
size_t dc_unknown_frees(void);

/* 打印泄漏报告；0 表示干净，非 0 表示有泄漏或非法释放 */
int    dc_report(const char* module);

/*
 * 让 main 的返回值同时反映“泄漏”和“CHECK 失败”：
 * 直接写 return dc_report("X"); 即可，返回码 = 泄漏 | (有 FAIL ? 1 : 0)。
 */
#ifndef DC_IMPL
#define dc_report(module) (dc_report(module) | (g_fail > 0 ? 1 : 0))
#endif
