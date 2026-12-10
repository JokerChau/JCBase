# LinkedList
## Other Languages md
### 简体中文
[LinkedList.md 简中版](LinkedList.md)
## Overview

LinkedList is a **circular doubly linked list with a sentinel node**. Every node is allocated separately and stores its own `typeSize`-byte copy of the content; the header node holds no data and only ties the list into a ring.

```
header -> [first] <-> [second] <-> ... <-> [last] -> back to header
```

- `header->next` is the first data node, `header->prior` is the last data node
- When the list is empty, `header->next == header->prior == header`
- Every data node carries an `owner` pointer back to its list; the header's `owner` points at the list too
- Once a node is detached, `owner` is set to **NULL**, meaning "no longer on a list"

## Flags

```c
#define JC_LL_FLAG_OWN_ELEMENT (1 << 0)
```

- **`JC_LL_FLAG_OWN_ELEMENT`** - the container owns the element content: `clone` is called when an element enters the list and `delete` when it leaves; both callbacks must be provided at construction time

## Callback Contract

```c
typedef int (*jcll_cloneFn)(void* ele);
typedef void (*jcll_deleteFn)(void* ele);
```

**`clone`**

- Takes a single argument pointing at **the element block the container has just shallow-copied**
- The callback must deep-copy **in place**, replacing internal pointers with newly allocated resources
- Must fill all `typeSize` bytes
- Returns **0** on success
- On failure it must release whatever it has already allocated; the container frees the element block and **will not call `delete`**

**`delete`**

- Takes a single argument pointing at the element block
- Only releases the resources held inside the element
- **Must not free `ele` itself**

## Interface Description

### jc_LinkedList jcll_inner_new(size_t typeSize, unsigned int flags, jcll_cloneFn clone, jcll_deleteFn del)
> This is the internal construction interface. It creates an empty instance with a sentinel node.<br>
**Note: When typeSize is 0 the status is JC_LL__INVALID_TYPE_SIZE; when flags contain JC_LL_FLAG_OWN_ELEMENT but clone or del is NULL the status is JC_LL__NO_CALLBACK and the flag is cleared; when the sentinel node cannot be allocated the status is JC_LL__NULL_HEADER; only a failed allocation of the instance itself returns NULL; an instance with an abnormal status is still returned and must be released as usual.**<br>
#### *Interface behavior:*<br>
1. A failed `malloc` of the instance returns **NULL**
2. `typeSize == 0` returns an instance with status **JC_LL__INVALID_TYPE_SIZE** and **no sentinel node**
3. **OWN_ELEMENT** without callbacks returns an instance with status **JC_LL__NO_CALLBACK** and clears the flag
4. Otherwise a sentinel node is allocated; failure sets the status to **JC_LL__NULL_HEADER**
5. The recommended construction macros are:

```c
#define jcll_newOf(type)                              jcll_inner_new(sizeof(type), 0, NULL, NULL)
#define jcll_newOfWithFlags(type, flags)              jcll_inner_new(sizeof(type), flags, NULL, NULL)
#define jcll_newOfOwnElement(type, cloneFn, deleteFn) jcll_inner_new(sizeof(type), JC_LL_FLAG_OWN_ELEMENT, (jcll_cloneFn)cloneFn, (jcll_deleteFn)deleteFn)
```
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	int fail = 0;
	if (!list || jcll_getStatus(&*list) != JC_LL__AVAILABLE) fail = 1;
	jcll_delete(list);
	return fail;
}
```

### unsigned int jcll_getFlags(const jc_LinkedList list)
> This is a public library interface. It returns the current flag bitmask of the instance.<br>
**Note: Passing NULL returns 0.**<br>
#### *Interface behavior:*<br>
1. **list** being **NULL** returns **0**
2. Otherwise returns `list->flags`
```C
#include "JC_LinkedList.h"

/* Ownership mode requires both clone and delete; if either is missing the flag is
   cleared and the status becomes JC_LL__NO_CALLBACK.
   int has no internal resource: clone reports success and delete does nothing. */
static int clone_int(void* ele) {
	(void)ele;
	return 0;
}

static void delete_int(void* ele) {
	(void)ele;
}

int main(void) {
	jc_LinkedList list = jcll_newOfOwnElement(int, clone_int, delete_int);
	int fail = 0;
	if (!(jcll_getFlags(list) & JC_LL_FLAG_OWN_ELEMENT)) fail = 1;
	jcll_delete(list);
	return fail;
}
```

### int jcll_addFlags(jc_LinkedList list, unsigned int flags)
> This is a public library interface. It appends flag bits.<br>
**Note: A NULL list returns JC_LL__NULL; an instance status other than JC_LL__AVAILABLE returns that status; appending JC_LL_FLAG_OWN_ELEMENT to an instance without callbacks returns JC_LL__NO_CALLBACK without modifying the flags.**<br>
#### *Interface behavior:*<br>
1. **list** is checked first, then **status**
2. Appending **OWN_ELEMENT** requires both `clone` and `del` to be non-**NULL**
3. On success it performs `flags |=`
4. Existing nodes are not retroactively deep-copied
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	int fail = 0;
	if (jcll_addFlags(list, JC_LL_FLAG_OWN_ELEMENT) != JC_LL__NO_CALLBACK) fail = 1;
	jcll_delete(list);
	return fail;
}
```

### int jcll_clearFlags(jc_LinkedList list, unsigned int flags)
> This is a public library interface. It clears the given flag bits.<br>
**Note: A NULL list returns JC_LL__NULL; clearing JC_LL_FLAG_OWN_ELEMENT means the resources inside existing nodes are no longer released by delete.**<br>
#### *Interface behavior:*<br>
1. **list** being **NULL** returns **JC_LL__NULL**
2. Otherwise performs `flags &= ~flags`
3. No compensation is made for existing nodes
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOfWithFlags(int, JC_LL_FLAG_OWN_ELEMENT);
	int fail = 0;
	if (jcll_clearFlags(list, JC_LL_FLAG_OWN_ELEMENT) != JC_LL__SUCCESSFUL_OP) fail = 1;
	jcll_delete(list);
	return fail;
}
```

### int jcll_setCallback(jc_LinkedList list, jcll_cloneFn cloneFn, jcll_deleteFn deleteFn)
> This is a public library interface. It replaces the current callback pair.<br>
**Note: A NULL list returns JC_LL__NULL; an instance without JC_LL_FLAG_OWN_ELEMENT returns JC_LL__NOT_CALLBACK; a NULL callback returns JC_LL__NO_CALLBACK; after replacing callbacks at runtime, existing nodes were still allocated by the old callbacks.**<br>
#### *Interface behavior:*<br>
1. Check order: **list** -> whether **OWN_ELEMENT** is enabled -> the two callbacks
2. On success it replaces `clone` and `del` directly
3. Existing nodes are not re-processed
```C
#include "JC_LinkedList.h"

static int my_clone(void* ele) {
	*(int*)ele = *(int*)ele;
	return 0;
}

static void my_del(void* ele) {
	(void)ele;
}

int main(void) {
	jc_LinkedList list = jcll_newOfOwnElement(int, my_clone, my_del);
	int fail = 0;
	if (jcll_setCallback(list, my_clone, my_del) != JC_LL__SUCCESSFUL_OP) fail = 1;
	jcll_delete(list);
	return fail;
}
```

### void jcll_delete(jc_LinkedList list)
> This is a public library interface with no return value. It releases the whole list.<br>
**Note: Passing NULL will not crash; in owned mode the delete callback is called for every data node; the sentinel node is freed last.**<br>
#### *Interface behavior:*<br>
1. **list** being **NULL** returns immediately
2. Walks from `header->next` until `header`, releasing each data node (calling `del` first in owned mode)
3. Frees the sentinel node and the instance
4. Even an instance with an abnormal status (e.g. `NULL_HEADER`) is released safely
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	jcll_delete(list);
	jcll_delete(NULL);
	return 0;
}
```

### size_t jcll_getLength(const JC_LinkedList* const list)
> This is a public library interface. It returns the element count.<br>
**Note: Passing NULL returns 0; the length is the counter maintained by the instance.**<br>
#### *Interface behavior:*<br>
1. **list** being **NULL** returns **0**
2. Otherwise returns `count`
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	int fail = 0;
	if (jcll_getLength(&*list) != 0) fail = 1;
	jcll_delete(list);
	return fail;
}
```

### int jcll_getStatus(const JC_LinkedList* const list)
> This is a public library interface. It returns the status code.<br>
**Note: Passing NULL returns JC_LL__NULL.**<br>
#### *Interface behavior:*<br>
1. **list** being **NULL** returns **JC_LL__NULL**
2. Otherwise returns `status`
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	int fail = 0;
	if (jcll_getStatus(&*list) != JC_LL__AVAILABLE) fail = 1;
	jcll_delete(list);
	return fail;
}
```

### int jcll_clear(jc_LinkedList list)
> This is a public library interface. It destroys every data node but keeps the sentinel and the instance.<br>
**Note: A NULL list returns JC_LL__NULL; in owned mode every node's delete callback is called; count becomes 0 while the sentinel and its ring stay intact.**<br>
#### *Interface behavior:*<br>
1. **jcll_getStatus** is used, and an abnormal status is returned as is
2. Walks from `header->next`, deleting every data node
3. `count` is set to **0**
4. The sentinel's `next` / `prior` still point to itself
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	int a = 1;
	jcll_pushBack(list, &a);

	int fail = 0;
	if (jcll_clear(list) != JC_LL__SUCCESSFUL_OP) fail = 1;
	if (jcll_getLength(&*list) != 0) fail = 1;

	jcll_delete(list);
	return fail;
}
```

### const char* jcll_statusToCharArray(int status)
> This is a public library interface. It returns a readable string for the given status code.<br>
**Note: The returned string is static; the caller must not and need not free it; unknown statuses return "Unknown status" (capital U).**<br>
#### *Interface behavior:*<br>
1. Translates every enumerator of `JC_LinkedListStatus` into an English description
2. Returns **"Unknown status"** for any value outside the enumeration
3. The returned pointer is never NULL
```C
#include "JC_LinkedList.h"
#include <stdio.h>

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	printf("%s\n", jcll_statusToCharArray(jcll_getStatus(&*list)));
	jcll_delete(list);
	return 0;
}
```

### int jcll_getAt(const JC_LinkedList* const list, size_t index, void* copyOut, void** addrOut)
> This is a public library interface. It reads an element by index and offers two semantics; at least one out-parameter must be given.<br>
**Note: A NULL list returns JC_LL__NULL; an instance status other than JC_LL__AVAILABLE returns that status; both out-parameters NULL returns JC_LL__NULL_RECEIVER; an out-of-range index returns JC_LL__INDEX_OUT_OF_BOUNDS; when a node's content is NULL, copyOut is zero-filled; in owned mode copyOut goes through clone and yields an independent copy.**<br>
#### *Interface behavior:*<br>
1. Check order: **list** -> **status** -> the two out-parameters -> **index**
2. `copyOut`: a **NULL** content is zero-filled with `memset`; owned mode allocates a temporary block, `memcpy`s, then `clone`s; byte mode uses `memcpy` directly
3. `addrOut`: writes the address of the node's data block, which may be **NULL**
4. There is no reallocation (the list has no contiguous buffer), but the address becomes invalid once the node is removed
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	int a = 42;
	jcll_pushBack(list, &a);

	int out = 0;
	int fail = 0;
	if (jcll_getAt(&*list, 0, &out, NULL) != JC_LL__SUCCESSFUL_OP || out != 42) fail = 1;

	jcll_delete(list);
	return fail;
}
```

### int jcll_setAt(jc_LinkedList list, size_t index, const void* const content)
> This is a public library interface. It replaces the content of the node at the given index.<br>
**Note: A NULL list returns JC_LL__NULL; an instance status other than JC_LL__AVAILABLE returns that status; an empty list returns JC_LL__ALREADY_EMPTY; an out-of-range index returns JC_LL__INDEX_OUT_OF_BOUNDS; a NULL content means "clear this node" rather than an error; in owned mode a failed clone leaves the old content untouched.**<br>
#### *Interface behavior:*<br>
1. Check order: **status** -> emptiness -> **index**
2. **content** is **NULL**: frees the old data block (calling `del` first in owned mode), sets `data` to **NULL**, and returns success
3. Non-**NULL**: `malloc` a new block -> `memcpy` -> `clone` in owned mode; on failure the new block is freed and the error code is returned unchanged
4. Only after the new content is ready is the old one destroyed and replaced
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	int a = 1, b = 2;
	jcll_pushBack(list, &a);

	int fail = 0;
	if (jcll_setAt(list, 0, &b) != JC_LL__SUCCESSFUL_OP) fail = 1;

	int out = 0;
	if (jcll_getAt(&*list, 0, &out, NULL) != JC_LL__SUCCESSFUL_OP || out != 2) fail = 1;

	jcll_delete(list);
	return fail;
}
```

### int jcll_insertAt(jc_LinkedList list, const void* const content, size_t index)
> This is a public library interface. It inserts a new node at the given index.<br>
**Note: A NULL list returns JC_LL__NULL; an instance status other than JC_LL__AVAILABLE returns that status; an index greater than count returns JC_LL__INDEX_OUT_OF_BOUNDS; content may be NULL (creating a node with NULL content); a failed node or content allocation returns JC_LL__ALLOCATION_FAILED; in owned mode a failed clone returns the clone error code and nothing is inserted.**<br>
#### *Interface behavior:*<br>
1. **status** and **index** are checked (`index <= count` is valid)
2. `toIndexNode` locates the insertion point; for indices in the first half it walks forward from the header, otherwise backward
3. `generateCopyNode` allocates the node, then `typeSize` bytes, and `memcpy`s
4. In owned mode the new block is `clone`d; failure frees the block and the node and returns the error code
5. `pushBefore` links it before the target node and `count++`
6. Time complexity is O(N)
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	int a = 1, b = 2;
	jcll_pushBack(list, &a);

	int fail = 0;
	if (jcll_insertAt(list, &b, 0) != JC_LL__SUCCESSFUL_OP) fail = 1;
	if (jcll_getLength(&*list) != 2) fail = 1;

	jcll_delete(list);
	return fail;
}
```

### int jcll_pushBack(jc_LinkedList list, const void* const content)
> This is a public library interface. It appends a node at the end.<br>
**Note: Equivalent to inserting at index == count; content may be NULL; time complexity is O(1).**<br>
#### *Interface behavior:*<br>
1. **status** is checked
2. Uses `list->count` as the insertion position
3. Links it directly before the sentinel node
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	int a = 1;
	int fail = 0;
	if (jcll_pushBack(list, &a) != JC_LL__SUCCESSFUL_OP) fail = 1;
	if (jcll_getLength(&*list) != 1) fail = 1;
	jcll_delete(list);
	return fail;
}
```

### int jcll_pushFront(jc_LinkedList list, const void* const content)
> This is a public library interface. It inserts a node at the front.<br>
**Note: Equivalent to inserting at index == 0; content may be NULL; time complexity is O(1).**<br>
#### *Interface behavior:*<br>
1. **status** is checked
2. Uses **0** as the insertion position
3. Links it directly after the sentinel node
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	int a = 1;
	int fail = 0;
	if (jcll_pushFront(list, &a) != JC_LL__SUCCESSFUL_OP) fail = 1;
	jcll_delete(list);
	return fail;
}
```

### int jcll_popBack(jc_LinkedList list)
> This is a public library interface. It removes the last node.<br>
**Note: An empty list returns JC_LL__ALREADY_EMPTY; in owned mode the delete callback is called on the removed node; time complexity is O(1).**<br>
#### *Interface behavior:*<br>
1. **status** and emptiness are checked
2. Equivalent to `jcll_removeAt(list, count - 1)`
3. Unlinks, destroys the content, and `count--`
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	int a = 1;
	jcll_pushBack(list, &a);

	int fail = 0;
	if (jcll_popBack(list) != JC_LL__SUCCESSFUL_OP) fail = 1;
	if (jcll_getLength(&*list) != 0) fail = 1;

	jcll_delete(list);
	return fail;
}
```

### int jcll_popFront(jc_LinkedList list)
> This is a public library interface. It removes the first node.<br>
**Note: An empty list returns JC_LL__ALREADY_EMPTY; in owned mode the delete callback is called on the removed node; time complexity is O(1).**<br>
#### *Interface behavior:*<br>
1. **status** and emptiness are checked
2. Equivalent to `jcll_removeAt(list, 0)`
3. Unlinks, destroys the content, and `count--`
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	int a = 1;
	jcll_pushBack(list, &a);

	int fail = 0;
	if (jcll_popFront(list) != JC_LL__SUCCESSFUL_OP) fail = 1;
	if (jcll_getLength(&*list) != 0) fail = 1;

	jcll_delete(list);
	return fail;
}
```

### int jcll_removeAt(jc_LinkedList list, size_t index)
> This is a public library interface. It removes the node at the given index.<br>
**Note: A NULL list returns JC_LL__NULL; an instance status other than JC_LL__AVAILABLE returns that status; an empty list returns JC_LL__ALREADY_EMPTY; an out-of-range index returns JC_LL__INDEX_OUT_OF_BOUNDS; in owned mode the content is destroyed before the node is unlinked and freed.**<br>
#### *Interface behavior:*<br>
1. Check order: **status** -> emptiness -> **index**
2. `toIndexNode` locates the node
3. `deleteNode`: in owned mode `del(data)`, then `free(data)`, unlink, `free(node)`
4. `count--`
5. Time complexity is O(N)
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	int a = 1, b = 2;
	jcll_pushBack(list, &a);
	jcll_pushBack(list, &b);

	int fail = 0;
	if (jcll_removeAt(list, 0) != JC_LL__SUCCESSFUL_OP) fail = 1;
	if (jcll_getLength(&*list) != 1) fail = 1;

	jcll_delete(list);
	return fail;
}
```

### jc_LinkedListNode jcll_firstNode(jc_LinkedList list, int* status)
> This is a public library interface. It returns the first data node.<br>
**Note: A NULL list returns NULL and sets *status to JC_LL__NULL; a missing sentinel sets JC_LL__NULL_HEADER; an empty list sets JC_LL__ALREADY_EMPTY; status may be NULL.**<br>
#### *Interface behavior:*<br>
1. **list**, **header**, and **count** are checked in order
2. On success `*status` is **JC_LL__SUCCESSFUL_OP** and `header->next` is returned
3. An empty list does **not** return the sentinel; NULL is returned with status **ALREADY_EMPTY**
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	int a = 1;
	jcll_pushBack(list, &a);

	int status = 0;
	jc_LinkedListNode first = jcll_firstNode(list, &status);
	int fail = 0;
	if (status != JC_LL__SUCCESSFUL_OP || !first) fail = 1;

	jcll_delete(list);
	return fail;
}
```

### jc_LinkedListNode jcll_lastNode(jc_LinkedList list, int* status)
> This is a public library interface. It returns the last data node.<br>
**Note: The status codes match jcll_firstNode; on success it returns header->prior.**<br>
#### *Interface behavior:*<br>
1. **list**, **header**, and **count** are checked in order
2. On success `*status` is **JC_LL__SUCCESSFUL_OP** and `header->prior` is returned
3. An empty list returns NULL with status **ALREADY_EMPTY**
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	int a = 1;
	jcll_pushBack(list, &a);

	int status = 0;
	jc_LinkedListNode last = jcll_lastNode(list, &status);
	int fail = 0;
	if (status != JC_LL__SUCCESSFUL_OP || !last) fail = 1;

	jcll_delete(list);
	return fail;
}
```

### jc_LinkedListNode jcll_next(jc_LinkedListNode node, int* status)
> This is a public library interface. It returns the successor of the given node.<br>
**Note: A NULL node returns NULL and sets JC_LL__NULL_NODE; a detached node (owner is NULL) sets JC_LL__NULL_OWNER_LIST; **this function wraps around** - the successor of the last node is the first data node, not the sentinel.**<br>
#### *Interface behavior:*<br>
1. **node** and **owner** are checked
2. `node->next` is taken
3. If the result is the sentinel it is replaced by `header->next`, so traversal returns to the first data node
4. In a single-node list, `next` returns the node itself
5. Traversal must either count or remember the starting node, otherwise it loops forever
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	int a = 1, b = 2;
	jcll_pushBack(list, &a);
	jcll_pushBack(list, &b);

	int status = 0;
	jc_LinkedListNode first = jcll_firstNode(list, &status);
	jc_LinkedListNode second = jcll_next(first, &status);
	jc_LinkedListNode backToFirst = jcll_next(second, &status);

	int fail = 0;
	if (second == first || backToFirst != first) fail = 1;

	jcll_delete(list);
	return fail;
}
```

### jc_LinkedListNode jcll_prev(jc_LinkedListNode node, int* status)
> This is a public library interface. It returns the predecessor of the given node.<br>
**Note: The status codes match jcll_next; **it also wraps around** - the predecessor of the first data node is the last data node.**<br>
#### *Interface behavior:*<br>
1. **node** and **owner** are checked
2. `node->prior` is taken
3. If the result is the sentinel it is replaced by `header->prior`
4. In a single-node list, `prev` returns the node itself
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	int a = 1, b = 2;
	jcll_pushBack(list, &a);
	jcll_pushBack(list, &b);

	int status = 0;
	jc_LinkedListNode last = jcll_lastNode(list, &status);
	jc_LinkedListNode backToFirst = jcll_next(last, &status);

	int fail = 0;
	if (backToFirst == last) fail = 1;

	jcll_delete(list);
	return fail;
}
```

### int jcll_getFrom(jc_LinkedListNode node, void* copyOut, void** addrOut)
> This is a public library interface. It reads content through a node, with the same semantics as jcll_getAt.<br>
**Note: A NULL node returns JC_LL__NULL_NODE; a detached node returns JC_LL__NULL_OWNER_LIST; the sentinel returns JC_LL__IS_HEADER; both out-parameters NULL returns JC_LL__NULL_RECEIVER.**<br>
#### *Interface behavior:*<br>
1. Check order: **node** -> **owner** -> whether it is the sentinel -> the two out-parameters
2. The rest matches **jcll_getAt** (NULL content is zero-filled, owned mode goes through clone)
3. The element type is inferred from `owner->typeSize`, so it need not be passed
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	int a = 42;
	jcll_pushBack(list, &a);

	int status = 0;
	jc_LinkedListNode first = jcll_firstNode(list, &status);

	int out = 0;
	int fail = 0;
	if (jcll_getFrom(first, &out, NULL) != JC_LL__SUCCESSFUL_OP || out != 42) fail = 1;

	jcll_delete(list);
	return fail;
}
```

### int jcll_setFor(jc_LinkedListNode node, const void* const content)
> This is a public library interface. It sets content through a node, with the same semantics as jcll_setAt.<br>
**Note: A NULL node returns JC_LL__NULL_NODE; a detached node returns JC_LL__NULL_OWNER_LIST; the sentinel returns JC_LL__IS_HEADER; a NULL content means "clear this node".**<br>
#### *Interface behavior:*<br>
1. Check order: **node** -> **owner** -> whether it is the sentinel
2. **content** is **NULL**: frees the old content (calling `del` first in owned mode) and sets `data` to **NULL**
3. Non-**NULL**: a new block is shallow-copied, then `clone`d in owned mode, and only then replaces the old content
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	int a = 1, b = 2;
	jcll_pushBack(list, &a);

	int status = 0;
	jc_LinkedListNode first = jcll_firstNode(list, &status);

	int fail = 0;
	if (jcll_setFor(first, &b) != JC_LL__SUCCESSFUL_OP) fail = 1;

	jcll_delete(list);
	return fail;
}
```

### int jcll_removeOf(jc_LinkedListNode node)
> This is a public library interface. It removes the node from its list and frees it.<br>
**Note: A NULL node returns JC_LL__NULL_NODE; a detached node returns JC_LL__NULL_OWNER_LIST; the sentinel returns JC_LL__IS_HEADER; the node pointer becomes invalid immediately after removal; in owned mode the delete callback is called.**<br>
#### *Interface behavior:*<br>
1. **node**, **owner**, and sentinel status are checked
2. The `owner` is saved first, then `deleteNode` runs (destroy content, unlink, free the node)
3. Finally `count--`
4. Do not use `node` after this call
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	int a = 1;
	jcll_pushBack(list, &a);

	int status = 0;
	jc_LinkedListNode first = jcll_firstNode(list, &status);

	int fail = 0;
	if (jcll_removeOf(first) != JC_LL__SUCCESSFUL_OP) fail = 1;
	if (jcll_getLength(&*list) != 0) fail = 1;

	jcll_delete(list);
	return fail;
}
```

### int jcll_deleteNode(jc_LinkedListNode node, jcll_deleteFn delFn)
> This is a public library interface. It destroys a node that is **already detached** from any list.<br>
**Note: A NULL node returns JC_LL__NULL_NODE; a node still on a list (owner is not NULL) returns JC_LL__NODE_ON_LIST; delFn may be NULL; the caller must ensure delFn matches the node content.**<br>
#### *Interface behavior:*<br>
1. **node** is checked, then whether it is detached
2. If `delFn` is non-**NULL** and the content is non-**NULL**, it is called
3. `free(data)` and `free(node)`
4. Unlike **jcll_removeOf**, this only handles detached nodes and never touches `count`
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	int a = 1;
	jcll_pushBack(list, &a);

	int status = 0;
	jc_LinkedListNode first = jcll_firstNode(list, &status);
	jcll_takeChargeOf(first);

	int fail = 0;
	if (jcll_deleteNode(first, NULL) != JC_LL__SUCCESSFUL_OP) fail = 1;

	jcll_delete(list);
	return fail;
}
```

### int jcll_takeChargeOf(jc_LinkedListNode node)
> This is a public library interface. It detaches the node from the list **without freeing it**, handing it to the caller.<br>
**Note: A NULL node returns JC_LL__NULL_NODE; a node already detached returns JC_LL__SUCCESSFUL_OP immediately; the sentinel returns JC_LL__IS_HEADER; on success node->owner is NULL and the caller must eventually release it with jcll_deleteNode.**<br>
#### *Interface behavior:*<br>
1. **node** is checked
2. An already detached node (`owner == NULL`) returns success idempotently
3. The sentinel returns **JC_LL__IS_HEADER**
4. Otherwise it is unlinked, `owner` is set to **NULL**, and `count--`
5. The node content stays as is; `del` is not called
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	int a = 1;
	jcll_pushBack(list, &a);

	int status = 0;
	jc_LinkedListNode first = jcll_firstNode(list, &status);

	int fail = 0;
	if (jcll_takeChargeOf(first) != JC_LL__SUCCESSFUL_OP) fail = 1;
	if (jcll_getLength(&*list) != 0) fail = 1;

	jcll_deleteNode(first, NULL);
	jcll_delete(list);
	return fail;
}
```

### int jcll_giveChargeTo(jc_LinkedList list, jc_LinkedListNode node, size_t index)
> This is a public library interface. It re-attaches a detached node at the given position.<br>
**Note: A NULL list returns JC_LL__NULL; a NULL node returns JC_LL__NULL_NODE; an instance status other than JC_LL__AVAILABLE returns that status; a node owned by **another** list returns JC_LL__NODE_ON_LIST; a node already owned by `list` returns JC_LL__SUCCESSFUL_OP immediately; an index greater than count returns JC_LL__INDEX_OUT_OF_BOUNDS.**<br>
#### *Interface behavior:*<br>
1. Check order: **list** -> **node** -> **status**
2. If `node->owner` is non-**NULL**: equal to **list** returns success, otherwise **JC_LL__NODE_ON_LIST**
3. **index** is checked (`index <= count`)
4. `node->owner = list`, then `toIndexNode` locates the target and links the node before it
5. `count++`
6. The type size is not re-checked; the caller must ensure the node content matches the list's `typeSize`
```C
#include "JC_LinkedList.h"

int main(void) {
	jc_LinkedList list = jcll_newOf(int);
	int a = 1;
	jcll_pushBack(list, &a);

	int status = 0;
	jc_LinkedListNode first = jcll_firstNode(list, &status);
	jcll_takeChargeOf(first);

	int fail = 0;
	if (jcll_giveChargeTo(list, first, 0) != JC_LL__SUCCESSFUL_OP) fail = 1;
	if (jcll_getLength(&*list) != 1) fail = 1;

	jcll_delete(list);
	return fail;
}
```


