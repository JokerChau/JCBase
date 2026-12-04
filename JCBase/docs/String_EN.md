# String
## Other Languages md
### 简体中文
[String.md 简中版](String.md)
## Interface Description

### jc_String jcstr_newFrom(const char* const content)
> This is a public library interface. It creates a string instance from C string content.<br>
**Note: If content is NULL, the returned instance has status JC_STR__NULL_BUFFER; if allocation fails, an instance with status JC_STR__NULL_BUFFER may also be returned; if even the instance itself cannot be allocated, NULL is returned. The returned instance must be released via jcstr_delete.**<br>
#### *Interface behavior:*<br>
1. Creating from **'\0'** or **NULL** returns an instance of length **0** with status **JC_STR__NULL_BUFFER**
2. Creating from **""** or **"\0"** returns an instance of length **0** with status **JC_STR__AVAILABLE**
3. Creating from a variable or a literal copies the content as-is
4. If allocation fails, **NULL** is returned
5. Strings with an embedded **\0** in the middle are not supported
```C
#include "JC_String.h"
#include "JC_IO.h"

int main(void) {
	jc_String a = jcstr_newFrom("Hello world");
	int b = 0;
	if (jcstr_getStatus(a) != JC_STR__AVAILABLE || jcio_writeLineString(stdout, a) != JC_IO__SUCCESSFUL_OP) b = 1;
	jcstr_delete(a);
	return b;
}
```

### void jcstr_delete(jc_String str)
> This is a public library interface with no return value. It releases the given string instance and its internal buffer.<br>
**Note: Passing in NULL will not crash, but do not pass in a non-jc_String variable that has been cast to "jc_String".**<br>
#### *Interface behavior:*<br>
1. Accepts a pointer and releases memory according to the preset operations for **String**
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("Hello world");
	int b = 0;
	if (jcstr_getStatus(a) != JC_STR__AVAILABLE) b = 1;
	jcstr_delete(a);
	return b;
}
```

### int jcstr_getStatus(const JC_String* const str)
> This is a public library interface. It returns a status code of type int and requires a string instance.<br>
**Note: When str is NULL, it returns JC_STR__NULL; otherwise it returns the instance's current status.**<br>
#### *Interface behavior:*<br>
1. Returns the status code carried by the instance
2. Passing **NULL** returns **JC_STR__NULL**
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("Hello world");
	int b = 0;
	if (jcstr_getStatus(a) != JC_STR__AVAILABLE) b = 1;
	jcstr_delete(a);
	return b;
}
```

### size_t jcstr_getLength(const JC_String* const str)
> This is a public library interface. It returns the string length as size_t (excluding the trailing '\0') and requires a string instance.<br>
**Note: When str is NULL or its buffer is NULL, it returns 0; otherwise it returns the cached length of the instance.**<br>
#### *Interface behavior:*<br>
1. Returns **0** when **NULL** is passed in or the instance's **buffer** is **NULL**
2. Otherwise returns the recorded length
```C
#include "JC_String.h"
#include <stdio.h>

int main(void) {
	jc_String a = jcstr_newFrom("Hello world");
	if (jcstr_getStatus(a) != JC_STR__AVAILABLE) {
		jcstr_delete(a);
		return 1;
	}
	size_t length = jcstr_getLength(a);
	printf("%zu", length);
	jcstr_delete(a);
	return 0;
}
```

### const char* jcstr_statusToCharArray(const int status)
> This is a public library interface. It returns a human-readable description of the given status code.<br>
**Note: The returned string is static; the caller must not and need not free it; unknown statuses return "Unknown status".**<br>
#### *Interface behavior:*<br>
1. Translates every enumerator of `JC_StringStatus` into an English description
2. Returns **"Unknown status"** for any value outside the enumeration
3. The returned pointer is never NULL
```C
#include "JC_String.h"
#include <stdio.h>

int main(void) {
	jc_String a = jcstr_newFrom("hello");
	printf("%s\n", jcstr_statusToCharArray(jcstr_getStatus(a)));
	jcstr_delete(a);
	return 0;
}
```

### jc_String jcstr_appendWithInst(const JC_String* const str1, const JC_String* const str2)
> This is a public library interface. It returns a new string instance whose content is str1 followed by str2. The original instances are unchanged.<br>
**Note: If str1 is NULL, NULL is returned; if str1's buffer is invalid, an instance with status JC_STR__NULL_BUFFER is returned; if str2 is NULL, a copy of str1 is returned carrying status JC_STR__INVALID_FOLLOWER; if str2's buffer is invalid, a copy of str1 is returned carrying status JC_STR__INVALID_FOLLOWER_BUFFER; if the combined length exceeds SIZE_MAX, an instance with status JC_STR__LEN_OUT_OF_TYPE_MAX is returned; if allocating the combined buffer fails, an instance with status JC_STR__COMBINATION_FAILED is returned. The returned instance must be released via jcstr_delete.**<br>
#### *Interface behavior:*<br>
1. When **str1** is **NULL** the result cannot be determined, so **NULL** is returned
2. When **str1**'s **buffer** is **NULL**, an instance with status **JC_STR__NULL_BUFFER** is returned
3. When **str2** is **NULL** or has an invalid buffer, the call degrades to a copy of **str1** and the abnormal status is written onto the returned instance
4. When both are valid, `len1 + len2 + 1` is checked for **size_t** overflow first; overflow returns **JC_STR__LEN_OUT_OF_TYPE_MAX**
5. The combined buffer is then allocated; failure returns **JC_STR__COMBINATION_FAILED**
6. On success an instance with status **JC_STR__AVAILABLE** is returned, and concatenation never modifies **str1** or **str2**
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("Hello");
	jc_String b = jcstr_newFrom(" World");
	jc_String c = jcstr_appendWithInst(a, b);
	int fail = 0;
	if (jcstr_getStatus(c) != JC_STR__AVAILABLE) fail = 1;
	jcstr_delete(a);
	jcstr_delete(b);
	jcstr_delete(c);
	return fail;
}
```

### jc_String jcstr_appendWithCh(const JC_String* const str, const char* const content)
> This is a public library interface. It returns a new string instance whose content is str followed by the C string content. The original instance is unchanged.<br>
**Note: If str is NULL, NULL is returned; if str's buffer is invalid, an instance with status JC_STR__NULL_BUFFER is returned; if content is NULL, a copy of str is returned carrying status JC_STR__INVALID_FOLLOWER; if the combined length exceeds SIZE_MAX, an instance with status JC_STR__LEN_OUT_OF_TYPE_MAX is returned; if allocating the combined buffer fails, an instance with status JC_STR__COMBINATION_FAILED is returned. The returned instance must be released via jcstr_delete.**<br>
#### *Interface behavior:*<br>
1. Returns **NULL** when **str** is **NULL**
2. When **str**'s **buffer** is **NULL**, an instance with status **JC_STR__NULL_BUFFER** is returned
3. When **content** is **NULL**, degrades to a copy of **str** with status **JC_STR__INVALID_FOLLOWER**
4. When both are valid, `len1 + len2 + 1` is checked for **size_t** overflow first; overflow returns **JC_STR__LEN_OUT_OF_TYPE_MAX**
5. The combined buffer is then allocated; failure returns **JC_STR__COMBINATION_FAILED**
6. On success a new instance with status **JC_STR__AVAILABLE** is returned, and the original instance is unchanged
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("Hello");
	jc_String c = jcstr_appendWithCh(a, " World");
	int fail = 0;
	if (jcstr_getStatus(c) != JC_STR__AVAILABLE) fail = 1;
	jcstr_delete(a);
	jcstr_delete(c);
	return fail;
}
```

### jc_String jcstr_reverse(const JC_String* const str)
> This is a public library interface. It returns a new string instance whose content is str reversed. The original instance is unchanged.<br>
**Note: If str is NULL, NULL is returned; if str's buffer is invalid, an instance with status JC_STR__NULL_BUFFER is returned; an empty string returns an empty string instance. The returned instance must be released via jcstr_delete.**<br>
#### *Interface behavior:*<br>
1. Returns **NULL** when **str** is **NULL**
2. An invalid buffer returns an instance with status **JC_STR__NULL_BUFFER**
3. An empty string returns an empty string instance with status **JC_STR__AVAILABLE**
4. Otherwise a `len + 1` buffer is allocated and characters are swapped from both ends toward the middle
```C
#include "JC_String.h"
#include <string.h>

int main(void) {
	jc_String a = jcstr_newFrom("abcde");
	jc_String r = jcstr_reverse(a);
	int fail = 0;
	if (!r || !jcstr_equalsWithCh(r, "edcba")) fail = 1;
	jcstr_delete(a);
	jcstr_delete(r);
	return fail;
}
```

### int jcstr_split(const JC_String* const str, char delimiter, jc_String** outArray, size_t* count, bool removeEmptyEntries)
> This is a public library interface. It returns a status code of type int and splits str by the given delimiter into sub-string instances, outputting the array via outArray and the element count via count.<br>
**Note: outArray and count must be non-NULL; when removeEmptyEntries is true, empty sub-strings are dropped; the caller is responsible for releasing each instance in outArray (jcstr_delete) and outArray itself (free); if allocating the array itself fails, JC_STR__ALLOCATION_FAILED is returned with *outArray == NULL and *count == 0; if some elements fail to be constructed, JC_STR__PARTIAL_SPLIT is returned and the corresponding slots may be instances with status JC_STR__NULL_BUFFER or NULL pointers; if all segments are filtered out, JC_STR__SUCCESSFUL_OP is returned with *outArray == NULL and *count == 0.**<br>
#### *Interface behavior:*<br>
1. **outArray** is checked first: **NULL** returns **JC_STR__NULL_ARRAY**; then **count**: **NULL** returns **JC_STR__NULL_COUNT**
2. When both out-parameters are valid they are set to **NULL** / **0** first, so no failure leaves a dangling pointer
3. **str** being **NULL** returns **JC_STR__NULL**; a **NULL** buffer returns **JC_STR__NULL_BUFFER**
4. An empty string is treated as **1** empty sub-string (**0** when filtering is enabled)
5. On success, `*outArray` is an array that must be released with `free`, and every element is an independent `jc_String` (or **NULL**)
6. When an element allocation fails, that slot is a **NULL** pointer and **JC_STR__PARTIAL_SPLIT** is returned, so iteration must check for NULL
```C
#include "JC_String.h"
#include <stdlib.h>

int main(void) {
	jc_String a = jcstr_newFrom("a,b,c");
	jc_String* parts = NULL;
	size_t count = 0;
	int fail = 0;

	if (jcstr_split(a, ',', &parts, &count, false) != JC_STR__SUCCESSFUL_OP) fail = 1;
	if (count != 3) fail = 1;

	for (size_t i = 0; i < count; i++) jcstr_delete(parts[i]);
	free(parts);
	jcstr_delete(a);
	return fail;
}
```

### jc_String jcstr_trim(const JC_String* const str, JC_SpaceMode mode)
> This is a public library interface. It returns a new string instance with leading and trailing whitespace removed. The original instance is unchanged.<br>
**Note: Whitespace classification is controlled by mode - JC_SPACE_ASCII uses fixed ASCII whitespace (space, \t, \n, \r, \v, \f); JC_SPACE_LOCALE or unknown modes follow the current locale's isspace; if the content is entirely whitespace, an empty string instance is returned. The returned instance must be released via jcstr_delete.**<br>
#### *Interface behavior:*<br>
1. Returns **NULL** when **str** is **NULL**
2. An invalid buffer returns an instance with status **JC_STR__NULL_BUFFER**
3. An empty string or all-whitespace content returns an empty string instance with status **JC_STR__AVAILABLE**
4. Otherwise both ends shrink toward the middle and only the remaining segment is copied
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("  hello  ");
	jc_String t = jcstr_trim(a, JC_SPACE_ASCII);
	int fail = 0;
	if (!t || !jcstr_equalsWithCh(t, "hello")) fail = 1;
	jcstr_delete(a);
	jcstr_delete(t);
	return fail;
}
```

### jc_String jcstr_trimFront(const JC_String* const str, JC_SpaceMode mode)
> This is a public library interface. It returns a new string instance with leading whitespace removed. The original instance is unchanged.<br>
**Note: mode semantics are the same as jcstr_trim; if the content is entirely whitespace, an empty string instance is returned. The returned instance must be released via jcstr_delete.**<br>
#### *Interface behavior:*<br>
1. Only the leading side is trimmed; trailing whitespace is preserved
2. **NULL** / invalid buffer / all-whitespace handling is identical to **jcstr_trim**
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("  hello  ");
	jc_String t = jcstr_trimFront(a, JC_SPACE_ASCII);
	int fail = 0;
	if (!t || !jcstr_equalsWithCh(t, "hello  ")) fail = 1;
	jcstr_delete(a);
	jcstr_delete(t);
	return fail;
}
```

### jc_String jcstr_trimBack(const JC_String* const str, JC_SpaceMode mode)
> This is a public library interface. It returns a new string instance with trailing whitespace removed. The original instance is unchanged.<br>
**Note: mode semantics are the same as jcstr_trim; if the content is entirely whitespace, an empty string instance is returned. The returned instance must be released via jcstr_delete.**<br>
#### *Interface behavior:*<br>
1. Only the trailing side is trimmed; leading whitespace is preserved
2. **NULL** / invalid buffer / all-whitespace handling is identical to **jcstr_trim**
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("  hello  ");
	jc_String t = jcstr_trimBack(a, JC_SPACE_ASCII);
	int fail = 0;
	if (!t || !jcstr_equalsWithCh(t, "  hello")) fail = 1;
	jcstr_delete(a);
	jcstr_delete(t);
	return fail;
}
```

### jc_String jcstr_clone(const JC_String* const str)
> This is a public library interface. It returns a deep-copied new string instance with the same content as str. The original instance is unchanged.<br>
**Note: If str is NULL, NULL is returned; if str's buffer is invalid, an instance with status JC_STR__NULL_BUFFER is returned. The returned instance must be released via jcstr_delete.**<br>
#### *Interface behavior:*<br>
1. Returns **NULL** when **str** is **NULL**
2. An invalid buffer returns an instance with status **JC_STR__NULL_BUFFER**
3. On success, the returned instance has the same content but a completely independent address
4. Modifying the copy never affects the original instance
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("hello");
	jc_String b = jcstr_clone(a);
	int fail = 0;
	if (!b || b == a || !jcstr_equalsWithCh(b, "hello")) fail = 1;
	jcstr_delete(a);
	jcstr_delete(b);
	return fail;
}
```

### int jcstr_charAt(const JC_String* const str, size_t index, char* result)
> This is a public library interface. It returns a status code of type int and writes the character at index in str to result.<br>
**Note: index is 0-based; if result is NULL, JC_STR__NULL_CHAR is returned; if str is NULL, JC_STR__NULL is returned; if the buffer is NULL, JC_STR__NULL_BUFFER is returned; if index is out of bounds, JC_STR__IDX_OUT_BOUNDS is returned; on success, JC_STR__SUCCESSFUL_OP is returned.**<br>
#### *Interface behavior:*<br>
1. Checks **result** first, then **str** and its buffer, and finally the index
2. On success the character is written to `*result`
3. No failure path modifies `*result`
4. Accessing the trailing `'\0'` by index is out of bounds
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("hello");
	char ch = 0;
	int fail = 0;
	if (jcstr_charAt(a, 1, &ch) != JC_STR__SUCCESSFUL_OP || ch != 'e') fail = 1;
	jcstr_delete(a);
	return fail;
}
```

### int jcstr_indexOfFront(const JC_String* const str, char ch, size_t* result)
> This is a public library interface. It returns a status code of type int and writes to result the first position of character ch, searching from the front.<br>
**Note: If result is NULL, JC_STR__NULL_RECEIVER is returned; if not found, JC_STR__WITHOUT_CH is returned and *result is not modified; if found, JC_STR__SUCCESSFUL_OP is returned.**<br>
#### *Interface behavior:*<br>
1. Returns **JC_STR__NULL_RECEIVER** immediately when **result** is **NULL**
2. Returns the matching error code when **str** or its buffer is invalid
3. On success `*result` is a 0-based index
4. When not found, `*result` keeps its value from before the call
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("banana");
	size_t idx = 0;
	int fail = 0;
	if (jcstr_indexOfFront(a, 'n', &idx) != JC_STR__SUCCESSFUL_OP || idx != 2) fail = 1;
	jcstr_delete(a);
	return fail;
}
```

### int jcstr_indexOfBack(const JC_String* const str, char ch, size_t* result)
> This is a public library interface. It returns a status code of type int and writes to result the first position of character ch, searching from the back.<br>
**Note: If result is NULL, JC_STR__NULL_RECEIVER is returned; if not found, JC_STR__WITHOUT_CH is returned and *result is not modified; if found, JC_STR__SUCCESSFUL_OP is returned.**<br>
#### *Interface behavior:*<br>
1. Symmetric to **jcstr_indexOfFront**, but searches from the end toward the front
2. When not found, `*result` is not modified
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("banana");
	size_t idx = 0;
	int fail = 0;
	if (jcstr_indexOfBack(a, 'n', &idx) != JC_STR__SUCCESSFUL_OP || idx != 4) fail = 1;
	jcstr_delete(a);
	return fail;
}
```

### int jcstr_indexOfFrontWithInst(const JC_String* const str, const JC_String* const sub, size_t* result)
> This is a public library interface. It returns a status code of type int and writes to result the first position of sub-string instance sub, searching from the front.<br>
**Note: If result is NULL, JC_STR__NULL_RECEIVER is returned; if either parameter is NULL or has a NULL buffer, the corresponding error code is returned; if sub is an empty string, *result is set to the length of str and JC_STR__SUCCESSFUL_OP is returned; if not found, JC_STR__WITHOUT_CH is returned.**<br>
#### *Interface behavior:*<br>
1. An empty sub-string is treated as "appearing at the end", so `*result` equals the length of **str**
2. Otherwise `strstr` is used and `*result` is the index difference
3. When not found, `*result` is not modified
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("hello world");
	jc_String sub = jcstr_newFrom("world");
	size_t idx = 0;
	int fail = 0;
	if (jcstr_indexOfFrontWithInst(a, sub, &idx) != JC_STR__SUCCESSFUL_OP || idx != 6) fail = 1;
	jcstr_delete(a);
	jcstr_delete(sub);
	return fail;
}
```

### int jcstr_indexOfFrontWithCh(const JC_String* const str, const char* const ch, size_t* result)
> This is a public library interface. It returns a status code of type int and writes to result the first position of C string ch, searching from the front.<br>
**Note: If result is NULL, JC_STR__NULL_RECEIVER is returned; if str is NULL, JC_STR__NULL is returned; if the buffer or ch is NULL, JC_STR__NULL_BUFFER is returned; if ch is an empty string, *result is set to the length of str and JC_STR__SUCCESSFUL_OP is returned; if not found, JC_STR__WITHOUT_CH is returned.**<br>
#### *Interface behavior:*<br>
1. Same semantics as **jcstr_indexOfFrontWithInst**, with the target being a C string
2. An empty target is likewise treated as appearing at the end
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("hello world");
	size_t idx = 0;
	int fail = 0;
	if (jcstr_indexOfFrontWithCh(a, "world", &idx) != JC_STR__SUCCESSFUL_OP || idx != 6) fail = 1;
	jcstr_delete(a);
	return fail;
}
```

### jc_String jcstr_subInLengthFrontWithInst(const JC_String* const str, size_t start, size_t length)
> This is a public library interface. It returns a new string instance taking length characters starting at start from str. The original instance is unchanged.<br>
**Note: If start is out of bounds, an empty string instance with status JC_STR__INVALID_START is returned; if length exceeds the remaining length, it is truncated automatically; an empty string or length of 0 returns an empty string instance. The returned instance must be released via jcstr_delete.**<br>
#### *Interface behavior:*<br>
1. `start` must be less than the length of **str**, otherwise **JC_STR__INVALID_START** is returned
2. When `length` exceeds the remainder, it is truncated to the remainder
3. When `length` is 0, an empty string instance is returned
4. The range is `[start, start + length)`, left-closed and right-open
5. **Order matters**: when `buffer[0] == '\0'` or `length == 0`, an empty string instance is returned first and `start` is **not** bounds-checked
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("hello world");
	jc_String s = jcstr_subInLengthFrontWithInst(a, 6, 5);
	int fail = 0;
	if (!s || !jcstr_equalsWithCh(s, "world")) fail = 1;
	jcstr_delete(a);
	jcstr_delete(s);
	return fail;
}
```

### jc_String jcstr_subInLengthBackWithInst(const JC_String* const str, size_t end, size_t length)
> This is a public library interface. It returns a new string instance taking length characters ending at end from str. The original instance is unchanged.<br>
**Note: If end is out of bounds, an empty string instance with status JC_STR__INVALID_END is returned; if length exceeds end+1, it is truncated to the beginning; an empty string or length of 0 returns an empty string instance. The returned instance must be released via jcstr_delete.**<br>
#### *Interface behavior:*<br>
1. `end` is the **inclusive** right endpoint, i.e. the index of the last character
2. `end` must be less than the length, otherwise **JC_STR__INVALID_END** is returned
3. When `length` exceeds `end + 1`, it is truncated to the beginning
4. The range is `[end - length + 1, end]`
5. **Order matters**: when `buffer[0] == '\0'` or `length == 0`, an empty string instance is returned first and `end` is **not** bounds-checked
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("hello world");
	jc_String s = jcstr_subInLengthBackWithInst(a, 10, 5);
	int fail = 0;
	if (!s || !jcstr_equalsWithCh(s, "world")) fail = 1;
	jcstr_delete(a);
	jcstr_delete(s);
	return fail;
}
```

### jc_String jcstr_subInRangeWithInst(const JC_String* const str, size_t start, size_t end)
> This is a public library interface. It returns a new string instance taking the range [start, end) from str. The original instance is unchanged.<br>
**Note: If start > end, an empty string instance with status JC_STR__INVALID_IDX is returned; if start or end is out of bounds, an empty string instance with status JC_STR__IDX_OUT_BOUNDS is returned; if start == end, an empty string instance is returned. The returned instance must be released via jcstr_delete.**<br>
#### *Interface behavior:*<br>
1. The range is `[start, end)`, left-closed and right-open
2. `start > end` returns **JC_STR__INVALID_IDX** first
3. `start` or `end` beyond the length returns **JC_STR__IDX_OUT_BOUNDS**
4. `start == end` returns an empty string instance
5. **Order matters**: when `buffer[0] == '\0'` or `start == end`, an empty string instance is returned first and bounds are **not** checked
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("hello world");
	jc_String s = jcstr_subInRangeWithInst(a, 6, 11);
	int fail = 0;
	if (!s || !jcstr_equalsWithCh(s, "world")) fail = 1;
	jcstr_delete(a);
	jcstr_delete(s);
	return fail;
}
```

### jc_String jcstr_subInLengthFrontWithCh(const char* const ch, size_t start, size_t length)
> This is a public library interface. It returns a new string instance taking length characters starting at start from the C string ch.<br>
**Note: If ch is NULL, an instance with status JC_STR__NULL_BUFFER is returned; if start is out of bounds, an empty string instance with status JC_STR__INVALID_START is returned; if length exceeds the remaining length, it is truncated automatically. The returned instance must be released via jcstr_delete.**<br>
#### *Interface behavior:*<br>
1. Same semantics as **jcstr_subInLengthFrontWithInst**, with the input being a C string
2. When **ch** is **NULL**, an instance with **JC_STR__NULL_BUFFER** is returned instead of NULL
```C
#include "JC_String.h"

int main(void) {
	jc_String s = jcstr_subInLengthFrontWithCh("hello world", 6, 5);
	int fail = 0;
	if (!s || !jcstr_equalsWithCh(s, "world")) fail = 1;
	jcstr_delete(s);
	return fail;
}
```

### jc_String jcstr_subInLengthBackWithCh(const char* const ch, size_t end, size_t length)
> This is a public library interface. It returns a new string instance taking length characters ending at end from the C string ch.<br>
**Note: If ch is NULL, an instance with status JC_STR__NULL_BUFFER is returned; if end is out of bounds, an empty string instance with status JC_STR__INVALID_END is returned; if length exceeds end+1, it is truncated to the beginning. The returned instance must be released via jcstr_delete.**<br>
#### *Interface behavior:*<br>
1. Same semantics as **jcstr_subInLengthBackWithInst**, with the input being a C string
2. `end` is the inclusive right endpoint
```C
#include "JC_String.h"

int main(void) {
	jc_String s = jcstr_subInLengthBackWithCh("hello world", 10, 5);
	int fail = 0;
	if (!s || !jcstr_equalsWithCh(s, "world")) fail = 1;
	jcstr_delete(s);
	return fail;
}
```

### jc_String jcstr_subInRangeWithCh(const char* const ch, size_t start, size_t end)
> This is a public library interface. It returns a new string instance taking the range [start, end) from the C string ch.<br>
**Note: If ch is NULL, an instance with status JC_STR__NULL_BUFFER is returned; if start > end, an empty string instance with status JC_STR__INVALID_IDX is returned; if out of bounds, an empty string instance with status JC_STR__IDX_OUT_BOUNDS is returned. The returned instance must be released via jcstr_delete.**<br>
#### *Interface behavior:*<br>
1. Same semantics as **jcstr_subInRangeWithInst**, with the input being a C string
2. The range is left-closed and right-open
```C
#include "JC_String.h"

int main(void) {
	jc_String s = jcstr_subInRangeWithCh("hello world", 6, 11);
	int fail = 0;
	if (!s || !jcstr_equalsWithCh(s, "world")) fail = 1;
	jcstr_delete(s);
	return fail;
}
```

### jc_String jcstr_replaceFirstWithInst(const JC_String* const str, const char* const target, const JC_String* const replacement)
> This is a public library interface. It returns a new string instance with the first occurrence of target in str replaced by the content of replacement. The original instance is unchanged.<br>
**Note: If str is NULL, NULL is returned; if str's buffer is invalid, an instance with status JC_STR__NULL_BUFFER is returned; if target is NULL, a copy of the original content with status JC_STR__NULL_TARGET is returned; if replacement is NULL or has an invalid buffer, a copy of the original content with status JC_STR__INVALID_REPLACEMENT is returned; when target is empty and str is non-empty it is equivalent to appending replacement at the end, and when both are empty it is equivalent to replacing the whole content; a non-empty target that is not found in an empty or non-matching str returns a copy of the original content. The returned instance must be released via jcstr_delete.**<br>
#### *Interface behavior:*<br>
1. Only the first occurrence is replaced; later occurrences are kept
2. When **target** is **NULL** or **replacement** is invalid, a copy of the original content is returned carrying the error status
3. Empty **target** behaves as described in the note
4. When the target is not found, a copy of the original content is returned
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("a-b-c");
	jc_String rep = jcstr_newFrom("X");
	jc_String r = jcstr_replaceFirstWithInst(a, "-", rep);
	int fail = 0;
	if (!r || !jcstr_equalsWithCh(r, "aXb-c")) fail = 1;
	jcstr_delete(a);
	jcstr_delete(rep);
	jcstr_delete(r);
	return fail;
}
```

### jc_String jcstr_replaceAllWithInst(const JC_String* const str, const char* const target, const JC_String* const replacement)
> This is a public library interface. It returns a new string instance with every occurrence of target in str replaced by the content of replacement. The original instance is unchanged.<br>
**Note: If str is NULL, NULL is returned; if str's buffer is invalid, an instance with status JC_STR__NULL_BUFFER is returned; if target is NULL, a copy of the original content with status JC_STR__NULL_TARGET is returned; if replacement is NULL or has an invalid buffer, a copy of the original content with status JC_STR__INVALID_REPLACEMENT is returned; the empty-target semantics are the same as jcstr_replaceFirstWithInst; a non-empty target that is not found in an empty or non-matching str returns a copy of the original content. The returned instance must be released via jcstr_delete.**<br>
#### *Interface behavior:*<br>
1. Replaces every non-overlapping occurrence
2. Edge cases are identical to **jcstr_replaceFirstWithInst**
3. The result buffer is sized once and then allocated
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("a-b-c");
	jc_String rep = jcstr_newFrom("X");
	jc_String r = jcstr_replaceAllWithInst(a, "-", rep);
	int fail = 0;
	if (!r || !jcstr_equalsWithCh(r, "aXbXc")) fail = 1;
	jcstr_delete(a);
	jcstr_delete(rep);
	jcstr_delete(r);
	return fail;
}
```

### jc_String jcstr_replaceFirstWithCh(const JC_String* const str, const char* const target, const char* const replacement)
> This is a public library interface. It returns a new string instance with the first occurrence of target in str replaced by the C string replacement. The original instance is unchanged.<br>
**Note: If str is NULL, NULL is returned; if str's buffer is invalid, an instance with status JC_STR__NULL_BUFFER is returned; if target is NULL, a copy of the original content with status JC_STR__NULL_TARGET is returned; if replacement is NULL, a copy of the original content with status JC_STR__INVALID_REPLACEMENT is returned; the empty-target semantics are the same as jcstr_replaceFirstWithInst; a non-empty target that is not found in an empty or non-matching str returns a copy of the original content. The returned instance must be released via jcstr_delete.**<br>
#### *Interface behavior:*<br>
1. Same semantics as **jcstr_replaceFirstWithInst**, with the replacement being a C string
2. When **replacement** is **NULL**, a copy of the original content with **JC_STR__INVALID_REPLACEMENT** is returned
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("a-b-c");
	jc_String r = jcstr_replaceFirstWithCh(a, "-", "X");
	int fail = 0;
	if (!r || !jcstr_equalsWithCh(r, "aXb-c")) fail = 1;
	jcstr_delete(a);
	jcstr_delete(r);
	return fail;
}
```

### jc_String jcstr_replaceAllWithCh(const JC_String* const str, const char* const target, const char* const replacement)
> This is a public library interface. It returns a new string instance with every occurrence of target in str replaced by the C string replacement. The original instance is unchanged.<br>
**Note: If str is NULL, NULL is returned; if str's buffer is invalid, an instance with status JC_STR__NULL_BUFFER is returned; if target is NULL, a copy of the original content with status JC_STR__NULL_TARGET is returned; if replacement is NULL, a copy of the original content with status JC_STR__INVALID_REPLACEMENT is returned; the empty-target semantics are the same as jcstr_replaceAllWithInst; a non-empty target that is not found in an empty or non-matching str returns a copy of the original content. The returned instance must be released via jcstr_delete.**<br>
#### *Interface behavior:*<br>
1. Same semantics as **jcstr_replaceAllWithInst**, with the replacement being a C string
2. Replaces every non-overlapping occurrence
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("a-b-c");
	jc_String r = jcstr_replaceAllWithCh(a, "-", "X");
	int fail = 0;
	if (!r || !jcstr_equalsWithCh(r, "aXbXc")) fail = 1;
	jcstr_delete(a);
	jcstr_delete(r);
	return fail;
}
```

### bool jcstr_startWithCh(const JC_String* const str, const char* const prefix)
> This is a public library interface. It returns a bool result indicating whether str starts with the C string prefix.<br>
**Note: If str is NULL or its buffer is NULL, false is returned; if prefix is NULL, false is returned; if prefix is an empty string, true is returned.**<br>
#### *Interface behavior:*<br>
1. An empty prefix returns **true** for any valid instance
2. When **prefix** is longer than `str`, **false** is returned
3. Comparison is byte-wise and locale-independent
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("hello world");
	int fail = 0;
	if (!jcstr_startWithCh(a, "hello")) fail = 1;
	if (jcstr_startWithCh(a, "world")) fail = 1;
	jcstr_delete(a);
	return fail;
}
```

### bool jcstr_endWithCh(const JC_String* const str, const char* const suffix)
> This is a public library interface. It returns a bool result indicating whether str ends with the C string suffix.<br>
**Note: If str is NULL or its buffer is NULL, false is returned; if suffix is NULL, false is returned; if suffix is an empty string, true is returned.**<br>
#### *Interface behavior:*<br>
1. An empty suffix returns **true** for any valid instance
2. When **suffix** is longer than `str`, **false** is returned
3. Comparison is byte-wise
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("hello world");
	int fail = 0;
	if (!jcstr_endWithCh(a, "world")) fail = 1;
	if (jcstr_endWithCh(a, "hello")) fail = 1;
	jcstr_delete(a);
	return fail;
}
```

### bool jcstr_startWithInst(const JC_String* const str, const JC_String* const prefix)
> This is a public library interface. It returns a bool result indicating whether str starts with the string instance prefix.<br>
**Note: If prefix is NULL, false is returned; if prefix's buffer is invalid its buffer is NULL, and jcstr_startWithCh returns false as well; the remaining edge cases are the same as jcstr_startWithCh.**<br>
#### *Interface behavior:*<br>
1. Returns **false** immediately when **prefix** is **NULL**
2. Otherwise `prefix->buffer` is forwarded to **jcstr_startWithCh**
3. So an invalid **prefix** buffer yields **false**, not "treated as an empty string returning true"
4. The rest is identical to **jcstr_startWithCh**
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("hello world");
	jc_String p = jcstr_newFrom("hello");
	int fail = 0;
	if (!jcstr_startWithInst(a, p)) fail = 1;
	jcstr_delete(a);
	jcstr_delete(p);
	return fail;
}
```

### bool jcstr_endWithInst(const JC_String* const str, const JC_String* const suffix)
> This is a public library interface. It returns a bool result indicating whether str ends with the string instance suffix.<br>
**Note: If suffix is NULL, false is returned; if suffix's buffer is invalid its buffer is NULL, and jcstr_endWithCh returns false as well; the remaining edge cases are the same as jcstr_endWithCh.**<br>
#### *Interface behavior:*<br>
1. Returns **false** immediately when **suffix** is **NULL**
2. Otherwise `suffix->buffer` is forwarded to **jcstr_endWithCh**
3. So an invalid **suffix** buffer yields **false**, not "treated as an empty string returning true"
4. The rest is identical to **jcstr_endWithCh**
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("hello world");
	jc_String s = jcstr_newFrom("world");
	int fail = 0;
	if (!jcstr_endWithInst(a, s)) fail = 1;
	jcstr_delete(a);
	jcstr_delete(s);
	return fail;
}
```

### bool jcstr_isEmpty(const JC_String* const str)
> This is a public library interface. It returns a bool result indicating whether str is an empty string.<br>
**Note: When str is NULL, its buffer is NULL, or its content is empty, true is returned.**<br>
#### *Interface behavior:*<br>
1. All three "empty" shapes count as **true**: the instance is **NULL**, the buffer is **NULL**, or the content is `""`
2. Only non-empty content returns **false**
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("");
	int fail = 0;
	if (!jcstr_isEmpty(a)) fail = 1;
	if (!jcstr_isEmpty(NULL)) fail = 1;
	jcstr_delete(a);
	return fail;
}
```

### bool jcstr_isBlank(const JC_String* const str, JC_SpaceMode mode)
> This is a public library interface. It returns a bool result indicating whether str is empty or consists only of whitespace.<br>
**Note: Whitespace classification is controlled by mode - JC_SPACE_ASCII uses fixed ASCII whitespace (space, \t, \n, \r, \v, \f); JC_SPACE_LOCALE or unknown modes follow the current locale's isspace; when str is NULL or its buffer is NULL, true is returned.**<br>
#### *Interface behavior:*<br>
1. An empty string or a **NULL** instance returns **true**
2. A single non-whitespace character makes it return **false**
3. **mode** only affects what counts as whitespace
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom(" \t\n");
	jc_String b = jcstr_newFrom(" a ");
	int fail = 0;
	if (!jcstr_isBlank(a, JC_SPACE_ASCII)) fail = 1;
	if (jcstr_isBlank(b, JC_SPACE_ASCII)) fail = 1;
	jcstr_delete(a);
	jcstr_delete(b);
	return fail;
}
```

### bool jcstr_equalsWithInst(const JC_String* const str1, const JC_String* const str2)
> This is a public library interface. It returns a bool result indicating whether two string instances are equal.<br>
**Note: When both parameters are NULL, true is returned; when only one is NULL, false is returned; when both buffers are NULL, true is returned; when only one buffer is NULL, false is returned; when both are empty strings, true is returned; when only one is empty, false is returned; otherwise content is compared.**<br>
#### *Interface behavior:*<br>
1. Handles the pointer level first, then the buffer level
2. A **NULL** buffer and an empty string are treated as equivalent
3. Everything else is decided by `strcmp`
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("abc");
	jc_String b = jcstr_newFrom("abc");
	jc_String c = jcstr_newFrom("abd");
	int fail = 0;
	if (!jcstr_equalsWithInst(a, b)) fail = 1;
	if (jcstr_equalsWithInst(a, c)) fail = 1;
	if (!jcstr_equalsWithInst(NULL, NULL)) fail = 1;
	jcstr_delete(a);
	jcstr_delete(b);
	jcstr_delete(c);
	return fail;
}
```

### bool jcstr_equalsIgnoreCaseWithInst(const JC_String* const str1, const JC_String* const str2, JC_SpaceMode mode)
> This is a public library interface. It returns a bool result indicating whether two string instances are equal ignoring case.<br>
**Note: mode semantics are the same as jcstr_isBlank and decide whether case conversion uses fixed ASCII rules or follows the locale; NULL/buffer/empty-string handling is the same as jcstr_equalsWithInst; lengths are compared first.**<br>
#### *Interface behavior:*<br>
1. Quickly rejects different lengths first
2. Then compares character by character after lowercasing
3. **mode** only affects the case-conversion rules
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("AbC");
	jc_String b = jcstr_newFrom("aBc");
	int fail = 0;
	if (!jcstr_equalsIgnoreCaseWithInst(a, b, JC_SPACE_ASCII)) fail = 1;
	jcstr_delete(a);
	jcstr_delete(b);
	return fail;
}
```

### bool jcstr_equalsWithCh(const JC_String* const str, const char* const ch)
> This is a public library interface. It returns a bool result indicating whether the content of a string instance equals the C string ch.<br>
**Note: If str is NULL, false is returned; if both str's buffer and ch are NULL, true is returned; if only one is NULL, false is returned; if both are empty strings, true is returned; if only one is empty, false is returned; otherwise content is compared.**<br>
#### *Interface behavior:*<br>
1. Returns **false** directly when **str** is **NULL**
2. Returns **true** when the buffer and **ch** are both **NULL**
3. Everything else is decided by `strcmp`
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("abc");
	int fail = 0;
	if (!jcstr_equalsWithCh(a, "abc")) fail = 1;
	if (jcstr_equalsWithCh(a, "abd")) fail = 1;
	jcstr_delete(a);
	return fail;
}
```

### bool jcstr_equalsIgnoreCaseWithCh(const JC_String* const str, const char* const ch, JC_SpaceMode mode)
> This is a public library interface. It returns a bool result indicating whether the content of a string instance equals the C string ch ignoring case.<br>
**Note: mode semantics are the same as jcstr_isBlank; NULL/buffer/empty-string handling is the same as jcstr_equalsWithCh; lengths are compared first.**<br>
#### *Interface behavior:*<br>
1. Compares lengths first
2. Then compares character by character after lowercasing
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("AbC");
	int fail = 0;
	if (!jcstr_equalsIgnoreCaseWithCh(a, "aBc", JC_SPACE_ASCII)) fail = 1;
	jcstr_delete(a);
	return fail;
}
```

### bool jcstr_containsWithInst(const JC_String* const str1, const JC_String* const str2)
> This is a public library interface. It returns a bool result indicating whether str1 contains the sub-string str2.<br>
**Note: When both parameters are NULL, true is returned; when only one is NULL, false is returned; when both buffers are NULL, true is returned; when only one buffer is NULL, false is returned; otherwise the check is delegated to strstr, and an empty needle is treated as a sub-string of any string.**<br>
#### *Interface behavior:*<br>
1. An empty needle returns **true**
2. Everything else is decided by `strstr`
3. Pointer-level handling matches **jcstr_equalsWithInst**
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("hello world");
	jc_String yes = jcstr_newFrom("world");
	jc_String no = jcstr_newFrom("zzz");
	int fail = 0;
	if (!jcstr_containsWithInst(a, yes)) fail = 1;
	if (jcstr_containsWithInst(a, no)) fail = 1;
	jcstr_delete(a);
	jcstr_delete(yes);
	jcstr_delete(no);
	return fail;
}
```

### bool jcstr_containsIgnoreCaseWithInst(const JC_String* const str1, const JC_String* const str2, JC_SpaceMode mode)
> This is a public library interface. It returns a bool result indicating whether str1 contains the sub-string str2 ignoring case.<br>
**Note: mode semantics are the same as jcstr_isBlank; NULL/buffer handling is the same as jcstr_containsWithInst; an empty needle is treated as a sub-string of any string.**<br>
#### *Interface behavior:*<br>
1. Requires case normalization before searching, so extra allocation happens
2. The remaining edge cases match **jcstr_containsWithInst**
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("Hello World");
	jc_String yes = jcstr_newFrom("WORLD");
	int fail = 0;
	if (!jcstr_containsIgnoreCaseWithInst(a, yes, JC_SPACE_ASCII)) fail = 1;
	jcstr_delete(a);
	jcstr_delete(yes);
	return fail;
}
```

### bool jcstr_containsWithCh(const JC_String* const str, const char* const ch)
> This is a public library interface. It returns a bool result indicating whether a string instance contains the C string ch.<br>
**Note: If str is NULL, false is returned; if both str's buffer and ch are NULL, true is returned; if only one is NULL, false is returned; otherwise the check is delegated to strstr, and an empty ch is treated as a sub-string of any string.**<br>
#### *Interface behavior:*<br>
1. Returns **false** when **str** is **NULL**
2. Returns **true** when the buffer and **ch** are both **NULL**
3. Everything else is decided by `strstr`
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("hello world");
	int fail = 0;
	if (!jcstr_containsWithCh(a, "world")) fail = 1;
	if (jcstr_containsWithCh(a, "zzz")) fail = 1;
	jcstr_delete(a);
	return fail;
}
```

### bool jcstr_containsIgnoreCaseWithCh(const JC_String* const str, const char* const ch, JC_SpaceMode mode)
> This is a public library interface. It returns a bool result indicating whether a string instance contains the C string ch ignoring case.<br>
**Note: mode semantics are the same as jcstr_isBlank; NULL/buffer handling is the same as jcstr_containsWithCh; an empty ch is treated as a sub-string of any string.**<br>
#### *Interface behavior:*<br>
1. Case normalization happens first, then the search
2. The remaining edge cases match **jcstr_containsWithCh**
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("Hello World");
	int fail = 0;
	if (!jcstr_containsIgnoreCaseWithCh(a, "WORLD", JC_SPACE_ASCII)) fail = 1;
	jcstr_delete(a);
	return fail;
}
```

### int jcstr_compareWithInst(const JC_String* const str1, const JC_String* const str2, int* result)
> This is a public library interface. It returns a status code of type int, compares two string instances lexicographically, and writes the comparison result to result.<br>
**Note: If result is NULL, JC_STR__NULL_RECEIVER is returned; when both parameters are NULL, *result is set to 0 and JC_STR__SUCCESSFUL_OP is returned; when only one is NULL, JC_STR__NULL is returned; when both buffers are NULL, *result is set to 0 and JC_STR__SUCCESSFUL_OP is returned; when only one buffer is NULL, JC_STR__NULL_BUFFER is returned; otherwise the strcmp result is written to *result and JC_STR__SUCCESSFUL_OP is returned.**<br>
#### *Interface behavior:*<br>
1. A negative `*result` means **str1 < str2**, 0 means equal, and a positive value means **str1 > str2**
2. Two **NULL** instances or two invalid buffers are treated as equal
3. When only one side is valid, an error code is returned and `*result` is not written
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("abc");
	jc_String b = jcstr_newFrom("abd");
	int result = 1;
	int fail = 0;
	if (jcstr_compareWithInst(a, b, &result) != JC_STR__SUCCESSFUL_OP || result >= 0) fail = 1;
	jcstr_delete(a);
	jcstr_delete(b);
	return fail;
}
```

### int jcstr_compareIgnoreCaseWithInst(const JC_String* const str1, const JC_String* const str2, int* result, JC_SpaceMode mode)
> This is a public library interface. It returns a status code of type int, compares two string instances lexicographically ignoring case, and writes the comparison result to result.<br>
**Note: mode semantics are the same as jcstr_isBlank; NULL/buffer handling is the same as jcstr_compareWithInst; otherwise the case-insensitive comparison result is written to *result and JC_STR__SUCCESSFUL_OP is returned.**<br>
#### *Interface behavior:*<br>
1. Case is normalized before the lexicographic comparison
2. The meaning of `*result` matches **jcstr_compareWithInst**
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("AbC");
	jc_String b = jcstr_newFrom("aBc");
	int result = 1;
	int fail = 0;
	if (jcstr_compareIgnoreCaseWithInst(a, b, &result, JC_SPACE_ASCII) != JC_STR__SUCCESSFUL_OP || result != 0) fail = 1;
	jcstr_delete(a);
	jcstr_delete(b);
	return fail;
}
```

### int jcstr_compareWithCh(const JC_String* const str, const char* const ch, int* result)
> This is a public library interface. It returns a status code of type int, compares a string instance with the C string ch lexicographically, and writes the comparison result to result.<br>
**Note: If result is NULL, JC_STR__NULL_RECEIVER is returned; if str is NULL, JC_STR__NULL is returned; when str's buffer and ch are both NULL, JC_STR__SUCCESSFUL_OP is returned and *result is set to 0; when only one is NULL, JC_STR__NULL_BUFFER is returned; otherwise the strcmp result is written to *result and JC_STR__SUCCESSFUL_OP is returned.**<br>
#### *Interface behavior:*<br>
1. A negative `*result` means **str < ch**, 0 means equal, and a positive value means **str > ch**
2. A **NULL** buffer and a **NULL** **ch** are treated as equal
3. When only one side is valid, an error code is returned
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("abc");
	int result = 1;
	int fail = 0;
	if (jcstr_compareWithCh(a, "abc", &result) != JC_STR__SUCCESSFUL_OP || result != 0) fail = 1;
	jcstr_delete(a);
	return fail;
}
```

### int jcstr_compareIgnoreCaseWithCh(const JC_String* const str, const char* const ch, int* result, JC_SpaceMode mode)
> This is a public library interface. It returns a status code of type int, compares a string instance with the C string ch lexicographically ignoring case, and writes the comparison result to result.<br>
**Note: mode semantics are the same as jcstr_isBlank; NULL/buffer handling is the same as jcstr_compareWithCh; otherwise the case-insensitive comparison result is written to *result and JC_STR__SUCCESSFUL_OP is returned.**<br>
#### *Interface behavior:*<br>
1. Case is normalized before the lexicographic comparison
2. The meaning of `*result` matches **jcstr_compareWithCh**
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("AbC");
	int result = 1;
	int fail = 0;
	if (jcstr_compareIgnoreCaseWithCh(a, "aBc", &result, JC_SPACE_ASCII) != JC_STR__SUCCESSFUL_OP || result != 0) fail = 1;
	jcstr_delete(a);
	return fail;
}
```

### char* jcstr_toCharArray(const JC_String* const str)
> This is a public library interface. It returns a newly allocated C string copy with the same content as str.<br>
**Note: The caller is responsible for freeing the returned value; if str is NULL or its buffer is NULL, NULL is returned; an empty string returns a freeable non-NULL empty string.**<br>
#### *Interface behavior:*<br>
1. On success a new `len + 1` buffer is returned
2. The returned pointer is **not** the instance's internal buffer
3. An empty string returns a 1-byte `""`
```C
#include "JC_String.h"
#include <stdlib.h>
#include <string.h>

int main(void) {
	jc_String a = jcstr_newFrom("hello");
	char* copy = jcstr_toCharArray(a);
	int fail = 0;
	if (!copy || strcmp(copy, "hello") != 0) fail = 1;
	free(copy);
	jcstr_delete(a);
	return fail;
}
```

### int jcstr_toInt(const JC_String* const str, int* result, JC_SpaceMode mode)
> This is a public library interface. It returns a status code of type int, parses str as a decimal integer and writes it to result.<br>
**Note: mode controls whether surrounding whitespace is skipped using fixed ASCII rules or the locale; a leading sign is allowed; an empty string or a NULL buffer returns JC_STR__EMPTY; content that is entirely whitespace returns JC_STR__BLANK; an abnormal instance status returns str->status; a NULL result returns JC_STR__NULL_INT; an invalid format returns JC_STR__NOT_INT; overflow returns JC_STR__OVERFLOW_INT; success returns JC_STR__SUCCESSFUL_OP.**<br>
#### *Interface behavior:*<br>
1. Leading whitespace is skipped according to **mode**, and trailing whitespace is skipped as well
2. Only an optional sign followed by decimal digits is accepted
3. Digits accumulate as negative values to avoid `INT_MIN` overflow, and out-of-range values return **JC_STR__OVERFLOW_INT**
4. `*result` is not modified on failure
5. When nothing remains after skipping whitespace, **JC_STR__BLANK** is returned
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("12345");
	int v = 0;
	int fail = 0;
	if (jcstr_toInt(a, &v, JC_SPACE_ASCII) != JC_STR__SUCCESSFUL_OP || v != 12345) fail = 1;
	jcstr_delete(a);
	return fail;
}
```

### int jcstr_toLong(const JC_String* const str, long* result, JC_SpaceMode mode)
> This is a public library interface. It returns a status code of type int, parses str as a decimal long and writes it to result.<br>
**Note: mode semantics are the same as jcstr_toInt; an empty string or a NULL buffer returns JC_STR__EMPTY; content that is entirely whitespace returns JC_STR__BLANK; an abnormal instance status returns str->status; a NULL result returns JC_STR__NULL_LONG; an invalid format returns JC_STR__NOT_LONG; overflow returns JC_STR__OVERFLOW_LONG; success returns JC_STR__SUCCESSFUL_OP.**<br>
#### *Interface behavior:*<br>
1. Identical rules to **jcstr_toInt**, with **long** as the target type
2. Overflow bounds are **LONG_MIN / LONG_MAX**
3. All-whitespace content also returns **JC_STR__BLANK**
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("123456789");
	long v = 0;
	int fail = 0;
	if (jcstr_toLong(a, &v, JC_SPACE_ASCII) != JC_STR__SUCCESSFUL_OP || v != 123456789L) fail = 1;
	jcstr_delete(a);
	return fail;
}
```

### int jcstr_toLongLong(const JC_String* const str, long long* result, JC_SpaceMode mode)
> This is a public library interface. It returns a status code of type int, parses str as a decimal long long and writes it to result.<br>
**Note: mode semantics are the same as jcstr_toInt; an empty string or a NULL buffer returns JC_STR__EMPTY; content that is entirely whitespace returns JC_STR__BLANK; an abnormal instance status returns str->status; a NULL result returns JC_STR__NULL_LONGLONG; an invalid format returns JC_STR__NOT_LONGLONG; overflow returns JC_STR__OVERFLOW_LONGLONG; success returns JC_STR__SUCCESSFUL_OP.**<br>
#### *Interface behavior:*<br>
1. Identical rules to **jcstr_toInt**, with **long long** as the target type
2. Overflow bounds are **LLONG_MIN / LLONG_MAX**
3. All-whitespace content also returns **JC_STR__BLANK**
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("1234567890123");
	long long v = 0;
	int fail = 0;
	if (jcstr_toLongLong(a, &v, JC_SPACE_ASCII) != JC_STR__SUCCESSFUL_OP || v != 1234567890123LL) fail = 1;
	jcstr_delete(a);
	return fail;
}
```

### int jcstr_toFloat(const JC_String* const str, float* result, JC_SpaceMode mode)
> This is a public library interface. It returns a status code of type int, parses str as a float and writes it to result.<br>
**Note: mode semantics are the same as jcstr_toInt; the implementation uses strtod and supports decimals, exponents, and the formats allowed by the C standard (including hexadecimal floats and inf/nan); an empty string or a NULL buffer returns JC_STR__EMPTY; content that is entirely whitespace returns JC_STR__BLANK; an abnormal instance status returns str->status; a NULL result returns JC_STR__NULL_FLOAT; an invalid format returns JC_STR__NOT_FLOAT; a value outside the float range returns JC_STR__OVERFLOW_FLOAT; an inf / nan result is accepted and returns success; success returns JC_STR__SUCCESSFUL_OP.**<br>
#### *Interface behavior:*<br>
1. Parsing uses `strtof`, and `errno == ERANGE` is treated as **JC_STR__OVERFLOW_FLOAT**
2. Parsing must cover the end of the valid segment, otherwise **JC_STR__NOT_FLOAT** is returned
3. `*result` is not modified on failure
4. All-whitespace content returns **JC_STR__BLANK**
5. `isinf` / `isnan` skip the range check and are written directly with **JC_STR__SUCCESSFUL_OP**
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("3.5");
	float v = 0.0f;
	int fail = 0;
	if (jcstr_toFloat(a, &v, JC_SPACE_ASCII) != JC_STR__SUCCESSFUL_OP || v < 3.4f || v > 3.6f) fail = 1;
	jcstr_delete(a);
	return fail;
}
```

### int jcstr_toDouble(const JC_String* const str, double* result, JC_SpaceMode mode)
> This is a public library interface. It returns a status code of type int, parses str as a double and writes it to result.<br>
**Note: mode semantics are the same as jcstr_toInt; the implementation uses strtod and supports decimals, exponents, and the formats allowed by the C standard (including hexadecimal floats and inf/nan); an empty string or a NULL buffer returns JC_STR__EMPTY; content that is entirely whitespace returns JC_STR__BLANK; an abnormal instance status returns str->status; a NULL result returns JC_STR__NULL_DOUBLE; an invalid format returns JC_STR__NOT_DOUBLE; a value outside the double range returns JC_STR__OVERFLOW_DOUBLE; success returns JC_STR__SUCCESSFUL_OP.**<br>
#### *Interface behavior:*<br>
1. Parsing uses `strtod`, and `errno == ERANGE` is treated as **JC_STR__OVERFLOW_DOUBLE**
2. Parsing must cover the end of the valid segment
3. `*result` is not modified on failure
4. All-whitespace content returns **JC_STR__BLANK**
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("2.25");
	double v = 0.0;
	int fail = 0;
	if (jcstr_toDouble(a, &v, JC_SPACE_ASCII) != JC_STR__SUCCESSFUL_OP || v < 2.24 || v > 2.26) fail = 1;
	jcstr_delete(a);
	return fail;
}
```

### jc_String jcstr_toLowerCase(const JC_String* const str, JC_SpaceMode mode)
> This is a public library interface. It returns a new string instance whose content is str converted to lower case. The original instance is unchanged.<br>
**Note: mode semantics are the same as jcstr_isBlank and decide whether case conversion uses fixed ASCII rules or follows the locale; if str is NULL, NULL is returned; a NULL buffer returns an instance with status JC_STR__NULL_BUFFER; an empty string returns an empty string instance. The returned instance must be released via jcstr_delete.**<br>
#### *Interface behavior:*<br>
1. A new buffer is allocated, the content is copied, and then every character is converted
2. The original instance's buffer is untouched
3. Only English letters are affected
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("HeLLo");
	jc_String r = jcstr_toLowerCase(a, JC_SPACE_ASCII);
	int fail = 0;
	if (!r || !jcstr_equalsWithCh(r, "hello")) fail = 1;
	jcstr_delete(a);
	jcstr_delete(r);
	return fail;
}
```

### jc_String jcstr_toUpperCase(const JC_String* const str, JC_SpaceMode mode)
> This is a public library interface. It returns a new string instance whose content is str converted to upper case. The original instance is unchanged.<br>
**Note: mode semantics are the same as jcstr_isBlank and decide whether case conversion uses fixed ASCII rules or follows the locale; if str is NULL, NULL is returned; a NULL buffer returns an instance with status JC_STR__NULL_BUFFER; an empty string returns an empty string instance. The returned instance must be released via jcstr_delete.**<br>
#### *Interface behavior:*<br>
1. A new buffer is allocated, the content is copied, and then every character is converted
2. The original instance's buffer is untouched
3. Only English letters are affected
```C
#include "JC_String.h"

int main(void) {
	jc_String a = jcstr_newFrom("HeLLo");
	jc_String r = jcstr_toUpperCase(a, JC_SPACE_ASCII);
	int fail = 0;
	if (!r || !jcstr_equalsWithCh(r, "HELLO")) fail = 1;
	jcstr_delete(a);
	jcstr_delete(r);
	return fail;
}
```

### jc_MutableString jcstr_toMutableString(const JC_String* const str)
> This is a public library interface. It returns a mutable string instance with the same content as str. The original instance is unchanged.<br>
**Note: If str is NULL, NULL is returned; if str's buffer is NULL, a mutable string instance with status NULL_BUFFER is returned; the returned instance must be released through the corresponding mutable-string release interface.**<br>
#### *Interface behavior:*<br>
1. Returns a **deep copy**, so modifying the mutable instance never affects the original `jc_String`
2. Must be released with **jcms_delete**, not `jcstr_delete`
3. Other mutable-string operations are described in `MutableString.md`
```C
#include "JC_String.h"
#include "JC_MutableString.h"

int main(void) {
	jc_String a = jcstr_newFrom("hello");
	jc_MutableString ms = jcstr_toMutableString(a);
	int fail = 0;
	if (!ms || !jcms_equalsWithCh(ms, "hello")) fail = 1;
	jcms_delete(ms);
	jcstr_delete(a);
	return fail;
}
```


