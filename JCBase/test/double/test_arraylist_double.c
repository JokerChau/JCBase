/*
 * ArrayList 独立测试（按 docs/ArrayList.md 的语义断言，不参考 test_arraylist.c 的用例）
 *
 * 与 0.26.19 实际 API 的两处文档差异（测试按头文件 / 实现编译，断言按文档语义）：
 *   1. docs/ArrayList.md 的“回调契约”把 clone 写成 (void* dst, const void* src)，
 *      而 JC_ArrayListSrc.h 实际为 int (*jcal_cloneFn)(void* elem)，实现是“原地深化”：
 *      容器已把源元素浅拷贝进 dst，clone 需要在 dst 内把资源换成独立副本。
 *   2. 文档示例写成 jcal_pushBack(&list, ...) / jcal_getAt(&list, ...)，
 *      但原型参数是 JC_ArrayList*（即句柄本身），不是 JC_ArrayList**；
 *      本测试按原型直接传 list。
 */

#include "double_check.h"
#include "../JCBase/JC_ArrayList.h"

#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define UNKNOWN_STATUS "unknown status"

/* 拥有模式的元素：内部持有一个 int*，clone 负责深拷贝，delete 负责释放内部资源 */
typedef struct {
	int* v;
} IntBox;

static int g_clone_calls;
static int g_del_calls;
static int g_del_alt_calls;
static int g_clone_fail;
static int g_clone_fail_code;

static void counters_reset(void) {
	g_clone_calls = 0;
	g_del_calls = 0;
	g_del_alt_calls = 0;
	g_clone_fail = 0;
	g_clone_fail_code = 0;
}

/* 单参原地深拷贝：elem 里的 v 是容器刚才浅拷贝进来的源指针 */
static int box_clone(void* elem) {
	IntBox* b = (IntBox*)elem;
	int* nv;

	++g_clone_calls;
	if (g_clone_fail) {
		int rc = g_clone_fail_code;
		g_clone_fail = 0;
		return rc;
	}

	nv = (int*)malloc(sizeof(int));
	if (!nv) return 1;
	*nv = *b->v;
	b->v = nv;
	return 0;
}

static void box_del(void* elem) {
	IntBox* b = (IntBox*)elem;
	++g_del_calls;
	free(b->v);
	b->v = NULL;
}

static void box_del_alt(void* elem) {
	IntBox* b = (IntBox*)elem;
	++g_del_alt_calls;
	free(b->v);
	b->v = NULL;
}

static jc_ArrayList new_owned(void) {
	counters_reset();
	return jcal_newOfOwnElement(IntBox, box_clone, box_del);
}

static int push_box(jc_ArrayList list, int value) {
	int raw = value;
	IntBox src;
	src.v = &raw;
	return jcal_pushBack(list, &src);
}

static int set_box(jc_ArrayList list, size_t index, int value) {
	int raw = value;
	IntBox src;
	src.v = &raw;
	return jcal_setAt(list, index, &src);
}

static int insert_box(jc_ArrayList list, size_t index, int value) {
	int raw = value;
	IntBox src;
	src.v = &raw;
	return jcal_insertAt(list, &src, index);
}

static int own_value_at(jc_ArrayList list, size_t index) {
	void* addr = NULL;
	if (jcal_getAt(list, index, NULL, &addr) != JC_AL__SUCCESSFUL_OP || !addr)
		return INT_MIN;
	return *((const IntBox*)addr)->v;
}

static int* own_payload(jc_ArrayList list, size_t index) {
	void* addr = NULL;
	if (jcal_getAt(list, index, NULL, &addr) != JC_AL__SUCCESSFUL_OP || !addr)
		return NULL;
	return ((IntBox*)addr)->v;
}

static int byte_value_at(jc_ArrayList list, size_t index) {
	int out = INT_MIN;
	if (jcal_getAt(list, index, &out, NULL) != JC_AL__SUCCESSFUL_OP)
		return INT_MIN;
	return out;
}

/* ========================================================================== */
/* 构造                                                                        */
/* ========================================================================== */
static void test_construction(void) {
	jc_ArrayList plain = jcal_newOf(int);
	CHECK(plain != NULL);
	CHECK_EQ_INT(jcal_getStatus(plain), JC_AL__AVAILABLE);
	CHECK_EQ_INT(jcal_getFlags(plain), 0);
	CHECK_EQ_INT(jcal_getLength(plain), 0);
	CHECK_EQ_INT(jcal_getMaxLength(plain), 0);
	jcal_delete(plain);

	jc_ArrayList flagged = jcal_newOfWithFlags(int, JC_AL_FLAG_AUTO_SHRINK);
	CHECK(flagged != NULL);
	CHECK_EQ_INT(jcal_getStatus(flagged), JC_AL__AVAILABLE);
	CHECK(jcal_getFlags(flagged) & JC_AL_FLAG_AUTO_SHRINK);
	CHECK_EQ_INT(jcal_getFlags(flagged) & JC_AL_FLAG_OWN_ELEMENT, 0);
	CHECK_EQ_INT(jcal_getLength(flagged), 0);
	jcal_delete(flagged);

	jc_ArrayList autoList = jcal_newOfAutoShrink(int);
	CHECK(autoList != NULL);
	CHECK_EQ_INT(jcal_getStatus(autoList), JC_AL__AVAILABLE);
	CHECK(jcal_getFlags(autoList) & JC_AL_FLAG_AUTO_SHRINK);
	jcal_delete(autoList);

	/* 宏只传 flags，不给回调：OWN 必须被清掉且状态为 NO_CALLBACK */
	jc_ArrayList badOwn = jcal_newOfWithFlags(int, JC_AL_FLAG_OWN_ELEMENT);
	CHECK(badOwn != NULL);
	CHECK_EQ_INT(jcal_getStatus(badOwn), JC_AL__NO_CALLBACK);
	CHECK_EQ_INT(jcal_getFlags(badOwn) & JC_AL_FLAG_OWN_ELEMENT, 0);
	jcal_delete(badOwn);

	jc_ArrayList noClone = jcal_inner_new(sizeof(int), JC_AL_FLAG_OWN_ELEMENT, NULL, box_del);
	CHECK(noClone != NULL);
	CHECK_EQ_INT(jcal_getStatus(noClone), JC_AL__NO_CALLBACK);
	CHECK_EQ_INT(jcal_getFlags(noClone) & JC_AL_FLAG_OWN_ELEMENT, 0);
	jcal_delete(noClone);

	jc_ArrayList noDel = jcal_inner_new(sizeof(int), JC_AL_FLAG_OWN_ELEMENT, box_clone, NULL);
	CHECK(noDel != NULL);
	CHECK_EQ_INT(jcal_getStatus(noDel), JC_AL__NO_CALLBACK);
	CHECK_EQ_INT(jcal_getFlags(noDel) & JC_AL_FLAG_OWN_ELEMENT, 0);
	jcal_delete(noDel);

	/* sizeType == 0：状态 INVALID_TYPE_SIZE，其余字段照常初始化 */
	jc_ArrayList badType = jcal_inner_new(0, 0, NULL, NULL);
	CHECK(badType != NULL);
	CHECK_EQ_INT(jcal_getStatus(badType), JC_AL__INVALID_TYPE_SIZE);
	CHECK_EQ_INT(jcal_getLength(badType), 0);
	CHECK_EQ_INT(jcal_getMaxLength(badType), 0);
	jcal_delete(badType);

	jc_ArrayList badTypeOwn = jcal_inner_new(0, JC_AL_FLAG_OWN_ELEMENT, box_clone, box_del);
	CHECK(badTypeOwn != NULL);
	CHECK_EQ_INT(jcal_getStatus(badTypeOwn), JC_AL__INVALID_TYPE_SIZE);
	jcal_delete(badTypeOwn);

	/* jcal_newOfOwnElement：状态、标签、初始字段；构造不触发任何回调 */
	counters_reset();
	jc_ArrayList owned = jcal_newOfOwnElement(IntBox, box_clone, box_del);
	CHECK(owned != NULL);
	CHECK_EQ_INT(jcal_getStatus(owned), JC_AL__AVAILABLE);
	CHECK(jcal_getFlags(owned) & JC_AL_FLAG_OWN_ELEMENT);
	CHECK_EQ_INT(jcal_getFlags(owned) & JC_AL_FLAG_AUTO_SHRINK, 0);
	CHECK_EQ_INT(jcal_getLength(owned), 0);
	CHECK_EQ_INT(jcal_getMaxLength(owned), 0);
	CHECK_EQ_INT(g_clone_calls, 0);
	CHECK_EQ_INT(g_del_calls, 0);
	jcal_delete(owned);
	CHECK_EQ_INT(g_del_calls, 0);
}

/* ========================================================================== */
/* 标签与回调                                                                  */
/* ========================================================================== */
static void test_flags_and_callbacks(void) {
	CHECK_EQ_INT(jcal_getFlags(NULL), 0);
	CHECK_EQ_INT(jcal_addFlags(NULL, JC_AL_FLAG_AUTO_SHRINK), JC_AL__NULL);
	CHECK_EQ_INT(jcal_clearFlags(NULL, JC_AL_FLAG_AUTO_SHRINK), JC_AL__NULL);
	CHECK_EQ_INT(jcal_setCallback(NULL, box_clone, box_del), JC_AL__NULL);

	jc_ArrayList list = jcal_newOf(int);
	CHECK_EQ_INT(jcal_addFlags(list, JC_AL_FLAG_AUTO_SHRINK), JC_AL__SUCCESSFUL_OP);
	CHECK(jcal_getFlags(list) & JC_AL_FLAG_AUTO_SHRINK);
	CHECK_EQ_INT(jcal_addFlags(list, JC_AL_FLAG_AUTO_SHRINK), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_addFlags(list, JC_AL_FLAG_OWN_ELEMENT), JC_AL__NO_CALLBACK);
	CHECK_EQ_INT(jcal_getFlags(list) & JC_AL_FLAG_OWN_ELEMENT, 0);
	CHECK_EQ_INT(jcal_clearFlags(list, JC_AL_FLAG_AUTO_SHRINK), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getFlags(list) & JC_AL_FLAG_AUTO_SHRINK, 0);
	CHECK_EQ_INT(jcal_clearFlags(list, JC_AL_FLAG_AUTO_SHRINK), JC_AL__SUCCESSFUL_OP);
	jcal_delete(list);

	/* 未开启拥有模式时不允许设置回调 */
	jc_ArrayList plain = jcal_newOf(int);
	CHECK_EQ_INT(jcal_setCallback(plain, box_clone, box_del), JC_AL__NOT_CALLBACK);
	jcal_delete(plain);

	/* 状态非 AVAILABLE：addFlags 返回该状态 */
	jc_ArrayList badType = jcal_inner_new(0, 0, NULL, NULL);
	CHECK_EQ_INT(jcal_addFlags(badType, JC_AL_FLAG_AUTO_SHRINK), JC_AL__INVALID_TYPE_SIZE);
	jcal_delete(badType);

	/* 实例带 clone/del 但未开 OWN：addFlags(OWN) 成功，且不补做深拷贝，
	 * 已有元素在析构时被当作“拥有”处理（文档明确提示的语义）。 */
	counters_reset();
	jc_ArrayList latent = jcal_inner_new(sizeof(IntBox), 0, box_clone, box_del);
	CHECK(latent != NULL);
	CHECK_EQ_INT(jcal_getStatus(latent), JC_AL__AVAILABLE);
	CHECK_EQ_INT(jcal_getFlags(latent) & JC_AL_FLAG_OWN_ELEMENT, 0);
	int* heap = (int*)malloc(sizeof(int));
	CHECK(heap != NULL);
	if (heap) *heap = 77;
	IntBox src;
	src.v = heap;
	CHECK_EQ_INT(jcal_pushBack(latent, &src), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_clone_calls, 0);
	CHECK_EQ_INT(g_del_calls, 0);
	CHECK_EQ_INT(jcal_addFlags(latent, JC_AL_FLAG_OWN_ELEMENT), JC_AL__SUCCESSFUL_OP);
	CHECK(jcal_getFlags(latent) & JC_AL_FLAG_OWN_ELEMENT);
	CHECK_EQ_INT(jcal_getLength(latent), 1);
	jcal_delete(latent);
	CHECK_EQ_INT(g_del_calls, 1);

	/* clearFlags 放弃所有权：已有元素不再由 delete 回调释放 */
	counters_reset();
	jc_ArrayList owned = jcal_newOfOwnElement(IntBox, box_clone, box_del);
	CHECK(owned != NULL);
	CHECK_EQ_INT(push_box(owned, 5), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_clone_calls, 1);
	CHECK_EQ_INT(jcal_clearFlags(owned, JC_AL_FLAG_OWN_ELEMENT), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getFlags(owned) & JC_AL_FLAG_OWN_ELEMENT, 0);
	void* addr = NULL;
	CHECK_EQ_INT(jcal_getAt(owned, 0, NULL, &addr), JC_AL__SUCCESSFUL_OP);
	CHECK(addr != NULL);
	if (addr) {
		IntBox* b = (IntBox*)addr;
		free(b->v); /* 容器已放弃所有权，由测试自行回收，避免泄漏 */
		b->v = NULL;
	}
	jcal_delete(owned);
	CHECK_EQ_INT(g_del_calls, 0);

	/* setCallback：任一回调为 NULL 返回 NO_CALLBACK；替换只改字段，不重处理已有元素。
	 * 文档提示“已有元素仍由旧回调分配，新旧回调在分配方式上必须兼容”：
	 * 旧元素最终由替换后的 del 释放，所以这里旧 del 不应被调用，新 del 收到 2 个元素。 */
	counters_reset();
	jc_ArrayList swap = jcal_newOfOwnElement(IntBox, box_clone, box_del);
	CHECK(swap != NULL);
	CHECK_EQ_INT(push_box(swap, 1), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_setCallback(swap, box_clone, NULL), JC_AL__NO_CALLBACK);
	CHECK_EQ_INT(jcal_setCallback(swap, NULL, box_del_alt), JC_AL__NO_CALLBACK);
	CHECK(jcal_getFlags(swap) & JC_AL_FLAG_OWN_ELEMENT);
	CHECK_EQ_INT(jcal_setCallback(swap, box_clone, box_del_alt), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(push_box(swap, 2), JC_AL__SUCCESSFUL_OP);
	jcal_delete(swap);
	CHECK_EQ_INT(g_del_calls, 0);
	CHECK_EQ_INT(g_del_alt_calls, 2);
}

/* ========================================================================== */
/* 生命周期与非法状态                                                          */
/* ========================================================================== */
static void test_lifecycle_and_invalid_status(void) {
	jcal_delete(NULL);
	CHECK_EQ_INT(jcal_getStatus(NULL), JC_AL__NULL);
	CHECK_EQ_INT(jcal_getLength(NULL), 0);
	CHECK_EQ_INT(jcal_getMaxLength(NULL), 0);

	jc_ArrayList bad = jcal_inner_new(0, 0, NULL, NULL);
	int out = 0;
	int a = 1;
	CHECK_EQ_INT(jcal_getAt(bad, 0, &out, NULL), JC_AL__INVALID_TYPE_SIZE);
	CHECK_EQ_INT(jcal_setAt(bad, 0, &a), JC_AL__INVALID_TYPE_SIZE);
	CHECK_EQ_INT(jcal_insertAt(bad, &a, 0), JC_AL__INVALID_TYPE_SIZE);
	CHECK_EQ_INT(jcal_pushBack(bad, &a), JC_AL__INVALID_TYPE_SIZE);
	CHECK_EQ_INT(jcal_pushFront(bad, &a), JC_AL__INVALID_TYPE_SIZE);
	CHECK_EQ_INT(jcal_removeAt(bad, 0), JC_AL__INVALID_TYPE_SIZE);
	CHECK_EQ_INT(jcal_popBack(bad), JC_AL__INVALID_TYPE_SIZE);
	CHECK_EQ_INT(jcal_popFront(bad), JC_AL__INVALID_TYPE_SIZE);
	CHECK_EQ_INT(jcal_setMaxLength(bad, 4), JC_AL__INVALID_TYPE_SIZE);
	CHECK_EQ_INT(jcal_clear(bad), JC_AL__INVALID_TYPE_SIZE);
	CHECK_EQ_INT(jcal_shrinkToFit(bad), JC_AL__INVALID_TYPE_SIZE);
	CHECK_EQ_INT(jcal_reserve(bad, 4), JC_AL__INVALID_TYPE_SIZE);
	CHECK_EQ_INT(jcal_getLength(bad), 0);
	CHECK_EQ_INT(jcal_getMaxLength(bad), 0);
	jcal_delete(bad);

	/* 拥有模式下 delete 对 [0, count) 每个元素调用一次 del */
	counters_reset();
	jc_ArrayList owned = jcal_newOfOwnElement(IntBox, box_clone, box_del);
	CHECK_EQ_INT(push_box(owned, 1), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(push_box(owned, 2), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(push_box(owned, 3), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_clone_calls, 3);
	jcal_delete(owned);
	CHECK_EQ_INT(g_del_calls, 3);
}

/* ========================================================================== */
/* setMaxLength                                                               */
/* ========================================================================== */
static void test_set_max_length(void) {
	jc_ArrayList list = jcal_newOf(int);
	int v = 1, w = 2, x = 3;

	CHECK_EQ_INT(jcal_setMaxLength(list, 16), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getMaxLength(list), 16);
	CHECK_EQ_INT(jcal_getLength(list), 0);
	CHECK_EQ_INT(jcal_setMaxLength(list, 16), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_setMaxLength(list, 4), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getMaxLength(list), 4);
	CHECK_EQ_INT(jcal_pushBack(list, &v), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_pushBack(list, &w), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_pushBack(list, &x), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getMaxLength(list), 4);
	CHECK_EQ_INT(jcal_setMaxLength(list, 2), JC_AL__CAPACITY_LESS_THAN_MIN);
	CHECK_EQ_INT(jcal_getLength(list), 3);
	CHECK_EQ_INT(jcal_getMaxLength(list), 4);
	CHECK_EQ_INT(jcal_setMaxLength(list, 0), JC_AL__CAPACITY_LESS_THAN_MIN);
	CHECK_EQ_INT(jcal_setMaxLength(list, 8), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getMaxLength(list), 8);
	CHECK_EQ_INT(byte_value_at(list, 0), 1);
	CHECK_EQ_INT(byte_value_at(list, 1), 2);
	CHECK_EQ_INT(byte_value_at(list, 2), 3);
	CHECK_EQ_INT(jcal_clear(list), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_setMaxLength(list, 0), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getMaxLength(list), 0);
	CHECK_EQ_INT(jcal_getLength(list), 0);
	CHECK_EQ_INT(jcal_pushBack(list, &v), JC_AL__SUCCESSFUL_OP);
	CHECK(jcal_getMaxLength(list) >= 1);
	CHECK_EQ_INT(byte_value_at(list, 0), 1);
	jcal_delete(list);

	CHECK_EQ_INT(jcal_setMaxLength(NULL, 8), JC_AL__NULL);

	jc_ArrayList huge = jcal_newOf(int);
	CHECK_EQ_INT(jcal_setMaxLength(huge, SIZE_MAX), JC_AL__COUNT_TOO_LARGE);
	CHECK_EQ_INT(jcal_getMaxLength(huge), 0);
	jcal_delete(huge);

	/* 拥有模式下缩容只搬字节，不触发 clone / del */
	counters_reset();
	jc_ArrayList owned = jcal_newOfOwnElement(IntBox, box_clone, box_del);
	CHECK_EQ_INT(push_box(owned, 10), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(push_box(owned, 20), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(push_box(owned, 30), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_clone_calls, 3);
	CHECK_EQ_INT(jcal_setMaxLength(owned, 8), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getMaxLength(owned), 8);
	CHECK_EQ_INT(jcal_setMaxLength(owned, 3), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getMaxLength(owned), 3);
	CHECK_EQ_INT(g_clone_calls, 3);
	CHECK_EQ_INT(g_del_calls, 0);
	CHECK_EQ_INT(own_value_at(owned, 0), 10);
	CHECK_EQ_INT(own_value_at(owned, 1), 20);
	CHECK_EQ_INT(own_value_at(owned, 2), 30);
	jcal_delete(owned);
	CHECK_EQ_INT(g_del_calls, 3);
}

/* ========================================================================== */
/* clear                                                                      */
/* ========================================================================== */
static void test_clear(void) {
	jc_ArrayList list = jcal_newOf(int);
	int a = 1, b = 2, c = 3;
	size_t cap;

	CHECK_EQ_INT(jcal_pushBack(list, &a), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_pushBack(list, &b), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_pushBack(list, &c), JC_AL__SUCCESSFUL_OP);
	cap = jcal_getMaxLength(list);
	CHECK(cap > 0);
	CHECK_EQ_INT(jcal_clear(list), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(list), 0);
	CHECK_EQ_INT(jcal_getMaxLength(list), cap); /* 保留容量 */
	CHECK_EQ_INT(jcal_pushBack(list, &a), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(byte_value_at(list, 0), 1);
	jcal_delete(list);

	CHECK_EQ_INT(jcal_clear(NULL), JC_AL__NULL);

	/* 拥有模式：clear 对每个元素调用 del，但仍保留容量；delete 不重复回调 */
	counters_reset();
	jc_ArrayList owned = jcal_newOfOwnElement(IntBox, box_clone, box_del);
	CHECK_EQ_INT(push_box(owned, 7), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(push_box(owned, 8), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(push_box(owned, 9), JC_AL__SUCCESSFUL_OP);
	cap = jcal_getMaxLength(owned);
	CHECK_EQ_INT(g_clone_calls, 3);
	CHECK_EQ_INT(jcal_clear(owned), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_del_calls, 3);
	CHECK_EQ_INT(jcal_getLength(owned), 0);
	CHECK_EQ_INT(jcal_getMaxLength(owned), cap);
	jcal_delete(owned);
	CHECK_EQ_INT(g_del_calls, 3);
	CHECK_EQ_INT(g_clone_calls, 3);
}

/* ========================================================================== */
/* shrinkToFit                                                                */
/* ========================================================================== */
static void test_shrink_to_fit(void) {
	jc_ArrayList list = jcal_newOf(int);
	int a = 1, b = 2;

	CHECK_EQ_INT(jcal_shrinkToFit(list), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getMaxLength(list), 0);
	CHECK_EQ_INT(jcal_pushBack(list, &a), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_pushBack(list, &b), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_shrinkToFit(list), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getMaxLength(list), 2);
	CHECK_EQ_INT(jcal_getLength(list), 2);
	CHECK_EQ_INT(byte_value_at(list, 0), 1);
	CHECK_EQ_INT(byte_value_at(list, 1), 2);
	CHECK_EQ_INT(jcal_shrinkToFit(list), JC_AL__SUCCESSFUL_OP); /* 已刚好 */
	CHECK_EQ_INT(jcal_getMaxLength(list), 2);
	CHECK_EQ_INT(jcal_clear(list), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_shrinkToFit(list), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getMaxLength(list), 0);
	CHECK_EQ_INT(jcal_getLength(list), 0);
	jcal_delete(list);

	CHECK_EQ_INT(jcal_shrinkToFit(NULL), JC_AL__NULL);

	/* 拥有模式：缩容不回调 */
	counters_reset();
	jc_ArrayList owned = jcal_newOfOwnElement(IntBox, box_clone, box_del);
	CHECK_EQ_INT(push_box(owned, 4), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(push_box(owned, 5), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_reserve(owned, 16), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_clone_calls, 2);
	CHECK_EQ_INT(jcal_shrinkToFit(owned), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getMaxLength(owned), 2);
	CHECK_EQ_INT(g_clone_calls, 2);
	CHECK_EQ_INT(g_del_calls, 0);
	CHECK_EQ_INT(own_value_at(owned, 0), 4);
	CHECK_EQ_INT(own_value_at(owned, 1), 5);
	jcal_delete(owned);
	CHECK_EQ_INT(g_del_calls, 2);
}

/* ========================================================================== */
/* reserve                                                                    */
/* ========================================================================== */
static void test_reserve(void) {
	jc_ArrayList list = jcal_newOf(int);
	int a = 1, b = 2;

	CHECK_EQ_INT(jcal_reserve(list, 64), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getMaxLength(list), 64);
	CHECK_EQ_INT(jcal_getLength(list), 0);
	CHECK_EQ_INT(jcal_reserve(list, 8), JC_AL__SUCCESSFUL_OP); /* 只扩不缩 */
	CHECK_EQ_INT(jcal_getMaxLength(list), 64);
	CHECK_EQ_INT(jcal_reserve(list, 64), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_pushBack(list, &a), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_pushBack(list, &b), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_reserve(list, 100), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getMaxLength(list), 100);
	CHECK_EQ_INT(jcal_getLength(list), 2);
	CHECK_EQ_INT(byte_value_at(list, 0), 1);
	CHECK_EQ_INT(byte_value_at(list, 1), 2);
	jcal_delete(list);

	CHECK_EQ_INT(jcal_reserve(NULL, 8), JC_AL__NULL);

	jc_ArrayList huge = jcal_newOf(int);
	CHECK_EQ_INT(jcal_reserve(huge, SIZE_MAX), JC_AL__COUNT_TOO_LARGE);
	CHECK_EQ_INT(jcal_getMaxLength(huge), 0);
	jcal_delete(huge);

	counters_reset();
	jc_ArrayList owned = jcal_newOfOwnElement(IntBox, box_clone, box_del);
	CHECK_EQ_INT(push_box(owned, 6), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(push_box(owned, 7), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_reserve(owned, 32), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getMaxLength(owned), 32);
	CHECK_EQ_INT(g_clone_calls, 2);
	CHECK_EQ_INT(g_del_calls, 0);
	jcal_delete(owned);
	CHECK_EQ_INT(g_del_calls, 2);
}

/* ========================================================================== */
/* getAt                                                                      */
/* ========================================================================== */
static void test_get_at(void) {
	jc_ArrayList list = jcal_newOf(int);
	int a = 42;
	int out = -1;
	void* addr = NULL;
	void* addr2 = NULL;

	CHECK_EQ_INT(jcal_pushBack(list, &a), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getAt(list, 0, &out, NULL), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(out, 42);
	out = 7;
	CHECK_EQ_INT(jcal_getAt(list, 0, &out, NULL), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(out, 42); /* copyOut 是独立副本 */

	CHECK_EQ_INT(jcal_getAt(list, 0, NULL, &addr), JC_AL__SUCCESSFUL_OP);
	CHECK(addr != NULL);
	if (addr) {
		CHECK_EQ_INT(*(int*)addr, 42);
		*(int*)addr = 99; /* 字节模式 addrOut 可写 */
	}
	CHECK_EQ_INT(byte_value_at(list, 0), 99);

	CHECK_EQ_INT(jcal_getAt(list, 0, &out, &addr2), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(out, 99);
	CHECK(addr2 == addr);
	CHECK_EQ_INT(jcal_getAt(list, 0, NULL, NULL), JC_AL__NULL_RECEIVER);
	CHECK_EQ_INT(jcal_getAt(list, 99, NULL, NULL), JC_AL__NULL_RECEIVER); /* 出参先于索引 */
	CHECK_EQ_INT(jcal_getAt(list, 1, &out, NULL), JC_AL__INDEX_OUT_OF_BOUNDS);
	CHECK_EQ_INT(jcal_getAt(list, SIZE_MAX, NULL, &addr2), JC_AL__INDEX_OUT_OF_BOUNDS);
	CHECK_EQ_INT(jcal_getAt(NULL, 0, &out, NULL), JC_AL__NULL);
	jcal_delete(list);

	/* 拥有模式 copyOut：走 clone，得到独立副本，调用方负责释放 */
	counters_reset();
	jc_ArrayList owned = jcal_newOfOwnElement(IntBox, box_clone, box_del);
	CHECK_EQ_INT(push_box(owned, 42), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_clone_calls, 1);
	IntBox copy;
	copy.v = NULL;
	CHECK_EQ_INT(jcal_getAt(owned, 0, &copy, NULL), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_clone_calls, 2);
	CHECK(copy.v != NULL);
	if (copy.v) CHECK_EQ_INT(*copy.v, 42);
	int* slot_payload = own_payload(owned, 0);
	CHECK(slot_payload != NULL);
	CHECK(copy.v != slot_payload); /* 深拷贝，不是内部指针 */
	if (copy.v) *copy.v = 7;
	CHECK_EQ_INT(own_value_at(owned, 0), 42); /* 改副本不影响容器 */
	box_del(&copy);
	CHECK_EQ_INT(g_del_calls, 1);

	/* 拥有模式 addrOut：只读视图，不触发 clone */
	addr = NULL;
	CHECK_EQ_INT(jcal_getAt(owned, 0, NULL, &addr), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_clone_calls, 2);
	CHECK(addr != NULL);
	if (addr) CHECK_EQ_INT(*((IntBox*)addr)->v, 42);
	jcal_delete(owned);
	CHECK_EQ_INT(g_del_calls, 2);

	/* clone 失败：原样返回 clone 的错误码，且不写 addrOut */
	counters_reset();
	jc_ArrayList failing = jcal_newOfOwnElement(IntBox, box_clone, box_del);
	CHECK_EQ_INT(push_box(failing, 1), JC_AL__SUCCESSFUL_OP);
	g_clone_fail = 1;
	g_clone_fail_code = 77;
	out = -1;
	void* sentinel = (void*)(uintptr_t)0x1;
	void* untouched = sentinel;
	CHECK_EQ_INT(jcal_getAt(failing, 0, &out, &untouched), 77);
	CHECK(untouched == sentinel);
	CHECK_EQ_INT(out, -1);
	CHECK_EQ_INT(own_value_at(failing, 0), 1);
	CHECK_EQ_INT(g_del_calls, 0);
	jcal_delete(failing);
	CHECK_EQ_INT(g_del_calls, 1);
}

/* ========================================================================== */
/* setAt                                                                      */
/* ========================================================================== */
static void test_set_at(void) {
	jc_ArrayList list = jcal_newOf(int);
	int a = 1, b = 2, c = 3, n = 9;

	CHECK_EQ_INT(jcal_pushBack(list, &a), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_pushBack(list, &b), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_pushBack(list, &c), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_setAt(list, 1, &n), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(list), 3);
	CHECK_EQ_INT(byte_value_at(list, 0), 1);
	CHECK_EQ_INT(byte_value_at(list, 1), 9);
	CHECK_EQ_INT(byte_value_at(list, 2), 3);
	CHECK_EQ_INT(jcal_setAt(list, 0, NULL), JC_AL__NULL_CONTENT);
	CHECK_EQ_INT(jcal_setAt(list, 99, NULL), JC_AL__NULL_CONTENT); /* content 先于 index */
	CHECK_EQ_INT(jcal_setAt(list, 3, &n), JC_AL__INDEX_OUT_OF_BOUNDS);
	CHECK_EQ_INT(jcal_setAt(list, SIZE_MAX, &n), JC_AL__INDEX_OUT_OF_BOUNDS);
	CHECK_EQ_INT(jcal_setAt(NULL, 0, &n), JC_AL__NULL);
	jcal_delete(list);

	jc_ArrayList empty = jcal_newOf(int);
	CHECK_EQ_INT(jcal_setAt(empty, 0, &a), JC_AL__INDEX_OUT_OF_BOUNDS);
	jcal_delete(empty);

	/* 拥有模式：先 clone 新内容，成功后才 del 旧元素 */
	counters_reset();
	jc_ArrayList owned = jcal_newOfOwnElement(IntBox, box_clone, box_del);
	CHECK_EQ_INT(push_box(owned, 1), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(push_box(owned, 2), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(set_box(owned, 0, 9), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_clone_calls, 3);
	CHECK_EQ_INT(g_del_calls, 1);
	CHECK_EQ_INT(own_value_at(owned, 0), 9);
	CHECK_EQ_INT(own_value_at(owned, 1), 2);
	jcal_delete(owned);
	CHECK_EQ_INT(g_del_calls, 3);

	/* clone 失败：容器保持原样，旧元素不被释放 */
	counters_reset();
	jc_ArrayList failing = jcal_newOfOwnElement(IntBox, box_clone, box_del);
	CHECK_EQ_INT(push_box(failing, 1), JC_AL__SUCCESSFUL_OP);
	g_clone_fail = 1;
	g_clone_fail_code = 5;
	CHECK_EQ_INT(set_box(failing, 0, 9), 5);
	CHECK_EQ_INT(g_del_calls, 0);
	CHECK_EQ_INT(own_value_at(failing, 0), 1);
	CHECK_EQ_INT(g_clone_calls, 2);
	jcal_delete(failing);
	CHECK_EQ_INT(g_del_calls, 1);
}

/* ========================================================================== */
/* pushBack                                                                   */
/* ========================================================================== */
static void test_push_back(void) {
	jc_ArrayList list = jcal_newOf(int);
	int a = 1, b = 2, c = 3;

	CHECK_EQ_INT(jcal_pushBack(list, &a), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_pushBack(list, &b), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_pushBack(list, &c), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(list), 3);
	CHECK_EQ_INT(byte_value_at(list, 0), 1);
	CHECK_EQ_INT(byte_value_at(list, 1), 2);
	CHECK_EQ_INT(byte_value_at(list, 2), 3);
	CHECK_EQ_INT(jcal_pushBack(NULL, &a), JC_AL__NULL);
	CHECK_EQ_INT(jcal_pushBack(list, NULL), JC_AL__NULL_CONTENT);
	jcal_delete(list);

	/* 自动扩容 */
	jc_ArrayList grow = jcal_newOf(int);
	int allOk = 1;
	for (int i = 0; i < 20; ++i) {
		int v = i * 3;
		if (jcal_pushBack(grow, &v) != JC_AL__SUCCESSFUL_OP) allOk = 0;
	}
	CHECK(allOk);
	CHECK_EQ_INT(jcal_getLength(grow), 20);
	CHECK(jcal_getMaxLength(grow) >= 20);
	CHECK_EQ_INT(byte_value_at(grow, 0), 0);
	CHECK_EQ_INT(byte_value_at(grow, 7), 21);
	CHECK_EQ_INT(byte_value_at(grow, 19), 57);
	jcal_delete(grow);

	/* content 指向容器自身：扩容导致源悬空时内部先复制。
	 * 先把容量填满（不假设初始容量/扩容倍数），下一次 pushBack 必然触发 realloc。 */
	jc_ArrayList self = jcal_newOf(int);
	int fillOk = 1;
	int full = 0;
	while (!full && jcal_getLength(self) < 64) {
		int v = (int)jcal_getLength(self);
		if (jcal_pushBack(self, &v) != JC_AL__SUCCESSFUL_OP) {
			fillOk = 0;
			break;
		}
		if (jcal_getLength(self) == jcal_getMaxLength(self)) full = 1;
	}
	CHECK(fillOk);
	CHECK(full);
	size_t capBefore = jcal_getMaxLength(self);
	CHECK(capBefore > 0);
	CHECK_EQ_INT(jcal_getLength(self), capBefore);
	void* addr0 = NULL;
	CHECK_EQ_INT(jcal_getAt(self, 0, NULL, &addr0), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_pushBack(self, addr0), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(self), capBefore + 1);
	CHECK(jcal_getMaxLength(self) > capBefore);
	CHECK_EQ_INT(byte_value_at(self, 0), 0);
	CHECK_EQ_INT(byte_value_at(self, capBefore), 0);
	CHECK_EQ_INT(byte_value_at(self, capBefore - 1), (int)capBefore - 1);
	jcal_delete(self);

	/* 拥有模式 pushBack：每次进入容器 clone 一次，元素互不共享 */
	counters_reset();
	jc_ArrayList owned = jcal_newOfOwnElement(IntBox, box_clone, box_del);
	CHECK_EQ_INT(push_box(owned, 11), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(push_box(owned, 22), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_clone_calls, 2);
	CHECK_EQ_INT(g_del_calls, 0);
	CHECK_EQ_INT(own_value_at(owned, 0), 11);
	CHECK_EQ_INT(own_value_at(owned, 1), 22);
	CHECK(own_payload(owned, 0) != own_payload(owned, 1));
	jcal_delete(owned);
	CHECK_EQ_INT(g_del_calls, 2);
}

/* ========================================================================== */
/* pushFront / insertAt                                                       */
/* ========================================================================== */
static void test_push_front_and_insert(void) {
	jc_ArrayList list = jcal_newOf(int);
	int a = 1, b = 2, c = 3;

	CHECK_EQ_INT(jcal_pushBack(list, &b), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_pushBack(list, &c), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_pushFront(list, &a), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(list), 3);
	CHECK_EQ_INT(byte_value_at(list, 0), 1);
	CHECK_EQ_INT(byte_value_at(list, 1), 2);
	CHECK_EQ_INT(byte_value_at(list, 2), 3);
	CHECK_EQ_INT(jcal_pushFront(NULL, &a), JC_AL__NULL);
	CHECK_EQ_INT(jcal_pushFront(list, NULL), JC_AL__NULL_CONTENT);
	jcal_delete(list);

	/* insertAt：中间、尾部、头部 */
	jc_ArrayList ins = jcal_newOf(int);
	CHECK_EQ_INT(jcal_pushBack(ins, &a), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_pushBack(ins, &c), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_insertAt(ins, &b, 1), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(ins), 3);
	CHECK_EQ_INT(byte_value_at(ins, 0), 1);
	CHECK_EQ_INT(byte_value_at(ins, 1), 2);
	CHECK_EQ_INT(byte_value_at(ins, 2), 3);
	int four = 4;
	CHECK_EQ_INT(jcal_insertAt(ins, &four, 3), JC_AL__SUCCESSFUL_OP); /* index == count */
	int zero = 0;
	CHECK_EQ_INT(jcal_insertAt(ins, &zero, 0), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(ins), 5);
	CHECK_EQ_INT(byte_value_at(ins, 0), 0);
	CHECK_EQ_INT(byte_value_at(ins, 4), 4);
	CHECK_EQ_INT(jcal_insertAt(ins, &a, 6), JC_AL__INDEX_OUT_OF_BOUNDS);
	CHECK_EQ_INT(jcal_getLength(ins), 5);
	CHECK_EQ_INT(jcal_insertAt(ins, NULL, 999), JC_AL__NULL_CONTENT); /* content 先于 index */
	CHECK_EQ_INT(jcal_insertAt(NULL, &a, 0), JC_AL__NULL);
	jcal_delete(ins);

	/* content 指向容器自身元素 */
	jc_ArrayList self = jcal_newOf(int);
	CHECK_EQ_INT(jcal_pushBack(self, &a), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_pushBack(self, &b), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_pushBack(self, &c), JC_AL__SUCCESSFUL_OP);
	void* addr0 = NULL;
	CHECK_EQ_INT(jcal_getAt(self, 0, NULL, &addr0), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_insertAt(self, addr0, 1), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(self), 4);
	CHECK_EQ_INT(byte_value_at(self, 0), 1);
	CHECK_EQ_INT(byte_value_at(self, 1), 1);
	CHECK_EQ_INT(byte_value_at(self, 2), 2);
	CHECK_EQ_INT(byte_value_at(self, 3), 3);
	jcal_delete(self);

	/* 拥有模式中间插入：clone 一次，不 del；memmove 后各元素仍有独立资源 */
	counters_reset();
	jc_ArrayList owned = jcal_newOfOwnElement(IntBox, box_clone, box_del);
	CHECK_EQ_INT(push_box(owned, 1), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(push_box(owned, 3), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(insert_box(owned, 1, 2), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_clone_calls, 3);
	CHECK_EQ_INT(g_del_calls, 0);
	CHECK_EQ_INT(own_value_at(owned, 0), 1);
	CHECK_EQ_INT(own_value_at(owned, 1), 2);
	CHECK_EQ_INT(own_value_at(owned, 2), 3);
	jcal_delete(owned);
	CHECK_EQ_INT(g_del_calls, 3);

	/* 拥有模式自引用插入：新槽位必须拿到独立副本 */
	counters_reset();
	jc_ArrayList ownedSelf = jcal_newOfOwnElement(IntBox, box_clone, box_del);
	CHECK_EQ_INT(push_box(ownedSelf, 1), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(push_box(ownedSelf, 3), JC_AL__SUCCESSFUL_OP);
	addr0 = NULL;
	CHECK_EQ_INT(jcal_getAt(ownedSelf, 0, NULL, &addr0), JC_AL__SUCCESSFUL_OP);
	CHECK(addr0 != NULL);
	CHECK_EQ_INT(jcal_insertAt(ownedSelf, addr0, 1), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_clone_calls, 3);
	CHECK_EQ_INT(own_value_at(ownedSelf, 0), 1);
	CHECK_EQ_INT(own_value_at(ownedSelf, 1), 1);
	CHECK_EQ_INT(own_value_at(ownedSelf, 2), 3);
	CHECK(own_payload(ownedSelf, 0) != own_payload(ownedSelf, 1));
	jcal_delete(ownedSelf);
	CHECK_EQ_INT(g_del_calls, 3);

	/* 拥有模式尾插 clone 失败：count 不变，不泄漏 */
	counters_reset();
	jc_ArrayList failTail = jcal_newOfOwnElement(IntBox, box_clone, box_del);
	CHECK_EQ_INT(push_box(failTail, 1), JC_AL__SUCCESSFUL_OP);
	g_clone_fail = 1;
	g_clone_fail_code = 42;
	CHECK_EQ_INT(insert_box(failTail, 1, 2), 42);
	CHECK_EQ_INT(jcal_getLength(failTail), 1);
	CHECK_EQ_INT(own_value_at(failTail, 0), 1);
	jcal_delete(failTail);
	CHECK_EQ_INT(g_del_calls, 1);

	/* 拥有模式中间插入 clone 失败：数组一个字节都不动 */
	counters_reset();
	jc_ArrayList failMid = jcal_newOfOwnElement(IntBox, box_clone, box_del);
	CHECK_EQ_INT(push_box(failMid, 1), JC_AL__SUCCESSFUL_OP);
	g_clone_fail = 1;
	g_clone_fail_code = 43;
	CHECK_EQ_INT(insert_box(failMid, 0, 2), 43);
	CHECK_EQ_INT(jcal_getLength(failMid), 1);
	CHECK_EQ_INT(own_value_at(failMid, 0), 1);
	jcal_delete(failMid);
	CHECK_EQ_INT(g_del_calls, 1);
}

/* ========================================================================== */
/* popBack / popFront / removeAt                                              */
/* ========================================================================== */
static void test_pop_and_remove(void) {
	jc_ArrayList list = jcal_newOf(int);
	int a = 1, b = 2, c = 3;

	CHECK_EQ_INT(jcal_pushBack(list, &a), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_pushBack(list, &b), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_pushBack(list, &c), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_popBack(list), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(list), 2);
	CHECK_EQ_INT(byte_value_at(list, 0), 1);
	CHECK_EQ_INT(byte_value_at(list, 1), 2);
	CHECK_EQ_INT(jcal_popFront(list), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(list), 1);
	CHECK_EQ_INT(byte_value_at(list, 0), 2);
	CHECK_EQ_INT(jcal_popBack(list), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(list), 0);
	CHECK_EQ_INT(jcal_popBack(list), JC_AL__ALREADY_EMPTY);
	CHECK_EQ_INT(jcal_popFront(list), JC_AL__ALREADY_EMPTY);
	CHECK_EQ_INT(jcal_popBack(NULL), JC_AL__NULL);
	CHECK_EQ_INT(jcal_popFront(NULL), JC_AL__NULL);
	jcal_delete(list);

	jc_ArrayList rm = jcal_newOf(int);
	int d = 4;
	CHECK_EQ_INT(jcal_pushBack(rm, &a), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_pushBack(rm, &b), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_pushBack(rm, &c), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_pushBack(rm, &d), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_removeAt(rm, 1), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(rm), 3);
	CHECK_EQ_INT(byte_value_at(rm, 0), 1);
	CHECK_EQ_INT(byte_value_at(rm, 1), 3);
	CHECK_EQ_INT(byte_value_at(rm, 2), 4);
	CHECK_EQ_INT(jcal_removeAt(rm, 2), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(byte_value_at(rm, 0), 1);
	CHECK_EQ_INT(byte_value_at(rm, 1), 3);
	CHECK_EQ_INT(jcal_removeAt(rm, 0), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(byte_value_at(rm, 0), 3);
	CHECK_EQ_INT(jcal_removeAt(rm, 1), JC_AL__INDEX_OUT_OF_BOUNDS);
	CHECK_EQ_INT(jcal_removeAt(rm, SIZE_MAX), JC_AL__INDEX_OUT_OF_BOUNDS);
	CHECK_EQ_INT(jcal_getLength(rm), 1);
	CHECK_EQ_INT(jcal_removeAt(rm, 0), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_removeAt(rm, 0), JC_AL__ALREADY_EMPTY); /* 空先于索引 */
	CHECK_EQ_INT(jcal_removeAt(rm, 5), JC_AL__ALREADY_EMPTY);
	CHECK_EQ_INT(jcal_removeAt(NULL, 0), JC_AL__NULL);
	jcal_delete(rm);

	/* 拥有模式：每次移除只 del 一次 */
	counters_reset();
	jc_ArrayList owned = jcal_newOfOwnElement(IntBox, box_clone, box_del);
	CHECK_EQ_INT(push_box(owned, 1), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(push_box(owned, 2), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(push_box(owned, 3), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_removeAt(owned, 1), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_del_calls, 1);
	CHECK_EQ_INT(jcal_getLength(owned), 2);
	CHECK_EQ_INT(own_value_at(owned, 0), 1);
	CHECK_EQ_INT(own_value_at(owned, 1), 3);
	CHECK_EQ_INT(jcal_popBack(owned), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_del_calls, 2);
	CHECK_EQ_INT(jcal_popFront(owned), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_del_calls, 3);
	jcal_delete(owned);
	CHECK_EQ_INT(g_del_calls, 3);
}

/* ========================================================================== */
/* AUTO_SHRINK                                                                */
/* ========================================================================== */
static void test_auto_shrink(void) {
	int v;
	/* 容量 16，元素降到 3（< 25%）时缩一半到 8 */
	jc_ArrayList shr = jcal_newOfAutoShrink(int);
	CHECK_EQ_INT(jcal_setMaxLength(shr, 16), JC_AL__SUCCESSFUL_OP);
	v = 1; CHECK_EQ_INT(jcal_pushBack(shr, &v), JC_AL__SUCCESSFUL_OP);
	v = 2; CHECK_EQ_INT(jcal_pushBack(shr, &v), JC_AL__SUCCESSFUL_OP);
	v = 3; CHECK_EQ_INT(jcal_pushBack(shr, &v), JC_AL__SUCCESSFUL_OP);
	v = 4; CHECK_EQ_INT(jcal_pushBack(shr, &v), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getMaxLength(shr), 16);
	CHECK_EQ_INT(jcal_popBack(shr), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(shr), 3);
	CHECK_EQ_INT(jcal_getMaxLength(shr), 8);
	jcal_delete(shr);

	/* 恰好 25%（count == 16/4）不缩；再降一个才缩；缩到底线 8 后不再缩 */
	jc_ArrayList quarter = jcal_newOfAutoShrink(int);
	CHECK_EQ_INT(jcal_setMaxLength(quarter, 16), JC_AL__SUCCESSFUL_OP);
	v = 1; CHECK_EQ_INT(jcal_pushBack(quarter, &v), JC_AL__SUCCESSFUL_OP);
	v = 2; CHECK_EQ_INT(jcal_pushBack(quarter, &v), JC_AL__SUCCESSFUL_OP);
	v = 3; CHECK_EQ_INT(jcal_pushBack(quarter, &v), JC_AL__SUCCESSFUL_OP);
	v = 4; CHECK_EQ_INT(jcal_pushBack(quarter, &v), JC_AL__SUCCESSFUL_OP);
	v = 5; CHECK_EQ_INT(jcal_pushBack(quarter, &v), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_popBack(quarter), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(quarter), 4);
	CHECK_EQ_INT(jcal_getMaxLength(quarter), 16); /* 4 不 < 25% */
	CHECK_EQ_INT(byte_value_at(quarter, 0), 1);
	CHECK_EQ_INT(byte_value_at(quarter, 3), 4);
	CHECK_EQ_INT(jcal_popBack(quarter), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(quarter), 3);
	CHECK_EQ_INT(jcal_getMaxLength(quarter), 8); /* 3 < 4，缩半 */
	CHECK_EQ_INT(jcal_popBack(quarter), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_popBack(quarter), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(quarter), 1);
	CHECK_EQ_INT(jcal_popBack(quarter), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(quarter), 0);
	CHECK_EQ_INT(jcal_getMaxLength(quarter), 8); /* 不低于 8 */
	jcal_delete(quarter);

	/* 未开启 AUTO_SHRINK 时不缩容 */
	jc_ArrayList plain = jcal_newOf(int);
	CHECK_EQ_INT(jcal_setMaxLength(plain, 16), JC_AL__SUCCESSFUL_OP);
	v = 1; CHECK_EQ_INT(jcal_pushBack(plain, &v), JC_AL__SUCCESSFUL_OP);
	v = 2; CHECK_EQ_INT(jcal_pushBack(plain, &v), JC_AL__SUCCESSFUL_OP);
	v = 3; CHECK_EQ_INT(jcal_pushBack(plain, &v), JC_AL__SUCCESSFUL_OP);
	v = 4; CHECK_EQ_INT(jcal_pushBack(plain, &v), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_popBack(plain), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getMaxLength(plain), 16);
	jcal_delete(plain);

	/* 拥有模式 + AUTO_SHRINK：缩容只搬字节，但 remove 本身要 del 被移除元素 */
	counters_reset();
	jc_ArrayList owned = jcal_newOfOwnElement(IntBox, box_clone, box_del);
	CHECK_EQ_INT(jcal_addFlags(owned, JC_AL_FLAG_AUTO_SHRINK), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_setMaxLength(owned, 16), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(push_box(owned, 1), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(push_box(owned, 2), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(push_box(owned, 3), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(push_box(owned, 4), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_clone_calls, 4);
	CHECK_EQ_INT(jcal_popBack(owned), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(g_del_calls, 1);
	CHECK_EQ_INT(jcal_getMaxLength(owned), 8);
	CHECK_EQ_INT(g_clone_calls, 4);
	jcal_delete(owned);
	CHECK_EQ_INT(g_del_calls, 4);

	/* 文档：25% 以下即缩容。容量 10、count 2（20% < 25%）应缩到 max(10/2, 8) = 8。
	 * 实现用整数 maxCount/4 = 2 判断 2 >= 2 而不缩，这里按文档断言。 */
	jc_ArrayList odd = jcal_newOfAutoShrink(int);
	CHECK_EQ_INT(jcal_setMaxLength(odd, 10), JC_AL__SUCCESSFUL_OP);
	v = 1; CHECK_EQ_INT(jcal_pushBack(odd, &v), JC_AL__SUCCESSFUL_OP);
	v = 2; CHECK_EQ_INT(jcal_pushBack(odd, &v), JC_AL__SUCCESSFUL_OP);
	v = 3; CHECK_EQ_INT(jcal_pushBack(odd, &v), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_popBack(odd), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(odd), 2);
	CHECK_EQ_INT(jcal_getMaxLength(odd), 8);
	/* 同一实例再弹一个（count=1 < 10/4=2）实现才会缩，目标同样是 8：
	 * 说明偏差只出在“25%”阈值的整数除法判定上，缩容目标本身符合文档。 */
	CHECK_EQ_INT(jcal_popBack(odd), JC_AL__SUCCESSFUL_OP);
	CHECK_EQ_INT(jcal_getLength(odd), 1);
	CHECK_EQ_INT(jcal_getMaxLength(odd), 8);
	jcal_delete(odd);
}

/* ========================================================================== */
/* statusToCharArray                                                          */
/* ========================================================================== */
static void test_status_to_char_array(void) {
	const char* sNull = jcal_statusToCharArray(JC_AL__NULL);
	const char* sAvail = jcal_statusToCharArray(JC_AL__AVAILABLE);
	const char* sInvalidType = jcal_statusToCharArray(JC_AL__INVALID_TYPE_SIZE);
	const char* sEmpty = jcal_statusToCharArray(JC_AL__ALREADY_EMPTY);
	const char* sNoCallback = jcal_statusToCharArray(JC_AL__NO_CALLBACK);
	const char* sNotCallback = jcal_statusToCharArray(JC_AL__NOT_CALLBACK);
	const char* sSuccess = jcal_statusToCharArray(JC_AL__SUCCESSFUL_OP);
	const char* sReallocFail = jcal_statusToCharArray(JC_AL__REALLOCATION_FAILED);
	const char* sReallocMax = jcal_statusToCharArray(JC_AL__REALLOC_SIZE_MAX);
	const char* sAllocFail = jcal_statusToCharArray(JC_AL__ALLOCATION_FAILED);
	const char* sCapacityMin = jcal_statusToCharArray(JC_AL__CAPACITY_LESS_THAN_MIN);
	const char* sCountLarge = jcal_statusToCharArray(JC_AL__COUNT_TOO_LARGE);
	const char* sNullReceiver = jcal_statusToCharArray(JC_AL__NULL_RECEIVER);
	const char* sIndexOob = jcal_statusToCharArray(JC_AL__INDEX_OUT_OF_BOUNDS);
	const char* sNullContent = jcal_statusToCharArray(JC_AL__NULL_CONTENT);

	CHECK(sNull != NULL);
	CHECK(strcmp(sNull, UNKNOWN_STATUS) != 0);
	CHECK(sAvail != NULL);
	CHECK(strcmp(sAvail, UNKNOWN_STATUS) != 0);
	CHECK(sInvalidType != NULL);
	CHECK(strcmp(sInvalidType, UNKNOWN_STATUS) != 0);
	CHECK(sEmpty != NULL);
	CHECK(strcmp(sEmpty, UNKNOWN_STATUS) != 0);
	CHECK(sNoCallback != NULL);
	CHECK(strcmp(sNoCallback, UNKNOWN_STATUS) != 0);
	CHECK(sNotCallback != NULL);
	CHECK(strcmp(sNotCallback, UNKNOWN_STATUS) != 0);
	CHECK(sSuccess != NULL);
	CHECK(strcmp(sSuccess, UNKNOWN_STATUS) != 0);
	CHECK(sReallocFail != NULL);
	CHECK(strcmp(sReallocFail, UNKNOWN_STATUS) != 0);
	CHECK(sReallocMax != NULL);
	CHECK(strcmp(sReallocMax, UNKNOWN_STATUS) != 0);
	CHECK(sAllocFail != NULL);
	CHECK(strcmp(sAllocFail, UNKNOWN_STATUS) != 0);
	CHECK(sCapacityMin != NULL);
	CHECK(strcmp(sCapacityMin, UNKNOWN_STATUS) != 0);
	CHECK(sCountLarge != NULL);
	CHECK(strcmp(sCountLarge, UNKNOWN_STATUS) != 0);
	CHECK(sNullReceiver != NULL);
	CHECK(strcmp(sNullReceiver, UNKNOWN_STATUS) != 0);
	CHECK(sIndexOob != NULL);
	CHECK(strcmp(sIndexOob, UNKNOWN_STATUS) != 0);
	CHECK(sNullContent != NULL);
	CHECK(strcmp(sNullContent, UNKNOWN_STATUS) != 0);

	CHECK(strcmp(sNull, sAvail) != 0);
	CHECK(strcmp(sSuccess, sReallocFail) != 0);

	/* 未知状态固定为 "unknown status" */
	CHECK(strcmp(jcal_statusToCharArray(2147483647), UNKNOWN_STATUS) == 0);
	CHECK(strcmp(jcal_statusToCharArray(0), UNKNOWN_STATUS) == 0);
	CHECK(strcmp(jcal_statusToCharArray(-1), UNKNOWN_STATUS) == 0);

	/* 通过实例状态取到的字符串 */
	jc_ArrayList list = jcal_newOf(int);
	CHECK(strcmp(jcal_statusToCharArray(jcal_getStatus(list)), sAvail) == 0);
	jcal_delete(list);
}

/* ========================================================================== */
int main(void) {
	dc_start();

	test_construction();
	test_flags_and_callbacks();
	test_lifecycle_and_invalid_status();
	test_set_max_length();
	test_clear();
	test_shrink_to_fit();
	test_reserve();
	test_get_at();
	test_set_at();
	test_push_back();
	test_push_front_and_insert();
	test_pop_and_remove();
	test_auto_shrink();
	test_status_to_char_array();

	printf("\n[ArrayList] failures: %d\n", g_fail);
	return dc_report("ArrayList");
}
