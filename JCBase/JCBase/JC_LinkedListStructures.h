#pragma once

#include <stddef.h>
#include "JC_LinkedListSrc.h"

typedef struct JC_LinkedList {
	JC_LinkedListNode* header;
	size_t count;
	size_t typeSize;
	int status;
	unsigned int flags;
	jcll_cloneFn clone;
	jcll_deleteFn del;
} JC_LinkedList;

typedef struct JC_LinkedListNode {
	JC_LinkedListNode* prior, * next;
	void* data;
	JC_LinkedList* owner;
} JC_LinkedListNode;