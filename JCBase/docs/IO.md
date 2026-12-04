# IO
## 其他语言md
### English
[IO.md English version](IO_EN.md)
## 概述

IO 模块负责在 `FILE*` 和 String / MutableString 之间做**按行**的读写。它不拥有文件指针，也不负责打开和关闭文件，调用方传什么 `FILE*` 就用什么。

行语义：

- 以 `'\n'` 结束，读出的结果**不包含**换行符
- 遇到 `'\r'` 也视为行结束，并会吞掉紧随其后的 `'\n'`（兼容 Windows 的 CRLF）；若 `'\r'` 后面不是 `'\n'`，那个字符会被 `ungetc` 放回
- 读到 EOF 前没有任何字符时，返回状态 `EOF`，表示没有更多行
- 读到 EOF 前已有字符时，按正常行处理（最后一行可以没有换行符）
- 空行是合法的，长度为 0、状态正常

## 状态码

### JC_IOStatus

```c
typedef enum JC_IOStatus {
	JC_IO__NULL_FILE = -100,   // 传入的 FILE* 为 NULL
	JC_IO__SUCCESSFUL_OP = 1000, // 操作成功
	JC_IO__WRITE_FAILED,       // 写入失败
} JC_IOStatus;
```

**注意**：读函数在失败时**不会**返回 `JC_IOStatus`，而是把 `JC_String` / `JC_MutableString` 自己的状态码写在实例上：

| 情况 | String 状态 | MutableString 状态 |
| --- | --- | --- |
| 正常读到一行（可能是空行） | `JC_STR__AVAILABLE` | `JC_MS__AVAILABLE` |
| 初始缓冲区分配失败 | `JC_STR__NULL_BUFFER` | `JC_MS__NULL_BUFFER` |
| 扩容失败（已读内容保留） | `JC_STR__REALLOCATION_FAILED` | `JC_MS__REALLOCATION_FAILED` |
| 读取时发生 I/O 错误 | `JC_STR__READ_ERROR` | `JC_MS__READ_ERROR` |
| EOF 前没有任何字符 | `JC_STR__EOF` | `JC_MS__EOF` |
| 文件指针为 NULL | `JC_STR__INVALID_FILE_POINTER` | `JC_MS__INVALID_FILE_POINTER` |

## 接口使用方式

### jc_String jcio_readLineString(FILE* fp)
> 此为库对外接口，从 fp 读取一行并返回不可变字符串实例<br>
**注意：fp 为 NULL 时返回一个 buffer 为 NULL、状态为 JC_STR__INVALID_FILE_POINTER 的实例，不是 NULL；实例本体分配失败才返回 NULL；返回的实例需通过 jcstr_delete 释放；读完后会把缓冲区收缩到实际长度 + 1**<br>
#### *接口行为：*<br>
1. **fp** 为 **NULL** 时分配一个状态为 **JC_STR__INVALID_FILE_POINTER** 的实例并返回
2. 否则调用内部 `readLineCore` 逐字符读取
3. 读取成功时会把缓冲区 `realloc` 收缩到 `len + 1`，收缩失败则保留原缓冲区
4. 分配实例失败时释放已读缓冲区并返回 **NULL**
5. 无论成功失败，只要实例非 NULL，就由调用方负责释放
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
> 此为库对外接口，从 fp 读取一行并返回可变字符串实例<br>
**注意：fp 为 NULL 时返回一个 buffer 为 NULL、状态为 JC_MS__INVALID_FILE_POINTER 的实例，不是 NULL；实例本体分配失败才返回 NULL；返回的实例需通过 jcms_delete 释放；缓冲区不会收缩，容量保持读取时的实际大小**<br>
#### *接口行为：*<br>
1. **fp** 为 **NULL** 时分配一个状态为 **JC_MS__INVALID_FILE_POINTER** 的实例并返回
2. 否则调用内部 `readLineCore`，再把 `JC_STR__*` 状态逐个映射为 `JC_MS__*`
3. 缓冲区直接交给实例，不收缩，`cap` 为实际分配大小
4. 分配实例失败时释放已读缓冲区并返回 **NULL**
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
> 此为库对外接口，把 str 的内容和换行符写入 fp<br>
**注意：fp 为 NULL 返回 JC_IO__NULL_FILE；str 为 NULL 返回 JC_STR__NULL；str 缓冲区为 NULL 返回 JC_STR__NULL_BUFFER；写入内容或换行符失败返回 JC_IO__WRITE_FAILED；成功返回 JC_IO__SUCCESSFUL_OP**<br>
#### *接口行为：*<br>
1. 依次检查 **fp**、**str**、**str->buffer**
2. 长度为 0 时跳过内容写入，但仍然要写换行符
3. 内容用 `fwrite` 一次写出，长度必须完全匹配，否则返回 **JC_IO__WRITE_FAILED**
4. 换行符用 `fputc` 写出，失败返回 **JC_IO__WRITE_FAILED**
5. 写入后不会自动 `fflush`，需要时由调用方处理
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
> 此为库对外接口，把 ms 的内容和换行符写入 fp<br>
**注意：fp 为 NULL 返回 JC_IO__NULL_FILE；ms 为 NULL 返回 JC_MS__NULL；ms 缓冲区为 NULL 返回 JC_MS__NULL_BUFFER；写入内容或换行符失败返回 JC_IO__WRITE_FAILED；成功返回 JC_IO__SUCCESSFUL_OP**<br>
#### *接口行为：*<br>
1. 依次检查 **fp**、**ms**、**ms->buffer**
2. 长度为 0 时跳过内容写入，但仍然要写换行符
3. 内容用 `fwrite` 一次写出，长度必须完全匹配，否则返回 **JC_IO__WRITE_FAILED**
4. 换行符用 `fputc` 写出，失败返回 **JC_IO__WRITE_FAILED**
5. 写入后不会自动 `fflush`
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
