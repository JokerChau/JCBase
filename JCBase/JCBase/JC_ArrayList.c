#include "JC_ArrayList.h"
#include "JC_ArrayListStructures.h"
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

// enable
// 接管 data
static jc_ArrayList wrapAl(void* data, size_t count,
	size_t maxCount, size_t typeSize,
	int status, unsigned int flags, jcal_cloneFn clone, jcal_deleteFn del) {
	jc_ArrayList list = (jc_ArrayList)malloc(sizeof(JC_ArrayList));
	if (!list)return NULL;
	list->data = data;
	list->count = count;
	list->maxCount = maxCount;
	list->typeSize = typeSize;
	list->status = status;
	list->flags = flags;
	list->clone = clone;
	list->del = del;
	return list;
}

static int alGrow(JC_ArrayList* list) {
	if (list->count >= list->maxCount) {
		// 设置临时容量，如果最大容量为0则设为4，且每次加4
		size_t newCap;
		size_t newMaxCap = SIZE_MAX / list->typeSize;
		if (list->maxCount == 0) {
			newCap = (newMaxCap >= 8) ? 8 : newMaxCap;
		}
		else if (list->maxCount >= newMaxCap) {
			return JC_AL__REALLOC_SIZE_MAX;
		}
		else if (list->maxCount > newMaxCap / 2) {
			newCap = newMaxCap;
		}
		else if (list->maxCount >= 1000) {
			// 1.5 倍扩容
			newCap = list->maxCount + (list->maxCount >> 1);
			if (newCap > newMaxCap) newCap = newMaxCap; // 防溢出
		}
		else {
			// 2 倍扩容
			newCap = list->maxCount * 2;
		}
		// 重分配一个数据指针，大小为临时容量*类型大小
		void* newData = realloc(list->data, newCap * list->typeSize);
		if (!newData)return JC_AL__REALLOCATION_FAILED;
		// 分配成功，更新数据
		list->data = newData;
		list->maxCount = newCap;
		return JC_AL__SUCCESSFUL_OP;
	}
	return JC_AL__SUCCESSFUL_OP;
}

// 在 delete / pop 等减少元素的函数末尾调用
static int alShrink(JC_ArrayList* list) {
	// 1. 没达到触发条件 (即使用率 >= 25%)，不缩
	if (list->maxCount <= 8) return JC_AL__SUCCESSFUL_OP; // 底线：不低于初始容量
	if (list->count > (list->maxCount - 1) / 4) return JC_AL__SUCCESSFUL_OP;

	// 2. 计算新容量（缩一半）
	size_t newCap = list->maxCount / 2;
	if (newCap < 8) newCap = 8; // 再次确保底线

	// 3. realloc
	void* newData = realloc(list->data, newCap * list->typeSize);
	// ... (注意：realloc 缩容虽然很少失败，但还是要处理失败情况)

	// 成功则更新
	if (newData) {
		list->data = newData;
		list->maxCount = newCap;
	}
	return JC_AL__SUCCESSFUL_OP;
}

static void alDestroyRange(jc_ArrayList list, size_t from, size_t to) {
	if ((list->flags & JC_AL_FLAG_OWN_ELEMENT) == 0) return;
	for (size_t i = from; i < to; i++) {
		list->del((char*)list->data + i * list->typeSize);
	}
}

// content 是否落在容器自身的存储区间里
static int alPointsInside(const JC_ArrayList* list, const void* p) {
	if (!list->data) return 0;

	uintptr_t base = (uintptr_t)list->data;
	uintptr_t q = (uintptr_t)p;
	size_t    size = list->maxCount * list->typeSize;

	return q >= base && q < base + size;
}

// enable
jc_ArrayList jcal_inner_new(size_t sizeType, unsigned int flags, jcal_cloneFn clone, jcal_deleteFn del) {
	int status = JC_AL__AVAILABLE;
	if (!sizeType) {
		status = JC_AL__INVALID_TYPE_SIZE;
	}

	if (status == JC_AL__AVAILABLE &&
		(flags & JC_AL_FLAG_OWN_ELEMENT) &&
		(!clone || !del)) {
		status = JC_AL__NO_CALLBACK;
		flags &= ~JC_AL_FLAG_OWN_ELEMENT;
	}

	return wrapAl(NULL, 0, 0, sizeType, status, flags, clone, del);
}

unsigned int jcal_getFlags(const jc_ArrayList list) {
	if (!list) return 0;
	return list->flags;
}

int jcal_addFlags(jc_ArrayList list, unsigned int flags) {
	if (!list) return JC_AL__NULL;
	if (list->status != JC_AL__AVAILABLE) return list->status;
	if ((flags & JC_AL_FLAG_OWN_ELEMENT) != 0 && (!list->clone || !list->del))
		return JC_AL__NO_CALLBACK;
	list->flags |= flags;
	return JC_AL__SUCCESSFUL_OP;
}

int jcal_clearFlags(jc_ArrayList list, unsigned int flags) {
	if (!list) return JC_AL__NULL;
	list->flags &= ~flags;
	return JC_AL__SUCCESSFUL_OP;
}

int jcal_setCallback(jc_ArrayList list, jcal_cloneFn cloneFn, jcal_deleteFn deleteFn) {
	if (!list) return JC_AL__NULL;
	if ((list->flags & JC_AL_FLAG_OWN_ELEMENT) == 0) return JC_AL__NOT_CALLBACK;
	if (!cloneFn || !deleteFn) return JC_AL__NO_CALLBACK;
	list->clone = cloneFn;
	list->del = deleteFn;
	return JC_AL__SUCCESSFUL_OP;
}

// enable
void jcal_delete(jc_ArrayList list) {
	if (!list)return;
	alDestroyRange(list, 0, list->count);
	if (list->data)free(list->data);
	free(list);
}

// enable
size_t jcal_getLength(const jc_ArrayList list) {
	if (!list)return 0;
	if (!list->data)return 0;
	return list->count;
}

// enable
size_t jcal_getMaxLength(const jc_ArrayList list) {
	if (!list)return 0;
	return list->maxCount;
}

// enable
int jcal_getStatus(const jc_ArrayList list) {
	if (!list)return JC_AL__NULL;
	return list->status;
}

// enable
// 往大设可以，往小不能小于元素数量
int jcal_setMaxLength(jc_ArrayList list, size_t count) {
	if (!list)return JC_AL__NULL;
	if (list->status != JC_AL__AVAILABLE)return list->status;
	// 如果新的最大长度小于当前元素数量，返回错误
	if (count < list->count)return JC_AL__CAPACITY_LESS_THAN_MIN;
	// 如果新的最大长度等于当前最大长度，直接返回成功
	if (count == list->maxCount)return JC_AL__SUCCESSFUL_OP;
	// 其余情况均为重新分配内存

	if (!count) {
		free(list->data);
		list->data = NULL;
		list->maxCount = count;
		return JC_AL__SUCCESSFUL_OP;
	}

	// 如果新的最大长度*类型大小大于SIZE_MAX，返回错误
	if (count > SIZE_MAX / list->typeSize)return JC_AL__COUNT_TOO_LARGE;

	void* newData = realloc(list->data, count * list->typeSize);
	if (!newData)return JC_AL__REALLOCATION_FAILED;
	list->data = newData;
	list->maxCount = count;
	return JC_AL__SUCCESSFUL_OP;
}

// enable
// 销毁所有元素，保留容量（同 std::vector::clear）
int jcal_clear(jc_ArrayList list) {
	if (!list) return JC_AL__NULL;
	if (list->status != JC_AL__AVAILABLE) return list->status;
	alDestroyRange(list, 0, list->count);
	list->count = 0;
	return JC_AL__SUCCESSFUL_OP;
}

// enable
// 将内存降至刚好合适
int jcal_shrinkToFit(const jc_ArrayList list) {
	if (!list)return JC_AL__NULL;
	if (list->status != JC_AL__AVAILABLE)return list->status;

	if (list->count == list->maxCount)return JC_AL__SUCCESSFUL_OP;

	if (!list->count) {
		free(list->data);
		list->data = NULL;
		list->maxCount = 0;
		return JC_AL__SUCCESSFUL_OP;
	}

	if (list->count > SIZE_MAX / list->typeSize) return JC_AL__COUNT_TOO_LARGE;

	void* newData = realloc(list->data, list->count * list->typeSize);
	if (!newData)return JC_AL__REALLOCATION_FAILED;
	list->data = newData;
	list->maxCount = list->count;
	return JC_AL__SUCCESSFUL_OP;
}

// enable
// 预分配容量，如果 capacity 比当前 maxCount 小，则不执行任何操作
int jcal_reserve(jc_ArrayList list, size_t capacity) {
	if (!list) return JC_AL__NULL;
	if (list->status != JC_AL__AVAILABLE) return list->status;

	// 如果请求的容量比当前容量小或相等，直接返回成功（不做任何操作）
	if (capacity <= list->maxCount) return JC_AL__SUCCESSFUL_OP;

	// 边界检查：防止乘法溢出
	if (capacity > SIZE_MAX / list->typeSize) return JC_AL__COUNT_TOO_LARGE;

	void* newData = realloc(list->data, capacity * list->typeSize);
	if (!newData) return JC_AL__REALLOCATION_FAILED;

	list->data = newData;
	list->maxCount = capacity;

	return JC_AL__SUCCESSFUL_OP;
}

// enable
// 取元素。
//   copyOut != NULL：写一份副本（OWN 模式走 clone，调用方拥有；否则走 memcpy）
//   addrOut != NULL：写入元素在容器内的地址
//   两个都为 NULL 返回 JC_AL__NULL_RECEIVER
int jcal_getAt(const JC_ArrayList* const list, size_t index,
	void* copyOut, void** addrOut) {
	if (!list) return JC_AL__NULL;
	if (list->status != JC_AL__AVAILABLE) return list->status;
	if (!copyOut && !addrOut) return JC_AL__NULL_RECEIVER;
	if (index >= list->count) return JC_AL__INDEX_OUT_OF_BOUNDS;

	char* slot = (char*)list->data + index * list->typeSize;

	/* 先做副本：失败就直接返回，此时两个出参都没被写过 */
	if (copyOut) {
		if (list->flags & JC_AL_FLAG_OWN_ELEMENT) {
			char* tmp = (char*)malloc(list->typeSize);
			if (!tmp) return JC_AL__ALLOCATION_FAILED;

			memcpy(tmp, slot, list->typeSize);          /* 1. 浅拷贝 */
			int rc = list->clone(tmp);                  /* 2. 原地深化 */
			if (rc != 0) {
				free(tmp);                              /* 契约：clone 失败已自清 */
				return rc;                              /* 3. 原样透传调用方状态码 */
			}
			memcpy(copyOut, tmp, list->typeSize);       /* 4. 成功才交给调用方 */
			free(tmp);
		}
		else {
			memcpy(copyOut, slot, list->typeSize);
		}
	}

	/* 副本成功之后才写地址 */
	if (addrOut) {
		*addrOut = slot;
	}

	return JC_AL__SUCCESSFUL_OP;
}

int jcal_setAt(JC_ArrayList* const list, size_t index, const void* const content) {
	if (!list) return JC_AL__NULL;
	if (list->status != JC_AL__AVAILABLE) return list->status;
	if (!content) return JC_AL__NULL_CONTENT;
	if (index >= list->count) return JC_AL__INDEX_OUT_OF_BOUNDS;

	char* slot = (char*)list->data + index * list->typeSize;

	if (list->flags & JC_AL_FLAG_OWN_ELEMENT) {
		char* tmp = malloc(list->typeSize);
		if (!tmp) return JC_AL__ALLOCATION_FAILED;

		memcpy(tmp, content, list->typeSize);           /* 1. 浅拷贝到临时块 */
		int rc = list->clone(tmp);                      /* 2. 原地深化 */
		if (rc != 0) {
			free(tmp);
			return rc;                                  /* 3. 原样透传 */
		}

		list->del(slot);                                /* 4. 新元素成功后才销毁旧的 */
		memcpy(slot, tmp, list->typeSize);
		free(tmp);
	}
	else {
		memcpy(slot, content, list->typeSize);
	}

	return JC_AL__SUCCESSFUL_OP;
}

int jcal_pushBack(JC_ArrayList* const list, const void* const content) {
	if (!list)return JC_AL__NULL;
	return jcal_insertAt(list, content, list->count);
}

int jcal_pushFront(JC_ArrayList* const list, const void* const content) {
	if (!list)return JC_AL__NULL;
	return jcal_insertAt(list, content, 0);
}

int jcal_insertAt(JC_ArrayList* const list, const void* const content, size_t index) {
	if (!list) return JC_AL__NULL;
	if (list->status != JC_AL__AVAILABLE) return list->status;
	if (!content) return JC_AL__NULL_CONTENT;
	if (index > list->count) return JC_AL__INDEX_OUT_OF_BOUNDS;

	int st = JC_AL__SUCCESSFUL_OP;
	void* selfCopy = NULL;
	void* tmp = NULL;
	const void* src = content;
	char* base;

	if (alPointsInside(list, content)) {
		selfCopy = malloc(list->typeSize);
		if (!selfCopy) return JC_AL__ALLOCATION_FAILED;

		memcpy(selfCopy, content, list->typeSize);
		src = selfCopy;
	}

	// 扩容
	st = alGrow(list);
	if (st != JC_AL__SUCCESSFUL_OP) goto done;

	base = (char*)list->data;

	// 尾部插入
	if (index == list->count) {
		char* dest = base + list->count * list->typeSize;

		memcpy(dest, src, list->typeSize);

		if (list->flags & JC_AL_FLAG_OWN_ELEMENT) {
			int rc = list->clone(dest);
			if (rc != 0) {
				memset(dest, 0, list->typeSize);
				st = rc;
				goto done;
			}
		}

		list->count++;
		goto done;
	}

	// 中间/头部，无回调
	if ((list->flags & JC_AL_FLAG_OWN_ELEMENT) == 0) {
		char* dest = base + list->typeSize * (index + 1);
		char* from = base + list->typeSize * index;

		memmove(dest, from, (list->count - index) * list->typeSize);
		memcpy(from, src, list->typeSize);

		list->count++;
		goto done;
	}

	// 中间/头部，有回调：先 clone 到临时缓冲
	tmp = malloc(list->typeSize);
	if (!tmp) { st = JC_AL__ALLOCATION_FAILED; goto done; }

	memcpy(tmp, src, list->typeSize);
	{
		int rc = list->clone(tmp);
		if (rc != 0) { st = rc; goto done; }           /* 失败时数组一个字节都没动过 */
	}

	{
		char* dest = base + list->typeSize * (index + 1);
		char* from = base + list->typeSize * index;

		memmove(dest, from, (list->count - index) * list->typeSize);
		memcpy(from, tmp, list->typeSize);
	}

	list->count++;

done:
	free(tmp);
	free(selfCopy);
	return st;
}

int jcal_popBack(JC_ArrayList* const list) {
	if (!list)return JC_AL__NULL;
	if (list->status != JC_AL__AVAILABLE)return list->status;
	if (!list->count)return JC_AL__ALREADY_EMPTY;
	return jcal_removeAt(list, list->count - 1);
}

int jcal_popFront(JC_ArrayList* const list) {
	if (!list)return JC_AL__NULL;
	if (list->status != JC_AL__AVAILABLE)return list->status;
	if (!list->count)return JC_AL__ALREADY_EMPTY;
	return jcal_removeAt(list, 0);
}

int jcal_removeAt(JC_ArrayList* const list, size_t index) {
	if (!list)return JC_AL__NULL;
	if (list->status != JC_AL__AVAILABLE)return list->status;
	if (!list->count)return JC_AL__ALREADY_EMPTY;
	if (index >= list->count)return JC_AL__INDEX_OUT_OF_BOUNDS;

	char* victim = (char*)list->data + list->typeSize * index;
	alDestroyRange(list, index, index + 1);        // ← 先销毁
	if (index < list->count - 1) {
		memmove(victim, victim + list->typeSize,
			(list->count - index - 1) * list->typeSize);
	}
	list->count--;

	if (list->flags & JC_AL_FLAG_AUTO_SHRINK)alShrink(list);

	return JC_AL__SUCCESSFUL_OP;
}

const char* jcal_statusToCharArray(int status) {
	switch (status) {
		// 实例状态
	case JC_AL__NULL:                   return "null ArrayList";
	case JC_AL__AVAILABLE:              return "available ArrayList";
	case JC_AL__INVALID_TYPE_SIZE:      return "invalid type size";
	case JC_AL__ALREADY_EMPTY:          return "ArrayList already empty";
	case JC_AL__NO_CALLBACK:			return "ArrayList has no callback";
	case JC_AL__NOT_CALLBACK:			return "callback function is unused";

		// 操作状态
	case JC_AL__SUCCESSFUL_OP:          return "successful operation";
	case JC_AL__REALLOCATION_FAILED:    return "failed to realloc";
	case JC_AL__REALLOC_SIZE_MAX:       return "capacity reached SIZE_MAX / typeSize";
	case JC_AL__ALLOCATION_FAILED:		return "failed to alloc";

		// 参数状态
	case JC_AL__CAPACITY_LESS_THAN_MIN: return "capacity less than current count";
	case JC_AL__COUNT_TOO_LARGE:        return "count too large (count * typeSize overflows)";
	case JC_AL__NULL_RECEIVER:          return "receiver is null";
	case JC_AL__INDEX_OUT_OF_BOUNDS:    return "index out of bounds";
	case JC_AL__NULL_CONTENT:           return "content is null";

	default:                            return "unknown status";
	}
}