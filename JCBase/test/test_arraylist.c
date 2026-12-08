#include "test_util.h"
#include "JC_ArrayList.h"

#include <stdlib.h>
#include <string.h>

static void big_title_print(const char* content) {
	color_printf(JC_TEST_COLOR_CYAN, content);
}

static void small_title_print(const char* content) {
	color_printf(JC_TEST_COLOR_YELLOW, content);
}

/* Element type for owned mode: a string backed by malloc */
typedef struct {
	char* text;
} AlStr;

static int g_del_count = 0;

/* 原地深化：容器调用前已经按字节浅拷贝，
 * 此时 dst->text 指向源元素里的那块内存，这里替换成自己的副本。 */
static int al_str_clone(void* elem) {
	AlStr* d = (AlStr*)elem;
	char* p = (char*)malloc(strlen(d->text) + 1);
	if (!p) return 1;
	strcpy(p, d->text);
	d->text = p;
	return 0;
}

static void al_str_del(void* elem) {
	AlStr* e = (AlStr*)elem;
	free(e->text);
	e->text = NULL;
}

static void al_str_del_counted(void* elem) {
	AlStr* e = (AlStr*)elem;
	free(e->text);
	e->text = NULL;
	g_del_count++;
}

/* ========================================================================== */
/* Construction                                                                       */
/* ========================================================================== */
static void inner_new_normal() {
	small_title_print("inner_new_normal:\n");

	jc_ArrayList list = jcal_newOf(int);

	CHECK(list != NULL);
	CHECK(jcal_getStatus(list) == JC_AL__AVAILABLE);
	CHECK_EQ_INT(jcal_getLength(list), 0);
	CHECK_EQ_INT(jcal_getMaxLength(list), 0);

	jcal_delete(list);
}

static void inner_new_zero_type() {
	small_title_print("inner_new_zero_type:\n");

	jc_ArrayList list = jcal_inner_new(0, 0, NULL, NULL);

	CHECK(list != NULL);
	CHECK(jcal_getStatus(list) == JC_AL__INVALID_TYPE_SIZE);

	jcal_delete(list);
}

static void inner_new_own_without_callback() {
	small_title_print("inner_new_own_without_callback:\n");

	jc_ArrayList list = jcal_inner_new(sizeof(int), JC_AL_FLAG_OWN_ELEMENT, NULL, NULL);

	CHECK(list != NULL);
	CHECK(jcal_getStatus(list) == JC_AL__NO_CALLBACK);
	CHECK((jcal_getFlags(list) & JC_AL_FLAG_OWN_ELEMENT) == 0);

	jcal_delete(list);
}

/* ========================================================================== */
/* flags                                                                      */
/* ========================================================================== */
static void getFlags_normal() {
	small_title_print("getFlags_normal:\n");

	jc_ArrayList list = jcal_newOfAutoShrink(int);

	CHECK(jcal_getFlags(list) & JC_AL_FLAG_AUTO_SHRINK);
	CHECK_EQ_INT(jcal_getFlags(NULL), 0);

	jcal_delete(list);
}

static void addFlags_normal() {
	small_title_print("addFlags_normal:\n");

	jc_ArrayList list = jcal_newOf(int);

	CHECK(jcal_addFlags(list, JC_AL_FLAG_AUTO_SHRINK) == JC_AL__SUCCESSFUL_OP);
	CHECK(jcal_getFlags(list) & JC_AL_FLAG_AUTO_SHRINK);

	jcal_delete(list);
}

static void addFlags_no_callback() {
	small_title_print("addFlags_no_callback:\n");

	jc_ArrayList list = jcal_newOf(int);

	CHECK(jcal_addFlags(list, JC_AL_FLAG_OWN_ELEMENT) == JC_AL__NO_CALLBACK);
	CHECK((jcal_getFlags(list) & JC_AL_FLAG_OWN_ELEMENT) == 0);

	jcal_delete(list);
}

static void clearFlags_normal() {
	small_title_print("clearFlags_normal:\n");

	jc_ArrayList list = jcal_newOfAutoShrink(int);

	CHECK(jcal_clearFlags(list, JC_AL_FLAG_AUTO_SHRINK) == JC_AL__SUCCESSFUL_OP);
	CHECK((jcal_getFlags(list) & JC_AL_FLAG_AUTO_SHRINK) == 0);

	jcal_delete(list);
}

static void setCallback_normal() {
	small_title_print("setCallback_normal:\n");

	jc_ArrayList list = jcal_newOfOwnElement(int, NULL, NULL);
	CHECK(jcal_getStatus(list) == JC_AL__NO_CALLBACK);

	jc_ArrayList list2 = jcal_newOf(int);
	CHECK(jcal_setCallback(list2, NULL, NULL) == JC_AL__NOT_CALLBACK);

	jcal_delete(list);
	jcal_delete(list2);
}

/* ========================================================================== */
/* Lifecycle and queries                                                             */
/* ========================================================================== */
static void delete_for_NULL() {
	small_title_print("delete_for_NULL:\n");
	jcal_delete(NULL);
}

static void status_for_NULL() {
	small_title_print("status_for_NULL:\n");

	CHECK(jcal_getStatus(NULL) == JC_AL__NULL);
	CHECK_EQ_INT(jcal_getLength(NULL), 0);
	CHECK_EQ_INT(jcal_getMaxLength(NULL), 0);
}

/* ========================================================================== */
/* Capacity                                                                       */
/* ========================================================================== */
static void setMaxLength_normal() {
	small_title_print("setMaxLength_normal:\n");

	jc_ArrayList list = jcal_newOf(int);

	CHECK(jcal_setMaxLength(list, 16) == JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getMaxLength(list), 16);

	jcal_delete(list);
}

static void setMaxLength_less_than_count() {
	small_title_print("setMaxLength_less_than_count:\n");

	jc_ArrayList list = jcal_newOf(int);
	int a = 1, b = 2;
	jcal_pushBack(list, &a);
	jcal_pushBack(list, &b);

	CHECK(jcal_setMaxLength(list, 1) == JC_AL__CAPACITY_LESS_THAN_MIN);
	CHECK_EQ_INT(jcal_getLength(list), 2);

	jcal_delete(list);
}

static void setMaxLength_zero() {
	small_title_print("setMaxLength_zero:\n");

	jc_ArrayList list = jcal_newOf(int);

	/* Only an empty container can be set to 0; the buffer is freed */
	CHECK(jcal_setMaxLength(list, 0) == JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getMaxLength(list), 0);

	jcal_delete(list);
}

static void clear_normal() {
	small_title_print("clear_normal:\n");

	jc_ArrayList list = jcal_newOf(int);
	int a = 1, b = 2;
	jcal_pushBack(list, &a);
	jcal_pushBack(list, &b);

	CHECK(jcal_clear(list) == JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(list), 0);
	CHECK(jcal_getMaxLength(list) >= 2);

	jcal_delete(list);
}

static void shrinkToFit_normal() {
	small_title_print("shrinkToFit_normal:\n");

	jc_ArrayList list = jcal_newOf(int);
	int a = 1;
	jcal_pushBack(list, &a);

	CHECK(jcal_shrinkToFit(list) == JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getMaxLength(list), 1);
	CHECK_EQ_INT(jcal_getLength(list), 1);

	jcal_delete(list);
}

static void reserve_normal() {
	small_title_print("reserve_normal:\n");

	jc_ArrayList list = jcal_newOf(int);

	CHECK(jcal_reserve(list, 64) == JC_AL__SUCCESSFUL_OP);
	CHECK(jcal_getMaxLength(list) >= 64);

	CHECK(jcal_reserve(list, 8) == JC_AL__SUCCESSFUL_OP);
	CHECK(jcal_getMaxLength(list) >= 64);

	jcal_delete(list);
}

/* ========================================================================== */
/* getAt                                                                      */
/* ========================================================================== */
static void getAt_copy() {
	small_title_print("getAt_copy:\n");

	jc_ArrayList list = jcal_newOf(int);
	int a = 42;
	jcal_pushBack(list, &a);

	int out = 0;
	CHECK(jcal_getAt(list, 0, &out, NULL) == JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(out, 42);

	jcal_delete(list);
}

static void getAt_addr() {
	small_title_print("getAt_addr:\n");

	jc_ArrayList list = jcal_newOf(int);
	int a = 42;
	jcal_pushBack(list, &a);

	void* addr = NULL;
	CHECK(jcal_getAt(list, 0, NULL, &addr) == JC_AL__SUCCESSFUL_OP);
	CHECK(addr != NULL);
	if (addr) {
		CHECK_EQ_INT(*(int*)addr, 42);
	}

	jcal_delete(list);
}

static void getAt_null_receiver() {
	small_title_print("getAt_null_receiver:\n");

	jc_ArrayList list = jcal_newOf(int);
	int a = 42;
	jcal_pushBack(list, &a);

	CHECK(jcal_getAt(list, 0, NULL, NULL) == JC_AL__NULL_RECEIVER);

	jcal_delete(list);
}

static void getAt_out_of_bounds() {
	small_title_print("getAt_out_of_bounds:\n");

	jc_ArrayList list = jcal_newOf(int);
	int out = 0;

	CHECK(jcal_getAt(list, 0, &out, NULL) == JC_AL__INDEX_OUT_OF_BOUNDS);

	jcal_delete(list);
}

/* ========================================================================== */
/* setAt                                                                      */
/* ========================================================================== */
static void setAt_normal() {
	small_title_print("setAt_normal:\n");

	jc_ArrayList list = jcal_newOf(int);
	int a = 1, b = 2;
	jcal_pushBack(list, &a);

	CHECK(jcal_setAt(list, 0, &b) == JC_AL__SUCCESSFUL_OP);

	int out = 0;
	CHECK(jcal_getAt(list, 0, &out, NULL) == JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(out, 2);

	jcal_delete(list);
}

static void setAt_null_content() {
	small_title_print("setAt_null_content:\n");

	jc_ArrayList list = jcal_newOf(int);
	int a = 1;
	jcal_pushBack(list, &a);

	CHECK(jcal_setAt(list, 0, NULL) == JC_AL__NULL_CONTENT);

	jcal_delete(list);
}

static void setAt_out_of_bounds() {
	small_title_print("setAt_out_of_bounds:\n");

	jc_ArrayList list = jcal_newOf(int);
	int a = 1;

	CHECK(jcal_setAt(list, 0, &a) == JC_AL__INDEX_OUT_OF_BOUNDS);

	jcal_delete(list);
}

/* ========================================================================== */
/* push / insert                                                              */
/* ========================================================================== */
static void pushBack_normal() {
	small_title_print("pushBack_normal:\n");

	jc_ArrayList list = jcal_newOf(int);
	int a = 1, b = 2;

	CHECK(jcal_pushBack(list, &a) == JC_AL__SUCCESSFUL_OP);
	CHECK(jcal_pushBack(list, &b) == JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(list), 2);

	jcal_delete(list);
}

static void pushFront_normal() {
	small_title_print("pushFront_normal:\n");

	jc_ArrayList list = jcal_newOf(int);
	int a = 1, b = 2;
	jcal_pushBack(list, &a);

	CHECK(jcal_pushFront(list, &b) == JC_AL__SUCCESSFUL_OP);

	int out = 0;
	CHECK(jcal_getAt(list, 0, &out, NULL) == JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(out, 2);

	jcal_delete(list);
}

static void insertAt_middle() {
	small_title_print("insertAt_middle:\n");

	jc_ArrayList list = jcal_newOf(int);
	int a = 1, b = 2, c = 3;
	jcal_pushBack(list, &a);
	jcal_pushBack(list, &c);

	CHECK(jcal_insertAt(list, &b, 1) == JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(list), 3);

	int out = 0;
	CHECK(jcal_getAt(list, 1, &out, NULL) == JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(out, 2);

	jcal_delete(list);
}

static void insertAt_out_of_bounds() {
	small_title_print("insertAt_out_of_bounds:\n");

	jc_ArrayList list = jcal_newOf(int);
	int a = 1;

	CHECK(jcal_insertAt(list, &a, 1) == JC_AL__INDEX_OUT_OF_BOUNDS);

	jcal_delete(list);
}

/* ========================================================================== */
/* pop / remove                                                               */
/* ========================================================================== */
static void popBack_normal() {
	small_title_print("popBack_normal:\n");

	jc_ArrayList list = jcal_newOf(int);
	int a = 1;
	jcal_pushBack(list, &a);

	CHECK(jcal_popBack(list) == JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(list), 0);

	jcal_delete(list);
}

static void popBack_empty() {
	small_title_print("popBack_empty:\n");

	jc_ArrayList list = jcal_newOf(int);

	CHECK(jcal_popBack(list) == JC_AL__ALREADY_EMPTY);

	jcal_delete(list);
}

static void popFront_normal() {
	small_title_print("popFront_normal:\n");

	jc_ArrayList list = jcal_newOf(int);
	int a = 1, b = 2;
	jcal_pushBack(list, &a);
	jcal_pushBack(list, &b);

	CHECK(jcal_popFront(list) == JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(list), 1);

	jcal_delete(list);
}

static void removeAt_normal() {
	small_title_print("removeAt_normal:\n");

	jc_ArrayList list = jcal_newOf(int);
	int a = 1, b = 2, c = 3;
	jcal_pushBack(list, &a);
	jcal_pushBack(list, &b);
	jcal_pushBack(list, &c);

	CHECK(jcal_removeAt(list, 1) == JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(list), 2);

	int out = 0;
	CHECK(jcal_getAt(list, 1, &out, NULL) == JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(out, 3);

	jcal_delete(list);
}

static void removeAt_out_of_bounds() {
	small_title_print("removeAt_out_of_bounds:\n");

	jc_ArrayList list = jcal_newOf(int);
	int a = 1;
	jcal_pushBack(list, &a);

	CHECK(jcal_removeAt(list, 5) == JC_AL__INDEX_OUT_OF_BOUNDS);

	jcal_delete(list);
}

/* ========================================================================== */
/* Ownership mode                                                                   */
/* ========================================================================== */
static void ownelement_push_get_copies() {
	small_title_print("ownelement_push_get_copies:\n");

	jc_ArrayList list = jcal_newOfOwnElement(AlStr, al_str_clone, al_str_del);
	AlStr a = { "hello" };

	CHECK(jcal_pushBack(list, &a) == JC_AL__SUCCESSFUL_OP);

	AlStr out = { NULL };
	CHECK(jcal_getAt(list, 0, &out, NULL) == JC_AL__SUCCESSFUL_OP);
	CHECK(out.text != NULL);
	if (out.text) {
		CHECK(strcmp(out.text, "hello") == 0);
		CHECK(out.text != a.text);   /* deep copy */
	}

	al_str_del(&out);
	jcal_delete(list);
}

static void ownelement_clear_calls_delete() {
	small_title_print("ownelement_clear_calls_delete:\n");

	g_del_count = 0;
	jc_ArrayList list = jcal_newOfOwnElement(AlStr, al_str_clone, al_str_del_counted);
	AlStr a = { "a" }, b = { "b" };
	jcal_pushBack(list, &a);
	jcal_pushBack(list, &b);

	CHECK(jcal_clear(list) == JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_del_count, 2);

	jcal_delete(list);
}

static void ownelement_delete_calls_delete() {
	small_title_print("ownelement_delete_calls_delete:\n");

	g_del_count = 0;
	jc_ArrayList list = jcal_newOfOwnElement(AlStr, al_str_clone, al_str_del_counted);
	AlStr a = { "a" };
	jcal_pushBack(list, &a);

	jcal_delete(list);
	CHECK_EQ_INT(g_del_count, 1);
}

static void ownelement_removeAt_calls_delete() {
	small_title_print("ownelement_removeAt_calls_delete:\n");

	g_del_count = 0;
	jc_ArrayList list = jcal_newOfOwnElement(AlStr, al_str_clone, al_str_del_counted);
	AlStr a = { "a" }, b = { "b" };
	jcal_pushBack(list, &a);
	jcal_pushBack(list, &b);

	CHECK(jcal_removeAt(list, 0) == JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_del_count, 1);

	jcal_delete(list);
	CHECK_EQ_INT(g_del_count, 2);
}

/* ========================================================================== */
/* statusToCharArray                                                          */
/* ========================================================================== */
static void statusToCharArray_normal() {
	small_title_print("statusToCharArray_normal:\n");

	CHECK(jcal_statusToCharArray(JC_AL__NULL) != NULL);
	CHECK(jcal_statusToCharArray(JC_AL__AVAILABLE) != NULL);
	CHECK(jcal_statusToCharArray(JC_AL__SUCCESSFUL_OP) != NULL);
	CHECK(jcal_statusToCharArray(2147483647) != NULL);
}



int main(void) {
#ifdef _WIN32
	SetConsoleOutputCP(CP_UTF8);
#endif
	color_printf(JC_TEST_COLOR_GREEN, "Test begin!\n\n");

	big_title_print("\nConstruction:\n\n");
	inner_new_normal();
	inner_new_zero_type();
	inner_new_own_without_callback();

	big_title_print("\nflags:\n\n");
	getFlags_normal();
	addFlags_normal();
	addFlags_no_callback();
	clearFlags_normal();
	setCallback_normal();

	big_title_print("\nLifecycle and queries:\n\n");
	delete_for_NULL();
	status_for_NULL();

	big_title_print("\nCapacity:\n\n");
	setMaxLength_normal();
	setMaxLength_less_than_count();
	setMaxLength_zero();
	clear_normal();
	shrinkToFit_normal();
	reserve_normal();

	big_title_print("\ngetAt:\n\n");
	getAt_copy();
	getAt_addr();
	getAt_null_receiver();
	getAt_out_of_bounds();

	big_title_print("\nsetAt:\n\n");
	setAt_normal();
	setAt_null_content();
	setAt_out_of_bounds();

	big_title_print("\npush / insert:\n\n");
	pushBack_normal();
	pushFront_normal();
	insertAt_middle();
	insertAt_out_of_bounds();

	big_title_print("\npop / remove:\n\n");
	popBack_normal();
	popBack_empty();
	popFront_normal();
	removeAt_normal();
	removeAt_out_of_bounds();

	big_title_print("\nOwnership mode:\n\n");
	ownelement_push_get_copies();
	ownelement_clear_calls_delete();
	ownelement_delete_calls_delete();
	ownelement_removeAt_calls_delete();

	big_title_print("\nstatusToCharArray:\n\n");
	statusToCharArray_normal();

	if (g_fail) printf("\n%d failure(s)\n", g_fail);
	printf("\ninput Enter to exit...");
	getchar();
	return g_fail != 0;
}
