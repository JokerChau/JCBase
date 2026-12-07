/*
 * MutableString 独立 double 测试。
 *
 * 断言依据：docs/MutableString.md 与 docs/MutableStringSemantics.md。
 * 不复制 test/test_mutable_string.c 的用例内容，只复用 double_check.h 的设施。
 *
 * 覆盖约定：
 *   - docs/MutableString.md 列出的每个公开接口至少一次；
 *   - 三种“空”（NULL 实例 / buffer 为 NULL / 内容为空）、单字符、边界与越界索引；
 *   - 追加导致多次扩容；viewBuffer 的内容与失效语义；
 *   - 原地修改类接口的返回值以及失败时内容不变；
 *   - 每个创建出来的 jc_MutableString 都 jcms_delete，String 实例都 jcstr_delete。
 *
 * 说明：测试中的 CHECK / CHECK_EQ_INT 都位于顶层执行路径（循环内先累计、
 * 循环后只断言一次），因此“源码中 CHECK/CHECK_EQ_INT 的出现次数”就是
 * 运行时执行的检查项总数。
 */

#include "double_check.h"
#include "../JCBase/JC_MutableString.h"
#include "../JCBase/JC_String.h"

#include <stdlib.h>
#include <string.h>
#include <limits.h>

/* ---------------------------------------------------------------- 辅助函数 */

static bool content_is(const JC_MutableString* ms, const char* expected) {
    return jcms_equalsWithCh(ms, expected);
}

static void delete_split(jc_MutableString* parts, size_t count) {
    for (size_t i = 0; i < count; ++i) {
        jcms_delete(parts[i]);
    }
    free(parts);
}

/* 合法的空串实例，状态被 sub 系列改成 INVALID_START / INVALID_END 等 */
static jc_MutableString make_invalid_start_instance(void) {
    jc_MutableString src = jcms_newFrom("abc");
    jc_MutableString bad = jcms_subInLengthFrontWithInst(src, 99, 2);
    jcms_delete(src);
    return bad;
}

static jc_MutableString make_invalid_end_instance(void) {
    jc_MutableString src = jcms_newFrom("abc");
    jc_MutableString bad = jcms_subInLengthBackWithInst(src, 99, 2);
    jcms_delete(src);
    return bad;
}

static jc_MutableString make_invalid_index_instance(void) {
    jc_MutableString src = jcms_newFrom("abc");
    jc_MutableString bad = jcms_subInRangeWithInst(src, 2, 1);
    jcms_delete(src);
    return bad;
}

/* ---------------------------------------------------------------- 构造/析构 */

static void test_constructors(void) {
    jc_MutableString a = jcms_new();
    CHECK(a != NULL);
    CHECK_EQ_INT(jcms_getStatus(a), JC_MS__AVAILABLE);
    CHECK_EQ_INT(jcms_getLength(a), 0);
    CHECK(jcms_viewBuffer(a) != NULL);
    CHECK(jcms_viewBuffer(a) != NULL && jcms_viewBuffer(a)[0] == '\0');
    CHECK(jcms_isEmpty(a));
    jcms_delete(a);

    jc_MutableString nb = jcms_newFrom(NULL);
    CHECK(nb != NULL);
    CHECK_EQ_INT(jcms_getStatus(nb), JC_MS__NULL_BUFFER);
    CHECK_EQ_INT(jcms_getLength(nb), 0);
    CHECK(jcms_viewBuffer(nb) == NULL);
    CHECK(jcms_isEmpty(nb));
    jcms_delete(nb);

    jc_MutableString e = jcms_newFrom("");
    CHECK(e != NULL);
    CHECK_EQ_INT(jcms_getStatus(e), JC_MS__AVAILABLE);
    CHECK_EQ_INT(jcms_getLength(e), 0);
    CHECK(jcms_viewBuffer(e) != NULL);
    CHECK(jcms_isEmpty(e));
    jcms_delete(e);

    jc_MutableString one = jcms_newFrom("A");
    CHECK(one != NULL);
    CHECK_EQ_INT(jcms_getStatus(one), JC_MS__AVAILABLE);
    CHECK_EQ_INT(jcms_getLength(one), 1);
    CHECK(content_is(one, "A"));
    jcms_delete(one);

    jc_MutableString s = jcms_newFrom("Hello world");
    CHECK(s != NULL);
    CHECK_EQ_INT(jcms_getStatus(s), JC_MS__AVAILABLE);
    CHECK_EQ_INT(jcms_getLength(s), 11);
    CHECK(content_is(s, "Hello world"));
    const char* view = jcms_viewBuffer(s);
    CHECK(view != NULL && strcmp(view, "Hello world") == 0);
    jcms_delete(s);

    /* newFrom 复制内容，不接管调用者的字符数组 */
    char mutable_src[] = "copy";
    jc_MutableString copied = jcms_newFrom(mutable_src);
    CHECK(copied != NULL);
    mutable_src[0] = 'X';
    CHECK(content_is(copied, "copy"));
    jcms_delete(copied);

    jcms_delete(NULL); /* 文档：delete(NULL) 直接返回，不得崩溃 */
}

/* ------------------------------------------------------------ 查询与视图 */

static void test_query_and_view(void) {
    CHECK_EQ_INT(jcms_getStatus(NULL), JC_MS__NULL);
    CHECK_EQ_INT(jcms_getLength(NULL), 0);
    CHECK(jcms_viewBuffer(NULL) == NULL);

    jc_MutableString a = jcms_newFrom("hello");
    const char* v1 = jcms_viewBuffer(a);
    const char* v2 = jcms_viewBuffer(a);
    CHECK(v1 != NULL && v2 != NULL && v1 == v2);
    CHECK(strcmp(v1, "hello") == 0);
    CHECK_EQ_INT(jcms_getStatus(a), JC_MS__AVAILABLE);
    CHECK_EQ_INT(jcms_getLength(a), 5);

    /* viewBuffer 是内部指针，不是副本 */
    char* copy = jcms_toCharArray(a);
    CHECK(copy != NULL);
    CHECK(copy != v1);
    CHECK(strcmp(copy, "hello") == 0);
    copy[0] = 'H';
    CHECK(content_is(a, "hello"));
    free(copy);

    /* 原地 setContent 后，重新取得的视图反映新内容 */
    CHECK_EQ_INT(jcms_setContent(a, "world"), JC_MS__SUCCESSFUL_OP);
    const char* v3 = jcms_viewBuffer(a);
    CHECK(v3 != NULL && strcmp(v3, "world") == 0);
    CHECK_EQ_INT(jcms_getLength(a), 5);

    /* 追加到超过初始容量，旧视图按文档可能失效（不再解引用），新视图必须正确 */
    char big[601];
    memset(big, 'z', 600);
    big[600] = '\0';
    CHECK_EQ_INT(jcms_setContent(a, big), JC_MS__SUCCESSFUL_OP);
    const char* v4 = jcms_viewBuffer(a);
    CHECK(v4 != NULL && strcmp(v4, big) == 0);
    CHECK_EQ_INT(jcms_getLength(a), 600);

    char extra[301];
    memset(extra, 'y', 300);
    extra[300] = '\0';
    CHECK_EQ_INT(jcms_appendWithCh(a, extra), JC_MS__SUCCESSFUL_OP);
    const char* v5 = jcms_viewBuffer(a);
    CHECK(v5 != NULL);
    CHECK_EQ_INT(jcms_getLength(a), 900);
    CHECK(v5 != NULL && v5[0] == 'z' && v5[599] == 'z' && v5[600] == 'y' && v5[899] == 'y');
    jcms_delete(a);

    jc_MutableString nb = jcms_newFrom(NULL);
    CHECK(jcms_viewBuffer(nb) == NULL);
    jcms_delete(nb);
}

/* ------------------------------------------------------------- setContent */

static void test_set_content(void) {
    CHECK_EQ_INT(jcms_setContent(NULL, "x"), JC_MS__NULL);

    jc_MutableString nb = jcms_newFrom(NULL);
    CHECK_EQ_INT(jcms_setContent(nb, "x"), JC_MS__NULL_BUFFER);
    CHECK_EQ_INT(jcms_getStatus(nb), JC_MS__NULL_BUFFER);
    jcms_delete(nb);

    jc_MutableString a = jcms_newFrom("hello");
    CHECK_EQ_INT(jcms_setContent(a, "world"), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcms_getLength(a), 5);
    CHECK(content_is(a, "world"));
    CHECK_EQ_INT(jcms_getStatus(a), JC_MS__AVAILABLE);

    CHECK_EQ_INT(jcms_setContent(a, "A"), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcms_getLength(a), 1);
    CHECK(content_is(a, "A"));

    /* content 为 NULL 表示清空：buffer 保留、cap 不变 */
    CHECK_EQ_INT(jcms_setContent(a, NULL), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcms_getLength(a), 0);
    CHECK(content_is(a, ""));
    CHECK(jcms_viewBuffer(a) != NULL);

    /* 扩容路径 */
    char big[501];
    memset(big, 'q', 500);
    big[500] = '\0';
    CHECK_EQ_INT(jcms_setContent(a, big), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcms_getLength(a), 500);
    CHECK(content_is(a, big));

    /* 收缩路径 */
    CHECK_EQ_INT(jcms_setContent(a, ""), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcms_getLength(a), 0);
    CHECK(jcms_isEmpty(a));
    jcms_delete(a);

    /* 非 AVAILABLE 状态：返回该状态 */
    jc_MutableString bad = make_invalid_start_instance();
    CHECK_EQ_INT(jcms_getStatus(bad), JC_MS__INVALID_START);
    CHECK_EQ_INT(jcms_setContent(bad, "x"), JC_MS__INVALID_START);
    CHECK_EQ_INT(jcms_getLength(bad), 0);
    jcms_delete(bad);
}

/* --------------------------------------------------------------- changeAt */

static void test_change_at(void) {
    CHECK_EQ_INT(jcms_changeAt(NULL, 0, 'x'), JC_MS__NULL);

    jc_MutableString nb = jcms_newFrom(NULL);
    CHECK_EQ_INT(jcms_changeAt(nb, 0, 'x'), JC_MS__NULL_BUFFER);
    jcms_delete(nb);

    jc_MutableString a = jcms_newFrom("hello");
    CHECK_EQ_INT(jcms_changeAt(a, 1, 'a'), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "hallo"));
    CHECK_EQ_INT(jcms_getLength(a), 5);
    CHECK_EQ_INT(jcms_changeAt(a, 0, 'H'), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcms_changeAt(a, 4, 'O'), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "HallO"));
    CHECK_EQ_INT(jcms_changeAt(a, 5, '!'), JC_MS__INDEX_OUT_OF_BOUNDS);
    CHECK(content_is(a, "HallO"));
    CHECK_EQ_INT(jcms_changeAt(a, (size_t)-1, '!'), JC_MS__INDEX_OUT_OF_BOUNDS);
    CHECK_EQ_INT(jcms_changeAt(a, 1, '\0'), JC_MS__INVALID_CHARACTER_FOR_CHANGE);
    CHECK(content_is(a, "HallO"));
    /* 检查顺序：index 在 ch 之前，越界时返回 INDEX_OUT_OF_BOUNDS */
    CHECK_EQ_INT(jcms_changeAt(a, 5, '\0'), JC_MS__INDEX_OUT_OF_BOUNDS);
    jcms_delete(a);

    jc_MutableString one = jcms_newFrom("x");
    CHECK_EQ_INT(jcms_changeAt(one, 0, 'y'), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(one, "y"));
    CHECK_EQ_INT(jcms_changeAt(one, 1, 'z'), JC_MS__INDEX_OUT_OF_BOUNDS);
    jcms_delete(one);

    jc_MutableString bad = make_invalid_start_instance();
    CHECK_EQ_INT(jcms_changeAt(bad, 0, 'x'), JC_MS__INVALID_START);
    jcms_delete(bad);
}

/* ------------------------------------------------------ statusToCharArray */

static void test_status_to_char_array(void) {
    static const int statuses[] = {
        JC_MS__NULL, JC_MS__AVAILABLE, JC_MS__NULL_BUFFER, JC_MS__EMPTY,
        JC_MS__BLANK, JC_MS__INVALID_START, JC_MS__INVALID_END,
        JC_MS__INVALID_INDEX, JC_MS__SUCCESSFUL_OP,
        JC_MS__REALLOCATION_FAILED, JC_MS__ALLOCATION_FAILED,
        JC_MS__PARTIAL_SPLIT, JC_MS__LENGTH_OUT_OF_BOUNDS,
        JC_MS__WITHOUT_CHAR, JC_MS__NO_TARGET_MATCHED, JC_MS__READ_ERROR,
        JC_MS__EOF, JC_MS__INDEX_OUT_OF_BOUNDS,
        JC_MS__INVALID_CHARACTER_FOR_CHANGE, JC_MS__NULL_CHAR,
        JC_MS__INVALID_SOURCE, JC_MS__NULL_ARRAY, JC_MS__NULL_COUNT,
        JC_MS__NULL_RESULT, JC_MS__NULL_TARGET, JC_MS__INVALID_REPLACEMENT,
        JC_MS__NULL_FOLLOWER, JC_MS__NULL_FOLLOWER_BUFFER,
        JC_MS__NULL_RECEIVER, JC_MS__INVALID_FILE_POINTER,
        JC_MS__NULL_INT, JC_MS__OVERFLOW_INT, JC_MS__NOT_INT,
        JC_MS__NULL_LONG, JC_MS__OVERFLOW_LONG, JC_MS__NOT_LONG,
        JC_MS__NULL_LONGLONG, JC_MS__OVERFLOW_LONGLONG,
        JC_MS__NOT_LONGLONG, JC_MS__NULL_FLOAT, JC_MS__OVERFLOW_FLOAT,
        JC_MS__NOT_FLOAT, JC_MS__NULL_DOUBLE, JC_MS__OVERFLOW_DOUBLE,
        JC_MS__NOT_DOUBLE
    };

    int all_non_null = 1;
    size_t count = sizeof(statuses) / sizeof(statuses[0]);
    for (size_t i = 0; i < count; ++i) {
        if (jcms_statusToCharArray(statuses[i]) == NULL) {
            all_non_null = 0;
        }
    }
    CHECK_EQ_INT(all_non_null, 1);
    CHECK(jcms_statusToCharArray(JC_MS__AVAILABLE) != NULL);
    CHECK(strlen(jcms_statusToCharArray(JC_MS__AVAILABLE)) > 0);
    CHECK(strcmp(jcms_statusToCharArray(424242), "Unknown status") == 0);
}

/* ----------------------------------------------------------------- append */

static void test_append(void) {
    CHECK_EQ_INT(jcms_appendWithCh(NULL, "x"), JC_MS__NULL);
    CHECK_EQ_INT(jcms_appendWithInst(NULL, NULL), JC_MS__NULL);

    jc_MutableString a = jcms_new();
    CHECK(a != NULL);
    CHECK_EQ_INT(jcms_appendWithCh(a, "Hello"), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcms_getLength(a), 5);
    CHECK(content_is(a, "Hello"));
    CHECK_EQ_INT(jcms_appendWithCh(a, ""), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcms_getLength(a), 5);
    CHECK_EQ_INT(jcms_appendWithCh(a, " World"), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcms_getLength(a), 11);
    CHECK(content_is(a, "Hello World"));

    jc_MutableString src = jcms_newFrom("!!");
    CHECK_EQ_INT(jcms_appendWithInst(a, src), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "Hello World!!"));
    CHECK(content_is(src, "!!")); /* 追加不改变 src */

    jc_MutableString empty_src = jcms_newFrom("");
    CHECK_EQ_INT(jcms_appendWithInst(a, empty_src), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "Hello World!!"));

    CHECK_EQ_INT(jcms_appendWithCh(a, NULL), JC_MS__NULL_FOLLOWER);
    CHECK_EQ_INT(jcms_appendWithInst(a, NULL), JC_MS__NULL_FOLLOWER);

    jc_MutableString nb = jcms_newFrom(NULL);
    CHECK_EQ_INT(jcms_appendWithInst(a, nb), JC_MS__NULL_FOLLOWER_BUFFER);
    CHECK_EQ_INT(jcms_appendWithInst(nb, NULL), JC_MS__NULL_BUFFER);
    CHECK_EQ_INT(jcms_appendWithInst(nb, src), JC_MS__NULL_BUFFER);
    CHECK_EQ_INT(jcms_appendWithCh(nb, "x"), JC_MS__NULL_BUFFER);
    CHECK_EQ_INT(jcms_appendWithCh(nb, NULL), JC_MS__NULL_BUFFER);
    jcms_delete(nb);

    /* ms 长度为 0 时退化为 setContent */
    jc_MutableString target = jcms_new();
    CHECK_EQ_INT(jcms_appendWithInst(target, src), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(target, "!!"));
    CHECK_EQ_INT(jcms_appendWithCh(target, "?"), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(target, "!!?"));

    /* 自追加：WithInst 允许 */
    jc_MutableString self = jcms_newFrom("ab");
    CHECK_EQ_INT(jcms_appendWithInst(self, self), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(self, "abab"));
    CHECK_EQ_INT(jcms_getLength(self), 4);

    /* 自追加并强制 realloc：验证 appendCore 的二级指针别名处理 */
    jc_MutableString big = jcms_new();
    char half[501];
    char full[1001];
    memset(half, 'x', 500);
    half[500] = '\0';
    memcpy(full, half, 500);
    memcpy(full + 500, half, 500);
    full[1000] = '\0';
    CHECK_EQ_INT(jcms_setContent(big, half), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcms_appendWithInst(big, big), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcms_getLength(big), 1000);
    CHECK(content_is(big, full));

    /* WithCh 拒绝指向自身 buffer 的源，区间为 [buffer, buffer + len] */
    jc_MutableString alias = jcms_newFrom("abcd");
    const char* alias_view = jcms_viewBuffer(alias);
    CHECK_EQ_INT(jcms_appendWithCh(alias, alias_view), JC_MS__INVALID_SOURCE);
    CHECK(content_is(alias, "abcd"));
    CHECK_EQ_INT(jcms_appendWithCh(alias, alias_view + 4), JC_MS__INVALID_SOURCE);
    CHECK(content_is(alias, "abcd"));

    jcms_delete(alias);
    jcms_delete(big);
    jcms_delete(self);
    jcms_delete(target);
    jcms_delete(empty_src);
    jcms_delete(src);
    jcms_delete(a);
}

/* 多次扩容：从 jcms_new 的容量开始逐字符追加到 1000 字节 */
static void test_append_multiple_growth(void) {
    jc_MutableString a = jcms_new();
    char expected[1001];
    int all_ok = 1;

    CHECK(a != NULL);
    for (int i = 0; i < 1000; ++i) {
        char one[2];
        one[0] = (char)('a' + (i % 26));
        one[1] = '\0';
        expected[i] = one[0];
        if (jcms_appendWithCh(a, one) != JC_MS__SUCCESSFUL_OP) {
            all_ok = 0;
        }
    }
    expected[1000] = '\0';

    CHECK_EQ_INT(all_ok, 1);
    CHECK_EQ_INT(jcms_getLength(a), 1000);
    CHECK(content_is(a, expected));
    const char* view = jcms_viewBuffer(a);
    CHECK(view != NULL && strcmp(view, expected) == 0);
    jcms_delete(a);
}

/* ---------------------------------------------------------------- reverse */

static void test_reverse(void) {
    CHECK_EQ_INT(jcms_reverse(NULL), JC_MS__SUCCESSFUL_OP);

    jc_MutableString nb = jcms_newFrom(NULL);
    CHECK_EQ_INT(jcms_reverse(nb), JC_MS__SUCCESSFUL_OP);
    jcms_delete(nb);

    jc_MutableString empty = jcms_newFrom("");
    CHECK_EQ_INT(jcms_reverse(empty), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcms_getLength(empty), 0);
    jcms_delete(empty);

    jc_MutableString one = jcms_newFrom("a");
    CHECK_EQ_INT(jcms_reverse(one), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(one, "a"));
    jcms_delete(one);

    jc_MutableString a = jcms_newFrom("abcde");
    CHECK_EQ_INT(jcms_reverse(a), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "edcba"));
    CHECK_EQ_INT(jcms_getLength(a), 5);
    CHECK_EQ_INT(jcms_reverse(a), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "abcde"));
    jcms_delete(a);

    jc_MutableString p = jcms_newFrom("abba");
    CHECK_EQ_INT(jcms_reverse(p), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(p, "abba"));
    jcms_delete(p);

    /* reverse 不检查 status，只要求 buffer 可读 */
    jc_MutableString bad = make_invalid_start_instance();
    CHECK_EQ_INT(jcms_reverse(bad), JC_MS__SUCCESSFUL_OP);
    jcms_delete(bad);
}

/* ------------------------------------------------------------------ split */

static void test_split(void) {
    CHECK_EQ_INT(jcms_split(NULL, ',', NULL, NULL, false), JC_MS__NULL_ARRAY);

    jc_MutableString a = jcms_newFrom("a,b,c");
    size_t count = 123;
    jc_MutableString* parts = NULL;

    CHECK_EQ_INT(jcms_split(a, ',', NULL, &count, false), JC_MS__NULL_ARRAY);
    CHECK_EQ_INT(count, 123);
    count = 456;
    CHECK_EQ_INT(jcms_split(a, ',', &parts, NULL, false), JC_MS__NULL_COUNT);
    CHECK_EQ_INT(count, 456);
    CHECK(parts == NULL);

    count = 0;
    CHECK_EQ_INT(jcms_split(a, ',', &parts, &count, false), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(count, 3);
    CHECK(parts != NULL);
    CHECK(parts[0] != NULL && content_is(parts[0], "a"));
    CHECK(parts[1] != NULL && content_is(parts[1], "b"));
    CHECK(parts[2] != NULL && content_is(parts[2], "c"));
    CHECK(parts[0] != NULL && jcms_getStatus(parts[0]) == JC_MS__AVAILABLE);
    /* 分割元素是独立实例：改元素不影响原实例 */
    CHECK_EQ_INT(jcms_changeAt(parts[0], 0, 'A'), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "a,b,c"));
    delete_split(parts, count);

    jc_MutableString b = jcms_newFrom("a,,b");
    parts = NULL;
    count = 0;
    CHECK_EQ_INT(jcms_split(b, ',', &parts, &count, false), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(count, 3);
    CHECK(parts[1] != NULL && jcms_getLength(parts[1]) == 0);
    delete_split(parts, count);

    parts = NULL;
    count = 0;
    CHECK_EQ_INT(jcms_split(b, ',', &parts, &count, true), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(count, 2);
    CHECK(parts[0] != NULL && content_is(parts[0], "a"));
    CHECK(parts[1] != NULL && content_is(parts[1], "b"));
    delete_split(parts, count);
    jcms_delete(b);

    jc_MutableString all_empty = jcms_newFrom(",,");
    parts = NULL;
    count = 0;
    CHECK_EQ_INT(jcms_split(all_empty, ',', &parts, &count, true), JC_MS__SUCCESSFUL_OP);
    CHECK(parts == NULL);
    CHECK_EQ_INT(count, 0);
    delete_split(parts, count);
    jcms_delete(all_empty);

    jc_MutableString empty = jcms_newFrom("");
    parts = NULL;
    count = 0;
    CHECK_EQ_INT(jcms_split(empty, ',', &parts, &count, false), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(count, 1);
    CHECK(parts != NULL && parts[0] != NULL && jcms_isEmpty(parts[0]));
    delete_split(parts, count);
    jcms_delete(empty);

    /* ms 为 NULL / buffer 为 NULL：出错码，且出参被重置 */
    jc_MutableString* stale_array = &a;
    count = 99;
    CHECK_EQ_INT(jcms_split(NULL, ',', &stale_array, &count, false), JC_MS__NULL);
    CHECK(stale_array == NULL);
    CHECK_EQ_INT(count, 0);

    jc_MutableString nb = jcms_newFrom(NULL);
    stale_array = &a;
    count = 99;
    CHECK_EQ_INT(jcms_split(nb, ',', &stale_array, &count, false), JC_MS__NULL_BUFFER);
    CHECK(stale_array == NULL);
    CHECK_EQ_INT(count, 0);
    jcms_delete(nb);

    jcms_delete(a);
}

/* ------------------------------------------------------------------- trim */

static void test_trim(void) {
    CHECK_EQ_INT(jcms_trim(NULL, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcms_trimFront(NULL, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcms_trimBack(NULL, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);

    jc_MutableString nb = jcms_newFrom(NULL);
    CHECK_EQ_INT(jcms_trim(nb, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcms_trimFront(nb, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcms_trimBack(nb, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    jcms_delete(nb);

    jc_MutableString empty = jcms_newFrom("");
    CHECK_EQ_INT(jcms_trim(empty, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcms_trimFront(empty, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcms_trimBack(empty, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    jcms_delete(empty);

    jc_MutableString a = jcms_newFrom("  hello  ");
    CHECK_EQ_INT(jcms_trim(a, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "hello"));
    CHECK_EQ_INT(jcms_getLength(a), 5);
    jcms_delete(a);

    jc_MutableString f = jcms_newFrom("  hello  ");
    CHECK_EQ_INT(jcms_trimFront(f, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(f, "hello  "));
    jcms_delete(f);

    jc_MutableString b = jcms_newFrom("  hello  ");
    CHECK_EQ_INT(jcms_trimBack(b, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(b, "  hello"));
    jcms_delete(b);

    jc_MutableString spaces = jcms_newFrom(" \t\n");
    CHECK_EQ_INT(jcms_trim(spaces, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcms_getLength(spaces), 0);
    CHECK(content_is(spaces, ""));
    jcms_delete(spaces);

    jc_MutableString fronts = jcms_newFrom(" \t\n");
    CHECK_EQ_INT(jcms_trimFront(fronts, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcms_getLength(fronts), 0);
    jcms_delete(fronts);

    jc_MutableString backs = jcms_newFrom(" \t\n");
    CHECK_EQ_INT(jcms_trimBack(backs, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcms_getLength(backs), 0);
    jcms_delete(backs);

    jc_MutableString plain = jcms_newFrom("hello");
    CHECK_EQ_INT(jcms_trim(plain, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(plain, "hello"));
    CHECK_EQ_INT(jcms_trimFront(plain, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(plain, "hello"));
    CHECK_EQ_INT(jcms_trimBack(plain, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(plain, "hello"));
    jcms_delete(plain);

    jc_MutableString single = jcms_newFrom(" x ");
    CHECK_EQ_INT(jcms_trim(single, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(single, "x"));
    jcms_delete(single);

    /* trim 系列不检查 status */
    jc_MutableString bad = make_invalid_end_instance();
    CHECK_EQ_INT(jcms_getStatus(bad), JC_MS__INVALID_END);
    CHECK_EQ_INT(jcms_trim(bad, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    jcms_delete(bad);
}

/* ------------------------------------------------------------------ clone */

static void test_clone(void) {
    CHECK(jcms_clone(NULL) == NULL);

    jc_MutableString a = jcms_newFrom("hello");
    jc_MutableString b = jcms_clone(a);
    CHECK(b != NULL);
    CHECK(b != a);
    CHECK_EQ_INT(jcms_getStatus(b), JC_MS__AVAILABLE);
    CHECK_EQ_INT(jcms_getLength(b), 5);
    CHECK(content_is(b, "hello"));
    CHECK_EQ_INT(jcms_changeAt(b, 0, 'H'), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "hello"));
    CHECK(content_is(b, "Hello"));
    jcms_delete(a);
    CHECK(content_is(b, "Hello"));
    jcms_delete(b);

    jc_MutableString empty = jcms_newFrom("");
    jc_MutableString ce = jcms_clone(empty);
    CHECK(ce != NULL);
    CHECK_EQ_INT(jcms_getStatus(ce), JC_MS__AVAILABLE);
    CHECK(jcms_isEmpty(ce));
    jcms_delete(ce);
    jcms_delete(empty);

    jc_MutableString nb = jcms_newFrom(NULL);
    jc_MutableString cnb = jcms_clone(nb);
    CHECK(cnb != NULL);
    CHECK_EQ_INT(jcms_getStatus(cnb), JC_MS__NULL_BUFFER);
    CHECK(jcms_viewBuffer(cnb) == NULL);
    jcms_delete(cnb);
    jcms_delete(nb);
}

/* --------------------------------------------------------------- charAt */

static void test_char_at(void) {
    char ch = 'Z';
    CHECK_EQ_INT(jcms_charAt(NULL, 0, NULL), JC_MS__NULL_CHAR);
    CHECK_EQ_INT(jcms_charAt(NULL, 0, &ch), JC_MS__NULL);
    CHECK_EQ_INT(ch, 'Z');

    jc_MutableString nb = jcms_newFrom(NULL);
    ch = 'Z';
    CHECK_EQ_INT(jcms_charAt(nb, 0, &ch), JC_MS__NULL_BUFFER);
    CHECK_EQ_INT(ch, 'Z');
    jcms_delete(nb);

    jc_MutableString empty = jcms_newFrom("");
    ch = 'Z';
    CHECK_EQ_INT(jcms_charAt(empty, 0, &ch), JC_MS__INDEX_OUT_OF_BOUNDS);
    CHECK_EQ_INT(ch, 'Z');
    jcms_delete(empty);

    jc_MutableString a = jcms_newFrom("hello");
    ch = 0;
    CHECK_EQ_INT(jcms_charAt(a, 0, &ch), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(ch, 'h');
    CHECK_EQ_INT(jcms_charAt(a, 4, &ch), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(ch, 'o');
    ch = 'Z';
    CHECK_EQ_INT(jcms_charAt(a, 5, &ch), JC_MS__INDEX_OUT_OF_BOUNDS);
    CHECK_EQ_INT(ch, 'Z');
    CHECK_EQ_INT(jcms_charAt(a, (size_t)-1, &ch), JC_MS__INDEX_OUT_OF_BOUNDS);
    jcms_delete(a);

    jc_MutableString one = jcms_newFrom("x");
    ch = 0;
    CHECK_EQ_INT(jcms_charAt(one, 0, &ch), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(ch, 'x');
    jcms_delete(one);
}

/* -------------------------------------------------------------- indexOf */

static void test_index_of(void) {
    size_t idx = 777;
    CHECK_EQ_INT(jcms_indexOfFront(NULL, 'a', NULL), JC_MS__NULL_RESULT);
    CHECK_EQ_INT(jcms_indexOfFront(NULL, 'a', &idx), JC_MS__NULL);
    CHECK_EQ_INT(idx, 777);
    CHECK_EQ_INT(jcms_indexOfBack(NULL, 'a', NULL), JC_MS__NULL_RESULT);
    CHECK_EQ_INT(jcms_indexOfBack(NULL, 'a', &idx), JC_MS__NULL);
    CHECK_EQ_INT(idx, 777);

    jc_MutableString nb = jcms_newFrom(NULL);
    idx = 777;
    CHECK_EQ_INT(jcms_indexOfFront(nb, 'a', &idx), JC_MS__NULL_BUFFER);
    CHECK_EQ_INT(idx, 777);
    CHECK_EQ_INT(jcms_indexOfBack(nb, 'a', &idx), JC_MS__NULL_BUFFER);
    CHECK_EQ_INT(idx, 777);
    jcms_delete(nb);

    jc_MutableString a = jcms_newFrom("banana");
    idx = 0;
    CHECK_EQ_INT(jcms_indexOfFront(a, 'n', &idx), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(idx, 2);
    CHECK_EQ_INT(jcms_indexOfFront(a, 'b', &idx), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(idx, 0);
    CHECK_EQ_INT(jcms_indexOfFront(a, 'a', &idx), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(idx, 1);
    idx = 777;
    CHECK_EQ_INT(jcms_indexOfFront(a, 'z', &idx), JC_MS__WITHOUT_CHAR);
    CHECK_EQ_INT(idx, 777);

    idx = 0;
    CHECK_EQ_INT(jcms_indexOfBack(a, 'n', &idx), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(idx, 4);
    CHECK_EQ_INT(jcms_indexOfBack(a, 'b', &idx), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(idx, 0);
    CHECK_EQ_INT(jcms_indexOfBack(a, 'a', &idx), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(idx, 5);
    idx = 777;
    CHECK_EQ_INT(jcms_indexOfBack(a, 'z', &idx), JC_MS__WITHOUT_CHAR);
    CHECK_EQ_INT(idx, 777);
    jcms_delete(a);

    jc_MutableString empty = jcms_newFrom("");
    idx = 777;
    CHECK_EQ_INT(jcms_indexOfFront(empty, 'a', &idx), JC_MS__WITHOUT_CHAR);
    CHECK_EQ_INT(idx, 777);
    CHECK_EQ_INT(jcms_indexOfBack(empty, 'a', &idx), JC_MS__WITHOUT_CHAR);
    CHECK_EQ_INT(idx, 777);
    jcms_delete(empty);

    jc_MutableString hay = jcms_newFrom("hello world");
    jc_MutableString sub = jcms_newFrom("world");
    jc_MutableString empty_sub = jcms_newFrom("");
    jc_MutableString missing = jcms_newFrom("zzz");

    idx = 0;
    CHECK_EQ_INT(jcms_indexOfFrontWithInst(hay, sub, &idx), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(idx, 6);
    CHECK_EQ_INT(jcms_indexOfFrontWithInst(hay, empty_sub, &idx), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(idx, 11);
    idx = 777;
    CHECK_EQ_INT(jcms_indexOfFrontWithInst(hay, missing, &idx), JC_MS__WITHOUT_CHAR);
    CHECK_EQ_INT(idx, 777);
    CHECK_EQ_INT(jcms_indexOfFrontWithInst(hay, NULL, &idx), JC_MS__NULL);
    CHECK_EQ_INT(jcms_indexOfFrontWithInst(NULL, sub, &idx), JC_MS__NULL);
    CHECK_EQ_INT(jcms_indexOfFrontWithInst(hay, sub, NULL), JC_MS__NULL_RESULT);

    idx = 0;
    CHECK_EQ_INT(jcms_indexOfFrontWithCh(hay, "world", &idx), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(idx, 6);
    CHECK_EQ_INT(jcms_indexOfFrontWithCh(hay, "", &idx), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(idx, 11);
    idx = 777;
    CHECK_EQ_INT(jcms_indexOfFrontWithCh(hay, "zzz", &idx), JC_MS__WITHOUT_CHAR);
    CHECK_EQ_INT(idx, 777);
    CHECK_EQ_INT(jcms_indexOfFrontWithCh(hay, NULL, &idx), JC_MS__NULL_BUFFER);
    CHECK_EQ_INT(jcms_indexOfFrontWithCh(NULL, "x", &idx), JC_MS__NULL);
    CHECK_EQ_INT(jcms_indexOfFrontWithCh(hay, "x", NULL), JC_MS__NULL_RESULT);

    jc_MutableString nb2 = jcms_newFrom(NULL);
    idx = 777;
    CHECK_EQ_INT(jcms_indexOfFrontWithInst(nb2, sub, &idx), JC_MS__NULL_BUFFER);
    CHECK_EQ_INT(jcms_indexOfFrontWithInst(hay, nb2, &idx), JC_MS__NULL_BUFFER);
    CHECK_EQ_INT(jcms_indexOfFrontWithCh(nb2, "x", &idx), JC_MS__NULL_BUFFER);
    CHECK_EQ_INT(idx, 777);
    jcms_delete(nb2);

    jcms_delete(missing);
    jcms_delete(empty_sub);
    jcms_delete(sub);
    jcms_delete(hay);
}

/* ------------------------------------------------------------- sub (inst) */

static void test_sub_inst(void) {
    CHECK(jcms_subInLengthFrontWithInst(NULL, 0, 1) == NULL);
    CHECK(jcms_subInLengthBackWithInst(NULL, 0, 1) == NULL);
    CHECK(jcms_subInRangeWithInst(NULL, 0, 1) == NULL);

    jc_MutableString nb = jcms_newFrom(NULL);
    jc_MutableString s1 = jcms_subInLengthFrontWithInst(nb, 0, 1);
    CHECK(s1 != NULL);
    CHECK_EQ_INT(jcms_getStatus(s1), JC_MS__NULL_BUFFER);
    jcms_delete(s1);
    jc_MutableString s2 = jcms_subInLengthBackWithInst(nb, 0, 1);
    CHECK(s2 != NULL);
    CHECK_EQ_INT(jcms_getStatus(s2), JC_MS__NULL_BUFFER);
    jcms_delete(s2);
    jc_MutableString s3 = jcms_subInRangeWithInst(nb, 0, 1);
    CHECK(s3 != NULL);
    CHECK_EQ_INT(jcms_getStatus(s3), JC_MS__NULL_BUFFER);
    jcms_delete(s3);
    jcms_delete(nb);

    jc_MutableString a = jcms_newFrom("hello world");

    jc_MutableString f = jcms_subInLengthFrontWithInst(a, 6, 5);
    CHECK(f != NULL);
    CHECK_EQ_INT(jcms_getStatus(f), JC_MS__AVAILABLE);
    CHECK(content_is(f, "world"));
    CHECK_EQ_INT(jcms_getLength(f), 5);
    jcms_delete(f);

    f = jcms_subInLengthFrontWithInst(a, 6, 100);
    CHECK(f != NULL);
    CHECK(content_is(f, "world"));
    jcms_delete(f);

    /* length 为 0 时不检查 start */
    f = jcms_subInLengthFrontWithInst(a, 99, 0);
    CHECK(f != NULL);
    CHECK_EQ_INT(jcms_getStatus(f), JC_MS__AVAILABLE);
    CHECK(jcms_isEmpty(f));
    jcms_delete(f);

    f = jcms_subInLengthFrontWithInst(a, 99, 2);
    CHECK(f != NULL);
    CHECK_EQ_INT(jcms_getStatus(f), JC_MS__INVALID_START);
    CHECK(jcms_isEmpty(f));
    jcms_delete(f);

    f = jcms_subInLengthFrontWithInst(a, 0, 1);
    CHECK(f != NULL);
    CHECK(content_is(f, "h"));
    jcms_delete(f);

    jc_MutableString b = jcms_subInLengthBackWithInst(a, 10, 5);
    CHECK(b != NULL);
    CHECK(content_is(b, "world"));
    CHECK_EQ_INT(jcms_getStatus(b), JC_MS__AVAILABLE);
    jcms_delete(b);

    /* length 超过 end + 1 时截断到开头 */
    b = jcms_subInLengthBackWithInst(a, 1, 100);
    CHECK(b != NULL);
    CHECK(content_is(b, "he"));
    jcms_delete(b);

    b = jcms_subInLengthBackWithInst(a, 99, 0);
    CHECK(b != NULL);
    CHECK_EQ_INT(jcms_getStatus(b), JC_MS__AVAILABLE);
    CHECK(jcms_isEmpty(b));
    jcms_delete(b);

    b = jcms_subInLengthBackWithInst(a, 99, 2);
    CHECK(b != NULL);
    CHECK_EQ_INT(jcms_getStatus(b), JC_MS__INVALID_END);
    jcms_delete(b);

    jc_MutableString r = jcms_subInRangeWithInst(a, 6, 11);
    CHECK(r != NULL);
    CHECK(content_is(r, "world"));
    CHECK_EQ_INT(jcms_getStatus(r), JC_MS__AVAILABLE);
    jcms_delete(r);

    r = jcms_subInRangeWithInst(a, 3, 8);
    CHECK(r != NULL);
    CHECK(content_is(r, "lo wo"));
    jcms_delete(r);

    r = jcms_subInRangeWithInst(a, 5, 5);
    CHECK(r != NULL);
    CHECK_EQ_INT(jcms_getStatus(r), JC_MS__AVAILABLE);
    CHECK(jcms_isEmpty(r));
    jcms_delete(r);

    r = jcms_subInRangeWithInst(a, 6, 5);
    CHECK(r != NULL);
    CHECK_EQ_INT(jcms_getStatus(r), JC_MS__INVALID_INDEX);
    CHECK(jcms_isEmpty(r));
    jcms_delete(r);

    r = jcms_subInRangeWithInst(a, 1, 99);
    CHECK(r != NULL);
    CHECK_EQ_INT(jcms_getStatus(r), JC_MS__INDEX_OUT_OF_BOUNDS);
    CHECK(jcms_isEmpty(r));
    jcms_delete(r);

    r = jcms_subInRangeWithInst(a, 99, 100);
    CHECK(r != NULL);
    CHECK_EQ_INT(jcms_getStatus(r), JC_MS__INDEX_OUT_OF_BOUNDS);
    jcms_delete(r);

    r = jcms_subInRangeWithInst(a, 1, 1);
    CHECK(r != NULL);
    CHECK(jcms_isEmpty(r));
    jcms_delete(r);

    /* sub 系列返回新实例，不修改原实例 */
    CHECK(content_is(a, "hello world"));

    /* 子串是深拷贝：删除原实例后仍可用 */
    jc_MutableString copy = jcms_subInLengthFrontWithInst(a, 0, 5);
    CHECK(copy != NULL);
    jcms_delete(a);
    CHECK(content_is(copy, "hello"));
    CHECK_EQ_INT(jcms_getLength(copy), 5);
    jcms_delete(copy);
}

/* --------------------------------------------------------------- sub (ch) */

static void test_sub_ch(void) {
    jc_MutableString s = jcms_subInLengthFrontWithCh(NULL, 0, 1);
    CHECK(s != NULL);
    CHECK_EQ_INT(jcms_getStatus(s), JC_MS__NULL_BUFFER);
    jcms_delete(s);

    s = jcms_subInLengthBackWithCh(NULL, 0, 1);
    CHECK(s != NULL);
    CHECK_EQ_INT(jcms_getStatus(s), JC_MS__NULL_BUFFER);
    jcms_delete(s);

    s = jcms_subInRangeWithCh(NULL, 0, 1);
    CHECK(s != NULL);
    CHECK_EQ_INT(jcms_getStatus(s), JC_MS__NULL_BUFFER);
    jcms_delete(s);

    s = jcms_subInLengthFrontWithCh("hello world", 6, 5);
    CHECK(s != NULL);
    CHECK(content_is(s, "world"));
    CHECK_EQ_INT(jcms_getStatus(s), JC_MS__AVAILABLE);
    jcms_delete(s);

    s = jcms_subInLengthFrontWithCh("hello world", 6, 100);
    CHECK(s != NULL);
    CHECK(content_is(s, "world"));
    jcms_delete(s);

    s = jcms_subInLengthFrontWithCh("hello world", 99, 0);
    CHECK(s != NULL);
    CHECK_EQ_INT(jcms_getStatus(s), JC_MS__AVAILABLE);
    CHECK(jcms_isEmpty(s));
    jcms_delete(s);

    s = jcms_subInLengthFrontWithCh("hello world", 99, 2);
    CHECK(s != NULL);
    CHECK_EQ_INT(jcms_getStatus(s), JC_MS__INVALID_START);
    jcms_delete(s);

    s = jcms_subInLengthFrontWithCh("", 99, 2);
    CHECK(s != NULL);
    CHECK_EQ_INT(jcms_getStatus(s), JC_MS__AVAILABLE);
    CHECK(jcms_isEmpty(s));
    jcms_delete(s);

    s = jcms_subInLengthBackWithCh("hello world", 10, 5);
    CHECK(s != NULL);
    CHECK(content_is(s, "world"));
    jcms_delete(s);

    s = jcms_subInLengthBackWithCh("hello world", 1, 100);
    CHECK(s != NULL);
    CHECK(content_is(s, "he"));
    jcms_delete(s);

    s = jcms_subInLengthBackWithCh("hello world", 99, 0);
    CHECK(s != NULL);
    CHECK_EQ_INT(jcms_getStatus(s), JC_MS__AVAILABLE);
    CHECK(jcms_isEmpty(s));
    jcms_delete(s);

    s = jcms_subInLengthBackWithCh("hello world", 99, 2);
    CHECK(s != NULL);
    CHECK_EQ_INT(jcms_getStatus(s), JC_MS__INVALID_END);
    jcms_delete(s);

    s = jcms_subInRangeWithCh("hello world", 6, 11);
    CHECK(s != NULL);
    CHECK(content_is(s, "world"));
    jcms_delete(s);

    s = jcms_subInRangeWithCh("hello world", 3, 8);
    CHECK(s != NULL);
    CHECK(content_is(s, "lo wo"));
    jcms_delete(s);

    s = jcms_subInRangeWithCh("hello world", 6, 5);
    CHECK(s != NULL);
    CHECK_EQ_INT(jcms_getStatus(s), JC_MS__INVALID_INDEX);
    jcms_delete(s);

    s = jcms_subInRangeWithCh("hello world", 1, 99);
    CHECK(s != NULL);
    CHECK_EQ_INT(jcms_getStatus(s), JC_MS__INDEX_OUT_OF_BOUNDS);
    jcms_delete(s);

    s = jcms_subInRangeWithCh("", 5, 9);
    CHECK(s != NULL);
    CHECK_EQ_INT(jcms_getStatus(s), JC_MS__AVAILABLE);
    CHECK(jcms_isEmpty(s));
    jcms_delete(s);
}

/* -------------------------------------------------------- replaceFirst */

static void test_replace_first(void) {
    CHECK_EQ_INT(jcms_replaceFirstWithCh(NULL, "x", "y"), JC_MS__NULL);
    CHECK_EQ_INT(jcms_replaceFirstWithInst(NULL, "x", NULL), JC_MS__NULL);

    jc_MutableString nb = jcms_newFrom(NULL);
    CHECK_EQ_INT(jcms_replaceFirstWithCh(nb, "x", "y"), JC_MS__NULL_BUFFER);
    CHECK_EQ_INT(jcms_replaceFirstWithInst(nb, "x", NULL), JC_MS__NULL_BUFFER);
    jcms_delete(nb);

    jc_MutableString bad = make_invalid_index_instance();
    CHECK_EQ_INT(jcms_getStatus(bad), JC_MS__INVALID_INDEX);
    CHECK_EQ_INT(jcms_replaceFirstWithCh(bad, "x", "y"), JC_MS__INVALID_INDEX);
    jcms_delete(bad);

    jc_MutableString a = jcms_newFrom("a-b-c");
    CHECK_EQ_INT(jcms_replaceFirstWithCh(a, "-", "X"), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "aXb-c"));
    CHECK_EQ_INT(jcms_getLength(a), 5);

    jc_MutableString rep = jcms_newFrom("YZ");
    CHECK_EQ_INT(jcms_replaceFirstWithInst(a, "X", rep), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "aYZb-c"));
    CHECK(content_is(rep, "YZ"));
    jcms_delete(rep);

    CHECK_EQ_INT(jcms_replaceFirstWithCh(a, "zzz", "!"), JC_MS__NO_TARGET_MATCHED);
    CHECK(content_is(a, "aYZb-c"));
    CHECK_EQ_INT(jcms_replaceFirstWithCh(a, NULL, "!"), JC_MS__NULL_TARGET);
    CHECK(content_is(a, "aYZb-c"));
    CHECK_EQ_INT(jcms_replaceFirstWithCh(a, "b", NULL), JC_MS__INVALID_REPLACEMENT);
    CHECK(content_is(a, "aYZb-c"));

    /* 替换为更长 / 更短 / 空串 */
    CHECK_EQ_INT(jcms_replaceFirstWithCh(a, "b", "BBB"), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "aYZBBB-c"));
    CHECK_EQ_INT(jcms_replaceFirstWithCh(a, "BBB", ""), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "aYZ-c"));

    /* 非空内容 + 空 target：末尾追加 */
    CHECK_EQ_INT(jcms_replaceFirstWithCh(a, "", "++"), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "aYZ-c++"));

    /* 自替换（replacement 指向自身 buffer）被拒绝，ms 不变 */
    const char* self_repl = jcms_viewBuffer(a);
    CHECK_EQ_INT(jcms_replaceFirstWithCh(a, "a", self_repl), JC_MS__INVALID_REPLACEMENT);
    CHECK(content_is(a, "aYZ-c++"));
    CHECK_EQ_INT(jcms_replaceFirstWithInst(a, "a", a), JC_MS__INVALID_REPLACEMENT);
    CHECK(content_is(a, "aYZ-c++"));

    jc_MutableString nb2 = jcms_newFrom(NULL);
    CHECK_EQ_INT(jcms_replaceFirstWithInst(a, "a", nb2), JC_MS__INVALID_REPLACEMENT);
    CHECK_EQ_INT(jcms_replaceFirstWithInst(a, "a", NULL), JC_MS__INVALID_REPLACEMENT);
    jcms_delete(nb2);
    jcms_delete(a);

    /* 空内容 + 空 target：整体设为 replacement */
    jc_MutableString e = jcms_newFrom("");
    CHECK_EQ_INT(jcms_replaceFirstWithCh(e, "", "abc"), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(e, "abc"));
    jcms_delete(e);

    e = jcms_newFrom("");
    CHECK_EQ_INT(jcms_replaceFirstWithCh(e, "a", "b"), JC_MS__NO_TARGET_MATCHED);
    CHECK(content_is(e, ""));
    CHECK_EQ_INT(jcms_replaceFirstWithCh(e, "", ""), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(e, ""));
    jcms_delete(e);

    jc_MutableString single = jcms_newFrom("x");
    CHECK_EQ_INT(jcms_replaceFirstWithCh(single, "x", "abc"), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(single, "abc"));
    jcms_delete(single);
}

/* ---------------------------------------------------------- replaceAll */

static void test_replace_all(void) {
    CHECK_EQ_INT(jcms_replaceAllWithCh(NULL, "x", "y"), JC_MS__NULL);
    CHECK_EQ_INT(jcms_replaceAllWithInst(NULL, "x", NULL), JC_MS__NULL);

    jc_MutableString nb = jcms_newFrom(NULL);
    CHECK_EQ_INT(jcms_replaceAllWithCh(nb, "x", "y"), JC_MS__NULL_BUFFER);
    CHECK_EQ_INT(jcms_replaceAllWithInst(nb, "x", NULL), JC_MS__NULL_BUFFER);
    jcms_delete(nb);

    jc_MutableString bad = make_invalid_start_instance();
    CHECK_EQ_INT(jcms_replaceAllWithCh(bad, "x", "y"), JC_MS__INVALID_START);
    jcms_delete(bad);

    jc_MutableString a = jcms_newFrom("a-b-c");
    CHECK_EQ_INT(jcms_replaceAllWithCh(a, "-", "X"), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "aXbXc"));
    CHECK_EQ_INT(jcms_getLength(a), 5);

    jc_MutableString rep = jcms_newFrom("QQ");
    CHECK_EQ_INT(jcms_replaceAllWithInst(a, "X", rep), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "aQQbQQc"));
    CHECK(content_is(rep, "QQ"));
    jcms_delete(rep);

    CHECK_EQ_INT(jcms_replaceAllWithCh(a, "zzz", "!"), JC_MS__NO_TARGET_MATCHED);
    CHECK(content_is(a, "aQQbQQc"));
    CHECK_EQ_INT(jcms_replaceAllWithCh(a, NULL, "!"), JC_MS__NULL_TARGET);
    CHECK(content_is(a, "aQQbQQc"));
    CHECK_EQ_INT(jcms_replaceAllWithCh(a, "Q", NULL), JC_MS__INVALID_REPLACEMENT);
    CHECK(content_is(a, "aQQbQQc"));

    CHECK_EQ_INT(jcms_replaceAllWithCh(a, "QQ", "Z"), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "aZbZc"));
    CHECK_EQ_INT(jcms_replaceAllWithCh(a, "Z", ""), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "abc"));
    jcms_delete(a);

    /* 不重叠匹配：aaa 中把 aa 换成 X，得到 Xa */
    a = jcms_newFrom("aaa");
    CHECK_EQ_INT(jcms_replaceAllWithCh(a, "aa", "X"), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "Xa"));

    /* 非空内容 + 空 target：末尾追加 */
    CHECK_EQ_INT(jcms_replaceAllWithCh(a, "", "+"), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "Xa+"));

    /* 自替换被拒绝，ms 不变 */
    const char* self_repl = jcms_viewBuffer(a);
    CHECK_EQ_INT(jcms_replaceAllWithCh(a, "X", self_repl), JC_MS__INVALID_REPLACEMENT);
    CHECK(content_is(a, "Xa+"));
    CHECK_EQ_INT(jcms_replaceAllWithInst(a, "X", a), JC_MS__INVALID_REPLACEMENT);
    CHECK(content_is(a, "Xa+"));

    jc_MutableString nb2 = jcms_newFrom(NULL);
    CHECK_EQ_INT(jcms_replaceAllWithInst(a, "a", nb2), JC_MS__INVALID_REPLACEMENT);
    jcms_delete(nb2);
    jcms_delete(a);

    /* 空内容 + 空 target：整体设为 replacement */
    jc_MutableString e = jcms_newFrom("");
    CHECK_EQ_INT(jcms_replaceAllWithCh(e, "", "abc"), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(e, "abc"));
    jcms_delete(e);

    e = jcms_newFrom("");
    CHECK_EQ_INT(jcms_replaceAllWithCh(e, "a", "b"), JC_MS__NO_TARGET_MATCHED);
    CHECK(content_is(e, ""));
    jcms_delete(e);

    jc_MutableString single = jcms_newFrom("x");
    CHECK_EQ_INT(jcms_replaceAllWithCh(single, "x", "yz"), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(single, "yz"));
    jcms_delete(single);
}

/* --------------------------------------------------------- start/endWith */

static void test_start_end(void) {
    CHECK(!jcms_startWithCh(NULL, "a"));
    CHECK(!jcms_endWithCh(NULL, "a"));
    CHECK(!jcms_startWithInst(NULL, NULL));
    CHECK(!jcms_endWithInst(NULL, NULL));

    jc_MutableString nb = jcms_newFrom(NULL);
    CHECK(!jcms_startWithCh(nb, "a"));
    CHECK(!jcms_endWithCh(nb, "a"));
    CHECK(!jcms_startWithCh(nb, ""));
    CHECK(!jcms_endWithCh(nb, ""));
    jcms_delete(nb);

    jc_MutableString a = jcms_newFrom("hello world");
    CHECK(jcms_startWithCh(a, "hello"));
    CHECK(!jcms_startWithCh(a, "world"));
    CHECK(jcms_startWithCh(a, ""));
    CHECK(jcms_startWithCh(a, "hello world"));
    CHECK(!jcms_startWithCh(a, "hello world!"));
    CHECK(!jcms_startWithCh(a, NULL));
    CHECK(jcms_endWithCh(a, "world"));
    CHECK(!jcms_endWithCh(a, "hello"));
    CHECK(jcms_endWithCh(a, ""));
    CHECK(jcms_endWithCh(a, "hello world"));
    CHECK(!jcms_endWithCh(a, "hello world!"));
    CHECK(!jcms_endWithCh(a, NULL));

    jc_MutableString p = jcms_newFrom("hello");
    jc_MutableString s = jcms_newFrom("world");
    jc_MutableString empty = jcms_newFrom("");
    jc_MutableString nb2 = jcms_newFrom(NULL);
    CHECK(jcms_startWithInst(a, p));
    CHECK(!jcms_startWithInst(a, s));
    CHECK(jcms_startWithInst(a, empty));
    CHECK(!jcms_startWithInst(a, NULL));
    CHECK(!jcms_startWithInst(a, nb2));
    CHECK(!jcms_startWithInst(NULL, p));
    CHECK(jcms_endWithInst(a, s));
    CHECK(!jcms_endWithInst(a, p));
    CHECK(jcms_endWithInst(a, empty));
    CHECK(!jcms_endWithInst(a, NULL));
    CHECK(!jcms_endWithInst(a, nb2));
    CHECK(!jcms_endWithInst(NULL, s));

    jcms_delete(nb2);
    jcms_delete(empty);
    jcms_delete(s);
    jcms_delete(p);
    jcms_delete(a);
}

/* --------------------------------------------------------- isEmpty/isBlank */

static void test_empty_blank(void) {
    CHECK(jcms_isEmpty(NULL));
    CHECK(jcms_isBlank(NULL, JC_SPACE_ASCII));

    jc_MutableString nb = jcms_newFrom(NULL);
    CHECK(jcms_isEmpty(nb));
    CHECK(jcms_isBlank(nb, JC_SPACE_ASCII));
    jcms_delete(nb);

    jc_MutableString empty = jcms_newFrom("");
    CHECK(jcms_isEmpty(empty));
    CHECK(jcms_isBlank(empty, JC_SPACE_ASCII));
    jcms_delete(empty);

    jc_MutableString one = jcms_newFrom("x");
    CHECK(!jcms_isEmpty(one));
    CHECK(!jcms_isBlank(one, JC_SPACE_ASCII));
    jcms_delete(one);

    jc_MutableString spaces = jcms_newFrom(" \t\n");
    CHECK(!jcms_isEmpty(spaces));
    CHECK(jcms_isBlank(spaces, JC_SPACE_ASCII));
    jcms_delete(spaces);

    jc_MutableString mixed = jcms_newFrom(" a ");
    CHECK(!jcms_isBlank(mixed, JC_SPACE_ASCII));
    jcms_delete(mixed);

    jcms_delete(NULL); /* 再次确认 delete(NULL) 安全 */
    CHECK(jcms_isEmpty(NULL));
}

/* --------------------------------------------------------------- equals */

static void test_equals(void) {
    jc_MutableString a = jcms_newFrom("abc");
    jc_MutableString b = jcms_newFrom("abc");
    jc_MutableString c = jcms_newFrom("abd");
    jc_MutableString e1 = jcms_newFrom("");
    jc_MutableString e2 = jcms_newFrom("");
    jc_MutableString nb = jcms_newFrom(NULL);
    jc_MutableString nb2 = jcms_newFrom(NULL);
    jc_MutableString upper = jcms_newFrom("AbC");
    jc_MutableString lower = jcms_newFrom("aBc");

    CHECK(jcms_equalsWithInst(a, b));
    CHECK(!jcms_equalsWithInst(a, c));
    CHECK(jcms_equalsWithInst(NULL, NULL));
    CHECK(!jcms_equalsWithInst(a, NULL));
    CHECK(!jcms_equalsWithInst(NULL, a));
    CHECK(jcms_equalsWithInst(nb, nb2));
    CHECK(!jcms_equalsWithInst(a, nb));
    CHECK(!jcms_equalsWithInst(nb, a));
    CHECK(jcms_equalsWithInst(e1, e2));
    CHECK(!jcms_equalsWithInst(e1, a));
    CHECK(!jcms_equalsWithInst(a, e1));
    CHECK(!jcms_equalsWithInst(nb, e1));
    CHECK(!jcms_equalsWithInst(e1, nb));

    CHECK(!jcms_equalsWithCh(NULL, "abc"));
    CHECK(jcms_equalsWithCh(nb, NULL));
    CHECK(!jcms_equalsWithCh(nb, "x"));
    CHECK(!jcms_equalsWithCh(a, NULL));
    CHECK(jcms_equalsWithCh(e1, ""));
    CHECK(!jcms_equalsWithCh(e1, "x"));
    CHECK(!jcms_equalsWithCh(a, ""));
    CHECK(jcms_equalsWithCh(a, "abc"));
    CHECK(!jcms_equalsWithCh(a, "abd"));

    CHECK(jcms_equalsIgnoreCaseWithInst(upper, lower, JC_SPACE_ASCII));
    CHECK(!jcms_equalsIgnoreCaseWithInst(a, c, JC_SPACE_ASCII));
    CHECK(jcms_equalsIgnoreCaseWithInst(NULL, NULL, JC_SPACE_ASCII));
    CHECK(!jcms_equalsIgnoreCaseWithInst(upper, NULL, JC_SPACE_ASCII));
    CHECK(jcms_equalsIgnoreCaseWithInst(nb, nb2, JC_SPACE_ASCII));
    CHECK(!jcms_equalsIgnoreCaseWithInst(nb, e1, JC_SPACE_ASCII));
    CHECK(jcms_equalsIgnoreCaseWithCh(upper, "aBc", JC_SPACE_ASCII));
    CHECK(!jcms_equalsIgnoreCaseWithCh(upper, "aBcd", JC_SPACE_ASCII));
    CHECK(!jcms_equalsIgnoreCaseWithCh(NULL, "aBc", JC_SPACE_ASCII));
    CHECK(jcms_equalsIgnoreCaseWithCh(nb, NULL, JC_SPACE_ASCII));
    CHECK(jcms_equalsIgnoreCaseWithCh(e1, "", JC_SPACE_ASCII));

    jcms_delete(lower);
    jcms_delete(upper);
    jcms_delete(nb2);
    jcms_delete(nb);
    jcms_delete(e2);
    jcms_delete(e1);
    jcms_delete(c);
    jcms_delete(b);
    jcms_delete(a);
}

/* -------------------------------------------------------------- contains */

static void test_contains(void) {
    jc_MutableString hay = jcms_newFrom("hello world");
    jc_MutableString yes = jcms_newFrom("world");
    jc_MutableString no = jcms_newFrom("zzz");
    jc_MutableString empty_needle = jcms_newFrom("");
    jc_MutableString upper_needle = jcms_newFrom("WORLD");
    jc_MutableString lower_needle = jcms_newFrom("world");
    jc_MutableString nb = jcms_newFrom(NULL);
    jc_MutableString nb2 = jcms_newFrom(NULL);

    CHECK(jcms_containsWithInst(hay, yes));
    CHECK(!jcms_containsWithInst(hay, no));
    CHECK(jcms_containsWithInst(hay, empty_needle));
    CHECK(jcms_containsWithInst(NULL, NULL));
    CHECK(!jcms_containsWithInst(hay, NULL));
    CHECK(!jcms_containsWithInst(NULL, hay));
    CHECK(jcms_containsWithInst(nb, nb2));
    CHECK(!jcms_containsWithInst(hay, nb));
    CHECK(!jcms_containsWithInst(nb, hay));

    CHECK(jcms_containsWithCh(hay, "world"));
    CHECK(!jcms_containsWithCh(hay, "zzz"));
    CHECK(jcms_containsWithCh(hay, ""));
    CHECK(!jcms_containsWithCh(NULL, "x"));
    CHECK(jcms_containsWithCh(nb, NULL));
    CHECK(!jcms_containsWithCh(nb, "x"));

    CHECK(jcms_containsIgnoreCaseWithInst(hay, upper_needle, JC_SPACE_ASCII));
    CHECK(jcms_containsIgnoreCaseWithInst(hay, lower_needle, JC_SPACE_ASCII));
    CHECK(!jcms_containsIgnoreCaseWithInst(hay, no, JC_SPACE_ASCII));
    CHECK(jcms_containsIgnoreCaseWithInst(hay, empty_needle, JC_SPACE_ASCII));
    CHECK(!jcms_containsIgnoreCaseWithInst(hay, NULL, JC_SPACE_ASCII));

    CHECK(jcms_containsIgnoreCaseWithCh(hay, "WORLD", JC_SPACE_ASCII));
    CHECK(!jcms_containsIgnoreCaseWithCh(hay, "WORLDZ", JC_SPACE_ASCII));
    CHECK(jcms_containsIgnoreCaseWithCh(hay, "", JC_SPACE_ASCII));
    CHECK(!jcms_containsIgnoreCaseWithCh(NULL, "x", JC_SPACE_ASCII));
    CHECK(jcms_containsIgnoreCaseWithCh(nb, NULL, JC_SPACE_ASCII));

    jcms_delete(nb2);
    jcms_delete(nb);
    jcms_delete(lower_needle);
    jcms_delete(upper_needle);
    jcms_delete(empty_needle);
    jcms_delete(no);
    jcms_delete(yes);
    jcms_delete(hay);
}

/* --------------------------------------------------------------- compare */

static void test_compare(void) {
    jc_MutableString a = jcms_newFrom("abc");
    jc_MutableString b = jcms_newFrom("abc");
    jc_MutableString c = jcms_newFrom("abd");
    jc_MutableString nb = jcms_newFrom(NULL);
    jc_MutableString nb2 = jcms_newFrom(NULL);
    jc_MutableString upper = jcms_newFrom("AbC");
    jc_MutableString lower = jcms_newFrom("aBc");

    int r = 123;
    CHECK_EQ_INT(jcms_compareWithInst(a, b, NULL), JC_MS__NULL_RECEIVER);
    CHECK_EQ_INT(jcms_compareWithInst(NULL, NULL, &r), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(r, 0);
    r = 123;
    CHECK_EQ_INT(jcms_compareWithInst(a, NULL, &r), JC_MS__NULL);
    CHECK_EQ_INT(r, 123);
    r = 123;
    CHECK_EQ_INT(jcms_compareWithInst(NULL, a, &r), JC_MS__NULL);
    CHECK_EQ_INT(r, 123);
    CHECK_EQ_INT(jcms_compareWithInst(nb, nb2, &r), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(r, 0);
    r = 123;
    CHECK_EQ_INT(jcms_compareWithInst(a, nb, &r), JC_MS__NULL_BUFFER);
    CHECK_EQ_INT(r, 123);
    CHECK_EQ_INT(jcms_compareWithInst(a, b, &r), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(r, 0);
    CHECK_EQ_INT(jcms_compareWithInst(a, c, &r), JC_MS__SUCCESSFUL_OP);
    CHECK(r < 0);
    CHECK_EQ_INT(jcms_compareWithInst(c, a, &r), JC_MS__SUCCESSFUL_OP);
    CHECK(r > 0);

    CHECK_EQ_INT(jcms_compareIgnoreCaseWithInst(upper, lower, &r, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(r, 0);
    CHECK_EQ_INT(jcms_compareIgnoreCaseWithInst(upper, NULL, &r, JC_SPACE_ASCII), JC_MS__NULL);
    CHECK_EQ_INT(jcms_compareIgnoreCaseWithInst(NULL, NULL, &r, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(r, 0);

    CHECK_EQ_INT(jcms_compareWithCh(a, NULL, NULL), JC_MS__NULL_RECEIVER);
    CHECK_EQ_INT(jcms_compareWithCh(a, "abc", &r), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(r, 0);
    CHECK_EQ_INT(jcms_compareWithCh(a, "abd", &r), JC_MS__SUCCESSFUL_OP);
    CHECK(r < 0);
    r = 123;
    CHECK_EQ_INT(jcms_compareWithCh(NULL, "abc", &r), JC_MS__NULL);
    CHECK_EQ_INT(r, 123);
    CHECK_EQ_INT(jcms_compareWithCh(nb, NULL, &r), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(r, 0);
    r = 123;
    CHECK_EQ_INT(jcms_compareWithCh(nb, "x", &r), JC_MS__NULL_BUFFER);
    CHECK_EQ_INT(r, 123);
    CHECK_EQ_INT(jcms_compareWithCh(a, NULL, &r), JC_MS__NULL_BUFFER);

    CHECK_EQ_INT(jcms_compareIgnoreCaseWithCh(upper, "aBc", &r, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(r, 0);
    CHECK_EQ_INT(jcms_compareIgnoreCaseWithCh(upper, "aBd", &r, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK(r < 0);
    CHECK_EQ_INT(jcms_compareIgnoreCaseWithCh(NULL, "aBc", &r, JC_SPACE_ASCII), JC_MS__NULL);
    CHECK_EQ_INT(jcms_compareIgnoreCaseWithCh(nb, NULL, &r, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(r, 0);

    jcms_delete(lower);
    jcms_delete(upper);
    jcms_delete(nb2);
    jcms_delete(nb);
    jcms_delete(c);
    jcms_delete(b);
    jcms_delete(a);
}

/* ------------------------------------------------------------ toCharArray */

static void test_to_char_array(void) {
    CHECK(jcms_toCharArray(NULL) == NULL);

    jc_MutableString nb = jcms_newFrom(NULL);
    CHECK(jcms_toCharArray(nb) == NULL);
    jcms_delete(nb);

    jc_MutableString empty = jcms_newFrom("");
    char* empty_copy = jcms_toCharArray(empty);
    CHECK(empty_copy != NULL);
    CHECK_EQ_INT(empty_copy[0], '\0');
    free(empty_copy);
    jcms_delete(empty);

    jc_MutableString a = jcms_newFrom("hello");
    char* copy = jcms_toCharArray(a);
    CHECK(copy != NULL);
    CHECK(strcmp(copy, "hello") == 0);
    CHECK(copy != jcms_viewBuffer(a));
    copy[0] = 'H';
    CHECK(content_is(a, "hello"));
    free(copy);
    jcms_delete(a);
}

/* --------------------------------------------------------------- toNum */

static void test_to_num(void) {
    int iv = 0;
    long lv = 0;
    long long llv = 0;
    float fv = 0.0f;
    double dv = 0.0;

    jc_MutableString a = jcms_newFrom("12345");
    CHECK_EQ_INT(jcms_toInt(a, &iv, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(iv, 12345);
    jcms_delete(a);

    a = jcms_newFrom("-42");
    CHECK_EQ_INT(jcms_toInt(a, &iv, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(iv, -42);
    jcms_delete(a);

    a = jcms_newFrom("  42  ");
    CHECK_EQ_INT(jcms_toInt(a, &iv, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(iv, 42);
    jcms_delete(a);

    a = jcms_newFrom("+7");
    CHECK_EQ_INT(jcms_toInt(a, &iv, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(iv, 7);
    jcms_delete(a);

    a = jcms_newFrom("");
    CHECK_EQ_INT(jcms_toInt(a, &iv, JC_SPACE_ASCII), JC_MS__EMPTY);
    jcms_delete(a);

    CHECK_EQ_INT(jcms_toInt(NULL, &iv, JC_SPACE_ASCII), JC_MS__EMPTY);

    jc_MutableString nb = jcms_newFrom(NULL);
    CHECK_EQ_INT(jcms_toInt(nb, &iv, JC_SPACE_ASCII), JC_MS__EMPTY);
    CHECK_EQ_INT(jcms_toLong(nb, NULL, JC_SPACE_ASCII), JC_MS__EMPTY);
    jcms_delete(nb);

    /* status 异常的空实例先命中 EMPTY（文档检查顺序） */
    jc_MutableString bad = make_invalid_start_instance();
    CHECK_EQ_INT(jcms_toInt(bad, &iv, JC_SPACE_ASCII), JC_MS__EMPTY);
    jcms_delete(bad);

    a = jcms_newFrom(" ");
    CHECK_EQ_INT(jcms_toInt(a, &iv, JC_SPACE_ASCII), JC_MS__BLANK);
    jcms_delete(a);

    a = jcms_newFrom("12a");
    iv = 777;
    CHECK_EQ_INT(jcms_toInt(a, &iv, JC_SPACE_ASCII), JC_MS__NOT_INT);
    CHECK_EQ_INT(iv, 777);
    jcms_delete(a);

    a = jcms_newFrom("2147483648");
    CHECK_EQ_INT(jcms_toInt(a, &iv, JC_SPACE_ASCII), JC_MS__OVERFLOW_INT);
    jcms_delete(a);

    a = jcms_newFrom("12345");
    CHECK_EQ_INT(jcms_toInt(a, NULL, JC_SPACE_ASCII), JC_MS__NULL_INT);
    CHECK_EQ_INT(jcms_toLong(a, NULL, JC_SPACE_ASCII), JC_MS__NULL_LONG);
    CHECK_EQ_INT(jcms_toLongLong(a, NULL, JC_SPACE_ASCII), JC_MS__NULL_LONGLONG);
    CHECK_EQ_INT(jcms_toFloat(a, NULL, JC_SPACE_ASCII), JC_MS__NULL_FLOAT);
    CHECK_EQ_INT(jcms_toDouble(a, NULL, JC_SPACE_ASCII), JC_MS__NULL_DOUBLE);
    CHECK_EQ_INT(jcms_toLong(a, &lv, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(lv, 12345);
    jcms_delete(a);

    a = jcms_newFrom("99999999999999999999");
    lv = 1;
    CHECK_EQ_INT(jcms_toLong(a, &lv, JC_SPACE_ASCII), JC_MS__OVERFLOW_LONG);
    CHECK_EQ_INT(lv, 1);
    llv = 1;
    CHECK_EQ_INT(jcms_toLongLong(a, &llv, JC_SPACE_ASCII), JC_MS__OVERFLOW_LONGLONG);
    CHECK_EQ_INT(llv, 1);
    jcms_delete(a);

    a = jcms_newFrom("1234567890123");
    CHECK_EQ_INT(jcms_toLongLong(a, &llv, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(llv, 1234567890123LL);
    jcms_delete(a);

    a = jcms_newFrom("3.5");
    CHECK_EQ_INT(jcms_toFloat(a, &fv, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK(fv > 3.4f && fv < 3.6f);
    jcms_delete(a);

    a = jcms_newFrom("abc");
    fv = 1.25f;
    CHECK_EQ_INT(jcms_toFloat(a, &fv, JC_SPACE_ASCII), JC_MS__NOT_FLOAT);
    CHECK(fv == 1.25f);
    jcms_delete(a);

    a = jcms_newFrom("1e400");
    CHECK_EQ_INT(jcms_toFloat(a, &fv, JC_SPACE_ASCII), JC_MS__OVERFLOW_FLOAT);
    CHECK_EQ_INT(jcms_toDouble(a, &dv, JC_SPACE_ASCII), JC_MS__OVERFLOW_DOUBLE);
    jcms_delete(a);

    a = jcms_newFrom("2.25");
    CHECK_EQ_INT(jcms_toDouble(a, &dv, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK(dv > 2.24 && dv < 2.26);
    jcms_delete(a);

    a = jcms_newFrom("abc");
    dv = 7.5;
    CHECK_EQ_INT(jcms_toDouble(a, &dv, JC_SPACE_ASCII), JC_MS__NOT_DOUBLE);
    CHECK(dv == 7.5);
    jcms_delete(a);

    a = jcms_newFrom(" ");
    CHECK_EQ_INT(jcms_toDouble(a, &dv, JC_SPACE_ASCII), JC_MS__BLANK);
    CHECK_EQ_INT(jcms_toFloat(a, &fv, JC_SPACE_ASCII), JC_MS__BLANK);
    jcms_delete(a);
}

/* --------------------------------------------------------- toLower/Upper */

static void test_to_case(void) {
    CHECK_EQ_INT(jcms_toLowerCase(NULL, JC_SPACE_ASCII), JC_MS__NULL);
    CHECK_EQ_INT(jcms_toUpperCase(NULL, JC_SPACE_ASCII), JC_MS__NULL);

    jc_MutableString nb = jcms_newFrom(NULL);
    CHECK_EQ_INT(jcms_toLowerCase(nb, JC_SPACE_ASCII), JC_MS__NULL_BUFFER);
    CHECK_EQ_INT(jcms_toUpperCase(nb, JC_SPACE_ASCII), JC_MS__NULL_BUFFER);
    jcms_delete(nb);

    jc_MutableString empty = jcms_newFrom("");
    CHECK_EQ_INT(jcms_toLowerCase(empty, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcms_toUpperCase(empty, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    jcms_delete(empty);

    jc_MutableString a = jcms_newFrom("HeLLo");
    CHECK_EQ_INT(jcms_toLowerCase(a, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "hello"));
    CHECK_EQ_INT(jcms_getLength(a), 5);
    CHECK_EQ_INT(jcms_toLowerCase(a, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "hello"));
    jcms_delete(a);

    a = jcms_newFrom("HeLLo");
    CHECK_EQ_INT(jcms_toUpperCase(a, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "HELLO"));
    CHECK_EQ_INT(jcms_getLength(a), 5);
    jcms_delete(a);

    a = jcms_newFrom("a1B2");
    CHECK_EQ_INT(jcms_toUpperCase(a, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "A1B2"));
    jcms_delete(a);

    a = jcms_newFrom("A");
    CHECK_EQ_INT(jcms_toLowerCase(a, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK(content_is(a, "a"));
    jcms_delete(a);

    /* 不检查 status，只要求 buffer 可读 */
    jc_MutableString bad = make_invalid_start_instance();
    CHECK_EQ_INT(jcms_toLowerCase(bad, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcms_toUpperCase(bad, JC_SPACE_ASCII), JC_MS__SUCCESSFUL_OP);
    jcms_delete(bad);
}

/* --------------------------------------------------------------- toString */

static void test_to_string(void) {
    jc_String s = jcms_toString(NULL);
    CHECK(s != NULL);
    CHECK_EQ_INT(jcstr_getStatus(s), JC_STR__NULL_BUFFER);
    jcstr_delete(s);

    jc_MutableString nb = jcms_newFrom(NULL);
    s = jcms_toString(nb);
    CHECK(s != NULL);
    CHECK_EQ_INT(jcstr_getStatus(s), JC_STR__NULL_BUFFER);
    jcstr_delete(s);
    jcms_delete(nb);

    jc_MutableString empty = jcms_newFrom("");
    s = jcms_toString(empty);
    CHECK(s != NULL);
    CHECK_EQ_INT(jcstr_getStatus(s), JC_STR__AVAILABLE);
    CHECK_EQ_INT(jcstr_getLength(s), 0);
    CHECK(jcstr_isEmpty(s));
    jcstr_delete(s);
    jcms_delete(empty);

    jc_MutableString a = jcms_newFrom("hello");
    s = jcms_toString(a);
    CHECK(s != NULL);
    CHECK_EQ_INT(jcstr_getStatus(s), JC_STR__AVAILABLE);
    CHECK_EQ_INT(jcstr_getLength(s), 5);
    CHECK(jcstr_equalsWithCh(s, "hello"));
    jcms_delete(a);
    CHECK(jcstr_equalsWithCh(s, "hello"));
    jcstr_delete(s);
}

/* ------------------------------------------------------------------- main */

int main(void) {
    dc_start();

    test_constructors();
    test_query_and_view();
    test_set_content();
    test_change_at();
    test_status_to_char_array();
    test_append();
    test_append_multiple_growth();
    test_reverse();
    test_split();
    test_trim();
    test_clone();
    test_char_at();
    test_index_of();
    test_sub_inst();
    test_sub_ch();
    test_replace_first();
    test_replace_all();
    test_start_end();
    test_empty_blank();
    test_equals();
    test_contains();
    test_compare();
    test_to_char_array();
    test_to_num();
    test_to_case();
    test_to_string();

    printf("[MutableString] CHECK failures: %d\n", g_fail);
    return dc_report("MutableString");
}
