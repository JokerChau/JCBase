#include "JC_LinkedList.h"
#include "JC_LinkedListStructures.h"
#include <stdlib.h>
#include <string.h>

/*
flags |= MASK;    // 置位：这一位变 1
flags &= ~MASK;   // 清位：这一位变 0，其它位不动
flags & MASK;     // 查位：这一位是 1 就非 0，是 0 就是 0

unsigned int flags = OWN_ELEMENT | (1 << 2);   // 0000 0110

1. 某一位开没开
if (flags & OWN_ELEMENT)                       // 0000 0010 → 非 0，开了
if (flags & AUTO_SHRINK)                       // 0000 0000 → 0，没开

2. 是不是全都开了
unsigned int MASK = AUTO_SHRINK | OWN_ELEMENT; // 0000 0011
(flags & MASK) == MASK                         // 0000 0010 != 0000 0011 → 没全开
(flags & MASK) != 0                            // 0000 0010 非 0 → 但只有 OWN 开了

3. 任意一位开了
(flags & MASK) != 0
*/

// 生成一个自指结点，接管内容
static jc_LinkedListNode generateNode(const void* const content, jc_LinkedList owner) {
	jc_LinkedListNode node = (jc_LinkedListNode)malloc(sizeof(JC_LinkedListNode));
	if (!node)return node;
	node->data = (void*)content;
	node->next = node;
	node->prior = node;
	node->owner = owner;
	return node;
}

// 生成一个自指结点，拷贝内容，要注意node可能为NULL，实际上会通过status知道
static jc_LinkedListNode generateCopyNode(jc_LinkedList list, const void* const content, size_t len, int* status) {
	jc_LinkedListNode node = (jc_LinkedListNode)malloc(sizeof(JC_LinkedListNode));
	if (!node) {
		*status = JC_LL__ALLOCATION_FAILED;
		return node;
	}

	// node自指
	node->prior = node;
	node->next = node;
	node->owner = list;

	if (!content) {
		node->data = (void*)content;
		*status = JC_LL__SUCCESSFUL_OP;
		return node;
	}

	// 为内容申请内存，成功与否都更新状态
	void* ctnt = malloc(len);
	if (!ctnt) {
		*status = JC_LL__ALLOCATION_FAILED;
		free(node);
		return NULL;
	}

	memcpy(ctnt, content, len);

	// 拥有模式：在元素块上原地深拷贝
	if ((list->flags & JC_LL_FLAG_OWN_ELEMENT) != 0) {
		int rc = list->clone(ctnt);
		if (rc != 0) {
			free(ctnt);
			free(node);
			*status = rc;
			return NULL;
		}
	}

	node->data = ctnt;
	*status = JC_LL__SUCCESSFUL_OP;
	return node;
}

/* 判断list是否可用，返回状态码
static JC_LinkedListStatus isAvailable(jc_LinkedList list) {
	if (!list)return JC_LL__NULL;
	if (list->status != JC_LL__AVAILABLE)return list->status;
	return JC_LL__AVAILABLE;
}
*/

// 自动判断哪边更靠近index并返回index指向结点的指针，若index == list->count，则返回头结点
static jc_LinkedListNode toIndexNode(jc_LinkedList list, size_t index) {
	jc_LinkedListNode p = list->header;
	// 将p指向index所在结点
	if (index < list->count / 2) {
		for (size_t i = 0; i <= index; i++) {
			p = p->next;
		}
	}
	else {
		for (size_t i = 0; i < list->count - index; i++) {
			p = p->prior;
		}
	}
	return p;
}

// 摘链，不释放
static void getDownNode(jc_LinkedListNode node) {
	node->prior->next = node->next;
	node->next->prior = node->prior;
	node->owner = NULL;
}

// 删除所给结点，会释放该结点
static void deleteNode(jc_LinkedList list, jc_LinkedListNode node) {
	if (node->data) {
		if ((list->flags & JC_LL_FLAG_OWN_ELEMENT) != 0) list->del(node->data);
		free(node->data);
	}
	getDownNode(node);
	free(node);
}

// 在某个结点前推入结点
static void pushBefore(jc_LinkedListNode node, jc_LinkedListNode where) {
	node->prior = where->prior;
	node->next = where;
	where->prior->next = node;
	where->prior = node;
}

// 在某个结点后推入结点
static void pushAfter(jc_LinkedListNode node, jc_LinkedListNode where) {
	node->next = where->next;
	node->prior = where;
	where->next->prior = node;
	where->next = node;
}

// 自行保证list和index可用，index至少不能大于list->count，允许NULL data，不允许NULL node
static int insertCore(jc_LinkedList list, const void* const content, size_t index) {
	// 1. 找到索引所指向的结点
	jc_LinkedListNode node = toIndexNode(list, index);
	int status = JC_LL__SUCCESSFUL_OP;
	// 2. 生成一个自指结点
	jc_LinkedListNode tempNode = generateCopyNode(list, content, list->typeSize, &status);
	if (status != JC_LL__SUCCESSFUL_OP) {
		free(tempNode);
		return status;
	}
	// 3. 将结点前插
	pushBefore(tempNode, node);
	list->count++;
	return JC_LL__SUCCESSFUL_OP;
}

static int removeCore(jc_LinkedList list, size_t index) {
	// 1. 找到索引指向的结点
	jc_LinkedListNode node = toIndexNode(list, index);
	// 2. 摘链释放
	deleteNode(list, node);
	list->count--;
	return JC_LL__SUCCESSFUL_OP;
}

jc_LinkedList jcll_inner_new(size_t typeSize, unsigned int flags, jcll_cloneFn clone, jcll_deleteFn del) {
	// 申请临时内存
	jc_LinkedList temp = (jc_LinkedList)malloc(sizeof(JC_LinkedList));
	if (!temp)return NULL;
	temp->count = 0;
	temp->typeSize = typeSize;
	temp->header = NULL;
	temp->status = JC_LL__AVAILABLE;
	temp->flags = flags;
	temp->clone = clone;
	temp->del = del;

	// 处理非法类型
	if (!typeSize) {
		temp->status = JC_LL__INVALID_TYPE_SIZE;
		return temp;
	}

	// 拥有模式必须同时提供 clone 与 del，缺一个就清掉标签并报错
	if ((flags & JC_LL_FLAG_OWN_ELEMENT) != 0 && (!clone || !del)) {
		temp->status = JC_LL__NO_CALLBACK;
		temp->flags &= ~JC_LL_FLAG_OWN_ELEMENT;
		return temp;
	}

	// 添加哨兵结点
	jc_LinkedListNode tempNode = generateNode(NULL, temp);
	if (!tempNode) {
		temp->status = JC_LL__NULL_HEADER;
		return temp;
	}
	temp->header = tempNode;
	return temp;
}

unsigned int jcll_getFlags(const jc_LinkedList list) {
	if (!list) return 0;
	return list->flags;
}

int jcll_addFlags(jc_LinkedList list, unsigned int flags) {
	if (!list) return JC_LL__NULL;
	if (list->status != JC_LL__AVAILABLE) return list->status;
	if ((flags & JC_LL_FLAG_OWN_ELEMENT) != 0 && (!list->clone || !list->del))
		return JC_LL__NO_CALLBACK;
	list->flags |= flags;
	return JC_LL__SUCCESSFUL_OP;
}

int jcll_clearFlags(jc_LinkedList list, unsigned int flags) {
	if (!list) return JC_LL__NULL;
	list->flags &= ~flags;
	return JC_LL__SUCCESSFUL_OP;
}

int jcll_setCallback(jc_LinkedList list, jcll_cloneFn cloneFn, jcll_deleteFn deleteFn) {
	if (!list) return JC_LL__NULL;
	if ((list->flags & JC_LL_FLAG_OWN_ELEMENT) == 0) return JC_LL__NOT_CALLBACK;
	if (!cloneFn || !deleteFn) return JC_LL__NO_CALLBACK;
	list->clone = cloneFn;
	list->del = deleteFn;
	return JC_LL__SUCCESSFUL_OP;
}

void jcll_delete(jc_LinkedList list) {
	if (!list)return;
	if (list->header) {
		jc_LinkedListNode p = list->header->next;
		while (p != list->header) {
			jc_LinkedListNode q = p->next;
			deleteNode(list, p);
			p = q;
		}
		free(list->header);
	}
	free(list);
}

size_t jcll_getLength(const JC_LinkedList* const list) {
	if (!list)return 0;
	return list->count;
}

int jcll_getStatus(const JC_LinkedList* const list) {
	if (!list)return JC_LL__NULL;
	return list->status;
}

int jcll_clear(jc_LinkedList list) {
	JC_LinkedListStatus ts = jcll_getStatus(list);
	if (ts != JC_LL__AVAILABLE)return ts;

	jc_LinkedListNode p = list->header->next;
	while (p != list->header) {
		jc_LinkedListNode q = p->next;   // 先把下一个存下来
		deleteNode(list, p);             // 摘链 + 判空 + del + free，全在里面
		p = q;
	}
	list->count = 0;
	return JC_LL__SUCCESSFUL_OP;
}

const char* jcll_statusToCharArray(int status) {
	switch (status) {
	case JC_LL__NULL:                       return "null list";
	case JC_LL__AVAILABLE:                  return "available list";
	case JC_LL__INVALID_TYPE_SIZE:          return "invalid type size";
	case JC_LL__NULL_HEADER:                return "null header of this list";
	case JC_LL__NULL_NODE:					return "null node at index";
	case JC_LL__ALREADY_EMPTY:				return "empty list";
	case JC_LL__NOT_CALLBACK:				return "callback function is unused";
	case JC_LL__NO_CALLBACK:				return "LinkedList has no callback";

	case JC_LL__SUCCESSFUL_OP:              return "successful operation";
	case JC_LL__ALLOCATION_FAILED:          return "memory allocation failed";

	case JC_LL__INDEX_OUT_OF_BOUNDS:        return "index is out of bounds";
	case JC_LL__NULL_RECEIVER:				return "null receiver";

	case JC_LL__NULL_OWNER_LIST:			return "there's no owner list";
	case JC_LL__NODE_ON_LIST:				return "node is still on list";
	case JC_LL__HAS_OWNER:					return "node has already got owner list";
	case JC_LL__IS_HEADER:					return "node is header node";

	default:                                return "Unknown status";
	}
}

int jcll_getAt(const JC_LinkedList* const list, size_t index,
	void* copyOut, void** addrOut) {
	if (!list) return JC_LL__NULL;
	if (list->status != JC_LL__AVAILABLE) return list->status;
	if (!copyOut && !addrOut) return JC_LL__NULL_RECEIVER;
	if (index >= list->count) return JC_LL__INDEX_OUT_OF_BOUNDS;

	jc_LinkedListNode p = toIndexNode((jc_LinkedList)list, index);
	char* slot = (char*)p->data;

	if (copyOut) {
		if (!slot) {
			memset(copyOut, 0, list->typeSize);
		}
		else if ((list->flags & JC_LL_FLAG_OWN_ELEMENT) != 0) {
			char* tmp = (char*)malloc(list->typeSize);
			if (!tmp) return JC_LL__ALLOCATION_FAILED;

			// 浅拷贝
			memcpy(tmp, slot, list->typeSize);
			// 深拷贝
			int rc = list->clone(tmp);
			// 拷贝失败
			if (rc != 0) {
				free(tmp);
				return rc;
			}
			memcpy(copyOut, tmp, list->typeSize);
			free(tmp);
		}
		else {
			memcpy(copyOut, slot, list->typeSize);
		}
	}

	if (addrOut) {
		*addrOut = slot;
	}

	return JC_LL__SUCCESSFUL_OP;
}

int jcll_setAt(jc_LinkedList list, size_t index, const void* const content) {
	JC_LinkedListStatus ts = jcll_getStatus(list);
	if (ts != JC_LL__AVAILABLE)return ts;
	if (!list->count)return JC_LL__ALREADY_EMPTY;
	if (index >= list->count)return JC_LL__INDEX_OUT_OF_BOUNDS;

	jc_LinkedListNode temp = toIndexNode(list, index);

	// content 为 NULL：清空该结点内容（链表允许 NULL 内容）
	if (!content) {
		if (temp->data) {
			if ((list->flags & JC_LL_FLAG_OWN_ELEMENT) != 0) list->del(temp->data);
			free(temp->data);
			temp->data = NULL;
		}
		return JC_LL__SUCCESSFUL_OP;
	}

	// content 非 NULL：先在新块里浅拷贝 + 深拷贝，成功后才替换旧内容
	void* ctnt = malloc(list->typeSize);
	if (!ctnt)return JC_LL__ALLOCATION_FAILED;

	memcpy(ctnt, content, list->typeSize);                 // 浅拷贝

	if ((list->flags & JC_LL_FLAG_OWN_ELEMENT) != 0) {
		int rc = list->clone(ctnt);                        // 原地深拷贝
		if (rc != 0) {
			free(ctnt);                                    // 此时 ctnt 里是别人的指针，不能 del
			return rc;                                     // 旧内容一个字节都没动
		}
	}

	// 新的准备好了，再销毁旧的
	if (temp->data) {
		if ((list->flags & JC_LL_FLAG_OWN_ELEMENT) != 0) list->del(temp->data);
		free(temp->data);
	}
	temp->data = ctnt;

	return JC_LL__SUCCESSFUL_OP;
}

int jcll_insertAt(jc_LinkedList list, const void* const content, size_t index) {
	JC_LinkedListStatus ts = jcll_getStatus(list);
	if (ts != JC_LL__AVAILABLE)return ts;
	if (index > list->count)return JC_LL__INDEX_OUT_OF_BOUNDS;

	return insertCore(list, content, index);
}

int jcll_pushBack(jc_LinkedList list, const void* const content) {
	JC_LinkedListStatus ts = jcll_getStatus(list);
	if (ts != JC_LL__AVAILABLE)return ts;

	return insertCore(list, content, list->count);
}

int jcll_pushFront(jc_LinkedList list, const void* const content) {
	JC_LinkedListStatus ts = jcll_getStatus(list);
	if (ts != JC_LL__AVAILABLE)return ts;

	return insertCore(list, content, 0);
}

int jcll_removeAt(jc_LinkedList list, size_t index) {
	JC_LinkedListStatus ts = jcll_getStatus(list);
	if (ts != JC_LL__AVAILABLE)return ts;
	if (!list->count)return JC_LL__ALREADY_EMPTY;
	if (index >= list->count)return JC_LL__INDEX_OUT_OF_BOUNDS;

	return removeCore(list, index);
}

int jcll_popBack(jc_LinkedList list) {
	JC_LinkedListStatus ts = jcll_getStatus(list);
	if (ts != JC_LL__AVAILABLE)return ts;
	if (!list->count)return JC_LL__ALREADY_EMPTY;

	return removeCore(list, list->count - 1);
}

int jcll_popFront(jc_LinkedList list) {
	JC_LinkedListStatus ts = jcll_getStatus(list);
	if (ts != JC_LL__AVAILABLE)return ts;
	if (!list->count)return JC_LL__ALREADY_EMPTY;

	return removeCore(list, 0);
}

jc_LinkedListNode jcll_firstNode(jc_LinkedList list, int* status) {
	if (!list) { if (status) *status = JC_LL__NULL; return NULL; }
	if (!list->header) { if (status) *status = JC_LL__NULL_HEADER; return NULL; }
	if (!list->count) { if (status) *status = JC_LL__ALREADY_EMPTY; return NULL; }

	if (status) *status = JC_LL__SUCCESSFUL_OP;
	return list->header->next;
}

jc_LinkedListNode jcll_lastNode(jc_LinkedList list, int* status) {
	if (!list) { if (status) *status = JC_LL__NULL; return NULL; }
	if (!list->header) { if (status) *status = JC_LL__NULL_HEADER; return NULL; }
	if (!list->count) { if (status) *status = JC_LL__ALREADY_EMPTY; return NULL; }

	if (status) *status = JC_LL__SUCCESSFUL_OP;
	return list->header->prior;
}

jc_LinkedListNode jcll_next(jc_LinkedListNode node, int* status) {
	if (!node) { if (status) *status = JC_LL__NULL_NODE; return NULL; }
	if (!node->owner) { if (status) *status = JC_LL__NULL_OWNER_LIST; return NULL; }

	jc_LinkedListNode nxt = node->next;
	if (nxt == node->owner->header) nxt = node->owner->header->next;
	if (status) *status = JC_LL__SUCCESSFUL_OP;
	return nxt;
}

jc_LinkedListNode jcll_prev(jc_LinkedListNode node, int* status) {
	if (!node) { if (status) *status = JC_LL__NULL_NODE; return NULL; }
	if (!node->owner) { if (status) *status = JC_LL__NULL_OWNER_LIST; return NULL; }

	jc_LinkedListNode prior = node->prior;
	if (prior == node->owner->header) prior = node->owner->header->prior;
	if (status) *status = JC_LL__SUCCESSFUL_OP;
	return prior;
}

int jcll_getFrom(jc_LinkedListNode node, void* copyOut, void** addrOut) {
	if (!node) return JC_LL__NULL_NODE;
	if (!node->owner) return JC_LL__NULL_OWNER_LIST;
	if (node == node->owner->header) return JC_LL__IS_HEADER;
	if (!copyOut && !addrOut) return JC_LL__NULL_RECEIVER;

	jc_LinkedList list = node->owner;
	char* slot = (char*)node->data;

	if (copyOut) {
		if (!slot) {
			memset(copyOut, 0, list->typeSize);
		}
		else if ((list->flags & JC_LL_FLAG_OWN_ELEMENT) != 0) {
			char* tmp = (char*)malloc(list->typeSize);
			if (!tmp) return JC_LL__ALLOCATION_FAILED;

			memcpy(tmp, slot, list->typeSize);
			int rc = list->clone(tmp);
			if (rc != 0) {
				free(tmp);
				return rc;
			}
			memcpy(copyOut, tmp, list->typeSize);
			free(tmp);
		}
		else {
			memcpy(copyOut, slot, list->typeSize);
		}
	}

	if (addrOut) {
		*addrOut = slot;
	}

	return JC_LL__SUCCESSFUL_OP;
}

int jcll_setFor(jc_LinkedListNode node, const void* const content) {
	if (!node) return JC_LL__NULL_NODE;
	if (!node->owner) return JC_LL__NULL_OWNER_LIST;
	if (node == node->owner->header) return JC_LL__IS_HEADER;

	jc_LinkedList list = node->owner;

	if (!content) {
		if (node->data) {
			if ((list->flags & JC_LL_FLAG_OWN_ELEMENT) != 0) list->del(node->data);
			free(node->data);
			node->data = NULL;
		}
		return JC_LL__SUCCESSFUL_OP;
	}

	void* ctnt = malloc(list->typeSize);
	if (!ctnt) return JC_LL__ALLOCATION_FAILED;

	memcpy(ctnt, content, list->typeSize);

	if ((list->flags & JC_LL_FLAG_OWN_ELEMENT) != 0) {
		int rc = list->clone(ctnt);
		if (rc != 0) {
			free(ctnt);
			return rc;
		}
	}

	if (node->data) {
		if ((list->flags & JC_LL_FLAG_OWN_ELEMENT) != 0) list->del(node->data);
		free(node->data);
	}
	node->data = ctnt;

	return JC_LL__SUCCESSFUL_OP;
}

// 当结点仍然在链表上时使用
int jcll_removeOf(jc_LinkedListNode node) {
	if (!node) return JC_LL__NULL_NODE;
	if (!node->owner) return JC_LL__NULL_OWNER_LIST;
	if (node == node->owner->header) return JC_LL__IS_HEADER;

	jc_LinkedList list = node->owner;
	deleteNode(list, node);
	list->count--;
	return JC_LL__SUCCESSFUL_OP;
}

// 当结点不在链表上时用
int jcll_deleteNode(jc_LinkedListNode node, jcll_deleteFn delFn) {
	if (!node) return JC_LL__NULL_NODE;
	if (node->owner) return JC_LL__NODE_ON_LIST;
	if (delFn && node->data) delFn(node->data);
	free(node->data);
	free(node);
	return JC_LL__SUCCESSFUL_OP;
}

int jcll_takeChargeOf(jc_LinkedListNode node) {
	if (!node) return JC_LL__NULL_NODE;
	if (!node->owner) return JC_LL__SUCCESSFUL_OP;
	if (node == node->owner->header) return JC_LL__IS_HEADER;

	jc_LinkedList list = node->owner;
	getDownNode(node);
	list->count--;
	return JC_LL__SUCCESSFUL_OP;
}

int jcll_giveChargeTo(jc_LinkedList list, jc_LinkedListNode node, size_t index) {
	if (!list) return JC_LL__NULL;
	if (!node) return JC_LL__NULL_NODE;
	if (list->status != JC_LL__AVAILABLE) return list->status;
	if (node->owner) {
		if (node->owner == list) return JC_LL__SUCCESSFUL_OP;
		else return JC_LL__NODE_ON_LIST;
	}
	if (index > list->count) return JC_LL__INDEX_OUT_OF_BOUNDS;

	node->owner = list;
	jc_LinkedListNode tempNode = toIndexNode(list, index);
	pushBefore(node, tempNode);
	list->count++;
	return JC_LL__SUCCESSFUL_OP;
}

/*
int llGetFrontNode(const linkedList list, linkedListNode* out) {
	int ava = isAvailable(list);
	if (ava != IS_AVAILABLE)return ava;
	if (!list->count)return LL_ALREADYEMPTY;
	if (!out)return LL_NULLRECEIVER;
	*out = toTheIndex(list, 0);
	return LL_SUCCESSFULOP;
}

int llGetBackNode(const linkedList list, linkedListNode* out) {
	int ava = isAvailable(list);
	if (ava != IS_AVAILABLE)return ava;
	if (!list->count)return LL_ALREADYEMPTY;
	if (!out)return LL_NULLRECEIVER;
	*out = toTheIndex(list, list->count - 1);
	return LL_SUCCESSFULOP;
}

int llGetHeader(const linkedList list, linkedListNode* out) {
	int ava = isAvailable(list);
	if (ava != IS_AVAILABLE)return ava;
	if (!out)return LL_NULLRECEIVER;
	*out = list->header;
	return LL_SUCCESSFULOP;
}

int llGetNodeAt(const linkedList list, size_t index, linkedListNode* out) {
	int ava = isAvailable(list);
	if (ava != IS_AVAILABLE)return ava;
	if (!list->count)return LL_ALREADYEMPTY;
	if (index >= list->count)return LL_INDEXOUTOFBOUNDS;
	if (!out)return LL_NULLRECEIVER;
	*out = toTheIndex(list, index);
	return LL_SUCCESSFULOP;
}

int llNext(linkedListNode* node) {
	if (!node)return LL_NULLRECEIVER;
	if (!(*node))return LL_NULLNODE;
	*node = (*node)->next;
	return LL_SUCCESSFULOP;
}

int llPrev(linkedListNode* node) {
	if (!node)return LL_NULLRECEIVER;
	if (!(*node))return LL_NULLNODE;
	*node = (*node)->prior;
	return LL_SUCCESSFULOP;
}


int llGetFromNode(const linkedList list, const LinkedListNode* node, void* out) {
	int ava = isAvailable(list);
	if (ava != IS_AVAILABLE)return ava;
	if (!list->count)return LL_ALREADYEMPTY;
	if (!node)return LL_NULLNODE;
	if (node == list->header)return LL_ISHEADER;
	if (!out)return LL_NULLRECEIVER;

	memcpy(out, node->data, list->typeSize);
	return LL_SUCCESSFULOP;
}

int llSetOfNode(linkedList list, linkedListNode node, const void* content) {
	int ava = isAvailable(list);
	if (ava != IS_AVAILABLE)return ava;
	if (!list->count)return LL_ALREADYEMPTY;
	if (!node)return LL_NULLNODE;
	if (node == list->header)return LL_ISHEADER;
	if (!content)return LL_NULLCONTENT;

	memcpy(node->data, content, list->typeSize);
	return LL_SUCCESSFULOP;
}

int llInsertBefore(linkedList list, linkedListNode node, const void* content) {
	int ava = isAvailable(list);
	if (ava != IS_AVAILABLE)return ava;
	if (!list->count)return LL_ALREADYEMPTY;
	if (!node)return LL_NULLNODE;
	if (!content)return LL_NULLCONTENT;

	linkedListNode temp = (linkedListNode)malloc(sizeof(LinkedListNode));
	if (!temp)return LL_NULLNEWNODE;
	temp->data = malloc(list->typeSize);
	if (!temp->data) {
		free(temp);
		return LL_NULLDATA;
	}

	memcpy(temp->data, content, list->typeSize);
	pushBefore(temp, node);
	list->count++;
	return LL_SUCCESSFULOP;
}

int llInsertAfter(linkedList list, linkedListNode node, const void* content) {
	int ava = isAvailable(list);
	if (ava != IS_AVAILABLE)return ava;
	if (!list->count)return LL_ALREADYEMPTY;
	if (!node)return LL_NULLNODE;
	if (!content)return LL_NULLCONTENT;

	linkedListNode temp = (linkedListNode)malloc(sizeof(LinkedListNode));
	if (!temp)return LL_NULLNEWNODE;
	temp->data = malloc(list->typeSize);
	if (!temp->data) {
		free(temp);
		return LL_NULLDATA;
	}

	memcpy(temp->data, content, list->typeSize);
	pushAfter(temp, node);
	list->count++;
	return LL_SUCCESSFULOP;
}

int llRemoveNode(linkedList list, linkedListNode node) {
	int ava = isAvailable(list);
	if (ava != IS_AVAILABLE)return ava;
	if (!node)return LL_SUCCESSFULOP;
	if (node == list->header)return LL_HEADERDELETING;
	removeTheNode(node);
	list->count--;
	return LL_SUCCESSFULOP;
}


int llMoveBefore(linkedList list, linkedListNode node, linkedListNode pos) {
	int ava = isAvailable(list);
	if (ava != IS_AVAILABLE)return ava;
	if (!list->count)return LL_ALREADYEMPTY;
	if (!node)return LL_NULLNODE;
	if (node == list->header)return LL_ISHEADER;
	if (!pos)return LL_NULLNODE;
	if (node == pos)return LL_SUCCESSFULOP;

	getDownNode(node);
	pushBefore(node, pos);

	return LL_SUCCESSFULOP;
}

int llMoveAfter(linkedList list, linkedListNode node, linkedListNode pos) {
	int ava = isAvailable(list);
	if (ava != IS_AVAILABLE)return ava;
	if (!list->count)return LL_ALREADYEMPTY;
	if (!node)return LL_NULLNODE;
	if (node == list->header)return LL_ISHEADER;
	if (!pos)return LL_NULLNODE;
	if (node == pos)return LL_SUCCESSFULOP;

	getDownNode(node);
	pushAfter(node, pos);

	return LL_SUCCESSFULOP;
}

int llMoveToFront(linkedList list, linkedListNode node) {
	return llMoveAfter(list, node, list->header);
}

int llMoveToBack(linkedList list, linkedListNode node) {
	return llMoveBefore(list, node, list->header);
}


int llSpliceBack(linkedList front, linkedList back) {
	int ava = isAvailable(front);
	if (ava != IS_AVAILABLE)return ava;
	ava = isAvailable(back);
	if (ava != IS_AVAILABLE)return ava;
	if (front == back)return LL_SAMELL;
	if (!front->count || !back->count)return LL_ALREADYEMPTY;
	// 在链表后面拼接另一个链表，front的header仍然为原头节点，back不可用，记得释放
	// front的尾结点连上back的第一个数据结点
	front->header->prior->next = back->header->next;
	// back的第一个数据结点接上front的第一个数据结点
	back->header->next->prior = front->header->prior;
	// front的头结点连上back的尾结点
	front->header->prior = back->header->prior;
	// back的尾结点接上front的头结点
	back->header->prior->next = front->header;

	front->count += back->count;
	free(back->header);
	back->header = NULL;

	return LL_SUCCESSFULOP;
}

int llSpliceBefore(linkedList hold, linkedListNode node, linkedList material) {
	int ava = isAvailable(hold);
	if (ava != IS_AVAILABLE)return ava;
	ava = isAvailable(material);
	if (ava != IS_AVAILABLE)return ava;
	if (hold == material)return LL_SAMELL;
	if (!hold->count || !material->count)return LL_ALREADYEMPTY;
	if (!node)return LL_NULLNODE;

	node->prior->next = material->header->next;
	material->header->next->prior = node->prior;
	material->header->prior->next = node;
	node->prior = material->header->prior;

	hold->count += material->count;
	free(material->header);
	material->header = NULL;

	return LL_SUCCESSFULOP;
}

int llSpliceAfter(linkedList hold, linkedListNode node, linkedList material) {
	int ava = isAvailable(hold);
	if (ava != IS_AVAILABLE)return ava;
	ava = isAvailable(material);
	if (ava != IS_AVAILABLE)return ava;
	if (hold == material)return LL_SAMELL;
	if (!hold->count || !material->count)return LL_ALREADYEMPTY;
	if (!node)return LL_NULLNODE;

	node->next->prior = material->header->prior;
	material->header->prior->next = node->next;
	material->header->next->prior = node;
	node->next = material->header->next;

	hold->count += material->count;
	free(material->header);
	material->header = NULL;

	return LL_SUCCESSFULOP;
}

int llSpliceAt(linkedList hold, size_t index, linkedList material) {
	int ava = isAvailable(hold);
	if (ava != IS_AVAILABLE)return ava;
	ava = isAvailable(material);
	if (ava != IS_AVAILABLE)return ava;
	if (hold == material)return LL_SAMELL;
	if (!hold->count || !material->count)return LL_ALREADYEMPTY;
	if (index > hold->count)return LL_INDEXOUTOFBOUNDS;
	if (index == 0)return llSpliceBefore(hold, hold->header->next, material);
	if (index == hold->count)return llSpliceBack(hold, material);

	linkedListNode temp = toTheIndex(hold, index);
	return llSpliceBefore(hold, temp, material);
}


int llClearInRange(linkedList list, size_t start, size_t end) {
	int ava = isAvailable(list);
	if (ava != IS_AVAILABLE)return ava;
	if (!list->count)return LL_ALREADYEMPTY;
	if (start > end || end > list->count)return LL_INDEXOUTOFBOUNDS;
	if (start == end)return LL_EMPTYRANGE;

	linkedListNode p = toTheIndex(list, start);
	linkedListNode w = p->prior;
	for (size_t i = start; i < end; i++) {
		if (p->data)free(p->data);
		linkedListNode q = p;
		p = p->next;
		free(q);
	}
	w->next = p;
	p->prior = w;

	list->count -= end - start;
	return LL_SUCCESSFULOP;
}
*/