# MutableString
## 其他语言md
### English
[MutableString.md English version](MutableString_EN.md)
## 接口使用方式

### jc_MutableString jcms_new(void)
> 此为库对外接口，创建一个内容为空的可变字符串实例<br>
**注意：内部缓冲区初始容量为 `INITIAL_MS_SIZE + 1`；若缓冲区分配失败，返回的实例状态为 JC_MS__NULL_BUFFER 且 buffer 为 NULL；若连实例本身分配失败则返回 NULL；返回的实例需通过 jcms_delete 释放**<br>
#### *接口行为：*<br>
1. 用 `calloc` 分配 `INITIAL_MS_SIZE + 1` 字节并清零
2. 成功时状态为 **JC_MS__AVAILABLE**，`len` 为 **0**，`cap` 为 `INITIAL_MS_SIZE + 1`
3. 缓冲区分配失败时返回一个 **buffer 为 NULL**、状态为 **JC_MS__NULL_BUFFER** 的实例
4. 实例本体的分配失败才返回 **NULL**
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
> 此为库对外接口，从 C 字符串内容创建一个可变字符串实例<br>
**注意：content 为 NULL 时返回一个 buffer 为 NULL、状态为 JC_MS__NULL_BUFFER 的实例；缓冲区分配失败同样返回该状态的实例；返回的实例需通过 jcms_delete 释放**<br>
#### *接口行为：*<br>
1. **content** 为 **NULL** 时直接返回 **buffer 为 NULL** 的 **JC_MS__NULL_BUFFER** 实例
2. 否则把内容**复制**进一块新缓冲区，容量取 `max(len, INITIAL_MS_SIZE) + 1`
3. 成功时状态为 **JC_MS__AVAILABLE**
4. 缓冲区分配失败时返回 **JC_MS__NULL_BUFFER** 实例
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
> 此为库对外接口，无返回值，释放传入的可变字符串实例及其内部缓冲区<br>
**注意：传入 NULL 不会崩溃；但不要传入强转为 “jc_MutableString” 的非 jc_MutableString 变量**<br>
#### *接口行为：*<br>
1. **ms** 为 **NULL** 时直接返回
2. 先释放内部 `buffer`（可能为 NULL），再释放实例本身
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
> 此为库对外接口，返回 int 类型的状态码<br>
**注意：当 ms 为 NULL 时返回 JC_MS__NULL；否则返回实例当前状态**<br>
#### *接口行为：*<br>
1. 返回实例携带的状态码
2. 传入 **NULL** 返回 **JC_MS__NULL**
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
> 此为库对外接口，返回 size_t 类型的字符串长度（不含结尾 '\0'）<br>
**注意：当 ms 为 NULL 时返回 0；长度是随内容实时维护的字段，不依赖 strlen**<br>
#### *接口行为：*<br>
1. **ms** 为 **NULL** 返回 **0**
2. 否则返回实例记录的 `len`
3. 修改内容的接口都会同步更新 `len`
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
> 此为库对外接口，返回实例内部缓冲区的只读视图<br>
**注意：返回值指向实例内部，不是副本；调用者不能 free、不能改内容；任何修改实例的操作都可能让该指针失效**<br>
#### *接口行为：*<br>
1. **ms** 为 **NULL** 返回 **NULL**
2. 否则返回 `ms->buffer`，可能为 **NULL**（如缓冲区分配失败的实例）
3. 返回的指针在实例扩容、`setContent`、`append` 等操作后可能失效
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
> 此为库对外接口，返回 int 类型的状态码，把实例内容替换为 content<br>
**注意：content 为 NULL 时表示清空内容（buffer 保留、不释放）；content 不能指向实例自身的 buffer，否则扩容后指针会悬空；实例状态不是 JC_MS__AVAILABLE 时直接返回该状态**<br>
#### *接口行为：*<br>
1. **ms** 为 **NULL** 返回 **JC_MS__NULL**
2. 实例状态不是 **JC_MS__AVAILABLE** 时返回该状态
3. **content** 为 **NULL** 时把 `buffer[0]` 置为 `'\0'`、`len` 置为 **0**，缓冲区不释放
4. 否则按需 `realloc` 扩容到 `ceilAlignInitSize(len + 1)`，再 `memmove` 覆盖内容
5. 扩容失败返回 **JC_MS__REALLOCATION_FAILED**，原内容不受影响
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
> 此为库对外接口，返回 int 类型的状态码，把下标 index 处的字符改为 ch<br>
**注意：index 从 0 开始；ch 不能为 '\0'（会返回 JC_MS__INVALID_CHARACTER_FOR_CHANGE）；实例状态不是 JC_MS__AVAILABLE 时直接返回该状态**<br>
#### *接口行为：*<br>
1. 检查顺序：**ms** → **buffer** → **status** → **index** → **ch**
2. `index >= len` 返回 **JC_MS__INDEX_OUT_OF_BOUNDS**
3. `ch == '\0'` 返回 **JC_MS__INVALID_CHARACTER_FOR_CHANGE**
4. 成功时直接改写缓冲区对应字节，不改变长度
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
> 此为库对外接口，返回 int 类型状态码对应的可读字符串描述<br>
**注意：返回的是静态字符串，调用者无需也不应释放；未知状态返回 "Unknown status"**<br>
#### *接口行为：*<br>
1. 把 `JC_MutableStringStatus` 的每个枚举值翻译成英文描述
2. 不在枚举范围内的值返回 **"Unknown status"**
3. 返回的指针始终非 NULL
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
> 此为库对外接口，返回 int 类型的状态码，把 src 的内容追加到 ms 末尾（原地修改）<br>
**注意：ms 为 NULL 返回 JC_MS__NULL；ms 缓冲区为 NULL 返回 JC_MS__NULL_BUFFER；src 为 NULL 返回 JC_MS__NULL_FOLLOWER；src 缓冲区为 NULL 返回 JC_MS__NULL_FOLLOWER_BUFFER；src 长度为 0 时直接成功；ms 长度为 0 时退化为 jcms_setContent；追加后长度超过 SIZE_MAX 返回 JC_MS__LENGTH_OUT_OF_BOUNDS；扩容失败返回 JC_MS__REALLOCATION_FAILED**<br>
#### *接口行为：*<br>
1. 检查顺序：**ms** → **ms->buffer** → **src** → **src->buffer**
2. **src->len == 0** 时不做任何事，返回成功
3. **ms->len == 0** 时直接调用 **jcms_setContent**
4. 否则走扩容逻辑：按源长度选择 1.25 倍、2 倍或对齐到 `INITIAL_MS_SIZE` 的整数倍
5. 追加不改变 **src**，只修改 **ms**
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
> 此为库对外接口，返回 int 类型的状态码，把 C 字符串 ch 追加到 ms 末尾（原地修改）<br>
**注意：ms 为 NULL 返回 JC_MS__NULL；ms 缓冲区为 NULL 返回 JC_MS__NULL_BUFFER；ch 为 NULL 返回 JC_MS__NULL_FOLLOWER；ch 指向 ms 自身缓冲区内部时返回 JC_MS__INVALID_SOURCE；ch 为空串时直接成功；ms 长度为 0 时退化为 jcms_setContent；长度溢出返回 JC_MS__LENGTH_OUT_OF_BOUNDS；扩容失败返回 JC_MS__REALLOCATION_FAILED**<br>
#### *接口行为：*<br>
1. 检查顺序：**ms** → **ms->buffer** → **ch** → **ch 是否落在 ms 的 buffer 区间内**
2. **ch** 指向 `[buffer, buffer + len]` 区间内时返回 **JC_MS__INVALID_SOURCE**，避免 realloc 后野指针
3. 其余同 **jcms_appendWithInst**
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
> 此为库对外接口，返回 int 类型的状态码，原地反转实例内容<br>
**注意：ms 为 NULL、缓冲区为 NULL 或内容为空串时直接返回 JC_MS__SUCCESSFUL_OP，不做任何事**<br>
#### *接口行为：*<br>
1. 空实例或空串视为“无需反转”，返回成功
2. 否则从两端向中间逐字符交换
3. 不改变长度，不重新分配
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
> 此为库对外接口，返回 int 类型的状态码，按分隔符 delimiter 把 ms 分割成若干可变字符串实例<br>
**注意：outArray 与 count 必须非 NULL；removeEmptyEntries 为 true 时丢弃空子串；调用者负责释放 outArray 中每个实例（jcms_delete）以及 outArray 本身（free）；数组自身分配失败返回 JC_MS__ALLOCATION_FAILED；有元素构造失败时返回 JC_MS__PARTIAL_SPLIT，对应位置可能是 NULL 或状态异常的实例；全部被过滤时返回 JC_MS__SUCCESSFUL_OP 且 *outArray 为 NULL、*count 为 0**<br>
#### *接口行为：*<br>
1. 先检查 **outArray** 再检查 **count**，分别返回 **JC_MS__NULL_ARRAY** / **JC_MS__NULL_COUNT**
2. 两个出参有效时先置 `*outArray = NULL`、`*count = 0`
3. **ms** 为 **NULL** 返回 **JC_MS__NULL**，缓冲区为 **NULL** 返回 **JC_MS__NULL_BUFFER**
4. 第一遍用 `memchr` 统计段数，空段是否计入由 **removeEmptyEntries** 决定
5. 第二遍为每段调用内部的 `pkgMS` 生成**新实例**
6. 任一段生成失败时该位置为 **NULL** 或状态非 **AVAILABLE** 的实例，整体返回 **JC_MS__PARTIAL_SPLIT**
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
> 此为库对外接口，返回 int 类型的状态码，原地去除首尾空白字符<br>
**注意：ms 为 NULL、缓冲区为 NULL 或内容为空串时直接返回 JC_MS__SUCCESSFUL_OP；空白判定受 mode 控制；全空白时内容被清空且长度置 0**<br>
#### *接口行为：*<br>
1. 空实例和空串直接返回成功，不做任何事
2. 先跳过前导空白；若整串都是空白，把首字节置 `'\0'`、`len` 置 **0**
3. 再跳过尾部空白
4. 需要时用 `memmove` 把有效段搬到开头，补 `'\0'`，更新 `len`
5. 不需要移动时（`start == 0` 且长度不变）直接返回成功
6. 全程不重新分配缓冲区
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
> 此为库对外接口，返回 int 类型的状态码，原地去除首部空白字符<br>
**注意：只裁剪首部，尾部空白保留；ms 为 NULL、缓冲区为 NULL 或内容为空串时直接返回 JC_MS__SUCCESSFUL_OP；全空白时内容被清空**<br>
#### *接口行为：*<br>
1. 空实例和空串直接返回成功
2. 跳过前导空白；若全部是空白，清空内容并返回
3. 否则把剩余部分 `memmove` 到开头，补 `'\0'`，更新 `len`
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
> 此为库对外接口，返回 int 类型的状态码，原地去除尾部空白字符<br>
**注意：只裁剪尾部，首部空白保留；ms 为 NULL、缓冲区为 NULL 或内容为空串时直接返回 JC_MS__SUCCESSFUL_OP**<br>
#### *接口行为：*<br>
1. 空实例和空串直接返回成功
2. 从末尾向前找第一个非空白字符
3. 若长度没变直接返回成功；否则在跳过空白的位置补 `'\0'` 并更新 `len`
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
> 此为库对外接口，返回一个内容相同的新可变字符串实例，原实例不变<br>
**注意：ms 为 NULL 时返回 NULL；ms 的 buffer 为 NULL 时，返回一个 JC_MS__NULL_BUFFER 的实例；返回的实例需通过 jcms_delete 释放**<br>
#### *接口行为：*<br>
1. **ms** 为 **NULL** 返回 **NULL**
2. 否则调用 **jcms_newFrom(ms->buffer)**，所以缓冲区为 NULL 的实例会得到一个 **NULL_BUFFER** 实例
3. 返回的是深拷贝，修改副本不影响原实例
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
> 此为库对外接口，返回 int 类型的状态码，取下标 index 处的字符写入 result<br>
**注意：index 从 0 开始；result 为 NULL 返回 JC_MS__NULL_CHAR；ms 为 NULL 返回 JC_MS__NULL；缓冲区为 NULL 返回 JC_MS__NULL_BUFFER；index 越界返回 JC_MS__INDEX_OUT_OF_BOUNDS**<br>
#### *接口行为：*<br>
1. 检查顺序：**result** → **ms** → **buffer** → **index**
2. 成功时把字符写入 `*result`
3. 失败时不修改 `*result`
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
> 此为库对外接口，返回 int 类型的状态码，从前往后查找字符 ch 首次出现的位置<br>
**注意：result 为 NULL 返回 JC_MS__NULL_RESULT；未找到返回 JC_MS__WITHOUT_CHAR 且不修改 *result；找到时写入 0 基下标**<br>
#### *接口行为：*<br>
1. 检查顺序：**result** → **ms** → **buffer**
2. 用 `strchr` 定位
3. 未找到时 `*result` 保持不变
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
> 此为库对外接口，返回 int 类型的状态码，从后往前查找字符 ch 首次出现的位置<br>
**注意：result 为 NULL 返回 JC_MS__NULL_RESULT；未找到返回 JC_MS__WITHOUT_CHAR 且不修改 *result**<br>
#### *接口行为：*<br>
1. 检查顺序：**result** → **ms** → **buffer**
2. 从 `len - 1` 向前逐字节比较
3. 未找到时 `*result` 保持不变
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
> 此为库对外接口，返回 int 类型的状态码，从前往后查找子串实例 sub 首次出现的位置<br>
**注意：result 为 NULL 返回 JC_MS__NULL_RESULT；ms 或 sub 为 NULL 返回 JC_MS__NULL；任一缓冲区为 NULL 返回 JC_MS__NULL_BUFFER；sub 为空串时 *result 被置为 ms 的长度并返回成功；未找到返回 JC_MS__WITHOUT_CHAR**<br>
#### *接口行为：*<br>
1. 空子串视为“出现在末尾”，`*result` 等于 **ms->len**
2. 否则用 `strstr` 定位，`*result` 为下标差
3. 未找到时不修改 `*result`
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
> 此为库对外接口，返回 int 类型的状态码，从前往后查找 C 字符串 ch 首次出现的位置<br>
**注意：result 为 NULL 返回 JC_MS__NULL_RESULT；ms 为 NULL 返回 JC_MS__NULL；缓冲区或 ch 为 NULL 返回 JC_MS__NULL_BUFFER；ch 为空串时 *result 被置为 ms 的长度并返回成功；未找到返回 JC_MS__WITHOUT_CHAR**<br>
#### *接口行为：*<br>
1. 空串目标视为“出现在末尾”
2. 否则用 `strstr` 定位
3. 未找到时不修改 `*result`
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
> 此为库对外接口，返回一个从 start 开始、长度为 length 的新可变字符串实例<br>
**注意：ms 为 NULL 返回 NULL；缓冲区为 NULL 返回 JC_MS__NULL_BUFFER 实例；空串或 length 为 0 时返回空串实例且不检查 start；start 越界时返回状态为 JC_MS__INVALID_START 的空串实例；length 超过剩余长度时自动截断；返回的实例需通过 jcms_delete 释放**<br>
#### *接口行为：*<br>
1. **ms** 为 **NULL** 返回 **NULL**
2. 缓冲区为 **NULL** 返回 **NULL_BUFFER** 实例
3. `len == 0` 或 `length == 0` 时**先**返回空串实例，此时**不检查 `start`**
4. `start >= len` 时返回空串实例并把状态改成 **JC_MS__INVALID_START**
5. `length` 超过 `len - start` 时截断
6. 区间为 `[start, start + length)`，左闭右开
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
> 此为库对外接口，返回一个以 end 为末位、向前长度为 length 的新可变字符串实例<br>
**注意：ms 为 NULL 返回 NULL；缓冲区为 NULL 返回 JC_MS__NULL_BUFFER 实例；空串或 length 为 0 时返回空串实例且不检查 end；end 越界时返回状态为 JC_MS__INVALID_END 的空串实例；length 超过 end+1 时截断到开头；返回的实例需通过 jcms_delete 释放**<br>
#### *接口行为：*<br>
1. **end** 是**闭区间右端**，即最后一个字符的下标
2. `end >= len` 时返回空串实例并把状态改成 **JC_MS__INVALID_END**
3. `length` 超过 `end + 1` 时截断到开头
4. 区间为 `[end - length + 1, end]`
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
> 此为库对外接口，返回一个取区间 [start, end) 的新可变字符串实例<br>
**注意：ms 为 NULL 返回 NULL；缓冲区为 NULL 返回 JC_MS__NULL_BUFFER 实例；空串或 start == end 时返回空串实例且不检查越界；start > end 返回状态为 JC_MS__INVALID_INDEX 的空串实例；越界返回状态为 JC_MS__INDEX_OUT_OF_BOUNDS 的空串实例；返回的实例需通过 jcms_delete 释放**<br>
#### *接口行为：*<br>
1. 区间左闭右开 `[start, end)`
2. `start > end` 返回 **JC_MS__INVALID_INDEX**
3. `start >= len` 或 `end > len` 返回 **JC_MS__INDEX_OUT_OF_BOUNDS**
4. `start == end` 返回空串实例
5. 注意这里的状态码是 **INVALID_INDEX**，而 String 模块用的是 **INVALID_IDX**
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
> 此为库对外接口，返回一个从 C 字符串 ch 的 start 开始、长度为 length 的新可变字符串实例<br>
**注意：ch 为 NULL 时返回 JC_MS__NULL_BUFFER 实例；空串或 length 为 0 时返回空串实例且不检查 start；start 越界返回状态为 JC_MS__INVALID_START 的空串实例；返回的实例需通过 jcms_delete 释放**<br>
#### *接口行为：*<br>
1. 语义同 **jcms_subInLengthFrontWithInst**，输入换成 C 字符串
2. 长度用 `strlen(ch)` 现算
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
> 此为库对外接口，返回一个取 C 字符串 ch 以 end 为末位、向前长度为 length 的新可变字符串实例<br>
**注意：ch 为 NULL 时返回 JC_MS__NULL_BUFFER 实例；空串或 length 为 0 时返回空串实例且不检查 end；end 越界返回状态为 JC_MS__INVALID_END 的空串实例；返回的实例需通过 jcms_delete 释放**<br>
#### *接口行为：*<br>
1. 语义同 **jcms_subInLengthBackWithInst**，输入换成 C 字符串
2. `end` 为闭区间右端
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
> 此为库对外接口，返回一个取 C 字符串 ch 区间 [start, end) 的新可变字符串实例<br>
**注意：ch 为 NULL 时返回 JC_MS__NULL_BUFFER 实例；空串或 start == end 时返回空串实例；start > end 返回状态为 JC_MS__INVALID_INDEX 的空串实例；越界返回状态为 JC_MS__INDEX_OUT_OF_BOUNDS 的空串实例；返回的实例需通过 jcms_delete 释放**<br>
#### *接口行为：*<br>
1. 语义同 **jcms_subInRangeWithInst**，输入换成 C 字符串
2. 区间左闭右开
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
> 此为库对外接口，返回 int 类型的状态码，把 ms 中 target 第一次出现原地替换为 replacement 的内容<br>
**注意：ms 为 NULL 返回 JC_MS__NULL；实例状态不是 JC_MS__AVAILABLE 返回该状态；target 为 NULL 返回 JC_MS__NULL_TARGET；replacement 为 NULL 或缓冲区为 NULL 返回 JC_MS__INVALID_REPLACEMENT；replacement 指向 ms 自身缓冲区内部时返回 JC_MS__INVALID_REPLACEMENT；未匹配到 target 返回 JC_MS__NO_TARGET_MATCHED；扩容失败返回 JC_MS__REALLOCATION_FAILED**<br>
#### *接口行为：*<br>
1. 先做参数检查，再做“replacement 是否落在 ms 缓冲区内部”的检查
2. 空内容 + 空 target：整体设置为 **replacement**
3. 空内容 + 非空 target：返回 **JC_MS__NO_TARGET_MATCHED**
4. 非空内容 + 空 target：等价于在末尾追加 **replacement**
5. 找到匹配且替换长度相等时直接 `memmove` 覆盖，不扩容
6. 长度不等时按需 `realloc`，先移动后缀（含 `'\0'`）再写入替换内容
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
> 此为库对外接口，返回 int 类型的状态码，把 ms 中 target 第一次出现原地替换为 C 字符串 replacement<br>
**注意：ms 为 NULL 返回 JC_MS__NULL；实例状态不是 JC_MS__AVAILABLE 返回该状态；target 为 NULL 返回 JC_MS__NULL_TARGET；replacement 为 NULL 返回 JC_MS__INVALID_REPLACEMENT；replacement 指向 ms 自身缓冲区内部时返回 JC_MS__INVALID_REPLACEMENT；未匹配返回 JC_MS__NO_TARGET_MATCHED**<br>
#### *接口行为：*<br>
1. 语义同 **jcms_replaceFirstWithInst**，替换内容换成 C 字符串
2. 其余边界一致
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
> 此为库对外接口，返回 int 类型的状态码，把 ms 中 target 的所有出现原地替换为 replacement 的内容<br>
**注意：ms 为 NULL 返回 JC_MS__NULL；实例状态不是 JC_MS__AVAILABLE 返回该状态；target 为 NULL 返回 JC_MS__NULL_TARGET；replacement 为 NULL 或缓冲区为 NULL 返回 JC_MS__INVALID_REPLACEMENT；replacement 指向 ms 自身缓冲区内部时返回 JC_MS__INVALID_REPLACEMENT；未匹配返回 JC_MS__NO_TARGET_MATCHED；位置数组分配/扩容失败分别返回 JC_MS__ALLOCATION_FAILED / JC_MS__REALLOCATION_FAILED**<br>
#### *接口行为：*<br>
1. 空内容 + 空 target：整体设置为 **replacement**
2. 空内容 + 非空 target：返回 **JC_MS__NO_TARGET_MATCHED**
3. 非空内容 + 空 target：等价于在末尾追加 **replacement**
4. 第一遍扫描所有**不重叠**匹配位置，存在动态数组里
5. 一次性算好最终长度并扩容
6. 第二遍**从后往前**替换，避免前面的替换影响后面的位置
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
> 此为库对外接口，返回 int 类型的状态码，把 ms 中 target 的所有出现原地替换为 C 字符串 replacement<br>
**注意：ms 为 NULL 返回 JC_MS__NULL；实例状态不是 JC_MS__AVAILABLE 返回该状态；target 为 NULL 返回 JC_MS__NULL_TARGET；replacement 为 NULL 返回 JC_MS__INVALID_REPLACEMENT；replacement 指向 ms 自身缓冲区内部时返回 JC_MS__INVALID_REPLACEMENT；未匹配返回 JC_MS__NO_TARGET_MATCHED**<br>
#### *接口行为：*<br>
1. 语义同 **jcms_replaceAllWithInst**，替换内容换成 C 字符串
2. 替换所有不重叠的出现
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
> 此为库对外接口，返回 bool 类型结果，判断 ms 是否以 C 字符串 prefix 开头<br>
**注意：ms 为 NULL 或缓冲区为 NULL 时返回 false；prefix 为 NULL 时返回 false；prefix 为空串时返回 true；prefix 比 ms 长时返回 false**<br>
#### *接口行为：*<br>
1. 空实例、空缓冲区、**NULL** 前缀都返回 **false**
2. 空前缀对任何有效实例返回 **true**
3. 长度不足时返回 **false**
4. 否则用 `strncmp` 比较前缀长度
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
> 此为库对外接口，返回 bool 类型结果，判断 ms 是否以子串实例 prefix 开头<br>
**注意：prefix 为 NULL 时返回 false；prefix 缓冲区为 NULL 时转发给 jcms_startWithCh，同样返回 false**<br>
#### *接口行为：*<br>
1. **prefix** 为 **NULL** 直接返回 **false**
2. 否则把 `prefix->buffer` 转交给 **jcms_startWithCh**
3. 因此 prefix 缓冲区无效时结果是 **false**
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
> 此为库对外接口，返回 bool 类型结果，判断 ms 是否以 C 字符串 suffix 结尾<br>
**注意：ms 为 NULL 或缓冲区为 NULL 时返回 false；suffix 为 NULL 时返回 false；suffix 为空串时返回 true；suffix 比 ms 长时返回 false**<br>
#### *接口行为：*<br>
1. 空实例、空缓冲区、**NULL** 后缀都返回 **false**
2. 空后缀对任何有效实例返回 **true**
3. 长度不足时返回 **false**
4. 否则用 `strncmp` 比较末尾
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
> 此为库对外接口，返回 bool 类型结果，判断 ms 是否以子串实例 suffix 结尾<br>
**注意：suffix 为 NULL 时返回 false；suffix 缓冲区为 NULL 时转发给 jcms_endWithCh，同样返回 false**<br>
#### *接口行为：*<br>
1. **suffix** 为 **NULL** 直接返回 **false**
2. 否则把 `suffix->buffer` 转交给 **jcms_endWithCh**
3. 因此 suffix 缓冲区无效时结果是 **false**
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
> 此为库对外接口，返回 bool 类型结果，判断实例是否为空串<br>
**注意：ms 为 NULL、缓冲区为 NULL、或内容为空串时均返回 true**<br>
#### *接口行为：*<br>
1. 三种“空”的形态都返回 **true**
2. 只有内容非空时返回 **false**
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
> 此为库对外接口，返回 bool 类型结果，判断实例是否为空串或仅由空白字符组成<br>
**注意：空白判定受 mode 控制；ms 为 NULL 或缓冲区为 NULL 时返回 true**<br>
#### *接口行为：*<br>
1. 先用 **jcms_isEmpty** 判空，空则返回 **true**
2. 再逐字符用 `isSpaceInternal` 判断
3. 出现一个非空白字符即返回 **false**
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
> 此为库对外接口，返回 bool 类型结果，判断两个可变字符串实例内容是否相等<br>
**注意：两个参数均为 NULL 返回 true；仅一个为 NULL 返回 false；两个缓冲区均为 NULL 返回 true；仅一个缓冲区为 NULL 返回 false；两个长度均为 0 返回 true；仅一个长度为 0 返回 false；其余按 strcmp 判断**<br>
#### *接口行为：*<br>
1. 先处理指针层面的 **NULL**
2. 再处理缓冲区层面的 **NULL**
3. 再处理长度为 **0** 的情况
4. 最后按 `strcmp` 比较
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
> 此为库对外接口，返回 bool 类型结果，判断两个实例是否在忽略大小写后相等<br>
**注意：mode 语义同 jcms_isBlank；NULL/缓冲区/长度为 0 的判定同 jcms_equalsWithInst；长度不同直接返回 false**<br>
#### *接口行为：*<br>
1. 前置判定与 **jcms_equalsWithInst** 一致
2. 长度不同直接 **false**
3. 逐字符转小写后比较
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
> 此为库对外接口，返回 bool 类型结果，判断实例内容与 C 字符串 obj 是否相等<br>
**注意：ms 为 NULL 返回 false；缓冲区与 obj 同时为 NULL 返回 true；仅一方为 NULL 返回 false；两者均为空串返回 true；仅一方为空串返回 false；否则按 strcmp 判断**<br>
#### *接口行为：*<br>
1. **ms** 为 **NULL** 直接 **false**
2. 缓冲区与 **obj** 同时为 **NULL** 返回 **true**
3. 其余按 `strcmp` 比较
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
> 此为库对外接口，返回 bool 类型结果，判断实例内容与 C 字符串 obj 是否在忽略大小写后相等<br>
**注意：mode 语义同 jcms_isBlank；NULL/缓冲区/空串的判定同 jcms_equalsWithCh；长度不同直接返回 false**<br>
#### *接口行为：*<br>
1. 前置判定与 **jcms_equalsWithCh** 一致
2. 先比较 `len` 与 `strlen(obj)`
3. 逐字符转小写后比较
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
> 此为库对外接口，返回 bool 类型结果，判断 ms 是否包含子串 obj<br>
**注意：两个参数均为 NULL 返回 true；仅一个为 NULL 返回 false；两个缓冲区均为 NULL 返回 true；仅一个缓冲区为 NULL 返回 false；其余交给 strstr**<br>
#### *接口行为：*<br>
1. 空子串视为任何串的子串，返回 **true**
2. 其余按 `strstr` 判断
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
> 此为库对外接口，返回 bool 类型结果，判断 ms 是否在忽略大小写后包含子串 obj<br>
**注意：mode 语义同 jcms_isBlank；NULL/缓冲区判定同 jcms_containsWithInst；空子串视为任何串的子串**<br>
#### *接口行为：*<br>
1. 用内部 `containsIgnoreCase` 做大小写无关查找
2. 其余边界同 **jcms_containsWithInst**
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
> 此为库对外接口，返回 bool 类型结果，判断 ms 是否包含 C 字符串 ch<br>
**注意：ms 为 NULL 返回 false；缓冲区与 ch 同时为 NULL 返回 true；仅一方为 NULL 返回 false；其余交给 strstr**<br>
#### *接口行为：*<br>
1. **ms** 为 **NULL** 返回 **false**
2. 缓冲区与 **ch** 同时为 **NULL** 返回 **true**
3. 其余按 `strstr` 判断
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
> 此为库对外接口，返回 bool 类型结果，判断 ms 是否在忽略大小写后包含 C 字符串 ch<br>
**注意：mode 语义同 jcms_isBlank；NULL/缓冲区判定同 jcms_containsWithCh；空串视为任何串的子串**<br>
#### *接口行为：*<br>
1. 用内部 `containsIgnoreCase` 做大小写无关查找
2. 其余边界同 **jcms_containsWithCh**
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
> 此为库对外接口，返回 int 类型的状态码，按字典序比较两个实例，结果写入 result<br>
**注意：result 为 NULL 返回 JC_MS__NULL_RECEIVER；两个参数均为 NULL 时 *result 置 0 并返回成功；仅一个为 NULL 返回 JC_MS__NULL；两个缓冲区均为 NULL 时 *result 置 0 并返回成功；仅一个缓冲区为 NULL 返回 JC_MS__NULL_BUFFER；其余按 strcmp 结果写入 *result**<br>
#### *接口行为：*<br>
1. `*result` 为负表示 **ms1 < ms2**，0 相等，正表示 **ms1 > ms2**
2. 两个 **NULL** 或两个无效缓冲区视为相等
3. 只有一个有效时返回错误码，不写 `*result`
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
> 此为库对外接口，返回 int 类型的状态码，按字典序在忽略大小写后比较两个实例，结果写入 result<br>
**注意：mode 语义同 jcms_isBlank；NULL/缓冲区判定同 jcms_compareWithInst；其余按忽略大小写的比较结果写入 *result**<br>
#### *接口行为：*<br>
1. 用内部 `compareIgnoreCase` 做大小写无关比较
2. `*result` 的含义同 **jcms_compareWithInst**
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
> 此为库对外接口，返回 int 类型的状态码，按字典序比较实例与 C 字符串 ch，结果写入 result<br>
**注意：result 为 NULL 返回 JC_MS__NULL_RECEIVER；ms 为 NULL 返回 JC_MS__NULL；缓冲区与 ch 同时为 NULL 时 *result 置 0 并返回成功；仅一方为 NULL 返回 JC_MS__NULL_BUFFER；其余按 strcmp 结果写入 *result**<br>
#### *接口行为：*<br>
1. `*result` 为负表示 **ms < ch**，0 相等，正表示 **ms > ch**
2. 缓冲区与 **ch** 同时为 **NULL** 视为相等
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
> 此为库对外接口，返回 int 类型的状态码，按字典序在忽略大小写后比较实例与 C 字符串 ch，结果写入 result<br>
**注意：mode 语义同 jcms_isBlank；NULL/缓冲区判定同 jcms_compareWithCh；其余按忽略大小写的比较结果写入 *result**<br>
#### *接口行为：*<br>
1. 用内部 `compareIgnoreCase` 做大小写无关比较
2. `*result` 的含义同 **jcms_compareWithCh**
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
> 此为库对外接口，返回一个新分配的 C 字符串副本<br>
**注意：调用者负责 free 返回值；ms 为 NULL 或缓冲区为 NULL 时返回 NULL；空串返回一个可 free 的 1 字节空串**<br>
#### *接口行为：*<br>
1. 空串单独处理，分配 1 字节写入 `'\0'`
2. 否则分配 `len + 1` 字节并整段拷贝
3. 返回的指针与实例内部缓冲区不是同一块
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
> 此为库对外接口，返回 int 类型的状态码，把内容按十进制解析为 int 写入 result<br>
**注意：ms 为 NULL、缓冲区为 NULL 或内容为空串返回 JC_MS__EMPTY；实例状态不是 JC_MS__AVAILABLE 返回该状态；result 为 NULL 返回 JC_MS__NULL_INT；全空白返回 JC_MS__BLANK；格式非法返回 JC_MS__NOT_INT；溢出返回 JC_MS__OVERFLOW_INT**<br>
#### *接口行为：*<br>
1. 先按 **mode** 跳过首尾空白
2. 允许一个可选正负号，后面必须全是十进制数字
3. 先用 `long long` 累积，再检查 `INT_MIN` / `INT_MAX` 范围
4. 失败时不修改 `*result`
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
> 此为库对外接口，返回 int 类型的状态码，把内容按十进制解析为 long 写入 result<br>
**注意：ms 为 NULL、缓冲区为 NULL 或内容为空串返回 JC_MS__EMPTY；实例状态异常返回该状态；result 为 NULL 返回 JC_MS__NULL_LONG；全空白返回 JC_MS__BLANK；格式非法返回 JC_MS__NOT_LONG；溢出返回 JC_MS__OVERFLOW_LONG**<br>
#### *接口行为：*<br>
1. 规则与 **jcms_toInt** 一致，目标类型换成 **long**
2. 范围按 **LONG_MIN / LONG_MAX** 判断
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
> 此为库对外接口，返回 int 类型的状态码，把内容按十进制解析为 long long 写入 result<br>
**注意：ms 为 NULL、缓冲区为 NULL 或内容为空串返回 JC_MS__EMPTY；实例状态异常返回该状态；result 为 NULL 返回 JC_MS__NULL_LONGLONG；全空白返回 JC_MS__BLANK；格式非法返回 JC_MS__NOT_LONGLONG；溢出返回 JC_MS__OVERFLOW_LONGLONG**<br>
#### *接口行为：*<br>
1. 规则与 **jcms_toInt** 一致，目标类型换成 **long long**
2. 范围按 **LLONG_MIN / LLONG_MAX** 判断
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
> 此为库对外接口，返回 int 类型的状态码，把内容解析为 float 写入 result<br>
**注意：ms 为 NULL、缓冲区为 NULL 或内容为空串返回 JC_MS__EMPTY；实例状态异常返回该状态；result 为 NULL 返回 JC_MS__NULL_FLOAT；全空白返回 JC_MS__BLANK；格式非法返回 JC_MS__NOT_FLOAT；超出 float 范围返回 JC_MS__OVERFLOW_FLOAT**<br>
#### *接口行为：*<br>
1. 底层用 `strtod` 解析，`errno == ERANGE` 视为溢出
2. 再检查 `> FLT_MAX` 或 `< -FLT_MAX`
3. 注意：这里没有 `isinf` / `isnan` 的特殊放行，和 String 模块的 `jcstr_toFloat` 不同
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
> 此为库对外接口，返回 int 类型的状态码，把内容解析为 double 写入 result<br>
**注意：ms 为 NULL、缓冲区为 NULL 或内容为空串返回 JC_MS__EMPTY；实例状态异常返回该状态；result 为 NULL 返回 JC_MS__NULL_DOUBLE；全空白返回 JC_MS__BLANK；格式非法返回 JC_MS__NOT_DOUBLE；超出 double 范围返回 JC_MS__OVERFLOW_DOUBLE**<br>
#### *接口行为：*<br>
1. 底层用 `strtod` 解析，`errno == ERANGE` 视为溢出
2. 解析必须覆盖到有效片段末尾
3. 失败时不修改 `*result`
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
> 此为库对外接口，返回 int 类型的状态码，原地把内容转为小写<br>
**注意：ms 为 NULL 返回 JC_MS__NULL；缓冲区为 NULL 返回 JC_MS__NULL_BUFFER；**这里不检查 status**，状态异常的实例也会被改内容；空串直接返回成功**<br>
#### *接口行为：*<br>
1. 空实例、空缓冲区分别返回对应错误码
2. 逐字符用 `toLowerInternal` 转换，只影响英文字母
3. 不改变长度，不重新分配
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
> 此为库对外接口，返回 int 类型的状态码，原地把内容转为大写<br>
**注意：ms 为 NULL 返回 JC_MS__NULL；缓冲区为 NULL 返回 JC_MS__NULL_BUFFER；**这里不检查 status**，状态异常的实例也会被改内容；空串直接返回成功**<br>
#### *接口行为：*<br>
1. 空实例、空缓冲区分别返回对应错误码
2. 逐字符用 `toUpperInternal` 转换，只影响英文字母
3. 不改变长度，不重新分配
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
> 此为库对外接口，返回一个内容相同的不可变字符串实例<br>
**注意：ms 为 NULL 时返回 jcstr_newFrom(NULL)，得到一个 JC_STR__NULL_BUFFER 的 String 实例，不是 NULL；返回的实例需通过 jcstr_delete 释放**<br>
#### *接口行为：*<br>
1. **ms** 为 **NULL** 时返回 **jcstr_newFrom(NULL)**
2. 否则返回 **jcstr_newFrom(ms->buffer)**，即深拷贝
3. 返回的是 `jc_String`，必须用 **jcstr_delete** 释放，不能用 `jcms_delete`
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




