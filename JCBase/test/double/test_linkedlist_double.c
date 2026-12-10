/*
 * LinkedList 独立 double 测试
 *
 * 断言全部以 docs/LinkedList.md 为依据，不复制 test/test_linkedlist.c 的内容：
 *   - 带哨兵结点的循环双向链表；
 *   - 每个结点独立 malloc，data 指向 typeSize 字节的内容副本；
 *   - 拥有模式入链 clone、出链 delete；
 *   - 各接口的检查顺序与状态码。
 *
 * 用 double_check.h 统计 malloc/free，保证测试自身不泄漏。
 * 运行结果只输出失败断言与最终的内存统计。
 */

#include "double_check.h"
#include "JC_LinkedList.h"
#include "JC_LinkedListStructures.h"

#include <stdlib.h>
#include <string.h>

/* ========================================================================== */
/* 拥有模式的元素：内部持有一块堆字符串                                        */
/* ========================================================================== */

typedef struct {
	char* text;
} LlStr;

static int g_clone_calls = 0;
static int g_clone_b_calls = 0;
static int g_delete_calls = 0;
static int g_clone_fail = 0;

static int g_int_clone_calls = 0;
static int g_int_delete_calls = 0;

/* clone 契约：ele 是容器刚浅拷贝好的块，必须原地深拷贝并写满 typeSize。 */
static int ll_str_clone_impl(void* ele) {
	LlStr* e = (LlStr*)ele;

	if (g_clone_fail) return g_clone_fail;
	if (!e->text) return 0;

	{
		size_t n = strlen(e->text) + 1;
		char* copy = (char*)malloc(n);
		if (!copy) return 1;
		memcpy(copy, e->text, n);
		e->text = copy;
	}
	return 0;
}

static int ll_str_clone(void* ele) {
	++g_clone_calls;
	return ll_str_clone_impl(ele);
}

static int ll_str_clone_b(void* ele) {
	++g_clone_b_calls;
	return ll_str_clone_impl(ele);
}

/* delete 契约：只释放元素内部资源，不 free ele 本身。 */
static void ll_str_del_impl(void* ele) {
	LlStr* e = (LlStr*)ele;
	free(e->text);
	e->text = NULL;
}

static void ll_str_del(void* ele) {
	++g_delete_calls;
	ll_str_del_impl(ele);
}

static int int_clone(void* ele) {
	(void)ele;
	++g_int_clone_calls;
	return 0;
}

static void int_del(void* ele) {
	(void)ele;
	++g_int_delete_calls;
}

/* ========================================================================== */
/* 小工具                                                                      */
/* ========================================================================== */

#define CHECK_INT_AT(list, index, expected) do { \
	int _ll_out = -123456789; \
	CHECK(jcll_getAt((list), (index), &_ll_out, NULL) == JC_LL__SUCCESSFUL_OP); \
	CHECK_EQ_INT(_ll_out, (expected)); \
} while (0)

#define CHECK_STR_AT(list, index, expected) do { \
	LlStr _ll_out = { NULL }; \
	CHECK(jcll_getAt((list), (index), &_ll_out, NULL) == JC_LL__SUCCESSFUL_OP); \
	CHECK(_ll_out.text != NULL); \
	if (_ll_out.text) CHECK(strcmp(_ll_out.text, (expected)) == 0); \
	ll_str_del_impl(&_ll_out); \
} while (0)

#define CHECK_STR_FROM(node, expected) do { \
	LlStr _ll_out = { NULL }; \
	CHECK(jcll_getFrom((node), &_ll_out, NULL) == JC_LL__SUCCESSFUL_OP); \
	CHECK(_ll_out.text != NULL); \
	if (_ll_out.text) CHECK(strcmp(_ll_out.text, (expected)) == 0); \
	ll_str_del_impl(&_ll_out); \
} while (0)

/*
 * LinkedList 文档只定义了 JC_LL_FLAG_OWN_ELEMENT，没有 AUTO_SHRINK。
 * AUTO_SHRINK 是 ArrayList 的标签；这里用一个保留位探针验证 LinkedList
 * 把 flags 当作纯位掩码处理（置位、保留、清除都不影响链表行为）。
 */
#define TEST_LL_AUTO_SHRINK_PROBE (1u << 1)
#define TEST_LL_EXTRA_FLAG_PROBE  (1u << 2)

/* ========================================================================== */
/* NULL 实例                                                                   */
/* ========================================================================== */

static void test_null_instance(void) {
	int v = 1;
	int out = 0;
	int st = 0;
	jc_LinkedList list;
	jc_LinkedListNode node;

	CHECK_EQ_INT(jcll_getFlags(NULL), 0);
	CHECK_EQ_INT(jcll_addFlags(NULL, JC_LL_FLAG_OWN_ELEMENT), JC_LL__NULL);
	CHECK_EQ_INT(jcll_clearFlags(NULL, JC_LL_FLAG_OWN_ELEMENT), JC_LL__NULL);
	CHECK_EQ_INT(jcll_setCallback(NULL, int_clone, int_del), JC_LL__NULL);

	jcll_delete(NULL);

	CHECK_EQ_INT(jcll_getLength(NULL), 0);
	CHECK_EQ_INT(jcll_getStatus(NULL), JC_LL__NULL);
	CHECK_EQ_INT(jcll_clear(NULL), JC_LL__NULL);

	/* list 先于出参检查。 */
	CHECK_EQ_INT(jcll_getAt(NULL, 0, &out, NULL), JC_LL__NULL);
	CHECK_EQ_INT(jcll_getAt(NULL, 0, NULL, NULL), JC_LL__NULL);
	CHECK_EQ_INT(jcll_setAt(NULL, 0, &v), JC_LL__NULL);
	CHECK_EQ_INT(jcll_insertAt(NULL, &v, 0), JC_LL__NULL);
	CHECK_EQ_INT(jcll_pushBack(NULL, &v), JC_LL__NULL);
	CHECK_EQ_INT(jcll_pushFront(NULL, &v), JC_LL__NULL);
	CHECK_EQ_INT(jcll_popBack(NULL), JC_LL__NULL);
	CHECK_EQ_INT(jcll_popFront(NULL), JC_LL__NULL);
	CHECK_EQ_INT(jcll_removeAt(NULL, 0), JC_LL__NULL);

	st = 777;
	CHECK(jcll_firstNode(NULL, &st) == NULL);
	CHECK_EQ_INT(st, JC_LL__NULL);
	st = 777;
	CHECK(jcll_lastNode(NULL, &st) == NULL);
	CHECK_EQ_INT(st, JC_LL__NULL);
	CHECK(jcll_firstNode(NULL, NULL) == NULL);
	CHECK(jcll_lastNode(NULL, NULL) == NULL);

	st = 777;
	CHECK(jcll_next(NULL, &st) == NULL);
	CHECK_EQ_INT(st, JC_LL__NULL_NODE);
	st = 777;
	CHECK(jcll_prev(NULL, &st) == NULL);
	CHECK_EQ_INT(st, JC_LL__NULL_NODE);
	CHECK(jcll_next(NULL, NULL) == NULL);
	CHECK(jcll_prev(NULL, NULL) == NULL);

	CHECK_EQ_INT(jcll_getFrom(NULL, &out, NULL), JC_LL__NULL_NODE);
	CHECK_EQ_INT(jcll_getFrom(NULL, NULL, NULL), JC_LL__NULL_NODE);
	CHECK_EQ_INT(jcll_setFor(NULL, &v), JC_LL__NULL_NODE);
	CHECK_EQ_INT(jcll_removeOf(NULL), JC_LL__NULL_NODE);
	CHECK_EQ_INT(jcll_deleteNode(NULL, NULL), JC_LL__NULL_NODE);
	CHECK_EQ_INT(jcll_takeChargeOf(NULL), JC_LL__NULL_NODE);
	CHECK_EQ_INT(jcll_giveChargeTo(NULL, NULL, 0), JC_LL__NULL);

	/* list 非 NULL 时 node 才被检查。 */
	list = jcll_newOf(int);
	CHECK(list != NULL);
	if (list) {
		CHECK_EQ_INT(jcll_pushBack(list, &v), JC_LL__SUCCESSFUL_OP);
		node = jcll_firstNode(list, NULL);
		CHECK(node != NULL);
		CHECK_EQ_INT(jcll_giveChargeTo(NULL, node, 0), JC_LL__NULL);
		CHECK_EQ_INT(jcll_giveChargeTo(list, NULL, 0), JC_LL__NULL_NODE);
		jcll_delete(list);
	}
}

/* ========================================================================== */
/* 构造与异常状态实例                                                          */
/* ========================================================================== */

static void test_construction(void) {
	jc_LinkedList list = jcll_newOf(int);

	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_getStatus(list), JC_LL__AVAILABLE);
	CHECK_EQ_INT(jcll_getLength(list), 0);
	CHECK_EQ_INT(jcll_getFlags(list), 0);

	/* 空链表：header->next == header->prior == header，header->owner == list */
	CHECK(list->header != NULL);
	if (list->header) {
		CHECK(list->header->next == list->header);
		CHECK(list->header->prior == list->header);
		CHECK(list->header->owner == list);
		CHECK(list->header->data == NULL);
	}

	jcll_delete(list);
}

static void test_zero_type_size(void) {
	jc_LinkedList list = jcll_inner_new(0, 0, NULL, NULL);
	int v = 1;
	int out = 0;
	int st = 0;

	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_getStatus(list), JC_LL__INVALID_TYPE_SIZE);
	CHECK_EQ_INT(jcll_getLength(list), 0);
	CHECK(list->header == NULL);   /* 文档：没有哨兵结点 */

	/* 状态不是 AVAILABLE：所有需要实例可用的接口原样返回该状态。 */
	CHECK_EQ_INT(jcll_addFlags(list, 0), JC_LL__INVALID_TYPE_SIZE);
	CHECK_EQ_INT(jcll_addFlags(list, JC_LL_FLAG_OWN_ELEMENT), JC_LL__INVALID_TYPE_SIZE);
	CHECK_EQ_INT(jcll_clear(list), JC_LL__INVALID_TYPE_SIZE);
	CHECK_EQ_INT(jcll_getAt(list, 0, &out, NULL), JC_LL__INVALID_TYPE_SIZE);
	CHECK_EQ_INT(jcll_setAt(list, 0, &v), JC_LL__INVALID_TYPE_SIZE);
	CHECK_EQ_INT(jcll_insertAt(list, &v, 0), JC_LL__INVALID_TYPE_SIZE);
	CHECK_EQ_INT(jcll_pushBack(list, &v), JC_LL__INVALID_TYPE_SIZE);
	CHECK_EQ_INT(jcll_pushFront(list, &v), JC_LL__INVALID_TYPE_SIZE);
	CHECK_EQ_INT(jcll_removeAt(list, 0), JC_LL__INVALID_TYPE_SIZE);
	CHECK_EQ_INT(jcll_popBack(list), JC_LL__INVALID_TYPE_SIZE);
	CHECK_EQ_INT(jcll_popFront(list), JC_LL__INVALID_TYPE_SIZE);

	/* 没有哨兵：firstNode / lastNode 报 NULL_HEADER，而不是 ALREADY_EMPTY。 */
	st = 0;
	CHECK(jcll_firstNode(list, &st) == NULL);
	CHECK_EQ_INT(st, JC_LL__NULL_HEADER);
	st = 0;
	CHECK(jcll_lastNode(list, &st) == NULL);
	CHECK_EQ_INT(st, JC_LL__NULL_HEADER);

	/* clearFlags 文档只检查 NULL，不检查 status。 */
	CHECK_EQ_INT(jcll_clearFlags(list, JC_LL_FLAG_OWN_ELEMENT), JC_LL__SUCCESSFUL_OP);

	CHECK_EQ_INT(jcll_getStatus(list), JC_LL__INVALID_TYPE_SIZE);
	jcll_delete(list);   /* 状态异常也要能安全释放 */
}

static void test_own_without_callbacks(void) {
	jc_LinkedList list;
	int st = 0;

	/* 两个回调都缺 */
	list = jcll_inner_new(sizeof(int), JC_LL_FLAG_OWN_ELEMENT, NULL, NULL);
	CHECK(list != NULL);
	if (list) {
		CHECK_EQ_INT(jcll_getStatus(list), JC_LL__NO_CALLBACK);
		CHECK_EQ_INT(jcll_getFlags(list) & JC_LL_FLAG_OWN_ELEMENT, 0);
		CHECK(list->header == NULL);
		CHECK_EQ_INT(jcll_addFlags(list, JC_LL_FLAG_OWN_ELEMENT), JC_LL__NO_CALLBACK);
		CHECK_EQ_INT(jcll_setCallback(list, int_clone, int_del), JC_LL__NOT_CALLBACK);
		CHECK_EQ_INT(jcll_clear(list), JC_LL__NO_CALLBACK);
		st = 0;
		CHECK(jcll_firstNode(list, &st) == NULL);
		CHECK_EQ_INT(st, JC_LL__NULL_HEADER);
		jcll_delete(list);
	}

	/* 只缺 delete */
	list = jcll_inner_new(sizeof(int), JC_LL_FLAG_OWN_ELEMENT, int_clone, NULL);
	CHECK(list != NULL);
	if (list) {
		CHECK_EQ_INT(jcll_getStatus(list), JC_LL__NO_CALLBACK);
		CHECK_EQ_INT(jcll_getFlags(list) & JC_LL_FLAG_OWN_ELEMENT, 0);
		jcll_delete(list);
	}

	/* 只缺 clone */
	list = jcll_inner_new(sizeof(int), JC_LL_FLAG_OWN_ELEMENT, NULL, int_del);
	CHECK(list != NULL);
	if (list) {
		CHECK_EQ_INT(jcll_getStatus(list), JC_LL__NO_CALLBACK);
		CHECK_EQ_INT(jcll_getFlags(list) & JC_LL_FLAG_OWN_ELEMENT, 0);
		jcll_delete(list);
	}
}

static void test_own_construction(void) {
	jc_LinkedList list = jcll_newOfOwnElement(LlStr, ll_str_clone, ll_str_del);

	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_getStatus(list), JC_LL__AVAILABLE);
	CHECK(jcll_getFlags(list) & JC_LL_FLAG_OWN_ELEMENT);
	CHECK_EQ_INT(jcll_getLength(list), 0);

	jcll_delete(list);
}

/* 用巨大 typeSize 触发内容块分配失败，验证 ALLOCATION_FAILED。 */
static void test_allocation_failed(void) {
	jc_LinkedList list = jcll_inner_new((size_t)-1, 0, NULL, NULL);
	int v = 1;

	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_getStatus(list), JC_LL__AVAILABLE);
	CHECK_EQ_INT(jcll_pushBack(list, &v), JC_LL__ALLOCATION_FAILED);
	CHECK_EQ_INT(jcll_pushFront(list, &v), JC_LL__ALLOCATION_FAILED);
	CHECK_EQ_INT(jcll_insertAt(list, &v, 0), JC_LL__ALLOCATION_FAILED);
	CHECK_EQ_INT(jcll_getLength(list), 0);

	jcll_delete(list);
}

/* ========================================================================== */
/* 标签                                                                        */
/* ========================================================================== */

static void test_flags(void) {
	jc_LinkedList list;
	int a = 1;
	int b = 2;

	list = jcll_newOf(int);
	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_getFlags(list), 0);
	/* 没有回调时追加 OWN_ELEMENT：NO_CALLBACK 且标签不动。 */
	CHECK_EQ_INT(jcll_addFlags(list, JC_LL_FLAG_OWN_ELEMENT), JC_LL__NO_CALLBACK);
	CHECK_EQ_INT(jcll_getFlags(list), 0);

	CHECK_EQ_INT(jcll_addFlags(list, TEST_LL_AUTO_SHRINK_PROBE), JC_LL__SUCCESSFUL_OP);
	CHECK(jcll_getFlags(list) & TEST_LL_AUTO_SHRINK_PROBE);
	CHECK((jcll_getFlags(list) & JC_LL_FLAG_OWN_ELEMENT) == 0);
	CHECK_EQ_INT(jcll_clearFlags(list, TEST_LL_AUTO_SHRINK_PROBE), JC_LL__SUCCESSFUL_OP);
	CHECK((jcll_getFlags(list) & TEST_LL_AUTO_SHRINK_PROBE) == 0);
	/* 重复清除同一个位也是成功。 */
	CHECK_EQ_INT(jcll_clearFlags(list, TEST_LL_AUTO_SHRINK_PROBE), JC_LL__SUCCESSFUL_OP);

	jcll_delete(list);

	/* 构造时给了回调但没有 OWN_ELEMENT 标签：addFlags 可以补上。 */
	g_int_clone_calls = 0;
	g_int_delete_calls = 0;
	list = jcll_inner_new(sizeof(int), 0, int_clone, int_del);
	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_pushBack(list, &a), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_int_clone_calls, 0);   /* 还没开拥有模式 */

	CHECK_EQ_INT(jcll_addFlags(list, JC_LL_FLAG_OWN_ELEMENT), JC_LL__SUCCESSFUL_OP);
	CHECK(jcll_getFlags(list) & JC_LL_FLAG_OWN_ELEMENT);

	/* 文档：对已有结点追加上 OWN_ELEMENT 不会补做深拷贝。
	   所以只有新入链的元素触发 clone。 */
	CHECK_EQ_INT(jcll_pushBack(list, &b), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_int_clone_calls, 1);

	jcll_delete(list);
	CHECK_EQ_INT(g_int_delete_calls, 2);   /* 删除时两个结点都在拥有模式下 */

	/* 清除 OWN_ELEMENT：getFlags 立即反映，原有 clone/del 指针不参与判断。 */
	list = jcll_newOfOwnElement(int, int_clone, int_del);
	CHECK(list != NULL);
	if (list) {
		CHECK(jcll_getFlags(list) & JC_LL_FLAG_OWN_ELEMENT);
		CHECK_EQ_INT(jcll_clearFlags(list, JC_LL_FLAG_OWN_ELEMENT), JC_LL__SUCCESSFUL_OP);
		CHECK((jcll_getFlags(list) & JC_LL_FLAG_OWN_ELEMENT) == 0);
		jcll_delete(list);
	}
}

/* LinkedList 没有 AUTO_SHRINK 标签，这里验证保留位不改变链表行为。 */
static void test_auto_shrink_flag(void) {
	jc_LinkedList list = jcll_newOfWithFlags(int, TEST_LL_AUTO_SHRINK_PROBE);
	int a = 1;
	int b = 2;

	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_getStatus(list), JC_LL__AVAILABLE);
	CHECK_EQ_INT(jcll_getFlags(list), TEST_LL_AUTO_SHRINK_PROBE);

	CHECK_EQ_INT(jcll_pushBack(list, &a), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_pushFront(list, &b), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 2);
	CHECK_EQ_INT(jcll_getFlags(list), TEST_LL_AUTO_SHRINK_PROBE);   /* 增删不改标签 */

	CHECK_EQ_INT(jcll_addFlags(list, TEST_LL_EXTRA_FLAG_PROBE), JC_LL__SUCCESSFUL_OP);
	CHECK(jcll_getFlags(list) & TEST_LL_AUTO_SHRINK_PROBE);
	CHECK(jcll_getFlags(list) & TEST_LL_EXTRA_FLAG_PROBE);

	CHECK_EQ_INT(jcll_popBack(list), JC_LL__SUCCESSFUL_OP);
	CHECK(jcll_getFlags(list) & TEST_LL_AUTO_SHRINK_PROBE);

	CHECK_EQ_INT(jcll_clearFlags(list, TEST_LL_AUTO_SHRINK_PROBE), JC_LL__SUCCESSFUL_OP);
	CHECK((jcll_getFlags(list) & TEST_LL_AUTO_SHRINK_PROBE) == 0);
	CHECK(jcll_getFlags(list) & TEST_LL_EXTRA_FLAG_PROBE);          /* 其它位不受影响 */

	jcll_delete(list);

	/* 与 OWN_ELEMENT 组合：两个位同时保留。 */
	g_int_clone_calls = 0;
	g_int_delete_calls = 0;
	list = jcll_inner_new(sizeof(int),
		JC_LL_FLAG_OWN_ELEMENT | TEST_LL_AUTO_SHRINK_PROBE, int_clone, int_del);
	CHECK(list != NULL);
	if (list) {
		CHECK_EQ_INT(jcll_getStatus(list), JC_LL__AVAILABLE);
		CHECK(jcll_getFlags(list) & JC_LL_FLAG_OWN_ELEMENT);
		CHECK(jcll_getFlags(list) & TEST_LL_AUTO_SHRINK_PROBE);
		CHECK_EQ_INT(jcll_pushBack(list, &a), JC_LL__SUCCESSFUL_OP);
		CHECK_EQ_INT(g_int_clone_calls, 1);
		jcll_delete(list);
		CHECK_EQ_INT(g_int_delete_calls, 1);
	}
}

static void test_set_callback(void) {
	jc_LinkedList list;
	LlStr a = { "aa" };
	LlStr b = { "bb" };

	/* 未开启 OWN_ELEMENT：NOT_CALLBACK（先检查标签，再检查回调）。 */
	list = jcll_newOf(int);
	CHECK(list != NULL);
	if (list) {
		CHECK_EQ_INT(jcll_setCallback(list, int_clone, int_del), JC_LL__NOT_CALLBACK);
		CHECK_EQ_INT(jcll_setCallback(list, NULL, NULL), JC_LL__NOT_CALLBACK);
		jcll_delete(list);
	}

	/* 开启 OWN_ELEMENT：任一回调为 NULL 都是 NO_CALLBACK。 */
	list = jcll_newOfOwnElement(int, int_clone, int_del);
	CHECK(list != NULL);
	if (list) {
		CHECK_EQ_INT(jcll_setCallback(list, NULL, int_del), JC_LL__NO_CALLBACK);
		CHECK_EQ_INT(jcll_setCallback(list, int_clone, NULL), JC_LL__NO_CALLBACK);
		CHECK_EQ_INT(jcll_setCallback(list, int_clone, int_del), JC_LL__SUCCESSFUL_OP);
		jcll_delete(list);
	}

	/* 运行期更换回调：已有结点仍由旧 clone 分配的字符串，内容不受影响；
	   新入链元素走新 clone。 */
	g_clone_calls = 0;
	g_clone_b_calls = 0;
	g_delete_calls = 0;
	g_clone_fail = 0;
	list = jcll_newOfOwnElement(LlStr, ll_str_clone, ll_str_del);
	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_pushBack(list, &a), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_clone_calls, 1);
	CHECK_EQ_INT(g_clone_b_calls, 0);
	CHECK_EQ_INT(g_delete_calls, 0);

	CHECK_EQ_INT(jcll_setCallback(list, ll_str_clone_b, ll_str_del), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_clone_calls, 1);        /* 已有结点没有被重新 clone */
	CHECK_EQ_INT(g_clone_b_calls, 0);
	CHECK_EQ_INT(g_delete_calls, 0);

	CHECK_EQ_INT(jcll_pushBack(list, &b), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_clone_calls, 1);
	CHECK_EQ_INT(g_clone_b_calls, 1);      /* 新元素走新 clone */

	CHECK_STR_AT(list, 0, "aa");           /* copyOut 也走新 clone */
	CHECK_STR_AT(list, 1, "bb");
	CHECK_EQ_INT(g_clone_b_calls, 3);

	jcll_delete(list);
	CHECK_EQ_INT(g_delete_calls, 2);
}

/* ========================================================================== */
/* 状态码字符串                                                                */
/* ========================================================================== */

static void test_status_to_char_array(void) {
	const int codes[] = {
		JC_LL__NULL,
		JC_LL__AVAILABLE,
		JC_LL__INVALID_TYPE_SIZE,
		JC_LL__NULL_HEADER,
		JC_LL__NULL_NODE,
		JC_LL__ALREADY_EMPTY,
		JC_LL__NOT_CALLBACK,
		JC_LL__NO_CALLBACK,
		JC_LL__SUCCESSFUL_OP,
		JC_LL__ALLOCATION_FAILED,
		JC_LL__INDEX_OUT_OF_BOUNDS,
		JC_LL__NULL_RECEIVER,
		JC_LL__NULL_OWNER_LIST,
		JC_LL__NODE_ON_LIST,
		JC_LL__HAS_OWNER,
		JC_LL__IS_HEADER
	};
	size_t i;

	for (i = 0; i < sizeof(codes) / sizeof(codes[0]); ++i) {
		const char* s = jcll_statusToCharArray(codes[i]);
		CHECK(s != NULL);
		if (s) CHECK(strcmp(s, "Unknown status") != 0);
	}

	/* 未知状态首字母大写，精确匹配。 */
	CHECK(jcll_statusToCharArray(0) != NULL);
	if (jcll_statusToCharArray(0)) {
		CHECK(strcmp(jcll_statusToCharArray(0), "Unknown status") == 0);
	}
	CHECK(jcll_statusToCharArray(-12345) != NULL);
	CHECK(jcll_statusToCharArray(2147483647) != NULL);
}

/* ========================================================================== */
/* 生命周期                                                                    */
/* ========================================================================== */

static void test_clear(void) {
	jc_LinkedList list = jcll_newOf(int);
	int a = 1, b = 2, c = 3;
	int st = 0;

	CHECK(list != NULL);
	if (!list) return;

	/* 空链表 clear 也成功。 */
	CHECK_EQ_INT(jcll_clear(list), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 0);

	CHECK_EQ_INT(jcll_pushBack(list, &a), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_pushBack(list, &b), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_pushBack(list, &c), JC_LL__SUCCESSFUL_OP);

	CHECK_EQ_INT(jcll_clear(list), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 0);

	/* 哨兵与环结构保留。 */
	CHECK(list->header != NULL);
	if (list->header) {
		CHECK(list->header->next == list->header);
		CHECK(list->header->prior == list->header);
		CHECK(list->header->owner == list);
	}

	st = 0;
	CHECK(jcll_firstNode(list, &st) == NULL);
	CHECK_EQ_INT(st, JC_LL__ALREADY_EMPTY);

	/* clear 后还能继续使用。 */
	CHECK_EQ_INT(jcll_pushFront(list, &c), JC_LL__SUCCESSFUL_OP);
	CHECK_INT_AT(list, 0, 3);
	CHECK_EQ_INT(jcll_clear(list), JC_LL__SUCCESSFUL_OP);

	jcll_delete(list);
}

static void test_owned_clear_delete(void) {
	jc_LinkedList list;

	/* clear：每个数据结点一次 delete，之后 delete 实例不再触发回调。 */
	g_clone_calls = 0;
	g_delete_calls = 0;
	g_clone_fail = 0;
	list = jcll_newOfOwnElement(LlStr, ll_str_clone, ll_str_del);
	CHECK(list != NULL);
	if (!list) return;

	{
		LlStr a = { "a" };
		LlStr b = { "b" };
		CHECK_EQ_INT(jcll_pushBack(list, &a), JC_LL__SUCCESSFUL_OP);
		CHECK_EQ_INT(jcll_pushBack(list, &b), JC_LL__SUCCESSFUL_OP);
	}
	CHECK_EQ_INT(g_clone_calls, 2);
	CHECK_EQ_INT(g_delete_calls, 0);

	CHECK_EQ_INT(jcll_clear(list), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_delete_calls, 2);
	CHECK_EQ_INT(jcll_getLength(list), 0);

	jcll_delete(list);
	CHECK_EQ_INT(g_delete_calls, 2);

	/* delete 整个链表：每个元素一次 delete。 */
	g_clone_calls = 0;
	g_delete_calls = 0;
	list = jcll_newOfOwnElement(LlStr, ll_str_clone, ll_str_del);
	CHECK(list != NULL);
	if (!list) return;

	{
		LlStr a = { "a" };
		LlStr b = { "b" };
		LlStr c = { "c" };
		CHECK_EQ_INT(jcll_pushBack(list, &a), JC_LL__SUCCESSFUL_OP);
		CHECK_EQ_INT(jcll_pushBack(list, &b), JC_LL__SUCCESSFUL_OP);
		CHECK_EQ_INT(jcll_pushBack(list, &c), JC_LL__SUCCESSFUL_OP);
	}
	CHECK_EQ_INT(g_delete_calls, 0);

	jcll_delete(list);
	CHECK_EQ_INT(g_delete_calls, 3);
}

/* ========================================================================== */
/* 按下标取 / 设                                                               */
/* ========================================================================== */

static void test_get_at(void) {
	jc_LinkedList list = jcll_newOf(int);
	int a = 10, b = 20, c = 30;
	int out = -1;
	void* addr = NULL;

	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_pushBack(list, &a), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_pushBack(list, &b), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_pushBack(list, &c), JC_LL__SUCCESSFUL_OP);

	out = -1;
	addr = NULL;
	CHECK_EQ_INT(jcll_getAt(list, 0, &out, &addr), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(out, 10);
	CHECK(addr != NULL);
	if (addr) CHECK_EQ_INT(*(int*)addr, 10);

	CHECK_EQ_INT(jcll_getAt(list, 2, &out, NULL), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(out, 30);

	/* 只给 addrOut。 */
	addr = NULL;
	CHECK_EQ_INT(jcll_getAt(list, 1, NULL, &addr), JC_LL__SUCCESSFUL_OP);
	CHECK(addr != NULL);
	if (addr) CHECK_EQ_INT(*(int*)addr, 20);

	/* 两个出参都为 NULL。 */
	CHECK_EQ_INT(jcll_getAt(list, 0, NULL, NULL), JC_LL__NULL_RECEIVER);
	/* 越界：index >= count。 */
	CHECK_EQ_INT(jcll_getAt(list, 3, &out, NULL), JC_LL__INDEX_OUT_OF_BOUNDS);
	CHECK_EQ_INT(jcll_getAt(list, (size_t)-1, &out, NULL), JC_LL__INDEX_OUT_OF_BOUNDS);

	/* content 为 NULL 的结点：copyOut 按 typeSize 清零，addrOut 得到 NULL。 */
	CHECK_EQ_INT(jcll_pushBack(list, NULL), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 4);
	out = 0x5a5a5a5a;
	addr = (void*)0x1;
	CHECK_EQ_INT(jcll_getAt(list, 3, &out, &addr), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(out, 0);
	CHECK(addr == NULL);

	jcll_delete(list);
}

static void test_set_at(void) {
	jc_LinkedList list = jcll_newOf(int);
	int a = 1, b = 2, c = 9;
	void* addr = (void*)0x1;

	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_pushBack(list, &a), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_pushBack(list, &b), JC_LL__SUCCESSFUL_OP);

	CHECK_EQ_INT(jcll_setAt(list, 0, &c), JC_LL__SUCCESSFUL_OP);
	CHECK_INT_AT(list, 0, 9);
	CHECK_EQ_INT(jcll_getLength(list), 2);

	/* 越界：index >= count。 */
	CHECK_EQ_INT(jcll_setAt(list, 2, &c), JC_LL__INDEX_OUT_OF_BOUNDS);
	CHECK_EQ_INT(jcll_setAt(list, (size_t)-1, &c), JC_LL__INDEX_OUT_OF_BOUNDS);

	/* content 为 NULL：清空结点内容，结点与长度保留。 */
	CHECK_EQ_INT(jcll_setAt(list, 0, NULL), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 2);
	CHECK_INT_AT(list, 0, 0);
	CHECK_EQ_INT(jcll_getAt(list, 0, NULL, &addr), JC_LL__SUCCESSFUL_OP);
	CHECK(addr == NULL);
	/* 已经为 NULL 时再清一次也成功。 */
	CHECK_EQ_INT(jcll_setAt(list, 0, NULL), JC_LL__SUCCESSFUL_OP);

	/* 清空后仍可重新设置内容。 */
	CHECK_EQ_INT(jcll_setAt(list, 0, &c), JC_LL__SUCCESSFUL_OP);
	CHECK_INT_AT(list, 0, 9);

	jcll_delete(list);
}

/* ========================================================================== */
/* 插入                                                                        */
/* ========================================================================== */

static void test_insert_push(void) {
	jc_LinkedList list = jcll_newOf(int);
	void* addr = NULL;
	int st = 0;

	CHECK(list != NULL);
	if (!list) return;

	/* 头插、尾插、中间插，最终顺序 0,1,2,25,3,4。 */
	CHECK_EQ_INT(jcll_pushBack(list, &(int){ 2 }), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_pushBack(list, &(int){ 3 }), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_pushFront(list, &(int){ 1 }), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_insertAt(list, &(int){ 4 }, 3), JC_LL__SUCCESSFUL_OP);   /* index == count */
	CHECK_EQ_INT(jcll_insertAt(list, &(int){ 0 }, 0), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_insertAt(list, &(int){ 25 }, 3), JC_LL__SUCCESSFUL_OP);

	CHECK_EQ_INT(jcll_getLength(list), 6);
	CHECK_INT_AT(list, 0, 0);
	CHECK_INT_AT(list, 1, 1);
	CHECK_INT_AT(list, 2, 2);
	CHECK_INT_AT(list, 3, 25);
	CHECK_INT_AT(list, 4, 3);
	CHECK_INT_AT(list, 5, 4);

	/* content 允许为 NULL。 */
	CHECK_EQ_INT(jcll_insertAt(list, NULL, 6), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_pushBack(list, NULL), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_pushFront(list, NULL), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 9);
	CHECK_EQ_INT(jcll_getAt(list, 0, NULL, &addr), JC_LL__SUCCESSFUL_OP);
	CHECK(addr == NULL);
	addr = (void*)0x1;
	CHECK_EQ_INT(jcll_getAt(list, 8, NULL, &addr), JC_LL__SUCCESSFUL_OP);
	CHECK(addr == NULL);
	CHECK_INT_AT(list, 1, 0);
	CHECK_INT_AT(list, 6, 4);

	/* index == count 合法，index > count 越界。 */
	CHECK_EQ_INT(jcll_insertAt(list, &(int){ 77 }, 9), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 10);
	CHECK_INT_AT(list, 9, 77);
	CHECK_EQ_INT(jcll_insertAt(list, &(int){ 88 }, 11), JC_LL__INDEX_OUT_OF_BOUNDS);
	CHECK_EQ_INT(jcll_insertAt(list, &(int){ 88 }, (size_t)-1), JC_LL__INDEX_OUT_OF_BOUNDS);
	CHECK_EQ_INT(jcll_getLength(list), 10);

	/* 空链表的插入位置。 */
	jcll_delete(list);
	list = jcll_newOf(int);
	CHECK(list != NULL);
	if (list) {
		CHECK_EQ_INT(jcll_insertAt(list, &(int){ 5 }, 1), JC_LL__INDEX_OUT_OF_BOUNDS);
		CHECK_EQ_INT(jcll_insertAt(list, &(int){ 5 }, 0), JC_LL__SUCCESSFUL_OP);
		CHECK_EQ_INT(jcll_getLength(list), 1);
		st = 0;
		CHECK(jcll_firstNode(list, &st) != NULL);
		CHECK_EQ_INT(st, JC_LL__SUCCESSFUL_OP);
		jcll_delete(list);
	}
}

/* ========================================================================== */
/* 删除 / 弹出                                                                 */
/* ========================================================================== */

static void test_pop_remove(void) {
	jc_LinkedList list = jcll_newOf(int);

	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_pushBack(list, &(int){ 1 }), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_pushBack(list, &(int){ 2 }), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_pushBack(list, &(int){ 3 }), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_pushBack(list, &(int){ 4 }), JC_LL__SUCCESSFUL_OP);

	CHECK_EQ_INT(jcll_popFront(list), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 3);
	CHECK_INT_AT(list, 0, 2);

	CHECK_EQ_INT(jcll_popBack(list), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 2);
	CHECK_INT_AT(list, 1, 3);

	CHECK_EQ_INT(jcll_removeAt(list, 0), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 1);
	CHECK_INT_AT(list, 0, 3);

	CHECK_EQ_INT(jcll_removeAt(list, 1), JC_LL__INDEX_OUT_OF_BOUNDS);
	CHECK_EQ_INT(jcll_removeAt(list, (size_t)-1), JC_LL__INDEX_OUT_OF_BOUNDS);

	/* pop 到空，再 pop 报 ALREADY_EMPTY。 */
	CHECK_EQ_INT(jcll_removeAt(list, 0), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 0);
	CHECK_EQ_INT(jcll_popFront(list), JC_LL__ALREADY_EMPTY);
	CHECK_EQ_INT(jcll_popBack(list), JC_LL__ALREADY_EMPTY);
	CHECK_EQ_INT(jcll_removeAt(list, 0), JC_LL__ALREADY_EMPTY);

	jcll_delete(list);
}

static void test_single_element(void) {
	jc_LinkedList list = jcll_newOf(int);
	int st = 0;
	jc_LinkedListNode first;
	jc_LinkedListNode last;

	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_pushBack(list, &(int){ 5 }), JC_LL__SUCCESSFUL_OP);
	first = jcll_firstNode(list, &st);
	CHECK_EQ_INT(st, JC_LL__SUCCESSFUL_OP);
	last = jcll_lastNode(list, &st);
	CHECK_EQ_INT(st, JC_LL__SUCCESSFUL_OP);
	CHECK(first != NULL);
	CHECK(first == last);

	/* 单结点：next / prev 都返回自己。 */
	CHECK(jcll_next(first, &st) == first);
	CHECK_EQ_INT(st, JC_LL__SUCCESSFUL_OP);
	CHECK(jcll_prev(first, &st) == first);
	CHECK_EQ_INT(st, JC_LL__SUCCESSFUL_OP);

	CHECK_INT_AT(list, 0, 5);
	CHECK_EQ_INT(jcll_setAt(list, 0, &(int){ 6 }), JC_LL__SUCCESSFUL_OP);
	CHECK_INT_AT(list, 0, 6);
	CHECK_EQ_INT(jcll_removeAt(list, 1), JC_LL__INDEX_OUT_OF_BOUNDS);
	CHECK_EQ_INT(jcll_removeAt(list, 0), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 0);

	/* 单结点 popFront 到空。 */
	CHECK_EQ_INT(jcll_pushBack(list, &(int){ 7 }), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_popFront(list), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 0);
	CHECK_EQ_INT(jcll_popFront(list), JC_LL__ALREADY_EMPTY);

	/* 单结点 popBack 到空。 */
	CHECK_EQ_INT(jcll_pushBack(list, &(int){ 8 }), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_popBack(list), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 0);
	CHECK_EQ_INT(jcll_popBack(list), JC_LL__ALREADY_EMPTY);

	CHECK_EQ_INT(jcll_pushFront(list, &(int){ 9 }), JC_LL__SUCCESSFUL_OP);
	CHECK_INT_AT(list, 0, 9);

	jcll_delete(list);
}

/* ========================================================================== */
/* 遍历顺序                                                                    */
/* ========================================================================== */

static void test_traversal(void) {
	jc_LinkedList list = jcll_newOf(int);
	const int expected[] = { -1, 0, 15, 1, 2, 99 };
	int forward[6];
	int backward[6];
	int st = 0;
	size_t i;
	jc_LinkedListNode first;
	jc_LinkedListNode node;

	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_pushBack(list, &(int){ 1 }), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_pushBack(list, &(int){ 2 }), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_pushFront(list, &(int){ 0 }), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_insertAt(list, &(int){ 15 }, 1), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_insertAt(list, &(int){ 99 }, 4), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_insertAt(list, &(int){ -1 }, 0), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 6);

	/* 正向：header->next 开始，next 环绕回第一个数据结点。 */
	first = jcll_firstNode(list, &st);
	CHECK_EQ_INT(st, JC_LL__SUCCESSFUL_OP);
	CHECK(first != NULL);
	node = first;
	for (i = 0; i < 6; ++i) {
		CHECK_EQ_INT(jcll_getFrom(node, &forward[i], NULL), JC_LL__SUCCESSFUL_OP);
		node = jcll_next(node, &st);
		CHECK_EQ_INT(st, JC_LL__SUCCESSFUL_OP);
	}
	CHECK(node == first);              /* 第六次 next 从尾结点环绕回起点 */
	for (i = 0; i < 6; ++i) CHECK_EQ_INT(forward[i], expected[i]);

	/* 反向：header->prior 开始，prev 环绕回最后一个数据结点。 */
	node = jcll_lastNode(list, &st);
	CHECK_EQ_INT(st, JC_LL__SUCCESSFUL_OP);
	CHECK(node != NULL);
	for (i = 0; i < 6; ++i) {
		CHECK_EQ_INT(jcll_getFrom(node, &backward[i], NULL), JC_LL__SUCCESSFUL_OP);
		node = jcll_prev(node, &st);
		CHECK_EQ_INT(st, JC_LL__SUCCESSFUL_OP);
	}
	CHECK(node == jcll_lastNode(list, NULL));
	for (i = 0; i < 6; ++i) CHECK_EQ_INT(backward[i], expected[5 - i]);

	jcll_delete(list);
}

/* ========================================================================== */
/* 结点访问与导航                                                              */
/* ========================================================================== */

static void test_nodes_first_last(void) {
	jc_LinkedList list = jcll_newOf(int);
	jc_LinkedListNode first;
	jc_LinkedListNode last;
	int st = 0;

	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_pushBack(list, &(int){ 1 }), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_pushBack(list, &(int){ 2 }), JC_LL__SUCCESSFUL_OP);

	first = jcll_firstNode(list, &st);
	CHECK_EQ_INT(st, JC_LL__SUCCESSFUL_OP);
	CHECK(first != NULL);
	CHECK(first->owner == list);

	last = jcll_lastNode(list, &st);
	CHECK_EQ_INT(st, JC_LL__SUCCESSFUL_OP);
	CHECK(last != NULL);
	CHECK(last->owner == list);
	CHECK(first != last);

	/* status 允许传 NULL。 */
	CHECK(jcll_firstNode(list, NULL) == first);
	CHECK(jcll_lastNode(list, NULL) == last);

	CHECK_INT_AT(list, 0, 1);
	CHECK_INT_AT(list, 1, 2);

	jcll_delete(list);
}

static void test_next_prev_errors(void) {
	jc_LinkedList list = jcll_newOf(int);
	jc_LinkedListNode first;
	int st = 0;

	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_pushBack(list, &(int){ 1 }), JC_LL__SUCCESSFUL_OP);
	first = jcll_firstNode(list, &st);
	CHECK(first != NULL);

	/* 已脱离链表：owner 为 NULL。 */
	CHECK_EQ_INT(jcll_takeChargeOf(first), JC_LL__SUCCESSFUL_OP);
	st = 0;
	CHECK(jcll_next(first, &st) == NULL);
	CHECK_EQ_INT(st, JC_LL__NULL_OWNER_LIST);
	st = 0;
	CHECK(jcll_prev(first, &st) == NULL);
	CHECK_EQ_INT(st, JC_LL__NULL_OWNER_LIST);
	CHECK(jcll_next(first, NULL) == NULL);
	CHECK(jcll_prev(first, NULL) == NULL);

	CHECK_EQ_INT(jcll_deleteNode(first, NULL), JC_LL__SUCCESSFUL_OP);
	jcll_delete(list);

	/* 链上结点的 status 允许传 NULL。 */
	list = jcll_newOf(int);
	CHECK(list != NULL);
	if (list) {
		CHECK_EQ_INT(jcll_pushBack(list, &(int){ 2 }), JC_LL__SUCCESSFUL_OP);
		first = jcll_firstNode(list, NULL);
		CHECK(first != NULL);
		CHECK(jcll_next(first, NULL) == first);
		CHECK(jcll_prev(first, NULL) == first);
		jcll_delete(list);
	}
}

/* ========================================================================== */
/* 结点内容                                                                    */
/* ========================================================================== */

static void test_get_from_set_for(void) {
	jc_LinkedList list = jcll_newOf(int);
	jc_LinkedListNode first;
	jc_LinkedListNode second;
	jc_LinkedListNode third;
	int out = -1;
	void* addr = NULL;
	int st = 0;

	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_pushBack(list, &(int){ 10 }), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_pushBack(list, &(int){ 20 }), JC_LL__SUCCESSFUL_OP);
	first = jcll_firstNode(list, &st);
	second = jcll_next(first, &st);

	out = -1;
	addr = NULL;
	CHECK_EQ_INT(jcll_getFrom(first, &out, &addr), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(out, 10);
	CHECK(addr != NULL);
	if (addr) CHECK_EQ_INT(*(int*)addr, 10);

	addr = NULL;
	CHECK_EQ_INT(jcll_getFrom(second, NULL, &addr), JC_LL__SUCCESSFUL_OP);
	CHECK(addr != NULL);
	if (addr) CHECK_EQ_INT(*(int*)addr, 20);

	CHECK_EQ_INT(jcll_getFrom(first, NULL, NULL), JC_LL__NULL_RECEIVER);

	/* setFor 正常替换。 */
	CHECK_EQ_INT(jcll_setFor(first, &(int){ 99 }), JC_LL__SUCCESSFUL_OP);
	out = -1;
	CHECK_EQ_INT(jcll_getFrom(first, &out, NULL), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(out, 99);
	CHECK_EQ_INT(jcll_getLength(list), 2);

	/* content 为 NULL：清空该结点内容，结点保留。 */
	CHECK_EQ_INT(jcll_setFor(first, NULL), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 2);
	out = 0x12345678;
	addr = (void*)0x1;
	CHECK_EQ_INT(jcll_getFrom(first, &out, &addr), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(out, 0);
	CHECK(addr == NULL);
	/* 已经是 NULL 时再清一次也成功。 */
	CHECK_EQ_INT(jcll_setFor(first, NULL), JC_LL__SUCCESSFUL_OP);

	/* 链上的 NULL 内容结点。 */
	CHECK_EQ_INT(jcll_pushBack(list, NULL), JC_LL__SUCCESSFUL_OP);
	third = jcll_lastNode(list, &st);
	out = 0x12345678;
	addr = (void*)0x1;
	CHECK_EQ_INT(jcll_getFrom(third, &out, &addr), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(out, 0);
	CHECK(addr == NULL);

	jcll_delete(list);
}

static void test_detached_node_errors(void) {
	jc_LinkedList list = jcll_newOf(int);
	jc_LinkedListNode first;
	int out = 0;
	int st = 0;

	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_pushBack(list, &(int){ 5 }), JC_LL__SUCCESSFUL_OP);
	first = jcll_firstNode(list, &st);
	CHECK(first != NULL);

	CHECK_EQ_INT(jcll_takeChargeOf(first), JC_LL__SUCCESSFUL_OP);
	CHECK(first->owner == NULL);

	CHECK_EQ_INT(jcll_getFrom(first, &out, NULL), JC_LL__NULL_OWNER_LIST);
	CHECK_EQ_INT(jcll_getFrom(first, NULL, NULL), JC_LL__NULL_OWNER_LIST);
	CHECK_EQ_INT(jcll_setFor(first, &(int){ 6 }), JC_LL__NULL_OWNER_LIST);
	CHECK_EQ_INT(jcll_setFor(first, NULL), JC_LL__NULL_OWNER_LIST);
	CHECK_EQ_INT(jcll_removeOf(first), JC_LL__NULL_OWNER_LIST);

	/* 已经脱离时 takeChargeOf 幂等成功。 */
	CHECK_EQ_INT(jcll_takeChargeOf(first), JC_LL__SUCCESSFUL_OP);
	CHECK(first->owner == NULL);

	CHECK_EQ_INT(jcll_deleteNode(first, NULL), JC_LL__SUCCESSFUL_OP);
	jcll_delete(list);
}

/* ========================================================================== */
/* 按结点删除 / 接管                                                           */
/* ========================================================================== */

static void test_remove_of(void) {
	jc_LinkedList list = jcll_newOf(int);
	jc_LinkedListNode first;
	int st = 0;

	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_pushBack(list, &(int){ 1 }), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_pushBack(list, &(int){ 2 }), JC_LL__SUCCESSFUL_OP);

	first = jcll_firstNode(list, &st);
	CHECK(first != NULL);
	CHECK_EQ_INT(jcll_removeOf(first), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 1);
	CHECK_INT_AT(list, 0, 2);

	CHECK_EQ_INT(jcll_removeOf(jcll_firstNode(list, &st)), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 0);

	jcll_delete(list);
}

static void test_take_charge_of(void) {
	jc_LinkedList list = jcll_newOf(int);
	jc_LinkedListNode first;
	int st = 0;

	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_pushBack(list, &(int){ 1 }), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_pushBack(list, &(int){ 2 }), JC_LL__SUCCESSFUL_OP);

	first = jcll_firstNode(list, &st);
	CHECK(first != NULL);
	CHECK_EQ_INT(jcll_takeChargeOf(first), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(list), 1);
	CHECK(first->owner == NULL);
	CHECK(first->data != NULL);
	if (first->data) CHECK_EQ_INT(*(int*)first->data, 1);

	/* 结点内容保持原样，不调用 delete；再次调用幂等。 */
	CHECK_EQ_INT(jcll_takeChargeOf(first), JC_LL__SUCCESSFUL_OP);
	CHECK(first->owner == NULL);
	CHECK_EQ_INT(jcll_getLength(list), 1);

	CHECK_EQ_INT(jcll_deleteNode(first, NULL), JC_LL__SUCCESSFUL_OP);

	/* 剩下的结点仍然正常。 */
	CHECK_EQ_INT(jcll_getLength(list), 1);
	CHECK_INT_AT(list, 0, 2);

	jcll_delete(list);
}

static void test_delete_node(void) {
	jc_LinkedList list = jcll_newOf(int);
	jc_LinkedListNode first;
	int st = 0;

	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_pushBack(list, &(int){ 1 }), JC_LL__SUCCESSFUL_OP);
	first = jcll_firstNode(list, &st);
	CHECK(first != NULL);

	/* 仍挂在链表上：NODE_ON_LIST，不删除。 */
	CHECK_EQ_INT(jcll_deleteNode(first, NULL), JC_LL__NODE_ON_LIST);
	CHECK_EQ_INT(jcll_getLength(list), 1);
	CHECK_EQ_INT(jcll_getFrom(first, &(int){ 0 }, NULL), JC_LL__SUCCESSFUL_OP);

	jcll_delete(list);
}

/* ========================================================================== */
/* 哨兵结点错误                                                                */
/* ========================================================================== */

static void test_header_node_errors(void) {
	jc_LinkedList list = jcll_newOf(int);
	jc_LinkedListNode header;
	int st = 0;

	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_pushBack(list, &(int){ 1 }), JC_LL__SUCCESSFUL_OP);
	header = list->header;
	CHECK(header != NULL);

	/* getFrom 先检查哨兵，再检查出参。 */
	CHECK_EQ_INT(jcll_getFrom(header, &(int){ 0 }, NULL), JC_LL__IS_HEADER);
	CHECK_EQ_INT(jcll_getFrom(header, NULL, NULL), JC_LL__IS_HEADER);
	CHECK_EQ_INT(jcll_setFor(header, &(int){ 2 }), JC_LL__IS_HEADER);
	CHECK_EQ_INT(jcll_setFor(header, NULL), JC_LL__IS_HEADER);
	CHECK_EQ_INT(jcll_removeOf(header), JC_LL__IS_HEADER);
	CHECK_EQ_INT(jcll_takeChargeOf(header), JC_LL__IS_HEADER);

	/* 以上调用都不能破坏链表。 */
	CHECK_EQ_INT(jcll_getLength(list), 1);
	st = 0;
	CHECK(jcll_firstNode(list, &st) != NULL);
	CHECK_EQ_INT(st, JC_LL__SUCCESSFUL_OP);
	CHECK_INT_AT(list, 0, 1);
	CHECK(header->owner == list);
	CHECK(header->next != header);

	jcll_delete(list);
}

/* ========================================================================== */
/* 归还结点                                                                    */
/* ========================================================================== */

static void test_give_charge_to(void) {
	jc_LinkedList a = jcll_newOf(int);
	jc_LinkedList b = jcll_newOf(int);
	jc_LinkedList bad;
	jc_LinkedListNode node;
	int st = 0;

	CHECK(a != NULL);
	CHECK(b != NULL);
	if (!a || !b) {
		jcll_delete(a);
		jcll_delete(b);
		return;
	}

	CHECK_EQ_INT(jcll_pushBack(a, &(int){ 1 }), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_pushBack(a, &(int){ 2 }), JC_LL__SUCCESSFUL_OP);

	node = jcll_firstNode(a, &st);
	CHECK(node != NULL);

	/* 已属于另一个链表。 */
	CHECK_EQ_INT(jcll_giveChargeTo(b, node, 0), JC_LL__NODE_ON_LIST);
	/* 已属于本链表：直接成功，不重复挂接。 */
	CHECK_EQ_INT(jcll_giveChargeTo(a, node, 0), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(a), 2);

	/* 状态不是 AVAILABLE 的实例。 */
	bad = jcll_inner_new(0, 0, NULL, NULL);
	CHECK(bad != NULL);
	if (bad) {
		CHECK_EQ_INT(jcll_giveChargeTo(bad, node, 0), JC_LL__INVALID_TYPE_SIZE);
		jcll_delete(bad);
	}

	/* 摘下后按中间位置挂回：当前 [1,2]，先拿掉 1，再补一个 3 => [2,3]，
	   然后把 1 插到 index 1 => [2,1,3]。 */
	CHECK_EQ_INT(jcll_takeChargeOf(node), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(a), 1);
	CHECK_EQ_INT(jcll_pushBack(a, &(int){ 3 }), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_giveChargeTo(a, node, 1), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(a), 3);
	CHECK_INT_AT(a, 0, 2);
	CHECK_INT_AT(a, 1, 1);
	CHECK_INT_AT(a, 2, 3);
	CHECK(node->owner == a);

	/* 越界：index > count；失败时不能修改链表或 node。 */
	CHECK_EQ_INT(jcll_takeChargeOf(node), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(a), 2);
	CHECK(node->owner == NULL);
	CHECK_EQ_INT(jcll_giveChargeTo(a, node, 3), JC_LL__INDEX_OUT_OF_BOUNDS);
	CHECK_EQ_INT(jcll_getLength(a), 2);
	CHECK(node->owner == NULL);

	/* index == count 合法：挂到尾部。 */
	CHECK_EQ_INT(jcll_giveChargeTo(a, node, jcll_getLength(a)), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(a), 3);
	CHECK_INT_AT(a, 2, 1);

	/* 挂到头部。 */
	CHECK_EQ_INT(jcll_takeChargeOf(node), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_giveChargeTo(a, node, 0), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getLength(a), 3);
	CHECK_INT_AT(a, 0, 1);
	CHECK_INT_AT(a, 1, 2);

	jcll_delete(a);
	jcll_delete(b);
}

/* ========================================================================== */
/* 拥有模式：入链 / 出链回调时机                                               */
/* ========================================================================== */

static void test_owned_insert_get(void) {
	jc_LinkedList list;
	LlStr a = { "hello" };
	LlStr out = { NULL };
	void* addr = NULL;
	jc_LinkedListNode first;
	int st = 0;

	g_clone_calls = 0;
	g_clone_b_calls = 0;
	g_delete_calls = 0;
	g_clone_fail = 0;

	list = jcll_newOfOwnElement(LlStr, ll_str_clone, ll_str_del);
	CHECK(list != NULL);
	if (!list) return;

	/* 入链立即 clone 一次。 */
	CHECK_EQ_INT(jcll_pushBack(list, &a), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_clone_calls, 1);
	CHECK_EQ_INT(g_delete_calls, 0);
	CHECK_EQ_INT(jcll_getLength(list), 1);
	CHECK(strcmp(a.text, "hello") == 0);   /* 调用方的源内容不变 */

	/* 拥有模式 copyOut：临时块 clone 后拷贝指针，得到独立副本。 */
	CHECK_EQ_INT(jcll_getAt(list, 0, &out, &addr), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_clone_calls, 2);
	CHECK_EQ_INT(g_delete_calls, 0);
	CHECK(out.text != NULL);
	CHECK(addr != NULL);
	if (out.text && addr) {
		CHECK(strcmp(out.text, "hello") == 0);
		CHECK(out.text != ((LlStr*)addr)->text);
	}
	ll_str_del_impl(&out);
	CHECK_EQ_INT(g_delete_calls, 0);       /* 手动释放副本不算链表回调 */

	first = jcll_firstNode(list, &st);
	CHECK(first != NULL);

	out.text = NULL;
	CHECK_EQ_INT(jcll_getFrom(first, &out, NULL), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_clone_calls, 3);
	CHECK(out.text != NULL);
	if (out.text) CHECK(strcmp(out.text, "hello") == 0);
	ll_str_del_impl(&out);

	CHECK_EQ_INT(jcll_getFrom(first, NULL, NULL), JC_LL__NULL_RECEIVER);

	/* 删除链表：只有一个元素，delete 恰好一次。 */
	jcll_delete(list);
	CHECK_EQ_INT(g_delete_calls, 1);
}

static void test_owned_pop_remove(void) {
	jc_LinkedList list;
	jc_LinkedListNode first;
	LlStr a = { "a" };
	LlStr b = { "b" };
	LlStr c = { "c" };

	g_clone_calls = 0;
	g_delete_calls = 0;
	g_clone_fail = 0;

	list = jcll_newOfOwnElement(LlStr, ll_str_clone, ll_str_del);
	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_pushBack(list, &a), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_pushBack(list, &b), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_pushBack(list, &c), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_clone_calls, 3);
	CHECK_EQ_INT(g_delete_calls, 0);

	/* 出链立即 delete，与 clone 次数无关。 */
	CHECK_EQ_INT(jcll_popFront(list), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_delete_calls, 1);
	CHECK_EQ_INT(jcll_getLength(list), 2);
	CHECK_STR_AT(list, 0, "b");
	CHECK_EQ_INT(g_delete_calls, 1);

	CHECK_EQ_INT(jcll_popBack(list), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_delete_calls, 2);
	CHECK_EQ_INT(jcll_getLength(list), 1);

	CHECK_EQ_INT(jcll_removeAt(list, 0), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_delete_calls, 3);
	CHECK_EQ_INT(jcll_getLength(list), 0);

	CHECK_EQ_INT(jcll_popFront(list), JC_LL__ALREADY_EMPTY);
	CHECK_EQ_INT(jcll_popBack(list), JC_LL__ALREADY_EMPTY);

	/* removeOf 也走 delete。 */
	CHECK_EQ_INT(jcll_pushBack(list, &a), JC_LL__SUCCESSFUL_OP);
	first = jcll_firstNode(list, NULL);
	CHECK_EQ_INT(jcll_removeOf(first), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_delete_calls, 4);
	CHECK_EQ_INT(jcll_getLength(list), 0);

	jcll_delete(list);
	CHECK_EQ_INT(g_delete_calls, 4);
}

static void test_owned_set(void) {
	jc_LinkedList list;
	jc_LinkedListNode first;
	LlStr one = { "one" };
	LlStr two = { "two" };
	LlStr three = { "three" };
	LlStr out = { (char*)"sentinel" };
	void* addr = (void*)0x1;

	g_clone_calls = 0;
	g_delete_calls = 0;
	g_clone_fail = 0;

	list = jcll_newOfOwnElement(LlStr, ll_str_clone, ll_str_del);
	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_pushBack(list, &one), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_clone_calls, 1);
	CHECK_EQ_INT(g_delete_calls, 0);

	/* setAt：先 clone 新内容，成功后才 delete 旧内容。 */
	CHECK_EQ_INT(jcll_setAt(list, 0, &two), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_clone_calls, 2);
	CHECK_EQ_INT(g_delete_calls, 1);
	CHECK_STR_AT(list, 0, "two");

	/* content 为 NULL：delete 旧内容，data 置 NULL。 */
	CHECK_EQ_INT(jcll_setAt(list, 0, NULL), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_delete_calls, 2);
	CHECK_EQ_INT(jcll_getLength(list), 1);
	CHECK_EQ_INT(jcll_getAt(list, 0, &out, &addr), JC_LL__SUCCESSFUL_OP);
	CHECK(out.text == NULL);
	CHECK(addr == NULL);

	/* setFor 同样：先 clone，再替换。 */
	first = jcll_firstNode(list, NULL);
	CHECK(first != NULL);
	CHECK_EQ_INT(jcll_setFor(first, &three), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_delete_calls, 2);       /* 旧 data 为 NULL，不调用 delete */
	CHECK_STR_FROM(first, "three");

	CHECK_EQ_INT(jcll_setFor(first, NULL), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_delete_calls, 3);
	CHECK_EQ_INT(jcll_getFrom(first, &out, &addr), JC_LL__SUCCESSFUL_OP);
	CHECK(out.text == NULL);
	CHECK(addr == NULL);

	jcll_delete(list);
	CHECK_EQ_INT(g_delete_calls, 3);
}

static void test_owned_clone_failure(void) {
	jc_LinkedList list;
	jc_LinkedListNode first;
	LlStr a = { "a" };
	LlStr b = { "b" };
	LlStr out = { NULL };

	g_clone_calls = 0;
	g_delete_calls = 0;
	g_clone_fail = 0;

	list = jcll_newOfOwnElement(LlStr, ll_str_clone, ll_str_del);
	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_pushBack(list, &a), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_clone_calls, 1);
	CHECK_EQ_INT(g_delete_calls, 0);

	/* 入链 clone 失败：返回 clone 的错误码，长度不变，不调用 delete。 */
	g_clone_fail = 55;
	CHECK_EQ_INT(jcll_pushBack(list, &b), 55);
	CHECK_EQ_INT(jcll_pushFront(list, &b), 55);
	CHECK_EQ_INT(jcll_insertAt(list, &b, 1), 55);
	CHECK_EQ_INT(jcll_getLength(list), 1);
	CHECK_EQ_INT(g_clone_calls, 4);
	CHECK_EQ_INT(g_delete_calls, 0);

	/* 取内容时 clone 失败：原结点内容不动，出参不被写入。 */
	CHECK_EQ_INT(jcll_getAt(list, 0, &out, NULL), 55);
	CHECK(out.text == NULL);
	first = jcll_firstNode(list, NULL);
	CHECK(first != NULL);
	CHECK_EQ_INT(jcll_getFrom(first, &out, NULL), 55);
	CHECK(out.text == NULL);

	/* 替换内容时 clone 失败：旧内容一个字节都不动。 */
	CHECK_EQ_INT(jcll_setAt(list, 0, &b), 55);
	CHECK_EQ_INT(jcll_setFor(first, &b), 55);
	CHECK_EQ_INT(g_delete_calls, 0);
	CHECK_EQ_INT(jcll_getLength(list), 1);

	g_clone_fail = 0;
	CHECK_STR_AT(list, 0, "a");

	jcll_delete(list);
	CHECK_EQ_INT(g_delete_calls, 1);
}

static void test_owned_clear_flags(void) {
	jc_LinkedList list;
	LlStr a = { "keep" };
	void* addr = NULL;
	char* inner = NULL;

	g_clone_calls = 0;
	g_delete_calls = 0;
	g_clone_fail = 0;

	list = jcll_newOfOwnElement(LlStr, ll_str_clone, ll_str_del);
	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_pushBack(list, &a), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getAt(list, 0, NULL, &addr), JC_LL__SUCCESSFUL_OP);
	CHECK(addr != NULL);
	if (addr) {
		inner = ((LlStr*)addr)->text;
		CHECK(inner != NULL);
		if (inner) CHECK(strcmp(inner, "keep") == 0);
	}

	/* 清掉 OWN_ELEMENT：之后出链不再调用 delete。 */
	CHECK_EQ_INT(jcll_clearFlags(list, JC_LL_FLAG_OWN_ELEMENT), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcll_getFlags(list) & JC_LL_FLAG_OWN_ELEMENT, 0);

	g_delete_calls = 0;
	jcll_delete(list);
	CHECK_EQ_INT(g_delete_calls, 0);       /* 文档：内部资源不再由 delete 释放 */

	/* 测试自行回收这块按文档约定已交给调用方的内存。 */
	free(inner);
}

static void test_owned_take_charge(void) {
	jc_LinkedList list;
	jc_LinkedListNode first;
	LlStr a = { "detach" };
	int st = 0;

	g_clone_calls = 0;
	g_delete_calls = 0;
	g_clone_fail = 0;

	list = jcll_newOfOwnElement(LlStr, ll_str_clone, ll_str_del);
	CHECK(list != NULL);
	if (!list) return;

	CHECK_EQ_INT(jcll_pushBack(list, &a), JC_LL__SUCCESSFUL_OP);
	first = jcll_firstNode(list, &st);
	CHECK(first != NULL);

	/* 接管：只摘链，不调用 delete，内容保持原样。 */
	CHECK_EQ_INT(jcll_takeChargeOf(first), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_delete_calls, 0);
	CHECK_EQ_INT(jcll_getLength(list), 0);
	CHECK(first->owner == NULL);
	CHECK(first->data != NULL);
	if (first->data) {
		CHECK(strcmp(((LlStr*)first->data)->text, "detach") == 0);
	}
	st = 0;
	CHECK(jcll_next(first, &st) == NULL);
	CHECK_EQ_INT(st, JC_LL__NULL_OWNER_LIST);

	/* 幂等。 */
	CHECK_EQ_INT(jcll_takeChargeOf(first), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_delete_calls, 0);

	/* 游离结点由调用方用 deleteNode + delete 回调释放。 */
	CHECK_EQ_INT(jcll_deleteNode(first, ll_str_del), JC_LL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_delete_calls, 1);

	jcll_delete(list);
	CHECK_EQ_INT(g_delete_calls, 1);
}

/* ========================================================================== */
/* main                                                                        */
/* ========================================================================== */

int main(void) {
	dc_start();

	test_null_instance();

	test_construction();
	test_zero_type_size();
	test_own_without_callbacks();
	test_own_construction();
	test_allocation_failed();

	test_flags();
	test_auto_shrink_flag();
	test_set_callback();

	test_status_to_char_array();

	test_clear();
	test_owned_clear_delete();

	test_get_at();
	test_set_at();

	test_insert_push();
	test_pop_remove();
	test_single_element();
	test_traversal();

	test_nodes_first_last();
	test_next_prev_errors();
	test_get_from_set_for();
	test_detached_node_errors();
	test_remove_of();
	test_take_charge_of();
	test_delete_node();
	test_header_node_errors();
	test_give_charge_to();

	test_owned_insert_get();
	test_owned_pop_remove();
	test_owned_set();
	test_owned_clone_failure();
	test_owned_clear_flags();
	test_owned_take_charge();

	return dc_report("LinkedList");
}
