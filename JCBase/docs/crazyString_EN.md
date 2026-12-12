# crazyString
## Other Languages md
### 简体中文
[crazyString.md 简中版](crazyString.md)

## Design Principles

### 1. Two general principles

1. Compromise with NULL instances, C type limits and hardware limits: `length` is carried by the library; library functions that may affect `length` keep it accurate. The only exception is when the caller modifies the buffer directly through `ptrAt` (or by casting away the `const` of `view`).
2. Priority: **string semantics → buffer semantics → standard library implementation → language design**.

The comment at the top of the C file explains this in three notes:

- Note 1: a NULL instance yields NULL; C type overflow causes no change; allocation failure causes no operation; modifying instance contents outside the API may cause unexpected results.
- Note 2: "string" means the `[0, len]` range and the recorded length; "buffer" means the `[0, cap)` range and the recorded capacity.
- Note 3: if all of the above cannot explain the situation, follow the standard library implementation or the language design (usually undefined behavior).

### 2. string vs buffer

- **string**: `[0, len]`, where `buffer[len] == '\0'`; `len` is the C string length, excluding the trailing `'\0'`.
- **buffer**: `[0, cap)`, the whole allocation; `cap` is the byte capacity, including the trailing `'\0'`.
- **residual area**: `(len, cap)`, not part of the string and not guaranteed to be meaningful. `clone` copies it, `shrinkToFit` discards it, and some interfaces may write into it.
- Normal operations use string semantics. If an index falls in `(len, cap)`, buffer semantics apply (only the buffer changes; `len` may stay unchanged). If an index or length goes beyond `cap`, the standard library / language rules apply.

### 3. Failure handling

- Functions returning `jc_czyString`: return `NULL` when `str == NULL`; try to grow when capacity is insufficient and return the instance unchanged if growth fails; length or addition overflow returns the instance unchanged or `NULL` (see each interface).
- Query functions returning `size_t` / `char` / `bool`: return `0` / `'\0'` / `false` when `str == NULL` (the two-NULL exceptions for `jccstr_equals` and `jccstr_equalsBytes` are described in their interfaces).
- Allocation failure never leaves a half-modified instance; modifying interfaces keep the original instance unchanged on growth failure or overflow.

### 4. Length invariant and exceptions

A valid instance satisfies:

```text
len == strlen(buffer)
buffer[len] == '\0'
```

By design, all library interfaces that modify content should maintain this invariant. Exceptions from external modification are:

- `jccstr_ptrAt` returns a writable pointer; if the caller writes `'\0'`, `len` is not updated automatically.
- Casting away the `const` of `jccstr_view` and writing through it also breaks the invariant.

In addition, the current `jccstr_setContent` implementation does not scan content for `'\0'`; see its interface description.

After such an operation, the behavior of `len`, `equals`, `view`, etc. is the caller's responsibility. Use `endAt` or similar interfaces to repair the state if needed.

### 5. Range and length conventions

- All `from` / `to` ranges are half-open: `[from, to)`.
- All `from` / `length` ranges are `[from, from + length)`.
- For `endAt(index)`, `index` is the terminator position when `index <= len`; when `index > len`, it compacts `[0, index)` using buffer semantics.
- A `content` argument reads `content[0]` through `content[length - 1]`, not `content[length]`; the caller must ensure those `length` bytes are readable.
- `cap` is a byte count including the trailing `'\0'`; at most `cap - 1` content bytes fit.

## Usage

### 1. Create and destroy

```c
jc_czyString s = jccstr_newFrom("hello", 5);
if (!s) return 1;

jccstr_appendBytes(s, ", world", 7);
printf("%s\n", jccstr_view(s)); /* hello, world */

char* copy = jccstr_toCharArray(s);
if (copy) {
    /* use copy */
    free(copy);
}

jccstr_delete(s);
```

- `jccstr_new()`: empty string, `cap = 1`.
- `jccstr_newWithSize(capacity)`: empty string, `cap = capacity`; `capacity == 0` returns NULL.
- `jccstr_newFrom(content, length)`: copies `length` bytes from content; if a `'\0'` appears, `len` is truncated at the first one; `cap = length + 1`.
- Release every instance with `jccstr_delete`; NULL is safe.

### 2. Read

- `jccstr_view`: read-only view of the internal buffer; do not modify or free; the pointer may become invalid after modification, growth or release.
- `jccstr_toCharArray`: returns a `'\0'`-terminated copy; the caller frees it.
- `jccstr_len` / `jccstr_cap`: return `len` / `cap`.
- `jccstr_getAt`: reads one byte by index.
- `jccstr_ptrAt`: returns a writable pointer to `buffer + index`; no bounds check.
- `jccstr_first`: returns a pointer to the first byte (`buffer`); returns NULL for a NULL instance.
- `jccstr_last`: returns a pointer to the last byte (`buffer + len - 1`); returns NULL for a NULL instance; undefined for an empty string, so the caller must ensure `len > 0`.

### 3. Modify

- One byte: `changeAt`.
- Range overwrite: `changeFrom`.
- Truncate: `endAt`, `clear`.
- Remove: `removeAt`, `removeRange`.
- Insert: `insertAt`, `insertBytes`.
- Replace all: `setContent`.
- In-place reverse: `reverse` (byte-wise, not character-wise).
- Append: `appendBytes`, `append`.
- Concatenate into a new instance: `concat`.

Modifying interfaces usually return `str` itself, so calls can be chained.

### 4. Capacity

- `reserve`: grows only.
- `shrinkToFit`: shrinks to `len + 1` and discards residual.
- `reallocate`: sets `cap` directly; truncates when `cap <= len`.

### 5. Comparison

- `equals`: compares two instances; two NULLs are equal, one NULL is not.
- `equalsBytes`: compares an instance with `content + length`; two NULLs are equal, one NULL is not.
- `isEmpty`: true when `len == 0` (or the instance is NULL); `cap` is irrelevant.
- `isBlank`: true when `[0, len)` is all whitespace (or the instance is NULL / `len == 0`); the residual area is not scanned.
- `compare`: strcmp-style comparison of the contents, returning -1 / 0 / 1; two NULLs are equal.
- `compareBytes`: compares with `content + length` using memcmp over `max(len, length)` bytes; out-of-bounds is the caller's responsibility.

### 6. File I/O

- `read`: reads one line from a `FILE*`; the `\n` / `\r` line ending is not part of the content. An empty line yields an empty instance, EOF yields NULL.
- `write`: writes the content to a `FILE*`, optionally followed by a newline; returns 0 on success, -1 on failure.

## Interface Behavior

### Construction and destruction

> jc_czyString jccstr_new(void)
```text
Returns an empty instance: a 1-byte buffer, len = 0, cap = 1, buffer[0] = '\0'.
Returns NULL if allocation fails; release the instance with jccstr_delete.
```

> jc_czyString jccstr_newWithSize(size_t capacity)
```text
Returns an empty instance with cap = capacity; capacity includes the trailing '\0'.
Returns NULL when capacity == 0 or allocation fails.
buffer[0] = '\0'; [1, cap) is uninitialized residual.
```

> jc_czyString jccstr_newFrom(const char* content, size_t length)
```text
Allocates length + 1 bytes, copies the first length bytes of content, sets buffer[length] = '\0', and cap = length + 1.
It then scans buffer with memchr(buffer, '\0', length): if found, len is its offset; otherwise len = length.
Thus, if the first length bytes of content contain '\0', the string is truncated at the first one; the copied bytes after it are residual.
Returns NULL when content == NULL or length == SIZE_MAX; content must have at least length readable bytes.
```

> void jccstr_delete(jc_czyString str)
```text
Releases the instance and its internal buffer; passing NULL is safe.
Do not pass a non-instance pointer cast to jc_czyString.
```

### Views and queries

> const char* jccstr_view(jc_czyString str)
```text
Returns a const view of the internal buffer; returns NULL when str == NULL.
Do not modify through this pointer and do not free it; the pointer may become invalid after modification, growth or release.
```

> char* jccstr_toCharArray(jc_czyString str)
```text
Returns a '\0'-terminated copy; the caller must free it. Returns NULL when str == NULL or allocation fails.
Note: the current implementation copies cap + 1 bytes, including the residual after the first '\0' and one extra byte read; callers should rely only on the first len + 1 bytes.
```

> size_t jccstr_len(jc_czyString str)
```text
Returns the recorded len (excluding the trailing '\0'); returns 0 when str == NULL.
For a valid instance, len == strlen(buffer).
```

> size_t jccstr_cap(jc_czyString str)
```text
Returns the recorded cap (bytes, including the trailing '\0'); returns 0 when str == NULL.
At most cap - 1 content bytes fit.
```

> char* jccstr_ptrAt(jc_czyString str, size_t index)
```text
Returns a writable pointer buffer + index; returns NULL when str == NULL.
No bounds check: the caller must ensure index < cap.
Writing '\0' through it does not update len; writing into the residual area does not affect the string.
If len and strlen(buffer) become inconsistent, the caller is responsible.
```

> char jccstr_getAt(jc_czyString str, size_t index)
```text
Returns buffer[index]; returns '\0' when str == NULL.
No bounds check: the caller must ensure index < cap.
```

### Modification

> jc_czyString jccstr_changeAt(jc_czyString str, size_t index, char content)
```text
Returns NULL when str == NULL; writes buffer[index] = content.
content == '\0' and index <= len: len becomes index; at index == len it is unchanged.
content == '\0' and index > len: only the buffer is written; len is unchanged.
content != '\0': only the byte changes; len is unchanged. If index >= len, it may overwrite the terminator or write into residual.
The caller must ensure index < cap.
```

> jc_czyString jccstr_changeFrom(jc_czyString str, size_t from, size_t length, const char* content)
```text
Overwrites existing content starting at from with the first length bytes of content.
- from + length + 1 overflow: returns the instance unchanged.
- If capacity is insufficient, grows to from + length + 1; returns unchanged on failure.
- If content contains '\0': when from <= len, scans the written length bytes starting at buffer + from for the first '\0' and sets len to its absolute index (from + n); when from > len, only writes the buffer and leaves len unchanged.
- If content contains no '\0': when from <= len and from + length > len, writes '\0' at from + length and sets len = from + length; when from + length <= len, len is unchanged; when from > len, only writes the buffer.
Always copies the full length bytes; bytes after '\0' are residual.
content must be non-NULL and have at least length readable bytes; content should not point into str->buffer (it may dangle after growth).
```

> jc_czyString jccstr_endAt(jc_czyString str, size_t index)
```text
Returns NULL when str == NULL.
- index <= len: buffer[index] = '\0', len = index; a plain truncation, without cleaning earlier '\0' (a valid instance has none).
- index > len: compacts [0, index) using buffer semantics: non-'\0' bytes are moved forward, removing embedded '\0'; a '\0' is written after the compacted content; len is the compacted length. Bytes after index are untouched residual.
index > len is used to bring data manually written beyond len back into the string; index must be < cap, otherwise out of bounds.
Returns str itself.
```

> jc_czyString jccstr_clear(jc_czyString str)
```text
Returns NULL when str == NULL; sets buffer[0] = '\0', len = 0; cap is unchanged and residual is untouched.
Returns str itself.
```

> jc_czyString jccstr_removeAt(jc_czyString str, size_t index)
```text
Returns NULL when str == NULL.
- index == len: returns str without removing the terminator.
- index < len: removes the character at index; shifts [index + 1, len) one position left; len--; buffer[len] = '\0'.
- index > len: buffer semantics; shifts [index + 1, cap) one position left; len is unchanged. Requires index < cap, otherwise out of bounds.
Normal use is index < len; index == len is not accepted; index > len only affects residual.
Returns str itself.
```

> jc_czyString jccstr_removeRange(jc_czyString str, size_t from, size_t to)
```text
Returns NULL when str == NULL; removes the half-open range [from, to).
- from > len: buffer semantics; requires from <= to <= cap; shifts [to, cap) to from; len is unchanged; only residual is affected.
- from <= len and to > len: makes from the new end (buffer[from] = '\0', len = from), equivalent to removing up to the string end; the value of to is no longer used.
- from <= len and to <= len: shifts [to, len] (including the terminator) to from; len -= to - from.
- from == to is an empty range; content is unchanged.
Normal string semantics require from <= to <= len; buffer semantics require from <= to <= cap.
Returns str itself.
```

> jc_czyString jccstr_insertAt(jc_czyString str, size_t index, char content)
```text
Returns NULL when str == NULL; inserts one character at index.
- index > len: buffer semantics; writes buffer[index] = content directly, without shifting and without changing len; the caller must ensure index < cap.
- index <= len: grows to len + 2 if needed; shifts [index, len] (including the terminator) one position right; writes buffer[index] = content;
  if content == '\0', len = index; otherwise len++.
index == len is the boundary: a '\0' leaves len unchanged, a non-'\0' increments it.
Returns str itself.
```

> jc_czyString jccstr_insertBytes(jc_czyString str, size_t index, const char* content, size_t length)
```text
Returns NULL when str == NULL; returns str when length == 0; returns str when length > SIZE_MAX - len - 1.
First computes n with memchr(content, '\0', length): the offset of the first '\0', or length if none.
- index > len: buffer semantics; requires index + length to be representable; grows to index + length if needed; copies length bytes directly to buffer + index; does not shift and does not change len; '\0' in content does not affect len.
- index <= len: grows to len + length + 1 if needed; shifts [index, len) (excluding the terminator) right by length; copies the full length bytes to index;
  if content contains '\0' (n < length): len = index + n; the copied '\0' becomes the terminator and later bytes are residual;
  if content contains no '\0': len += length and writes '\0' at len.
content must be non-NULL and have at least length readable bytes; content should not point into str->buffer (it may dangle after growth).
Returns str itself.
```

> jc_czyString jccstr_setContent(jc_czyString str, const char* content, size_t length)
```text
Returns NULL when str == NULL; returns str when length == 0; returns str when length == SIZE_MAX.
Grows to length + 1 when capacity is insufficient (length >= cap); returns unchanged on failure.
Copies length bytes to buffer[0, length), sets buffer[length] = '\0', and len = length.
Note: the current implementation does not scan content for '\0'; it sets len = length directly. If content contains '\0', len will exceed strlen(buffer), violating the length invariant. The caller should ensure the first length bytes contain no '\0', or truncate length with memchr first.
content must be non-NULL and have at least length readable bytes.
Returns str itself.
```

> void jccstr_reverse(jc_czyString str)
```text
Reverses [0, len) in place; does nothing when str == NULL or len == 0.
len, cap and the residual area are unchanged; returns void.
Reversal works on bytes, not characters/code points: a multi-byte UTF-8 character becomes an invalid sequence.
```

### Capacity

> jc_czyString jccstr_reserve(jc_czyString str, size_t totalCapacity)
```text
Returns NULL when str == NULL; grows to totalCapacity when cap < totalCapacity; otherwise does nothing.
Grows only, never shrinks; keeps the original cap on failure; content and residual are unchanged.
Returns str itself.
```

> jc_czyString jccstr_shrinkToFit(jc_czyString str)
```text
Returns NULL when str == NULL; reallocs to len + 1; on success discards the residual in (len, cap); on failure keeps the original cap.
Content and len are unchanged; returns str itself.
```

> jc_czyString jccstr_reallocate(jc_czyString str, size_t capacity)
```text
Returns NULL when str == NULL; sets cap to capacity.
- On success, when cap == capacity and len >= capacity: len = capacity - 1 and buffer[len] = '\0' (truncation).
- When capacity > len: content is unchanged and residual is preserved (realloc may move the buffer).
- capacity == 0: depends on the realloc implementation and may free the buffer; do not use.
- On allocation failure: cap and content are unchanged.
Returns str itself.
```

> jc_czyString jccstr_clone(jc_czyString str)
```text
Returns NULL when str == NULL or allocation fails; mallocs cap bytes and copies them, preserving len, cap and residual.
The returned instance must be released with jccstr_delete.
```

### Append and concatenation

> jc_czyString jccstr_appendBytes(jc_czyString str, const char* content, size_t length)
```text
Returns NULL when str == NULL; returns str when length == 0; returns str on length overflow or growth failure.
Grows to len + length + 1 if needed.
memchr(content, '\0', length) gives want (the offset of the first '\0', or length).
Copies the full length bytes to buffer + len; len += want; buffer[len] = '\0'.
- content has no '\0': len = oldLen + length and a terminator is written at the end.
- content has '\0': len = oldLen + n; the copied '\0' is the terminator and later bytes are residual.
content must have at least length readable bytes; content should not point into str->buffer (it may dangle after growth).
Returns str itself.
```

> jc_czyString jccstr_append(jc_czyString str, jc_czyString other)
```text
Returns NULL when str == NULL; other must be non-NULL (the current implementation does not check it and crashes on NULL); returns str when other->len == 0.
Returns str on length overflow or growth failure; grows to oldLen + other->len + 1 if needed.
After growth, takes src = (str == other) ? str->buffer : other->buffer; copies other->len bytes to buffer + oldLen; writes '\0' at oldLen + addLen; scans from oldLen to the first '\0' and sets len to that position.
Normally (other's [0, len) contains no '\0'): len = oldLen + addLen; self-append is allowed; other is unchanged.
If other was corrupted by ptrAt (contains an embedded '\0'): the appended part is truncated at the first '\0' and len becomes smaller; later bytes are residual.
Only other's [0, other->len) is copied; its residual is not.
Returns str itself.
```

> jc_czyString jccstr_concat(jc_czyString a, jc_czyString b)
```text
Returns NULL when a or b is NULL, on length overflow, or on allocation failure.
The new instance contains a followed by b; a and b are unchanged.
New cap = a->len + b->len + 1; new len = a->len + b->len; a '\0' is written at the end.
Only a's and b's [0, len) are copied; their residual is not; the result is a clean new string.
It relies on a and b having accurate len; if either contains an embedded '\0' (corrupted by ptrAt), no truncation happens and len may exceed strlen.
The returned instance must be released with jccstr_delete.
```

### File I/O

> jc_czyString jccstr_readLine(FILE* file, bool skipRest)
```text
Reads one line from file and returns a new instance; the trailing '\n' or '\r' is never part of the content.
- file == NULL: returns NULL.
- The content is every byte from the current position up to '\n', up to a lone '\r', or up to EOF.
  '\r\n' is consumed as a single line ending; if the byte after '\r' is neither '\n' nor EOF, it is pushed back with ungetc.
- An empty line (a line ending encountered immediately) returns an instance with len == 0, not NULL.
- Hitting EOF before reading any byte returns NULL (EOF indicator); a read error (ferror) also returns NULL.
- The buffer starts at cap = 200 and doubles; on allocation failure or capacity overflow it returns what has been read so far:
  with skipRest == true the rest of the line is consumed up to the line ending or EOF; with skipRest == false the rest stays in the file.
Release the result with jccstr_delete; buffer is '\0'-terminated and len excludes the line ending.
```

> int jccstr_write(const jc_czyString str, FILE* file, bool newLine)
```text
Writes [0, len) to file; the terminating '\0' is not written.
- str == NULL or file == NULL: returns -1.
- With newLine == true, one more '\n' is written.
- Returns -1 when writing fails (fwrite wrote fewer bytes, or fputc fails); returns 0 on success.
```

### Comparison

> bool jccstr_equals(jc_czyString self, jc_czyString obj)
```text
Compares two instances.
- self == obj (same address, including two NULLs): true.
- Different addresses and one is NULL: false.
- Both non-NULL: false when len differs; otherwise memcmp(self->buffer, obj->buffer, len) == 0.
Byte-wise comparison, not locale-aware; two empty strings are equal.
```

> bool jccstr_equalsBytes(jc_czyString self, const char* const content, size_t length)
```text
Compares the instance with the first length bytes of content.
- Both self and content are NULL: true.
- Exactly one is NULL: false.
- Both non-NULL: false when self->len != length; otherwise memcmp(self->buffer, content, length) == 0.
No address comparison is used; content may point into self->buffer.
content must have at least length readable bytes; when length == 0, self->len == 0 returns true.
```

> bool jccstr_isEmpty(jc_czyString str)
```text
Reports whether the instance content is empty.
- str == NULL: true.
- str->len == 0: true.
- Otherwise: false.
Only len is considered; cap and the residual area after len are ignored, so an instance with len == 0 and a large cap still returns true.
```

> bool jccstr_isBlank(jc_czyString str)
```text
Reports whether [0, len) consists only of whitespace characters.
- str == NULL: true.
- len == 0: true.
- Otherwise every byte is tested with isspace (each byte is converted to unsigned char first);
  the first non-whitespace byte returns false; all whitespace returns true.
Only [0, len) is scanned; the residual area and the terminating '\0' are never treated as content.
The result depends on the current locale's isspace; under the default "C" locale the whitespace characters are space, \t, \n, \v, \f and \r.
```

> int jccstr_compare(jc_czyString str, jc_czyString obj)
```text
Compares the contents of two instances with strcmp semantics (both are '\0'-terminated).
- Both NULL: returns 0.
- Only str is NULL: returns -1; only obj is NULL: returns 1.
- Otherwise the result is normalized to -1 / 0 / 1.
Only the content is compared; the residual beyond len is ignored; two empty strings are equal.
If an embedded '\0' was written into the content via ptrAt, strcmp stops at that point.
```

> int jccstr_compareBytes(jc_czyString self, const char* content, size_t length)
```text
Compares the instance content with the first length bytes of content.
- Both NULL: returns 0; only self is NULL: returns -1; only content is NULL: returns 1.
- Otherwise memcmp over max(len, length) bytes, normalized to -1 / 0 / 1.
Calling contract (out-of-bounds is the caller's responsibility):
  - content must provide at least max(len, length) readable bytes;
  - length must not exceed the real capacity cap of self->buffer, otherwise the read goes out of bounds.
Normally the content is '\0'-terminated, so the shorter side differs from the other at its terminator and the result orders "the one that ends first is smaller";
if both sides have '\0' at the same position, the comparison continues into self's residual area and the result depends on that residual.
```

## Notes

1. The pointer returned by `view` becomes invalid after modification, growth or release; do not keep it and do not free it.
2. `toCharArray` returns heap memory that must be freed; the current implementation copies cap bytes (including residual), the (cap + 1)-th byte has no guaranteed content, and callers should use only `[0, len]`.
3. `ptrAt` performs no bounds check and returns a writable pointer; writing `'\0'` does not update `len`; writing into residual does not affect the string; out-of-bounds access is undefined behavior.
4. Every `content + length` interface requires at least `length` readable bytes in content. Even when an early `'\0'` exists, the implementation may still copy `length` bytes to preserve residual, so guaranteeing only `strlen + 1` bytes is not enough.
5. Do not let `content` point into `str->buffer`: growth may realloc and leave the source pointer dangling. `insertBytes` forbids this explicitly; the other content interfaces should follow the same rule.
6. `setContent` currently does not scan content for `'\0'`; it sets `len = length` directly, so content with an embedded `'\0'` breaks `len == strlen`.
7. `append` currently does not check `other == NULL`; passing NULL crashes.
8. `endAt(index > len)`, `removeAt(index > len)` and `insertAt(index > len)` use buffer semantics; the index must be less than `cap`, otherwise the behavior is undefined. `removeRange(from > len)` requires `from <= to <= cap`.
9. `reallocate(0)` depends on the realloc implementation and may free the buffer; do not use it.
10. `shrinkToFit` discards the residual in `(len, cap)`; `clone` preserves it.
11. All ranges are half-open `[from, to)` or `[from, from + length)`; `cap` includes the trailing `'\0'`.
12. On failure, modifying interfaces usually return the instance unchanged and provide no status code; to detect failure, compare the length/capacity before and after, or check for NULL.
13. `compareBytes` compares `max(len, length)` bytes: the caller must guarantee at least that many readable bytes in content, and `length` must not exceed the instance `cap`; out-of-bounds is the caller's responsibility.
