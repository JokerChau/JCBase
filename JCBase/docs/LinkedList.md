# LinkedList
## 其他语言md
### English
[LinkedList.md English version](LinkedList_EN.md)
## 概述

LinkedList 是**带哨兵结点的循环双向链表**。每个结点独立 `malloc`，存放一份 `typeSize` 字节的内容副本；头结点不存数据，只用于把首尾连成环。

```
header -> [first] <-> [second] <-> ... <-> [last] -> back to header
```

- `header->next` 是第一个数据结点，`header->prior` 是最后一个数据结点
- 空链表时 `header->next == header->prior == header`
- 数据结点都带 `owner` 指针指回所属链表，头结点的 `owner` 也指向链表
- 结点被摘下后 `owner` 置 **NULL**，表示“已脱离”

## 标签

```c
#define JC_LL_FLAG_OWN_ELEMENT (1 << 0)
```

- **`JC_LL_FLAG_OWN_ELEMENT`** —— 容器拥有元素内容：元素入链时调用 `clone`，出链时调用 `delete`；构造时必须同时提供两个回调

## 回调契约

```c
typedef int (*jcll_cloneFn)(void* ele);
typedef void (*jcll_deleteFn)(void* ele);
```

**`clone`**

- 只有一个参数，指向**容器刚浅拷贝好的元素块**
- 回调要在这块内存上**原地**完成深拷贝，把内部的指针换成新分配的资源
- 必须写满 `typeSize` 个字节
- 返回 **0** 表示成功
- 失败时必须自行回收已经分配的资源；容器会把元素块 `free` 掉，**不会再调用 `delete`**

**`delete`**

- 只有一个参数，指向元素块
- 只负责释放元素内部持有的资源
- **不要 free `ele` 本身**

## 接口使用方式

### jc_LinkedList jcll_inner_new(size_t typeSize, unsigned int flags, jcll_cloneFn clone, jcll_deleteFn del)
> 此为库内部构造接口，创建带哨兵结点的空实例<br>
**注意：typeSize 为 0 时状态为 JC_LL__INVALID_TYPE_SIZE；flags 含 JC_LL_FLAG_OWN_ELEMENT 但 clone 或 del 为 NULL 时状态为 JC_LL__NO_CALLBACK 并清掉该标签；哨兵结点分配失败时状态为 JC_LL__NULL_HEADER；实例本体分配失败才返回 NULL；状态异常时实例仍然返回，需要照常释放**<br>
#### *接口行为：*<br>
1. 实例本体 `malloc` 失败返回 **NULL**
2. `typeSize == 0` 时返回状态为 **JC_LL__INVALID_TYPE_SIZE** 的实例，**没有哨兵结点**
3. 带 **OWN_ELEMENT** 但缺回调时返回状态为 **JC_LL__NO_CALLBACK** 的实例并清掉该标签
4. 其余情况分配哨兵结点；失败时状态为 **JC_LL__NULL_HEADER**
5. 推荐用宏创建：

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
> 此为库对外接口，返回实例当前标签位掩码<br>
**注意：传入 NULL 返回 0**<br>
#### *接口行为：*<br>
1. **list** 为 **NULL** 返回 **0**
2. 否则返回 `list->flags`
```C
#include "JC_LinkedList.h"

/* 拥有模式必须同时提供 clone 与 delete，缺一个会被清掉标签并置为 JC_LL__NO_CALLBACK。
   int 没有内部资源：clone 直接返回 0（表示成功），delete 什么都不做。 */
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
> 此为库对外接口，追加标志位<br>
**注意：list 为 NULL 返回 JC_LL__NULL；实例状态不是 JC_LL__AVAILABLE 返回该状态；追加 JC_LL_FLAG_OWN_ELEMENT 但实例没有回调时返回 JC_LL__NO_CALLBACK 且不修改标签**<br>
#### *接口行为：*<br>
1. 先检查 **list**，再检查 **status**
2. 追加 **OWN_ELEMENT** 时要求 `clone` 与 `del` 都非 **NULL**
3. 通过后执行 `flags |=`
4. 对已有结点追加上 **OWN_ELEMENT** 不会补做深拷贝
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
> 此为库对外接口，清除指定标志位<br>
**注意：list 为 NULL 返回 JC_LL__NULL；清除 JC_LL_FLAG_OWN_ELEMENT 后已有结点的内部资源不再由 delete 释放**<br>
#### *接口行为：*<br>
1. **list** 为 **NULL** 返回 **JC_LL__NULL**
2. 否则执行 `flags &= ~flags`
3. 不对已有结点做补偿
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
> 此为库对外接口，替换当前的一对回调<br>
**注意：list 为 NULL 返回 JC_LL__NULL；未开启 JC_LL_FLAG_OWN_ELEMENT 返回 JC_LL__NOT_CALLBACK；任一回调为 NULL 返回 JC_LL__NO_CALLBACK；运行期换回调后，已有结点仍由旧回调分配**<br>
#### *接口行为：*<br>
1. 检查顺序：**list** → 是否开启 **OWN_ELEMENT** → 两个回调
2. 成功时直接替换 `clone` 与 `del`
3. 不对已有结点重新调用回调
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
> 此为库对外接口，无返回值，释放整个链表<br>
**注意：传入 NULL 不会崩溃；拥有模式下对每个数据结点调用 delete 回调；哨兵结点最后释放**<br>
#### *接口行为：*<br>
1. **list** 为 **NULL** 直接返回
2. 从 `header->next` 开始遍历到 `header`，逐个释放数据结点（拥有模式先调 `del`）
3. 释放哨兵结点与实例
4. 实例状态异常（如 `NULL_HEADER`）时也能安全释放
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
> 此为库对外接口，返回元素数量<br>
**注意：传入 NULL 返回 0；长度是实例维护的计数字段**<br>
#### *接口行为：*<br>
1. **list** 为 **NULL** 返回 **0**
2. 否则返回 `count`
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
> 此为库对外接口，返回状态码<br>
**注意：传入 NULL 返回 JC_LL__NULL**<br>
#### *接口行为：*<br>
1. **list** 为 **NULL** 返回 **JC_LL__NULL**
2. 否则返回 `status`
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
> 此为库对外接口，销毁所有数据结点但保留哨兵与实例<br>
**注意：list 为 NULL 返回 JC_LL__NULL；拥有模式下对每个结点调用 delete 回调；count 置 0，哨兵结点与其环结构保留**<br>
#### *接口行为：*<br>
1. 用 **jcll_getStatus** 检查，状态异常直接返回该状态
2. 从 `header->next` 开始遍历，逐个删除数据结点
3. `count` 置 **0**
4. 哨兵结点的 `next` / `prior` 仍指回自己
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
> 此为库对外接口，返回状态码对应的可读字符串<br>
**注意：返回的是静态字符串，调用者无需也不应释放；未知状态返回 "Unknown status"（首字母大写）**<br>
#### *接口行为：*<br>
1. 把 `JC_LinkedListStatus` 的每个枚举值翻译成英文描述
2. 不在枚举范围内的值返回 **"Unknown status"**
3. 返回的指针始终非 NULL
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
> 此为库对外接口，按索引取元素，两种语义至少给一个出参<br>
**注意：list 为 NULL 返回 JC_LL__NULL；实例状态不是 JC_LL__AVAILABLE 返回该状态；两个出参都为 NULL 返回 JC_LL__NULL_RECEIVER；index 越界返回 JC_LL__INDEX_OUT_OF_BOUNDS；结点内容为 NULL 时 copyOut 会被清零；拥有模式下 copyOut 走 clone 并得到独立副本**<br>
#### *接口行为：*<br>
1. 检查顺序：**list** → **status** → 两个出参 → **index**
2. `copyOut` 分支：内容为 **NULL** 时用 `memset` 清零；拥有模式先 `malloc` 临时块、`memcpy`、`clone`；字节模式直接 `memcpy`
3. `addrOut` 分支：写入结点内数据块的地址，可能是 **NULL**
4. 扩容不会发生（链表没有连续缓冲区），但结点被删除后地址会失效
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
> 此为库对外接口，替换指定索引处结点的内容<br>
**注意：list 为 NULL 返回 JC_LL__NULL；实例状态不是 JC_LL__AVAILABLE 返回该状态；链表为空返回 JC_LL__ALREADY_EMPTY；index 越界返回 JC_LL__INDEX_OUT_OF_BOUNDS；content 为 NULL 表示清空该结点内容而不是报错；拥有模式下 clone 失败时旧内容一个字节都不动**<br>
#### *接口行为：*<br>
1. 检查顺序：**status** → 是否为空 → **index**
2. **content** 为 **NULL**：释放旧数据块（拥有模式先调 `del`），`data` 置 **NULL**，返回成功
3. 非 **NULL**：`malloc` 新块 → `memcpy` → 拥有模式下 `clone`；失败时释放新块并原样返回错误码
4. 新内容准备好后才销毁旧内容并挂上新块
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
> 此为库对外接口，在指定索引处插入新结点<br>
**注意：list 为 NULL 返回 JC_LL__NULL；实例状态不是 JC_LL__AVAILABLE 返回该状态；index 大于 count 返回 JC_LL__INDEX_OUT_OF_BOUNDS；content 允许为 NULL（生成一个内容为 NULL 的结点）；结点或内容块分配失败返回 JC_LL__ALLOCATION_FAILED；拥有模式下 clone 失败会返回 clone 的错误码且不插入**<br>
#### *接口行为：*<br>
1. 检查 **status** 与 **index**（`index <= count` 合法）
2. `toIndexNode` 找到插入位置；索引在前半段从头部向后走，后半段从头部向前走
3. `generateCopyNode` 先分配结点，再分配 `typeSize` 字节并 `memcpy`
4. 拥有模式下对新块 `clone`，失败时释放块与结点并返回错误码
5. `pushBefore` 挂到目标结点之前，`count++`
6. 时间复杂度 O(N)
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
> 此为库对外接口，在尾部追加结点<br>
**注意：等价于在 index == count 处插入；content 允许为 NULL；时间复杂度 O(1)**<br>
#### *接口行为：*<br>
1. 检查 **status**
2. 以 `list->count` 作为插入位置
3. 直接挂在哨兵结点之前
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
> 此为库对外接口，在头部插入结点<br>
**注意：等价于在 index == 0 处插入；content 允许为 NULL；时间复杂度 O(1)**<br>
#### *接口行为：*<br>
1. 检查 **status**
2. 以 **0** 作为插入位置
3. 直接挂在哨兵结点之后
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
> 此为库对外接口，移除尾部结点<br>
**注意：链表为空返回 JC_LL__ALREADY_EMPTY；拥有模式下对被移除结点调用 delete 回调；时间复杂度 O(1)**<br>
#### *接口行为：*<br>
1. 检查 **status** 与是否为空
2. 等价于 `jcll_removeAt(list, count - 1)`
3. 摘链、销毁内容、`count--`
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
> 此为库对外接口，移除头部结点<br>
**注意：链表为空返回 JC_LL__ALREADY_EMPTY；拥有模式下对被移除结点调用 delete 回调；时间复杂度 O(1)**<br>
#### *接口行为：*<br>
1. 检查 **status** 与是否为空
2. 等价于 `jcll_removeAt(list, 0)`
3. 摘链、销毁内容、`count--`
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
> 此为库对外接口，移除指定索引处的结点<br>
**注意：list 为 NULL 返回 JC_LL__NULL；实例状态不是 JC_LL__AVAILABLE 返回该状态；链表为空返回 JC_LL__ALREADY_EMPTY；index 越界返回 JC_LL__INDEX_OUT_OF_BOUNDS；拥有模式下先销毁内容再摘链释放结点**<br>
#### *接口行为：*<br>
1. 检查顺序：**status** → 是否为空 → **index**
2. `toIndexNode` 定位结点
3. `deleteNode`：拥有模式下 `del(data)`，再 `free(data)`，摘链，`free(node)`
4. `count--`
5. 时间复杂度 O(N)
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
> 此为库对外接口，返回第一个数据结点<br>
**注意：list 为 NULL 时返回 NULL 并把 *status 置为 JC_LL__NULL；没有哨兵结点置为 JC_LL__NULL_HEADER；链表为空置为 JC_LL__ALREADY_EMPTY；status 允许传 NULL**<br>
#### *接口行为：*<br>
1. 依次检查 **list**、**header**、**count**
2. 成功时 `*status` 为 **JC_LL__SUCCESSFUL_OP**，返回 `header->next`
3. 空链表**不返回哨兵结点**，而是返回 NULL 并把状态置为 **ALREADY_EMPTY**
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
> 此为库对外接口，返回最后一个数据结点<br>
**注意：错误码与 jcll_firstNode 一致；成功时返回 header->prior**<br>
#### *接口行为：*<br>
1. 依次检查 **list**、**header**、**count**
2. 成功时 `*status` 为 **JC_LL__SUCCESSFUL_OP**，返回 `header->prior`
3. 空链表返回 NULL 并把状态置为 **ALREADY_EMPTY**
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
> 此为库对外接口，返回当前结点的后继<br>
**注意：node 为 NULL 返回 NULL 并把状态置为 JC_LL__NULL_NODE；node 已脱离链表（owner 为 NULL）置为 JC_LL__NULL_OWNER_LIST；**这个函数会环绕**——最后一个结点的后继是第一个数据结点，不是哨兵**<br>
#### *接口行为：*<br>
1. 检查 **node** 与 **owner**
2. 取 `node->next`
3. 若结果是哨兵结点，则改为 `header->next`，所以遍历会回到第一个数据结点
4. 单结点链表时 `next` 返回它自己
5. 遍历时要么计数，要么记住起点，否则会死循环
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
> 此为库对外接口，返回当前结点的前驱<br>
**注意：错误码与 jcll_next 一致；**同样环绕**——第一个数据结点的前驱是最后一个数据结点**<br>
#### *接口行为：*<br>
1. 检查 **node** 与 **owner**
2. 取 `node->prior`
3. 若结果是哨兵结点，则改为 `header->prior`
4. 单结点链表时 `prev` 返回它自己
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
> 此为库对外接口，通过结点取内容，语义同 jcll_getAt<br>
**注意：node 为 NULL 返回 JC_LL__NULL_NODE；已脱离链表返回 JC_LL__NULL_OWNER_LIST；是哨兵结点返回 JC_LL__IS_HEADER；两个出参都为 NULL 返回 JC_LL__NULL_RECEIVER**<br>
#### *接口行为：*<br>
1. 检查顺序：**node** → **owner** → 是否哨兵 → 两个出参
2. 后续逻辑与 **jcll_getAt** 相同（NULL 内容清零、拥有模式走 clone）
3. 元素类型从 `owner->typeSize` 推断，不需要额外传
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
> 此为库对外接口，通过结点设置内容，语义同 jcll_setAt<br>
**注意：node 为 NULL 返回 JC_LL__NULL_NODE；已脱离链表返回 JC_LL__NULL_OWNER_LIST；是哨兵结点返回 JC_LL__IS_HEADER；content 为 NULL 表示清空该结点内容**<br>
#### *接口行为：*<br>
1. 检查顺序：**node** → **owner** → 是否哨兵
2. **content** 为 **NULL**：释放旧内容（拥有模式先调 `del`），`data` 置 **NULL**
3. 非 **NULL**：新块浅拷贝 → 拥有模式 `clone` → 成功后才替换旧内容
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
> 此为库对外接口，把结点从它所在的链表上移除并释放<br>
**注意：node 为 NULL 返回 JC_LL__NULL_NODE；已脱离链表返回 JC_LL__NULL_OWNER_LIST；是哨兵结点返回 JC_LL__IS_HEADER；移除后 node 指针立即失效；拥有模式下调用 delete 回调**<br>
#### *接口行为：*<br>
1. 检查 **node**、**owner**、是否哨兵
2. 先记下 `owner`，再调用 `deleteNode`（内容销毁 + 摘链 + 释放结点）
3. 最后 `count--`
4. 调用后不要再使用 `node`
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
> 此为库对外接口，销毁一个**已经脱离链表**的结点<br>
**注意：node 为 NULL 返回 JC_LL__NULL_NODE；结点仍然挂在链表上（owner 非 NULL）返回 JC_LL__NODE_ON_LIST；delFn 允许为 NULL；调用方需自行保证 delFn 与结点内容匹配**<br>
#### *接口行为：*<br>
1. 检查 **node**，再检查是否已脱离
2. `delFn` 非 **NULL** 且内容非 **NULL** 时调用它
3. `free(data)` 与 `free(node)`
4. 与 **jcll_removeOf** 的区别：这个只处理游离结点，不碰 `count`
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
> 此为库对外接口，把结点从链表上摘下，但**不释放**，交给调用方<br>
**注意：node 为 NULL 返回 JC_LL__NULL_NODE；已经脱离链表时直接返回 JC_LL__SUCCESSFUL_OP；是哨兵结点返回 JC_LL__IS_HEADER；成功后 node->owner 为 NULL，调用方最终要用 jcll_deleteNode 释放**<br>
#### *接口行为：*<br>
1. 检查 **node**
2. 已脱离（`owner == NULL`）时幂等返回成功
3. 是哨兵返回 **JC_LL__IS_HEADER**
4. 否者摘链、`owner` 置 **NULL**、`count--`
5. 结点内容保持原样，不调用 `del`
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
> 此为库对外接口，把一个游离结点挂回链表指定位置<br>
**注意：list 为 NULL 返回 JC_LL__NULL；node 为 NULL 返回 JC_LL__NULL_NODE；实例状态不是 JC_LL__AVAILABLE 返回该状态；node 已属于**另一个**链表返回 JC_LL__NODE_ON_LIST；node 已经属于 `list` 时直接返回 JC_LL__SUCCESSFUL_OP；index 大于 count 返回 JC_LL__INDEX_OUT_OF_BOUNDS**<br>
#### *接口行为：*<br>
1. 检查顺序：**list** → **node** → **status**
2. `node->owner` 非 **NULL** 时：等于 **list** 返回成功，否则返回 **JC_LL__NODE_ON_LIST**
3. 检查 **index**（`index <= count`）
4. `node->owner = list`，`toIndexNode` 定位后挂到目标结点之前
5. `count++`
6. 类型大小不会重新检查，调用方必须保证结点内容与链表 `typeSize` 一致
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


