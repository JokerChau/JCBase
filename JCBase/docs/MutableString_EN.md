# MutableString
## Other Languages md
### 简体中文
[MutableString.md 简中版](MutableString.md)
## Interface Description

### jc_MutableString jcms_new(void)
> This is a public library interface. It creates an empty mutable string instance.<br>
**Note: The internal buffer starts with a capacity of `INITIAL_MS_SIZE + 1`; if the buffer allocation fails, the returned instance has status JC_MS__NULL_BUFFER and a NULL buffer; if even the instance itself cannot be allocated, NULL is returned. The returned instance must be released via jcms_delete.**<br>
#### *Interface behavior:*<br>
1. Allocates `INITIAL_MS_SIZE + 1` bytes with `calloc` and zeroes them
2. On success the status is **JC_MS__AVAILABLE**, `len` is **0**, and `cap` is `INITIAL_MS_SIZE + 1`
3. When the buffer allocation fails, an instance with a **NULL buffer** and status **JC_MS__NULL_BUFFER** is returned
4. Only the allocation of the instance itself can return **NULL**
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_new();
	int fail = 0;
	if (!a || jcms_getStatus(a) != JC_MS__AVAILABLE) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### jc_MutableString jcms_newFrom(const char* const content)
> This is a public library interface. It creates a mutable string instance from C string content.<br>
**Note: If content is NULL, an instance with a NULL buffer and status JC_MS__NULL_BUFFER is returned; the same status applies when the buffer allocation fails. The returned instance must be released via jcms_delete.**<br>
#### *Interface behavior:*<br>
1. When **content** is **NULL**, an instance with a **NULL buffer** and status **JC_MS__NULL_BUFFER** is returned
2. Otherwise the content is **copied** into a new buffer whose capacity is `max(len, INITIAL_MS_SIZE) + 1`
3. On success the status is **JC_MS__AVAILABLE**
4. A buffer allocation failure returns a **JC_MS__NULL_BUFFER** instance
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("Hello world");
	int fail = 0;
	if (!a || jcms_getStatus(a) != JC_MS__AVAILABLE) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### void jcms_delete(jc_MutableString ms)
> This is a public library interface with no return value. It releases the given mutable string instance and its internal buffer.<br>
**Note: Passing in NULL will not crash, but do not pass in a non-jc_MutableString variable that has been cast to "jc_MutableString".**<br>
#### *Interface behavior:*<br>
1. Returns immediately when **ms** is **NULL**
2. Frees the internal `buffer` (which may be NULL), then frees the instance itself
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("Hello world");
	jcms_delete(a);
	jcms_delete(NULL);
	return 0;
}
```

### int jcms_getStatus(const JC_MutableString* const ms)
> This is a public library interface. It returns a status code of type int.<br>
**Note: When ms is NULL it returns JC_MS__NULL; otherwise it returns the instance's current status.**<br>
#### *Interface behavior:*<br>
1. Returns the status code carried by the instance
2. Passing **NULL** returns **JC_MS__NULL**
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("hello");
	int fail = 0;
	if (jcms_getStatus(a) != JC_MS__AVAILABLE) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### size_t jcms_getLength(const JC_MutableString* const ms)
> This is a public library interface. It returns the string length as size_t (excluding the trailing '\0').<br>
**Note: When ms is NULL it returns 0; the length is an up-to-date field maintained by the instance and does not rely on strlen.**<br>
#### *Interface behavior:*<br>
1. Returns **0** when **ms** is **NULL**
2. Otherwise returns the recorded `len`
3. Every content-modifying interface keeps `len` in sync
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("hello");
	int fail = 0;
	if (jcms_getLength(a) != 5) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### const char* jcms_viewBuffer(const JC_MutableString* const ms)
> This is a public library interface. It returns a read-only view of the instance's internal buffer.<br>
**Note: The return value points into the instance, it is not a copy; the caller must not free it or modify its content; any operation that modifies the instance may invalidate the pointer.**<br>
#### *Interface behavior:*<br>
1. Returns **NULL** when **ms** is **NULL**
2. Otherwise returns `ms->buffer`, which may be **NULL** (for instances whose buffer allocation failed)
3. The pointer may be invalidated by reallocation, `setContent`, `append`, and similar operations
```C
#include "JC_MutableString.h"
#include <string.h>

int main(void) {
	jc_MutableString a = jcms_newFrom("hello");
	const char* view = jcms_viewBuffer(a);
	int fail = 0;
	if (!view || strcmp(view, "hello") != 0) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### int jcms_setContent(const jc_MutableString ms, const char* const content)
> This is a public library interface. It returns a status code of type int and replaces the instance content with content.<br>
**Note: A NULL content means "clear the content" (the buffer is kept and not freed); content must not point into the instance's own buffer, otherwise the pointer dangles after reallocation; when the instance status is not JC_MS__AVAILABLE the status is returned as is.**<br>
#### *Interface behavior:*<br>
1. Returns **JC_MS__NULL** when **ms** is **NULL**
2. Returns the current status when it is not **JC_MS__AVAILABLE**
3. When **content** is **NULL**, sets `buffer[0]` to `'\0'` and `len` to **0**, without freeing the buffer
4. Otherwise reallocates to `ceilAlignInitSize(len + 1)` when needed and overwrites the content with `memmove`
5. A failed reallocation returns **JC_MS__REALLOCATION_FAILED** and leaves the old content intact
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("hello");
	int fail = 0;
	if (jcms_setContent(a, "world") != JC_MS__SUCCESSFUL_OP) fail = 1;
	if (jcms_getLength(a) != 5) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### int jcms_changeAt(const jc_MutableString ms, size_t index, char ch)
> This is a public library interface. It returns a status code of type int and replaces the character at index with ch.<br>
**Note: index is 0-based; ch must not be '\0' (otherwise JC_MS__INVALID_CHARACTER_FOR_CHANGE is returned); when the instance status is not JC_MS__AVAILABLE the status is returned as is.**<br>
#### *Interface behavior:*<br>
1. Check order: **ms** -> **buffer** -> **status** -> **index** -> **ch**
2. `index >= len` returns **JC_MS__INDEX_OUT_OF_BOUNDS**
3. `ch == '\0'` returns **JC_MS__INVALID_CHARACTER_FOR_CHANGE**
4. On success the byte is overwritten in place and the length is unchanged
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("hello");
	int fail = 0;
	if (jcms_changeAt(a, 1, 'a') != JC_MS__SUCCESSFUL_OP) fail = 1;
	if (!jcms_equalsWithCh(a, "hallo")) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### const char* jcms_statusToCharArray(const int status)
> This is a public library interface. It returns a human-readable description of the given status code.<br>
**Note: The returned string is static; the caller must not and need not free it; unknown statuses return "Unknown status".**<br>
#### *Interface behavior:*<br>
1. Translates every enumerator of `JC_MutableStringStatus` into an English description
2. Returns **"Unknown status"** for any value outside the enumeration
3. The returned pointer is never NULL
```C
#include "JC_MutableString.h"
#include <stdio.h>

int main(void) {
	jc_MutableString a = jcms_newFrom("hello");
	printf("%s\n", jcms_statusToCharArray(jcms_getStatus(a)));
	jcms_delete(a);
	return 0;
}
```

### int jcms_appendWithInst(const jc_MutableString ms, const JC_MutableString* const src)
> This is a public library interface. It returns a status code of type int and appends the content of src to the end of ms (in place).<br>
**Note: If ms is NULL, JC_MS__NULL is returned; if ms's buffer is NULL, JC_MS__NULL_BUFFER is returned; if src is NULL, JC_MS__NULL_FOLLOWER is returned; if src's buffer is NULL, JC_MS__NULL_FOLLOWER_BUFFER is returned; a zero-length src returns success immediately; a zero-length ms degrades to jcms_setContent; a resulting length beyond SIZE_MAX returns JC_MS__LENGTH_OUT_OF_BOUNDS; a failed reallocation returns JC_MS__REALLOCATION_FAILED.**<br>
#### *Interface behavior:*<br>
1. Check order: **ms** -> **ms->buffer** -> **src** -> **src->buffer**
2. `src->len == 0` does nothing and returns success
3. `ms->len == 0` calls **jcms_setContent** directly
4. Otherwise the growth logic picks 1.25x, 2x, or a multiple of `INITIAL_MS_SIZE` based on the source length
5. Appending never modifies **src**, only **ms**
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("Hello");
	jc_MutableString b = jcms_newFrom(" World");
	int fail = 0;
	if (jcms_appendWithInst(a, b) != JC_MS__SUCCESSFUL_OP) fail = 1;
	if (!jcms_equalsWithCh(a, "Hello World")) fail = 1;
	jcms_delete(a);
	jcms_delete(b);
	return fail;
}
```

### int jcms_appendWithCh(const jc_MutableString ms, const char* const ch)
> This is a public library interface. It returns a status code of type int and appends the C string ch to the end of ms (in place).<br>
**Note: If ms is NULL, JC_MS__NULL is returned; if ms's buffer is NULL, JC_MS__NULL_BUFFER is returned; if ch is NULL, JC_MS__NULL_FOLLOWER is returned; if ch points inside ms's own buffer, JC_MS__INVALID_SOURCE is returned; an empty ch returns success immediately; a zero-length ms degrades to jcms_setContent; length overflow returns JC_MS__LENGTH_OUT_OF_BOUNDS; a failed reallocation returns JC_MS__REALLOCATION_FAILED.**<br>
#### *Interface behavior:*<br>
1. Check order: **ms** -> **ms->buffer** -> **ch** -> whether **ch** falls inside `[buffer, buffer + len]`
2. When **ch** points into that interval, **JC_MS__INVALID_SOURCE** is returned to avoid a dangling pointer after reallocation
3. The rest matches **jcms_appendWithInst**
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("Hello");
	int fail = 0;
	if (jcms_appendWithCh(a, " World") != JC_MS__SUCCESSFUL_OP) fail = 1;
	if (!jcms_equalsWithCh(a, "Hello World")) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### int jcms_reverse(jc_MutableString ms)
> This is a public library interface. It returns a status code of type int and reverses the content in place.<br>
**Note: When ms is NULL, its buffer is NULL, or the content is empty, JC_MS__SUCCESSFUL_OP is returned and nothing is done.**<br>
#### *Interface behavior:*<br>
1. Empty instances and empty strings are treated as "nothing to reverse" and return success
2. Otherwise characters are swapped from both ends toward the middle
3. The length is unchanged and no reallocation happens
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("abcde");
	int fail = 0;
	if (jcms_reverse(a) != JC_MS__SUCCESSFUL_OP) fail = 1;
	if (!jcms_equalsWithCh(a, "edcba")) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### int jcms_split(const JC_MutableString* const ms, char delimiter, jc_MutableString** outArray, size_t* count, bool removeEmptyEntries)
> This is a public library interface. It returns a status code of type int and splits ms by delimiter into several mutable string instances.<br>
**Note: outArray and count must be non-NULL; when removeEmptyEntries is true, empty sub-strings are dropped; the caller is responsible for releasing each element in outArray (jcms_delete) and outArray itself (free); if allocating the array fails, JC_MS__ALLOCATION_FAILED is returned; when some elements fail to be constructed, JC_MS__PARTIAL_SPLIT is returned and those slots may be NULL or instances with an abnormal status; if every segment is filtered out, JC_MS__SUCCESSFUL_OP is returned with *outArray == NULL and *count == 0.**<br>
#### *Interface behavior:*<br>
1. **outArray** is checked first, then **count**, returning **JC_MS__NULL_ARRAY** / **JC_MS__NULL_COUNT**
2. When both out-parameters are valid, they are set to `NULL` / `0` first
3. **ms** being **NULL** returns **JC_MS__NULL**; a **NULL** buffer returns **JC_MS__NULL_BUFFER**
4. The first pass counts segments with `memchr`; whether empty segments count depends on **removeEmptyEntries**
5. The second pass builds a **new instance** for every segment via the internal `pkgMS`
6. A failed segment leaves **NULL** or a non-**AVAILABLE** instance in that slot and makes the whole call return **JC_MS__PARTIAL_SPLIT**
```C
#include "JC_MutableString.h"
#include <stdlib.h>

int main(void) {
	jc_MutableString a = jcms_newFrom("a,b,c");
	jc_MutableString* parts = NULL;
	size_t count = 0;
	int fail = 0;

	if (jcms_split(a, ',', &parts, &count, false) != JC_MS__SUCCESSFUL_OP) fail = 1;
	if (count != 3) fail = 1;

	for (size_t i = 0; i < count; i++) jcms_delete(parts[i]);
	free(parts);
	jcms_delete(a);
	return fail;
}
```

### int jcms_trim(const jc_MutableString ms, JC_SpaceMode mode)
> This is a public library interface. It returns a status code of type int and removes leading and trailing whitespace in place.<br>
**Note: When ms is NULL, its buffer is NULL, or the content is empty, JC_MS__SUCCESSFUL_OP is returned immediately; whitespace classification is controlled by mode; all-whitespace content is cleared and its length becomes 0.**<br>
#### *Interface behavior:*<br>
1. Empty instances and empty strings return success and do nothing
2. Leading whitespace is skipped; if everything is whitespace, `buffer[0]` is set to `'\0'` and `len` to **0**
3. Trailing whitespace is then skipped
4. When needed, `memmove` moves the valid segment to the front, `'\0'` is appended, and `len` is updated
5. When no move is needed (`start == 0` and the length is unchanged) it returns success directly
6. No reallocation happens
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("  hello  ");
	int fail = 0;
	if (jcms_trim(a, JC_SPACE_ASCII) != JC_MS__SUCCESSFUL_OP) fail = 1;
	if (!jcms_equalsWithCh(a, "hello")) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### int jcms_trimFront(const jc_MutableString ms, JC_SpaceMode mode)
> This is a public library interface. It returns a status code of type int and removes leading whitespace in place.<br>
**Note: Only the leading side is trimmed and trailing whitespace is preserved; when ms is NULL, its buffer is NULL, or the content is empty, JC_MS__SUCCESSFUL_OP is returned immediately; all-whitespace content is cleared.**<br>
#### *Interface behavior:*<br>
1. Empty instances and empty strings return success
2. Leading whitespace is skipped; if everything is whitespace, the content is cleared and the call returns
3. Otherwise the remainder is moved to the front with `memmove`, `'\0'` is appended, and `len` is updated
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("  hello  ");
	int fail = 0;
	if (jcms_trimFront(a, JC_SPACE_ASCII) != JC_MS__SUCCESSFUL_OP) fail = 1;
	if (!jcms_equalsWithCh(a, "hello  ")) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### int jcms_trimBack(const jc_MutableString ms, JC_SpaceMode mode)
> This is a public library interface. It returns a status code of type int and removes trailing whitespace in place.<br>
**Note: Only the trailing side is trimmed and leading whitespace is preserved; when ms is NULL, its buffer is NULL, or the content is empty, JC_MS__SUCCESSFUL_OP is returned immediately.**<br>
#### *Interface behavior:*<br>
1. Empty instances and empty strings return success
2. The last non-whitespace character is found by scanning backwards
3. When the length is unchanged it returns success; otherwise `'\0'` is written at the first skipped position and `len` is updated
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("  hello  ");
	int fail = 0;
	if (jcms_trimBack(a, JC_SPACE_ASCII) != JC_MS__SUCCESSFUL_OP) fail = 1;
	if (!jcms_equalsWithCh(a, "  hello")) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### jc_MutableString jcms_clone(const JC_MutableString* const ms)
> This is a public library interface. It returns a new mutable string instance with the same content; the original instance is unchanged.<br>
**Note: If ms is NULL, NULL is returned; if ms's buffer is NULL, an instance with status JC_MS__NULL_BUFFER is returned; the returned instance must be released via jcms_delete.**<br>
#### *Interface behavior:*<br>
1. Returns **NULL** when **ms** is **NULL**
2. Otherwise calls **jcms_newFrom(ms->buffer)**, so an instance with a NULL buffer yields a **NULL_BUFFER** instance
3. The result is a deep copy; modifying it never affects the original
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("hello");
	jc_MutableString b = jcms_clone(a);
	int fail = 0;
	if (!b || b == a || !jcms_equalsWithCh(b, "hello")) fail = 1;
	jcms_delete(a);
	jcms_delete(b);
	return fail;
}
```

### int jcms_charAt(const JC_MutableString* const ms, size_t index, char* result)
> This is a public library interface. It returns a status code of type int and writes the character at index to result.<br>
**Note: index is 0-based; a NULL result returns JC_MS__NULL_CHAR; a NULL ms returns JC_MS__NULL; a NULL buffer returns JC_MS__NULL_BUFFER; an out-of-range index returns JC_MS__INDEX_OUT_OF_BOUNDS.**<br>
#### *Interface behavior:*<br>
1. Check order: **result** -> **ms** -> **buffer** -> **index**
2. On success the character is written to `*result`
3. No failure path modifies `*result`
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("hello");
	char ch = 0;
	int fail = 0;
	if (jcms_charAt(a, 1, &ch) != JC_MS__SUCCESSFUL_OP || ch != 'e') fail = 1;
	jcms_delete(a);
	return fail;
}
```

### int jcms_indexOfFront(const JC_MutableString* const ms, char ch, size_t* result)
> This is a public library interface. It returns a status code of type int and finds the first occurrence of ch, searching from the front.<br>
**Note: A NULL result returns JC_MS__NULL_RESULT; when not found, JC_MS__WITHOUT_CHAR is returned and *result is not modified; on success a 0-based index is written.**<br>
#### *Interface behavior:*<br>
1. Check order: **result** -> **ms** -> **buffer**
2. `strchr` performs the search
3. When not found, `*result` keeps its previous value
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("banana");
	size_t idx = 0;
	int fail = 0;
	if (jcms_indexOfFront(a, 'n', &idx) != JC_MS__SUCCESSFUL_OP || idx != 2) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### int jcms_indexOfBack(const JC_MutableString* const ms, char ch, size_t* result)
> This is a public library interface. It returns a status code of type int and finds the first occurrence of ch, searching from the back.<br>
**Note: A NULL result returns JC_MS__NULL_RESULT; when not found, JC_MS__WITHOUT_CHAR is returned and *result is not modified.**<br>
#### *Interface behavior:*<br>
1. Check order: **result** -> **ms** -> **buffer**
2. Compares bytes backwards from `len - 1`
3. When not found, `*result` keeps its previous value
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("banana");
	size_t idx = 0;
	int fail = 0;
	if (jcms_indexOfBack(a, 'n', &idx) != JC_MS__SUCCESSFUL_OP || idx != 4) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### int jcms_indexOfFrontWithInst(const JC_MutableString* const ms, const JC_MutableString* const sub, size_t* result)
> This is a public library interface. It returns a status code of type int and finds the first occurrence of the sub-string instance sub, searching from the front.<br>
**Note: A NULL result returns JC_MS__NULL_RESULT; a NULL ms or sub returns JC_MS__NULL; a NULL buffer on either side returns JC_MS__NULL_BUFFER; an empty sub sets *result to the length of ms and returns success; when not found, JC_MS__WITHOUT_CHAR is returned.**<br>
#### *Interface behavior:*<br>
1. An empty sub-string is treated as "appearing at the end", so `*result` equals **ms->len**
2. Otherwise `strstr` locates it and `*result` is the index difference
3. When not found, `*result` is not modified
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("hello world");
	jc_MutableString sub = jcms_newFrom("world");
	size_t idx = 0;
	int fail = 0;
	if (jcms_indexOfFrontWithInst(a, sub, &idx) != JC_MS__SUCCESSFUL_OP || idx != 6) fail = 1;
	jcms_delete(a);
	jcms_delete(sub);
	return fail;
}
```

### int jcms_indexOfFrontWithCh(const JC_MutableString* const ms, const char* const ch, size_t* result)
> This is a public library interface. It returns a status code of type int and finds the first occurrence of the C string ch, searching from the front.<br>
**Note: A NULL result returns JC_MS__NULL_RESULT; a NULL ms returns JC_MS__NULL; a NULL buffer or ch returns JC_MS__NULL_BUFFER; an empty ch sets *result to the length of ms and returns success; when not found, JC_MS__WITHOUT_CHAR is returned.**<br>
#### *Interface behavior:*<br>
1. An empty target is treated as "appearing at the end"
2. Otherwise `strstr` locates it
3. When not found, `*result` is not modified
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("hello world");
	size_t idx = 0;
	int fail = 0;
	if (jcms_indexOfFrontWithCh(a, "world", &idx) != JC_MS__SUCCESSFUL_OP || idx != 6) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### jc_MutableString jcms_subInLengthFrontWithInst(const JC_MutableString* const ms, size_t start, size_t length)
> This is a public library interface. It returns a new mutable string instance taking length characters starting at start.<br>
**Note: If ms is NULL, NULL is returned; a NULL buffer returns a JC_MS__NULL_BUFFER instance; an empty string or length of 0 returns an empty instance without checking start; an out-of-range start returns an empty instance with status JC_MS__INVALID_START; a length beyond the remainder is truncated; the returned instance must be released via jcms_delete.**<br>
#### *Interface behavior:*<br>
1. Returns **NULL** when **ms** is **NULL**
2. A **NULL** buffer returns a **NULL_BUFFER** instance
3. `len == 0` or `length == 0` returns an empty instance **first**, and `start` is **not** checked
4. `start >= len` returns an empty instance and sets its status to **JC_MS__INVALID_START**
5. `length` beyond `len - start` is truncated
6. The range is `[start, start + length)`, left-closed and right-open
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("hello world");
	jc_MutableString s = jcms_subInLengthFrontWithInst(a, 6, 5);
	int fail = 0;
	if (!s || !jcms_equalsWithCh(s, "world")) fail = 1;
	jcms_delete(a);
	jcms_delete(s);
	return fail;
}
```

### jc_MutableString jcms_subInLengthBackWithInst(const JC_MutableString* const ms, size_t end, size_t length)
> This is a public library interface. It returns a new mutable string instance taking length characters ending at end.<br>
**Note: If ms is NULL, NULL is returned; a NULL buffer returns a JC_MS__NULL_BUFFER instance; an empty string or length of 0 returns an empty instance without checking end; an out-of-range end returns an empty instance with status JC_MS__INVALID_END; a length beyond end+1 is truncated to the beginning; the returned instance must be released via jcms_delete.**<br>
#### *Interface behavior:*<br>
1. **end** is the **inclusive** right endpoint, i.e. the index of the last character
2. `end >= len` returns an empty instance and sets its status to **JC_MS__INVALID_END**
3. `length` beyond `end + 1` is truncated to the beginning
4. The range is `[end - length + 1, end]`
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("hello world");
	jc_MutableString s = jcms_subInLengthBackWithInst(a, 10, 5);
	int fail = 0;
	if (!s || !jcms_equalsWithCh(s, "world")) fail = 1;
	jcms_delete(a);
	jcms_delete(s);
	return fail;
}
```

### jc_MutableString jcms_subInRangeWithInst(const JC_MutableString* const ms, size_t start, size_t end)
> This is a public library interface. It returns a new mutable string instance taking the range [start, end).<br>
**Note: If ms is NULL, NULL is returned; a NULL buffer returns a JC_MS__NULL_BUFFER instance; an empty string or start == end returns an empty instance without bounds checking; start > end returns an empty instance with status JC_MS__INVALID_INDEX; out-of-range bounds return an empty instance with status JC_MS__INDEX_OUT_OF_BOUNDS; the returned instance must be released via jcms_delete.**<br>
#### *Interface behavior:*<br>
1. The range is `[start, end)`, left-closed and right-open
2. `start > end` returns **JC_MS__INVALID_INDEX**
3. `start >= len` or `end > len` returns **JC_MS__INDEX_OUT_OF_BOUNDS**
4. `start == end` returns an empty instance
5. Note the status is **INVALID_INDEX** here, while the String module uses **INVALID_IDX**
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("hello world");
	jc_MutableString s = jcms_subInRangeWithInst(a, 6, 11);
	int fail = 0;
	if (!s || !jcms_equalsWithCh(s, "world")) fail = 1;
	jcms_delete(a);
	jcms_delete(s);
	return fail;
}
```

### jc_MutableString jcms_subInLengthFrontWithCh(const char* const ch, size_t start, size_t length)
> This is a public library interface. It returns a new mutable string instance taking length characters starting at start from the C string ch.<br>
**Note: If ch is NULL, a JC_MS__NULL_BUFFER instance is returned; an empty string or length of 0 returns an empty instance without checking start; an out-of-range start returns an empty instance with status JC_MS__INVALID_START; the returned instance must be released via jcms_delete.**<br>
#### *Interface behavior:*<br>
1. Same semantics as **jcms_subInLengthFrontWithInst**, with the input being a C string
2. The length is computed on the fly with `strlen(ch)`
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString s = jcms_subInLengthFrontWithCh("hello world", 6, 5);
	int fail = 0;
	if (!s || !jcms_equalsWithCh(s, "world")) fail = 1;
	jcms_delete(s);
	return fail;
}
```

### jc_MutableString jcms_subInLengthBackWithCh(const char* const ch, size_t end, size_t length)
> This is a public library interface. It returns a new mutable string instance taking length characters ending at end from the C string ch.<br>
**Note: If ch is NULL, a JC_MS__NULL_BUFFER instance is returned; an empty string or length of 0 returns an empty instance without checking end; an out-of-range end returns an empty instance with status JC_MS__INVALID_END; the returned instance must be released via jcms_delete.**<br>
#### *Interface behavior:*<br>
1. Same semantics as **jcms_subInLengthBackWithInst**, with the input being a C string
2. `end` is the inclusive right endpoint
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString s = jcms_subInLengthBackWithCh("hello world", 10, 5);
	int fail = 0;
	if (!s || !jcms_equalsWithCh(s, "world")) fail = 1;
	jcms_delete(s);
	return fail;
}
```

### jc_MutableString jcms_subInRangeWithCh(const char* const ch, size_t start, size_t end)
> This is a public library interface. It returns a new mutable string instance taking the range [start, end) from the C string ch.<br>
**Note: If ch is NULL, a JC_MS__NULL_BUFFER instance is returned; an empty string or start == end returns an empty instance; start > end returns an empty instance with status JC_MS__INVALID_INDEX; out-of-range bounds return an empty instance with status JC_MS__INDEX_OUT_OF_BOUNDS; the returned instance must be released via jcms_delete.**<br>
#### *Interface behavior:*<br>
1. Same semantics as **jcms_subInRangeWithInst**, with the input being a C string
2. The range is left-closed and right-open
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString s = jcms_subInRangeWithCh("hello world", 6, 11);
	int fail = 0;
	if (!s || !jcms_equalsWithCh(s, "world")) fail = 1;
	jcms_delete(s);
	return fail;
}
```

### int jcms_replaceFirstWithInst(JC_MutableString* ms, const char* const target, const JC_MutableString* const replacement)
> This is a public library interface. It returns a status code of type int and replaces the first occurrence of target in ms with the content of replacement, in place.<br>
**Note: A NULL ms returns JC_MS__NULL; an instance status other than JC_MS__AVAILABLE returns that status; a NULL target returns JC_MS__NULL_TARGET; a NULL replacement or NULL replacement buffer returns JC_MS__INVALID_REPLACEMENT; a replacement pointing inside ms's own buffer returns JC_MS__INVALID_REPLACEMENT; when no target matches, JC_MS__NO_TARGET_MATCHED is returned; a failed reallocation returns JC_MS__REALLOCATION_FAILED.**<br>
#### *Interface behavior:*<br>
1. Parameters are checked first, then whether **replacement** lies inside the ms buffer
2. Empty content + empty target: the whole content becomes **replacement**
3. Empty content + non-empty target: **JC_MS__NO_TARGET_MATCHED**
4. Non-empty content + empty target: equivalent to appending **replacement**
5. When the match is found and the lengths are equal, a `memmove` overwrite happens without reallocation
6. When the lengths differ, `realloc` happens as needed, the suffix (including `'\0'`) is moved first, then the replacement is written
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("a-b-c");
	jc_MutableString rep = jcms_newFrom("X");
	int fail = 0;
	if (jcms_replaceFirstWithInst(a, "-", rep) != JC_MS__SUCCESSFUL_OP) fail = 1;
	if (!jcms_equalsWithCh(a, "aXb-c")) fail = 1;
	jcms_delete(a);
	jcms_delete(rep);
	return fail;
}
```

### int jcms_replaceFirstWithCh(JC_MutableString* ms, const char* const target, const char* const replacement)
> This is a public library interface. It returns a status code of type int and replaces the first occurrence of target in ms with the C string replacement, in place.<br>
**Note: A NULL ms returns JC_MS__NULL; an instance status other than JC_MS__AVAILABLE returns that status; a NULL target returns JC_MS__NULL_TARGET; a NULL replacement returns JC_MS__INVALID_REPLACEMENT; a replacement pointing inside ms's own buffer returns JC_MS__INVALID_REPLACEMENT; when no target matches, JC_MS__NO_TARGET_MATCHED is returned.**<br>
#### *Interface behavior:*<br>
1. Same semantics as **jcms_replaceFirstWithInst**, with the replacement being a C string
2. The remaining edge cases are identical
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("a-b-c");
	int fail = 0;
	if (jcms_replaceFirstWithCh(a, "-", "X") != JC_MS__SUCCESSFUL_OP) fail = 1;
	if (!jcms_equalsWithCh(a, "aXb-c")) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### int jcms_replaceAllWithInst(JC_MutableString* ms, const char* const target, const JC_MutableString* const replacement)
> This is a public library interface. It returns a status code of type int and replaces every occurrence of target in ms with the content of replacement, in place.<br>
**Note: A NULL ms returns JC_MS__NULL; an instance status other than JC_MS__AVAILABLE returns that status; a NULL target returns JC_MS__NULL_TARGET; a NULL replacement or NULL replacement buffer returns JC_MS__INVALID_REPLACEMENT; a replacement pointing inside ms's own buffer returns JC_MS__INVALID_REPLACEMENT; when no target matches, JC_MS__NO_TARGET_MATCHED is returned; a failed positions allocation / reallocation returns JC_MS__ALLOCATION_FAILED / JC_MS__REALLOCATION_FAILED.**<br>
#### *Interface behavior:*<br>
1. Empty content + empty target: the whole content becomes **replacement**
2. Empty content + non-empty target: **JC_MS__NO_TARGET_MATCHED**
3. Non-empty content + empty target: equivalent to appending **replacement**
4. The first pass records every **non-overlapping** match in a dynamic array
5. The final length is computed once and the buffer is grown if needed
6. The second pass replaces **from back to front**, so earlier replacements do not shift later positions
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("a-b-c");
	jc_MutableString rep = jcms_newFrom("X");
	int fail = 0;
	if (jcms_replaceAllWithInst(a, "-", rep) != JC_MS__SUCCESSFUL_OP) fail = 1;
	if (!jcms_equalsWithCh(a, "aXbXc")) fail = 1;
	jcms_delete(a);
	jcms_delete(rep);
	return fail;
}
```

### int jcms_replaceAllWithCh(JC_MutableString* ms, const char* const target, const char* const replacement)
> This is a public library interface. It returns a status code of type int and replaces every occurrence of target in ms with the C string replacement, in place.<br>
**Note: A NULL ms returns JC_MS__NULL; an instance status other than JC_MS__AVAILABLE returns that status; a NULL target returns JC_MS__NULL_TARGET; a NULL replacement returns JC_MS__INVALID_REPLACEMENT; a replacement pointing inside ms's own buffer returns JC_MS__INVALID_REPLACEMENT; when no target matches, JC_MS__NO_TARGET_MATCHED is returned.**<br>
#### *Interface behavior:*<br>
1. Same semantics as **jcms_replaceAllWithInst**, with the replacement being a C string
2. Every non-overlapping occurrence is replaced
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("a-b-c");
	int fail = 0;
	if (jcms_replaceAllWithCh(a, "-", "X") != JC_MS__SUCCESSFUL_OP) fail = 1;
	if (!jcms_equalsWithCh(a, "aXbXc")) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### bool jcms_startWithCh(const JC_MutableString* const ms, const char* const prefix)
> This is a public library interface. It returns a bool result indicating whether ms starts with the C string prefix.<br>
**Note: If ms is NULL or its buffer is NULL, false is returned; a NULL prefix returns false; an empty prefix returns true; a prefix longer than ms returns false.**<br>
#### *Interface behavior:*<br>
1. Empty instances, empty buffers, and a **NULL** prefix all return **false**
2. An empty prefix returns **true** for any valid instance
3. When the length is insufficient, **false** is returned
4. Otherwise `strncmp` compares the prefix length
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("hello world");
	int fail = 0;
	if (!jcms_startWithCh(a, "hello")) fail = 1;
	if (jcms_startWithCh(a, "world")) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### bool jcms_startWithInst(const JC_MutableString* const ms, const JC_MutableString* const prefix)
> This is a public library interface. It returns a bool result indicating whether ms starts with the sub-string instance prefix.<br>
**Note: A NULL prefix returns false; a NULL prefix buffer is forwarded to jcms_startWithCh and also yields false.**<br>
#### *Interface behavior:*<br>
1. A **NULL** **prefix** returns **false** immediately
2. Otherwise `prefix->buffer` is forwarded to **jcms_startWithCh**
3. So an invalid prefix buffer yields **false**
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("hello world");
	jc_MutableString p = jcms_newFrom("hello");
	int fail = 0;
	if (!jcms_startWithInst(a, p)) fail = 1;
	jcms_delete(a);
	jcms_delete(p);
	return fail;
}
```

### bool jcms_endWithCh(const JC_MutableString* const ms, const char* const suffix)
> This is a public library interface. It returns a bool result indicating whether ms ends with the C string suffix.<br>
**Note: If ms is NULL or its buffer is NULL, false is returned; a NULL suffix returns false; an empty suffix returns true; a suffix longer than ms returns false.**<br>
#### *Interface behavior:*<br>
1. Empty instances, empty buffers, and a **NULL** suffix all return **false**
2. An empty suffix returns **true** for any valid instance
3. When the length is insufficient, **false** is returned
4. Otherwise `strncmp` compares the tail
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("hello world");
	int fail = 0;
	if (!jcms_endWithCh(a, "world")) fail = 1;
	if (jcms_endWithCh(a, "hello")) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### bool jcms_endWithInst(const JC_MutableString* const ms, const JC_MutableString* const suffix)
> This is a public library interface. It returns a bool result indicating whether ms ends with the sub-string instance suffix.<br>
**Note: A NULL suffix returns false; a NULL suffix buffer is forwarded to jcms_endWithCh and also yields false.**<br>
#### *Interface behavior:*<br>
1. A **NULL** **suffix** returns **false** immediately
2. Otherwise `suffix->buffer` is forwarded to **jcms_endWithCh**
3. So an invalid suffix buffer yields **false**
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("hello world");
	jc_MutableString s = jcms_newFrom("world");
	int fail = 0;
	if (!jcms_endWithInst(a, s)) fail = 1;
	jcms_delete(a);
	jcms_delete(s);
	return fail;
}
```

### bool jcms_isEmpty(const JC_MutableString* const ms)
> This is a public library interface. It returns a bool result indicating whether the instance is an empty string.<br>
**Note: When ms is NULL, its buffer is NULL, or the content is empty, true is returned.**<br>
#### *Interface behavior:*<br>
1. All three "empty" shapes return **true**
2. Only non-empty content returns **false**
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("");
	int fail = 0;
	if (!jcms_isEmpty(a)) fail = 1;
	if (!jcms_isEmpty(NULL)) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### bool jcms_isBlank(const JC_MutableString* const ms, JC_SpaceMode mode)
> This is a public library interface. It returns a bool result indicating whether the instance is empty or consists only of whitespace.<br>
**Note: Whitespace classification is controlled by mode; when ms is NULL or its buffer is NULL, true is returned.**<br>
#### *Interface behavior:*<br>
1. **jcms_isEmpty** is checked first; empty returns **true**
2. Then `isSpaceInternal` checks every character
3. A single non-whitespace character returns **false**
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom(" \t\n");
	jc_MutableString b = jcms_newFrom(" a ");
	int fail = 0;
	if (!jcms_isBlank(a, JC_SPACE_ASCII)) fail = 1;
	if (jcms_isBlank(b, JC_SPACE_ASCII)) fail = 1;
	jcms_delete(a);
	jcms_delete(b);
	return fail;
}
```

### bool jcms_equalsWithInst(const JC_MutableString* const ms, const JC_MutableString* const obj)
> This is a public library interface. It returns a bool result indicating whether two mutable string instances have equal content.<br>
**Note: Both parameters NULL returns true; only one NULL returns false; both buffers NULL returns true; only one buffer NULL returns false; both lengths 0 returns true; only one length 0 returns false; otherwise strcmp decides.**<br>
#### *Interface behavior:*<br>
1. The pointer level is handled first
2. Then the buffer level
3. Then the zero-length case
4. Finally `strcmp` compares the content
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("abc");
	jc_MutableString b = jcms_newFrom("abc");
	jc_MutableString c = jcms_newFrom("abd");
	int fail = 0;
	if (!jcms_equalsWithInst(a, b)) fail = 1;
	if (jcms_equalsWithInst(a, c)) fail = 1;
	if (!jcms_equalsWithInst(NULL, NULL)) fail = 1;
	jcms_delete(a);
	jcms_delete(b);
	jcms_delete(c);
	return fail;
}
```

### bool jcms_equalsIgnoreCaseWithInst(const JC_MutableString* const ms, const JC_MutableString* const obj, JC_SpaceMode mode)
> This is a public library interface. It returns a bool result indicating whether two instances are equal ignoring case.<br>
**Note: mode semantics are the same as jcms_isBlank; the NULL/buffer/zero-length checks match jcms_equalsWithInst; different lengths return false immediately.**<br>
#### *Interface behavior:*<br>
1. The pre-checks match **jcms_equalsWithInst**
2. Different lengths return **false**
3. Then characters are compared after lowercasing
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("AbC");
	jc_MutableString b = jcms_newFrom("aBc");
	int fail = 0;
	if (!jcms_equalsIgnoreCaseWithInst(a, b, JC_SPACE_ASCII)) fail = 1;
	jcms_delete(a);
	jcms_delete(b);
	return fail;
}
```

### bool jcms_equalsWithCh(const JC_MutableString* const ms, const char* const obj)
> This is a public library interface. It returns a bool result indicating whether the instance content equals the C string obj.<br>
**Note: A NULL ms returns false; a NULL buffer with a NULL obj returns true; only one NULL returns false; both empty strings return true; only one empty returns false; otherwise strcmp decides.**<br>
#### *Interface behavior:*<br>
1. A **NULL** **ms** returns **false**
2. A **NULL** buffer with a **NULL** **obj** returns **true**
3. Otherwise `strcmp` compares
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("abc");
	int fail = 0;
	if (!jcms_equalsWithCh(a, "abc")) fail = 1;
	if (jcms_equalsWithCh(a, "abd")) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### bool jcms_equalsIgnoreCaseWithCh(const JC_MutableString* const ms, const char* const obj, JC_SpaceMode mode)
> This is a public library interface. It returns a bool result indicating whether the instance content equals the C string obj ignoring case.<br>
**Note: mode semantics are the same as jcms_isBlank; the NULL/buffer/empty checks match jcms_equalsWithCh; different lengths return false immediately.**<br>
#### *Interface behavior:*<br>
1. The pre-checks match **jcms_equalsWithCh**
2. `len` is compared with `strlen(obj)` first
3. Then characters are compared after lowercasing
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("AbC");
	int fail = 0;
	if (!jcms_equalsIgnoreCaseWithCh(a, "aBc", JC_SPACE_ASCII)) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### bool jcms_containsWithInst(const JC_MutableString* const ms, const JC_MutableString* const obj)
> This is a public library interface. It returns a bool result indicating whether ms contains the sub-string obj.<br>
**Note: Both parameters NULL returns true; only one NULL returns false; both buffers NULL returns true; only one buffer NULL returns false; otherwise strstr decides.**<br>
#### *Interface behavior:*<br>
1. An empty sub-string is a sub-string of any string and returns **true**
2. Otherwise `strstr` decides
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("hello world");
	jc_MutableString yes = jcms_newFrom("world");
	jc_MutableString no = jcms_newFrom("zzz");
	int fail = 0;
	if (!jcms_containsWithInst(a, yes)) fail = 1;
	if (jcms_containsWithInst(a, no)) fail = 1;
	jcms_delete(a);
	jcms_delete(yes);
	jcms_delete(no);
	return fail;
}
```

### bool jcms_containsIgnoreCaseWithInst(const JC_MutableString* const ms, const JC_MutableString* const obj, JC_SpaceMode mode)
> This is a public library interface. It returns a bool result indicating whether ms contains the sub-string obj ignoring case.<br>
**Note: mode semantics are the same as jcms_isBlank; the NULL/buffer checks match jcms_containsWithInst; an empty sub-string is a sub-string of any string.**<br>
#### *Interface behavior:*<br>
1. The internal `containsIgnoreCase` performs the case-insensitive search
2. The remaining edge cases match **jcms_containsWithInst**
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("Hello World");
	jc_MutableString yes = jcms_newFrom("WORLD");
	int fail = 0;
	if (!jcms_containsIgnoreCaseWithInst(a, yes, JC_SPACE_ASCII)) fail = 1;
	jcms_delete(a);
	jcms_delete(yes);
	return fail;
}
```

### bool jcms_containsWithCh(const JC_MutableString* const ms, const char* const ch)
> This is a public library interface. It returns a bool result indicating whether ms contains the C string ch.<br>
**Note: A NULL ms returns false; a NULL buffer with a NULL ch returns true; only one NULL returns false; otherwise strstr decides.**<br>
#### *Interface behavior:*<br>
1. A **NULL** **ms** returns **false**
2. A **NULL** buffer with a **NULL** **ch** returns **true**
3. Otherwise `strstr` decides
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("hello world");
	int fail = 0;
	if (!jcms_containsWithCh(a, "world")) fail = 1;
	if (jcms_containsWithCh(a, "zzz")) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### bool jcms_containsIgnoreCaseWithCh(const JC_MutableString* const ms, const char* const ch, JC_SpaceMode mode)
> This is a public library interface. It returns a bool result indicating whether ms contains the C string ch ignoring case.<br>
**Note: mode semantics are the same as jcms_isBlank; the NULL/buffer checks match jcms_containsWithCh; an empty ch is a sub-string of any string.**<br>
#### *Interface behavior:*<br>
1. The internal `containsIgnoreCase` performs the case-insensitive search
2. The remaining edge cases match **jcms_containsWithCh**
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("Hello World");
	int fail = 0;
	if (!jcms_containsIgnoreCaseWithCh(a, "WORLD", JC_SPACE_ASCII)) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### int jcms_compareWithInst(const JC_MutableString* const ms1, const JC_MutableString* const ms2, int* result)
> This is a public library interface. It returns a status code of type int, compares two instances lexicographically, and writes the result to result.<br>
**Note: A NULL result returns JC_MS__NULL_RECEIVER; both parameters NULL sets *result to 0 and returns success; only one NULL returns JC_MS__NULL; both buffers NULL sets *result to 0 and returns success; only one buffer NULL returns JC_MS__NULL_BUFFER; otherwise the strcmp result is written to *result.**<br>
#### *Interface behavior:*<br>
1. A negative `*result` means **ms1 < ms2**, 0 means equal, positive means **ms1 > ms2**
2. Two **NULL** instances or two invalid buffers are treated as equal
3. When only one side is valid, an error code is returned and `*result` is not written
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("abc");
	jc_MutableString b = jcms_newFrom("abd");
	int result = 1;
	int fail = 0;
	if (jcms_compareWithInst(a, b, &result) != JC_MS__SUCCESSFUL_OP || result >= 0) fail = 1;
	jcms_delete(a);
	jcms_delete(b);
	return fail;
}
```

### int jcms_compareIgnoreCaseWithInst(const JC_MutableString* const ms1, const JC_MutableString* const ms2, int* result, JC_SpaceMode mode)
> This is a public library interface. It returns a status code of type int, compares two instances lexicographically ignoring case, and writes the result to result.<br>
**Note: mode semantics are the same as jcms_isBlank; the NULL/buffer checks match jcms_compareWithInst; otherwise the case-insensitive comparison result is written to *result.**<br>
#### *Interface behavior:*<br>
1. The internal `compareIgnoreCase` performs the comparison
2. The meaning of `*result` matches **jcms_compareWithInst**
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("AbC");
	jc_MutableString b = jcms_newFrom("aBc");
	int result = 1;
	int fail = 0;
	if (jcms_compareIgnoreCaseWithInst(a, b, &result, JC_SPACE_ASCII) != JC_MS__SUCCESSFUL_OP || result != 0) fail = 1;
	jcms_delete(a);
	jcms_delete(b);
	return fail;
}
```

### int jcms_compareWithCh(const JC_MutableString* const ms, const char* const ch, int* result)
> This is a public library interface. It returns a status code of type int, compares an instance with the C string ch lexicographically, and writes the result to result.<br>
**Note: A NULL result returns JC_MS__NULL_RECEIVER; a NULL ms returns JC_MS__NULL; a NULL buffer with a NULL ch sets *result to 0 and returns success; only one NULL returns JC_MS__NULL_BUFFER; otherwise the strcmp result is written to *result.**<br>
#### *Interface behavior:*<br>
1. A negative `*result` means **ms < ch**, 0 means equal, positive means **ms > ch**
2. A **NULL** buffer with a **NULL** **ch** is treated as equal
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("abc");
	int result = 1;
	int fail = 0;
	if (jcms_compareWithCh(a, "abc", &result) != JC_MS__SUCCESSFUL_OP || result != 0) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### int jcms_compareIgnoreCaseWithCh(const JC_MutableString* const ms, const char* const ch, int* result, JC_SpaceMode mode)
> This is a public library interface. It returns a status code of type int, compares an instance with the C string ch lexicographically ignoring case, and writes the result to result.<br>
**Note: mode semantics are the same as jcms_isBlank; the NULL/buffer checks match jcms_compareWithCh; otherwise the case-insensitive comparison result is written to *result.**<br>
#### *Interface behavior:*<br>
1. The internal `compareIgnoreCase` performs the comparison
2. The meaning of `*result` matches **jcms_compareWithCh**
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("AbC");
	int result = 1;
	int fail = 0;
	if (jcms_compareIgnoreCaseWithCh(a, "aBc", &result, JC_SPACE_ASCII) != JC_MS__SUCCESSFUL_OP || result != 0) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### char* jcms_toCharArray(const JC_MutableString* const ms)
> This is a public library interface. It returns a newly allocated C string copy.<br>
**Note: The caller is responsible for freeing the returned value; if ms is NULL or its buffer is NULL, NULL is returned; an empty string returns a freeable 1-byte empty string.**<br>
#### *Interface behavior:*<br>
1. The empty string is handled separately: 1 byte is allocated and `'\0'` is written
2. Otherwise `len + 1` bytes are allocated and the whole content is copied
3. The returned pointer is not the instance's internal buffer
```C
#include "JC_MutableString.h"
#include <stdlib.h>
#include <string.h>

int main(void) {
	jc_MutableString a = jcms_newFrom("hello");
	char* copy = jcms_toCharArray(a);
	int fail = 0;
	if (!copy || strcmp(copy, "hello") != 0) fail = 1;
	free(copy);
	jcms_delete(a);
	return fail;
}
```

### int jcms_toInt(const JC_MutableString* const ms, int* result, JC_SpaceMode mode)
> This is a public library interface. It returns a status code of type int and parses the content as a decimal int into result.<br>
**Note: A NULL ms, a NULL buffer, or empty content returns JC_MS__EMPTY; an instance status other than JC_MS__AVAILABLE returns that status; a NULL result returns JC_MS__NULL_INT; all-whitespace content returns JC_MS__BLANK; an invalid format returns JC_MS__NOT_INT; overflow returns JC_MS__OVERFLOW_INT.**<br>
#### *Interface behavior:*<br>
1. Leading and trailing whitespace are skipped according to **mode**
2. One optional sign followed only by decimal digits is accepted
3. Accumulation happens in `long long`, then `INT_MIN` / `INT_MAX` is checked
4. `*result` is not modified on failure
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("12345");
	int v = 0;
	int fail = 0;
	if (jcms_toInt(a, &v, JC_SPACE_ASCII) != JC_MS__SUCCESSFUL_OP || v != 12345) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### int jcms_toLong(const JC_MutableString* const ms, long* result, JC_SpaceMode mode)
> This is a public library interface. It returns a status code of type int and parses the content as a decimal long into result.<br>
**Note: A NULL ms, a NULL buffer, or empty content returns JC_MS__EMPTY; an abnormal status returns that status; a NULL result returns JC_MS__NULL_LONG; all-whitespace content returns JC_MS__BLANK; an invalid format returns JC_MS__NOT_LONG; overflow returns JC_MS__OVERFLOW_LONG.**<br>
#### *Interface behavior:*<br>
1. The rules match **jcms_toInt**, with **long** as the target type
2. The range is checked against **LONG_MIN / LONG_MAX**
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("123456789");
	long v = 0;
	int fail = 0;
	if (jcms_toLong(a, &v, JC_SPACE_ASCII) != JC_MS__SUCCESSFUL_OP || v != 123456789L) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### int jcms_toLongLong(const JC_MutableString* const ms, long long* result, JC_SpaceMode mode)
> This is a public library interface. It returns a status code of type int and parses the content as a decimal long long into result.<br>
**Note: A NULL ms, a NULL buffer, or empty content returns JC_MS__EMPTY; an abnormal status returns that status; a NULL result returns JC_MS__NULL_LONGLONG; all-whitespace content returns JC_MS__BLANK; an invalid format returns JC_MS__NOT_LONGLONG; overflow returns JC_MS__OVERFLOW_LONGLONG.**<br>
#### *Interface behavior:*<br>
1. The rules match **jcms_toInt**, with **long long** as the target type
2. The range is checked against **LLONG_MIN / LLONG_MAX**
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("1234567890123");
	long long v = 0;
	int fail = 0;
	if (jcms_toLongLong(a, &v, JC_SPACE_ASCII) != JC_MS__SUCCESSFUL_OP || v != 1234567890123LL) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### int jcms_toFloat(const JC_MutableString* const ms, float* result, JC_SpaceMode mode)
> This is a public library interface. It returns a status code of type int and parses the content as a float into result.<br>
**Note: A NULL ms, a NULL buffer, or empty content returns JC_MS__EMPTY; an abnormal status returns that status; a NULL result returns JC_MS__NULL_FLOAT; all-whitespace content returns JC_MS__BLANK; an invalid format returns JC_MS__NOT_FLOAT; a value outside the float range returns JC_MS__OVERFLOW_FLOAT.**<br>
#### *Interface behavior:*<br>
1. Parsing uses `strtod` and `errno == ERANGE` is treated as overflow
2. The value is then checked against `> FLT_MAX` or `< -FLT_MAX`
3. Note: there is no inf / nan pass-through here, unlike `jcstr_toFloat` in the String module
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("3.5");
	float v = 0.0f;
	int fail = 0;
	if (jcms_toFloat(a, &v, JC_SPACE_ASCII) != JC_MS__SUCCESSFUL_OP || v < 3.4f || v > 3.6f) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### int jcms_toDouble(const JC_MutableString* const ms, double* result, JC_SpaceMode mode)
> This is a public library interface. It returns a status code of type int and parses the content as a double into result.<br>
**Note: A NULL ms, a NULL buffer, or empty content returns JC_MS__EMPTY; an abnormal status returns that status; a NULL result returns JC_MS__NULL_DOUBLE; all-whitespace content returns JC_MS__BLANK; an invalid format returns JC_MS__NOT_DOUBLE; a value outside the double range returns JC_MS__OVERFLOW_DOUBLE.**<br>
#### *Interface behavior:*<br>
1. Parsing uses `strtod` and `errno == ERANGE` is treated as overflow
2. Parsing must cover the end of the valid segment
3. `*result` is not modified on failure
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("2.25");
	double v = 0.0;
	int fail = 0;
	if (jcms_toDouble(a, &v, JC_SPACE_ASCII) != JC_MS__SUCCESSFUL_OP || v < 2.24 || v > 2.26) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### int jcms_toLowerCase(JC_MutableString* ms, JC_SpaceMode mode)
> This is a public library interface. It returns a status code of type int and converts the content to lower case in place.<br>
**Note: A NULL ms returns JC_MS__NULL; a NULL buffer returns JC_MS__NULL_BUFFER; the status is **not** checked here, so instances with an abnormal status are modified too; an empty string returns success.**<br>
#### *Interface behavior:*<br>
1. Empty instances and empty buffers return their respective error codes
2. `toLowerInternal` converts each character; only English letters are affected
3. The length is unchanged and no reallocation happens
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("HeLLo");
	int fail = 0;
	if (jcms_toLowerCase(a, JC_SPACE_ASCII) != JC_MS__SUCCESSFUL_OP) fail = 1;
	if (!jcms_equalsWithCh(a, "hello")) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### int jcms_toUpperCase(JC_MutableString* ms, JC_SpaceMode mode)
> This is a public library interface. It returns a status code of type int and converts the content to upper case in place.<br>
**Note: A NULL ms returns JC_MS__NULL; a NULL buffer returns JC_MS__NULL_BUFFER; the status is **not** checked here, so instances with an abnormal status are modified too; an empty string returns success.**<br>
#### *Interface behavior:*<br>
1. Empty instances and empty buffers return their respective error codes
2. `toUpperInternal` converts each character; only English letters are affected
3. The length is unchanged and no reallocation happens
```C
#include "JC_MutableString.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("HeLLo");
	int fail = 0;
	if (jcms_toUpperCase(a, JC_SPACE_ASCII) != JC_MS__SUCCESSFUL_OP) fail = 1;
	if (!jcms_equalsWithCh(a, "HELLO")) fail = 1;
	jcms_delete(a);
	return fail;
}
```

### jc_String jcms_toString(const JC_MutableString* const ms)
> This is a public library interface. It returns an immutable string instance with the same content.<br>
**Note: If ms is NULL, jcstr_newFrom(NULL) is returned, which is a String instance with status JC_STR__NULL_BUFFER, not NULL; the returned instance must be released via jcstr_delete.**<br>
#### *Interface behavior:*<br>
1. **ms** being **NULL** returns **jcstr_newFrom(NULL)**
2. Otherwise returns **jcstr_newFrom(ms->buffer)**, a deep copy
3. The result is a `jc_String` and must be released with **jcstr_delete**, never `jcms_delete`
```C
#include "JC_MutableString.h"
#include "JC_String.h"

int main(void) {
	jc_MutableString a = jcms_newFrom("hello");
	jc_String s = jcms_toString(a);
	int fail = 0;
	if (!s || !jcstr_equalsWithCh(s, "hello")) fail = 1;
	jcstr_delete(s);
	jcms_delete(a);
	return fail;
}
```




