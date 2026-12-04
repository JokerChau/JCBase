# String
## 其他语言md
### English
[String.md English version](String_EN.md)
## 接口使用方式

**注意：如果简述里的描述与详述行为里不符，以详述行为为标准！！！**

### jc_String jcstr_newFrom(const char* const content)
> 此为库对外接口，从 C 字符串内容创建一个字符串实例<br>
**注意：若 content 为 NULL，返回的实例状态为 JC_STR__NULL_BUFFER；若内存分配失败，也可能返回状态为 JC_STR__NULL_BUFFER 的实例；若连实例本身分配失败则返回 NULL；返回的实例需通过 jcstr_delete 释放**<br>
#### *接口行为：*<br>
1. 当使用 **'\0'** 或 **NULL** 创建实例时，返回一个长度为 **0** 、状态为 **JC_STR__NULL_BUFFER** 的实例
2. 当使用 **""** 或 **"\0"** 创建实例时，返回一个长度为 **0**、状态为 **JC_STR__AVAILABLE** 的实例
3. 当使用变量或字面量创建实例时，将如实创建
4. 当内存分配失败时，将返回 **NULL**
5. 不接受中间部分带有 **\0** 的字符串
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
> 此为库对外接口，无返回值，释放传入的字符串实例及其内部缓冲区<br>
**注意：传入 NULL 不会崩溃；但请不要传入强转为 “jc_String” 的非 jc_String 变量**<br>
#### *接口行为：*<br>
1. 接受传入一个指针并按照预设的对 **String** 的操作来释放内存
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
> 此为库对外接口，返回 int 类型的状态码，需要传入一个字符串实例<br>
**注意：当 str 为 NULL 时返回 JC_STR__NULL；否则返回实例当前状态**<br>
#### *接口行为*<br>
1. 传入实例获取实例携带的状态码
2. 传入 **NULL** 会返回 **JC_STR__NULL**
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
> 此为库对外接口，返回 size_t 类型的字符串长度（不含结尾 '\0'），需要传入一个字符串实例<br>
**注意：当 str 为 NULL 或缓冲区为 NULL 时返回 0；否则返回实例缓存的长度**<br>
#### *接口行为：*
1. 当传入 **NULL** 或传入的实例的 **buffer** 为 **NULL** 时返回 **0**
2. 其他情况返回记录的长度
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
> 此为库对外接口，返回 int 类型状态码对应的可读字符串描述<br>
**注意：返回的是静态字符串，调用者无需也不应释放；未知状态返回 "Unknown status"**<br>
#### *接口行为：*<br>
1. 将 `JC_StringStatus` 中的每个枚举值翻译成英文描述
2. 传入不在枚举范围内的值，返回 **"Unknown status"**
3. 返回的指针始终非 NULL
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
> 此为库对外接口，返回一个新字符串实例，内容为 str1 后拼接 str2，原实例不变<br>
**注意：若 str1 为 NULL 则返回 NULL；若 str1 缓冲区无效则返回状态为 JC_STR__NULL_BUFFER 的实例；若 str2 为 NULL 则返回 str1 拷贝并携带状态 JC_STR__INVALID_FOLLOWER；若 str2 缓冲区无效则返回 str1 拷贝并携带状态 JC_STR__INVALID_FOLLOWER_BUFFER；若拼接后长度超过 SIZE_MAX 则返回状态为 JC_STR__LEN_OUT_OF_TYPE_MAX 的实例；若合并缓冲区分配失败则返回状态为 JC_STR__COMBINATION_FAILED 的实例；返回的实例需通过 jcstr_delete 释放**<br>
#### *接口行为：*<br>
1. **str1** 为 **NULL** 时无法确定结果，直接返回 **NULL**
2. **str1** 的 **buffer** 为 **NULL** 时返回一个状态为 **JC_STR__NULL_BUFFER** 的实例
3. **str2** 为 **NULL** 或缓冲区无效时，降级为 **str1** 的拷贝，并把异常状态写在返回实例上
4. 两者都有效时先检查 `len1 + len2 + 1` 是否溢出 **size_t**，溢出返回 **JC_STR__LEN_OUT_OF_TYPE_MAX**
5. 再分配合并缓冲区，失败返回 **JC_STR__COMBINATION_FAILED**
6. 成功时返回状态为 **JC_STR__AVAILABLE** 的实例，且拼接不会修改 **str1** 和 **str2**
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
> 此为库对外接口，返回一个新字符串实例，内容为 str 后拼接 C 字符串 content，原实例不变<br>
**注意：若 str 为 NULL 则返回 NULL；若 str 缓冲区无效则返回状态为 JC_STR__NULL_BUFFER 的实例；若 content 为 NULL 则返回 str 拷贝并携带状态 JC_STR__INVALID_FOLLOWER；若拼接后长度超过 SIZE_MAX 则返回状态为 JC_STR__LEN_OUT_OF_TYPE_MAX 的实例；若合并缓冲区分配失败则返回状态为 JC_STR__COMBINATION_FAILED 的实例；返回的实例需通过 jcstr_delete 释放**<br>
#### *接口行为：*<br>
1. **str** 为 **NULL** 时返回 **NULL**
2. **str** 的 **buffer** 为 **NULL** 时返回一个状态为 **JC_STR__NULL_BUFFER** 的实例
3. **content** 为 **NULL** 时降级为 **str** 的拷贝，状态为 **JC_STR__INVALID_FOLLOWER**
4. 两者有效时先检查 `len1 + len2 + 1` 是否溢出 **size_t**，溢出返回 **JC_STR__LEN_OUT_OF_TYPE_MAX**
5. 再分配合并缓冲区，失败返回 **JC_STR__COMBINATION_FAILED**
6. 成功时返回 **JC_STR__AVAILABLE** 的新实例，原实例不变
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
> 此为库对外接口，返回一个内容为 str 反转后的新字符串实例，原实例不变<br>
**注意：str 为 NULL 时返回 NULL；str 缓冲区无效时返回状态为 JC_STR__NULL_BUFFER 的实例；空串返回空串实例；返回的实例需通过 jcstr_delete 释放**<br>
#### *接口行为：*<br>
1. **str** 为 **NULL** 返回 **NULL**
2. 缓冲区无效返回状态为 **JC_STR__NULL_BUFFER** 的实例
3. 空串返回状态为 **JC_STR__AVAILABLE** 的空串实例
4. 正常情况新建一块 `len + 1` 的缓冲区，从两头向中间交换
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
> 此为库对外接口，返回 int 类型的状态码，按分隔符 delimiter 将 str 分割为若干子串实例，通过 outArray 输出数组、count 输出元素个数<br>
**注意：outArray 与 count 必须非 NULL；removeEmptyEntries 为 true 时会丢弃空子串；调用者负责释放 outArray 中每个实例（jcstr_delete）以及 outArray 本身（free）；若数组本身分配失败，返回 JC_STR__ALLOCATION_FAILED 且 *outArray 为 NULL、*count 为 0；若部分元素构造失败，返回 JC_STR__PARTIAL_SPLIT，对应位置可能是状态为 JC_STR__NULL_BUFFER 的实例，也可能是 NULL 指针；若所有段都被过滤，返回 JC_STR__SUCCESSFUL_OP 且 *outArray 为 NULL、*count 为 0**<br>
#### *接口行为：*<br>
1. 先检查 **outArray**，为 **NULL** 返回 **JC_STR__NULL_ARRAY**；再检查 **count**，为 **NULL** 返回 **JC_STR__NULL_COUNT**
2. 两个出参都有效时先置 `*outArray = NULL`、`*count = 0`，之后任何失败都不会留下野指针
3. **str** 为 **NULL** 返回 **JC_STR__NULL**，缓冲区为 **NULL** 返回 **JC_STR__NULL_BUFFER**
4. 空串按 **1** 个空子串处理（过滤开启时为 **0** 个）
5. 正常分割后，`*outArray` 是一块需要 `free` 的数组，每个元素都是独立的 `jc_String`（或 **NULL**）
6. 元素分配失败时该位置是 **NULL** 指针且整体返回 **JC_STR__PARTIAL_SPLIT**，遍历时要判空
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
> 此为库对外接口，返回一个去除首尾空白字符后的新字符串实例，原实例不变<br>
**注意：空白字符判定受 mode 控制——JC_SPACE_ASCII 时使用固定 ASCII 空白字符（空格、\t、\n、\r、\v、\f），JC_SPACE_LOCALE 或未知模式时跟随当前 locale 的 isspace；若全为空白则返回空字符串实例；返回的实例需通过 jcstr_delete 释放**<br>
#### *接口行为：*<br>
1. **str** 为 **NULL** 返回 **NULL**
2. 缓冲区无效返回状态为 **JC_STR__NULL_BUFFER** 的实例
3. 空串或全空白返回状态为 **JC_STR__AVAILABLE** 的空串实例
4. 其余情况同时从两端向中间收缩，拷贝中间的有效段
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
> 此为库对外接口，返回一个去除首部空白字符后的新字符串实例，原实例不变<br>
**注意：mode 语义同 jcstr_trim；若全为空白则返回空字符串实例；返回的实例需通过 jcstr_delete 释放**<br>
#### *接口行为：*<br>
1. 只裁剪首部，尾部空白保留
2. **NULL** / 缓冲区无效 / 全空白的处理与 **jcstr_trim** 一致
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
> 此为库对外接口，返回一个去除尾部空白字符后的新字符串实例，原实例不变<br>
**注意：mode 语义同 jcstr_trim；若全为空白则返回空字符串实例；返回的实例需通过 jcstr_delete 释放**<br>
#### *接口行为：*<br>
1. 只裁剪尾部，首部空白保留
2. **NULL** / 缓冲区无效 / 全空白的处理与 **jcstr_trim** 一致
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
> 此为库对外接口，返回一个与 str 内容相同的深拷贝新实例，原实例不变<br>
**注意：str 为 NULL 时返回 NULL；str 缓冲区无效时返回状态为 JC_STR__NULL_BUFFER 的实例；返回的实例需通过 jcstr_delete 释放**<br>
#### *接口行为：*<br>
1. **str** 为 **NULL** 返回 **NULL**
2. 缓冲区无效返回状态为 **JC_STR__NULL_BUFFER** 的实例
3. 正常情况返回一个与原实例内容相同、但地址完全独立的新实例
4. 修改副本不会影响原实例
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
> 此为库对外接口，返回 int 类型的状态码，取 str 中下标为 index 的字符写入 result<br>
**注意：index 从 0 开始；result 为 NULL 返回 JC_STR__NULL_CHAR；str 为 NULL 返回 JC_STR__NULL；缓冲区为 NULL 返回 JC_STR__NULL_BUFFER；index 越界返回 JC_STR__IDX_OUT_BOUNDS；成功返回 JC_STR__SUCCESSFUL_OP**<br>
#### *接口行为：*<br>
1. 先检查 **result**，再检查 **str** 及其缓冲区，最后检查下标，任何一项不正常都会返回状态码
2. 成功时把字符写入 `*result`
3. 任何失败都不会修改 `*result`
4. 对结尾的 `'\0'` 按下标访问是越界的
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
> 此为库对外接口，返回 int 类型的状态码，从前往后查找字符 ch 首次出现的位置写入 result<br>
**注意：result 为 NULL 返回 JC_STR__NULL_RECEIVER；未找到返回 JC_STR__WITHOUT_CH 且不修改 *result；找到返回 JC_STR__SUCCESSFUL_OP**<br>
#### *接口行为：*<br>
1. **result** 为 **NULL** 时直接返回 **JC_STR__NULL_RECEIVER**
2. **str** 或其缓冲区无效时返回对应错误码
3. 找到时 `*result` 为从 0 开始的下标
4. 未找到时 `*result` 保持调用前的值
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
> 此为库对外接口，返回 int 类型的状态码，从后往前查找字符 ch 首次出现的位置写入 result<br>
**注意：result 为 NULL 返回 JC_STR__NULL_RECEIVER；未找到返回 JC_STR__WITHOUT_CH 且不修改 *result；找到返回 JC_STR__SUCCESSFUL_OP**<br>
#### *接口行为：*<br>
1. 语义与 **jcstr_indexOfFront** 对称，只是从末尾向前找
2. 未找到时不修改 `*result`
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
> 此为库对外接口，返回 int 类型的状态码，从前往后查找子串实例 sub 首次出现的位置写入 result<br>
**注意：result 为 NULL 返回 JC_STR__NULL_RECEIVER；任一参数为 NULL 或缓冲区为 NULL 时返回对应错误码；sub 为空串时 *result 被置为 str 的长度并返回 JC_STR__SUCCESSFUL_OP；未找到返回 JC_STR__WITHOUT_CH**<br>
#### *接口行为：*<br>
1. 空子串视为“出现在末尾”，`*result` 等于 **str** 的长度
2. 正常情况用 `strstr` 定位，`*result` 为下标差
3. 未找到不修改 `*result`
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
> 此为库对外接口，返回 int 类型的状态码，从前往后查找 C 字符串 ch 首次出现的位置写入 result<br>
**注意：result 为 NULL 返回 JC_STR__NULL_RECEIVER；str 为 NULL 返回 JC_STR__NULL；缓冲区或 ch 为 NULL 返回 JC_STR__NULL_BUFFER；ch 为空串时 *result 被置为 str 的长度并返回 JC_STR__SUCCESSFUL_OP；未找到返回 JC_STR__WITHOUT_CH**<br>
#### *接口行为：*<br>
1. 与 **jcstr_indexOfFrontWithInst** 语义一致，只是查找目标换成 C 字符串
2. 空串目标同样视为出现在末尾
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
> 此为库对外接口，返回一个取 str 从 start 开始、长度为 length 的新字符串实例，原实例不变<br>
**注意：start 越界时返回状态为 JC_STR__INVALID_START 的空串实例；length 超过剩余长度时自动截断；空串或 length 为 0 时返回空串实例；返回的实例需通过 jcstr_delete 释放**<br>
#### *接口行为：*<br>
1. `start` 必须小于 **str** 的长度，否则返回 **JC_STR__INVALID_START**
2. `length` 超出剩余部分时，按剩余长度截断
3. `length` 为 0 时返回空串实例
4. 区间为 `[start, start + length)`，左闭右开
5. **str** 为 **NULL**、**buffer** 为 **NULL** 或为空串时，返回相应实例
6. **顺序**：`buffer[0] == '\0'` 或 `length == 0` 会**先**返回空串实例，此时**不检查 `start` 是否越界**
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
> 此为库对外接口，返回一个取 str 以 end 为末位、向前长度为 length 的新字符串实例，原实例不变<br>
**注意：end 越界时返回状态为 JC_STR__INVALID_END 的空串实例；length 超过 end+1 时自动截断到开头；空串或 length 为 0 时返回空串实例；返回的实例需通过 jcstr_delete 释放**<br>
#### *接口行为：*<br>
1. `end` 是**闭区间右端**，即最后一个字符的下标
2. `end` 必须小于长度，否则返回 **JC_STR__INVALID_END**
3. `length` 超过 `end + 1` 时自动截断到开头
4. 区间为 `[end - length + 1, end]`
5. 空串处理同前一个接口
6. **顺序**：`buffer[0] == '\0'` 或 `length == 0` 会**先**返回空串实例，此时**不检查 `end` 是否越界**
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
> 此为库对外接口，返回一个取 str 区间 [start, end) 的新字符串实例，原实例不变<br>
**注意：start > end 时返回状态为 JC_STR__INVALID_IDX 的空串实例；start 或 end 越界时返回状态为 JC_STR__IDX_OUT_BOUNDS 的空串实例；start == end 时返回空串实例；返回的实例需通过 jcstr_delete 释放**<br>
#### *接口行为：*<br>
1. 区间左闭右开 `[start, end)`
2. `start > end` 先返回 **JC_STR__INVALID_IDX**
3. `start` 或 `end` 超出长度返回 **JC_STR__IDX_OUT_BOUNDS**
4. `start == end` 返回空串实例
5. 空串处理同前一个接口
6. **顺序**：`buffer[0] == '\0'` 或 `start == end` 会**先**返回空串实例，此时**不检查越界**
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
> 此为库对外接口，返回一个取 C 字符串 ch 从 start 开始、长度为 length 的新字符串实例<br>
**注意：ch 为 NULL 时返回状态为 JC_STR__NULL_BUFFER 的实例；start 越界时返回状态为 JC_STR__INVALID_START 的空串实例；length 超过剩余长度时自动截断；返回的实例需通过 jcstr_delete 释放**<br>
#### *接口行为：*<br>
1. 语义同 **jcstr_subInLengthFrontWithInst**，输入换成 C 字符串
2. **ch** 为 **NULL** 时返回 **JC_STR__NULL_BUFFER** 实例而不是 NULL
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
> 此为库对外接口，返回一个取 C 字符串 ch 以 end 为末位、向前长度为 length 的新字符串实例<br>
**注意：ch 为 NULL 时返回状态为 JC_STR__NULL_BUFFER 的实例；end 越界时返回状态为 JC_STR__INVALID_END 的空串实例；length 超过 end+1 时自动截断到开头；返回的实例需通过 jcstr_delete 释放**<br>
#### *接口行为：*<br>
1. 语义同 **jcstr_subInLengthBackWithInst**，输入换成 C 字符串
2. `end` 为闭区间右端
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
> 此为库对外接口，返回一个取 C 字符串 ch 区间 [start, end) 的新字符串实例<br>
**注意：ch 为 NULL 时返回状态为 JC_STR__NULL_BUFFER 的实例；start > end 时返回状态为 JC_STR__INVALID_IDX 的空串实例；越界时返回状态为 JC_STR__IDX_OUT_BOUNDS 的空串实例；返回的实例需通过 jcstr_delete 释放**<br>
#### *接口行为：*<br>
1. 语义同 **jcstr_subInRangeWithInst**，输入换成 C 字符串
2. 区间左闭右开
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
> 此为库对外接口，返回一个将 str 中 target 第一次出现替换为 replacement 内容的新字符串实例，原实例不变<br>
**注意：str 为 NULL 返回 NULL；str 缓冲区无效返回状态为 JC_STR__NULL_BUFFER 的实例；target 为 NULL 返回原内容副本且状态为 JC_STR__NULL_TARGET；replacement 为 NULL 或缓冲区无效返回原内容副本且状态为 JC_STR__INVALID_REPLACEMENT；target 为空串且 str 非空时等价于末尾追加 replacement，target 为空串且 str 为空时等价于整体设为 replacement；非空 target 在 str 为空或未找到时返回原内容副本；返回的实例需通过 jcstr_delete 释放**<br>
#### *接口行为：*<br>
1. 只替换第一处，后续出现保持原样
2. **target** 为 **NULL** 或 **replacement** 无效时，返回原内容的副本并带上错误状态
3. 空 **target** 的行为见上面的注意
4. 未找到时返回原内容副本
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
> 此为库对外接口，返回一个将 str 中 target 所有出现替换为 replacement 内容的新字符串实例，原实例不变<br>
**注意：str 为 NULL 返回 NULL；str 缓冲区无效返回状态为 JC_STR__NULL_BUFFER 的实例；target 为 NULL 返回原内容副本且状态为 JC_STR__NULL_TARGET；replacement 为 NULL 或缓冲区无效返回原内容副本且状态为 JC_STR__INVALID_REPLACEMENT；空 target 的语义同 jcstr_replaceFirstWithInst；非空 target 在 str 为空或未找到时返回原内容副本；返回的实例需通过 jcstr_delete 释放**<br>
#### *接口行为：*<br>
1. 替换所有不重叠的出现
2. 边界情况与 **jcstr_replaceFirstWithInst** 一致
3. 替换结果的缓冲区一次性计算后分配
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
> 此为库对外接口，返回一个将 str 中 target 第一次出现替换为 C 字符串 replacement 的新字符串实例，原实例不变<br>
**注意：str 为 NULL 返回 NULL；str 缓冲区无效返回状态为 JC_STR__NULL_BUFFER 的实例；target 为 NULL 返回原内容副本且状态为 JC_STR__NULL_TARGET；replacement 为 NULL 返回原内容副本且状态为 JC_STR__INVALID_REPLACEMENT；空 target 的语义同 jcstr_replaceFirstWithInst；非空 target 在 str 为空或未找到时返回原内容副本；返回的实例需通过 jcstr_delete 释放**<br>
#### *接口行为：*<br>
1. 语义同 **jcstr_replaceFirstWithInst**，替换内容换成 C 字符串
2. **replacement** 为 **NULL** 时返回原内容副本并带 **JC_STR__INVALID_REPLACEMENT**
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
> 此为库对外接口，返回一个将 str 中 target 所有出现替换为 C 字符串 replacement 的新字符串实例，原实例不变<br>
**注意：str 为 NULL 返回 NULL；str 缓冲区无效返回状态为 JC_STR__NULL_BUFFER 的实例；target 为 NULL 返回原内容副本且状态为 JC_STR__NULL_TARGET；replacement 为 NULL 返回原内容副本且状态为 JC_STR__INVALID_REPLACEMENT；空 target 的语义同 jcstr_replaceAllWithInst；非空 target 在 str 为空或未找到时返回原内容副本；返回的实例需通过 jcstr_delete 释放**<br>
#### *接口行为：*<br>
1. 语义同 **jcstr_replaceAllWithInst**，替换内容换成 C 字符串
2. 替换所有不重叠的出现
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
> 此为库对外接口，返回 bool 类型结果，判断 str 是否以 C 字符串 prefix 开头<br>
**注意：str 为 NULL 或缓冲区为 NULL 时返回 false；prefix 为 NULL 时返回 false；prefix 为空串时返回 true**<br>
#### *接口行为：*<br>
1. 空前缀对任何有效实例都返回 **true**
2. **prefix** 比 `str` 还长时返回 **false**
3. 比较按字节进行，不区分 locale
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
> 此为库对外接口，返回 bool 类型结果，判断 str 是否以 C 字符串 suffix 结尾<br>
**注意：str 为 NULL 或缓冲区为 NULL 时返回 false；suffix 为 NULL 时返回 false；suffix 为空串时返回 true**<br>
#### *接口行为：*<br>
1. 空后缀对任何有效实例都返回 **true**
2. **suffix** 比 `str` 还长时返回 **false**
3. 比较按字节进行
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
> 此为库对外接口，返回 bool 类型结果，判断 str 是否以字符串实例 prefix 开头<br>
**注意：prefix 为 NULL 时返回 false；prefix 缓冲区无效时它的 buffer 是 NULL，传给 jcstr_startWithCh 后同样返回 false；其余边界与 jcstr_startWithCh 一致**<br>
#### *接口行为：*<br>
1. **prefix** 为 **NULL** 时直接返回 **false**
2. 否则把 `prefix->buffer` 转交给 **jcstr_startWithCh**
3. 因此 **prefix 缓冲区无效时结果是 false**，不是“按空串处理返回 true”
4. 其余同 **jcstr_startWithCh**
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
> 此为库对外接口，返回 bool 类型结果，判断 str 是否以字符串实例 suffix 结尾<br>
**注意：suffix 为 NULL 时返回 false；suffix 缓冲区无效时它的 buffer 是 NULL，传给 jcstr_endWithCh 后同样返回 false；其余边界与 jcstr_endWithCh 一致**<br>
#### *接口行为：*<br>
1. **suffix** 为 **NULL** 时直接返回 **false**
2. 否则把 `suffix->buffer` 转交给 **jcstr_endWithCh**
3. 因此 **suffix 缓冲区无效时结果是 false**，不是“按空串处理返回 true”
4. 其余同 **jcstr_endWithCh**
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
> 此为库对外接口，返回 bool 类型结果，判断 str 是否为空串<br>
**注意：str 为 NULL、缓冲区为 NULL、或内容为空串时均返回 true**<br>
#### *接口行为：*<br>
1. 三种“空”的形态都算 **true**：实例为 **NULL**、缓冲区为 **NULL**、内容为 `""`
2. 只有内容非空时才返回 **false**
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
> 此为库对外接口，返回 bool 类型结果，判断 str 是否为空串或仅由空白字符组成<br>
**注意：空白字符判定受 mode 控制——JC_SPACE_ASCII 时使用固定 ASCII 空白字符（空格、\t、\n、\r、\v、\f），JC_SPACE_LOCALE 或未知模式时跟随当前 locale 的 isspace；str 为 NULL 或缓冲区为 NULL 时返回 true**<br>
#### *接口行为：*<br>
1. 空串或 **NULL** 实例返回 **true**
2. 只要出现一个非空白字符就返回 **false**
3. **mode** 只影响“什么算空白”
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
> 此为库对外接口，返回 bool 类型结果，判断两个字符串实例是否相等<br>
**注意：两个参数均为 NULL 时返回 true；仅一个为 NULL 时返回 false；两个实例的缓冲区均为 NULL 时返回 true；仅一个缓冲区为 NULL 时返回 false；两个均为空串时返回 true；仅一个为空串时返回 false；否则按内容比较**<br>
#### *接口行为：*<br>
1. 先处理指针层面的 **NULL**，再处理缓冲区层面
2. “缓冲区为 **NULL**”和“空串”在比较时视为等价
3. 其余情况按 `strcmp` 的结果判断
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
> 此为库对外接口，返回 bool 类型结果，判断两个字符串实例是否在忽略大小写后相等<br>
**注意：mode 语义同 jcstr_isBlank，决定大小写转换使用固定 ASCII 还是跟随 locale；NULL/缓冲区/空串的判定同 jcstr_equalsWithInst；内容比较前先比长度**<br>
#### *接口行为：*<br>
1. 先按长度快速排除
2. 再逐字符转小写后比较
3. **mode** 只影响大小写转换的规则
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
> 此为库对外接口，返回 bool 类型结果，判断字符串实例内容与 C 字符串 ch 是否相等<br>
**注意：str 为 NULL 返回 false；str 缓冲区与 ch 同时为 NULL 返回 true；仅一方为 NULL 返回 false；两者均为空串返回 true；仅一方为空串返回 false；否则按内容比较**<br>
#### *接口行为：*<br>
1. **str** 为 **NULL** 时直接 **false**
2. 缓冲区与 **ch** 同时为 **NULL** 时 **true**
3. 其余按 `strcmp` 判断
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
> 此为库对外接口，返回 bool 类型结果，判断字符串实例内容与 C 字符串 ch 是否在忽略大小写后相等<br>
**注意：mode 语义同 jcstr_isBlank；NULL/缓冲区/空串的判定同 jcstr_equalsWithCh；内容比较前先比长度**<br>
#### *接口行为：*<br>
1. 先比长度
2. 再逐字符转小写比较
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
> 此为库对外接口，返回 bool 类型结果，判断 str1 是否包含子串 str2<br>
**注意：两个参数均为 NULL 时返回 true；仅一个为 NULL 时返回 false；两个实例缓冲区均为 NULL 时返回 true；仅一个缓冲区为 NULL 时返回 false；其余情况交给 strstr，空串 needle 视为任何串的子串**<br>
#### *接口行为：*<br>
1. 空子串返回 **true**
2. 其余按 `strstr` 判断
3. **NULL** 层面的处理与 **jcstr_equalsWithInst** 一致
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
> 此为库对外接口，返回 bool 类型结果，判断 str1 是否在忽略大小写后包含子串 str2<br>
**注意：mode 语义同 jcstr_isBlank；NULL/缓冲区判定同 jcstr_containsWithInst；空串 needle 视为任何串的子串**<br>
#### *接口行为：*<br>
1. 需要先做大小写归一化再查找，因此会有额外分配
2. 其余边界同 **jcstr_containsWithInst**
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
> 此为库对外接口，返回 bool 类型结果，判断字符串实例是否包含 C 字符串 ch<br>
**注意：str 为 NULL 返回 false；str 缓冲区与 ch 同时为 NULL 返回 true；仅一方为 NULL 返回 false；其余情况交给 strstr，空串 ch 视为任何串的子串**<br>
#### *接口行为：*<br>
1. **str** 为 **NULL** 返回 **false**
2. 缓冲区与 **ch** 同时为 **NULL** 返回 **true**
3. 其余按 `strstr` 判断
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
> 此为库对外接口，返回 bool 类型结果，判断字符串实例是否在忽略大小写后包含 C 字符串 ch<br>
**注意：mode 语义同 jcstr_isBlank；NULL/缓冲区判定同 jcstr_containsWithCh；空串 ch 视为任何串的子串**<br>
#### *接口行为：*<br>
1. 先做大小写归一化再查找
2. 其余边界同 **jcstr_containsWithCh**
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
> 此为库对外接口，返回 int 类型的状态码，按字典序比较两个字符串实例，将比较结果写入 result<br>
**注意：result 为 NULL 返回 JC_STR__NULL_RECEIVER；两个参数均为 NULL 时 *result 被置为 0 并返回 JC_STR__SUCCESSFUL_OP；仅一个为 NULL 时返回 JC_STR__NULL；两个实例缓冲区均为 NULL 时 *result 被置为 0 并返回 JC_STR__SUCCESSFUL_OP；仅一个缓冲区为 NULL 时返回 JC_STR__NULL_BUFFER；其余按 strcmp 结果写入 *result 并返回 JC_STR__SUCCESSFUL_OP**<br>
#### *接口行为：*<br>
1. `*result` 为负表示 **str1 < str2**，0 表示相等，正表示 **str1 > str2**
2. 两个 **NULL** 或两个无效缓冲区视为相等
3. 只有一个有效时返回错误码，不写 `*result`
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
> 此为库对外接口，返回 int 类型的状态码，按字典序在忽略大小写后比较两个字符串实例，将比较结果写入 result<br>
**注意：mode 语义同 jcstr_isBlank；NULL/缓冲区判定同 jcstr_compareWithInst；其余按忽略大小写比较的结果写入 *result 并返回 JC_STR__SUCCESSFUL_OP**<br>
#### *接口行为：*<br>
1. 大小写归一化后按字典序比较
2. `*result` 的含义同 **jcstr_compareWithInst**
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
> 此为库对外接口，返回 int 类型的状态码，按字典序比较字符串实例与 C 字符串 ch，将比较结果写入 result<br>
**注意：result 为 NULL 返回 JC_STR__NULL_RECEIVER；str 为 NULL 返回 JC_STR__NULL；str 缓冲区与 ch 同时为 NULL 时返回 JC_STR__SUCCESSFUL_OP，*result修改为0；仅一方为 NULL 返回 JC_STR__NULL_BUFFER；其余按 strcmp 结果写入 *result 并返回 JC_STR__SUCCESSFUL_OP**<br>
#### *接口行为：*<br>
1. `*result` 为负表示 **str < ch**，0 相等，正表示 **str > ch**
2. 缓冲区与 **ch** 同时为 **NULL** 时视为相等
3. 只有一个有效时返回错误码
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
> 此为库对外接口，返回 int 类型的状态码，按字典序在忽略大小写后比较字符串实例与 C 字符串 ch，将比较结果写入 result<br>
**注意：mode 语义同 jcstr_isBlank；NULL/缓冲区判定同 jcstr_compareWithCh；其余按忽略大小写比较的结果写入 *result 并返回 JC_STR__SUCCESSFUL_OP**<br>
#### *接口行为：*<br>
1. 大小写归一化后按字典序比较
2. `*result` 的含义同 **jcstr_compareWithCh**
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
> 此为库对外接口，返回一个新分配的 C 字符串副本，内容与 str 相同<br>
**注意：调用者负责 free 返回值；str 为 NULL 或缓冲区为 NULL 时返回 NULL；空串会返回一个可 free 的非 NULL 空串**<br>
#### *接口行为：*<br>
1. 成功时返回一块 `len + 1` 的新缓冲区
2. 返回的指针与实例内部的缓冲区**不是**同一块
3. 空串返回一个 1 字节的 `""`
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
> 此为库对外接口，返回 int 类型的状态码，将 str 按十进制解析为 int 写入 result<br>
**注意：mode 控制前后空白跳过使用固定 ASCII 还是跟随 locale；允许正负号；空串或缓冲区为 NULL 返回 JC_STR__EMPTY；内容全为空白返回 JC_STR__BLANK；实例状态异常返回 str->status；result 为 NULL 返回 JC_STR__NULL_INT；格式非法返回 JC_STR__NOT_INT；溢出返回 JC_STR__OVERFLOW_INT；成功返回 JC_STR__SUCCESSFUL_OP**<br>
#### *接口行为：*<br>
1. 前导空白按 **mode** 跳过，尾随空白也一并跳过
2. 只接受一个可选正负号加若干十进制数字
3. 用负数累积避免 `INT_MIN` 溢出，超出范围返回 **JC_STR__OVERFLOW_INT**
4. 失败时不修改 `*result`
5. 跳过空白后没有任何字符时返回 **JC_STR__BLANK**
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
> 此为库对外接口，返回 int 类型的状态码，将 str 按十进制解析为 long 写入 result<br>
**注意：mode 语义同 jcstr_toInt；空串或缓冲区为 NULL 返回 JC_STR__EMPTY；内容全为空白返回 JC_STR__BLANK；实例状态异常返回 str->status；result 为 NULL 返回 JC_STR__NULL_LONG；格式非法返回 JC_STR__NOT_LONG；溢出返回 JC_STR__OVERFLOW_LONG；成功返回 JC_STR__SUCCESSFUL_OP**<br>
#### *接口行为：*<br>
1. 规则与 **jcstr_toInt** 完全一致，目标类型换成 **long**
2. 溢出边界按 **LONG_MIN / LONG_MAX** 判断
3. 全空白同样返回 **JC_STR__BLANK**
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
> 此为库对外接口，返回 int 类型的状态码，将 str 按十进制解析为 long long 写入 result<br>
**注意：mode 语义同 jcstr_toInt；空串或缓冲区为 NULL 返回 JC_STR__EMPTY；内容全为空白返回 JC_STR__BLANK；实例状态异常返回 str->status；result 为 NULL 返回 JC_STR__NULL_LONGLONG；格式非法返回 JC_STR__NOT_LONGLONG；溢出返回 JC_STR__OVERFLOW_LONGLONG；成功返回 JC_STR__SUCCESSFUL_OP**<br>
#### *接口行为：*<br>
1. 规则与 **jcstr_toInt** 完全一致，目标类型换成 **long long**
2. 溢出边界按 **LLONG_MIN / LLONG_MAX** 判断
3. 全空白同样返回 **JC_STR__BLANK**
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
> 此为库对外接口，返回 int 类型的状态码，将 str 解析为 float 写入 result<br>
**注意：mode 语义同 jcstr_toInt；底层使用 strtod，支持小数、指数、以及 C 标准允许的格式（包括十六进制浮点与 inf/nan）；空串或缓冲区为 NULL 返回 JC_STR__EMPTY；内容全为空白返回 JC_STR__BLANK；实例状态异常返回 str->status；result 为 NULL 返回 JC_STR__NULL_FLOAT；格式非法返回 JC_STR__NOT_FLOAT；超出 float 范围返回 JC_STR__OVERFLOW_FLOAT；解析结果是 inf / nan 时直接接受并返回成功；成功返回 JC_STR__SUCCESSFUL_OP**<br>
#### *接口行为：*<br>
1. 用 `strtof` 解析，`errno == ERANGE` 视为 **JC_STR__OVERFLOW_FLOAT**
2. 解析必须覆盖到有效片段的末尾，否则返回 **JC_STR__NOT_FLOAT**
3. 失败时不修改 `*result`
4. 全空白返回 **JC_STR__BLANK**
5. `isinf` / `isnan` 时不判范围，直接写入并返回 **JC_STR__SUCCESSFUL_OP**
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
> 此为库对外接口，返回 int 类型的状态码，将 str 解析为 double 写入 result<br>
**注意：mode 语义同 jcstr_toInt；底层使用 strtod，支持小数、指数、以及 C 标准允许的格式（包括十六进制浮点与 inf/nan）；空串或缓冲区为 NULL 返回 JC_STR__EMPTY；内容全为空白返回 JC_STR__BLANK；实例状态异常返回 str->status；result 为 NULL 返回 JC_STR__NULL_DOUBLE；格式非法返回 JC_STR__NOT_DOUBLE；超出 double 范围返回 JC_STR__OVERFLOW_DOUBLE；成功返回 JC_STR__SUCCESSFUL_OP**<br>
#### *接口行为：*<br>
1. 用 `strtod` 解析，`errno == ERANGE` 视为 **JC_STR__OVERFLOW_DOUBLE**
2. 解析必须覆盖到有效片段的末尾
3. 失败时不修改 `*result`
4. 全空白返回 **JC_STR__BLANK**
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
> 此为库对外接口，返回一个内容为 str 转小写后的新字符串实例，原实例不变<br>
**注意：mode 语义同 jcstr_isBlank，决定大小写转换使用固定 ASCII 还是跟随 locale；str 为 NULL 返回 NULL；缓冲区为 NULL 时返回状态为 JC_STR__NULL_BUFFER 的实例；空串返回空串实例；返回的实例需通过 jcstr_delete 释放**<br>
#### *接口行为：*<br>
1. 新建一块缓冲区并整体拷贝后逐字符转换
2. 原实例的缓冲区不受影响
3. 只影响英文字母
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
> 此为库对外接口，返回一个内容为 str 转大写后的新字符串实例，原实例不变<br>
**注意：mode 语义同 jcstr_isBlank，决定大小写转换使用固定 ASCII 还是跟随 locale；str 为 NULL 返回 NULL；缓冲区为 NULL 时返回状态为 JC_STR__NULL_BUFFER 的实例；空串返回空串实例；返回的实例需通过 jcstr_delete 释放**<br>
#### *接口行为：*<br>
1. 新建一块缓冲区并整体拷贝后逐字符转换
2. 原实例的缓冲区不受影响
3. 只影响英文字母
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
> 此为库对外接口，返回一个内容与 str 相同的可变字符串实例，原实例不变<br>
**注意：str 为 NULL 时返回 NULL；str 缓冲区为 NULL 时会转成状态为 NULL_BUFFER 的可变字符串实例；返回的实例需通过对应的可变字符串释放接口释放**<br>
#### *接口行为：*<br>
1. 返回的是**深拷贝**，修改可变实例不会影响原 `jc_String`
2. 释放用 **jcms_delete**，不能用 `jcstr_delete`
3. 可变字符串的其余操作见 `MutableString.md`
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


