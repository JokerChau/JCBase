/*
 * crazyString 独立测试（double 套件）
 *
 * 全部期望值取自 docs/crazyString.md，而不是现有 test/test_crazystring.c。
 * 约定：
 *   - string = [0, len]，buffer[len] == '\0'；buffer = [0, cap)，cap 含结尾 '\0'。
 *   - index > len 的写操作按 buffer 语义：只写 (len, cap)，不改 len。
 *   - 失败以 NULL 或“原实例不变”表达，没有 status 字段。
 *   - 每个 jccstr_new* 的结果（含 NULL）都调用 jccstr_delete；
 *     每个 jccstr_toCharArray 的结果都 free。
 */

#include "double_check.h"
#include "JC_crazyString.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ 构造与释放 */

static void test_new_and_newWithSize(void) {
    /* jccstr_new：空串，cap = 1 */
    jc_czyString s = jccstr_new();
    CHECK(s != NULL);
    CHECK_EQ_INT(jccstr_getLength(s), 0);
    CHECK_EQ_INT(jccstr_getCapacity(s), 1);
    CHECK(jccstr_viewBuffer(s) != NULL);
    CHECK_EQ_INT(jccstr_viewAt(s, 0), '\0');
    CHECK(jccstr_isEmpty(s));
    CHECK(jccstr_isBlank(s));
    jccstr_delete(s);

    /* delete(NULL) 安全 */
    jccstr_delete(NULL);

    /* newWithSize(0) 返回 NULL */
    jc_czyString zero = jccstr_newWithSize(0);
    CHECK(zero == NULL);
    jccstr_delete(zero);

    /* newWithSize：cap = capacity，空串 */
    s = jccstr_newWithSize(8);
    CHECK(s != NULL);
    CHECK_EQ_INT(jccstr_getLength(s), 0);
    CHECK_EQ_INT(jccstr_getCapacity(s), 8);
    CHECK_EQ_INT(jccstr_viewAt(s, 0), '\0');
    CHECK(jccstr_isEmpty(s));
    jccstr_delete(s);

    /* capacity == 1 的边界 */
    s = jccstr_newWithSize(1);
    CHECK(s != NULL);
    CHECK_EQ_INT(jccstr_getLength(s), 0);
    CHECK_EQ_INT(jccstr_getCapacity(s), 1);
    CHECK_EQ_INT(jccstr_viewAt(s, 0), '\0');
    jccstr_delete(s);
}

static void test_newFrom(void) {
    jc_czyString s = jccstr_newFrom("hello", 5);
    CHECK(s != NULL);
    CHECK_EQ_INT(jccstr_getLength(s), 5);
    CHECK_EQ_INT(jccstr_getCapacity(s), 6);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "hello"), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 5), '\0');
    jccstr_delete(s);

    /* 空内容：cap = length + 1 = 1 */
    s = jccstr_newFrom("abc", 0);
    CHECK(s != NULL);
    CHECK_EQ_INT(jccstr_getLength(s), 0);
    CHECK_EQ_INT(jccstr_getCapacity(s), 1);
    CHECK_EQ_INT(jccstr_viewAt(s, 0), '\0');
    jccstr_delete(s);

    /* content 前 length 字节中有 '\0'：len 截断到第一个 '\0'，其后是残留 */
    const char raw[5] = { 'a', 'b', '\0', 'c', 'd' };
    s = jccstr_newFrom(raw, 5);
    CHECK(s != NULL);
    CHECK_EQ_INT(jccstr_getLength(s), 2);
    CHECK_EQ_INT(jccstr_getCapacity(s), 6);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "ab"), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 2), '\0');
    CHECK_EQ_INT(jccstr_viewAt(s, 3), 'c');
    jccstr_delete(s);

    /* content == NULL 或 length == SIZE_MAX 返回 NULL */
    s = jccstr_newFrom(NULL, 0);
    CHECK(s == NULL);
    jccstr_delete(s);
    s = jccstr_newFrom(NULL, 3);
    CHECK(s == NULL);
    jccstr_delete(s);
    s = jccstr_newFrom("x", SIZE_MAX);
    CHECK(s == NULL);
    jccstr_delete(s);
}

/* ------------------------------------------------------------------ 视图与查询 */

static void test_views_and_queries(void) {
    jc_czyString s = jccstr_newFrom("hello", 5);
    CHECK(s != NULL);

    /* viewBuffer：内部 buffer 的只读视图，内容为 len 个字节 + '\0' */
    const char* vb = jccstr_viewBuffer(s);
    CHECK(vb != NULL);
    CHECK(vb == jccstr_charAt(s, 0));
    CHECK_EQ_INT(strcmp(vb, "hello"), 0);
    CHECK(jccstr_viewBuffer(NULL) == NULL);

    CHECK_EQ_INT(jccstr_viewAt(s, 0), 'h');
    CHECK_EQ_INT(jccstr_viewAt(s, 1), 'e');
    CHECK_EQ_INT(jccstr_viewAt(s, 5), '\0');
    CHECK_EQ_INT(jccstr_viewAt(NULL, 0), '\0');
    CHECK(jccstr_charAt(NULL, 0) == NULL);

    CHECK_EQ_INT(jccstr_getLength(NULL), 0);
    CHECK_EQ_INT(jccstr_getCapacity(NULL), 0);

    jccstr_delete(s);
}

static void test_toCharArray(void) {
    jc_czyString s = jccstr_newFrom("hello", 5);

    /* 返回值是独立拷贝，调用方 free */
    char* copy = jccstr_toCharArray(s);
    CHECK(copy != NULL);
    CHECK(copy != jccstr_viewBuffer(s));
    CHECK_EQ_INT(strcmp(copy, "hello"), 0);
    CHECK_EQ_INT(copy[5], '\0');
    free(copy);
    jccstr_delete(s);

    CHECK(jccstr_toCharArray(NULL) == NULL);

    /* 文档：当前实现按 cap + 1 字节复制，会把 '\0' 之后的残留带出去 */
    s = jccstr_newWithSize(8);
    CHECK(jccstr_setContent(s, "hi", 2) == s);
    *jccstr_charAt(s, 5) = 'R';
    copy = jccstr_toCharArray(s);
    CHECK(copy != NULL);
    CHECK_EQ_INT(strcmp(copy, "hi"), 0);
    CHECK_EQ_INT(copy[2], '\0');
    CHECK_EQ_INT(copy[5], 'R');
    free(copy);
    jccstr_delete(s);
}

static void test_charAt_buffer_semantics(void) {
    /* charAt 越界（index > len 但 < cap）：按 buffer 语义写残留，不改 len */
    jc_czyString s = jccstr_newWithSize(8);
    char* p = jccstr_charAt(s, 3);
    CHECK(p != NULL);
    *p = 'Z';
    CHECK_EQ_INT(jccstr_getLength(s), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 3), 'Z');
    CHECK_EQ_INT(jccstr_viewAt(s, 0), '\0');
    /* 用 charAt 写残留后，空串语义不变 */
    CHECK(jccstr_isEmpty(s));
    jccstr_delete(s);

    /* 通过 charAt 写 '\0'：len 不自动更新（文档明确的例外） */
    s = jccstr_newFrom("abc", 3);
    CHECK(jccstr_charAt(s, 1) == jccstr_viewBuffer(s) + 1);
    *jccstr_charAt(s, 1) = '\0';
    CHECK_EQ_INT(jccstr_getLength(s), 3);
    CHECK_EQ_INT(jccstr_viewAt(s, 1), '\0');
    CHECK_EQ_INT(strlen(jccstr_viewBuffer(s)), 1);
    /* 用 endAt 重新整理后 len 恢复准确 */
    CHECK(jccstr_endAt(s, 1) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 1);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "a"), 0);
    jccstr_delete(s);
}

/* ------------------------------------------------------------------ 单字节修改 */

static void test_changeAt(void) {
    CHECK(jccstr_changeAt(NULL, 0, 'x') == NULL);

    /* content != '\0'：只改字节，len 不变 */
    jc_czyString s = jccstr_newFrom("hello", 5);
    CHECK(jccstr_changeAt(s, 1, 'E') == s);
    CHECK_EQ_INT(jccstr_getLength(s), 5);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "hEllo"), 0);

    /* content == '\0' 且 index < len：len 变为 index */
    CHECK(jccstr_changeAt(s, 3, '\0') == s);
    CHECK_EQ_INT(jccstr_getLength(s), 3);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "hEl"), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 3), '\0');
    jccstr_delete(s);

    /* content == '\0' 且 index == len：值不变 */
    s = jccstr_newFrom("abc", 3);
    CHECK(jccstr_changeAt(s, 3, '\0') == s);
    CHECK_EQ_INT(jccstr_getLength(s), 3);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "abc"), 0);

    /* content != '\0' 且 index >= len：可覆盖终止符，len 仍不变。
       此时 cap = 4 内已无 '\0'，strlen 会越界，按文档由调用方负责，不再读取。 */
    CHECK(jccstr_changeAt(s, 3, 'Z') == s);
    CHECK_EQ_INT(jccstr_getLength(s), 3);
    CHECK_EQ_INT(jccstr_viewAt(s, 3), 'Z');
    CHECK(jccstr_endAt(s, 3) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 3);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "abc"), 0);
    jccstr_delete(s);

    /* content == '\0' 且 index > len：只写 buffer，len 不变 */
    s = jccstr_newWithSize(8);
    CHECK(jccstr_changeAt(s, 3, '\0') == s);
    CHECK_EQ_INT(jccstr_getLength(s), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 3), '\0');

    /* content != '\0' 且 index > len：写残留，len 不变 */
    CHECK(jccstr_changeAt(s, 6, 'Q') == s);
    CHECK_EQ_INT(jccstr_getLength(s), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 6), 'Q');
    CHECK_EQ_INT(jccstr_viewAt(s, 0), '\0');
    jccstr_delete(s);
}

/* ------------------------------------------------------------------ 范围覆盖 */

static void test_changeFrom(void) {
    CHECK(jccstr_changeFrom(NULL, 0, 1, "x") == NULL);

    /* 在 len 内覆盖，len 不变 */
    jc_czyString s = jccstr_newFrom("hello", 5);
    CHECK(jccstr_changeFrom(s, 1, 2, "XY") == s);
    CHECK_EQ_INT(jccstr_getLength(s), 5);
    CHECK_EQ_INT(jccstr_getCapacity(s), 6);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "hXYlo"), 0);
    jccstr_delete(s);

    /* content 无 '\0' 且越过旧 len：扩容并在 from + length 补 '\0' */
    s = jccstr_newFrom("hello", 5);
    CHECK(jccstr_changeFrom(s, 2, 5, "abcde") == s);
    CHECK_EQ_INT(jccstr_getLength(s), 7);
    CHECK_EQ_INT(jccstr_getCapacity(s), 8);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "heabcde"), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 7), '\0');
    jccstr_delete(s);

    /* content 有 '\0'：len 截到该 '\0' 的绝对下标 */
    s = jccstr_newFrom("hello", 5);
    CHECK(jccstr_changeFrom(s, 1, 4, "X\0YZ") == s);
    CHECK_EQ_INT(jccstr_getLength(s), 2);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "hX"), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 2), '\0');
    CHECK_EQ_INT(jccstr_viewAt(s, 3), 'Y');
    CHECK_EQ_INT(jccstr_viewAt(s, 4), 'Z');
    jccstr_delete(s);

    /* from > len：只写 buffer，不改 len */
    s = jccstr_newWithSize(8);
    CHECK(jccstr_changeFrom(s, 3, 2, "AB") == s);
    CHECK_EQ_INT(jccstr_getLength(s), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 0), '\0');
    CHECK_EQ_INT(jccstr_viewAt(s, 3), 'A');
    CHECK_EQ_INT(jccstr_viewAt(s, 4), 'B');
    jccstr_delete(s);

    /* from > len 且 content 有 '\0'：同样只写 buffer */
    s = jccstr_newWithSize(8);
    CHECK(jccstr_changeFrom(s, 2, 3, "A\0B") == s);
    CHECK_EQ_INT(jccstr_getLength(s), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 2), 'A');
    CHECK_EQ_INT(jccstr_viewAt(s, 3), '\0');
    CHECK_EQ_INT(jccstr_viewAt(s, 4), 'B');
    jccstr_delete(s);
}

/* ------------------------------------------------------------------ 截断 */

static void test_endAt(void) {
    CHECK(jccstr_endAt(NULL, 0) == NULL);

    /* index <= len：普通截断，buffer[index] = '\0'，len = index */
    jc_czyString s = jccstr_newFrom("hello", 5);
    CHECK(jccstr_endAt(s, 2) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 2);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "he"), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 2), '\0');
    jccstr_delete(s);

    /* index == len：值不变 */
    s = jccstr_newFrom("hello", 5);
    CHECK(jccstr_endAt(s, 5) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 5);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "hello"), 0);
    jccstr_delete(s);

    /* index > len：压缩 [0, index)，去掉其中的 '\0'，len = 压缩后长度 */
    s = jccstr_newWithSize(16);
    *jccstr_charAt(s, 0) = 'a';
    *jccstr_charAt(s, 1) = '\0';
    *jccstr_charAt(s, 2) = 'b';
    *jccstr_charAt(s, 3) = '\0';
    *jccstr_charAt(s, 4) = 'c';
    CHECK(jccstr_endAt(s, 5) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 3);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "abc"), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 3), '\0');
    CHECK_EQ_INT(jccstr_viewAt(s, 4), 'c'); /* index 之后的字节不动 */
    jccstr_delete(s);

    /* index == len 只放终止符，不压缩 index 之后的残留 */
    s = jccstr_newWithSize(8);
    CHECK(jccstr_setContent(s, "ab", 2) == s);
    *jccstr_charAt(s, 3) = 'Z';
    CHECK(jccstr_endAt(s, 2) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 2);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "ab"), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 3), 'Z');
    jccstr_delete(s);
}

static void test_clear(void) {
    CHECK(jccstr_clear(NULL) == NULL);

    jc_czyString s = jccstr_newFrom("hello", 5);
    CHECK(jccstr_clear(s) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 0);
    CHECK_EQ_INT(jccstr_getCapacity(s), 6);
    CHECK_EQ_INT(jccstr_viewAt(s, 0), '\0');
    CHECK(jccstr_isEmpty(s));
    jccstr_delete(s);

    /* cap 不变，残留不动 */
    s = jccstr_newWithSize(8);
    CHECK(jccstr_setContent(s, "hi", 2) == s);
    *jccstr_charAt(s, 5) = 'R';
    CHECK(jccstr_clear(s) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 0);
    CHECK_EQ_INT(jccstr_getCapacity(s), 8);
    CHECK_EQ_INT(jccstr_viewAt(s, 0), '\0');
    CHECK_EQ_INT(jccstr_viewAt(s, 5), 'R');
    jccstr_delete(s);
}

/* ------------------------------------------------------------------ 删除 */

static void test_removeAt(void) {
    CHECK(jccstr_removeAt(NULL, 0) == NULL);

    /* index == len：不删除终止符，直接返回 */
    jc_czyString s = jccstr_newFrom("abc", 3);
    CHECK(jccstr_removeAt(s, 3) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 3);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "abc"), 0);
    jccstr_delete(s);

    /* index < len：左移一位，len-- */
    s = jccstr_newFrom("abc", 3);
    CHECK(jccstr_removeAt(s, 1) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 2);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "ac"), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 2), '\0');
    jccstr_delete(s);

    s = jccstr_newFrom("abc", 3);
    CHECK(jccstr_removeAt(s, 0) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 2);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "bc"), 0);
    jccstr_delete(s);

    /* index > len：按 buffer 语义搬残留，len 与字符串不变 */
    s = jccstr_newWithSize(12);
    CHECK(jccstr_setContent(s, "abc", 3) == s);
    *jccstr_charAt(s, 5) = 'X';
    *jccstr_charAt(s, 6) = 'Y';
    *jccstr_charAt(s, 7) = 'Z';
    CHECK(jccstr_removeAt(s, 5) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 3);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "abc"), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 5), 'Y');
    CHECK_EQ_INT(jccstr_viewAt(s, 6), 'Z');
    jccstr_delete(s);
}

static void test_removeInRange(void) {
    CHECK(jccstr_removeInRange(NULL, 0, 1) == NULL);

    /* from == to：空区间，内容不变 */
    jc_czyString s = jccstr_newFrom("abcdef", 6);
    CHECK(jccstr_removeInRange(s, 2, 2) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 6);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "abcdef"), 0);
    jccstr_delete(s);

    /* from <= len 且 to <= len：删除 [from, to)，len -= to - from */
    s = jccstr_newFrom("abcdef", 6);
    CHECK(jccstr_removeInRange(s, 1, 3) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 4);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "adef"), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 4), '\0');
    jccstr_delete(s);

    /* from <= len 且 to > len：等价于从 from 截断到末尾 */
    s = jccstr_newFrom("abcdef", 6);
    CHECK(jccstr_removeInRange(s, 3, 100) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 3);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "abc"), 0);
    jccstr_delete(s);

    s = jccstr_newFrom("abc", 3);
    CHECK(jccstr_removeInRange(s, 3, 5) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 3);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "abc"), 0);
    jccstr_delete(s);

    /* from > len：按 buffer 语义把 [to, cap) 左移到 from，len 不变 */
    s = jccstr_newWithSize(16);
    CHECK(jccstr_setContent(s, "abc", 3) == s);
    *jccstr_charAt(s, 6) = 'A';
    *jccstr_charAt(s, 7) = 'B';
    *jccstr_charAt(s, 8) = 'C';
    *jccstr_charAt(s, 9) = 'D';
    CHECK(jccstr_removeInRange(s, 5, 7) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 3);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "abc"), 0);
    /* [to, cap) 从下标 7（'B'）开始左移：下标 5 <- 'B'，下标 6 <- 'C' */
    CHECK_EQ_INT(jccstr_viewAt(s, 5), 'B');
    CHECK_EQ_INT(jccstr_viewAt(s, 6), 'C');
    jccstr_delete(s);
}

/* ------------------------------------------------------------------ 插入 */

static void test_insertAt(void) {
    CHECK(jccstr_insertAt(NULL, 0, 'x') == NULL);

    /* index <= len：右移 [index, len]（含终止符），len++ */
    jc_czyString s = jccstr_newFrom("abc", 3);
    CHECK(jccstr_insertAt(s, 1, 'X') == s);
    CHECK_EQ_INT(jccstr_getLength(s), 4);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "aXbc"), 0);
    jccstr_delete(s);

    /* index == len：content 非 '\0' 时 len 加一 */
    s = jccstr_newFrom("abc", 3);
    CHECK(jccstr_insertAt(s, 3, 'Z') == s);
    CHECK_EQ_INT(jccstr_getLength(s), 4);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "abcZ"), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 4), '\0');
    jccstr_delete(s);

    /* index <= len 且 content == '\0'：len = index，原内容右移后成为残留 */
    s = jccstr_newFrom("abc", 3);
    CHECK(jccstr_insertAt(s, 1, '\0') == s);
    CHECK_EQ_INT(jccstr_getLength(s), 1);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "a"), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 1), '\0');
    CHECK_EQ_INT(jccstr_viewAt(s, 2), 'b');
    CHECK_EQ_INT(jccstr_viewAt(s, 4), '\0');
    jccstr_delete(s);

    /* index == len 且 content == '\0'：len 不变 */
    s = jccstr_newFrom("abc", 3);
    CHECK(jccstr_insertAt(s, 3, '\0') == s);
    CHECK_EQ_INT(jccstr_getLength(s), 3);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "abc"), 0);
    jccstr_delete(s);

    /* index > len：只写 buffer，不搬、不改 len */
    s = jccstr_newWithSize(10);
    *jccstr_charAt(s, 5) = 'R';
    CHECK(jccstr_insertAt(s, 4, 'Q') == s);
    CHECK_EQ_INT(jccstr_getLength(s), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 4), 'Q');
    CHECK_EQ_INT(jccstr_viewAt(s, 5), 'R');
    CHECK_EQ_INT(jccstr_viewAt(s, 0), '\0');
    jccstr_delete(s);
}

static void test_insertBytes(void) {
    CHECK(jccstr_insertBytes(NULL, 0, "x", 1) == NULL);

    /* length == 0：返回原实例，内容不变 */
    jc_czyString s = jccstr_newFrom("abc", 3);
    CHECK(jccstr_insertBytes(s, 1, "XY", 0) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 3);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "abc"), 0);
    jccstr_delete(s);

    /* index <= len，content 无 '\0'：整段插入，len += length */
    s = jccstr_newFrom("abc", 3);
    CHECK(jccstr_insertBytes(s, 1, "XY", 2) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 5);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "aXYbc"), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 5), '\0');
    jccstr_delete(s);

    /* index == len 也是普通插入 */
    s = jccstr_newFrom("abc", 3);
    CHECK(jccstr_insertBytes(s, 3, "XY", 2) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 5);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "abcXY"), 0);
    jccstr_delete(s);

    /* content 含 '\0'：len = index + 第一个 '\0' 的偏移；其后是残留 */
    s = jccstr_newFrom("abc", 3);
    CHECK(jccstr_insertBytes(s, 1, "X\0Y", 3) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 2);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "aX"), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 2), '\0');
    CHECK_EQ_INT(jccstr_viewAt(s, 3), 'Y');
    CHECK_EQ_INT(jccstr_viewAt(s, 4), 'b');
    CHECK_EQ_INT(jccstr_viewAt(s, 5), 'c');
    jccstr_delete(s);

    /* index > len：buffer 语义，不搬、不改 len，content 中的 '\0' 也不影响 len */
    s = jccstr_newWithSize(12);
    CHECK(jccstr_insertBytes(s, 4, "ABCD", 4) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 4), 'A');
    CHECK_EQ_INT(jccstr_viewAt(s, 7), 'D');
    CHECK_EQ_INT(jccstr_viewAt(s, 0), '\0');
    CHECK(jccstr_insertBytes(s, 8, "Q\0R", 3) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 8), 'Q');
    CHECK_EQ_INT(jccstr_viewAt(s, 9), '\0');
    CHECK_EQ_INT(jccstr_viewAt(s, 10), 'R');
    jccstr_delete(s);

    /* 溢出保护：length 过大、index + length 不可表示时原样返回 */
    s = jccstr_newWithSize(8);
    CHECK(jccstr_insertBytes(s, 0, "x", SIZE_MAX) == s);
    CHECK_EQ_INT(jccstr_getCapacity(s), 8);
    CHECK_EQ_INT(jccstr_getLength(s), 0);
    CHECK(jccstr_insertBytes(s, SIZE_MAX, "x", 2) == s);
    CHECK_EQ_INT(jccstr_getCapacity(s), 8);
    CHECK_EQ_INT(jccstr_getLength(s), 0);
    jccstr_delete(s);
}

/* ------------------------------------------------------------------ 整体替换 */

static void test_setContent(void) {
    CHECK(jccstr_setContent(NULL, "x", 1) == NULL);

    jc_czyString s = jccstr_newFrom("hello", 5);
    CHECK(jccstr_setContent(s, "world", 5) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 5);
    CHECK_EQ_INT(jccstr_getCapacity(s), 6);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "world"), 0);

    /* length == 0：返回原实例，内容不变 */
    CHECK(jccstr_setContent(s, "ab", 0) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 5);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "world"), 0);
    jccstr_delete(s);

    /* 扩容：length >= cap 时扩到 length + 1 */
    s = jccstr_newFrom("hi", 2);
    CHECK(jccstr_setContent(s, "abcdef", 6) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 6);
    CHECK_EQ_INT(jccstr_getCapacity(s), 7);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "abcdef"), 0);
    jccstr_delete(s);

    /* 缩短：cap 不变，buffer[length] = '\0' */
    s = jccstr_newFrom("hello", 5);
    CHECK(jccstr_setContent(s, "ab", 2) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 2);
    CHECK_EQ_INT(jccstr_getCapacity(s), 6);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "ab"), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 2), '\0');
    jccstr_delete(s);

    /* 文档注明：当前实现不扫描 '\0'，len 直接设为 length，会违反 len == strlen */
    s = jccstr_newWithSize(8);
    CHECK(jccstr_setContent(s, "a\0b", 3) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 3);
    CHECK_EQ_INT(jccstr_viewAt(s, 0), 'a');
    CHECK_EQ_INT(jccstr_viewAt(s, 1), '\0');
    CHECK_EQ_INT(jccstr_viewAt(s, 2), 'b');
    CHECK_EQ_INT(strlen(jccstr_viewBuffer(s)), 1);
    jccstr_delete(s);

    /* length == SIZE_MAX：返回原实例 */
    s = jccstr_newWithSize(8);
    CHECK(jccstr_setContent(s, "x", SIZE_MAX) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 0);
    CHECK_EQ_INT(jccstr_getCapacity(s), 8);
    jccstr_delete(s);
}

/* ------------------------------------------------------------------ 容量 */

static void test_reserve(void) {
    CHECK(jccstr_reserve(NULL, 8) == NULL);

    /* 只增不减 */
    jc_czyString s = jccstr_newFrom("hi", 2);
    CHECK(jccstr_reserve(s, 16) == s);
    CHECK_EQ_INT(jccstr_getCapacity(s), 16);
    CHECK_EQ_INT(jccstr_getLength(s), 2);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "hi"), 0);
    CHECK(jccstr_reserve(s, 4) == s);
    CHECK_EQ_INT(jccstr_getCapacity(s), 16);
    CHECK(jccstr_reserve(s, 16) == s);
    CHECK_EQ_INT(jccstr_getCapacity(s), 16);
    jccstr_delete(s);

    /* 扩容时内容和残留不变 */
    s = jccstr_newWithSize(8);
    CHECK(jccstr_setContent(s, "ab", 2) == s);
    *jccstr_charAt(s, 5) = 'R';
    CHECK(jccstr_reserve(s, 32) == s);
    CHECK_EQ_INT(jccstr_getCapacity(s), 32);
    CHECK_EQ_INT(jccstr_getLength(s), 2);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "ab"), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 5), 'R');
    jccstr_delete(s);
}

static void test_shrinkToFit(void) {
    CHECK(jccstr_shrinkToFit(NULL) == NULL);

    /* 收缩到 len + 1，丢弃残留 */
    jc_czyString s = jccstr_newWithSize(32);
    CHECK(jccstr_setContent(s, "hello", 5) == s);
    CHECK(jccstr_shrinkToFit(s) == s);
    CHECK_EQ_INT(jccstr_getCapacity(s), 6);
    CHECK_EQ_INT(jccstr_getLength(s), 5);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "hello"), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 5), '\0');
    jccstr_delete(s);

    /* 已经贴合时 cap 不变 */
    s = jccstr_newFrom("abc", 3);
    CHECK(jccstr_shrinkToFit(s) == s);
    CHECK_EQ_INT(jccstr_getCapacity(s), 4);
    CHECK_EQ_INT(jccstr_getLength(s), 3);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "abc"), 0);
    jccstr_delete(s);

    /* 空串收缩到 cap = 1 */
    s = jccstr_new();
    CHECK(jccstr_shrinkToFit(s) == s);
    CHECK_EQ_INT(jccstr_getCapacity(s), 1);
    CHECK_EQ_INT(jccstr_getLength(s), 0);
    jccstr_delete(s);
}

static void test_reallocate(void) {
    CHECK(jccstr_reallocate(NULL, 8) == NULL);

    /* capacity > len：内容不变，残留保留 */
    jc_czyString s = jccstr_newWithSize(8);
    CHECK(jccstr_setContent(s, "ab", 2) == s);
    *jccstr_charAt(s, 5) = 'R';
    CHECK(jccstr_reallocate(s, 16) == s);
    CHECK_EQ_INT(jccstr_getCapacity(s), 16);
    CHECK_EQ_INT(jccstr_getLength(s), 2);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "ab"), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 5), 'R');
    jccstr_delete(s);

    /* len >= capacity：截断到 capacity - 1 并补 '\0' */
    s = jccstr_newFrom("hello", 5);
    CHECK(jccstr_reallocate(s, 3) == s);
    CHECK_EQ_INT(jccstr_getCapacity(s), 3);
    CHECK_EQ_INT(jccstr_getLength(s), 2);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "he"), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 2), '\0');
    jccstr_delete(s);

    /* capacity == len 同样截断到 capacity - 1 */
    s = jccstr_newFrom("hello", 5);
    CHECK(jccstr_reallocate(s, 5) == s);
    CHECK_EQ_INT(jccstr_getCapacity(s), 5);
    CHECK_EQ_INT(jccstr_getLength(s), 4);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "hell"), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 4), '\0');
    jccstr_delete(s);

    /* 扩容且 len < capacity：长度和内容不变 */
    s = jccstr_newFrom("hello", 5);
    CHECK(jccstr_reallocate(s, 10) == s);
    CHECK_EQ_INT(jccstr_getCapacity(s), 10);
    CHECK_EQ_INT(jccstr_getLength(s), 5);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "hello"), 0);
    jccstr_delete(s);
}

/* ------------------------------------------------------------------ 克隆 */

static void test_clone(void) {
    CHECK(jccstr_clone(NULL) == NULL);

    jc_czyString s = jccstr_newFrom("hello", 5);
    jc_czyString c = jccstr_clone(s);
    CHECK(c != NULL);
    CHECK(c != s);
    CHECK_EQ_INT(jccstr_getLength(c), 5);
    CHECK_EQ_INT(jccstr_getCapacity(c), 6);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(c), "hello"), 0);
    /* 新实例的 buffer 独立：改原实例不影响克隆 */
    CHECK(jccstr_changeAt(s, 0, 'H') == s);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(c), "hello"), 0);
    jccstr_delete(c);
    jccstr_delete(s);

    /* clone 复制完整 cap，包括残留 */
    s = jccstr_newWithSize(8);
    CHECK(jccstr_setContent(s, "hi", 2) == s);
    *jccstr_charAt(s, 5) = 'R';
    c = jccstr_clone(s);
    CHECK(c != NULL);
    CHECK_EQ_INT(jccstr_getLength(c), 2);
    CHECK_EQ_INT(jccstr_getCapacity(c), 8);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(c), "hi"), 0);
    CHECK_EQ_INT(jccstr_viewAt(c, 5), 'R');
    jccstr_delete(c);
    jccstr_delete(s);

    /* 空串克隆 */
    s = jccstr_new();
    c = jccstr_clone(s);
    CHECK(c != NULL);
    CHECK_EQ_INT(jccstr_getLength(c), 0);
    CHECK_EQ_INT(jccstr_getCapacity(c), 1);
    CHECK_EQ_INT(jccstr_viewAt(c, 0), '\0');
    jccstr_delete(c);
    jccstr_delete(s);
}

/* ------------------------------------------------------------------ 追加与拼接 */

static void test_appendBytes(void) {
    CHECK(jccstr_appendBytes(NULL, "x", 1) == NULL);

    /* length == 0：返回原实例，内容不变 */
    jc_czyString s = jccstr_newFrom("abc", 3);
    CHECK(jccstr_appendBytes(s, "XYZ", 0) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 3);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "abc"), 0);
    jccstr_delete(s);

    s = jccstr_newFrom("hello", 5);
    CHECK(jccstr_appendBytes(s, ", world", 7) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 12);
    CHECK_EQ_INT(jccstr_getCapacity(s), 13);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "hello, world"), 0);
    jccstr_delete(s);

    /* 从 cap = 1 的空实例开始逐字节追加 */
    s = jccstr_new();
    const char* word = "hello";
    for (size_t i = 0; i < 5; ++i) {
        jccstr_appendBytes(s, word + i, 1);
    }
    CHECK_EQ_INT(jccstr_getLength(s), 5);
    CHECK(strcmp(jccstr_viewBuffer(s), "hello") == 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 5), '\0');
    CHECK(jccstr_getCapacity(s) >= 6);
    jccstr_delete(s);

    /* content 含 '\0'：len 只推进到 '\0'，其后字节是残留 */
    s = jccstr_newFrom("ab", 2);
    CHECK(jccstr_appendBytes(s, "X\0YZ", 4) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 3);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "abX"), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 3), '\0');
    CHECK_EQ_INT(jccstr_viewAt(s, 4), 'Y');
    CHECK_EQ_INT(jccstr_viewAt(s, 5), 'Z');
    jccstr_delete(s);

    /* 长度溢出：原样返回 */
    s = jccstr_newWithSize(8);
    CHECK(jccstr_appendBytes(s, "x", SIZE_MAX) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 0);
    CHECK_EQ_INT(jccstr_getCapacity(s), 8);
    jccstr_delete(s);
}

static void test_append(void) {
    /* str == NULL 返回 NULL */
    jc_czyString a = jccstr_newFrom("abc", 3);
    jc_czyString e = jccstr_new();
    CHECK(jccstr_append(NULL, a) == NULL);

    /* other->len == 0 返回 str */
    CHECK(jccstr_append(a, e) == a);
    CHECK_EQ_INT(jccstr_getLength(a), 3);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(a), "abc"), 0);
    jccstr_delete(e);
    jccstr_delete(a);

    /* 普通拼接：other 不变，只拷贝 [0, other->len) */
    jc_czyString s = jccstr_newFrom("foo", 3);
    jc_czyString other = jccstr_newFrom("bar", 3);
    CHECK(jccstr_append(s, other) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 6);
    CHECK_EQ_INT(jccstr_getCapacity(s), 7);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "foobar"), 0);
    CHECK_EQ_INT(jccstr_getLength(other), 3);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(other), "bar"), 0);
    jccstr_delete(other);
    jccstr_delete(s);

    /* 允许自拼接 */
    s = jccstr_newFrom("ab", 2);
    CHECK(jccstr_append(s, s) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 4);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "abab"), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 4), '\0');
    jccstr_delete(s);

    /* other 被 charAt 写坏（含内嵌 '\0'）：追加部分在第一个 '\0' 处截断 */
    s = jccstr_newFrom("X", 1);
    other = jccstr_newFrom("abc", 3);
    *jccstr_charAt(other, 1) = '\0';
    CHECK(jccstr_append(s, other) == s);
    CHECK_EQ_INT(jccstr_getLength(s), 2);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(s), "Xa"), 0);
    CHECK_EQ_INT(jccstr_viewAt(s, 2), '\0');
    CHECK_EQ_INT(jccstr_viewAt(s, 3), 'c');
    CHECK_EQ_INT(jccstr_getLength(other), 3);
    jccstr_delete(other);
    jccstr_delete(s);
}

static void test_concat(void) {
    CHECK(jccstr_concat(NULL, NULL) == NULL);

    jc_czyString a = jccstr_newFrom("foo", 3);
    jc_czyString b = jccstr_newFrom("bar", 3);
    CHECK(jccstr_concat(NULL, b) == NULL);
    CHECK(jccstr_concat(a, NULL) == NULL);

    jc_czyString c = jccstr_concat(a, b);
    CHECK(c != NULL);
    CHECK(c != a);
    CHECK(c != b);
    CHECK_EQ_INT(jccstr_getLength(c), 6);
    CHECK_EQ_INT(jccstr_getCapacity(c), 7);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(c), "foobar"), 0);
    CHECK_EQ_INT(jccstr_getLength(a), 3);
    CHECK_EQ_INT(jccstr_getLength(b), 3);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(a), "foo"), 0);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(b), "bar"), 0);
    jccstr_delete(c);
    jccstr_delete(b);
    jccstr_delete(a);

    /* 空串 + 非空串 */
    a = jccstr_new();
    b = jccstr_newFrom("abc", 3);
    c = jccstr_concat(a, b);
    CHECK(c != NULL);
    CHECK_EQ_INT(jccstr_getLength(c), 3);
    CHECK_EQ_INT(jccstr_getCapacity(c), 4);
    CHECK_EQ_INT(strcmp(jccstr_viewBuffer(c), "abc"), 0);
    jccstr_delete(c);
    jccstr_delete(b);
    jccstr_delete(a);

    /* 两个空串：cap = 1 */
    a = jccstr_new();
    b = jccstr_new();
    c = jccstr_concat(a, b);
    CHECK(c != NULL);
    CHECK_EQ_INT(jccstr_getLength(c), 0);
    CHECK_EQ_INT(jccstr_getCapacity(c), 1);
    CHECK_EQ_INT(jccstr_viewAt(c, 0), '\0');
    jccstr_delete(c);
    jccstr_delete(b);
    jccstr_delete(a);

    /* 依赖 len；含内嵌 '\0' 时不截断，len 可能大于 strlen */
    a = jccstr_newFrom("ab", 2);
    *jccstr_charAt(a, 1) = '\0';
    b = jccstr_newFrom("cd", 2);
    c = jccstr_concat(a, b);
    CHECK(c != NULL);
    CHECK_EQ_INT(jccstr_getLength(c), 4);
    CHECK_EQ_INT(jccstr_viewAt(c, 0), 'a');
    CHECK_EQ_INT(jccstr_viewAt(c, 1), '\0');
    CHECK_EQ_INT(jccstr_viewAt(c, 2), 'c');
    CHECK_EQ_INT(jccstr_viewAt(c, 3), 'd');
    CHECK_EQ_INT(jccstr_viewAt(c, 4), '\0');
    CHECK_EQ_INT(strlen(jccstr_viewBuffer(c)), 1);
    jccstr_delete(c);
    jccstr_delete(b);
    jccstr_delete(a);
}

/* ------------------------------------------------------------------ 比较 */

static void test_equals(void) {
    jc_czyString a = jccstr_newFrom("hello", 5);
    jc_czyString b = jccstr_newFrom("hello", 5);
    jc_czyString c = jccstr_newFrom("world", 5);
    jc_czyString d = jccstr_newFrom("hell", 4);
    jc_czyString e1 = jccstr_new();
    jc_czyString e2 = jccstr_new();

    CHECK(jccstr_equals(NULL, NULL));
    CHECK(!jccstr_equals(NULL, a));
    CHECK(!jccstr_equals(a, NULL));
    CHECK(jccstr_equals(a, a));
    CHECK(jccstr_equals(a, b));
    CHECK(!jccstr_equals(a, c));
    CHECK(!jccstr_equals(a, d));
    CHECK(jccstr_equals(e1, e2));

    jccstr_delete(e2);
    jccstr_delete(e1);
    jccstr_delete(d);
    jccstr_delete(c);
    jccstr_delete(b);
    jccstr_delete(a);
}

static void test_equalsBytes(void) {
    jc_czyString a = jccstr_newFrom("hello", 5);
    jc_czyString e = jccstr_new();

    /* 两个 NULL 相等（即使 length 非 0）；一方 NULL 不等 */
    CHECK(jccstr_equalsBytes(NULL, NULL, 0));
    CHECK(jccstr_equalsBytes(NULL, NULL, 5));
    CHECK(!jccstr_equalsBytes(NULL, "x", 1));
    CHECK(!jccstr_equalsBytes(a, NULL, 0));

    CHECK(jccstr_equalsBytes(a, "hello", 5));
    /* content 可以指向 self->buffer（不使用地址比较） */
    CHECK(jccstr_equalsBytes(a, jccstr_viewBuffer(a), 5));

    /* len 必须先相等 */
    CHECK(!jccstr_equalsBytes(a, "hello", 4));
    CHECK(!jccstr_equalsBytes(a, "hellp", 5));

    /* length == 0：只要求 self 也空 */
    CHECK(jccstr_equalsBytes(e, "", 0));
    CHECK(!jccstr_equalsBytes(a, "hello", 0));

    jccstr_delete(e);
    jccstr_delete(a);
}

/* -------------------------------------------------- isEmpty / isBlank（头文件接口） */

static void test_empty_and_blank(void) {
    jc_czyString e = jccstr_new();
    jc_czyString x = jccstr_newFrom("x", 1);
    jc_czyString spaces = jccstr_newFrom(" \t\r\n\v\f", 6);
    jc_czyString padded = jccstr_newFrom(" a ", 3);

    CHECK(jccstr_isEmpty(e));
    CHECK(jccstr_isBlank(e));
    CHECK(!jccstr_isEmpty(x));
    CHECK(!jccstr_isBlank(x));
    CHECK(!jccstr_isEmpty(spaces));
    CHECK(jccstr_isBlank(spaces));
    CHECK(!jccstr_isBlank(padded));

    /* 与 String 模块一致：NULL 视为空/空白 */
    CHECK(jccstr_isEmpty(NULL));
    CHECK(jccstr_isBlank(NULL));

    /* clear 后为空 */
    CHECK(jccstr_clear(x) == x);
    CHECK(jccstr_isEmpty(x));
    CHECK(jccstr_isBlank(x));

    jccstr_delete(padded);
    jccstr_delete(spaces);
    jccstr_delete(x);
    jccstr_delete(e);
}

/* ------------------------------------------------------------------ main */

int main(void) {
    dc_start();

    test_new_and_newWithSize();
    test_newFrom();
    test_views_and_queries();
    test_toCharArray();
    test_charAt_buffer_semantics();
    test_changeAt();
    test_changeFrom();
    test_endAt();
    test_clear();
    test_removeAt();
    test_removeInRange();
    test_insertAt();
    test_insertBytes();
    test_setContent();
    test_reserve();
    test_shrinkToFit();
    test_reallocate();
    test_clone();
    test_appendBytes();
    test_append();
    test_concat();
    test_equals();
    test_equalsBytes();
    test_empty_and_blank();

    printf("\n[crazyString] 检查结束：%d 个失败\n", g_fail);
    return dc_report("crazyString");
}
