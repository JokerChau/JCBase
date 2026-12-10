# ArrayList
## 其他语言md
### English
[ArrayList.md English version](ArrayList_EN.md)
## 概述

ArrayList 是建立在连续内存上的动态数组：元素按 `typeSize` 逐字节内联存放。容器只负责“搬运字节”，不理解元素内部结构，因此资源归谁管由 `JC_AL_FLAG_OWN_ELEMENT` 决定。

## 标签（flags）

```c
#define JC_AL_FLAG_AUTO_SHRINK (1 << 0)
#define JC_AL_FLAG_OWN_ELEMENT (1 << 1)
```

- **`JC_AL_FLAG_AUTO_SHRINK`** —— 元素数量降到容量的 25% 以下时自动缩容，每次缩一半，容量不低于 8
- **`JC_AL_FLAG_OWN_ELEMENT`** —— 容器拥有元素内容，元素进出容器时调用 `clone` / `delete` 回调；构造时必须同时提供两个回调

## 回调契约

```c
typedef int (*jcal_cloneFn)(void* elem);
typedef void (*jcal_deleteFn)(void* elem);
```

**`clone`**

- 容器会先把源元素按字节**浅拷贝**到 `elem` 所指的缓冲区，再调用 `clone`
- `clone` 的职责是**原地深化**：把 `elem` 里的指针成员换成自己分配、自己拥有的副本
- 回调里拿不到源元素地址，需要的信息都在 `elem` 的浅拷贝里
- 返回 **0** 表示成功，其他值视为失败
- 失败时必须自行回收已经分配的资源

**`delete`**

- 释放元素内部持有的资源
- **不要释放 `elem` 本身**，那块内存属于容器

## 接口使用方式

### jc_ArrayList jcal_inner_new(size_t sizeType, unsigned int flags, jcal_cloneFn clone, jcal_deleteFn del)
> 此为库内部构造接口，创建带状态的空实例<br>
**注意：sizeType 为 0 时状态为 JC_AL__INVALID_TYPE_SIZE；flags 含 JC_AL_FLAG_OWN_ELEMENT 但 clone 或 del 为 NULL 时状态为 JC_AL__NO_CALLBACK 并自动清除该标签；实例本身分配失败返回 NULL；返回的实例需通过 jcal_delete 释放**<br>
#### *接口行为：*<br>
1. 实例本体的 `malloc` 失败返回 **NULL**
2. `sizeType == 0` 时状态为 **JC_AL__INVALID_TYPE_SIZE**，其余字段照常初始化
3. 带 **OWN_ELEMENT** 但缺任一回调时，状态为 **JC_AL__NO_CALLBACK** 且清掉该标签
4. 初始时 `data` 为 **NULL**、`count` 为 **0**、`maxCount` 为 **0**
5. 推荐用宏创建：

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
> 此为库对外接口，返回实例当前的标签位掩码<br>
**注意：传入 NULL 返回 0**<br>
#### *接口行为：*<br>
1. **list** 为 **NULL** 返回 **0**
2. 否则返回 `list->flags`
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
> 此为库对外接口，在现有标签上追加标志位<br>
**注意：list 为 NULL 返回 JC_AL__NULL；实例状态不是 JC_AL__AVAILABLE 返回该状态；追加 JC_AL_FLAG_OWN_ELEMENT 但实例没有 callback 时返回 JC_AL__NO_CALLBACK 且不修改标签**<br>
#### *接口行为：*<br>
1. 先检查 **list**，再检查 **status**
2. 追加 **OWN_ELEMENT** 时要求 `clone` 与 `del` 都非 **NULL**
3. 通过后执行 `flags |=`
4. 注意：对**已有元素**的实例追加上 **OWN_ELEMENT** 不会补做深拷贝，这些元素在析构时会被当作“拥有”处理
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
> 此为库对外接口，清除指定标志位<br>
**注意：list 为 NULL 返回 JC_AL__NULL；清除 JC_AL_FLAG_OWN_ELEMENT 等同于容器放弃元素所有权，已有元素的内部资源不再由 delete 释放**<br>
#### *接口行为：*<br>
1. **list** 为 **NULL** 返回 **JC_AL__NULL**
2. 否则执行 `flags &= ~flags`
3. 清掉 **OWN_ELEMENT** 后不会对已有元素做任何补偿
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
> 此为库对外接口，替换实例当前的一对回调<br>
**注意：list 为 NULL 返回 JC_AL__NULL；实例未开启 JC_AL_FLAG_OWN_ELEMENT 返回 JC_AL__NOT_CALLBACK；任一回调为 NULL 返回 JC_AL__NO_CALLBACK；运行期换回调后，已有元素仍由旧回调分配，需保证新旧回调在分配方式上兼容**<br>
#### *接口行为：*<br>
1. 检查顺序：**list** → 是否开启 **OWN_ELEMENT** → 两个回调是否非 **NULL**
2. 成功时直接替换 `clone` 与 `del`
3. 不会对已有元素重新调用回调
```C
#include "JC_ArrayList.h"

/* 原地深化：elem 里已经有一份浅拷贝，这里换成自己的副本。
 * int 没有内部指针，直接什么都不做即可。 */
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
> 此为库对外接口，无返回值，释放实例<br>
**注意：传入 NULL 不会崩溃；拥有模式下先对全部元素调用 delete 回调，再释放缓冲区与实例；字节模式下只释放缓冲区**<br>
#### *接口行为：*<br>
1. **list** 为 **NULL** 直接返回
2. 开启 **OWN_ELEMENT** 时对 `[0, count)` 的每个元素调用 `del`
3. 释放 `data`（可能为 **NULL**），再释放实例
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
> 此为库对外接口，返回当前元素数量<br>
**注意：传入 NULL 或 data 为 NULL 时返回 0**<br>
#### *接口行为：*<br>
1. **list** 为 **NULL** 或 `data` 为 **NULL** 时返回 **0**
2. 否则返回 `count`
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
> 此为库对外接口，返回当前最大容量（可容纳的元素个数，不是字节数）<br>
**注意：传入 NULL 返回 0；容量按元素个数计，不是按字节**<br>
#### *接口行为：*<br>
1. **list** 为 **NULL** 返回 **0**
2. 否则返回 `maxCount`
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
> 此为库对外接口，返回实例当前状态码<br>
**注意：传入 NULL 返回 JC_AL__NULL**<br>
#### *接口行为：*<br>
1. **list** 为 **NULL** 返回 **JC_AL__NULL**
2. 否则返回 `status`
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
> 此为库对外接口，强制设置最大容量<br>
**注意：list 为 NULL 返回 JC_AL__NULL；实例状态不是 JC_AL__AVAILABLE 返回该状态；count 小于当前元素数量返回 JC_AL__CAPACITY_LESS_THAN_MIN；count * typeSize 溢出返回 JC_AL__COUNT_TOO_LARGE；count 为 0 会释放底层内存并把 data 置 NULL；缩容只搬移字节，不触发元素回调**<br>
#### *接口行为：*<br>
1. 检查顺序：**list** → **status** → `count < list->count` → 溢出
2. `count == 0` 时 `free(data)`、`data = NULL`、`maxCount = 0`，返回成功
3. `count == maxCount` 时不做事，返回成功
4. 否则 `realloc` 到 `count * typeSize`，失败返回 **JC_AL__REALLOCATION_FAILED**
5. `realloc` 缩小容量同样只搬字节，不调用回调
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
> 此为库对外接口，销毁所有元素并保留容量（语义同 std::vector::clear）<br>
**注意：list 为 NULL 返回 JC_AL__NULL；拥有模式下对每个元素调用 delete 回调；字节模式下只把 count 置 0；不释放缓冲区**<br>
#### *接口行为：*<br>
1. 检查 **list** 与 **status**
2. 开启 **OWN_ELEMENT** 时对 `[0, count)` 调用 `del`
3. 把 `count` 置 **0**，`data` 与 `maxCount` 保持不变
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
> 此为库对外接口，把容量缩到刚好容纳当前元素<br>
**注意：list 为 NULL 返回 JC_AL__NULL；实例状态不是 JC_AL__AVAILABLE 返回该状态；data 为 NULL 时直接成功；元素为 0 时释放底层内存；缩容只搬移字节，不触发元素回调**<br>
#### *接口行为：*<br>
1. 检查 **list** 与 **status**
2. `data == NULL` 或 `maxCount == count` 时直接成功
3. `count == 0` 时 `free(data)`、`data = NULL`、`maxCount = 0`
4. 否则 `realloc` 到 `count * typeSize`，失败返回 **JC_AL__REALLOCATION_FAILED**
5. 全程不调用回调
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
> 此为库对外接口，预分配容量（只扩不缩）<br>
**注意：list 为 NULL 返回 JC_AL__NULL；实例状态不是 JC_AL__AVAILABLE 返回该状态；capacity 小于等于当前容量时直接成功；capacity * typeSize 溢出返回 JC_AL__COUNT_TOO_LARGE；扩容只搬移字节，不触发元素回调**<br>
#### *接口行为：*<br>
1. 检查 **list** 与 **status**
2. `capacity <= maxCount` 时不做事，返回成功
3. 溢出检查后 `realloc`，失败返回 **JC_AL__REALLOCATION_FAILED**
4. 成功时更新 `data` 与 `maxCount`，`count` 不变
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
> 此为库对外接口，取元素，提供两种语义，至少给出一个出参<br>
**注意：list 为 NULL 返回 JC_AL__NULL；实例状态不是 JC_AL__AVAILABLE 返回该状态；两个出参都为 NULL 返回 JC_AL__NULL_RECEIVER；index 越界返回 JC_AL__INDEX_OUT_OF_BOUNDS；copyOut 在字节模式走 memcpy，在拥有模式走 clone 并得到独立副本，调用方负责用 delete 回调释放；addrOut 在字节模式下可读可写，拥有模式下应作为只读视图**<br>
#### *接口行为：*<br>
1. 检查顺序：**list** → **status** → 两个出参 → **index**
2. `copyOut` 分支：字节模式 `memcpy`；拥有模式先 `malloc` 临时块、`memcpy`、`clone`，失败时释放临时块并原样返回 `clone` 的错误码
3. `addrOut` 分支：写入元素在容器内的地址
4. 容器扩容后，先前取得的地址全部失效
5. 内部先完成 `copyOut` 再写 `addrOut`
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
> 此为库对外接口，替换指定位置的元素<br>
**注意：list 为 NULL 返回 JC_AL__NULL；实例状态不是 JC_AL__AVAILABLE 返回该状态；content 为 NULL 返回 JC_AL__NULL_CONTENT；index 越界返回 JC_AL__INDEX_OUT_OF_BOUNDS；拥有模式下先把新内容 clone 到临时块，成功后才释放旧元素并写入，clone 失败时容器保持原样**<br>
#### *接口行为：*<br>
1. 检查顺序：**list** → **status** → **content** → **index**
2. 字节模式直接 `memcpy` 覆盖
3. 拥有模式：`malloc` 临时块 → `memcpy` → `clone`；失败时释放临时块并原样返回错误码
4. `clone` 成功后才调用 `del` 释放旧元素，再把临时块内容搬进槽位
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
> 此为库对外接口，在尾部追加元素<br>
**注意：等价于 jcal_insertAt(list, content, list->count)；content 不能为 NULL；必要时自动扩容**<br>
#### *接口行为：*<br>
1. 先做与 **insertAt** 相同的参数和状态检查
2. 以 `list->count` 作为插入位置
3. content 指向容器自身时内部会先复制，不会因此悬空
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
> 此为库对外接口，在头部插入元素<br>
**注意：等价于 jcal_insertAt(list, content, 0)；时间复杂度 O(N)；content 不能为 NULL**<br>
#### *接口行为：*<br>
1. 与 **insertAt** 相同的检查
2. 以 **0** 作为插入位置
3. 已有元素整体后移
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
> 此为库对外接口，在指定下标处插入元素<br>
**注意：list 为 NULL 返回 JC_AL__NULL；实例状态不是 JC_AL__AVAILABLE 返回该状态；content 为 NULL 返回 JC_AL__NULL_CONTENT；index 大于 count 返回 JC_AL__INDEX_OUT_OF_BOUNDS；index 等于 count 等价于尾插；扩容失败返回 JC_AL__REALLOCATION_FAILED；content 指向容器自身时内部会先复制**<br>
#### *接口行为：*<br>
1. 检查顺序：**list** → **status** → **content** → **index**
2. `alPointsInside` 判断 content 是否指向容器存储区，是则先 `malloc` 一份副本
3. `alGrow` 按需扩容，失败直接返回
4. 尾插：`memcpy` 进槽位；拥有模式下再对槽位 `clone`，失败时把槽位清零并返回错误码
5. 中间插入：字节模式 `memmove` 腾位后 `memcpy`；拥有模式先把内容 `clone` 到临时块，成功后才 `memmove` 并搬进数组
6. 成功后 `count++`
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
> 此为库对外接口，移除尾部元素<br>
**注意：实例为空返回 JC_AL__ALREADY_EMPTY；拥有模式下对被移除元素调用 delete 回调；开启自动缩容时会触发缩容**<br>
#### *接口行为：*<br>
1. 检查 **list** 与 **status**
2. `count == 0` 时返回 **JC_AL__ALREADY_EMPTY**
3. 等价于 `jcal_removeAt(list, count - 1)`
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
> 此为库对外接口，移除头部元素<br>
**注意：时间复杂度 O(N)；实例为空返回 JC_AL__ALREADY_EMPTY；拥有模式下对被移除元素调用 delete 回调；开启自动缩容时会触发缩容**<br>
#### *接口行为：*<br>
1. 检查 **list** 与 **status**
2. `count == 0` 时返回 **JC_AL__ALREADY_EMPTY**
3. 等价于 `jcal_removeAt(list, 0)`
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
> 此为库对外接口，移除指定下标的元素<br>
**注意：list 为 NULL 返回 JC_AL__NULL；实例状态不是 JC_AL__AVAILABLE 返回该状态；实例为空返回 JC_AL__ALREADY_EMPTY；index 越界返回 JC_AL__INDEX_OUT_OF_BOUNDS；拥有模式下先销毁被移除元素，再搬移后续元素；开启自动缩容时会触发缩容**<br>
#### *接口行为：*<br>
1. 检查顺序：**list** → **status** → 是否为空 → **index**
2. 先对目标元素调用 **delete** 回调（拥有模式）
3. 若后面还有元素，`memmove` 把后续元素整体前移
4. `count--`
5. 若开启 **AUTO_SHRINK**，调用 `alShrink` 视情况缩容
6. 时间复杂度 O(N)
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
> 此为库对外接口，返回状态码对应的可读字符串<br>
**注意：返回的是静态字符串，调用者无需也不应释放；未知状态返回 "unknown status"**<br>
#### *接口行为：*<br>
1. 把 `JC_ArrayListStatus` 的每个枚举值翻译成英文描述
2. 不在枚举范围内的值返回 **"unknown status"**
3. 返回的指针始终非 NULL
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
