/*
 * test_string_double.c
 *
 * JCBase String 模块的独立测试，完全依据：
 *   docs/String.md          —— 每个接口的“注意”与“接口行为”
 *   docs/StringSemantics.md —— 三种空、JC_SpaceMode、各族统一语义
 *
 * 说明：
 *   1. 断言只用 double_check.h 提供的 CHECK / CHECK_EQ_INT；
 *   2. 每个创建出来的 jc_String 都由本文件 jcstr_delete，split 的数组逐元素
 *      jcstr_delete 后再 free；
 *   3. 不参考 test/test_string.c 的断言内容。
 */

#include "double_check.h"
#include "JC_String.h"
#include "JC_MutableString.h"

#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* 文档：JC_SPACE_LOCALE 或未知模式都跟随 locale，这里用非法枚举值验证“未知模式”。 */
static const JC_SpaceMode UNKNOWN_MODE = (JC_SpaceMode)7;

/* ------------------------------------------------------------------ 小工具 */

/* 释放 split 返回的数组：先删每个元素，再 free 数组本体。 */
static void freeAll(jc_String* array, size_t count) {
    if (!array) return;
    for (size_t i = 0; i < count; i++) jcstr_delete(array[i]);
    free(array);
}

/*
 * 断言一个新实例：非 NULL、状态正确、内容正确、长度等于 strlen(content)。
 * 断言完立即释放，避免泄漏；失败时也不会中断后续清理。
 */
static void expectString(jc_String str, int status, const char* content) {
    CHECK(str != NULL);
    CHECK_EQ_INT(jcstr_getStatus(str), status);
    CHECK(jcstr_equalsWithCh(str, content));
    CHECK_EQ_INT(jcstr_getLength(str), strlen(content));
    jcstr_delete(str);
}

/* 断言一个“实例存在但 buffer 为 NULL”的实例，并释放。 */
static void expectNullBuffer(jc_String str) {
    CHECK(str != NULL);
    CHECK_EQ_INT(jcstr_getStatus(str), JC_STR__NULL_BUFFER);
    CHECK_EQ_INT(jcstr_getLength(str), 0);
    jcstr_delete(str);
}

/* ------------------------------------------------- 构造 / 元信息 / 状态文本 */

static void testConstructAndMeta(void) {
    jc_String hello = jcstr_newFrom("Hello");
    CHECK(hello != NULL);
    CHECK_EQ_INT(jcstr_getStatus(hello), JC_STR__AVAILABLE);
    CHECK_EQ_INT(jcstr_getLength(hello), 5);
    CHECK(!jcstr_isEmpty(hello));
    CHECK(jcstr_equalsWithCh(hello, "Hello"));

    /* "" 与 "\0" 都表示“buffer 可用、内容为空”。 */
    jc_String empty = jcstr_newFrom("");
    CHECK(empty != NULL);
    CHECK_EQ_INT(jcstr_getStatus(empty), JC_STR__AVAILABLE);
    CHECK_EQ_INT(jcstr_getLength(empty), 0);
    CHECK(jcstr_isEmpty(empty));

    jc_String slashZero = jcstr_newFrom("\0");
    CHECK(slashZero != NULL);
    CHECK_EQ_INT(jcstr_getStatus(slashZero), JC_STR__AVAILABLE);
    CHECK_EQ_INT(jcstr_getLength(slashZero), 0);

    /* '\0' 是值为 0 的整型常量表达式，等价于 NULL 内容。 */
    jc_String charZero = jcstr_newFrom('\0');
    CHECK(charZero != NULL);
    CHECK_EQ_INT(jcstr_getStatus(charZero), JC_STR__NULL_BUFFER);
    CHECK_EQ_INT(jcstr_getLength(charZero), 0);

    jc_String nullContent = jcstr_newFrom(NULL);
    CHECK(nullContent != NULL);
    CHECK_EQ_INT(jcstr_getStatus(nullContent), JC_STR__NULL_BUFFER);
    CHECK_EQ_INT(jcstr_getLength(nullContent), 0);
    CHECK(jcstr_isEmpty(nullContent));

    jc_String single = jcstr_newFrom("x");
    CHECK(single != NULL);
    CHECK_EQ_INT(jcstr_getStatus(single), JC_STR__AVAILABLE);
    CHECK_EQ_INT(jcstr_getLength(single), 1);
    CHECK(jcstr_equalsWithCh(single, "x"));

    CHECK_EQ_INT(jcstr_getStatus(NULL), JC_STR__NULL);
    CHECK_EQ_INT(jcstr_getLength(NULL), 0);
    CHECK(jcstr_isEmpty(NULL));

    jcstr_delete(NULL); /* 文档：传入 NULL 不会崩溃 */

    jcstr_delete(hello);
    jcstr_delete(empty);
    jcstr_delete(slashZero);
    jcstr_delete(charZero);
    jcstr_delete(nullContent);
    jcstr_delete(single);
}

static void testStatusText(void) {
    /* 文档：枚举中每个状态都有英文描述，返回指针始终非 NULL。 */
    CHECK(jcstr_statusToCharArray(JC_STR__NULL) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__AVAILABLE) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__NULL_BUFFER) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__EMPTY) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__BLANK) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__SUCCESSFUL_OP) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__PARTIAL_SPLIT) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__ALLOCATION_FAILED) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__REALLOCATION_FAILED) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__COMBINATION_FAILED) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__LEN_OUT_OF_TYPE_MAX) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__READ_ERROR) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__EOF) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__NULL_CHAR) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__NULL_ARRAY) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__NULL_RECEIVER) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__NULL_TARGET) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__NULL_COUNT) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__INVALID_FOLLOWER) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__INVALID_FOLLOWER_BUFFER) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__INVALID_REPLACEMENT) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__INVALID_START) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__INVALID_END) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__INVALID_IDX) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__IDX_OUT_BOUNDS) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__WITHOUT_CH) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__INVALID_FILE_POINTER) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__NULL_INT) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__NULL_LONG) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__NULL_LONGLONG) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__NULL_FLOAT) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__NULL_DOUBLE) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__NOT_INT) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__NOT_LONG) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__NOT_LONGLONG) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__NOT_FLOAT) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__NOT_DOUBLE) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__OVERFLOW_INT) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__OVERFLOW_LONG) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__OVERFLOW_LONGLONG) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__OVERFLOW_FLOAT) != NULL);
    CHECK(jcstr_statusToCharArray(JC_STR__OVERFLOW_DOUBLE) != NULL);

    /* 不同状态应当得到不同描述。 */
    CHECK(strcmp(jcstr_statusToCharArray(JC_STR__NULL),
                 jcstr_statusToCharArray(JC_STR__AVAILABLE)) != 0);
    CHECK(strcmp(jcstr_statusToCharArray(JC_STR__SUCCESSFUL_OP),
                 jcstr_statusToCharArray(JC_STR__WITHOUT_CH)) != 0);

    /* 未知状态固定返回 "Unknown status"。 */
    CHECK(strcmp(jcstr_statusToCharArray(9999), "Unknown status") == 0);
    CHECK(strcmp(jcstr_statusToCharArray(-9999), "Unknown status") == 0);
}

/* -------------------------------------------------------------- append 类 */

static void testAppend(void) {
    jc_String leader = jcstr_newFrom("Hello");
    jc_String follower = jcstr_newFrom(" World");
    jc_String empty = jcstr_newFrom("");
    jc_String nullBuf = jcstr_newFrom(NULL);
    jc_String single = jcstr_newFrom("x");

    jc_String inst = jcstr_appendWithInst(leader, follower);
    jc_String ch = jcstr_appendWithCh(leader, " World");
    CHECK(inst != NULL);
    CHECK_EQ_INT(jcstr_getStatus(inst), JC_STR__AVAILABLE);
    CHECK(jcstr_equalsWithCh(inst, "Hello World"));
    CHECK_EQ_INT(jcstr_getLength(inst), 11);
    CHECK(jcstr_equalsWithInst(inst, ch)); /* withInst / withCh 一致 */
    CHECK(jcstr_equalsWithCh(leader, "Hello"));
    CHECK(jcstr_equalsWithCh(follower, " World"));
    jcstr_delete(inst);
    jcstr_delete(ch);

    /* follower 为空串：拼接单位元。 */
    inst = jcstr_appendWithInst(leader, empty);
    ch = jcstr_appendWithCh(leader, "");
    CHECK(inst != NULL);
    CHECK_EQ_INT(jcstr_getStatus(inst), JC_STR__AVAILABLE);
    CHECK(jcstr_equalsWithCh(inst, "Hello"));
    CHECK(ch != NULL);
    CHECK_EQ_INT(jcstr_getStatus(ch), JC_STR__AVAILABLE);
    CHECK(jcstr_equalsWithInst(inst, ch));
    jcstr_delete(inst);
    jcstr_delete(ch);

    /* follower 为 NULL：主体拷贝 + INVALID_FOLLOWER。 */
    inst = jcstr_appendWithInst(leader, NULL);
    CHECK(inst != NULL);
    CHECK_EQ_INT(jcstr_getStatus(inst), JC_STR__INVALID_FOLLOWER);
    CHECK(jcstr_equalsWithCh(inst, "Hello"));
    jcstr_delete(inst);

    /* follower buffer 为 NULL：主体拷贝 + INVALID_FOLLOWER_BUFFER。 */
    inst = jcstr_appendWithInst(leader, nullBuf);
    CHECK(inst != NULL);
    CHECK_EQ_INT(jcstr_getStatus(inst), JC_STR__INVALID_FOLLOWER_BUFFER);
    CHECK(jcstr_equalsWithCh(inst, "Hello"));
    jcstr_delete(inst);

    /* WithCh 的 content 为 NULL：同上。 */
    inst = jcstr_appendWithCh(leader, NULL);
    CHECK(inst != NULL);
    CHECK_EQ_INT(jcstr_getStatus(inst), JC_STR__INVALID_FOLLOWER);
    CHECK(jcstr_equalsWithCh(inst, "Hello"));
    jcstr_delete(inst);

    /* 主体为 NULL：无法构造结果。 */
    CHECK(jcstr_appendWithInst(NULL, follower) == NULL);
    CHECK(jcstr_appendWithCh(NULL, "x") == NULL);

    /* 主体 buffer 为 NULL：返回 NULL_BUFFER 实例。 */
    inst = jcstr_appendWithInst(nullBuf, follower);
    CHECK(inst != NULL);
    CHECK_EQ_INT(jcstr_getStatus(inst), JC_STR__NULL_BUFFER);
    jcstr_delete(inst);

    inst = jcstr_appendWithCh(nullBuf, "x");
    CHECK(inst != NULL);
    CHECK_EQ_INT(jcstr_getStatus(inst), JC_STR__NULL_BUFFER);
    jcstr_delete(inst);

    /* 单字符拼接。 */
    inst = jcstr_appendWithInst(single, single);
    CHECK(inst != NULL);
    CHECK(jcstr_equalsWithCh(inst, "xx"));
    jcstr_delete(inst);

    jcstr_delete(leader);
    jcstr_delete(follower);
    jcstr_delete(empty);
    jcstr_delete(nullBuf);
    jcstr_delete(single);
}

/* ------------------------------------------------------------- reverse */

static void testReverse(void) {
    jc_String a = jcstr_newFrom("abcde");
    jc_String r = jcstr_reverse(a);
    CHECK(r != NULL);
    CHECK_EQ_INT(jcstr_getStatus(r), JC_STR__AVAILABLE);
    CHECK(jcstr_equalsWithCh(r, "edcba"));
    CHECK(jcstr_equalsWithCh(a, "abcde"));
    jcstr_delete(r);

    jc_String single = jcstr_newFrom("z");
    r = jcstr_reverse(single);
    CHECK(r != NULL);
    CHECK(jcstr_equalsWithCh(r, "z"));
    jcstr_delete(r);

    jc_String empty = jcstr_newFrom("");
    r = jcstr_reverse(empty);
    CHECK(r != NULL);
    CHECK_EQ_INT(jcstr_getStatus(r), JC_STR__AVAILABLE);
    CHECK(jcstr_isEmpty(r));
    jcstr_delete(r);

    CHECK(jcstr_reverse(NULL) == NULL);

    jc_String nullBuf = jcstr_newFrom(NULL);
    r = jcstr_reverse(nullBuf);
    CHECK(r != NULL);
    CHECK_EQ_INT(jcstr_getStatus(r), JC_STR__NULL_BUFFER);
    jcstr_delete(r);

    jcstr_delete(a);
    jcstr_delete(single);
    jcstr_delete(empty);
    jcstr_delete(nullBuf);
}

/* --------------------------------------------------------------- split */

static void testSplit(void) {
    jc_String a = jcstr_newFrom("a,b,c");
    jc_String empty = jcstr_newFrom("");
    jc_String nullBuf = jcstr_newFrom(NULL);
    jc_String* parts = NULL;
    size_t count = 0;

    /* 普通分割 */
    CHECK_EQ_INT(jcstr_split(a, ',', &parts, &count, false), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(count, 3);
    CHECK(parts != NULL);
    if (parts != NULL && count == 3) {
        CHECK(jcstr_equalsWithCh(parts[0], "a"));
        CHECK(jcstr_equalsWithCh(parts[1], "b"));
        CHECK(jcstr_equalsWithCh(parts[2], "c"));
    }
    freeAll(parts, count);

    /* removeEmptyEntries = false：保留空段 */
    jc_String ac = jcstr_newFrom("a,,c");
    parts = NULL;
    count = 0;
    CHECK_EQ_INT(jcstr_split(ac, ',', &parts, &count, false), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(count, 3);
    if (parts != NULL && count == 3) {
        CHECK(jcstr_equalsWithCh(parts[0], "a"));
        CHECK(jcstr_isEmpty(parts[1]));
        CHECK_EQ_INT(jcstr_getLength(parts[1]), 0);
        CHECK(jcstr_equalsWithCh(parts[2], "c"));
    }
    freeAll(parts, count);

    /* removeEmptyEntries = true：丢弃空段 */
    parts = NULL;
    count = 0;
    CHECK_EQ_INT(jcstr_split(ac, ',', &parts, &count, true), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(count, 2);
    if (parts != NULL && count == 2) {
        CHECK(jcstr_equalsWithCh(parts[0], "a"));
        CHECK(jcstr_equalsWithCh(parts[1], "c"));
    }
    freeAll(parts, count);

    /* 空串：不过滤时为 1 个空子串 */
    parts = NULL;
    count = 0;
    CHECK_EQ_INT(jcstr_split(empty, ',', &parts, &count, false), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(count, 1);
    CHECK(parts != NULL);
    if (parts != NULL && count == 1) {
        CHECK(jcstr_isEmpty(parts[0]));
        CHECK_EQ_INT(jcstr_getLength(parts[0]), 0);
    }
    freeAll(parts, count);

    /* 空串 + 过滤：0 个，*outArray == NULL */
    parts = NULL;
    count = 0;
    CHECK_EQ_INT(jcstr_split(empty, ',', &parts, &count, true), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(count, 0);
    CHECK(parts == NULL);
    freeAll(parts, count);

    /* 所有段都被过滤 */
    jc_String commas = jcstr_newFrom(",,,");
    parts = NULL;
    count = 0;
    CHECK_EQ_INT(jcstr_split(commas, ',', &parts, &count, true), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(count, 0);
    CHECK(parts == NULL);
    freeAll(parts, count);

    /* 尾部空段 */
    jc_String trailing = jcstr_newFrom("a,b,");
    parts = NULL;
    count = 0;
    CHECK_EQ_INT(jcstr_split(trailing, ',', &parts, &count, false), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(count, 3);
    if (parts != NULL && count == 3) {
        CHECK(jcstr_equalsWithCh(parts[0], "a"));
        CHECK(jcstr_equalsWithCh(parts[1], "b"));
        CHECK(jcstr_isEmpty(parts[2]));
    }
    freeAll(parts, count);

    /* 自定义分隔符 + 单字符主体 */
    jc_String piped = jcstr_newFrom("x|y");
    parts = NULL;
    count = 0;
    CHECK_EQ_INT(jcstr_split(piped, '|', &parts, &count, false), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(count, 2);
    if (parts != NULL && count == 2) {
        CHECK(jcstr_equalsWithCh(parts[0], "x"));
        CHECK(jcstr_equalsWithCh(parts[1], "y"));
    }
    freeAll(parts, count);

    jc_String single = jcstr_newFrom("x");
    parts = NULL;
    count = 0;
    CHECK_EQ_INT(jcstr_split(single, ',', &parts, &count, true), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(count, 1);
    if (parts != NULL && count == 1) CHECK(jcstr_equalsWithCh(parts[0], "x"));
    freeAll(parts, count);

    /* 两个出参的检查顺序与“不修改另一出参” */
    size_t keepCount = 777;
    CHECK_EQ_INT(jcstr_split(a, ',', NULL, &keepCount, false), JC_STR__NULL_ARRAY);
    CHECK_EQ_INT(keepCount, 777);

    jc_String* keepParts = (jc_String*)0x1;
    CHECK_EQ_INT(jcstr_split(a, ',', &keepParts, NULL, false), JC_STR__NULL_COUNT);
    CHECK(keepParts == (jc_String*)0x1);

    /* 主体为 NULL / buffer 为 NULL */
    parts = (jc_String*)0x1;
    count = 777;
    CHECK_EQ_INT(jcstr_split(NULL, ',', &parts, &count, false), JC_STR__NULL);
    CHECK(parts == NULL);
    CHECK_EQ_INT(count, 0);

    parts = (jc_String*)0x1;
    count = 777;
    CHECK_EQ_INT(jcstr_split(nullBuf, ',', &parts, &count, false), JC_STR__NULL_BUFFER);
    CHECK(parts == NULL);
    CHECK_EQ_INT(count, 0);

    jcstr_delete(a);
    jcstr_delete(empty);
    jcstr_delete(nullBuf);
    jcstr_delete(ac);
    jcstr_delete(commas);
    jcstr_delete(trailing);
    jcstr_delete(piped);
    jcstr_delete(single);
}

/* ------------------------------------------------------------ trim 系列 */

static void testTrim(void) {
    jc_String a = jcstr_newFrom("  hello  ");
    jc_String t = jcstr_trim(a, JC_SPACE_ASCII);
    CHECK(t != NULL);
    CHECK_EQ_INT(jcstr_getStatus(t), JC_STR__AVAILABLE);
    CHECK(jcstr_equalsWithCh(t, "hello"));
    jcstr_delete(t);

    t = jcstr_trimFront(a, JC_SPACE_ASCII);
    CHECK(t != NULL);
    CHECK(jcstr_equalsWithCh(t, "hello  "));
    jcstr_delete(t);

    t = jcstr_trimBack(a, JC_SPACE_ASCII);
    CHECK(t != NULL);
    CHECK(jcstr_equalsWithCh(t, "  hello"));
    jcstr_delete(t);
    CHECK(jcstr_equalsWithCh(a, "  hello  ")); /* 原实例不变 */

    /* ASCII 空白全集：空格、\t、\n、\r、\v、\f */
    jc_String whitespace = jcstr_newFrom(" \t\r\n\v\f");
    CHECK(jcstr_isBlank(whitespace, JC_SPACE_ASCII));
    CHECK(jcstr_isBlank(whitespace, JC_SPACE_LOCALE));
    CHECK(jcstr_isBlank(whitespace, UNKNOWN_MODE));

    expectString(jcstr_trim(whitespace, JC_SPACE_ASCII), JC_STR__AVAILABLE, "");
    expectString(jcstr_trimFront(whitespace, JC_SPACE_ASCII), JC_STR__AVAILABLE, "");
    expectString(jcstr_trimBack(whitespace, JC_SPACE_ASCII), JC_STR__AVAILABLE, "");
    expectString(jcstr_trim(whitespace, JC_SPACE_LOCALE), JC_STR__AVAILABLE, "");
    expectString(jcstr_trimBack(whitespace, UNKNOWN_MODE), JC_STR__AVAILABLE, "");

    /* 两侧都有空白：三种 mode 结果一致 */
    jc_String wrapped = jcstr_newFrom(" \t\r\n\v\f core \v\f\n\r\t ");
    expectString(jcstr_trim(wrapped, JC_SPACE_ASCII), JC_STR__AVAILABLE, "core");
    expectString(jcstr_trim(wrapped, JC_SPACE_LOCALE), JC_STR__AVAILABLE, "core");
    expectString(jcstr_trim(wrapped, UNKNOWN_MODE), JC_STR__AVAILABLE, "core");
    expectString(jcstr_trimFront(wrapped, JC_SPACE_ASCII), JC_STR__AVAILABLE, "core \v\f\n\r\t ");
    expectString(jcstr_trimBack(wrapped, JC_SPACE_ASCII), JC_STR__AVAILABLE, " \t\r\n\v\f core");
    CHECK(jcstr_equalsWithCh(wrapped, " \t\r\n\v\f core \v\f\n\r\t "));

    /* 空串 */
    jc_String empty = jcstr_newFrom("");
    expectString(jcstr_trim(empty, JC_SPACE_ASCII), JC_STR__AVAILABLE, "");
    expectString(jcstr_trimFront(empty, JC_SPACE_ASCII), JC_STR__AVAILABLE, "");
    expectString(jcstr_trimBack(empty, JC_SPACE_ASCII), JC_STR__AVAILABLE, "");

    /* NULL 实例 */
    CHECK(jcstr_trim(NULL, JC_SPACE_ASCII) == NULL);
    CHECK(jcstr_trimFront(NULL, JC_SPACE_ASCII) == NULL);
    CHECK(jcstr_trimBack(NULL, JC_SPACE_ASCII) == NULL);

    /* buffer 为 NULL 的实例 */
    jc_String nullBuf = jcstr_newFrom(NULL);
    expectNullBuffer(jcstr_trim(nullBuf, JC_SPACE_ASCII));
    expectNullBuffer(jcstr_trimFront(nullBuf, JC_SPACE_ASCII));
    expectNullBuffer(jcstr_trimBack(nullBuf, JC_SPACE_ASCII));

    /* 单字符 */
    jc_String single = jcstr_newFrom("x");
    expectString(jcstr_trim(single, JC_SPACE_ASCII), JC_STR__AVAILABLE, "x");
    expectString(jcstr_trimFront(single, JC_SPACE_ASCII), JC_STR__AVAILABLE, "x");
    expectString(jcstr_trimBack(single, JC_SPACE_ASCII), JC_STR__AVAILABLE, "x");

    jcstr_delete(a);
    jcstr_delete(whitespace);
    jcstr_delete(wrapped);
    jcstr_delete(empty);
    jcstr_delete(nullBuf);
    jcstr_delete(single);
}

/* --------------------------------------------------------------- clone */

static void testClone(void) {
    jc_String a = jcstr_newFrom("hello");
    jc_String b = jcstr_clone(a);
    CHECK(b != NULL);
    CHECK(b != a);
    CHECK_EQ_INT(jcstr_getStatus(b), JC_STR__AVAILABLE);
    CHECK(jcstr_equalsWithCh(b, "hello"));
    jcstr_delete(a); /* 删掉原件，副本必须仍然完整（深拷贝） */

    CHECK(jcstr_equalsWithCh(b, "hello"));
    CHECK_EQ_INT(jcstr_getLength(b), 5);
    jcstr_delete(b);

    jc_String empty = jcstr_newFrom("");
    jc_String clonedEmpty = jcstr_clone(empty);
    CHECK(clonedEmpty != NULL);
    CHECK_EQ_INT(jcstr_getStatus(clonedEmpty), JC_STR__AVAILABLE);
    CHECK(jcstr_isEmpty(clonedEmpty));
    jcstr_delete(clonedEmpty);

    CHECK(jcstr_clone(NULL) == NULL);

    jc_String nullBuf = jcstr_newFrom(NULL);
    expectNullBuffer(jcstr_clone(nullBuf));

    jc_String single = jcstr_newFrom("q");
    jc_String clonedSingle = jcstr_clone(single);
    CHECK(clonedSingle != NULL);
    CHECK(jcstr_equalsWithCh(clonedSingle, "q"));
    jcstr_delete(clonedSingle);

    jcstr_delete(empty);
    jcstr_delete(nullBuf);
    jcstr_delete(single);
}

/* -------------------------------------------------------------- charAt */

static void testCharAt(void) {
    jc_String a = jcstr_newFrom("hello");
    char ch = '?';

    CHECK_EQ_INT(jcstr_charAt(a, 0, &ch), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(ch, 'h');
    ch = '?';
    CHECK_EQ_INT(jcstr_charAt(a, 1, &ch), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(ch, 'e');
    ch = '?';
    CHECK_EQ_INT(jcstr_charAt(a, 4, &ch), JC_STR__SUCCESSFUL_OP); /* 末字符 */
    CHECK_EQ_INT(ch, 'o');

    /* 结尾 '\0' 的下标、以及更远的越界 */
    ch = '?';
    CHECK_EQ_INT(jcstr_charAt(a, 5, &ch), JC_STR__IDX_OUT_BOUNDS);
    CHECK_EQ_INT(ch, '?');
    ch = '?';
    CHECK_EQ_INT(jcstr_charAt(a, SIZE_MAX, &ch), JC_STR__IDX_OUT_BOUNDS);
    CHECK_EQ_INT(ch, '?');

    CHECK_EQ_INT(jcstr_charAt(a, 0, NULL), JC_STR__NULL_CHAR);
    CHECK_EQ_INT(jcstr_charAt(NULL, 0, &ch), JC_STR__NULL);

    jc_String nullBuf = jcstr_newFrom(NULL);
    ch = '?';
    CHECK_EQ_INT(jcstr_charAt(nullBuf, 0, &ch), JC_STR__NULL_BUFFER);
    CHECK_EQ_INT(ch, '?');

    jc_String single = jcstr_newFrom("q");
    ch = '?';
    CHECK_EQ_INT(jcstr_charAt(single, 0, &ch), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(ch, 'q');
    ch = '?';
    CHECK_EQ_INT(jcstr_charAt(single, 1, &ch), JC_STR__IDX_OUT_BOUNDS);
    CHECK_EQ_INT(ch, '?');

    jcstr_delete(a);
    jcstr_delete(nullBuf);
    jcstr_delete(single);
}

/* ------------------------------------------------------------ indexOf */

static void testIndexOf(void) {
    jc_String a = jcstr_newFrom("banana");
    jc_String nullBuf = jcstr_newFrom(NULL);
    jc_String single = jcstr_newFrom("n");
    size_t idx = 777;

    CHECK_EQ_INT(jcstr_indexOfFront(a, 'n', &idx), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(idx, 2);
    idx = 777;
    CHECK_EQ_INT(jcstr_indexOfBack(a, 'n', &idx), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(idx, 4);
    idx = 777;
    CHECK_EQ_INT(jcstr_indexOfBack(a, 'b', &idx), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(idx, 0); /* 下标 0 也是合法结果 */

    /* 未找到：返回 WITHOUT_CH 且不改写 *result */
    idx = 777;
    CHECK_EQ_INT(jcstr_indexOfFront(a, 'z', &idx), JC_STR__WITHOUT_CH);
    CHECK_EQ_INT(idx, 777);
    idx = 777;
    CHECK_EQ_INT(jcstr_indexOfBack(a, 'z', &idx), JC_STR__WITHOUT_CH);
    CHECK_EQ_INT(idx, 777);

    CHECK_EQ_INT(jcstr_indexOfFront(a, 'n', NULL), JC_STR__NULL_RECEIVER);
    CHECK_EQ_INT(jcstr_indexOfBack(a, 'n', NULL), JC_STR__NULL_RECEIVER);
    CHECK_EQ_INT(jcstr_indexOfFront(NULL, 'n', &idx), JC_STR__NULL);
    CHECK_EQ_INT(jcstr_indexOfBack(NULL, 'n', &idx), JC_STR__NULL);
    CHECK_EQ_INT(jcstr_indexOfFront(nullBuf, 'n', &idx), JC_STR__NULL_BUFFER);
    CHECK_EQ_INT(jcstr_indexOfBack(nullBuf, 'n', &idx), JC_STR__NULL_BUFFER);

    idx = 777;
    CHECK_EQ_INT(jcstr_indexOfFront(single, 'n', &idx), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(idx, 0);
    idx = 777;
    CHECK_EQ_INT(jcstr_indexOfBack(single, 'n', &idx), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(idx, 0);

    /* 子串版本 */
    jc_String hay = jcstr_newFrom("hello world");
    jc_String sub = jcstr_newFrom("world");
    jc_String emptySub = jcstr_newFrom("");
    jc_String missing = jcstr_newFrom("zzz");
    jc_String nullBufSub = jcstr_newFrom(NULL);

    idx = 777;
    size_t idxCh = 777;
    CHECK_EQ_INT(jcstr_indexOfFrontWithInst(hay, sub, &idx), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(idx, 6);
    CHECK_EQ_INT(jcstr_indexOfFrontWithCh(hay, "world", &idxCh), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(idxCh, 6);
    CHECK_EQ_INT(idx, idxCh); /* 两个变体一致 */

    /* 空子串视为在末尾匹配，*result == str 长度 */
    idx = 777;
    idxCh = 777;
    CHECK_EQ_INT(jcstr_indexOfFrontWithInst(hay, emptySub, &idx), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(idx, 11);
    CHECK_EQ_INT(jcstr_indexOfFrontWithCh(hay, "", &idxCh), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(idxCh, 11);
    CHECK_EQ_INT(idx, idxCh);

    /* 未找到不修改 *result */
    idx = 777;
    CHECK_EQ_INT(jcstr_indexOfFrontWithInst(hay, missing, &idx), JC_STR__WITHOUT_CH);
    CHECK_EQ_INT(idx, 777);
    idxCh = 777;
    CHECK_EQ_INT(jcstr_indexOfFrontWithCh(hay, "zzz", &idxCh), JC_STR__WITHOUT_CH);
    CHECK_EQ_INT(idxCh, 777);

    CHECK_EQ_INT(jcstr_indexOfFrontWithInst(hay, sub, NULL), JC_STR__NULL_RECEIVER);
    CHECK_EQ_INT(jcstr_indexOfFrontWithCh(hay, "world", NULL), JC_STR__NULL_RECEIVER);
    CHECK_EQ_INT(jcstr_indexOfFrontWithInst(NULL, sub, &idx), JC_STR__NULL);
    CHECK_EQ_INT(jcstr_indexOfFrontWithCh(NULL, "world", &idx), JC_STR__NULL);
    CHECK_EQ_INT(jcstr_indexOfFrontWithInst(hay, NULL, &idx), JC_STR__NULL);
    CHECK_EQ_INT(jcstr_indexOfFrontWithInst(hay, nullBufSub, &idx), JC_STR__NULL_BUFFER);
    CHECK_EQ_INT(jcstr_indexOfFrontWithCh(hay, NULL, &idx), JC_STR__NULL_BUFFER);

    jcstr_delete(a);
    jcstr_delete(nullBuf);
    jcstr_delete(single);
    jcstr_delete(hay);
    jcstr_delete(sub);
    jcstr_delete(emptySub);
    jcstr_delete(missing);
    jcstr_delete(nullBufSub);
}

/* ---------------------------------------------------------------- sub */

static void testSub(void) {
    jc_String a = jcstr_newFrom("hello world");
    jc_String nullBuf = jcstr_newFrom(NULL);
    jc_String empty = jcstr_newFrom("");
    jc_String single = jcstr_newFrom("x");

    /* 前向定长：[start, start + length) */
    expectString(jcstr_subInLengthFrontWithInst(a, 6, 5), JC_STR__AVAILABLE, "world");
    expectString(jcstr_subInLengthFrontWithInst(a, 0, 5), JC_STR__AVAILABLE, "hello");
    expectString(jcstr_subInLengthFrontWithInst(a, 0, 1), JC_STR__AVAILABLE, "h");
    expectString(jcstr_subInLengthFrontWithInst(a, 0, 100), JC_STR__AVAILABLE, "hello world");
    expectString(jcstr_subInLengthFrontWithInst(a, 0, 0), JC_STR__AVAILABLE, "");
    expectString(jcstr_subInLengthFrontWithInst(a, 11, 1), JC_STR__INVALID_START, "");
    expectString(jcstr_subInLengthFrontWithInst(a, SIZE_MAX, 1), JC_STR__INVALID_START, "");
    CHECK(jcstr_subInLengthFrontWithInst(NULL, 0, 1) == NULL);
    expectNullBuffer(jcstr_subInLengthFrontWithInst(nullBuf, 0, 1));
    expectString(jcstr_subInLengthFrontWithInst(empty, 99, 2), JC_STR__AVAILABLE, "");
    expectString(jcstr_subInLengthFrontWithInst(single, 0, 1), JC_STR__AVAILABLE, "x");

    /* 后向定长：end 是闭区间右端 */
    expectString(jcstr_subInLengthBackWithInst(a, 10, 5), JC_STR__AVAILABLE, "world");
    expectString(jcstr_subInLengthBackWithInst(a, 4, 5), JC_STR__AVAILABLE, "hello");
    expectString(jcstr_subInLengthBackWithInst(a, 4, 100), JC_STR__AVAILABLE, "hello");
    expectString(jcstr_subInLengthBackWithInst(a, 0, 1), JC_STR__AVAILABLE, "h");
    expectString(jcstr_subInLengthBackWithInst(a, 11, 1), JC_STR__INVALID_END, "");
    expectString(jcstr_subInLengthBackWithInst(a, SIZE_MAX, 1), JC_STR__INVALID_END, "");
    /* length == 0 先返回空串，不检查 end 越界 */
    expectString(jcstr_subInLengthBackWithInst(a, 99, 0), JC_STR__AVAILABLE, "");
    CHECK(jcstr_subInLengthBackWithInst(NULL, 0, 1) == NULL);
    expectNullBuffer(jcstr_subInLengthBackWithInst(nullBuf, 0, 1));
    expectString(jcstr_subInLengthBackWithInst(empty, 5, 2), JC_STR__AVAILABLE, "");
    expectString(jcstr_subInLengthBackWithInst(single, 0, 1), JC_STR__AVAILABLE, "x");

    /* 左闭右开区间 */
    expectString(jcstr_subInRangeWithInst(a, 6, 11), JC_STR__AVAILABLE, "world");
    expectString(jcstr_subInRangeWithInst(a, 0, 11), JC_STR__AVAILABLE, "hello world");
    expectString(jcstr_subInRangeWithInst(a, 0, 5), JC_STR__AVAILABLE, "hello");
    expectString(jcstr_subInRangeWithInst(a, 0, 0), JC_STR__AVAILABLE, "");
    expectString(jcstr_subInRangeWithInst(a, 5, 3), JC_STR__INVALID_IDX, "");
    expectString(jcstr_subInRangeWithInst(a, 12, 11), JC_STR__INVALID_IDX, ""); /* start > end 先判 */
    expectString(jcstr_subInRangeWithInst(a, 0, 12), JC_STR__IDX_OUT_BOUNDS, "");
    /* start == end 先返回空串，不检查越界 */
    expectString(jcstr_subInRangeWithInst(a, 11, 11), JC_STR__AVAILABLE, "");
    expectString(jcstr_subInRangeWithInst(a, 11, 12), JC_STR__IDX_OUT_BOUNDS, "");
    expectString(jcstr_subInRangeWithInst(a, SIZE_MAX, SIZE_MAX), JC_STR__AVAILABLE, "");
    CHECK(jcstr_subInRangeWithInst(NULL, 0, 1) == NULL);
    expectNullBuffer(jcstr_subInRangeWithInst(nullBuf, 0, 1));
    expectString(jcstr_subInRangeWithInst(empty, 0, 1), JC_STR__AVAILABLE, "");
    expectString(jcstr_subInRangeWithInst(single, 0, 1), JC_STR__AVAILABLE, "x");

    /* WithCh 版本：ch 为 NULL 时返回 NULL_BUFFER 实例而不是 NULL */
    expectString(jcstr_subInLengthFrontWithCh("hello world", 6, 5), JC_STR__AVAILABLE, "world");
    expectString(jcstr_subInLengthFrontWithCh("hello world", 0, 100), JC_STR__AVAILABLE, "hello world");
    expectString(jcstr_subInLengthFrontWithCh("hello world", 11, 1), JC_STR__INVALID_START, "");
    expectString(jcstr_subInLengthFrontWithCh("", 99, 2), JC_STR__AVAILABLE, "");
    expectString(jcstr_subInLengthFrontWithCh("x", 0, 1), JC_STR__AVAILABLE, "x");
    expectNullBuffer(jcstr_subInLengthFrontWithCh(NULL, 0, 1));

    expectString(jcstr_subInLengthBackWithCh("hello world", 10, 5), JC_STR__AVAILABLE, "world");
    expectString(jcstr_subInLengthBackWithCh("hello world", 4, 100), JC_STR__AVAILABLE, "hello");
    expectString(jcstr_subInLengthBackWithCh("hello world", 11, 1), JC_STR__INVALID_END, "");
    expectString(jcstr_subInLengthBackWithCh("hello world", 99, 0), JC_STR__AVAILABLE, "");
    expectNullBuffer(jcstr_subInLengthBackWithCh(NULL, 0, 1));

    expectString(jcstr_subInRangeWithCh("hello world", 6, 11), JC_STR__AVAILABLE, "world");
    expectString(jcstr_subInRangeWithCh("hello world", 5, 3), JC_STR__INVALID_IDX, "");
    expectString(jcstr_subInRangeWithCh("hello world", 0, 12), JC_STR__IDX_OUT_BOUNDS, "");
    expectString(jcstr_subInRangeWithCh("hello world", 0, 0), JC_STR__AVAILABLE, "");
    expectNullBuffer(jcstr_subInRangeWithCh(NULL, 0, 1));

    /* withInst / withCh 一致性 */
    jc_String si = jcstr_subInLengthFrontWithInst(a, 6, 5);
    jc_String sc = jcstr_subInLengthFrontWithCh("hello world", 6, 5);
    CHECK(jcstr_equalsWithInst(si, sc));
    jcstr_delete(si);
    jcstr_delete(sc);

    jcstr_delete(a);
    jcstr_delete(nullBuf);
    jcstr_delete(empty);
    jcstr_delete(single);
}

/* ------------------------------------------------------------- replace */

static void testReplace(void) {
    jc_String a = jcstr_newFrom("a-b-c");
    jc_String rep = jcstr_newFrom("X");
    jc_String empty = jcstr_newFrom("");
    jc_String nullBuf = jcstr_newFrom(NULL);

    /* 基本替换 + 两个变体一致性 */
    expectString(jcstr_replaceFirstWithInst(a, "-", rep), JC_STR__AVAILABLE, "aXb-c");
    expectString(jcstr_replaceAllWithInst(a, "-", rep), JC_STR__AVAILABLE, "aXbXc");
    expectString(jcstr_replaceFirstWithCh(a, "-", "X"), JC_STR__AVAILABLE, "aXb-c");
    expectString(jcstr_replaceAllWithCh(a, "-", "X"), JC_STR__AVAILABLE, "aXbXc");

    jc_String ri = jcstr_replaceAllWithInst(a, "-", rep);
    jc_String rc = jcstr_replaceAllWithCh(a, "-", "X");
    CHECK(jcstr_equalsWithInst(ri, rc));
    jcstr_delete(ri);
    jcstr_delete(rc);

    /* 只替换第一处 / 全部非重叠出现 */
    jc_String quad = jcstr_newFrom("aaaa");
    expectString(jcstr_replaceFirstWithCh(quad, "aa", "b"), JC_STR__AVAILABLE, "baa");
    expectString(jcstr_replaceAllWithCh(quad, "aa", "b"), JC_STR__AVAILABLE, "bb");
    jcstr_delete(quad);

    jc_String triple = jcstr_newFrom("aaa");
    expectString(jcstr_replaceAllWithCh(triple, "aa", "b"), JC_STR__AVAILABLE, "ba");
    jcstr_delete(triple);

    /* 自替换：不可变版允许 replacement 指向 str 内部（这里直接传 str 本身） */
    expectString(jcstr_replaceFirstWithInst(a, "-", a), JC_STR__AVAILABLE, "aa-b-cb-c");
    expectString(jcstr_replaceAllWithInst(a, "-", a), JC_STR__AVAILABLE, "aa-b-cba-b-cc");

    /* 替换为 C 空串：删除所有 target */
    expectString(jcstr_replaceFirstWithCh(a, "-", ""), JC_STR__AVAILABLE, "ab-c");
    expectString(jcstr_replaceAllWithCh(a, "-", ""), JC_STR__AVAILABLE, "abc");

    /* 空 target：非空内容时末尾追加；空内容 + 空 target 时整体设为 replacement */
    expectString(jcstr_replaceFirstWithCh(a, "", "!"), JC_STR__AVAILABLE, "a-b-c!");
    expectString(jcstr_replaceAllWithCh(a, "", "!"), JC_STR__AVAILABLE, "a-b-c!");
    expectString(jcstr_replaceFirstWithCh(empty, "", "Z"), JC_STR__AVAILABLE, "Z");
    expectString(jcstr_replaceAllWithCh(empty, "", "Z"), JC_STR__AVAILABLE, "Z");
    expectString(jcstr_replaceFirstWithInst(empty, "", rep), JC_STR__AVAILABLE, "X");
    expectString(jcstr_replaceAllWithInst(empty, "", rep), JC_STR__AVAILABLE, "X");

    /* 空内容 + 非空 target：返回原内容副本 */
    expectString(jcstr_replaceFirstWithCh(empty, "a", "Z"), JC_STR__AVAILABLE, "");
    expectString(jcstr_replaceAllWithCh(empty, "a", "Z"), JC_STR__AVAILABLE, "");

    /* 未找到：返回原内容副本 */
    expectString(jcstr_replaceFirstWithCh(a, "zzz", "X"), JC_STR__AVAILABLE, "a-b-c");
    expectString(jcstr_replaceAllWithCh(a, "zzz", "X"), JC_STR__AVAILABLE, "a-b-c");

    /* replacement 为空串实例：相当于删除 target */
    expectString(jcstr_replaceAllWithInst(a, "-", empty), JC_STR__AVAILABLE, "abc");

    /* target 为 NULL / replacement 无效 */
    expectString(jcstr_replaceFirstWithCh(a, NULL, "X"), JC_STR__NULL_TARGET, "a-b-c");
    expectString(jcstr_replaceAllWithCh(a, NULL, "X"), JC_STR__NULL_TARGET, "a-b-c");
    expectString(jcstr_replaceFirstWithInst(a, NULL, rep), JC_STR__NULL_TARGET, "a-b-c");
    expectString(jcstr_replaceAllWithInst(a, NULL, rep), JC_STR__NULL_TARGET, "a-b-c");
    expectString(jcstr_replaceFirstWithCh(a, "-", NULL), JC_STR__INVALID_REPLACEMENT, "a-b-c");
    expectString(jcstr_replaceAllWithCh(a, "-", NULL), JC_STR__INVALID_REPLACEMENT, "a-b-c");
    expectString(jcstr_replaceFirstWithInst(a, "-", NULL), JC_STR__INVALID_REPLACEMENT, "a-b-c");
    expectString(jcstr_replaceAllWithInst(a, "-", NULL), JC_STR__INVALID_REPLACEMENT, "a-b-c");
    expectString(jcstr_replaceFirstWithInst(a, "-", nullBuf), JC_STR__INVALID_REPLACEMENT, "a-b-c");
    expectString(jcstr_replaceAllWithInst(a, "-", nullBuf), JC_STR__INVALID_REPLACEMENT, "a-b-c");

    /* 主体为 NULL / buffer 为 NULL */
    CHECK(jcstr_replaceFirstWithInst(NULL, "-", rep) == NULL);
    CHECK(jcstr_replaceAllWithInst(NULL, "-", rep) == NULL);
    CHECK(jcstr_replaceFirstWithCh(NULL, "-", "X") == NULL);
    CHECK(jcstr_replaceAllWithCh(NULL, "-", "X") == NULL);
    expectNullBuffer(jcstr_replaceFirstWithInst(nullBuf, "-", rep));
    expectNullBuffer(jcstr_replaceAllWithInst(nullBuf, "-", rep));
    expectNullBuffer(jcstr_replaceFirstWithCh(nullBuf, "-", "X"));
    expectNullBuffer(jcstr_replaceAllWithCh(nullBuf, "-", "X"));

    /* WithInst 对 replacement 只看 buffer，不看 status */
    jc_String abnormal = jcstr_replaceFirstWithCh(a, NULL, "X"); /* 状态 NULL_TARGET，内容 a-b-c */
    CHECK_EQ_INT(jcstr_getStatus(abnormal), JC_STR__NULL_TARGET);
    expectString(jcstr_replaceAllWithInst(a, "a", abnormal), JC_STR__AVAILABLE, "a-b-c-b-c");
    jcstr_delete(abnormal);

    jcstr_delete(a);
    jcstr_delete(rep);
    jcstr_delete(empty);
    jcstr_delete(nullBuf);
}

/* ------------------------------------------------------ startWith / endWith */

static void testAffix(void) {
    jc_String a = jcstr_newFrom("hello world");
    jc_String prefix = jcstr_newFrom("hello");
    jc_String suffix = jcstr_newFrom("world");
    jc_String empty = jcstr_newFrom("");
    jc_String single = jcstr_newFrom("x");

    CHECK(jcstr_startWithCh(a, "hello"));
    CHECK(!jcstr_startWithCh(a, "world"));
    CHECK(jcstr_startWithCh(a, ""));
    CHECK(!jcstr_startWithCh(a, NULL));
    CHECK(jcstr_startWithCh(a, "hello world")); /* 前缀等于整个串 */
    CHECK(jcstr_endWithCh(a, "hello world"));   /* 后缀等于整个串 */
    CHECK(!jcstr_startWithCh(a, "hello world!")); /* 比主体长 */

    CHECK(jcstr_endWithCh(a, "world"));
    CHECK(!jcstr_endWithCh(a, "hello"));
    CHECK(jcstr_endWithCh(a, ""));
    CHECK(!jcstr_endWithCh(a, NULL));
    CHECK(!jcstr_endWithCh(a, "!hello world!"));

    CHECK(jcstr_startWithInst(a, prefix));
    CHECK(!jcstr_startWithInst(a, suffix));
    CHECK(jcstr_endWithInst(a, suffix));
    CHECK(!jcstr_endWithInst(a, prefix));
    CHECK(!jcstr_startWithInst(a, NULL));
    CHECK(!jcstr_endWithInst(a, NULL));
    CHECK(!jcstr_startWithInst(NULL, prefix));
    CHECK(!jcstr_endWithInst(NULL, suffix));

    /* 两个变体一致 */
    CHECK(jcstr_startWithInst(a, prefix) == jcstr_startWithCh(a, "hello"));
    CHECK(jcstr_endWithInst(a, suffix) == jcstr_endWithCh(a, "world"));

    /* 空串是任何有效字符串的前后缀 */
    CHECK(jcstr_startWithInst(a, empty));
    CHECK(jcstr_endWithInst(a, empty));

    /* affix 的 buffer 无效 → false，而不是按空串处理 */
    jc_String nullBuf = jcstr_newFrom(NULL);
    CHECK(!jcstr_startWithInst(a, nullBuf));
    CHECK(!jcstr_endWithInst(a, nullBuf));
    CHECK(!jcstr_startWithCh(nullBuf, "x"));
    CHECK(!jcstr_endWithCh(nullBuf, "x"));
    CHECK(!jcstr_endWithInst(nullBuf, empty));

    /* 单字符 */
    jc_String one = jcstr_newFrom("x");
    CHECK(jcstr_startWithCh(single, "x"));
    CHECK(jcstr_endWithCh(single, "x"));
    CHECK(jcstr_startWithInst(single, one));
    CHECK(jcstr_endWithInst(single, one));
    jcstr_delete(one);

    jcstr_delete(a);
    jcstr_delete(prefix);
    jcstr_delete(suffix);
    jcstr_delete(empty);
    jcstr_delete(single);
    jcstr_delete(nullBuf);
}

/* ------------------------------------------- isEmpty / isBlank / equals 族 */

static void testEmptyBlankEquals(void) {
    jc_String a = jcstr_newFrom("abc");
    jc_String b = jcstr_newFrom("abc");
    jc_String c = jcstr_newFrom("abd");
    jc_String empty1 = jcstr_newFrom("");
    jc_String empty2 = jcstr_newFrom("");
    jc_String nullBuf1 = jcstr_newFrom(NULL);
    jc_String nullBuf2 = jcstr_newFrom(NULL);
    jc_String blank = jcstr_newFrom(" \t\r\n\v\f");
    jc_String padded = jcstr_newFrom(" a ");
    jc_String upper1 = jcstr_newFrom("AbC");
    jc_String upper2 = jcstr_newFrom("aBc");
    jc_String upperShort = jcstr_newFrom("AB");

    /* isEmpty：三种“空”都算空 */
    CHECK(jcstr_isEmpty(NULL));
    CHECK(jcstr_isEmpty(nullBuf1));
    CHECK(jcstr_isEmpty(empty1));
    CHECK(!jcstr_isEmpty(a));
    CHECK(!jcstr_isEmpty(padded));

    /* isBlank：包含 empty，按 mode 判定空白 */
    CHECK(jcstr_isBlank(blank, JC_SPACE_ASCII));
    CHECK(jcstr_isBlank(blank, JC_SPACE_LOCALE));
    CHECK(jcstr_isBlank(blank, UNKNOWN_MODE));
    CHECK(jcstr_isBlank(NULL, JC_SPACE_ASCII));
    CHECK(jcstr_isBlank(nullBuf1, JC_SPACE_ASCII));
    CHECK(jcstr_isBlank(empty1, JC_SPACE_ASCII));
    CHECK(!jcstr_isBlank(padded, JC_SPACE_ASCII));

    /* equalsWithInst 的 NULL / buffer / 空串表格 */
    CHECK(jcstr_equalsWithInst(a, b));
    CHECK(!jcstr_equalsWithInst(a, c));
    CHECK(jcstr_equalsWithInst(NULL, NULL));
    CHECK(!jcstr_equalsWithInst(NULL, a));
    CHECK(!jcstr_equalsWithInst(a, NULL));
    CHECK(jcstr_equalsWithInst(nullBuf1, nullBuf2));
    CHECK(!jcstr_equalsWithInst(nullBuf1, empty1));
    CHECK(!jcstr_equalsWithInst(empty1, nullBuf1));
    CHECK(jcstr_equalsWithInst(empty1, empty2));
    CHECK(!jcstr_equalsWithInst(empty1, a));
    CHECK(!jcstr_equalsWithInst(a, empty1));

    /* equalsWithCh */
    CHECK(jcstr_equalsWithCh(a, "abc"));
    CHECK(!jcstr_equalsWithCh(a, "abd"));
    CHECK(!jcstr_equalsWithCh(NULL, "abc"));
    CHECK(!jcstr_equalsWithCh(NULL, NULL));
    CHECK(jcstr_equalsWithCh(nullBuf1, NULL));
    CHECK(!jcstr_equalsWithCh(nullBuf1, ""));
    CHECK(jcstr_equalsWithCh(empty1, ""));
    CHECK(!jcstr_equalsWithCh(empty1, "x"));
    CHECK(!jcstr_equalsWithCh(a, ""));

    /* equalsIgnoreCaseWithInst：先比长度，再按 mode 转小写 */
    CHECK(jcstr_equalsIgnoreCaseWithInst(upper1, upper2, JC_SPACE_ASCII));
    CHECK(jcstr_equalsIgnoreCaseWithInst(upper1, upper2, JC_SPACE_LOCALE));
    CHECK(jcstr_equalsIgnoreCaseWithInst(upper1, upper2, UNKNOWN_MODE));
    CHECK(!jcstr_equalsIgnoreCaseWithInst(upper1, upperShort, JC_SPACE_ASCII));
    CHECK(!jcstr_equalsIgnoreCaseWithInst(upper1, c, JC_SPACE_ASCII));
    CHECK(jcstr_equalsIgnoreCaseWithInst(NULL, NULL, JC_SPACE_ASCII));
    CHECK(!jcstr_equalsIgnoreCaseWithInst(NULL, upper1, JC_SPACE_ASCII));
    CHECK(jcstr_equalsIgnoreCaseWithInst(nullBuf1, nullBuf2, JC_SPACE_ASCII));
    CHECK(!jcstr_equalsIgnoreCaseWithInst(nullBuf1, empty1, JC_SPACE_ASCII));
    CHECK(jcstr_equalsIgnoreCaseWithInst(empty1, empty2, JC_SPACE_ASCII));

    /* equalsIgnoreCaseWithCh */
    CHECK(jcstr_equalsIgnoreCaseWithCh(upper1, "aBc", JC_SPACE_ASCII));
    CHECK(jcstr_equalsIgnoreCaseWithCh(upper1, "aBc", JC_SPACE_LOCALE));
    CHECK(!jcstr_equalsIgnoreCaseWithCh(upper1, "ab", JC_SPACE_ASCII));
    CHECK(!jcstr_equalsIgnoreCaseWithCh(upper1, "aBcD", JC_SPACE_ASCII));
    CHECK(!jcstr_equalsIgnoreCaseWithCh(NULL, "aBc", JC_SPACE_ASCII));
    CHECK(jcstr_equalsIgnoreCaseWithCh(nullBuf1, NULL, JC_SPACE_ASCII));
    CHECK(!jcstr_equalsIgnoreCaseWithCh(nullBuf1, "", JC_SPACE_ASCII));
    CHECK(jcstr_equalsIgnoreCaseWithCh(empty1, "", JC_SPACE_ASCII));

    jcstr_delete(a);
    jcstr_delete(b);
    jcstr_delete(c);
    jcstr_delete(empty1);
    jcstr_delete(empty2);
    jcstr_delete(nullBuf1);
    jcstr_delete(nullBuf2);
    jcstr_delete(blank);
    jcstr_delete(padded);
    jcstr_delete(upper1);
    jcstr_delete(upper2);
    jcstr_delete(upperShort);
}

/* ----------------------------------------------------------- contains */

static void testContains(void) {
    jc_String a = jcstr_newFrom("hello world");
    jc_String yes = jcstr_newFrom("world");
    jc_String no = jcstr_newFrom("zzz");
    jc_String empty = jcstr_newFrom("");
    jc_String nullBuf1 = jcstr_newFrom(NULL);
    jc_String nullBuf2 = jcstr_newFrom(NULL);

    CHECK(jcstr_containsWithInst(a, yes));
    CHECK(!jcstr_containsWithInst(a, no));
    CHECK(jcstr_containsWithInst(a, empty));
    CHECK(jcstr_containsWithInst(NULL, NULL)); /* NULL 包含 NULL */
    CHECK(!jcstr_containsWithInst(NULL, a));
    CHECK(!jcstr_containsWithInst(a, NULL));
    CHECK(jcstr_containsWithInst(nullBuf1, nullBuf2));
    CHECK(!jcstr_containsWithInst(nullBuf1, empty));
    CHECK(!jcstr_containsWithInst(empty, nullBuf1));

    CHECK(jcstr_containsWithCh(a, "world"));
    CHECK(!jcstr_containsWithCh(a, "zzz"));
    CHECK(jcstr_containsWithCh(a, ""));
    CHECK(!jcstr_containsWithCh(NULL, "x"));
    CHECK(jcstr_containsWithCh(nullBuf1, NULL));
    CHECK(!jcstr_containsWithCh(nullBuf1, ""));

    /* 忽略大小写 */
    jc_String upper = jcstr_newFrom("Hello World");
    jc_String needle = jcstr_newFrom("WORLD");
    jc_String missing = jcstr_newFrom("WORLDX");

    CHECK(jcstr_containsIgnoreCaseWithInst(upper, needle, JC_SPACE_ASCII));
    CHECK(jcstr_containsIgnoreCaseWithInst(upper, needle, JC_SPACE_LOCALE));
    CHECK(jcstr_containsIgnoreCaseWithInst(upper, needle, UNKNOWN_MODE));
    CHECK(!jcstr_containsIgnoreCaseWithInst(upper, missing, JC_SPACE_ASCII));
    CHECK(jcstr_containsIgnoreCaseWithInst(upper, empty, JC_SPACE_ASCII));
    CHECK(jcstr_containsIgnoreCaseWithInst(NULL, NULL, JC_SPACE_ASCII));
    CHECK(!jcstr_containsIgnoreCaseWithInst(NULL, upper, JC_SPACE_ASCII));
    CHECK(jcstr_containsIgnoreCaseWithInst(nullBuf1, nullBuf2, JC_SPACE_ASCII));
    CHECK(!jcstr_containsIgnoreCaseWithInst(nullBuf1, empty, JC_SPACE_ASCII));

    CHECK(jcstr_containsIgnoreCaseWithCh(upper, "WORLD", JC_SPACE_ASCII));
    CHECK(jcstr_containsIgnoreCaseWithCh(upper, "WORLD", JC_SPACE_LOCALE));
    CHECK(!jcstr_containsIgnoreCaseWithCh(upper, "WORLDX", JC_SPACE_ASCII));
    CHECK(jcstr_containsIgnoreCaseWithCh(upper, "", JC_SPACE_ASCII));
    CHECK(!jcstr_containsIgnoreCaseWithCh(NULL, "x", JC_SPACE_ASCII));
    CHECK(jcstr_containsIgnoreCaseWithCh(nullBuf1, NULL, JC_SPACE_ASCII));
    CHECK(!jcstr_containsIgnoreCaseWithCh(nullBuf1, "", JC_SPACE_ASCII));

    /* 文档：equals 为真时 contains 必然为真 */
    CHECK(jcstr_equalsWithInst(a, yes) || jcstr_containsWithInst(a, yes));
    CHECK(jcstr_equalsWithInst(a, a) && jcstr_containsWithInst(a, a));

    jcstr_delete(a);
    jcstr_delete(yes);
    jcstr_delete(no);
    jcstr_delete(empty);
    jcstr_delete(nullBuf1);
    jcstr_delete(nullBuf2);
    jcstr_delete(upper);
    jcstr_delete(needle);
    jcstr_delete(missing);
}

/* ------------------------------------------------------------ compare */

static void testCompare(void) {
    jc_String a = jcstr_newFrom("abc");
    jc_String b = jcstr_newFrom("abd");
    jc_String same = jcstr_newFrom("abc");
    jc_String empty = jcstr_newFrom("");
    jc_String nullBuf1 = jcstr_newFrom(NULL);
    jc_String nullBuf2 = jcstr_newFrom(NULL);
    jc_String upper1 = jcstr_newFrom("AbC");
    jc_String upper2 = jcstr_newFrom("aBc");
    jc_String upperDiff = jcstr_newFrom("ABD");
    int r = 999;

    /* compareWithInst */
    CHECK_EQ_INT(jcstr_compareWithInst(a, b, &r), JC_STR__SUCCESSFUL_OP);
    CHECK(r < 0);
    r = 999;
    CHECK_EQ_INT(jcstr_compareWithInst(a, same, &r), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(r, 0);
    r = 999;
    CHECK_EQ_INT(jcstr_compareWithInst(b, a, &r), JC_STR__SUCCESSFUL_OP);
    CHECK(r > 0);

    r = 999;
    CHECK_EQ_INT(jcstr_compareWithInst(NULL, NULL, &r), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(r, 0);
    r = 999;
    CHECK_EQ_INT(jcstr_compareWithInst(NULL, a, &r), JC_STR__NULL);
    CHECK_EQ_INT(r, 999);
    r = 999;
    CHECK_EQ_INT(jcstr_compareWithInst(a, NULL, &r), JC_STR__NULL);
    CHECK_EQ_INT(r, 999);
    r = 999;
    CHECK_EQ_INT(jcstr_compareWithInst(nullBuf1, nullBuf2, &r), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(r, 0);
    r = 999;
    CHECK_EQ_INT(jcstr_compareWithInst(nullBuf1, a, &r), JC_STR__NULL_BUFFER);
    CHECK_EQ_INT(r, 999);
    r = 999;
    CHECK_EQ_INT(jcstr_compareWithInst(empty, nullBuf1, &r), JC_STR__NULL_BUFFER);
    CHECK_EQ_INT(r, 999);
    CHECK_EQ_INT(jcstr_compareWithInst(a, b, NULL), JC_STR__NULL_RECEIVER);

    /* 文档：equals(a,b) == (compare(a,b,&r)==SUCCESSFUL_OP && r==0) */
    r = 999;
    CHECK_EQ_INT(jcstr_compareWithInst(a, same, &r), JC_STR__SUCCESSFUL_OP);
    CHECK(jcstr_equalsWithInst(a, same) == (r == 0));
    r = 999;
    CHECK_EQ_INT(jcstr_compareWithInst(a, b, &r), JC_STR__SUCCESSFUL_OP);
    CHECK(jcstr_equalsWithInst(a, b) == (r == 0));
    r = 999;
    CHECK_EQ_INT(jcstr_compareWithInst(NULL, NULL, &r), JC_STR__SUCCESSFUL_OP);
    CHECK(jcstr_equalsWithInst(NULL, NULL) == (r == 0));

    /* compareWithCh */
    r = 999;
    CHECK_EQ_INT(jcstr_compareWithCh(a, "abc", &r), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(r, 0);
    r = 999;
    CHECK_EQ_INT(jcstr_compareWithCh(a, "abd", &r), JC_STR__SUCCESSFUL_OP);
    CHECK(r < 0);
    r = 999;
    CHECK_EQ_INT(jcstr_compareWithCh(b, "abc", &r), JC_STR__SUCCESSFUL_OP);
    CHECK(r > 0);
    r = 999;
    CHECK_EQ_INT(jcstr_compareWithCh(nullBuf1, NULL, &r), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(r, 0);
    r = 999;
    CHECK_EQ_INT(jcstr_compareWithCh(nullBuf1, "x", &r), JC_STR__NULL_BUFFER);
    CHECK_EQ_INT(r, 999);
    CHECK_EQ_INT(jcstr_compareWithCh(NULL, "x", &r), JC_STR__NULL);
    CHECK_EQ_INT(jcstr_compareWithCh(a, "abc", NULL), JC_STR__NULL_RECEIVER);

    /* compareIgnoreCaseWithInst */
    r = 999;
    CHECK_EQ_INT(jcstr_compareIgnoreCaseWithInst(upper1, upper2, &r, JC_SPACE_ASCII),
                 JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(r, 0);
    r = 999;
    CHECK_EQ_INT(jcstr_compareIgnoreCaseWithInst(upper1, upper2, &r, JC_SPACE_LOCALE),
                 JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(r, 0);
    r = 999;
    CHECK_EQ_INT(jcstr_compareIgnoreCaseWithInst(upper1, upperDiff, &r, JC_SPACE_ASCII),
                 JC_STR__SUCCESSFUL_OP);
    CHECK(r < 0);
    r = 999;
    CHECK_EQ_INT(jcstr_compareIgnoreCaseWithInst(NULL, NULL, &r, JC_SPACE_ASCII),
                 JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(r, 0);
    r = 999;
    CHECK_EQ_INT(jcstr_compareIgnoreCaseWithInst(nullBuf1, nullBuf2, &r, JC_SPACE_ASCII),
                 JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(r, 0);
    r = 999;
    CHECK_EQ_INT(jcstr_compareIgnoreCaseWithInst(nullBuf1, upper1, &r, JC_SPACE_ASCII),
                 JC_STR__NULL_BUFFER);
    CHECK_EQ_INT(r, 999);
    CHECK_EQ_INT(jcstr_compareIgnoreCaseWithInst(upper1, upper2, NULL, JC_SPACE_ASCII),
                 JC_STR__NULL_RECEIVER);

    /* compareIgnoreCaseWithCh */
    r = 999;
    CHECK_EQ_INT(jcstr_compareIgnoreCaseWithCh(upper1, "aBc", &r, JC_SPACE_ASCII),
                 JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(r, 0);
    r = 999;
    CHECK_EQ_INT(jcstr_compareIgnoreCaseWithCh(upper1, "abd", &r, JC_SPACE_ASCII),
                 JC_STR__SUCCESSFUL_OP);
    CHECK(r < 0);
    r = 999;
    CHECK_EQ_INT(jcstr_compareIgnoreCaseWithCh(nullBuf1, NULL, &r, JC_SPACE_ASCII),
                 JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(r, 0);
    r = 999;
    CHECK_EQ_INT(jcstr_compareIgnoreCaseWithCh(nullBuf1, "x", &r, JC_SPACE_ASCII),
                 JC_STR__NULL_BUFFER);
    CHECK_EQ_INT(r, 999);
    CHECK_EQ_INT(jcstr_compareIgnoreCaseWithCh(NULL, "x", &r, JC_SPACE_ASCII),
                 JC_STR__NULL);
    CHECK_EQ_INT(jcstr_compareIgnoreCaseWithCh(upper1, "aBc", NULL, JC_SPACE_ASCII),
                 JC_STR__NULL_RECEIVER);

    jcstr_delete(a);
    jcstr_delete(b);
    jcstr_delete(same);
    jcstr_delete(empty);
    jcstr_delete(nullBuf1);
    jcstr_delete(nullBuf2);
    jcstr_delete(upper1);
    jcstr_delete(upper2);
    jcstr_delete(upperDiff);
}

/* --------------------------------------------------------- toCharArray */

static void testToCharArray(void) {
    jc_String a = jcstr_newFrom("hello");
    char* copy = jcstr_toCharArray(a);
    CHECK(copy != NULL);
    CHECK(strcmp(copy, "hello") == 0);
    free(copy);

    jc_String empty = jcstr_newFrom("");
    copy = jcstr_toCharArray(empty);
    CHECK(copy != NULL);
    CHECK_EQ_INT(strlen(copy), 0);
    free(copy);

    jc_String single = jcstr_newFrom("q");
    copy = jcstr_toCharArray(single);
    CHECK(copy != NULL);
    CHECK(strcmp(copy, "q") == 0);
    free(copy);

    CHECK(jcstr_toCharArray(NULL) == NULL);

    jc_String nullBuf = jcstr_newFrom(NULL);
    CHECK(jcstr_toCharArray(nullBuf) == NULL);

    jcstr_delete(a);
    jcstr_delete(empty);
    jcstr_delete(single);
    jcstr_delete(nullBuf);
}

/* -------------------------------------------------------- toInt 系列 */

static void testToInt(void) {
    jc_String a = jcstr_newFrom("12345");
    jc_String neg = jcstr_newFrom("  -42  ");
    jc_String plus = jcstr_newFrom("+7");
    jc_String zero = jcstr_newFrom("0");
    jc_String bad = jcstr_newFrom("12x");
    jc_String alpha = jcstr_newFrom("abc");
    jc_String blank = jcstr_newFrom("   ");
    jc_String empty = jcstr_newFrom("");
    jc_String nullBuf = jcstr_newFrom(NULL);
    int v = 0;

    CHECK_EQ_INT(jcstr_toInt(a, &v, JC_SPACE_ASCII), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(v, 12345);
    v = 0;
    CHECK_EQ_INT(jcstr_toInt(neg, &v, JC_SPACE_ASCII), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(v, -42);
    v = 0;
    CHECK_EQ_INT(jcstr_toInt(neg, &v, JC_SPACE_LOCALE), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(v, -42);
    v = 0;
    CHECK_EQ_INT(jcstr_toInt(plus, &v, UNKNOWN_MODE), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(v, 7);
    v = 9;
    CHECK_EQ_INT(jcstr_toInt(zero, &v, JC_SPACE_ASCII), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(v, 0);

    /* 格式错误 / 全空白 / 空 / NULL / buffer 为 NULL */
    v = 77;
    CHECK_EQ_INT(jcstr_toInt(bad, &v, JC_SPACE_ASCII), JC_STR__NOT_INT);
    CHECK_EQ_INT(v, 77);
    CHECK_EQ_INT(jcstr_toInt(alpha, &v, JC_SPACE_ASCII), JC_STR__NOT_INT);
    CHECK_EQ_INT(jcstr_toInt(blank, &v, JC_SPACE_ASCII), JC_STR__BLANK);
    CHECK_EQ_INT(jcstr_toInt(empty, &v, JC_SPACE_ASCII), JC_STR__EMPTY);
    CHECK_EQ_INT(jcstr_toInt(NULL, &v, JC_SPACE_ASCII), JC_STR__EMPTY);
    CHECK_EQ_INT(jcstr_toInt(nullBuf, &v, JC_SPACE_ASCII), JC_STR__EMPTY);

    /* 溢出 */
    jc_String huge = jcstr_newFrom("99999999999999999999999999");
    v = 77;
    CHECK_EQ_INT(jcstr_toInt(huge, &v, JC_SPACE_ASCII), JC_STR__OVERFLOW_INT);
    CHECK_EQ_INT(v, 77);
    jcstr_delete(huge);

    /* int 边界；十六进制、中间空白被拒绝 */
    jc_String intMax = jcstr_newFrom("2147483647");
    jc_String intMin = jcstr_newFrom("-2147483648");
    jc_String intOver = jcstr_newFrom("2147483648");
    jc_String intUnder = jcstr_newFrom("-2147483649");
    jc_String hexStr = jcstr_newFrom("0x10");
    jc_String innerSpace = jcstr_newFrom("1 2");
    v = 0;
    CHECK_EQ_INT(jcstr_toInt(intMax, &v, JC_SPACE_ASCII), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(v, INT_MAX);
    v = 0;
    CHECK_EQ_INT(jcstr_toInt(intMin, &v, JC_SPACE_ASCII), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(v, INT_MIN);
    CHECK_EQ_INT(jcstr_toInt(intOver, &v, JC_SPACE_ASCII), JC_STR__OVERFLOW_INT);
    CHECK_EQ_INT(jcstr_toInt(intUnder, &v, JC_SPACE_ASCII), JC_STR__OVERFLOW_INT);
    CHECK_EQ_INT(jcstr_toInt(hexStr, &v, JC_SPACE_ASCII), JC_STR__NOT_INT);
    CHECK_EQ_INT(jcstr_toInt(innerSpace, &v, JC_SPACE_ASCII), JC_STR__NOT_INT);
    jcstr_delete(intMax);
    jcstr_delete(intMin);
    jcstr_delete(intOver);
    jcstr_delete(intUnder);
    jcstr_delete(hexStr);
    jcstr_delete(innerSpace);

    /* 输出指针为 NULL */
    CHECK_EQ_INT(jcstr_toInt(a, NULL, JC_SPACE_ASCII), JC_STR__NULL_INT);

    /* 状态异常实例返回自身状态 */
    jc_String abnormal = jcstr_replaceFirstWithCh(a, NULL, "x");
    CHECK_EQ_INT(jcstr_getStatus(abnormal), JC_STR__NULL_TARGET);
    v = 77;
    CHECK_EQ_INT(jcstr_toInt(abnormal, &v, JC_SPACE_ASCII), JC_STR__NULL_TARGET);
    CHECK_EQ_INT(v, 77);
    jcstr_delete(abnormal);

    jcstr_delete(a);
    jcstr_delete(neg);
    jcstr_delete(plus);
    jcstr_delete(zero);
    jcstr_delete(bad);
    jcstr_delete(alpha);
    jcstr_delete(blank);
    jcstr_delete(empty);
    jcstr_delete(nullBuf);
}

static void testToLong(void) {
    jc_String a = jcstr_newFrom("123456789");
    jc_String neg = jcstr_newFrom("  -42  ");
    jc_String bad = jcstr_newFrom("12x");
    jc_String blank = jcstr_newFrom(" \t ");
    jc_String empty = jcstr_newFrom("");
    jc_String nullBuf = jcstr_newFrom(NULL);
    long v = 0;

    CHECK_EQ_INT(jcstr_toLong(a, &v, JC_SPACE_ASCII), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(v, 123456789L);
    v = 0;
    CHECK_EQ_INT(jcstr_toLong(neg, &v, JC_SPACE_ASCII), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(v, -42L);
    v = 0;
    CHECK_EQ_INT(jcstr_toLong(neg, &v, JC_SPACE_LOCALE), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(v, -42L);

    v = 77;
    CHECK_EQ_INT(jcstr_toLong(bad, &v, JC_SPACE_ASCII), JC_STR__NOT_LONG);
    CHECK_EQ_INT(v, 77);
    CHECK_EQ_INT(jcstr_toLong(blank, &v, JC_SPACE_ASCII), JC_STR__BLANK);
    CHECK_EQ_INT(jcstr_toLong(empty, &v, JC_SPACE_ASCII), JC_STR__EMPTY);
    CHECK_EQ_INT(jcstr_toLong(NULL, &v, JC_SPACE_ASCII), JC_STR__EMPTY);
    CHECK_EQ_INT(jcstr_toLong(nullBuf, &v, JC_SPACE_ASCII), JC_STR__EMPTY);

    jc_String huge = jcstr_newFrom("99999999999999999999999999");
    v = 77;
    CHECK_EQ_INT(jcstr_toLong(huge, &v, JC_SPACE_ASCII), JC_STR__OVERFLOW_LONG);
    CHECK_EQ_INT(v, 77);
    jcstr_delete(huge);

    CHECK_EQ_INT(jcstr_toLong(a, NULL, JC_SPACE_ASCII), JC_STR__NULL_LONG);

    jc_String abnormal = jcstr_replaceFirstWithCh(a, NULL, "x");
    v = 77;
    CHECK_EQ_INT(jcstr_toLong(abnormal, &v, JC_SPACE_ASCII), JC_STR__NULL_TARGET);
    CHECK_EQ_INT(v, 77);
    jcstr_delete(abnormal);

    jcstr_delete(a);
    jcstr_delete(neg);
    jcstr_delete(bad);
    jcstr_delete(blank);
    jcstr_delete(empty);
    jcstr_delete(nullBuf);
}

static void testToLongLong(void) {
    jc_String a = jcstr_newFrom("1234567890123");
    jc_String neg = jcstr_newFrom("  -9000000000  ");
    jc_String bad = jcstr_newFrom("12x");
    jc_String blank = jcstr_newFrom("   ");
    jc_String empty = jcstr_newFrom("");
    jc_String nullBuf = jcstr_newFrom(NULL);
    long long v = 0;

    CHECK_EQ_INT(jcstr_toLongLong(a, &v, JC_SPACE_ASCII), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(v, 1234567890123LL);
    v = 0;
    CHECK_EQ_INT(jcstr_toLongLong(neg, &v, JC_SPACE_ASCII), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(v, -9000000000LL);
    v = 0;
    CHECK_EQ_INT(jcstr_toLongLong(neg, &v, JC_SPACE_LOCALE), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(v, -9000000000LL);

    v = 77;
    CHECK_EQ_INT(jcstr_toLongLong(bad, &v, JC_SPACE_ASCII), JC_STR__NOT_LONGLONG);
    CHECK_EQ_INT(v, 77);
    CHECK_EQ_INT(jcstr_toLongLong(blank, &v, JC_SPACE_ASCII), JC_STR__BLANK);
    CHECK_EQ_INT(jcstr_toLongLong(empty, &v, JC_SPACE_ASCII), JC_STR__EMPTY);
    CHECK_EQ_INT(jcstr_toLongLong(NULL, &v, JC_SPACE_ASCII), JC_STR__EMPTY);
    CHECK_EQ_INT(jcstr_toLongLong(nullBuf, &v, JC_SPACE_ASCII), JC_STR__EMPTY);

    /* 超过 long long 的边界 */
    jc_String overPos = jcstr_newFrom("9223372036854775808");
    jc_String overNeg = jcstr_newFrom("-9223372036854775809");
    v = 77;
    CHECK_EQ_INT(jcstr_toLongLong(overPos, &v, JC_SPACE_ASCII), JC_STR__OVERFLOW_LONGLONG);
    CHECK_EQ_INT(v, 77);
    CHECK_EQ_INT(jcstr_toLongLong(overNeg, &v, JC_SPACE_ASCII), JC_STR__OVERFLOW_LONGLONG);
    CHECK_EQ_INT(v, 77);

    /* long long 的精确边界 */
    jc_String maxLL = jcstr_newFrom("9223372036854775807");
    jc_String minLL = jcstr_newFrom("-9223372036854775808");
    v = 0;
    CHECK_EQ_INT(jcstr_toLongLong(maxLL, &v, JC_SPACE_ASCII), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(v, LLONG_MAX);
    v = 0;
    CHECK_EQ_INT(jcstr_toLongLong(minLL, &v, JC_SPACE_ASCII), JC_STR__SUCCESSFUL_OP);
    CHECK_EQ_INT(v, LLONG_MIN);
    jcstr_delete(maxLL);
    jcstr_delete(minLL);

    CHECK_EQ_INT(jcstr_toLongLong(a, NULL, JC_SPACE_ASCII), JC_STR__NULL_LONGLONG);

    jc_String abnormal = jcstr_replaceFirstWithCh(a, NULL, "x");
    v = 77;
    CHECK_EQ_INT(jcstr_toLongLong(abnormal, &v, JC_SPACE_ASCII), JC_STR__NULL_TARGET);
    CHECK_EQ_INT(v, 77);
    jcstr_delete(abnormal);

    jcstr_delete(a);
    jcstr_delete(neg);
    jcstr_delete(bad);
    jcstr_delete(blank);
    jcstr_delete(empty);
    jcstr_delete(nullBuf);
    jcstr_delete(overPos);
    jcstr_delete(overNeg);
}

static void testToFloat(void) {
    jc_String basic = jcstr_newFrom("3.5");
    jc_String exponent = jcstr_newFrom("1e2");
    jc_String hex = jcstr_newFrom("0x1.8p1");
    jc_String inf = jcstr_newFrom("inf");
    jc_String nan = jcstr_newFrom("nan");
    jc_String big = jcstr_newFrom("1e40");
    jc_String tooBig = jcstr_newFrom("1e400");
    jc_String bad = jcstr_newFrom("3.5x");
    jc_String alpha = jcstr_newFrom("abc");
    jc_String blank = jcstr_newFrom("   ");
    jc_String empty = jcstr_newFrom("");
    jc_String nullBuf = jcstr_newFrom(NULL);
    float v = 0.0f;

    CHECK_EQ_INT(jcstr_toFloat(basic, &v, JC_SPACE_ASCII), JC_STR__SUCCESSFUL_OP);
    CHECK(v > 3.49f && v < 3.51f);
    v = 0.0f;
    CHECK_EQ_INT(jcstr_toFloat(exponent, &v, JC_SPACE_ASCII), JC_STR__SUCCESSFUL_OP);
    CHECK(v > 99.9f && v < 100.1f);
    v = 0.0f;
    CHECK_EQ_INT(jcstr_toFloat(hex, &v, JC_SPACE_ASCII), JC_STR__SUCCESSFUL_OP);
    CHECK(v > 2.99f && v < 3.01f);
    v = 0.0f;
    CHECK_EQ_INT(jcstr_toFloat(inf, &v, JC_SPACE_ASCII), JC_STR__SUCCESSFUL_OP);
    CHECK(isinf(v));
    v = 0.0f;
    CHECK_EQ_INT(jcstr_toFloat(nan, &v, JC_SPACE_ASCII), JC_STR__SUCCESSFUL_OP);
    CHECK(isnan(v));

    /* 超出 float 范围 */
    v = 77.0f;
    CHECK_EQ_INT(jcstr_toFloat(big, &v, JC_SPACE_ASCII), JC_STR__OVERFLOW_FLOAT);
    CHECK_EQ_INT(v, 77);
    CHECK_EQ_INT(jcstr_toFloat(tooBig, &v, JC_SPACE_ASCII), JC_STR__OVERFLOW_FLOAT);
    CHECK_EQ_INT(v, 77);

    /*
     * 文档内部有一处矛盾：String.md 的“接口行为”第 1 条写 toFloat 用 strtof、
     * errno == ERANGE 视为 OVERFLOW_FLOAT；但同文件“注意”段与 StringSemantics.md
     * 都写的是 strtod。实测库用 strtod + FLT_MAX 上界检查，所以下溢输入
     * （如 "1e-50"）返回 SUCCESSFUL_OP / 0.0f。此处不把它断言成 FAIL，
     * 以免把文档矛盾误判为库 bug；详见最终报告。
     */

    /* 格式错误：失败不改写 *result */
    v = 77.0f;
    CHECK_EQ_INT(jcstr_toFloat(bad, &v, JC_SPACE_ASCII), JC_STR__NOT_FLOAT);
    CHECK_EQ_INT(v, 77);
    v = 77.0f;
    CHECK_EQ_INT(jcstr_toFloat(alpha, &v, JC_SPACE_ASCII), JC_STR__NOT_FLOAT);
    CHECK_EQ_INT(v, 77);

    CHECK_EQ_INT(jcstr_toFloat(blank, &v, JC_SPACE_ASCII), JC_STR__BLANK);
    CHECK_EQ_INT(jcstr_toFloat(empty, &v, JC_SPACE_ASCII), JC_STR__EMPTY);
    CHECK_EQ_INT(jcstr_toFloat(NULL, &v, JC_SPACE_ASCII), JC_STR__EMPTY);
    CHECK_EQ_INT(jcstr_toFloat(nullBuf, &v, JC_SPACE_ASCII), JC_STR__EMPTY);
    CHECK_EQ_INT(jcstr_toFloat(basic, NULL, JC_SPACE_ASCII), JC_STR__NULL_FLOAT);

    jc_String abnormal = jcstr_replaceFirstWithCh(basic, NULL, "x");
    v = 77.0f;
    CHECK_EQ_INT(jcstr_toFloat(abnormal, &v, JC_SPACE_ASCII), JC_STR__NULL_TARGET);
    CHECK_EQ_INT(v, 77);
    jcstr_delete(abnormal);

    jcstr_delete(basic);
    jcstr_delete(exponent);
    jcstr_delete(hex);
    jcstr_delete(inf);
    jcstr_delete(nan);
    jcstr_delete(big);
    jcstr_delete(tooBig);
    jcstr_delete(bad);
    jcstr_delete(alpha);
    jcstr_delete(blank);
    jcstr_delete(empty);
    jcstr_delete(nullBuf);
}

static void testToDouble(void) {
    jc_String basic = jcstr_newFrom("2.25");
    jc_String dotFront = jcstr_newFrom(".5");
    jc_String dotBack = jcstr_newFrom("5.");
    jc_String exponent = jcstr_newFrom("1e300");
    jc_String hex = jcstr_newFrom("0x1.8p1");
    jc_String inf = jcstr_newFrom("inf");
    jc_String negInf = jcstr_newFrom("-inf");
    jc_String nan = jcstr_newFrom("nan");
    jc_String tooBig = jcstr_newFrom("1e400");
    jc_String negTooBig = jcstr_newFrom("-1e400");
    jc_String bad = jcstr_newFrom("2.5x");
    jc_String alpha = jcstr_newFrom("abc");
    jc_String blank = jcstr_newFrom("   ");
    jc_String empty = jcstr_newFrom("");
    jc_String nullBuf = jcstr_newFrom(NULL);
    double v = 0.0;

    CHECK_EQ_INT(jcstr_toDouble(basic, &v, JC_SPACE_ASCII), JC_STR__SUCCESSFUL_OP);
    CHECK(v > 2.24 && v < 2.26);
    v = 0.0;
    CHECK_EQ_INT(jcstr_toDouble(dotFront, &v, JC_SPACE_ASCII), JC_STR__SUCCESSFUL_OP);
    CHECK(v > 0.49 && v < 0.51);
    v = 0.0;
    CHECK_EQ_INT(jcstr_toDouble(dotBack, &v, JC_SPACE_ASCII), JC_STR__SUCCESSFUL_OP);
    CHECK(v > 4.99 && v < 5.01);
    v = 0.0;
    CHECK_EQ_INT(jcstr_toDouble(exponent, &v, JC_SPACE_ASCII), JC_STR__SUCCESSFUL_OP);
    CHECK(v > 1e299);
    v = 0.0;
    CHECK_EQ_INT(jcstr_toDouble(hex, &v, JC_SPACE_ASCII), JC_STR__SUCCESSFUL_OP);
    CHECK(v > 2.99 && v < 3.01);
    v = 0.0;
    CHECK_EQ_INT(jcstr_toDouble(inf, &v, JC_SPACE_ASCII), JC_STR__SUCCESSFUL_OP);
    CHECK(isinf(v) && v > 0.0);
    v = 0.0;
    CHECK_EQ_INT(jcstr_toDouble(negInf, &v, JC_SPACE_ASCII), JC_STR__SUCCESSFUL_OP);
    CHECK(isinf(v) && v < 0.0);
    v = 0.0;
    CHECK_EQ_INT(jcstr_toDouble(nan, &v, JC_SPACE_ASCII), JC_STR__SUCCESSFUL_OP);
    CHECK(isnan(v));

    /* 超出 double 范围（ERANGE） */
    v = 77.0;
    CHECK_EQ_INT(jcstr_toDouble(tooBig, &v, JC_SPACE_ASCII), JC_STR__OVERFLOW_DOUBLE);
    CHECK_EQ_INT(v, 77);
    CHECK_EQ_INT(jcstr_toDouble(negTooBig, &v, JC_SPACE_ASCII), JC_STR__OVERFLOW_DOUBLE);

    /* 格式错误不改写 *result */
    v = 77.0;
    CHECK_EQ_INT(jcstr_toDouble(bad, &v, JC_SPACE_ASCII), JC_STR__NOT_DOUBLE);
    CHECK_EQ_INT(v, 77);
    v = 77.0;
    CHECK_EQ_INT(jcstr_toDouble(alpha, &v, JC_SPACE_ASCII), JC_STR__NOT_DOUBLE);
    CHECK_EQ_INT(v, 77);

    CHECK_EQ_INT(jcstr_toDouble(blank, &v, JC_SPACE_ASCII), JC_STR__BLANK);
    CHECK_EQ_INT(jcstr_toDouble(empty, &v, JC_SPACE_ASCII), JC_STR__EMPTY);
    CHECK_EQ_INT(jcstr_toDouble(NULL, &v, JC_SPACE_ASCII), JC_STR__EMPTY);
    CHECK_EQ_INT(jcstr_toDouble(nullBuf, &v, JC_SPACE_ASCII), JC_STR__EMPTY);
    CHECK_EQ_INT(jcstr_toDouble(basic, NULL, JC_SPACE_ASCII), JC_STR__NULL_DOUBLE);

    jc_String abnormal = jcstr_replaceFirstWithCh(basic, NULL, "x");
    v = 77.0;
    CHECK_EQ_INT(jcstr_toDouble(abnormal, &v, JC_SPACE_ASCII), JC_STR__NULL_TARGET);
    CHECK_EQ_INT(v, 77);
    jcstr_delete(abnormal);

    jcstr_delete(basic);
    jcstr_delete(dotFront);
    jcstr_delete(dotBack);
    jcstr_delete(exponent);
    jcstr_delete(hex);
    jcstr_delete(inf);
    jcstr_delete(negInf);
    jcstr_delete(nan);
    jcstr_delete(tooBig);
    jcstr_delete(negTooBig);
    jcstr_delete(bad);
    jcstr_delete(alpha);
    jcstr_delete(blank);
    jcstr_delete(empty);
    jcstr_delete(nullBuf);
}

/* -------------------------------------------- toLowerCase / toUpperCase */

static void testCaseConversion(void) {
    jc_String a = jcstr_newFrom("HeLLo 123");
    jc_String single = jcstr_newFrom("A");
    jc_String lowerSingle = jcstr_newFrom("b");
    jc_String empty = jcstr_newFrom("");
    jc_String nullBuf = jcstr_newFrom(NULL);

    jc_String lower = jcstr_toLowerCase(a, JC_SPACE_ASCII);
    CHECK(lower != NULL);
    CHECK_EQ_INT(jcstr_getStatus(lower), JC_STR__AVAILABLE);
    CHECK(jcstr_equalsWithCh(lower, "hello 123"));

    jc_String lowerLocale = jcstr_toLowerCase(a, JC_SPACE_LOCALE);
    CHECK(lowerLocale != NULL);
    CHECK(jcstr_equalsWithInst(lower, lowerLocale));

    jc_String lowerUnknown = jcstr_toLowerCase(a, UNKNOWN_MODE);
    CHECK(lowerUnknown != NULL);
    CHECK(jcstr_equalsWithInst(lower, lowerUnknown));

    jc_String upper = jcstr_toUpperCase(a, JC_SPACE_ASCII);
    CHECK(upper != NULL);
    CHECK_EQ_INT(jcstr_getStatus(upper), JC_STR__AVAILABLE);
    CHECK(jcstr_equalsWithCh(upper, "HELLO 123"));

    jc_String upperLocale = jcstr_toUpperCase(a, JC_SPACE_LOCALE);
    CHECK(upperLocale != NULL);
    CHECK(jcstr_equalsWithInst(upper, upperLocale));

    /* 原实例不变 */
    CHECK(jcstr_equalsWithCh(a, "HeLLo 123"));

    /* 单字符 */
    jc_String oneLower = jcstr_toLowerCase(single, JC_SPACE_ASCII);
    CHECK(oneLower != NULL);
    CHECK(jcstr_equalsWithCh(oneLower, "a"));
    jc_String oneUpper = jcstr_toUpperCase(lowerSingle, JC_SPACE_ASCII);
    CHECK(oneUpper != NULL);
    CHECK(jcstr_equalsWithCh(oneUpper, "B"));

    /* 空串 */
    expectString(jcstr_toLowerCase(empty, JC_SPACE_ASCII), JC_STR__AVAILABLE, "");
    expectString(jcstr_toUpperCase(empty, JC_SPACE_ASCII), JC_STR__AVAILABLE, "");

    /* NULL 实例 / buffer 为 NULL */
    CHECK(jcstr_toLowerCase(NULL, JC_SPACE_ASCII) == NULL);
    CHECK(jcstr_toUpperCase(NULL, JC_SPACE_ASCII) == NULL);
    expectNullBuffer(jcstr_toLowerCase(nullBuf, JC_SPACE_ASCII));
    expectNullBuffer(jcstr_toUpperCase(nullBuf, JC_SPACE_ASCII));

    jcstr_delete(lower);
    jcstr_delete(lowerLocale);
    jcstr_delete(lowerUnknown);
    jcstr_delete(upper);
    jcstr_delete(upperLocale);
    jcstr_delete(oneLower);
    jcstr_delete(oneUpper);
    jcstr_delete(a);
    jcstr_delete(single);
    jcstr_delete(lowerSingle);
    jcstr_delete(empty);
    jcstr_delete(nullBuf);
}

/* ----------------------------------------------------- toMutableString */

static void testToMutableString(void) {
    jc_String a = jcstr_newFrom("hello");
    jc_MutableString ms = jcstr_toMutableString(a);
    CHECK(ms != NULL);
    CHECK_EQ_INT(jcms_getStatus(ms), JC_MS__AVAILABLE);
    CHECK_EQ_INT(jcms_getLength(ms), 5);
    CHECK(jcms_equalsWithCh(ms, "hello"));

    jcstr_delete(a); /* 深拷贝：删掉来源后可变实例仍然完整 */
    CHECK(jcms_equalsWithCh(ms, "hello"));
    jcms_delete(ms);

    jc_String empty = jcstr_newFrom("");
    ms = jcstr_toMutableString(empty);
    CHECK(ms != NULL);
    CHECK_EQ_INT(jcms_getStatus(ms), JC_MS__AVAILABLE);
    CHECK_EQ_INT(jcms_getLength(ms), 0);
    CHECK(jcms_equalsWithCh(ms, ""));
    jcms_delete(ms);

    CHECK(jcstr_toMutableString(NULL) == NULL);

    jc_String nullBuf = jcstr_newFrom(NULL);
    ms = jcstr_toMutableString(nullBuf);
    CHECK(ms != NULL);
    CHECK_EQ_INT(jcms_getStatus(ms), JC_MS__NULL_BUFFER);
    CHECK_EQ_INT(jcms_getLength(ms), 0);
    jcms_delete(ms);

    jc_String single = jcstr_newFrom("q");
    ms = jcstr_toMutableString(single);
    CHECK(ms != NULL);
    CHECK(jcms_equalsWithCh(ms, "q"));
    jcms_delete(ms);

    jcstr_delete(empty);
    jcstr_delete(nullBuf);
    jcstr_delete(single);
}

/* ------------------------------------------------------------------ main */

int main(void) {
    dc_start();

    testConstructAndMeta();
    testStatusText();
    testAppend();
    testReverse();
    testSplit();
    testTrim();
    testClone();
    testCharAt();
    testIndexOf();
    testSub();
    testReplace();
    testAffix();
    testEmptyBlankEquals();
    testContains();
    testCompare();
    testToCharArray();
    testToInt();
    testToLong();
    testToLongLong();
    testToFloat();
    testToDouble();
    testCaseConversion();
    testToMutableString();

    return dc_report("String");
}
