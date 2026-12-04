#include "test_util.h"
#include "JC_LinkedList.h"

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
} LlStr;

static int g_del_count = 0;

static int ll_str_clone(void* ele) {
	LlStr* e = (LlStr*)ele;
	char* copy = (char*)malloc(strlen(e->text) + 1);
	if (!copy) return 1;
	strcpy(copy, e->text);
	e->text = copy;
	return 0;
}

static void ll_str_del(void* ele) {
	LlStr* e = (LlStr*)ele;
	free(e->text);
	e->text = NULL;
}

static void ll_str_del_counted(void* ele) {
	LlStr* e = (LlStr*)ele;
	free(e->text);
	e->text = NULL;
	g_del_count++;
}

/* ========================================================================== */
/* Construction                                                               */
/* ========================================================================== */
static void inner_new_normal() {
	small_title_print("inner_new_normal:\n");

	jc_LinkedList list = jcll_newOf(int);

	CHECK(list != NULL);
	CHECK(jcll_getStatus(list) == JC_LL__AVAILABLE);
	CHECK_EQ_INT(jcll_getLength(list), 0);

	jcll_delete(list);
}

static void inner_new_zero_type() {
	small_title_print("inner_new_zero_type:\n");

	jc_LinkedList list = jcll_inner_new(0, 0, NULL, NULL);

	CHECK(list != NULL);
	CHECK(jcll_getStatus(list) == JC_LL__INVALID_TYPE_SIZE);

	jcll_delete(list);
}

static void inner_new_own_without_callback() {
	small_title_print("inner_new_own_without_callback:\n");

	jc_LinkedList list = jcll_inner_new(sizeof(int), JC_LL_FLAG_OWN_ELEMENT, NULL, NULL);

	CHECK(list != NULL);
	CHECK(jcll_getStatus(list) == JC_LL__NO_CALLBACK);
	CHECK((jcll_getFlags(list) & JC_LL_FLAG_OWN_ELEMENT) == 0);

	jcll_delete(list);
}

/* ========================================================================== */
/* Flags                                                                      */
/* ========================================================================== */
static void getFlags_normal() {
	small_title_print("getFlags_normal:\n");

	jc_LinkedList list = jcll_newOf(int);

	CHECK_EQ_INT(jcll_getFlags(list), 0);   /* OWN_ELEMENT is not enabled */
	CHECK_EQ_INT(jcll_getFlags(NULL), 0);

	jcll_delete(list);
}

static void addFlags_normal() {
	small_title_print("addFlags_normal:\n");

	jc_LinkedList list = jcll_newOf(int);

	CHECK(jcll_addFlags(list, JC_LL_FLAG_OWN_ELEMENT) == JC_LL__NO_CALLBACK);
	CHECK((jcll_getFlags(list) & JC_LL_FLAG_OWN_ELEMENT) == 0);

	jcll_delete(list);
}

static void clearFlags_normal() {
	small_title_print("clearFlags_normal:\n");

	jc_LinkedList list = jcll_newOf(int);

	CHECK(jcll_clearFlags(list, JC_LL_FLAG_OWN_ELEMENT) == JC_LL__SUCCESSFUL_OP);
	CHECK((jcll_getFlags(list) & JC_LL_FLAG_OWN_ELEMENT) == 0);

	jcll_delete(list);
}

static void setCallback_normal() {
	small_title_print("setCallback_normal:\n");

	jc_LinkedList list = jcll_newOf(int);

	CHECK(jcll_setCallback(list, NULL, NULL) == JC_LL__NOT_CALLBACK);

	jcll_delete(list);
}

/* ========================================================================== */
/* Lifecycle                                                                  */
/* ========================================================================== */
static void delete_for_NULL() {
	small_title_print("delete_for_NULL:\n");
	jcll_delete(NULL);
}

static void status_for_NULL() {
	small_title_print("status_for_NULL:\n");

	CHECK(jcll_getStatus(NULL) == JC_LL__NULL);
	CHECK_EQ_INT(jcll_getLength(NULL), 0);
}

static void clear_normal() {
	small_title_print("clear_normal:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 1, b = 2;
	jcll_pushBack(list, &a);
	jcll_pushBack(list, &b);

	CHECK(jcll_clear(list) == JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 0);

	jcll_delete(list);
}

static void statusToCharArray_normal() {
	small_title_print("statusToCharArray_normal:\n");

	CHECK(jcll_statusToCharArray(JC_LL__NULL) != NULL);
	CHECK(jcll_statusToCharArray(JC_LL__AVAILABLE) != NULL);
	CHECK(jcll_statusToCharArray(JC_LL__SUCCESSFUL_OP) != NULL);
	CHECK(jcll_statusToCharArray(2147483647) != NULL);
}

/* ========================================================================== */
/* getAt / setAt                                                              */
/* ========================================================================== */
static void getAt_copy() {
	small_title_print("getAt_copy:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 42;
	jcll_pushBack(list, &a);

	int out = 0;
	CHECK(jcll_getAt(list, 0, &out, NULL) == JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(out, 42);

	jcll_delete(list);
}

static void getAt_addr() {
	small_title_print("getAt_addr:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 42;
	jcll_pushBack(list, &a);

	void* addr = NULL;
	CHECK(jcll_getAt(list, 0, NULL, &addr) == JC_LL__SUCCESSFUL_OP);
	CHECK(addr != NULL);
	if (addr) {
		CHECK_EQ_INT(*(int*)addr, 42);
	}

	jcll_delete(list);
}

static void getAt_null_receiver() {
	small_title_print("getAt_null_receiver:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 42;
	jcll_pushBack(list, &a);

	CHECK(jcll_getAt(list, 0, NULL, NULL) == JC_LL__NULL_RECEIVER);

	jcll_delete(list);
}

static void getAt_out_of_bounds() {
	small_title_print("getAt_out_of_bounds:\n");

	jc_LinkedList list = jcll_newOf(int);
	int out = 0;

	CHECK(jcll_getAt(list, 0, &out, NULL) == JC_LL__INDEX_OUT_OF_BOUNDS);

	jcll_delete(list);
}

static void setAt_normal() {
	small_title_print("setAt_normal:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 1, b = 2;
	jcll_pushBack(list, &a);

	CHECK(jcll_setAt(list, 0, &b) == JC_LL__SUCCESSFUL_OP);

	int out = 0;
	CHECK(jcll_getAt(list, 0, &out, NULL) == JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(out, 2);

	jcll_delete(list);
}

static void setAt_null_clears() {
	small_title_print("setAt_null_clears:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 1;
	jcll_pushBack(list, &a);

	CHECK(jcll_setAt(list, 0, NULL) == JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 1);

	jcll_delete(list);
}

static void setAt_empty() {
	small_title_print("setAt_empty:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 1;

	CHECK(jcll_setAt(list, 0, &a) == JC_LL__ALREADY_EMPTY);

	jcll_delete(list);
}

/* ========================================================================== */
/* insert / push                                                              */
/* ========================================================================== */
static void pushBack_normal() {
	small_title_print("pushBack_normal:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 1, b = 2;

	CHECK(jcll_pushBack(list, &a) == JC_LL__SUCCESSFUL_OP);
	CHECK(jcll_pushBack(list, &b) == JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 2);

	jcll_delete(list);
}

static void pushFront_normal() {
	small_title_print("pushFront_normal:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 1, b = 2;
	jcll_pushBack(list, &a);

	CHECK(jcll_pushFront(list, &b) == JC_LL__SUCCESSFUL_OP);

	int out = 0;
	CHECK(jcll_getAt(list, 0, &out, NULL) == JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(out, 2);

	jcll_delete(list);
}

static void insertAt_middle() {
	small_title_print("insertAt_middle:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 1, b = 2, c = 3;
	jcll_pushBack(list, &a);
	jcll_pushBack(list, &c);

	CHECK(jcll_insertAt(list, &b, 1) == JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 3);

	int out = 0;
	CHECK(jcll_getAt(list, 1, &out, NULL) == JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(out, 2);

	jcll_delete(list);
}

static void insertAt_out_of_bounds() {
	small_title_print("insertAt_out_of_bounds:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 1;

	CHECK(jcll_insertAt(list, &a, 1) == JC_LL__INDEX_OUT_OF_BOUNDS);

	jcll_delete(list);
}

/* ========================================================================== */
/* pop / remove                                                               */
/* ========================================================================== */
static void popBack_normal() {
	small_title_print("popBack_normal:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 1;
	jcll_pushBack(list, &a);

	CHECK(jcll_popBack(list) == JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 0);

	jcll_delete(list);
}

static void popBack_empty() {
	small_title_print("popBack_empty:\n");

	jc_LinkedList list = jcll_newOf(int);

	CHECK(jcll_popBack(list) == JC_LL__ALREADY_EMPTY);

	jcll_delete(list);
}

static void popFront_normal() {
	small_title_print("popFront_normal:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 1, b = 2;
	jcll_pushBack(list, &a);
	jcll_pushBack(list, &b);

	CHECK(jcll_popFront(list) == JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 1);

	jcll_delete(list);
}

static void removeAt_normal() {
	small_title_print("removeAt_normal:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 1, b = 2, c = 3;
	jcll_pushBack(list, &a);
	jcll_pushBack(list, &b);
	jcll_pushBack(list, &c);

	CHECK(jcll_removeAt(list, 1) == JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 2);

	int out = 0;
	CHECK(jcll_getAt(list, 1, &out, NULL) == JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(out, 3);

	jcll_delete(list);
}

static void removeAt_out_of_bounds() {
	small_title_print("removeAt_out_of_bounds:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 1;
	jcll_pushBack(list, &a);

	CHECK(jcll_removeAt(list, 5) == JC_LL__INDEX_OUT_OF_BOUNDS);

	jcll_delete(list);
}

/* ========================================================================== */
/* Node access                                                                */
/* ========================================================================== */
static void firstNode_normal() {
	small_title_print("firstNode_normal:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 1, b = 2;
	jcll_pushBack(list, &a);
	jcll_pushBack(list, &b);

	int status = 0;
	jc_LinkedListNode first = jcll_firstNode(list, &status);

	CHECK(status == JC_LL__SUCCESSFUL_OP);
	CHECK(first != NULL);

	jcll_delete(list);
}

static void firstNode_empty() {
	small_title_print("firstNode_empty:\n");

	jc_LinkedList list = jcll_newOf(int);

	int status = 0;
	jc_LinkedListNode first = jcll_firstNode(list, &status);

	CHECK(first == NULL);
	CHECK(status == JC_LL__ALREADY_EMPTY);

	jcll_delete(list);
}

static void lastNode_normal() {
	small_title_print("lastNode_normal:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 1, b = 2;
	jcll_pushBack(list, &a);
	jcll_pushBack(list, &b);

	int status = 0;
	jc_LinkedListNode last = jcll_lastNode(list, &status);

	CHECK(status == JC_LL__SUCCESSFUL_OP);
	CHECK(last != NULL);

	jcll_delete(list);
}

static void next_wraps() {
	small_title_print("next_wraps:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 1, b = 2;
	jcll_pushBack(list, &a);
	jcll_pushBack(list, &b);

	int status = 0;
	jc_LinkedListNode first = jcll_firstNode(list, &status);
	jc_LinkedListNode second = jcll_next(first, &status);
	jc_LinkedListNode backToFirst = jcll_next(second, &status);

	CHECK(second != first);
	CHECK(backToFirst == first);

	jcll_delete(list);
}

static void next_single_wraps_to_self() {
	small_title_print("next_single_wraps_to_self:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 1;
	jcll_pushBack(list, &a);

	int status = 0;
	jc_LinkedListNode first = jcll_firstNode(list, &status);
	jc_LinkedListNode next = jcll_next(first, &status);

	CHECK(next == first);

	jcll_delete(list);
}

static void prev_wraps() {
	small_title_print("prev_wraps:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 1, b = 2;
	jcll_pushBack(list, &a);
	jcll_pushBack(list, &b);

	int status = 0;
	jc_LinkedListNode first = jcll_firstNode(list, &status);
	jc_LinkedListNode backToLast = jcll_prev(first, &status);

	CHECK(backToLast != first);

	jcll_delete(list);
}

static void next_detached() {
	small_title_print("next_detached:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 1;
	jcll_pushBack(list, &a);

	int status = 0;
	jc_LinkedListNode first = jcll_firstNode(list, &status);
	jcll_takeChargeOf(first);

	CHECK(jcll_next(first, &status) == NULL);
	CHECK(status == JC_LL__NULL_OWNER_LIST);

	jcll_deleteNode(first, NULL);
	jcll_delete(list);
}

static void node_null_status() {
	small_title_print("node_null_status:\n");

	int status = 0;
	CHECK(jcll_next(NULL, &status) == NULL);
	CHECK(status == JC_LL__NULL_NODE);

	CHECK(jcll_prev(NULL, &status) == NULL);
	CHECK(status == JC_LL__NULL_NODE);
}

/* ========================================================================== */
/* Node content                                                               */
/* ========================================================================== */
static void getFrom_normal() {
	small_title_print("getFrom_normal:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 42;
	jcll_pushBack(list, &a);

	int status = 0;
	jc_LinkedListNode first = jcll_firstNode(list, &status);

	int out = 0;
	CHECK(jcll_getFrom(first, &out, NULL) == JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(out, 42);

	jcll_delete(list);
}

static void getFrom_null_node() {
	small_title_print("getFrom_null_node:\n");

	int out = 0;
	CHECK(jcll_getFrom(NULL, &out, NULL) == JC_LL__NULL_NODE);
}

static void setFor_normal() {
	small_title_print("setFor_normal:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 1, b = 2;
	jcll_pushBack(list, &a);

	int status = 0;
	jc_LinkedListNode first = jcll_firstNode(list, &status);

	CHECK(jcll_setFor(first, &b) == JC_LL__SUCCESSFUL_OP);

	int out = 0;
	CHECK(jcll_getFrom(first, &out, NULL) == JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(out, 2);

	jcll_delete(list);
}

static void removeOf_normal() {
	small_title_print("removeOf_normal:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 1;
	jcll_pushBack(list, &a);

	int status = 0;
	jc_LinkedListNode first = jcll_firstNode(list, &status);

	CHECK(jcll_removeOf(first) == JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 0);

	jcll_delete(list);
}

/* ========================================================================== */
/* Detached nodes                                                             */
/* ========================================================================== */
static void takeChargeOf_normal() {
	small_title_print("takeChargeOf_normal:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 1;
	jcll_pushBack(list, &a);

	int status = 0;
	jc_LinkedListNode first = jcll_firstNode(list, &status);

	CHECK(jcll_takeChargeOf(first) == JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 0);

	CHECK(jcll_deleteNode(first, NULL) == JC_LL__SUCCESSFUL_OP);
	jcll_delete(list);
}

static void takeChargeOf_twice() {
	small_title_print("takeChargeOf_twice:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 1;
	jcll_pushBack(list, &a);

	int status = 0;
	jc_LinkedListNode first = jcll_firstNode(list, &status);

	CHECK(jcll_takeChargeOf(first) == JC_LL__SUCCESSFUL_OP);
	CHECK(jcll_takeChargeOf(first) == JC_LL__SUCCESSFUL_OP);

	jcll_deleteNode(first, NULL);
	jcll_delete(list);
}

static void deleteNode_on_list() {
	small_title_print("deleteNode_on_list:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 1;
	jcll_pushBack(list, &a);

	int status = 0;
	jc_LinkedListNode first = jcll_firstNode(list, &status);

	CHECK(jcll_deleteNode(first, NULL) == JC_LL__NODE_ON_LIST);

	jcll_delete(list);
}

static void giveChargeTo_normal() {
	small_title_print("giveChargeTo_normal:\n");

	jc_LinkedList list = jcll_newOf(int);
	int a = 1;
	jcll_pushBack(list, &a);

	int status = 0;
	jc_LinkedListNode first = jcll_firstNode(list, &status);
	jcll_takeChargeOf(first);

	CHECK(jcll_giveChargeTo(list, first, 0) == JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 1);

	jcll_delete(list);
}

static void giveChargeTo_other_list() {
	small_title_print("giveChargeTo_other_list:\n");

	jc_LinkedList a = jcll_newOf(int);
	jc_LinkedList b = jcll_newOf(int);
	int v = 1;
	jcll_pushBack(a, &v);

	int status = 0;
	jc_LinkedListNode first = jcll_firstNode(a, &status);

	CHECK(jcll_giveChargeTo(b, first, 0) == JC_LL__NODE_ON_LIST);

	jcll_delete(a);
	jcll_delete(b);
}

/* ========================================================================== */
/* Ownership mode                                                             */
/* ========================================================================== */
static void ownelement_push_get_copies() {
	small_title_print("ownelement_push_get_copies:\n");

	jc_LinkedList list = jcll_newOfOwnElement(LlStr, ll_str_clone, ll_str_del);
	LlStr a = { "hello" };

	CHECK(jcll_pushBack(list, &a) == JC_LL__SUCCESSFUL_OP);

	LlStr out = { NULL };
	CHECK(jcll_getAt(list, 0, &out, NULL) == JC_LL__SUCCESSFUL_OP);
	CHECK(out.text != NULL);
	if (out.text) {
		CHECK(strcmp(out.text, "hello") == 0);
		CHECK(out.text != a.text);   /* deep copy */
	}

	ll_str_del(&out);
	jcll_delete(list);
}

static void ownelement_clear_calls_delete() {
	small_title_print("ownelement_clear_calls_delete:\n");

	g_del_count = 0;
	jc_LinkedList list = jcll_newOfOwnElement(LlStr, ll_str_clone, ll_str_del_counted);
	LlStr a = { "a" }, b = { "b" };
	jcll_pushBack(list, &a);
	jcll_pushBack(list, &b);

	CHECK(jcll_clear(list) == JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_del_count, 2);

	jcll_delete(list);
}

static void ownelement_delete_calls_delete() {
	small_title_print("ownelement_delete_calls_delete:\n");

	g_del_count = 0;
	jc_LinkedList list = jcll_newOfOwnElement(LlStr, ll_str_clone, ll_str_del_counted);
	LlStr a = { "a" };
	jcll_pushBack(list, &a);

	jcll_delete(list);
	CHECK_EQ_INT(g_del_count, 1);
}

static void ownelement_removeOf_calls_delete() {
	small_title_print("ownelement_removeOf_calls_delete:\n");

	g_del_count = 0;
	jc_LinkedList list = jcll_newOfOwnElement(LlStr, ll_str_clone, ll_str_del_counted);
	LlStr a = { "a" }, b = { "b" };
	jcll_pushBack(list, &a);
	jcll_pushBack(list, &b);

	int status = 0;
	jc_LinkedListNode first = jcll_firstNode(list, &status);

	CHECK(jcll_removeOf(first) == JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_del_count, 1);

	jcll_delete(list);
	CHECK_EQ_INT(g_del_count, 2);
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

	big_title_print("\nFlags:\n\n");
	getFlags_normal();
	addFlags_normal();
	clearFlags_normal();
	setCallback_normal();

	big_title_print("\nLifecycle:\n\n");
	delete_for_NULL();
	status_for_NULL();
	clear_normal();
	statusToCharArray_normal();

	big_title_print("\ngetAt / setAt:\n\n");
	getAt_copy();
	getAt_addr();
	getAt_null_receiver();
	getAt_out_of_bounds();
	setAt_normal();
	setAt_null_clears();
	setAt_empty();

	big_title_print("\ninsert / push:\n\n");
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

	big_title_print("\nNode access:\n\n");
	firstNode_normal();
	firstNode_empty();
	lastNode_normal();
	next_wraps();
	next_single_wraps_to_self();
	prev_wraps();
	next_detached();
	node_null_status();

	big_title_print("\nNode content:\n\n");
	getFrom_normal();
	getFrom_null_node();
	setFor_normal();
	removeOf_normal();

	big_title_print("\nDetached nodes:\n\n");
	takeChargeOf_normal();
	takeChargeOf_twice();
	deleteNode_on_list();
	giveChargeTo_normal();
	giveChargeTo_other_list();

	big_title_print("\nOwnership mode:\n\n");
	ownelement_push_get_copies();
	ownelement_clear_calls_delete();
	ownelement_delete_calls_delete();
	ownelement_removeOf_calls_delete();

	if (g_fail) printf("\n%d failure(s)\n", g_fail);
	printf("\ninput Enter to exit...");
	getchar();
	return g_fail != 0;
}

