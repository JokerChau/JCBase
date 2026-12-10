# ArrayList
## Other Languages md
### 简体中文
[ArrayList.md 简中版](ArrayList.md)
## Overview

ArrayList is a dynamic array built on contiguous memory: elements are stored inline, byte by byte, according to `typeSize`. The container only moves bytes around and does not understand element internals, so `JC_AL_FLAG_OWN_ELEMENT` decides who owns the resources.

## Flags

```c
#define JC_AL_FLAG_AUTO_SHRINK (1 << 0)
#define JC_AL_FLAG_OWN_ELEMENT (1 << 1)
```

- **`JC_AL_FLAG_AUTO_SHRINK`** - shrinks automatically when the element count drops below 25% of the capacity, halving each time, never below 8
- **`JC_AL_FLAG_OWN_ELEMENT`** - the container owns the element content and calls the `clone` / `delete` callbacks; both callbacks must be provided at construction time

## Callback Contract

```c
typedef int (*jcal_cloneFn)(void* elem);
typedef void (*jcal_deleteFn)(void* elem);
```

**`clone`**

- The container first shallow-copies the source element byte-for-byte into the buffer pointed to by `elem`, then calls `clone`
- `clone` must **deepen in place**: replace any pointer members inside `elem` with copies you allocate and own
- The callback never receives the source address; everything it needs is in the shallow copy stored in `elem`
- Returns **0** on success; any other value is a failure
- On failure it must release whatever it has already allocated

**`delete`**

- Releases the resources held inside the element
- **Must not free `elem` itself**; that memory belongs to the container

## Interface Description

### jc_ArrayList jcal_inner_new(size_t sizeType, unsigned int flags, jcal_cloneFn clone, jcal_deleteFn del)
> This is the internal construction interface. It creates an empty instance carrying a status.<br>
**Note: When sizeType is 0 the status is JC_AL__INVALID_TYPE_SIZE; when flags contain JC_AL_FLAG_OWN_ELEMENT but clone or del is NULL, the status is JC_AL__NO_CALLBACK and the flag is cleared automatically; if the instance itself cannot be allocated, NULL is returned; the returned instance must be released via jcal_delete.**<br>
#### *Interface behavior:*<br>
1. A failed `malloc` of the instance returns **NULL**
2. `sizeType == 0` sets the status to **JC_AL__INVALID_TYPE_SIZE** while the other fields are still initialized
3. **OWN_ELEMENT** without either callback sets the status to **JC_AL__NO_CALLBACK** and clears the flag
4. Initially `data` is **NULL**, `count` is **0**, and `maxCount` is **0**
5. The recommended way to create an instance is via the macros:

```c
#define jcal_newOf(type)                 jcal_inner_new(sizeof(type), 0, NULL, NULL)
#define jcal_newOfWithFlags(type, flags) jcal_inner_new(sizeof(type), flags, NULL, NULL)
#define jcal_newOfAutoShrink(type)       jcal_inner_new(sizeof(type), JC_AL_FLAG_AUTO_SHRINK, NULL, NULL)
#define jcal_newOfOwnElement(type, cloneFn, deleteFn) \
	jcal_inner_new(sizeof(type), JC_AL_FLAG_OWN_ELEMENT, (jcal_cloneFn)cloneFn, (jcal_deleteFn)deleteFn)
```
```C
#include "JC_ArrayList.h"

int main(void) {
	jc_ArrayList list = jcal_newOf(int);
	int fail = 0;
	if (!list || jcal_getStatus(list) != JC_AL__AVAILABLE) fail = 1;
	jcal_delete(list);
	return fail;
}
```

### unsigned int jcal_getFlags(const jc_ArrayList list)
> This is a public library interface. It returns the current flag bitmask of the instance.<br>
**Note: Passing NULL returns 0.**<br>
#### *Interface behavior:*<br>
1. **list** being **NULL** returns **0**
2. Otherwise returns `list->flags`
```C
#include "JC_ArrayList.h"

int main(void) {
	jc_ArrayList list = jcal_newOfAutoShrink(int);
	int fail = 0;
	if (!(jcal_getFlags(list) & JC_AL_FLAG_AUTO_SHRINK)) fail = 1;
	jcal_delete(list);
	return fail;
}
```

### int jcal_addFlags(jc_ArrayList list, unsigned int flags)
> This is a public library interface. It appends flag bits to the current flags.<br>
**Note: A NULL list returns JC_AL__NULL; an instance status other than JC_AL__AVAILABLE returns that status; appending JC_AL_FLAG_OWN_ELEMENT to an instance without callbacks returns JC_AL__NO_CALLBACK without modifying the flags.**<br>
#### *Interface behavior:*<br>
1. **list** is checked first, then **status**
2. Appending **OWN_ELEMENT** requires both `clone` and `del` to be non-**NULL**
3. On success it performs `flags |=`
4. Note: appending **OWN_ELEMENT** to an instance that already has elements does not retroactively deep-copy them; those elements are treated as "owned" when destroyed
```C
#include "JC_ArrayList.h"

int main(void) {
	jc_ArrayList list = jcal_newOf(int);
	int fail = 0;
	if (jcal_addFlags(list, JC_AL_FLAG_AUTO_SHRINK) != JC_AL__SUCCESSFUL_OP) fail = 1;
	if (!(jcal_getFlags(list) & JC_AL_FLAG_AUTO_SHRINK)) fail = 1;
	jcal_delete(list);
	return fail;
}
```

### int jcal_clearFlags(jc_ArrayList list, unsigned int flags)
> This is a public library interface. It clears the given flag bits.<br>
**Note: A NULL list returns JC_AL__NULL; clearing JC_AL_FLAG_OWN_ELEMENT means the container gives up element ownership, and the internal resources of existing elements are no longer released by delete.**<br>
#### *Interface behavior:*<br>
1. **list** being **NULL** returns **JC_AL__NULL**
2. Otherwise performs `flags &= ~flags`
3. Clearing **OWN_ELEMENT** makes no compensation for existing elements
```C
#include "JC_ArrayList.h"

int main(void) {
	jc_ArrayList list = jcal_newOfAutoShrink(int);
	int fail = 0;
	if (jcal_clearFlags(list, JC_AL_FLAG_AUTO_SHRINK) != JC_AL__SUCCESSFUL_OP) fail = 1;
	if (jcal_getFlags(list) & JC_AL_FLAG_AUTO_SHRINK) fail = 1;
	jcal_delete(list);
	return fail;
}
```

### int jcal_setCallback(jc_ArrayList list, jcal_cloneFn cloneFn, jcal_deleteFn deleteFn)
> This is a public library interface. It replaces the current callback pair.<br>
**Note: A NULL list returns JC_AL__NULL; an instance without JC_AL_FLAG_OWN_ELEMENT returns JC_AL__NOT_CALLBACK; a NULL callback returns JC_AL__NO_CALLBACK; after replacing callbacks at runtime, existing elements were still allocated by the old callbacks, so the new and old callbacks must agree on the allocation scheme.**<br>
#### *Interface behavior:*<br>
1. Check order: **list** -> whether **OWN_ELEMENT** is enabled -> whether both callbacks are non-**NULL**
2. On success it replaces `clone` and `del` directly
3. Existing elements are not re-processed with the callbacks
```C
#include "JC_ArrayList.h"

/* Deepen in place: elem already holds a shallow copy; replace it with
 * your own copy. For plain int there is no internal pointer, so do nothing. */
static int my_clone(void* elem) {
	(void)elem;
	return 0;
}

static void my_del(void* elem) {
	(void)elem;
}

int main(void) {
	jc_ArrayList list = jcal_newOfOwnElement(int, my_clone, my_del);
	int fail = 0;
	if (jcal_setCallback(list, my_clone, my_del) != JC_AL__SUCCESSFUL_OP) fail = 1;
	jcal_delete(list);
	return fail;
}
```

### void jcal_delete(jc_ArrayList list)
> This is a public library interface with no return value. It releases the instance.<br>
**Note: Passing NULL will not crash; in owned mode every element's delete callback is called first, then the buffer and the instance are freed; in byte mode only the buffer is freed.**<br>
#### *Interface behavior:*<br>
1. **list** being **NULL** returns immediately
2. With **OWN_ELEMENT** enabled, `del` is called for every element in `[0, count)`
3. Frees `data` (which may be **NULL**), then frees the instance
```C
#include "JC_ArrayList.h"

int main(void) {
	jc_ArrayList list = jcal_newOf(int);
	jcal_delete(list);
	jcal_delete(NULL);
	return 0;
}
```

### size_t jcal_getLength(const jc_ArrayList list)
> This is a public library interface. It returns the current element count.<br>
**Note: Passing NULL or an instance whose data is NULL returns 0.**<br>
#### *Interface behavior:*<br>
1. **list** being **NULL** or `data` being **NULL** returns **0**
2. Otherwise returns `count`
```C
#include "JC_ArrayList.h"

int main(void) {
	jc_ArrayList list = jcal_newOf(int);
	int fail = 0;
	if (jcal_getLength(list) != 0) fail = 1;
	jcal_delete(list);
	return fail;
}
```

### size_t jcal_getMaxLength(const jc_ArrayList list)
> This is a public library interface. It returns the current capacity (number of elements, not bytes).<br>
**Note: Passing NULL returns 0; capacity counts elements, not bytes.**<br>
#### *Interface behavior:*<br>
1. **list** being **NULL** returns **0**
2. Otherwise returns `maxCount`
```C
#include "JC_ArrayList.h"

int main(void) {
	jc_ArrayList list = jcal_newOf(int);
	int fail = 0;
	if (jcal_getMaxLength(list) != 0) fail = 1;
	jcal_delete(list);
	return fail;
}
```

### int jcal_getStatus(const jc_ArrayList list)
> This is a public library interface. It returns the instance's current status code.<br>
**Note: Passing NULL returns JC_AL__NULL.**<br>
#### *Interface behavior:*<br>
1. **list** being **NULL** returns **JC_AL__NULL**
2. Otherwise returns `status`
```C
#include "JC_ArrayList.h"

int main(void) {
	jc_ArrayList list = jcal_newOf(int);
	int fail = 0;
	if (jcal_getStatus(list) != JC_AL__AVAILABLE) fail = 1;
	jcal_delete(list);
	return fail;
}
```

### int jcal_setMaxLength(jc_ArrayList list, size_t count)
> This is a public library interface. It forces the capacity to a given value.<br>
**Note: A NULL list returns JC_AL__NULL; an instance status other than JC_AL__AVAILABLE returns that status; a count smaller than the current element count returns JC_AL__CAPACITY_LESS_THAN_MIN; count * typeSize overflowing returns JC_AL__COUNT_TOO_LARGE; a count of 0 frees the underlying memory and sets data to NULL; shrinking only moves bytes and never invokes element callbacks.**<br>
#### *Interface behavior:*<br>
1. Check order: **list** -> **status** -> `count < list->count` -> overflow
2. `count == 0` frees `data`, sets `data = NULL` and `maxCount = 0`, and returns success
3. `count == maxCount` does nothing and returns success
4. Otherwise `realloc` to `count * typeSize`; failure returns **JC_AL__REALLOCATION_FAILED**
5. Shrinking with `realloc` likewise only moves bytes and never invokes callbacks
```C
#include "JC_ArrayList.h"

int main(void) {
	jc_ArrayList list = jcal_newOf(int);
	int fail = 0;
	if (jcal_setMaxLength(list, 16) != JC_AL__SUCCESSFUL_OP) fail = 1;
	if (jcal_getMaxLength(list) != 16) fail = 1;
	jcal_delete(list);
	return fail;
}
```

### int jcal_clear(jc_ArrayList list)
> This is a public library interface. It destroys all elements and keeps the capacity (same semantics as std::vector::clear).<br>
**Note: A NULL list returns JC_AL__NULL; in owned mode every element's delete callback is called; in byte mode only count is set to 0; the buffer is not freed.**<br>
#### *Interface behavior:*<br>
1. **list** and **status** are checked
2. With **OWN_ELEMENT** enabled, `del` is called for `[0, count)`
3. `count` is set to **0**; `data` and `maxCount` are unchanged
```C
#include "JC_ArrayList.h"

int main(void) {
	jc_ArrayList list = jcal_newOf(int);
	int a = 1;
	jcal_pushBack(list, &a);
	int fail = 0;
	if (jcal_clear(list) != JC_AL__SUCCESSFUL_OP) fail = 1;
	if (jcal_getLength(list) != 0) fail = 1;
	jcal_delete(list);
	return fail;
}
```

### int jcal_shrinkToFit(const jc_ArrayList list)
> This is a public library interface. It shrinks the capacity to exactly fit the current elements.<br>
**Note: A NULL list returns JC_AL__NULL; an instance status other than JC_AL__AVAILABLE returns that status; a NULL data returns success immediately; when there are 0 elements the underlying memory is freed; shrinking only moves bytes and never invokes element callbacks.**<br>
#### *Interface behavior:*<br>
1. **list** and **status** are checked
2. `data == NULL` or `maxCount == count` returns success immediately
3. `count == 0` frees `data`, sets `data = NULL` and `maxCount = 0`
4. Otherwise `realloc` to `count * typeSize`; failure returns **JC_AL__REALLOCATION_FAILED**
5. No callbacks are invoked
```C
#include "JC_ArrayList.h"

int main(void) {
	jc_ArrayList list = jcal_newOf(int);
	int a = 1;
	jcal_pushBack(list, &a);
	int fail = 0;
	if (jcal_shrinkToFit(list) != JC_AL__SUCCESSFUL_OP) fail = 1;
	if (jcal_getMaxLength(list) != 1) fail = 1;
	jcal_delete(list);
	return fail;
}
```

### int jcal_reserve(jc_ArrayList list, size_t capacity)
> This is a public library interface. It preallocates capacity (grow only).<br>
**Note: A NULL list returns JC_AL__NULL; an instance status other than JC_AL__AVAILABLE returns that status; a capacity less than or equal to the current capacity returns success immediately; capacity * typeSize overflowing returns JC_AL__COUNT_TOO_LARGE; growing only moves bytes and never invokes element callbacks.**<br>
#### *Interface behavior:*<br>
1. **list** and **status** are checked
2. `capacity <= maxCount` does nothing and returns success
3. After the overflow check, `realloc` happens; failure returns **JC_AL__REALLOCATION_FAILED**
4. On success `data` and `maxCount` are updated; `count` is unchanged
```C
#include "JC_ArrayList.h"

int main(void) {
	jc_ArrayList list = jcal_newOf(int);
	int fail = 0;
	if (jcal_reserve(list, 64) != JC_AL__SUCCESSFUL_OP) fail = 1;
	if (jcal_getMaxLength(list) < 64) fail = 1;
	jcal_delete(list);
	return fail;
}
```

### int jcal_getAt(const JC_ArrayList* const list, size_t index, void* copyOut, void** addrOut)
> This is a public library interface. It reads an element and offers two semantics; at least one out-parameter must be given.<br>
**Note: A NULL list returns JC_AL__NULL; an instance status other than JC_AL__AVAILABLE returns that status; both out-parameters NULL returns JC_AL__NULL_RECEIVER; an out-of-range index returns JC_AL__INDEX_OUT_OF_BOUNDS; copyOut uses memcpy in byte mode and clone in owned mode, yielding an independent copy that the caller must release with the delete callback; addrOut is writable in byte mode and should be treated as a read-only view in owned mode.**<br>
#### *Interface behavior:*<br>
1. Check order: **list** -> **status** -> the two out-parameters -> **index**
2. `copyOut`: byte mode uses `memcpy`; owned mode allocates a temporary block, copies, clones, and on failure frees the block and returns the `clone` error code unchanged
3. `addrOut`: writes the element's address inside the container
4. After the container grows, all previously obtained addresses become invalid
5. `copyOut` is completed before `addrOut` is written
```C
#include "JC_ArrayList.h"

int main(void) {
	jc_ArrayList list = jcal_newOf(int);
	int a = 42;
	jcal_pushBack(list, &a);

	int out = 0;
	int fail = 0;
	if (jcal_getAt(list, 0, &out, NULL) != JC_AL__SUCCESSFUL_OP || out != 42) fail = 1;

	jcal_delete(list);
	return fail;
}
```

### int jcal_setAt(JC_ArrayList* const list, size_t index, const void* const content)
> This is a public library interface. It replaces the element at the given index.<br>
**Note: A NULL list returns JC_AL__NULL; an instance status other than JC_AL__AVAILABLE returns that status; a NULL content returns JC_AL__NULL_CONTENT; an out-of-range index returns JC_AL__INDEX_OUT_OF_BOUNDS; in owned mode the new content is cloned into a temporary block first, and only on success is the old element released and overwritten, so a failed clone leaves the container unchanged.**<br>
#### *Interface behavior:*<br>
1. Check order: **list** -> **status** -> **content** -> **index**
2. Byte mode overwrites with `memcpy`
3. Owned mode: `malloc` a temporary block -> `memcpy` -> `clone`; on failure frees the block and returns the error code unchanged
4. Only after `clone` succeeds is `del` called on the old element and the temporary content moved into the slot
```C
#include "JC_ArrayList.h"

int main(void) {
	jc_ArrayList list = jcal_newOf(int);
	int a = 1, b = 2;
	jcal_pushBack(list, &a);

	int fail = 0;
	if (jcal_setAt(list, 0, &b) != JC_AL__SUCCESSFUL_OP) fail = 1;

	int out = 0;
	if (jcal_getAt(list, 0, &out, NULL) != JC_AL__SUCCESSFUL_OP || out != 2) fail = 1;

	jcal_delete(list);
	return fail;
}
```

### int jcal_pushBack(JC_ArrayList* const list, const void* const content)
> This is a public library interface. It appends an element at the end.<br>
**Note: Equivalent to jcal_insertAt(list, content, list->count); content must not be NULL; capacity grows automatically when needed.**<br>
#### *Interface behavior:*<br>
1. The same parameter and status checks as **insertAt**
2. Uses `list->count` as the insertion position
3. When content points into the container, it is copied first so it never dangles
```C
#include "JC_ArrayList.h"

int main(void) {
	jc_ArrayList list = jcal_newOf(int);
	int a = 1;
	int fail = 0;
	if (jcal_pushBack(list, &a) != JC_AL__SUCCESSFUL_OP) fail = 1;
	if (jcal_getLength(list) != 1) fail = 1;
	jcal_delete(list);
	return fail;
}
```

### int jcal_pushFront(JC_ArrayList* const list, const void* const content)
> This is a public library interface. It inserts an element at the front.<br>
**Note: Equivalent to jcal_insertAt(list, content, 0); time complexity is O(N); content must not be NULL.**<br>
#### *Interface behavior:*<br>
1. The same checks as **insertAt**
2. Uses **0** as the insertion position
3. Existing elements shift back
```C
#include "JC_ArrayList.h"

int main(void) {
	jc_ArrayList list = jcal_newOf(int);
	int a = 1;
	int fail = 0;
	if (jcal_pushFront(list, &a) != JC_AL__SUCCESSFUL_OP) fail = 1;
	jcal_delete(list);
	return fail;
}
```

### int jcal_insertAt(JC_ArrayList* const list, const void* const content, size_t index)
> This is a public library interface. It inserts an element at the given index.<br>
**Note: A NULL list returns JC_AL__NULL; an instance status other than JC_AL__AVAILABLE returns that status; a NULL content returns JC_AL__NULL_CONTENT; an index greater than count returns JC_AL__INDEX_OUT_OF_BOUNDS; index equal to count is equivalent to appending; a failed growth returns JC_AL__REALLOCATION_FAILED; when content points into the container it is copied first.**<br>
#### *Interface behavior:*<br>
1. Check order: **list** -> **status** -> **content** -> **index**
2. `alPointsInside` decides whether content points into the container's storage; if so a copy is allocated first
3. `alGrow` grows the buffer when needed and returns immediately on failure
4. Appending: `memcpy` into the slot; owned mode then clones the slot and zeroes it on failure before returning the error code
5. Middle insertion: byte mode `memmove`s to make room then `memcpy`s; owned mode clones into a temporary block first, and only on success moves it into the array
6. `count++` on success
```C
#include "JC_ArrayList.h"

int main(void) {
	jc_ArrayList list = jcal_newOf(int);
	int a = 1, b = 2;
	jcal_pushBack(list, &a);

	int fail = 0;
	if (jcal_insertAt(list, &b, 0) != JC_AL__SUCCESSFUL_OP) fail = 1;
	if (jcal_getLength(list) != 2) fail = 1;

	jcal_delete(list);
	return fail;
}
```

### int jcal_popBack(JC_ArrayList* const list)
> This is a public library interface. It removes the last element.<br>
**Note: An empty instance returns JC_AL__ALREADY_EMPTY; in owned mode the delete callback is called on the removed element; automatic shrinking may be triggered.**<br>
#### *Interface behavior:*<br>
1. **list** and **status** are checked
2. `count == 0` returns **JC_AL__ALREADY_EMPTY**
3. Equivalent to `jcal_removeAt(list, count - 1)`
```C
#include "JC_ArrayList.h"

int main(void) {
	jc_ArrayList list = jcal_newOf(int);
	int a = 1;
	jcal_pushBack(list, &a);

	int fail = 0;
	if (jcal_popBack(list) != JC_AL__SUCCESSFUL_OP) fail = 1;
	if (jcal_getLength(list) != 0) fail = 1;

	jcal_delete(list);
	return fail;
}
```

### int jcal_popFront(JC_ArrayList* const list)
> This is a public library interface. It removes the first element.<br>
**Note: Time complexity is O(N); an empty instance returns JC_AL__ALREADY_EMPTY; in owned mode the delete callback is called on the removed element; automatic shrinking may be triggered.**<br>
#### *Interface behavior:*<br>
1. **list** and **status** are checked
2. `count == 0` returns **JC_AL__ALREADY_EMPTY**
3. Equivalent to `jcal_removeAt(list, 0)`
```C
#include "JC_ArrayList.h"

int main(void) {
	jc_ArrayList list = jcal_newOf(int);
	int a = 1;
	jcal_pushBack(list, &a);

	int fail = 0;
	if (jcal_popFront(list) != JC_AL__SUCCESSFUL_OP) fail = 1;
	if (jcal_getLength(list) != 0) fail = 1;

	jcal_delete(list);
	return fail;
}
```

### int jcal_removeAt(JC_ArrayList* const list, size_t index)
> This is a public library interface. It removes the element at the given index.<br>
**Note: A NULL list returns JC_AL__NULL; an instance status other than JC_AL__AVAILABLE returns that status; an empty instance returns JC_AL__ALREADY_EMPTY; an out-of-range index returns JC_AL__INDEX_OUT_OF_BOUNDS; in owned mode the removed element is destroyed before the following elements are moved; automatic shrinking may be triggered.**<br>
#### *Interface behavior:*<br>
1. Check order: **list** -> **status** -> emptiness -> **index**
2. **delete** is called on the target element first (owned mode)
3. If elements follow, `memmove` shifts them forward
4. `count--`
5. With **AUTO_SHRINK** enabled, `alShrink` may shrink the capacity
6. Time complexity is O(N)
```C
#include "JC_ArrayList.h"

int main(void) {
	jc_ArrayList list = jcal_newOf(int);
	int a = 1, b = 2;
	jcal_pushBack(list, &a);
	jcal_pushBack(list, &b);

	int fail = 0;
	if (jcal_removeAt(list, 0) != JC_AL__SUCCESSFUL_OP) fail = 1;
	if (jcal_getLength(list) != 1) fail = 1;

	jcal_delete(list);
	return fail;
}
```

### const char* jcal_statusToCharArray(int status)
> This is a public library interface. It returns a readable string for the given status code.<br>
**Note: The returned string is static; the caller must not and need not free it; unknown statuses return "unknown status".**<br>
#### *Interface behavior:*<br>
1. Translates every enumerator of `JC_ArrayListStatus` into an English description
2. Returns **"unknown status"** for any value outside the enumeration
3. The returned pointer is never NULL
```C
#include "JC_ArrayList.h"
#include <stdio.h>

int main(void) {
	jc_ArrayList list = jcal_newOf(int);
	printf("%s\n", jcal_statusToCharArray(jcal_getStatus(list)));
	jcal_delete(list);
	return 0;
}
```

