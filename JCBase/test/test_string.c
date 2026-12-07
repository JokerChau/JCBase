#include "test_util.h"
#include "../JCBase/JC_String.h"
#include "../JCBase/JC_IO.h"
#include "../JCBase/JC_MutableString.h"
#include "../JCBase/JC_StringCommon.h"

#include <stdlib.h>
#include <string.h>

static void big_title_print(const char* content) {
	color_printf(JC_TEST_COLOR_CYAN, content);
}

static void small_title_print(const char* content) {
	color_printf(JC_TEST_COLOR_YELLOW, content);
}

/* 内容断言：避免 toCharArray 的临时分配 */
#define CHECK_CONTENT(str, expected) \
	CHECK(jcstr_equalsWithCh((str), (expected)))

/* 释放 split 出来的数组 */
static void free_string_array(jc_String* arr, size_t count) {
	if (!arr) return;
	for (size_t i = 0; i < count; i++) {
		jcstr_delete(arr[i]);
	}
	free(arr);
}

/* ========================================================================== */
/* newFrom                                                                    */
/* ========================================================================== */
static void newFrom_for_NULL() {
	small_title_print("newFrom_for_NULL:\n");

	jc_String a = jcstr_newFrom('\0');
	jc_String b = jcstr_newFrom(NULL);

	CHECK(jcstr_getStatus(a) == JC_STR__NULL_BUFFER);
	CHECK(jcstr_getStatus(b) == JC_STR__NULL_BUFFER);

	jcstr_delete(a);
	jcstr_delete(b);
}

static void newFrom_for_empty() {
	small_title_print("newFrom_for_empty:\n");

	jc_String a = jcstr_newFrom("");
	jc_String b = jcstr_newFrom("\0");

	CHECK(jcstr_getStatus(a) == JC_STR__AVAILABLE);
	CHECK(jcstr_getStatus(b) == JC_STR__AVAILABLE);
	CHECK_EQ_INT(jcstr_getLength(a), 0);
	CHECK_EQ_INT(jcstr_getLength(b), 0);

	jcstr_delete(a);
	jcstr_delete(b);
}

static void newFrom_for_literal() {
	small_title_print("newFrom_for_literal:\n");

	jc_String a = jcstr_newFrom("This is string literal");

	CHECK(jcstr_getStatus(a) == JC_STR__AVAILABLE);
	CHECK_EQ_INT(jcstr_getLength(a), 22);
	CHECK_CONTENT(a, "This is string literal");
	CHECK(jcio_writeLineString(stdout, a) == JC_IO__SUCCESSFUL_OP);

	jcstr_delete(a);
}

static void newFrom_for_var() {
	small_title_print("newFrom_for_var:\n");

	char a[19] = "This is string var";
	jc_String b = jcstr_newFrom(a);

	CHECK(jcstr_getStatus(b) == JC_STR__AVAILABLE);
	CHECK_EQ_INT(jcstr_getLength(b), 18);
	CHECK_CONTENT(b, "This is string var");

	jcstr_delete(b);
}

/* ========================================================================== */
/* delete                                                                     */
/* ========================================================================== */
static void delete_for_NULL() {
	small_title_print("delete_for_NULL:\n");

	jcstr_delete(NULL);
}

static void delete_for_normal() {
	small_title_print("delete_for_normal:\n");

	jc_String a = jcstr_newFrom("Hello World!");
	CHECK(a != NULL);
	jcstr_delete(a);
}

static void delete_for_null_buffer() {
	small_title_print("delete_for_null_buffer:\n");

	jc_String a = jcstr_newFrom(NULL);
	CHECK(a != NULL);
	jcstr_delete(a);
}

/* ========================================================================== */
/* getStatus                                                                  */
/* ========================================================================== */
static void getStatus_for_NULL() {
	small_title_print("getStatus_for_NULL:\n");
	CHECK(jcstr_getStatus(NULL) == JC_STR__NULL);
}

static void getStatus_for_inst() {
	small_title_print("getStatus_for_inst:\n");

	jc_String a = jcstr_newFrom("Hello");
	CHECK(jcstr_getStatus(a) == JC_STR__AVAILABLE);
	jcstr_delete(a);
}

/* ========================================================================== */
/* getLength                                                                  */
/* ========================================================================== */
static void getLength_for_NULL() {
	small_title_print("getLength_for_NULL:\n");
	CHECK_EQ_INT(jcstr_getLength(NULL), 0);
}

static void getLength_for_null_buffer() {
	small_title_print("getLength_for_null_buffer:\n");

	jc_String a = jcstr_newFrom(NULL);
	CHECK(a != NULL);
	CHECK_EQ_INT(jcstr_getLength(a), 0);
	jcstr_delete(a);
}

static void getLength_for_inst() {
	small_title_print("getLength_for_inst:\n");

	jc_String a = jcstr_newFrom("0123456789");
	CHECK_EQ_INT(jcstr_getLength(a), 10);
	jcstr_delete(a);
}

/* ========================================================================== */
/* statusToCharArray                                                          */
/* ========================================================================== */
static void statusToCharArray_for_all() {
	small_title_print("statusToCharArray_for_all:\n");

	CHECK(jcstr_statusToCharArray(JC_STR__NULL) != NULL);
	CHECK(jcstr_statusToCharArray(JC_STR__AVAILABLE) != NULL);
	CHECK(jcstr_statusToCharArray(JC_STR__NULL_BUFFER) != NULL);
	CHECK(jcstr_statusToCharArray(JC_STR__SUCCESSFUL_OP) != NULL);
	CHECK(jcstr_statusToCharArray(2147483647) != NULL);   /* 未知状态也不能返回 NULL */
}

/* ========================================================================== */
/* appendWithInst                                                             */
/* ========================================================================== */
static void appendWithInst_normal() {
	small_title_print("appendWithInst_normal:\n");

	jc_String a = jcstr_newFrom("Hello");
	jc_String b = jcstr_newFrom(" World");
	jc_String c = jcstr_appendWithInst(a, b);

	CHECK(c != NULL);
	CHECK(jcstr_getStatus(c) == JC_STR__AVAILABLE);
	CHECK_CONTENT(c, "Hello World");

	/* 原实例不变 */
	CHECK_CONTENT(a, "Hello");
	CHECK_CONTENT(b, " World");

	jcstr_delete(a);
	jcstr_delete(b);
	jcstr_delete(c);
}

static void appendWithInst_null_follower() {
	small_title_print("appendWithInst_null_follower:\n");

	jc_String a = jcstr_newFrom("Hello");
	jc_String c = jcstr_appendWithInst(a, NULL);

	CHECK(c != NULL);
	CHECK(jcstr_getStatus(c) == JC_STR__INVALID_FOLLOWER);
	CHECK_CONTENT(c, "Hello");

	jcstr_delete(a);
	jcstr_delete(c);
}

static void appendWithInst_empty() {
	small_title_print("appendWithInst_empty:\n");

	jc_String a = jcstr_newFrom("");
	jc_String b = jcstr_newFrom("");
	jc_String c = jcstr_appendWithInst(a, b);

	CHECK(c != NULL);
	CHECK(jcstr_getStatus(c) == JC_STR__AVAILABLE);
	CHECK_EQ_INT(jcstr_getLength(c), 0);

	jcstr_delete(a);
	jcstr_delete(b);
	jcstr_delete(c);
}

/* ========================================================================== */
/* appendWithCh                                                               */
/* ========================================================================== */
static void appendWithCh_normal() {
	small_title_print("appendWithCh_normal:\n");

	jc_String a = jcstr_newFrom("Hello");
	jc_String c = jcstr_appendWithCh(a, " World");

	CHECK(c != NULL);
	CHECK(jcstr_getStatus(c) == JC_STR__AVAILABLE);
	CHECK_CONTENT(c, "Hello World");

	jcstr_delete(a);
	jcstr_delete(c);
}

static void appendWithCh_null_content() {
	small_title_print("appendWithCh_null_content:\n");

	jc_String a = jcstr_newFrom("Hello");
	jc_String c = jcstr_appendWithCh(a, NULL);

	CHECK(c != NULL);
	CHECK(jcstr_getStatus(c) == JC_STR__INVALID_FOLLOWER);

	jcstr_delete(a);
	jcstr_delete(c);
}

/* ========================================================================== */
/* reverse                                                                    */
/* ========================================================================== */
static void reverse_normal() {
	small_title_print("reverse_normal:\n");

	jc_String a = jcstr_newFrom("abcde");
	jc_String r = jcstr_reverse(a);

	CHECK(r != NULL);
	CHECK(jcstr_getStatus(r) == JC_STR__AVAILABLE);
	CHECK_CONTENT(r, "edcba");
	CHECK_CONTENT(a, "abcde");   /* 原实例不变 */

	jcstr_delete(a);
	jcstr_delete(r);
}

static void reverse_empty() {
	small_title_print("reverse_empty:\n");

	jc_String a = jcstr_newFrom("");
	jc_String r = jcstr_reverse(a);

	CHECK(r != NULL);
	CHECK(jcstr_getStatus(r) == JC_STR__AVAILABLE);
	CHECK_EQ_INT(jcstr_getLength(r), 0);

	jcstr_delete(a);
	jcstr_delete(r);
}

static void reverse_null() {
	small_title_print("reverse_null:\n");
	CHECK(jcstr_reverse(NULL) == NULL);
}

/* ========================================================================== */
/* split                                                                      */
/* ========================================================================== */
static void split_normal() {
	small_title_print("split_normal:\n");

	jc_String a = jcstr_newFrom("a,b,c");
	jc_String* parts = NULL;
	size_t count = 0;

	CHECK(jcstr_split(a, ',', &parts, &count, false) == JC_STR__SUCCESSFUL_OP);
	CHECK_EQ_INT(count, 3);
	CHECK(parts != NULL);
	if (parts && count == 3) {
		CHECK_CONTENT(parts[0], "a");
		CHECK_CONTENT(parts[1], "b");
		CHECK_CONTENT(parts[2], "c");
	}
	free_string_array(parts, count);
	jcstr_delete(a);
}

static void split_remove_empty() {
	small_title_print("split_remove_empty:\n");

	jc_String a = jcstr_newFrom("a,,b,");
	jc_String* parts = NULL;
	size_t count = 0;

	CHECK(jcstr_split(a, ',', &parts, &count, true) == JC_STR__SUCCESSFUL_OP);
	CHECK_EQ_INT(count, 2);
	if (parts && count == 2) {
		CHECK_CONTENT(parts[0], "a");
		CHECK_CONTENT(parts[1], "b");
	}
	free_string_array(parts, count);
	jcstr_delete(a);
}

static void split_no_delimiter() {
	small_title_print("split_no_delimiter:\n");

	jc_String a = jcstr_newFrom("abc");
	jc_String* parts = NULL;
	size_t count = 0;

	CHECK(jcstr_split(a, ',', &parts, &count, false) == JC_STR__SUCCESSFUL_OP);
	CHECK_EQ_INT(count, 1);
	if (parts && count == 1) {
		CHECK_CONTENT(parts[0], "abc");
	}
	free_string_array(parts, count);
	jcstr_delete(a);
}

static void split_null_args() {
	small_title_print("split_null_args:\n");

	jc_String a = jcstr_newFrom("a,b");
	size_t count = 0;

	/* 具体错误码取决于实现先检查哪个参数，这里只断言不成功 */
	CHECK(jcstr_split(a, ',', NULL, &count, false) != JC_STR__SUCCESSFUL_OP);
	CHECK(jcstr_split(a, ',', NULL, NULL, false) != JC_STR__SUCCESSFUL_OP);

	jcstr_delete(a);
}

/* ========================================================================== */
/* trim                                                                       */
/* ========================================================================== */
static void trim_normal() {
	small_title_print("trim_normal:\n");

	jc_String a = jcstr_newFrom("  hello  ");
	jc_String t = jcstr_trim(a, JC_SPACE_ASCII);

	CHECK(t != NULL);
	CHECK(jcstr_getStatus(t) == JC_STR__AVAILABLE);
	CHECK_CONTENT(t, "hello");

	jcstr_delete(a);
	jcstr_delete(t);
}

static void trim_all_blank() {
	small_title_print("trim_all_blank:\n");

	jc_String a = jcstr_newFrom("   ");
	jc_String t = jcstr_trim(a, JC_SPACE_ASCII);

	CHECK(t != NULL);
	CHECK(jcstr_getStatus(t) == JC_STR__AVAILABLE);
	CHECK_EQ_INT(jcstr_getLength(t), 0);

	jcstr_delete(a);
	jcstr_delete(t);
}

/* ========================================================================== */
/* trimFront / trimBack                                                       */
/* ========================================================================== */
static void trimFront_normal() {
	small_title_print("trimFront_normal:\n");

	jc_String a = jcstr_newFrom("  hello  ");
	jc_String t = jcstr_trimFront(a, JC_SPACE_ASCII);

	CHECK(t != NULL);
	CHECK_CONTENT(t, "hello  ");

	jcstr_delete(a);
	jcstr_delete(t);
}

static void trimBack_normal() {
	small_title_print("trimBack_normal:\n");

	jc_String a = jcstr_newFrom("  hello  ");
	jc_String t = jcstr_trimBack(a, JC_SPACE_ASCII);

	CHECK(t != NULL);
	CHECK_CONTENT(t, "  hello");

	jcstr_delete(a);
	jcstr_delete(t);
}

/* ========================================================================== */
/* clone                                                                      */
/* ========================================================================== */
static void clone_normal() {
	small_title_print("clone_normal:\n");

	jc_String a = jcstr_newFrom("hello");
	jc_String b = jcstr_clone(a);

	CHECK(b != NULL);
	CHECK(b != a);                         /* 必须是新实例 */
	CHECK(jcstr_getStatus(b) == JC_STR__AVAILABLE);
	CHECK_CONTENT(b, "hello");

	jcstr_delete(a);
	jcstr_delete(b);
}

static void clone_null() {
	small_title_print("clone_null:\n");
	CHECK(jcstr_clone(NULL) == NULL);
}

/* ========================================================================== */
/* charAt                                                                     */
/* ========================================================================== */
static void charAt_normal() {
	small_title_print("charAt_normal:\n");

	jc_String a = jcstr_newFrom("hello");
	char ch = 0;

	CHECK(jcstr_charAt(a, 1, &ch) == JC_STR__SUCCESSFUL_OP);
	CHECK(ch == 'e');

	jcstr_delete(a);
}

static void charAt_out_of_bounds() {
	small_title_print("charAt_out_of_bounds:\n");

	jc_String a = jcstr_newFrom("hello");
	char ch = 0;

	CHECK(jcstr_charAt(a, 5, &ch) == JC_STR__IDX_OUT_BOUNDS);
	CHECK(jcstr_charAt(a, (size_t)-1, &ch) == JC_STR__IDX_OUT_BOUNDS);

	jcstr_delete(a);
}

static void charAt_null_result() {
	small_title_print("charAt_null_result:\n");

	jc_String a = jcstr_newFrom("hello");
	CHECK(jcstr_charAt(a, 0, NULL) == JC_STR__NULL_CHAR);
	CHECK(jcstr_charAt(NULL, 0, NULL) == JC_STR__NULL_CHAR);
	jcstr_delete(a);
}

/* ========================================================================== */
/* indexOfFront / indexOfBack                                                 */
/* ========================================================================== */
static void indexOfFront_normal() {
	small_title_print("indexOfFront_normal:\n");

	jc_String a = jcstr_newFrom("banana");
	size_t idx = 0;

	CHECK(jcstr_indexOfFront(a, 'n', &idx) == JC_STR__SUCCESSFUL_OP);
	CHECK_EQ_INT(idx, 2);

	jcstr_delete(a);
}

static void indexOfFront_not_found() {
	small_title_print("indexOfFront_not_found:\n");

	jc_String a = jcstr_newFrom("banana");
	size_t idx = 99;

	CHECK(jcstr_indexOfFront(a, 'z', &idx) == JC_STR__WITHOUT_CH);
	CHECK_EQ_INT(idx, 99);   /* 未找到时不修改 */

	jcstr_delete(a);
}

static void indexOfFront_null_result() {
	small_title_print("indexOfFront_null_result:\n");

	jc_String a = jcstr_newFrom("banana");
	CHECK(jcstr_indexOfFront(a, 'n', NULL) == JC_STR__NULL_RECEIVER);
	jcstr_delete(a);
}

static void indexOfBack_normal() {
	small_title_print("indexOfBack_normal:\n");

	jc_String a = jcstr_newFrom("banana");
	size_t idx = 0;

	CHECK(jcstr_indexOfBack(a, 'n', &idx) == JC_STR__SUCCESSFUL_OP);
	CHECK_EQ_INT(idx, 4);

	jcstr_delete(a);
}

static void indexOfBack_not_found() {
	small_title_print("indexOfBack_not_found:\n");

	jc_String a = jcstr_newFrom("banana");
	size_t idx = 0;

	CHECK(jcstr_indexOfBack(a, 'z', &idx) == JC_STR__WITHOUT_CH);

	jcstr_delete(a);
}

/* ========================================================================== */
/* indexOfFrontWithInst / indexOfFrontWithCh                                  */
/* ========================================================================== */
static void indexOfFrontWithInst_normal() {
	small_title_print("indexOfFrontWithInst_normal:\n");

	jc_String a = jcstr_newFrom("hello world");
	jc_String sub = jcstr_newFrom("world");
	size_t idx = 0;

	CHECK(jcstr_indexOfFrontWithInst(a, sub, &idx) == JC_STR__SUCCESSFUL_OP);
	CHECK_EQ_INT(idx, 6);

	jcstr_delete(a);
	jcstr_delete(sub);
}

static void indexOfFrontWithInst_empty_sub() {
	small_title_print("indexOfFrontWithInst_empty_sub:\n");

	jc_String a = jcstr_newFrom("hello");
	jc_String sub = jcstr_newFrom("");
	size_t idx = 0;

	CHECK(jcstr_indexOfFrontWithInst(a, sub, &idx) == JC_STR__SUCCESSFUL_OP);
	CHECK_EQ_INT(idx, 5);   /* 空子串视为末尾 */

	jcstr_delete(a);
	jcstr_delete(sub);
}

static void indexOfFrontWithCh_normal() {
	small_title_print("indexOfFrontWithCh_normal:\n");

	jc_String a = jcstr_newFrom("hello world");
	size_t idx = 0;

	CHECK(jcstr_indexOfFrontWithCh(a, "world", &idx) == JC_STR__SUCCESSFUL_OP);
	CHECK_EQ_INT(idx, 6);
	CHECK(jcstr_indexOfFrontWithCh(a, "zzz", &idx) == JC_STR__WITHOUT_CH);

	jcstr_delete(a);
}

/* ========================================================================== */
/* subInLengthFrontWithInst                                                   */
/* ========================================================================== */
static void subInLengthFrontWithInst_normal() {
	small_title_print("subInLengthFrontWithInst_normal:\n");

	jc_String a = jcstr_newFrom("hello world");
	jc_String s = jcstr_subInLengthFrontWithInst(a, 6, 5);

	CHECK(s != NULL);
	CHECK_CONTENT(s, "world");

	jcstr_delete(a);
	jcstr_delete(s);
}

static void subInLengthFrontWithInst_start_oob() {
	small_title_print("subInLengthFrontWithInst_start_oob:\n");

	jc_String a = jcstr_newFrom("hello");
	jc_String s = jcstr_subInLengthFrontWithInst(a, 99, 2);

	CHECK(s != NULL);
	CHECK(jcstr_getStatus(s) == JC_STR__INVALID_START);

	jcstr_delete(a);
	jcstr_delete(s);
}

static void subInLengthFrontWithInst_length_trunc() {
	small_title_print("subInLengthFrontWithInst_length_trunc:\n");

	jc_String a = jcstr_newFrom("hello");
	jc_String s = jcstr_subInLengthFrontWithInst(a, 2, 100);

	CHECK(s != NULL);
	CHECK_CONTENT(s, "llo");

	jcstr_delete(a);
	jcstr_delete(s);
}

/* ========================================================================== */
/* subInLengthBackWithInst                                                    */
/* ========================================================================== */
static void subInLengthBackWithInst_normal() {
	small_title_print("subInLengthBackWithInst_normal:\n");

	jc_String a = jcstr_newFrom("hello world");
	jc_String s = jcstr_subInLengthBackWithInst(a, 10, 5);

	CHECK(s != NULL);
	CHECK_CONTENT(s, "world");   /* end=10 是最后一个字符 */

	jcstr_delete(a);
	jcstr_delete(s);
}

static void subInLengthBackWithInst_end_oob() {
	small_title_print("subInLengthBackWithInst_end_oob:\n");

	jc_String a = jcstr_newFrom("hello");
	jc_String s = jcstr_subInLengthBackWithInst(a, 99, 2);

	CHECK(s != NULL);
	CHECK(jcstr_getStatus(s) == JC_STR__INVALID_END);

	jcstr_delete(a);
	jcstr_delete(s);
}

/* ========================================================================== */
/* subInRangeWithInst                                                         */
/* ========================================================================== */
static void subInRangeWithInst_normal() {
	small_title_print("subInRangeWithInst_normal:\n");

	jc_String a = jcstr_newFrom("hello world");
	jc_String s = jcstr_subInRangeWithInst(a, 6, 11);

	CHECK(s != NULL);
	CHECK_CONTENT(s, "world");   /* [6, 11) */

	jcstr_delete(a);
	jcstr_delete(s);
}

static void subInRangeWithInst_start_gt_end() {
	small_title_print("subInRangeWithInst_start_gt_end:\n");

	jc_String a = jcstr_newFrom("hello");
	jc_String s = jcstr_subInRangeWithInst(a, 4, 2);

	CHECK(s != NULL);
	CHECK(jcstr_getStatus(s) == JC_STR__INVALID_IDX);

	jcstr_delete(a);
	jcstr_delete(s);
}

static void subInRangeWithInst_oob() {
	small_title_print("subInRangeWithInst_oob:\n");

	jc_String a = jcstr_newFrom("hello");
	jc_String s = jcstr_subInRangeWithInst(a, 0, 99);

	CHECK(s != NULL);
	CHECK(jcstr_getStatus(s) == JC_STR__IDX_OUT_BOUNDS);

	jcstr_delete(a);
	jcstr_delete(s);
}

/* ========================================================================== */
/* subInLengthFrontWithCh / subInLengthBackWithCh / subInRangeWithCh          */
/* ========================================================================== */
static void subWithCh_front_normal() {
	small_title_print("subWithCh_front_normal:\n");

	jc_String s = jcstr_subInLengthFrontWithCh("hello world", 6, 5);

	CHECK(s != NULL);
	CHECK_CONTENT(s, "world");

	jcstr_delete(s);
}

static void subWithCh_back_normal() {
	small_title_print("subWithCh_back_normal:\n");

	jc_String s = jcstr_subInLengthBackWithCh("hello world", 10, 5);

	CHECK(s != NULL);
	CHECK_CONTENT(s, "world");

	jcstr_delete(s);
}

static void subWithCh_range_normal() {
	small_title_print("subWithCh_range_normal:\n");

	jc_String s = jcstr_subInRangeWithCh("hello world", 6, 11);

	CHECK(s != NULL);
	CHECK_CONTENT(s, "world");

	jcstr_delete(s);
}

static void subWithCh_null() {
	small_title_print("subWithCh_null:\n");

	jc_String s = jcstr_subInRangeWithCh(NULL, 0, 1);

	CHECK(s != NULL);
	CHECK(jcstr_getStatus(s) == JC_STR__NULL_BUFFER);

	jcstr_delete(s);
}

/* ========================================================================== */
/* replaceFirstWithInst / replaceAllWithInst                                  */
/* ========================================================================== */
static void replaceFirstWithInst_normal() {
	small_title_print("replaceFirstWithInst_normal:\n");

	jc_String a = jcstr_newFrom("a-b-c");
	jc_String rep = jcstr_newFrom("X");
	jc_String r = jcstr_replaceFirstWithInst(a, "-", rep);

	CHECK(r != NULL);
	CHECK_CONTENT(r, "aXb-c");

	jcstr_delete(a);
	jcstr_delete(rep);
	jcstr_delete(r);
}

static void replaceFirstWithInst_not_found() {
	small_title_print("replaceFirstWithInst_not_found:\n");

	jc_String a = jcstr_newFrom("abc");
	jc_String rep = jcstr_newFrom("X");
	jc_String r = jcstr_replaceFirstWithInst(a, "zzz", rep);

	CHECK(r != NULL);
	CHECK_CONTENT(r, "abc");

	jcstr_delete(a);
	jcstr_delete(rep);
	jcstr_delete(r);
}

static void replaceAllWithInst_normal() {
	small_title_print("replaceAllWithInst_normal:\n");

	jc_String a = jcstr_newFrom("a-b-c");
	jc_String rep = jcstr_newFrom("X");
	jc_String r = jcstr_replaceAllWithInst(a, "-", rep);

	CHECK(r != NULL);
	CHECK_CONTENT(r, "aXbXc");

	jcstr_delete(a);
	jcstr_delete(rep);
	jcstr_delete(r);
}

/* ========================================================================== */
/* replaceFirstWithCh / replaceAllWithCh                                      */
/* ========================================================================== */
static void replaceFirstWithCh_normal() {
	small_title_print("replaceFirstWithCh_normal:\n");

	jc_String a = jcstr_newFrom("a-b-c");
	jc_String r = jcstr_replaceFirstWithCh(a, "-", "X");

	CHECK(r != NULL);
	CHECK_CONTENT(r, "aXb-c");

	jcstr_delete(a);
	jcstr_delete(r);
}

static void replaceAllWithCh_normal() {
	small_title_print("replaceAllWithCh_normal:\n");

	jc_String a = jcstr_newFrom("a-b-c");
	jc_String r = jcstr_replaceAllWithCh(a, "-", "X");

	CHECK(r != NULL);
	CHECK_CONTENT(r, "aXbXc");

	jcstr_delete(a);
	jcstr_delete(r);
}

/* ========================================================================== */
/* startWith / endWith                                                        */
/* ========================================================================== */
static void startWithCh_normal() {
	small_title_print("startWithCh_normal:\n");

	jc_String a = jcstr_newFrom("hello world");

	CHECK(jcstr_startWithCh(a, "hello"));
	CHECK(!jcstr_startWithCh(a, "world"));
	CHECK(jcstr_startWithCh(a, ""));      /* 空前缀返回 true */
	CHECK(!jcstr_startWithCh(a, NULL));

	jcstr_delete(a);
}

static void endWithCh_normal() {
	small_title_print("endWithCh_normal:\n");

	jc_String a = jcstr_newFrom("hello world");

	CHECK(jcstr_endWithCh(a, "world"));
	CHECK(!jcstr_endWithCh(a, "hello"));
	CHECK(jcstr_endWithCh(a, ""));
	CHECK(!jcstr_endWithCh(a, NULL));

	jcstr_delete(a);
}

static void startWithInst_normal() {
	small_title_print("startWithInst_normal:\n");

	jc_String a = jcstr_newFrom("hello world");
	jc_String p = jcstr_newFrom("hello");
	jc_String q = jcstr_newFrom("world");

	CHECK(jcstr_startWithInst(a, p));
	CHECK(!jcstr_startWithInst(a, q));

	jcstr_delete(a);
	jcstr_delete(p);
	jcstr_delete(q);
}

static void endWithInst_normal() {
	small_title_print("endWithInst_normal:\n");

	jc_String a = jcstr_newFrom("hello world");
	jc_String p = jcstr_newFrom("hello");
	jc_String q = jcstr_newFrom("world");

	CHECK(jcstr_endWithInst(a, q));
	CHECK(!jcstr_endWithInst(a, p));

	jcstr_delete(a);
	jcstr_delete(p);
	jcstr_delete(q);
}

/* ========================================================================== */
/* isEmpty / isBlank                                                          */
/* ========================================================================== */
static void isEmpty_for_all() {
	small_title_print("isEmpty_for_all:\n");

	jc_String empty = jcstr_newFrom("");
	jc_String nulled = jcstr_newFrom(NULL);
	jc_String text = jcstr_newFrom("a");

	CHECK(jcstr_isEmpty(empty));
	CHECK(jcstr_isEmpty(nulled));
	CHECK(!jcstr_isEmpty(text));
	CHECK(jcstr_isEmpty(NULL));

	jcstr_delete(empty);
	jcstr_delete(nulled);
	jcstr_delete(text);
}

static void isBlank_for_all() {
	small_title_print("isBlank_for_all:\n");

	jc_String blank = jcstr_newFrom(" \t\n");
	jc_String text = jcstr_newFrom(" a ");

	CHECK(jcstr_isBlank(blank, JC_SPACE_ASCII));
	CHECK(!jcstr_isBlank(text, JC_SPACE_ASCII));
	CHECK(jcstr_isBlank(NULL, JC_SPACE_ASCII));

	jcstr_delete(blank);
	jcstr_delete(text);
}

/* ========================================================================== */
/* equals / equalsIgnoreCase                                                  */
/* ========================================================================== */
static void equalsWithInst_for_all() {
	small_title_print("equalsWithInst_for_all:\n");

	jc_String a = jcstr_newFrom("abc");
	jc_String b = jcstr_newFrom("abc");
	jc_String c = jcstr_newFrom("abd");

	CHECK(jcstr_equalsWithInst(a, b));
	CHECK(!jcstr_equalsWithInst(a, c));
	CHECK(jcstr_equalsWithInst(NULL, NULL));   /* 两个 NULL 视为相等 */

	jcstr_delete(a);
	jcstr_delete(b);
	jcstr_delete(c);
}

static void equalsIgnoreCaseWithInst_normal() {
	small_title_print("equalsIgnoreCaseWithInst_normal:\n");

	jc_String a = jcstr_newFrom("AbC");
	jc_String b = jcstr_newFrom("aBc");
	jc_String c = jcstr_newFrom("abd");

	CHECK(jcstr_equalsIgnoreCaseWithInst(a, b, JC_SPACE_ASCII));
	CHECK(!jcstr_equalsIgnoreCaseWithInst(a, c, JC_SPACE_ASCII));

	jcstr_delete(a);
	jcstr_delete(b);
	jcstr_delete(c);
}

static void equalsWithCh_normal() {
	small_title_print("equalsWithCh_normal:\n");

	jc_String a = jcstr_newFrom("abc");

	CHECK(jcstr_equalsWithCh(a, "abc"));
	CHECK(!jcstr_equalsWithCh(a, "abd"));

	jcstr_delete(a);
}

static void equalsIgnoreCaseWithCh_normal() {
	small_title_print("equalsIgnoreCaseWithCh_normal:\n");

	jc_String a = jcstr_newFrom("AbC");

	CHECK(jcstr_equalsIgnoreCaseWithCh(a, "aBc", JC_SPACE_ASCII));
	CHECK(!jcstr_equalsIgnoreCaseWithCh(a, "abd", JC_SPACE_ASCII));

	jcstr_delete(a);
}

/* ========================================================================== */
/* contains / containsIgnoreCase                                              */
/* ========================================================================== */
static void containsWithInst_normal() {
	small_title_print("containsWithInst_normal:\n");

	jc_String a = jcstr_newFrom("hello world");
	jc_String yes = jcstr_newFrom("world");
	jc_String no = jcstr_newFrom("zzz");

	CHECK(jcstr_containsWithInst(a, yes));
	CHECK(!jcstr_containsWithInst(a, no));

	jcstr_delete(a);
	jcstr_delete(yes);
	jcstr_delete(no);
}

static void containsIgnoreCaseWithInst_normal() {
	small_title_print("containsIgnoreCaseWithInst_normal:\n");

	jc_String a = jcstr_newFrom("Hello World");
	jc_String yes = jcstr_newFrom("WORLD");

	CHECK(jcstr_containsIgnoreCaseWithInst(a, yes, JC_SPACE_ASCII));

	jcstr_delete(a);
	jcstr_delete(yes);
}

static void containsWithCh_normal() {
	small_title_print("containsWithCh_normal:\n");

	jc_String a = jcstr_newFrom("hello world");

	CHECK(jcstr_containsWithCh(a, "world"));
	CHECK(!jcstr_containsWithCh(a, "zzz"));

	jcstr_delete(a);
}

static void containsIgnoreCaseWithCh_normal() {
	small_title_print("containsIgnoreCaseWithCh_normal:\n");

	jc_String a = jcstr_newFrom("Hello World");

	CHECK(jcstr_containsIgnoreCaseWithCh(a, "WORLD", JC_SPACE_ASCII));

	jcstr_delete(a);
}

/* ========================================================================== */
/* compare / compareIgnoreCase                                                */
/* ========================================================================== */
static void compareWithInst_normal() {
	small_title_print("compareWithInst_normal:\n");

	jc_String a = jcstr_newFrom("abc");
	jc_String b = jcstr_newFrom("abc");
	jc_String c = jcstr_newFrom("abd");
	int result = 1;

	CHECK(jcstr_compareWithInst(a, b, &result) == JC_STR__SUCCESSFUL_OP);
	CHECK_EQ_INT(result, 0);

	CHECK(jcstr_compareWithInst(a, c, &result) == JC_STR__SUCCESSFUL_OP);
	CHECK(result < 0);

	CHECK(jcstr_compareWithInst(c, a, &result) == JC_STR__SUCCESSFUL_OP);
	CHECK(result > 0);

	jcstr_delete(a);
	jcstr_delete(b);
	jcstr_delete(c);
}

static void compareIgnoreCaseWithInst_normal() {
	small_title_print("compareIgnoreCaseWithInst_normal:\n");

	jc_String a = jcstr_newFrom("AbC");
	jc_String b = jcstr_newFrom("aBc");
	int result = 1;

	CHECK(jcstr_compareIgnoreCaseWithInst(a, b, &result, JC_SPACE_ASCII) == JC_STR__SUCCESSFUL_OP);
	CHECK_EQ_INT(result, 0);

	jcstr_delete(a);
	jcstr_delete(b);
}

static void compareWithCh_normal() {
	small_title_print("compareWithCh_normal:\n");

	jc_String a = jcstr_newFrom("abc");
	int result = 1;

	CHECK(jcstr_compareWithCh(a, "abc", &result) == JC_STR__SUCCESSFUL_OP);
	CHECK_EQ_INT(result, 0);

	CHECK(jcstr_compareWithCh(a, "abd", &result) == JC_STR__SUCCESSFUL_OP);
	CHECK(result < 0);

	jcstr_delete(a);
}

static void compareIgnoreCaseWithCh_normal() {
	small_title_print("compareIgnoreCaseWithCh_normal:\n");

	jc_String a = jcstr_newFrom("AbC");
	int result = 1;

	CHECK(jcstr_compareIgnoreCaseWithCh(a, "aBc", &result, JC_SPACE_ASCII) == JC_STR__SUCCESSFUL_OP);
	CHECK_EQ_INT(result, 0);

	jcstr_delete(a);
}

/* ========================================================================== */
/* toCharArray                                                                */
/* ========================================================================== */
static void toCharArray_normal() {
	small_title_print("toCharArray_normal:\n");

	jc_String a = jcstr_newFrom("hello");
	char* copy = jcstr_toCharArray(a);

	CHECK(copy != NULL);
	if (copy) {
		CHECK(copy != jcstr_toCharArray(a));   /* 是新分配的副本 */
		CHECK(strcmp(copy, "hello") == 0);
		free(copy);
	}

	jcstr_delete(a);
}

static void toCharArray_null() {
	small_title_print("toCharArray_null:\n");
	CHECK(jcstr_toCharArray(NULL) == NULL);
}

/* ========================================================================== */
/* toInt / toLong / toLongLong                                                */
/* ========================================================================== */
static void toInt_normal() {
	small_title_print("toInt_normal:\n");

	jc_String a = jcstr_newFrom("12345");
	int v = 0;

	CHECK(jcstr_toInt(a, &v, JC_SPACE_ASCII) == JC_STR__SUCCESSFUL_OP);
	CHECK_EQ_INT(v, 12345);

	jcstr_delete(a);
}

static void toInt_negative() {
	small_title_print("toInt_negative:\n");

	jc_String a = jcstr_newFrom("-42");
	int v = 0;

	CHECK(jcstr_toInt(a, &v, JC_SPACE_ASCII) == JC_STR__SUCCESSFUL_OP);
	CHECK_EQ_INT(v, -42);

	jcstr_delete(a);
}

static void toInt_not_int() {
	small_title_print("toInt_not_int:\n");

	jc_String a = jcstr_newFrom("12a");
	int v = 0;

	CHECK(jcstr_toInt(a, &v, JC_SPACE_ASCII) == JC_STR__NOT_INT);

	jcstr_delete(a);
}

static void toInt_overflow() {
	small_title_print("toInt_overflow:\n");

	jc_String a = jcstr_newFrom("99999999999999999999");
	int v = 0;

	CHECK(jcstr_toInt(a, &v, JC_SPACE_ASCII) == JC_STR__OVERFLOW_INT);

	jcstr_delete(a);
}

static void toInt_null() {
	small_title_print("toInt_null:\n");

	jc_String a = jcstr_newFrom("1");

	CHECK(jcstr_toInt(a, NULL, JC_SPACE_ASCII) == JC_STR__NULL_INT);
	CHECK(jcstr_toInt(NULL, NULL, JC_SPACE_ASCII) == JC_STR__EMPTY);

	jcstr_delete(a);
}

static void toLong_normal() {
	small_title_print("toLong_normal:\n");

	jc_String a = jcstr_newFrom("123456789");
	long v = 0;

	CHECK(jcstr_toLong(a, &v, JC_SPACE_ASCII) == JC_STR__SUCCESSFUL_OP);
	CHECK_EQ_INT(v, 123456789L);

	jcstr_delete(a);
}

static void toLongLong_normal() {
	small_title_print("toLongLong_normal:\n");

	jc_String a = jcstr_newFrom("1234567890123");
	long long v = 0;

	CHECK(jcstr_toLongLong(a, &v, JC_SPACE_ASCII) == JC_STR__SUCCESSFUL_OP);
	CHECK_EQ_INT(v, 1234567890123LL);

	jcstr_delete(a);
}

/* ========================================================================== */
/* toFloat / toDouble                                                         */
/* ========================================================================== */
static void toFloat_normal() {
	small_title_print("toFloat_normal:\n");

	jc_String a = jcstr_newFrom("3.5");
	float v = 0.0f;

	CHECK(jcstr_toFloat(a, &v, JC_SPACE_ASCII) == JC_STR__SUCCESSFUL_OP);
	CHECK(v > 3.4f && v < 3.6f);

	jcstr_delete(a);
}

static void toFloat_not_float() {
	small_title_print("toFloat_not_float:\n");

	jc_String a = jcstr_newFrom("3.5.1");
	float v = 0.0f;

	CHECK(jcstr_toFloat(a, &v, JC_SPACE_ASCII) == JC_STR__NOT_FLOAT);

	jcstr_delete(a);
}

static void toDouble_normal() {
	small_title_print("toDouble_normal:\n");

	jc_String a = jcstr_newFrom("2.25");
	double v = 0.0;

	CHECK(jcstr_toDouble(a, &v, JC_SPACE_ASCII) == JC_STR__SUCCESSFUL_OP);
	CHECK(v > 2.24 && v < 2.26);

	jcstr_delete(a);
}

static void toDouble_overflow() {
	small_title_print("toDouble_overflow:\n");

	jc_String a = jcstr_newFrom("1e9999");
	double v = 0.0;

	/* 指数是否被接受取决于实现，这里只要求它不算成功 */
	CHECK(jcstr_toDouble(a, &v, JC_SPACE_ASCII) != JC_STR__SUCCESSFUL_OP);

	jcstr_delete(a);
}

/* ========================================================================== */
/* toLowerCase / toUpperCase                                                  */
/* ========================================================================== */
static void toLowerCase_normal() {
	small_title_print("toLowerCase_normal:\n");

	jc_String a = jcstr_newFrom("HeLLo");
	jc_String r = jcstr_toLowerCase(a, JC_SPACE_ASCII);

	CHECK(r != NULL);
	CHECK_CONTENT(r, "hello");
	CHECK_CONTENT(a, "HeLLo");   /* 原实例不变 */

	jcstr_delete(a);
	jcstr_delete(r);
}

static void toUpperCase_normal() {
	small_title_print("toUpperCase_normal:\n");

	jc_String a = jcstr_newFrom("HeLLo");
	jc_String r = jcstr_toUpperCase(a, JC_SPACE_ASCII);

	CHECK(r != NULL);
	CHECK_CONTENT(r, "HELLO");

	jcstr_delete(a);
	jcstr_delete(r);
}

/* ========================================================================== */
/* toMutableString                                                            */
/* ========================================================================== */
static void toMutableString_normal() {
	small_title_print("toMutableString_normal:\n");

	jc_String a = jcstr_newFrom("hello");
	jc_MutableString ms = jcstr_toMutableString(a);

	CHECK(ms != NULL);
	CHECK(jcms_equalsWithCh(ms, "hello"));

	jcms_delete(ms);
	jcstr_delete(a);
}


/* ========================================================================== */
/* 补充：文档核对后新增的边界                                              */
/* ========================================================================== */
static void appendWithInst_null_follower_buffer() {
	small_title_print("appendWithInst_null_follower_buffer:\n");

	jc_String a = jcstr_newFrom("Hello");
	jc_String b = jcstr_newFrom(NULL);   /* buffer == NULL */
	jc_String c = jcstr_appendWithInst(a, b);

	CHECK(c != NULL);
	CHECK(jcstr_getStatus(c) == JC_STR__INVALID_FOLLOWER_BUFFER);
	CHECK_CONTENT(c, "Hello");

	jcstr_delete(a);
	jcstr_delete(b);
	jcstr_delete(c);
}

static void appendWithInst_null_str1_buffer() {
	small_title_print("appendWithInst_null_str1_buffer:\n");

	jc_String a = jcstr_newFrom(NULL);
	jc_String b = jcstr_newFrom("Hello");
	jc_String c = jcstr_appendWithInst(a, b);

	CHECK(c != NULL);
	CHECK(jcstr_getStatus(c) == JC_STR__NULL_BUFFER);

	jcstr_delete(a);
	jcstr_delete(b);
	jcstr_delete(c);
}

static void appendWithCh_null_str_buffer() {
	small_title_print("appendWithCh_null_str_buffer:\n");

	jc_String a = jcstr_newFrom(NULL);
	jc_String c = jcstr_appendWithCh(a, "Hello");

	CHECK(c != NULL);
	CHECK(jcstr_getStatus(c) == JC_STR__NULL_BUFFER);

	jcstr_delete(a);
	jcstr_delete(c);
}

static void split_all_filtered() {
	small_title_print("split_all_filtered:\n");

	jc_String a = jcstr_newFrom(",,");
	jc_String* parts = NULL;
	size_t count = 1;

	CHECK(jcstr_split(a, ',', &parts, &count, true) == JC_STR__SUCCESSFUL_OP);
	CHECK(parts == NULL);
	CHECK_EQ_INT(count, 0);

	jcstr_delete(a);
}

static void split_empty_string() {
	small_title_print("split_empty_string:\n");

	jc_String a = jcstr_newFrom("");
	jc_String* parts = NULL;
	size_t count = 0;

	CHECK(jcstr_split(a, ',', &parts, &count, false) == JC_STR__SUCCESSFUL_OP);
	CHECK_EQ_INT(count, 1);
	CHECK(parts != NULL);
	if (parts && count == 1) {
		CHECK_CONTENT(parts[0], "");
	}

	free_string_array(parts, count);
	jcstr_delete(a);
}

static void startWithInst_null_buffer() {
	small_title_print("startWithInst_null_buffer:\n");

	jc_String a = jcstr_newFrom("hello");
	jc_String p = jcstr_newFrom(NULL);   /* buffer == NULL */

	CHECK(!jcstr_startWithInst(a, p));

	jcstr_delete(a);
	jcstr_delete(p);
}

static void endWithInst_null_buffer() {
	small_title_print("endWithInst_null_buffer:\n");

	jc_String a = jcstr_newFrom("hello");
	jc_String s = jcstr_newFrom(NULL);

	CHECK(!jcstr_endWithInst(a, s));

	jcstr_delete(a);
	jcstr_delete(s);
}

static void subInLengthFront_empty_ignores_start() {
	small_title_print("subInLengthFront_empty_ignores_start:\n");

	jc_String a = jcstr_newFrom("");
	jc_String s = jcstr_subInLengthFrontWithInst(a, 99, 5);

	CHECK(s != NULL);
	CHECK(jcstr_getStatus(s) == JC_STR__AVAILABLE);
	CHECK_EQ_INT(jcstr_getLength(s), 0);

	jcstr_delete(a);
	jcstr_delete(s);
}

static void subInRange_equal_ignores_bounds() {
	small_title_print("subInRange_equal_ignores_bounds:\n");

	jc_String a = jcstr_newFrom("abc");
	jc_String s = jcstr_subInRangeWithInst(a, 99, 99);

	CHECK(s != NULL);
	CHECK(jcstr_getStatus(s) == JC_STR__AVAILABLE);
	CHECK_EQ_INT(jcstr_getLength(s), 0);

	jcstr_delete(a);
	jcstr_delete(s);
}

static void toInt_blank() {
	small_title_print("toInt_blank:\n");

	jc_String a = jcstr_newFrom("   ");
	int v = 0;

	CHECK(jcstr_toInt(a, &v, JC_SPACE_ASCII) == JC_STR__BLANK);

	jcstr_delete(a);
}

static void toFloat_blank() {
	small_title_print("toFloat_blank:\n");

	jc_String a = jcstr_newFrom(" \t ");
	float v = 0.0f;

	CHECK(jcstr_toFloat(a, &v, JC_SPACE_ASCII) == JC_STR__BLANK);

	jcstr_delete(a);
}

static void toDouble_blank() {
	small_title_print("toDouble_blank:\n");

	jc_String a = jcstr_newFrom("\t");
	double v = 0.0;

	CHECK(jcstr_toDouble(a, &v, JC_SPACE_ASCII) == JC_STR__BLANK);

	jcstr_delete(a);
}


int main(void) {
	color_printf(JC_TEST_COLOR_GREEN, "Test begin!\n\n");

	big_title_print("\nnewFrom:\n\n");
	newFrom_for_NULL();
	newFrom_for_empty();
	newFrom_for_literal();
	newFrom_for_var();

	big_title_print("\ndelete:\n\n");
	delete_for_NULL();
	delete_for_normal();
	delete_for_null_buffer();

	big_title_print("\ngetStatus:\n\n");
	getStatus_for_NULL();
	getStatus_for_inst();

	big_title_print("\ngetLength:\n\n");
	getLength_for_NULL();
	getLength_for_null_buffer();
	getLength_for_inst();

	big_title_print("\nstatusToCharArray:\n\n");
	statusToCharArray_for_all();

	big_title_print("\nappendWithInst:\n\n");
	appendWithInst_normal();
	appendWithInst_null_follower();
	appendWithInst_empty();

	big_title_print("\nappendWithCh:\n\n");
	appendWithCh_normal();
	appendWithCh_null_content();

	big_title_print("\nreverse:\n\n");
	reverse_normal();
	reverse_empty();
	reverse_null();

	big_title_print("\nsplit:\n\n");
	split_normal();
	split_remove_empty();
	split_no_delimiter();
	split_null_args();

	big_title_print("\ntrim:\n\n");
	trim_normal();
	trim_all_blank();

	big_title_print("\ntrimFront / trimBack:\n\n");
	trimFront_normal();
	trimBack_normal();

	big_title_print("\nclone:\n\n");
	clone_normal();
	clone_null();

	big_title_print("\ncharAt:\n\n");
	charAt_normal();
	charAt_out_of_bounds();
	charAt_null_result();

	big_title_print("\nindexOfFront:\n\n");
	indexOfFront_normal();
	indexOfFront_not_found();
	indexOfFront_null_result();

	big_title_print("\nindexOfBack:\n\n");
	indexOfBack_normal();
	indexOfBack_not_found();

	big_title_print("\nindexOfFrontWithInst / WithCh:\n\n");
	indexOfFrontWithInst_normal();
	indexOfFrontWithInst_empty_sub();
	indexOfFrontWithCh_normal();

	big_title_print("\nsubInLengthFrontWithInst:\n\n");
	subInLengthFrontWithInst_normal();
	subInLengthFrontWithInst_start_oob();
	subInLengthFrontWithInst_length_trunc();

	big_title_print("\nsubInLengthBackWithInst:\n\n");
	subInLengthBackWithInst_normal();
	subInLengthBackWithInst_end_oob();

	big_title_print("\nsubInRangeWithInst:\n\n");
	subInRangeWithInst_normal();
	subInRangeWithInst_start_gt_end();
	subInRangeWithInst_oob();

	big_title_print("\nsubWithCh:\n\n");
	subWithCh_front_normal();
	subWithCh_back_normal();
	subWithCh_range_normal();
	subWithCh_null();

	big_title_print("\nreplaceFirstWithInst / replaceAllWithInst:\n\n");
	replaceFirstWithInst_normal();
	replaceFirstWithInst_not_found();
	replaceAllWithInst_normal();

	big_title_print("\nreplaceFirstWithCh / replaceAllWithCh:\n\n");
	replaceFirstWithCh_normal();
	replaceAllWithCh_normal();

	big_title_print("\nstartWith / endWith:\n\n");
	startWithCh_normal();
	endWithCh_normal();
	startWithInst_normal();
	endWithInst_normal();

	big_title_print("\nisEmpty / isBlank:\n\n");
	isEmpty_for_all();
	isBlank_for_all();

	big_title_print("\nequals:\n\n");
	equalsWithInst_for_all();
	equalsIgnoreCaseWithInst_normal();
	equalsWithCh_normal();
	equalsIgnoreCaseWithCh_normal();

	big_title_print("\ncontains:\n\n");
	containsWithInst_normal();
	containsIgnoreCaseWithInst_normal();
	containsWithCh_normal();
	containsIgnoreCaseWithCh_normal();

	big_title_print("\ncompare:\n\n");
	compareWithInst_normal();
	compareIgnoreCaseWithInst_normal();
	compareWithCh_normal();
	compareIgnoreCaseWithCh_normal();

	big_title_print("\ntoCharArray:\n\n");
	toCharArray_normal();
	toCharArray_null();

	big_title_print("\ntoInt:\n\n");
	toInt_normal();
	toInt_negative();
	toInt_not_int();
	toInt_overflow();
	toInt_null();

	big_title_print("\ntoLong / toLongLong:\n\n");
	toLong_normal();
	toLongLong_normal();

	big_title_print("\ntoFloat / toDouble:\n\n");
	toFloat_normal();
	toFloat_not_float();
	toDouble_normal();
	toDouble_overflow();

	big_title_print("\ntoLowerCase / toUpperCase:\n\n");
	toLowerCase_normal();
	toUpperCase_normal();

	big_title_print("\ntoMutableString:\n\n");
	toMutableString_normal();

	big_title_print("\n补充边界：\n\n");
	appendWithInst_null_follower_buffer();
	appendWithInst_null_str1_buffer();
	appendWithCh_null_str_buffer();
	split_all_filtered();
	split_empty_string();
	startWithInst_null_buffer();
	endWithInst_null_buffer();
	subInLengthFront_empty_ignores_start();
	subInRange_equal_ignores_bounds();
	toInt_blank();
	toFloat_blank();
	toDouble_blank();

	if (g_fail) printf("\n%d failure(s)\n", g_fail);
	printf("\ninput Enter to exit...");
	getchar();
	return g_fail != 0;
}
