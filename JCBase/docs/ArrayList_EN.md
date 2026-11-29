# ArrayList
## Other Languages md
### 简体中文
[ArrayList.md 简中版](ArrayList.md)

## Overview

ArrayList is a dynamic array built on contiguous memory: elements are stored inline, byte by byte, according to `typeSize`. Sequential access gets cache hit rates close to those of a native array.

The container only moves bytes; it knows nothing about the internal structure of an element. So as soon as an element owns a resource that must be released (such as an internal pointer), one question has to be answered first: **who owns that resource**. Two modes are provided:

| Mode | How to enable | What the container owns | Who owns element-internal resources |
|---|---|---|---|
| Byte mode (default) | flags without `JC_AL_FLAG_OWN_ELEMENT` | the `data` buffer only | the caller |
| Owning mode | pass `clone` / `delete` callbacks | the buffer plus the resources deep-copied out of every element | the container |

In **byte mode**, the container is only a temporary resting place for bytes. Pointers inside elements are shared with the caller; the container neither deep-copies nor frees them. The caller must keep the pointed-to memory alive for as long as the container exists.

In **owning mode**, the container deep-copies an element on the way in and releases it on the way out; the caller only supplies "how to copy" and "how to release".

## Flags

```c
#define JC_AL_FLAG_AUTO_SHRINK (1 << 0)
#define JC_AL_FLAG_OWN_ELEMENT (1 << 1)
```

- **`JC_AL_FLAG_AUTO_SHRINK`** — when the element count drops below 25% of the capacity, the capacity is halved, never below 8. The 25% threshold combined with a halving step forms a hysteresis band, so the container never thrashes on the boundary.
- **`JC_AL_FLAG_OWN_ELEMENT`** — the container owns element contents and calls `clone` / `delete` as elements enter and leave. Both callbacks are mandatory at construction time; missing either one yields `JC_AL__NO_CALLBACK` and the flag is cleared automatically.

At runtime, add flags with `jcal_addFlags` and clear them with `jcal_clearFlags`.

## Callback contract

```c
typedef int  (*jcal_cloneFn)(void* dst, const void* src);
typedef void (*jcal_deleteFn)(void* elem);
```

**`clone`**

- Copies the contents of the element at `src` into `dst`; the memory behind `dst` is provided by the container
- **Must fill all `typeSize` bytes.** The container runs `memmove` when inserting in the middle, so the destination slot may still hold stale bytes; writing only some fields leaks old values into the new element
- Returning `JC_AL__SUCCESSFUL_OP` means success; any other value is treated as failure
- **On failure, it must release whatever it has already allocated.** The container does not know what to clean up; it only guarantees the array is left untouched when a failure is reported

**`delete`**

- Releases resources held inside the element
- **Do not free `elem` itself** — that memory belongs to the container

**When they are called**

| Moment | clone | delete |
|---|---|---|
| `pushBack` / `pushFront` / `insertAt` | ✅ the new element | — |
| `setAt` | ✅ the new element | ✅ the replaced element |
| `removeAt` / `popBack` / `popFront` | — | ✅ the removed element |
| `clear` / `jcal_delete` | — | ✅ every element |
| growth via `realloc`, `memmove` relocation | ❌ | ❌ |

The last row is mandatory: internal relocation neither creates nor destroys elements, and ownership travels with the bytes. Calling any callback there causes double allocation or double free.

## Interface Description

> jc_ArrayList jcal_inner_new(size_t sizeType, unsigned int flags, jcal_cloneFn clone, jcal_deleteFn del)
```text
Internal constructor. Creates a stateful empty instance.
Note: If sizeType is 0 the status is JC_AL__INVALID_TYPE_SIZE. If flags contains JC_AL_FLAG_OWN_ELEMENT but clone or del is NULL, the status is JC_AL__NO_CALLBACK and the flag is cleared automatically. The returned instance must be released via jcal_delete.
```
> jcal_newOf(type)
```text
Recommended macro, equivalent to jcal_inner_new(sizeof(type), 0, NULL, NULL).
Note: Byte mode. Elements are copied byte by byte; internal resources are neither deep-copied nor released.
```
> jcal_newOfWithFlags(type, flags)
```text
Recommended macro. Creates an instance with the given flags and no callbacks.
Note: Intended for pure byte flags only. To enable JC_AL_FLAG_OWN_ELEMENT use jcal_newOfOwnElement instead, otherwise the flag is cleared at construction time and the status becomes JC_AL__NO_CALLBACK.
```
> jcal_newOfAutoShrink(type)
```text
Recommended macro. Creates a byte-mode instance with automatic shrinking enabled.
```
> jcal_newOfOwnElement(type, cloneFn, deleteFn)
```text
Recommended macro. Creates an owning-mode instance; both callbacks are required.
Note: Passing NULL for either callback fails construction with JC_AL__NO_CALLBACK. A clone that fails must clean up after itself.
```
> unsigned int jcal_getFlags(const jc_ArrayList list)
```text
Returns the current flags (bitmask) of the instance.
Note: Returns 0 if list is NULL.
```
> int jcal_addFlags(jc_ArrayList list, unsigned int flags)
```text
Adds flag bits to the existing mask (list->flags |= flags).
Note: Additive only. Returns JC_AL__NULL if list is NULL.
```
> int jcal_clearFlags(jc_ArrayList list, unsigned int flags)
```text
Clears the given flag bits (list->flags &= ~flags); other bits are untouched.
Note: Clearing JC_AL_FLAG_OWN_ELEMENT means the container gives up ownership of its elements — later destruction will not call the delete callback, so internal resources of elements already inside the container become the caller's responsibility.
```
> int jcal_setCallback(jc_ArrayList list, jcal_cloneFn cloneFn, jcal_deleteFn deleteFn)
```text
Replaces the two callbacks currently stored in the instance.
Note: The instance must already have JC_AL_FLAG_OWN_ELEMENT enabled, otherwise JC_AL__NOT_CALLBACK is returned. A NULL argument returns JC_AL__NO_CALLBACK. After replacing callbacks at runtime, elements already in the container were allocated by the old callbacks; the caller must ensure the old and new allocation schemes are compatible.
```
> void jcal_delete(jc_ArrayList list)
```text
Releases the instance.
Note: Passing NULL will not crash. In owning mode every element gets the delete callback before the buffer and the instance are freed. In byte mode only the buffer is freed; element-internal resources are not handled.
```
> size_t jcal_getLength(const jc_ArrayList list)
```text
Returns the current element count.
Note: Returns 0 if list is NULL or if data is NULL.
```
> size_t jcal_getMaxLength(const jc_ArrayList list)
```text
Returns the current maximum capacity.
Note: Returns 0 if list is NULL.
```
> int jcal_getStatus(const jc_ArrayList list)
```text
Returns the current status code of the instance.
Note: Returns JC_AL__NULL if list is NULL.
```
> int jcal_setMaxLength(jc_ArrayList list, size_t count)
```text
Forces the maximum capacity.
Note: If count is smaller than the current element count, JC_AL__CAPACITY_LESS_THAN_MIN is returned. A count of 0 frees the underlying buffer. Shrinking only relocates bytes and never triggers element callbacks.
```
> int jcal_reserve(jc_ArrayList list, size_t capacity)
```text
Pre-allocates capacity (grow-only).
Note: If capacity is less than or equal to the current capacity, success is returned immediately without any action. Growth only relocates bytes and never triggers element callbacks.
```
> int jcal_clear(jc_ArrayList list)
```text
Destroys all elements and keeps the capacity (same semantics as std::vector::clear).
Note: In owning mode every element gets the delete callback. In byte mode only count is reset to 0; element-internal resources remain the caller's responsibility.
```
> int jcal_shrinkToFit(const jc_ArrayList list)
```text
Shrinks the capacity to exactly fit the current elements.
Note: When the element count is 0 the underlying buffer is freed. Shrinking only relocates bytes and never triggers element callbacks.
```
> int jcal_getAt(const JC_ArrayList* const list, size_t index, void* copyOut, void** addrOut)
```text
Reads an element with two possible semantics; at least one output must be supplied.
  copyOut  value semantics: writes the element contents into memory you provide
  addrOut  address semantics: writes the address of the element inside the container
Note:
  - Both outputs NULL returns JC_AL__NULL_RECEIVER
  - copyOut uses memcpy in byte mode; in owning mode it uses clone, producing an independent copy that the caller must release with the delete callback
  - addrOut in byte mode is read-write; you may clean up in place (release internal pointers, then set them to NULL)
  - addrOut in owning mode should be treated as a read-only view: replacing or releasing the pointers inside it conflicts with the delete callback invoked during destruction
  - Any address previously obtained becomes invalid once the container grows
  - copyOut is completed before addrOut is written, so a failing clone leaves both outputs untouched
```
> int jcal_setAt(JC_ArrayList* const list, size_t index, const void* const content)
```text
Replaces the element at the given position.
Note: content must not be NULL. In owning mode the new contents are cloned into a temporary buffer first; only after that succeeds is the old element released and the new one written, so a failing clone leaves the container unchanged.
```
> int jcal_pushBack(JC_ArrayList* const list, const void* const content)
```text
Appends an element at the end.
Note: Grows automatically when needed; content must not be NULL. content may point at an element inside the container itself — it is copied before growth, so it never dangles.
```
> int jcal_pushFront(JC_ArrayList* const list, const void* const content)
```text
Inserts an element at the front.
Note: Time complexity O(N); content must not be NULL.
```
> int jcal_insertAt(JC_ArrayList* const list, const void* const content, size_t index)
```text
Inserts an element at the given index.
Note: index may equal the current element count (equivalent to appending). An index greater than count returns JC_AL__INDEX_OUT_OF_BOUNDS. Time complexity O(N). If content points inside the container itself, it is copied first.
```
> int jcal_popBack(JC_ArrayList* const list)
```text
Removes the last element.
Note: In owning mode the removed element gets the delete callback. Automatic shrinking is triggered when enabled. Returns JC_AL__ALREADY_EMPTY if the instance is already empty.
```
> int jcal_popFront(JC_ArrayList* const list)
```text
Removes the first element.
Note: Time complexity O(N). In owning mode the removed element gets the delete callback. Returns JC_AL__ALREADY_EMPTY if the instance is already empty.
```
> int jcal_removeAt(JC_ArrayList* const list, size_t index)
```text
Removes the element at the given index.
Note: The removed element is destroyed first, then subsequent elements are relocated. An out-of-bounds index returns JC_AL__INDEX_OUT_OF_BOUNDS. Automatic shrinking is triggered when enabled. Time complexity O(N).
```
> const char* jcal_statusToCharArray(int status)
```text
Returns a human-readable description of the given status code.
Note: The returned string is static; the caller must not and need not free it.
```
