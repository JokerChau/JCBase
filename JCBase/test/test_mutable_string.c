#include "test_util.h"
#include "../JCBase/JC_MutableString.h"
#include "../JCBase/JC_String.h"

#include <stdlib.h>
#include <string.h>

static void big_title_print(const char* content) {
	color_printf(JC_TEST_COLOR_CYAN, content);
}

static void small_title_print(const char* content) {
	color_printf(JC_TEST_COLOR_YELLOW, content);
}

/* 内容断言：避免 toCharArray 的临时分配 */
#define CHECK_CONTENT(ms, expected) \
	CHECK(jcms_equalsWithCh((ms), (expected)))

/* 释放 split 出来的数组 */
static void free_ms_array(jc_MutableString* arr, size_t count) {
	if (!arr) return;
	for (size_t i = 0; i < count; i++) {
		jcms_delete(arr[i]);
	}
	free(arr);
}

/* ========================================================================== */
/* new / newFrom / delete                                                     */
/* ========================================================================== */
static void new_normal() {
	small_title_print("new_normal:\n");

	jc_MutableString a = jcms_new();

	CHECK(a != NULL);
	CHECK(jcms_getStatus(a) == JC_MS__AVAILABLE);
	CHECK_EQ_INT(jcms_getLength(a), 0);

	jcms_delete(a);
}

static void newFrom_for_NULL() {
	small_title_print("newFrom_for_NULL:\n");

	jc_MutableString a = jcms_newFrom(NULL);

	CHECK(a != NULL);
	CHECK(jcms_getStatus(a) == JC_MS__NULL_BUFFER);
	CHECK(jcms_viewBuffer(a) == NULL);

	jcms_delete(a);
}

static void newFrom_for_empty() {
	small_title_print("newFrom_for_empty:\n");

	jc_MutableString a = jcms_newFrom("");

	CHECK(a != NULL);
	CHECK(jcms_getStatus(a) == JC_MS__AVAILABLE);
	CHECK_EQ_INT(jcms_getLength(a), 0);

	jcms_delete(a);
}

static void newFrom_for_literal() {
	small_title_print("newFrom_for_literal:\n");

	jc_MutableString a = jcms_newFrom("Hello world");

	CHECK(a != NULL);
	CHECK(jcms_getStatus(a) == JC_MS__AVAILABLE);
	CHECK_EQ_INT(jcms_getLength(a), 11);
	CHECK_CONTENT(a, "Hello world");

	jcms_delete(a);
}

static void delete_for_NULL() {
	small_title_print("delete_for_NULL:\n");
	jcms_delete(NULL);
}

/* ========================================================================== */
/* getStatus / getLength / viewBuffer                                         */
/* ========================================================================== */
static void getStatus_for_NULL() {
	small_title_print("getStatus_for_NULL:\n");
	CHECK(jcms_getStatus(NULL) == JC_MS__NULL);
}

static void getLength_for_NULL() {
	small_title_print("getLength_for_NULL:\n");
	CHECK_EQ_INT(jcms_getLength(NULL), 0);
}

static void viewBuffer_normal() {
	small_title_print("viewBuffer_normal:\n");

	jc_MutableString a = jcms_newFrom("hello");
	const char* view = jcms_viewBuffer(a);

	CHECK(view != NULL);
	CHECK(strcmp(view, "hello") == 0);

	jcms_delete(a);
}

static void viewBuffer_for_NULL() {
	small_title_print("viewBuffer_for_NULL:\n");
	CHECK(jcms_viewBuffer(NULL) == NULL);
}

/* ========================================================================== */
/* setContent / changeAt                                                      */
/* ========================================================================== */
static void setContent_normal() {
	small_title_print("setContent_normal:\n");

	jc_MutableString a = jcms_newFrom("hello");

	CHECK(jcms_setContent(a, "world") == JC_MS__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcms_getLength(a), 5);
	CHECK_CONTENT(a, "world");

	jcms_delete(a);
}

static void setContent_null_clears() {
	small_title_print("setContent_null_clears:\n");

	jc_MutableString a = jcms_newFrom("hello");

	CHECK(jcms_setContent(a, NULL) == JC_MS__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcms_getLength(a), 0);
	CHECK_CONTENT(a, "");

	jcms_delete(a);
}

static void changeAt_normal() {
	small_title_print("changeAt_normal:\n");

	jc_MutableString a = jcms_newFrom("hello");

	CHECK(jcms_changeAt(a, 1, 'a') == JC_MS__SUCCESSFUL_OP);
	CHECK_CONTENT(a, "hallo");

	jcms_delete(a);
}

static void changeAt_out_of_bounds() {
	small_title_print("changeAt_out_of_bounds:\n");

	jc_MutableString a = jcms_newFrom("hello");

	CHECK(jcms_changeAt(a, 5, 'a') == JC_MS__INDEX_OUT_OF_BOUNDS);
	CHECK_CONTENT(a, "hello");

	jcms_delete(a);
}

static void changeAt_null_char() {
	small_title_print("changeAt_null_char:\n");

	jc_MutableString a = jcms_newFrom("hello");

	CHECK(jcms_changeAt(a, 0, '\0') == JC_MS__INVALID_CHARACTER_FOR_CHANGE);

	jcms_delete(a);
}

/* ========================================================================== */
/* statusToCharArray                                                          */
/* ========================================================================== */
static void statusToCharArray_normal() {
	small_title_print("statusToCharArray_normal:\n");

	CHECK(jcms_statusToCharArray(JC_MS__NULL) != NULL);
	CHECK(jcms_statusToCharArray(JC_MS__AVAILABLE) != NULL);
	CHECK(jcms_statusToCharArray(JC_MS__NULL_BUFFER) != NULL);
	CHECK(jcms_statusToCharArray(JC_MS__SUCCESSFUL_OP) != NULL);
	CHECK(jcms_statusToCharArray(2147483647) != NULL);
}

/* ========================================================================== */
/* appendWithInst / appendWithCh                                              */
/* ========================================================================== */
static void appendWithInst_normal() {
	small_title_print("appendWithInst_normal:\n");

	jc_MutableString a = jcms_newFrom("Hello");
	jc_MutableString b = jcms_newFrom(" World");

	CHECK(jcms_appendWithInst(a, b) == JC_MS__SUCCESSFUL_OP);
	CHECK_CONTENT(a, "Hello World");
	CHECK_CONTENT(b, " World");   /* 源不变 */

	jcms_delete(a);
	jcms_delete(b);
}

static void appendWithInst_null_follower() {
	small_title_print("appendWithInst_null_follower:\n");

	jc_MutableString a = jcms_newFrom("Hello");

	CHECK(jcms_appendWithInst(a, NULL) == JC_MS__NULL_FOLLOWER);
	CHECK_CONTENT(a, "Hello");

	jcms_delete(a);
}

static void appendWithInst_null_follower_buffer() {
	small_title_print("appendWithInst_null_follower_buffer:\n");

	jc_MutableString a = jcms_newFrom("Hello");
	jc_MutableString b = jcms_newFrom(NULL);

	CHECK(jcms_appendWithInst(a, b) == JC_MS__NULL_FOLLOWER_BUFFER);
	CHECK_CONTENT(a, "Hello");

	jcms_delete(a);
	jcms_delete(b);
}

static void appendWithCh_normal() {
	small_title_print("appendWithCh_normal:\n");

	jc_MutableString a = jcms_newFrom("Hello");

	CHECK(jcms_appendWithCh(a, " World") == JC_MS__SUCCESSFUL_OP);
	CHECK_CONTENT(a, "Hello World");

	jcms_delete(a);
}

static void appendWithCh_invalid_source() {
	small_title_print("appendWithCh_invalid_source:\n");

	jc_MutableString a = jcms_newFrom("Hello");
	const char* inside = jcms_viewBuffer(a);

	CHECK(jcms_appendWithCh(a, inside) == JC_MS__INVALID_SOURCE);
	CHECK_CONTENT(a, "Hello");

	jcms_delete(a);
}

/* ========================================================================== */
/* reverse                                                                    */
/* ========================================================================== */
static void reverse_normal() {
	small_title_print("reverse_normal:\n");

	jc_MutableString a = jcms_newFrom("abcde");

	CHECK(jcms_reverse(a) == JC_MS__SUCCESSFUL_OP);
	CHECK_CONTENT(a, "edcba");

	jcms_delete(a);
}

static void reverse_empty() {
	small_title_print("reverse_empty:\n");

	jc_MutableString a = jcms_newFrom("");

	CHECK(jcms_reverse(a) == JC_MS__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcms_getLength(a), 0);

	jcms_delete(a);
}

/* ========================================================================== */
/* split                                                                      */
/* ========================================================================== */
static void split_normal() {
	small_title_print("split_normal:\n");

	jc_MutableString a = jcms_newFrom("a,b,c");
	jc_MutableString* parts = NULL;
	size_t count = 0;

	CHECK(jcms_split(a, ',', &parts, &count, false) == JC_MS__SUCCESSFUL_OP);
	CHECK_EQ_INT(count, 3);
	if (parts && count == 3) {
		CHECK_CONTENT(parts[0], "a");
		CHECK_CONTENT(parts[1], "b");
		CHECK_CONTENT(parts[2], "c");
	}
	free_ms_array(parts, count);
	jcms_delete(a);
}

static void split_remove_empty() {
	small_title_print("split_remove_empty:\n");

	jc_MutableString a = jcms_newFrom("a,,b,");
	jc_MutableString* parts = NULL;
	size_t count = 0;

	CHECK(jcms_split(a, ',', &parts, &count, true) == JC_MS__SUCCESSFUL_OP);
	CHECK_EQ_INT(count, 2);
	if (parts && count == 2) {
		CHECK_CONTENT(parts[0], "a");
		CHECK_CONTENT(parts[1], "b");
	}
	free_ms_array(parts, count);
	jcms_delete(a);
}

static void split_all_filtered() {
	small_title_print("split_all_filtered:\n");

	jc_MutableString a = jcms_newFrom(",,");
	jc_MutableString* parts = NULL;
	size_t count = 1;

	CHECK(jcms_split(a, ',', &parts, &count, true) == JC_MS__SUCCESSFUL_OP);
	CHECK(parts == NULL);
	CHECK_EQ_INT(count, 0);

	jcms_delete(a);
}

static void split_null_args() {
	small_title_print("split_null_args:\n");

	jc_MutableString a = jcms_newFrom("a,b");
	jc_MutableString* parts = NULL;
	size_t count = 0;

	CHECK(jcms_split(a, ',', NULL, &count, false) == JC_MS__NULL_ARRAY);
	CHECK(jcms_split(a, ',', &parts, NULL, false) == JC_MS__NULL_COUNT);

	jcms_delete(a);
}

/* ========================================================================== */
/* trim / trimFront / trimBack                                                */
/* ========================================================================== */
static void trim_normal() {
	small_title_print("trim_normal:\n");

	jc_MutableString a = jcms_newFrom("  hello  ");

	CHECK(jcms_trim(a, JC_SPACE_ASCII) == JC_MS__SUCCESSFUL_OP);
	CHECK_CONTENT(a, "hello");

	jcms_delete(a);
}

static void trim_all_blank() {
	small_title_print("trim_all_blank:\n");

	jc_MutableString a = jcms_newFrom("   ");

	CHECK(jcms_trim(a, JC_SPACE_ASCII) == JC_MS__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcms_getLength(a), 0);

	jcms_delete(a);
}

static void trimFront_normal() {
	small_title_print("trimFront_normal:\n");

	jc_MutableString a = jcms_newFrom("  hello  ");

	CHECK(jcms_trimFront(a, JC_SPACE_ASCII) == JC_MS__SUCCESSFUL_OP);
	CHECK_CONTENT(a, "hello  ");

	jcms_delete(a);
}

static void trimBack_normal() {
	small_title_print("trimBack_normal:\n");

	jc_MutableString a = jcms_newFrom("  hello  ");

	CHECK(jcms_trimBack(a, JC_SPACE_ASCII) == JC_MS__SUCCESSFUL_OP);
	CHECK_CONTENT(a, "  hello");

	jcms_delete(a);
}

/* ========================================================================== */
/* clone                                                                      */
/* ========================================================================== */
static void clone_normal() {
	small_title_print("clone_normal:\n");

	jc_MutableString a = jcms_newFrom("hello");
	jc_MutableString b = jcms_clone(a);

	CHECK(b != NULL);
	CHECK(b != a);
	CHECK_CONTENT(b, "hello");

	jcms_delete(a);
	jcms_delete(b);
}

static void clone_null() {
	small_title_print("clone_null:\n");
	CHECK(jcms_clone(NULL) == NULL);
}

/* ========================================================================== */
/* charAt                                                                     */
/* ========================================================================== */
static void charAt_normal() {
	small_title_print("charAt_normal:\n");

	jc_MutableString a = jcms_newFrom("hello");
	char ch = 0;

	CHECK(jcms_charAt(a, 1, &ch) == JC_MS__SUCCESSFUL_OP);
	CHECK(ch == 'e');

	jcms_delete(a);
}

static void charAt_out_of_bounds() {
	small_title_print("charAt_out_of_bounds:\n");

	jc_MutableString a = jcms_newFrom("hello");
	char ch = 0;

	CHECK(jcms_charAt(a, 5, &ch) == JC_MS__INDEX_OUT_OF_BOUNDS);

	jcms_delete(a);
}

static void charAt_null_result() {
	small_title_print("charAt_null_result:\n");

	jc_MutableString a = jcms_newFrom("hello");

	CHECK(jcms_charAt(a, 0, NULL) == JC_MS__NULL_CHAR);

	jcms_delete(a);
}

/* ========================================================================== */
/* indexOfFront / indexOfBack / indexOfFrontWithInst / indexOfFrontWithCh     */
/* ========================================================================== */
static void indexOfFront_normal() {
	small_title_print("indexOfFront_normal:\n");

	jc_MutableString a = jcms_newFrom("banana");
	size_t idx = 0;

	CHECK(jcms_indexOfFront(a, 'n', &idx) == JC_MS__SUCCESSFUL_OP);
	CHECK_EQ_INT(idx, 2);
	CHECK(jcms_indexOfFront(a, 'z', &idx) == JC_MS__WITHOUT_CHAR);

	jcms_delete(a);
}

static void indexOfBack_normal() {
	small_title_print("indexOfBack_normal:\n");

	jc_MutableString a = jcms_newFrom("banana");
	size_t idx = 0;

	CHECK(jcms_indexOfBack(a, 'n', &idx) == JC_MS__SUCCESSFUL_OP);
	CHECK_EQ_INT(idx, 4);
	CHECK(jcms_indexOfBack(a, 'z', &idx) == JC_MS__WITHOUT_CHAR);

	jcms_delete(a);
}

static void indexOfFrontWithInst_normal() {
	small_title_print("indexOfFrontWithInst_normal:\n");

	jc_MutableString a = jcms_newFrom("hello world");
	jc_MutableString sub = jcms_newFrom("world");
	size_t idx = 0;

	CHECK(jcms_indexOfFrontWithInst(a, sub, &idx) == JC_MS__SUCCESSFUL_OP);
	CHECK_EQ_INT(idx, 6);

	jcms_delete(a);
	jcms_delete(sub);
}

static void indexOfFrontWithCh_normal() {
	small_title_print("indexOfFrontWithCh_normal:\n");

	jc_MutableString a = jcms_newFrom("hello world");
	size_t idx = 0;

	CHECK(jcms_indexOfFrontWithCh(a, "world", &idx) == JC_MS__SUCCESSFUL_OP);
	CHECK_EQ_INT(idx, 6);
	CHECK(jcms_indexOfFrontWithCh(a, "zzz", &idx) == JC_MS__WITHOUT_CHAR);

	jcms_delete(a);
}

static void indexOf_null_result() {
	small_title_print("indexOf_null_result:\n");

	jc_MutableString a = jcms_newFrom("abc");

	CHECK(jcms_indexOfFront(a, 'a', NULL) == JC_MS__NULL_RESULT);
	CHECK(jcms_indexOfBack(a, 'a', NULL) == JC_MS__NULL_RESULT);

	jcms_delete(a);
}

/* ========================================================================== */
/* subInLengthFrontWithInst / subInLengthBackWithInst / subInRangeWithInst    */
/* ========================================================================== */
static void subInLengthFrontWithInst_normal() {
	small_title_print("subInLengthFrontWithInst_normal:\n");

	jc_MutableString a = jcms_newFrom("hello world");
	jc_MutableString s = jcms_subInLengthFrontWithInst(a, 6, 5);

	CHECK(s != NULL);
	CHECK_CONTENT(s, "world");

	jcms_delete(a);
	jcms_delete(s);
}

static void subInLengthFrontWithInst_start_oob() {
	small_title_print("subInLengthFrontWithInst_start_oob:\n");

	jc_MutableString a = jcms_newFrom("hello");
	jc_MutableString s = jcms_subInLengthFrontWithInst(a, 99, 2);

	CHECK(s != NULL);
	CHECK(jcms_getStatus(s) == JC_MS__INVALID_START);

	jcms_delete(a);
	jcms_delete(s);
}

static void subInLengthBackWithInst_normal() {
	small_title_print("subInLengthBackWithInst_normal:\n");

	jc_MutableString a = jcms_newFrom("hello world");
	jc_MutableString s = jcms_subInLengthBackWithInst(a, 10, 5);

	CHECK(s != NULL);
	CHECK_CONTENT(s, "world");

	jcms_delete(a);
	jcms_delete(s);
}

static void subInRangeWithInst_normal() {
	small_title_print("subInRangeWithInst_normal:\n");

	jc_MutableString a = jcms_newFrom("hello world");
	jc_MutableString s = jcms_subInRangeWithInst(a, 6, 11);

	CHECK(s != NULL);
	CHECK_CONTENT(s, "world");

	jcms_delete(a);
	jcms_delete(s);
}

static void subInRangeWithInst_start_gt_end() {
	small_title_print("subInRangeWithInst_start_gt_end:\n");

	jc_MutableString a = jcms_newFrom("hello");
	jc_MutableString s = jcms_subInRangeWithInst(a, 4, 2);

	CHECK(s != NULL);
	CHECK(jcms_getStatus(s) == JC_MS__INVALID_INDEX);

	jcms_delete(a);
	jcms_delete(s);
}

static void subInRangeWithInst_oob() {
	small_title_print("subInRangeWithInst_oob:\n");

	jc_MutableString a = jcms_newFrom("hello");
	jc_MutableString s = jcms_subInRangeWithInst(a, 0, 99);

	CHECK(s != NULL);
	CHECK(jcms_getStatus(s) == JC_MS__INDEX_OUT_OF_BOUNDS);

	jcms_delete(a);
	jcms_delete(s);
}

static void subWithCh_normal() {
	small_title_print("subWithCh_normal:\n");

	jc_MutableString a = jcms_subInLengthFrontWithCh("hello world", 6, 5);
	jc_MutableString b = jcms_subInLengthBackWithCh("hello world", 10, 5);
	jc_MutableString c = jcms_subInRangeWithCh("hello world", 6, 11);

	CHECK(a != NULL && jcms_equalsWithCh(a, "world"));
	CHECK(b != NULL && jcms_equalsWithCh(b, "world"));
	CHECK(c != NULL && jcms_equalsWithCh(c, "world"));

	jcms_delete(a);
	jcms_delete(b);
	jcms_delete(c);
}

/* ========================================================================== */
/* replaceFirstWithInst / replaceAllWithInst / WithCh                         */
/* ========================================================================== */
static void replaceFirstWithInst_normal() {
	small_title_print("replaceFirstWithInst_normal:\n");

	jc_MutableString a = jcms_newFrom("a-b-c");
	jc_MutableString rep = jcms_newFrom("X");

	CHECK(jcms_replaceFirstWithInst(a, "-", rep) == JC_MS__SUCCESSFUL_OP);
	CHECK_CONTENT(a, "aXb-c");

	jcms_delete(a);
	jcms_delete(rep);
}

static void replaceFirstWithInst_not_found() {
	small_title_print("replaceFirstWithInst_not_found:\n");

	jc_MutableString a = jcms_newFrom("abc");
	jc_MutableString rep = jcms_newFrom("X");

	CHECK(jcms_replaceFirstWithInst(a, "zzz", rep) == JC_MS__NO_TARGET_MATCHED);
	CHECK_CONTENT(a, "abc");

	jcms_delete(a);
	jcms_delete(rep);
}

static void replaceAllWithInst_normal() {
	small_title_print("replaceAllWithInst_normal:\n");

	jc_MutableString a = jcms_newFrom("a-b-c");
	jc_MutableString rep = jcms_newFrom("X");

	CHECK(jcms_replaceAllWithInst(a, "-", rep) == JC_MS__SUCCESSFUL_OP);
	CHECK_CONTENT(a, "aXbXc");

	jcms_delete(a);
	jcms_delete(rep);
}

static void replaceAllWithCh_normal() {
	small_title_print("replaceAllWithCh_normal:\n");

	jc_MutableString a = jcms_newFrom("a-b-c");

	CHECK(jcms_replaceAllWithCh(a, "-", "X") == JC_MS__SUCCESSFUL_OP);
	CHECK_CONTENT(a, "aXbXc");

	jcms_delete(a);
}

static void replaceFirstWithCh_normal() {
	small_title_print("replaceFirstWithCh_normal:\n");

	jc_MutableString a = jcms_newFrom("a-b-c");

	CHECK(jcms_replaceFirstWithCh(a, "-", "X") == JC_MS__SUCCESSFUL_OP);
	CHECK_CONTENT(a, "aXb-c");

	jcms_delete(a);
}

static void replace_target_null() {
	small_title_print("replace_target_null:\n");

	jc_MutableString a = jcms_newFrom("abc");
	jc_MutableString rep = jcms_newFrom("X");

	CHECK(jcms_replaceFirstWithInst(a, NULL, rep) == JC_MS__NULL_TARGET);
	CHECK_CONTENT(a, "abc");

	jcms_delete(a);
	jcms_delete(rep);
}

/* ========================================================================== */
/* startWith / endWith                                                        */
/* ========================================================================== */
static void startWithCh_normal() {
	small_title_print("startWithCh_normal:\n");

	jc_MutableString a = jcms_newFrom("hello world");

	CHECK(jcms_startWithCh(a, "hello"));
	CHECK(!jcms_startWithCh(a, "world"));
	CHECK(jcms_startWithCh(a, ""));
	CHECK(!jcms_startWithCh(a, NULL));

	jcms_delete(a);
}

static void endWithCh_normal() {
	small_title_print("endWithCh_normal:\n");

	jc_MutableString a = jcms_newFrom("hello world");

	CHECK(jcms_endWithCh(a, "world"));
	CHECK(!jcms_endWithCh(a, "hello"));
	CHECK(jcms_endWithCh(a, ""));
	CHECK(!jcms_endWithCh(a, NULL));

	jcms_delete(a);
}

static void startWithInst_normal() {
	small_title_print("startWithInst_normal:\n");

	jc_MutableString a = jcms_newFrom("hello world");
	jc_MutableString p = jcms_newFrom("hello");

	CHECK(jcms_startWithInst(a, p));
	CHECK(!jcms_startWithInst(a, NULL));

	jcms_delete(a);
	jcms_delete(p);
}

static void endWithInst_normal() {
	small_title_print("endWithInst_normal:\n");

	jc_MutableString a = jcms_newFrom("hello world");
	jc_MutableString s = jcms_newFrom("world");

	CHECK(jcms_endWithInst(a, s));
	CHECK(!jcms_endWithInst(a, NULL));

	jcms_delete(a);
	jcms_delete(s);
}

/* ========================================================================== */
/* isEmpty / isBlank                                                          */
/* ========================================================================== */
static void isEmpty_for_all() {
	small_title_print("isEmpty_for_all:\n");

	jc_MutableString empty = jcms_newFrom("");
	jc_MutableString nulled = jcms_newFrom(NULL);
	jc_MutableString text = jcms_newFrom("a");

	CHECK(jcms_isEmpty(empty));
	CHECK(jcms_isEmpty(nulled));
	CHECK(!jcms_isEmpty(text));
	CHECK(jcms_isEmpty(NULL));

	jcms_delete(empty);
	jcms_delete(nulled);
	jcms_delete(text);
}

static void isBlank_for_all() {
	small_title_print("isBlank_for_all:\n");

	jc_MutableString blank = jcms_newFrom(" \t\n");
	jc_MutableString text = jcms_newFrom(" a ");

	CHECK(jcms_isBlank(blank, JC_SPACE_ASCII));
	CHECK(!jcms_isBlank(text, JC_SPACE_ASCII));
	CHECK(jcms_isBlank(NULL, JC_SPACE_ASCII));

	jcms_delete(blank);
	jcms_delete(text);
}

/* ========================================================================== */
/* equals                                                                     */
/* ========================================================================== */
static void equalsWithInst_for_all() {
	small_title_print("equalsWithInst_for_all:\n");

	jc_MutableString a = jcms_newFrom("abc");
	jc_MutableString b = jcms_newFrom("abc");
	jc_MutableString c = jcms_newFrom("abd");

	CHECK(jcms_equalsWithInst(a, b));
	CHECK(!jcms_equalsWithInst(a, c));
	CHECK(jcms_equalsWithInst(NULL, NULL));

	jcms_delete(a);
	jcms_delete(b);
	jcms_delete(c);
}

static void equalsIgnoreCaseWithInst_normal() {
	small_title_print("equalsIgnoreCaseWithInst_normal:\n");

	jc_MutableString a = jcms_newFrom("AbC");
	jc_MutableString b = jcms_newFrom("aBc");

	CHECK(jcms_equalsIgnoreCaseWithInst(a, b, JC_SPACE_ASCII));

	jcms_delete(a);
	jcms_delete(b);
}

static void equalsWithCh_normal() {
	small_title_print("equalsWithCh_normal:\n");

	jc_MutableString a = jcms_newFrom("abc");

	CHECK(jcms_equalsWithCh(a, "abc"));
	CHECK(!jcms_equalsWithCh(a, "abd"));

	jcms_delete(a);
}

static void equalsIgnoreCaseWithCh_normal() {
	small_title_print("equalsIgnoreCaseWithCh_normal:\n");

	jc_MutableString a = jcms_newFrom("AbC");

	CHECK(jcms_equalsIgnoreCaseWithCh(a, "aBc", JC_SPACE_ASCII));

	jcms_delete(a);
}

/* ========================================================================== */
/* contains                                                                   */
/* ========================================================================== */
static void containsWithInst_normal() {
	small_title_print("containsWithInst_normal:\n");

	jc_MutableString a = jcms_newFrom("hello world");
	jc_MutableString yes = jcms_newFrom("world");
	jc_MutableString no = jcms_newFrom("zzz");

	CHECK(jcms_containsWithInst(a, yes));
	CHECK(!jcms_containsWithInst(a, no));

	jcms_delete(a);
	jcms_delete(yes);
	jcms_delete(no);
}

static void containsIgnoreCaseWithInst_normal() {
	small_title_print("containsIgnoreCaseWithInst_normal:\n");

	jc_MutableString a = jcms_newFrom("Hello World");
	jc_MutableString yes = jcms_newFrom("WORLD");

	CHECK(jcms_containsIgnoreCaseWithInst(a, yes, JC_SPACE_ASCII));

	jcms_delete(a);
	jcms_delete(yes);
}

static void containsWithCh_normal() {
	small_title_print("containsWithCh_normal:\n");

	jc_MutableString a = jcms_newFrom("hello world");

	CHECK(jcms_containsWithCh(a, "world"));
	CHECK(!jcms_containsWithCh(a, "zzz"));

	jcms_delete(a);
}

static void containsIgnoreCaseWithCh_normal() {
	small_title_print("containsIgnoreCaseWithCh_normal:\n");

	jc_MutableString a = jcms_newFrom("Hello World");

	CHECK(jcms_containsIgnoreCaseWithCh(a, "WORLD", JC_SPACE_ASCII));

	jcms_delete(a);
}

/* ========================================================================== */
/* compare                                                                    */
/* ========================================================================== */
static void compareWithInst_normal() {
	small_title_print("compareWithInst_normal:\n");

	jc_MutableString a = jcms_newFrom("abc");
	jc_MutableString b = jcms_newFrom("abc");
	jc_MutableString c = jcms_newFrom("abd");
	int result = 1;

	CHECK(jcms_compareWithInst(a, b, &result) == JC_MS__SUCCESSFUL_OP);
	CHECK_EQ_INT(result, 0);

	CHECK(jcms_compareWithInst(a, c, &result) == JC_MS__SUCCESSFUL_OP);
	CHECK(result < 0);

	jcms_delete(a);
	jcms_delete(b);
	jcms_delete(c);
}

static void compareIgnoreCaseWithInst_normal() {
	small_title_print("compareIgnoreCaseWithInst_normal:\n");

	jc_MutableString a = jcms_newFrom("AbC");
	jc_MutableString b = jcms_newFrom("aBc");
	int result = 1;

	CHECK(jcms_compareIgnoreCaseWithInst(a, b, &result, JC_SPACE_ASCII) == JC_MS__SUCCESSFUL_OP);
	CHECK_EQ_INT(result, 0);

	jcms_delete(a);
	jcms_delete(b);
}

static void compareWithCh_normal() {
	small_title_print("compareWithCh_normal:\n");

	jc_MutableString a = jcms_newFrom("abc");
	int result = 1;

	CHECK(jcms_compareWithCh(a, "abc", &result) == JC_MS__SUCCESSFUL_OP);
	CHECK_EQ_INT(result, 0);

	jcms_delete(a);
}

static void compareIgnoreCaseWithCh_normal() {
	small_title_print("compareIgnoreCaseWithCh_normal:\n");

	jc_MutableString a = jcms_newFrom("AbC");
	int result = 1;

	CHECK(jcms_compareIgnoreCaseWithCh(a, "aBc", &result, JC_SPACE_ASCII) == JC_MS__SUCCESSFUL_OP);
	CHECK_EQ_INT(result, 0);

	jcms_delete(a);
}

/* ========================================================================== */
/* toCharArray / toInt 系列 / toLower / toUpper / toString                    */
/* ========================================================================== */
static void toCharArray_normal() {
	small_title_print("toCharArray_normal:\n");

	jc_MutableString a = jcms_newFrom("hello");
	char* copy = jcms_toCharArray(a);

	CHECK(copy != NULL);
	if (copy) {
		CHECK(strcmp(copy, "hello") == 0);
		free(copy);
	}

	jcms_delete(a);
}

static void toCharArray_null() {
	small_title_print("toCharArray_null:\n");
	CHECK(jcms_toCharArray(NULL) == NULL);
}

static void toInt_normal() {
	small_title_print("toInt_normal:\n");

	jc_MutableString a = jcms_newFrom("12345");
	int v = 0;

	CHECK(jcms_toInt(a, &v, JC_SPACE_ASCII) == JC_MS__SUCCESSFUL_OP);
	CHECK_EQ_INT(v, 12345);

	jcms_delete(a);
}

static void toInt_not_int() {
	small_title_print("toInt_not_int:\n");

	jc_MutableString a = jcms_newFrom("12a");
	int v = 0;

	CHECK(jcms_toInt(a, &v, JC_SPACE_ASCII) == JC_MS__NOT_INT);

	jcms_delete(a);
}

static void toInt_blank() {
	small_title_print("toInt_blank:\n");

	jc_MutableString a = jcms_newFrom("   ");
	int v = 0;

	CHECK(jcms_toInt(a, &v, JC_SPACE_ASCII) == JC_MS__BLANK);

	jcms_delete(a);
}

static void toLong_normal() {
	small_title_print("toLong_normal:\n");

	jc_MutableString a = jcms_newFrom("123456789");
	long v = 0;

	CHECK(jcms_toLong(a, &v, JC_SPACE_ASCII) == JC_MS__SUCCESSFUL_OP);
	CHECK_EQ_INT(v, 123456789L);

	jcms_delete(a);
}

static void toLongLong_normal() {
	small_title_print("toLongLong_normal:\n");

	jc_MutableString a = jcms_newFrom("1234567890123");
	long long v = 0;

	CHECK(jcms_toLongLong(a, &v, JC_SPACE_ASCII) == JC_MS__SUCCESSFUL_OP);
	CHECK_EQ_INT(v, 1234567890123LL);

	jcms_delete(a);
}

static void toFloat_normal() {
	small_title_print("toFloat_normal:\n");

	jc_MutableString a = jcms_newFrom("3.5");
	float v = 0.0f;

	CHECK(jcms_toFloat(a, &v, JC_SPACE_ASCII) == JC_MS__SUCCESSFUL_OP);
	CHECK(v > 3.4f && v < 3.6f);

	jcms_delete(a);
}

static void toDouble_normal() {
	small_title_print("toDouble_normal:\n");

	jc_MutableString a = jcms_newFrom("2.25");
	double v = 0.0;

	CHECK(jcms_toDouble(a, &v, JC_SPACE_ASCII) == JC_MS__SUCCESSFUL_OP);
	CHECK(v > 2.24 && v < 2.26);

	jcms_delete(a);
}

static void toLowerCase_normal() {
	small_title_print("toLowerCase_normal:\n");

	jc_MutableString a = jcms_newFrom("HeLLo");

	CHECK(jcms_toLowerCase(a, JC_SPACE_ASCII) == JC_MS__SUCCESSFUL_OP);
	CHECK_CONTENT(a, "hello");

	jcms_delete(a);
}

static void toUpperCase_normal() {
	small_title_print("toUpperCase_normal:\n");

	jc_MutableString a = jcms_newFrom("HeLLo");

	CHECK(jcms_toUpperCase(a, JC_SPACE_ASCII) == JC_MS__SUCCESSFUL_OP);
	CHECK_CONTENT(a, "HELLO");

	jcms_delete(a);
}

static void toString_normal() {
	small_title_print("toString_normal:\n");

	jc_MutableString a = jcms_newFrom("hello");
	jc_String s = jcms_toString(a);

	CHECK(s != NULL);
	CHECK(jcstr_equalsWithCh(s, "hello"));

	jcstr_delete(s);
	jcms_delete(a);
}

static void toString_null() {
	small_title_print("toString_null:\n");

	jc_String s = jcms_toString(NULL);

	CHECK(s != NULL);
	CHECK(jcstr_getStatus(s) == JC_STR__NULL_BUFFER);

	jcstr_delete(s);
}



int main(void) {
	color_printf(JC_TEST_COLOR_GREEN, "Test begin!\n\n");

	big_title_print("\nnew / newFrom / delete:\n\n");
	new_normal();
	newFrom_for_NULL();
	newFrom_for_empty();
	newFrom_for_literal();
	delete_for_NULL();

	big_title_print("\ngetStatus / getLength / viewBuffer:\n\n");
	getStatus_for_NULL();
	getLength_for_NULL();
	viewBuffer_normal();
	viewBuffer_for_NULL();

	big_title_print("\nsetContent / changeAt:\n\n");
	setContent_normal();
	setContent_null_clears();
	changeAt_normal();
	changeAt_out_of_bounds();
	changeAt_null_char();

	big_title_print("\nstatusToCharArray:\n\n");
	statusToCharArray_normal();

	big_title_print("\nappend:\n\n");
	appendWithInst_normal();
	appendWithInst_null_follower();
	appendWithInst_null_follower_buffer();
	appendWithCh_normal();
	appendWithCh_invalid_source();

	big_title_print("\nreverse:\n\n");
	reverse_normal();
	reverse_empty();

	big_title_print("\nsplit:\n\n");
	split_normal();
	split_remove_empty();
	split_all_filtered();
	split_null_args();

	big_title_print("\ntrim / trimFront / trimBack:\n\n");
	trim_normal();
	trim_all_blank();
	trimFront_normal();
	trimBack_normal();

	big_title_print("\nclone:\n\n");
	clone_normal();
	clone_null();

	big_title_print("\ncharAt:\n\n");
	charAt_normal();
	charAt_out_of_bounds();
	charAt_null_result();

	big_title_print("\nindexOf:\n\n");
	indexOfFront_normal();
	indexOfBack_normal();
	indexOfFrontWithInst_normal();
	indexOfFrontWithCh_normal();
	indexOf_null_result();

	/* MS_TEST_MAIN_PART2 */

	big_title_print("\nsubString:\n\n");
	subInLengthFrontWithInst_normal();
	subInLengthFrontWithInst_start_oob();
	subInLengthBackWithInst_normal();
	subInRangeWithInst_normal();
	subInRangeWithInst_start_gt_end();
	subInRangeWithInst_oob();
	subWithCh_normal();

	big_title_print("\nreplace:\n\n");
	replaceFirstWithInst_normal();
	replaceFirstWithInst_not_found();
	replaceAllWithInst_normal();
	replaceAllWithCh_normal();
	replaceFirstWithCh_normal();
	replace_target_null();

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

	big_title_print("\nto...:\n\n");
	toCharArray_normal();
	toCharArray_null();
	toInt_normal();
	toInt_not_int();
	toInt_blank();
	toLong_normal();
	toLongLong_normal();
	toFloat_normal();
	toDouble_normal();
	toLowerCase_normal();
	toUpperCase_normal();
	toString_normal();
	toString_null();

	if (g_fail) printf("\n%d failure(s)\n", g_fail);
	printf("\ninput Enter to exit...");
	getchar();
	return g_fail != 0;
}
