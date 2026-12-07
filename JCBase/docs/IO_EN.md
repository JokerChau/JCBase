# IO
## Other Languages md
### 简体中文
[IO.md 简中版](IO.md)
## Overview

The IO module performs **line-based** reads and writes between `FILE*` and String / MutableString. It does not own the file pointer and never opens or closes files; whatever `FILE*` the caller passes is what gets used.

Line semantics:

- A line ends with `'\n'`, and the result **does not include** the newline character
- A `'\r'` also ends the line and consumes a following `'\n'` (Windows CRLF); if the character after `'\r'` is not `'\n'`, it is pushed back with `ungetc`
- When EOF is reached before any character, the status is `EOF`, meaning there are no more lines
- When at least one character was read before EOF, it is treated as a normal line (the last line may lack a newline)
- An empty line is valid: length 0, normal status

## Status Codes

### JC_IOStatus

```c
typedef enum JC_IOStatus {
	JC_IO__NULL_FILE = -100,     // the passed FILE* is NULL
	JC_IO__SUCCESSFUL_OP = 1000, // operation succeeded
	JC_IO__WRITE_FAILED,         // write failed
} JC_IOStatus;
```

**Note**: read functions do **not** return `JC_IOStatus` on failure. Instead they store the `JC_String` / `JC_MutableString` status on the returned instance:

| Situation | String status | MutableString status |
| --- | --- | --- |
| A line was read (possibly empty) | `JC_STR__AVAILABLE` | `JC_MS__AVAILABLE` |
| Initial buffer allocation failed | `JC_STR__NULL_BUFFER` | `JC_MS__NULL_BUFFER` |
| Growth failed (read content kept) | `JC_STR__REALLOCATION_FAILED` | `JC_MS__REALLOCATION_FAILED` |
| An I/O error occurred while reading | `JC_STR__READ_ERROR` | `JC_MS__READ_ERROR` |
| EOF before any character | `JC_STR__EOF` | `JC_MS__EOF` |
| The file pointer is NULL | `JC_STR__INVALID_FILE_POINTER` | `JC_MS__INVALID_FILE_POINTER` |

## Interface Description

### jc_String jcio_readLineString(FILE* fp)
> This is a public library interface. It reads one line from fp and returns an immutable string instance.<br>
**Note: When fp is NULL, an instance with a NULL buffer and status JC_STR__INVALID_FILE_POINTER is returned, not NULL; only a failed allocation of the instance itself returns NULL; the returned instance must be released via jcstr_delete; after reading, the buffer is shrunk to the actual length + 1.**<br>
#### *Interface behavior:*<br>
1. When **fp** is **NULL**, an instance with status **JC_STR__INVALID_FILE_POINTER** is allocated and returned
2. Otherwise the internal `readLineCore` reads character by character
3. On success the buffer is `realloc`ed down to `len + 1`; if the shrink fails the original buffer is kept
4. A failed instance allocation frees the read buffer and returns **NULL**
5. Whenever the instance is non-NULL, the caller releases it
```C
#include "JC_IO.h"
#include "JC_String.h"

int main(void) {
	FILE* fp = tmpfile();
	if (!fp) return 1;

	fputs("hello\n", fp);
	rewind(fp);

	jc_String line = jcio_readLineString(fp);
	int fail = 0;
	if (!line || !jcstr_equalsWithCh(line, "hello")) fail = 1;

	jcstr_delete(line);
	fclose(fp);
	return fail;
}
```

### jc_MutableString jcio_readLineMutableString(FILE* fp)
> This is a public library interface. It reads one line from fp and returns a mutable string instance.<br>
**Note: When fp is NULL, an instance with a NULL buffer and status JC_MS__INVALID_FILE_POINTER is returned, not NULL; only a failed allocation of the instance itself returns NULL; the returned instance must be released via jcms_delete; the buffer is not shrunk and keeps the capacity from reading.**<br>
#### *Interface behavior:*<br>
1. When **fp** is **NULL**, an instance with status **JC_MS__INVALID_FILE_POINTER** is allocated and returned
2. Otherwise the internal `readLineCore` runs, then every `JC_STR__*` status is mapped to `JC_MS__*`
3. The buffer is handed directly to the instance without shrinking; `cap` is the actual allocated size
4. A failed instance allocation frees the read buffer and returns **NULL**
```C
#include "JC_IO.h"
#include "JC_MutableString.h"

int main(void) {
	FILE* fp = tmpfile();
	if (!fp) return 1;

	fputs("hello\n", fp);
	rewind(fp);

	jc_MutableString line = jcio_readLineMutableString(fp);
	int fail = 0;
	if (!line || !jcms_equalsWithCh(line, "hello")) fail = 1;

	jcms_delete(line);
	fclose(fp);
	return fail;
}
```

### int jcio_writeLineString(FILE* fp, jc_String str)
> This is a public library interface. It writes the content of str and a newline to fp.<br>
**Note: A NULL fp returns JC_IO__NULL_FILE; a NULL str returns JC_STR__NULL; a NULL str buffer returns JC_STR__NULL_BUFFER; a failed content or newline write returns JC_IO__WRITE_FAILED; success returns JC_IO__SUCCESSFUL_OP.**<br>
#### *Interface behavior:*<br>
1. **fp**, **str**, and **str->buffer** are checked in order
2. A zero length skips the content write but still writes the newline
3. The content is written with a single `fwrite`; the length must match exactly, otherwise **JC_IO__WRITE_FAILED**
4. The newline is written with `fputc`; failure returns **JC_IO__WRITE_FAILED**
5. No `fflush` is performed automatically; the caller decides
```C
#include "JC_IO.h"
#include "JC_String.h"

int main(void) {
	FILE* fp = tmpfile();
	if (!fp) return 1;

	jc_String str = jcstr_newFrom("hello");
	int fail = 0;
	if (jcio_writeLineString(fp, str) != JC_IO__SUCCESSFUL_OP) fail = 1;

	jcstr_delete(str);
	fclose(fp);
	return fail;
}
```

### int jcio_writeLineMutableString(FILE* fp, jc_MutableString ms)
> This is a public library interface. It writes the content of ms and a newline to fp.<br>
**Note: A NULL fp returns JC_IO__NULL_FILE; a NULL ms returns JC_MS__NULL; a NULL ms buffer returns JC_MS__NULL_BUFFER; a failed content or newline write returns JC_IO__WRITE_FAILED; success returns JC_IO__SUCCESSFUL_OP.**<br>
#### *Interface behavior:*<br>
1. **fp**, **ms**, and **ms->buffer** are checked in order
2. A zero length skips the content write but still writes the newline
3. The content is written with a single `fwrite`; the length must match exactly, otherwise **JC_IO__WRITE_FAILED**
4. The newline is written with `fputc`; failure returns **JC_IO__WRITE_FAILED**
5. No `fflush` is performed automatically
```C
#include "JC_IO.h"
#include "JC_MutableString.h"

int main(void) {
	FILE* fp = tmpfile();
	if (!fp) return 1;

	jc_MutableString ms = jcms_newFrom("hello");
	int fail = 0;
	if (jcio_writeLineMutableString(fp, ms) != JC_IO__SUCCESSFUL_OP) fail = 1;

	jcms_delete(ms);
	fclose(fp);
	return fail;
}
```
