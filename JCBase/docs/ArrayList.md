# ArrayList
## 其他语言md
### English
[ArrayList.md English version](ArrayList_EN.md)

## 概述

ArrayList 是建立在连续内存上的动态数组：元素按 `typeSize` 逐字节内联存放，顺序访问的缓存命中率接近原生数组。

容器只负责"搬运字节"，不理解元素内部的结构。因此元素一旦持有需要释放的资源（比如内部指针），就必须先明确一件事：**这份资源归谁管**。为此提供两种模式：

| 模式 | 开启方式 | 容器拥有的东西 | 元素内部资源归谁 |
|---|---|---|---|
| 字节模式（默认） | 标签不含 `JC_AL_FLAG_OWN_ELEMENT` | 仅 `data` 缓冲区 | 调用方 |
| 拥有模式 | 传入 `clone` / `delete` 回调 | 缓冲区 + 每个元素深拷贝出的资源 | 容器 |

**字节模式**下，容器只是字节的临时存放处。元素里的指针与调用方共享，容器既不深拷贝也不释放。要求调用方在容器存活期间保证被指向的内存有效。

**拥有模式**下，容器在元素进入时深拷贝、离开时释放，调用方只需提供"怎么拷、怎么放"。

## 标签（flags）

```c
#define JC_AL_FLAG_AUTO_SHRINK (1 << 0)
#define JC_AL_FLAG_OWN_ELEMENT (1 << 1)
```

- **`JC_AL_FLAG_AUTO_SHRINK`** —— 元素数量降到容量的 25% 以下时自动缩容，每次缩一半，容量不低于 8。25% 的阈值配合一半的缩幅构成迟滞区，避免在临界点反复扩缩。
- **`JC_AL_FLAG_OWN_ELEMENT`** —— 容器拥有元素内容，元素进出容器时调用 `clone` / `delete`。构造时必须同时提供两个回调，缺一个会返回 `JC_AL__NO_CALLBACK` 并自动清除该标签。

运行期通过 `jcal_addFlags` 追加标签、`jcal_clearFlags` 清除标签。

## 回调契约

```c
typedef int  (*jcal_cloneFn)(void* dst, const void* src);
typedef void (*jcal_deleteFn)(void* elem);
```

**`clone`**

- 把 `src` 所指元素的内容复制到 `dst`，`dst` 的内存由容器提供
- **必须写满 `typeSize` 个字节**。容器在中间插入时会先 `memmove`，目标槽位上可能残留旧字节，只写部分字段会把旧值混进新元素
- 返回 `JC_AL__SUCCESSFUL_OP` 表示成功，其他值视为失败
- **失败时必须自行回收已经分配的资源**。容器不知道该清理什么，它只会在失败时保持数组不变

**`delete`**

- 释放元素内部持有的资源
- **不要释放 `elem` 本身**，那块内存属于容器

**调用时机**

| 时机 | clone | delete |
|---|---|---|
| `pushBack` / `pushFront` / `insertAt` | ✅ 新元素 | — |
| `setAt` | ✅ 新元素 | ✅ 被替换的旧元素 |
| `removeAt` / `popBack` / `popFront` | — | ✅ 被移除的那个 |
| `clear` / `jcal_delete` | — | ✅ 全部元素 |
| 扩容 `realloc`、`memmove` 搬移 | ❌ | ❌ |

最后一行必须遵守：容器内部搬移既不产生新元素、也不销毁旧元素，所有权随字节一起移动。在那里调用任何回调都会造成重复分配或重复释放。

## 接口介绍

> jc_ArrayList jcal_inner_new(size_t sizeType, unsigned int flags, jcal_cloneFn clone, jcal_deleteFn del)
```text
内部构造接口，创建带状态的空实例
注意：sizeType 为 0 时状态为 JC_AL__INVALID_TYPE_SIZE；flags 含 JC_AL_FLAG_OWN_ELEMENT 但 clone 或 del 为 NULL 时状态为 JC_AL__NO_CALLBACK，并自动清除该标签；返回的实例需通过 jcal_delete 释放
```
> jcal_newOf(type)
```text
推荐宏，等价于 jcal_inner_new(sizeof(type), 0, NULL, NULL)
注意：字节模式，元素按字节拷贝，不深拷贝也不释放内部资源
```
> jcal_newOfWithFlags(type, flags)
```text
推荐宏，创建带指定标签的实例，不提供回调
注意：只适合纯字节标签；若要开启 JC_AL_FLAG_OWN_ELEMENT，请用 jcal_newOfOwnElement，否则构造时标签会被清除并返回 JC_AL__NO_CALLBACK
```
> jcal_newOfAutoShrink(type)
```text
推荐宏，创建开启了自动缩容的字节模式实例
```
> jcal_newOfOwnElement(type, cloneFn, deleteFn)
```text
推荐宏，创建拥有模式的实例，必须提供 clone 与 delete 两个回调
注意：任一回调为 NULL 时构造失败并返回 JC_AL__NO_CALLBACK 状态；clone 失败时须自行清理已分配资源
```
> unsigned int jcal_getFlags(const jc_ArrayList list)
```text
返回实例当前的标签（位掩码）
注意：传入 NULL 返回 0
```
> int jcal_addFlags(jc_ArrayList list, unsigned int flags)
```text
在现有标签上追加标志位（list->flags |= flags）
注意：只增不减；传入 NULL 返回 JC_AL__NULL
```
> int jcal_clearFlags(jc_ArrayList list, unsigned int flags)
```text
清除指定的标志位（list->flags &= ~flags），其余位不受影响
注意：清除 JC_AL_FLAG_OWN_ELEMENT 等同于容器放弃元素所有权——此后析构不再调用 delete 回调，容器中已有元素的内部资源需由调用方自行释放
```
> int jcal_setCallback(jc_ArrayList list, jcal_cloneFn cloneFn, jcal_deleteFn deleteFn)
```text
替换实例当前的两个回调
注意：实例必须已开启 JC_AL_FLAG_OWN_ELEMENT，否则返回 JC_AL__NOT_CALLBACK；任一参数为 NULL 返回 JC_AL__NO_CALLBACK；运行期更换回调后，容器中已存在的元素仍由旧回调分配，需由调用方保证新旧回调在分配方式上兼容
```
> void jcal_delete(jc_ArrayList list)
```text
释放实例
注意：传入 NULL 不会崩溃；拥有模式下先对全部元素调用 delete 回调，再释放缓冲区与实例；字节模式下只释放缓冲区，不处理元素内部资源
```
> size_t jcal_getLength(const jc_ArrayList list)
```text
返回当前元素数量
注意：传入 NULL 或 data 为 NULL 时返回 0
```
> size_t jcal_getMaxLength(const jc_ArrayList list)
```text
返回当前最大容量
注意：传入 NULL 返回 0
```
> int jcal_getStatus(const jc_ArrayList list)
```text
返回实例当前状态码
注意：传入 NULL 返回 JC_AL__NULL
```
> int jcal_setMaxLength(jc_ArrayList list, size_t count)
```text
强制设置最大容量
注意：count 小于当前元素数量时返回 JC_AL__CAPACITY_LESS_THAN_MIN；count 为 0 会释放底层内存；缩容只搬移字节，不触发元素回调
```
> int jcal_reserve(jc_ArrayList list, size_t capacity)
```text
预分配容量（只扩不缩）
注意：capacity 小于等于当前容量时直接返回成功且不做任何操作；扩容只搬移字节，不触发元素回调
```
> int jcal_clear(jc_ArrayList list)
```text
销毁所有元素，保留容量（语义同 std::vector::clear）
注意：拥有模式下对每个元素调用 delete 回调；字节模式下仅把 count 置 0，元素内部资源仍需调用方自行处理
```
> int jcal_shrinkToFit(const jc_ArrayList list)
```text
把容量缩到刚好容纳当前元素
注意：元素为 0 时释放底层内存；缩容只搬移字节，不触发元素回调
```
> int jcal_getAt(const JC_ArrayList* const list, size_t index, void* copyOut, void** addrOut)
```text
取元素，提供两种语义，至少给出一个出参
  copyOut  值语义：把元素内容写到你提供的内存里
  addrOut  地址语义：把元素在容器内的地址写给你
注意：
  - 两个出参都为 NULL 返回 JC_AL__NULL_RECEIVER
  - copyOut 在字节模式走 memcpy；在拥有模式走 clone，得到独立副本，调用方负责用 delete 回调释放
  - addrOut 在字节模式下可读可写，可直接就地清理（释放内部指针后置 NULL）
  - addrOut 在拥有模式下应作为只读视图：替换或释放其中的指针，会与容器析构时的 delete 回调冲突
  - 容器扩容后，先前取得的地址全部失效
  - 内部先完成 copyOut 再写 addrOut，clone 失败时两个出参都保持调用前的值
```
> int jcal_setAt(JC_ArrayList* const list, size_t index, const void* const content)
```text
替换指定位置的元素
注意：content 不能为 NULL；拥有模式下先把新内容 clone 到临时缓冲，成功后才释放旧元素并写入，clone 失败时容器保持原样
```
> int jcal_pushBack(JC_ArrayList* const list, const void* const content)
```text
在尾部追加元素
注意：必要时自动扩容；content 不能为 NULL；content 允许指向容器自身的元素，内部会先复制再扩容，不会因此悬空
```
> int jcal_pushFront(JC_ArrayList* const list, const void* const content)
```text
在头部插入元素
注意：时间复杂度 O(N)；content 不能为 NULL
```
> int jcal_insertAt(JC_ArrayList* const list, const void* const content, size_t index)
```text
在指定下标处插入元素
注意：index 可以等于当前元素数量（等价于尾插）；index 大于 count 返回 JC_AL__INDEX_OUT_OF_BOUNDS；时间复杂度 O(N)；content 指向容器自身时内部会先复制
```
> int jcal_popBack(JC_ArrayList* const list)
```text
移除尾部元素
注意：拥有模式下对被移除元素调用 delete 回调；开启自动缩容时会触发缩容；实例已空返回 JC_AL__ALREADY_EMPTY
```
> int jcal_popFront(JC_ArrayList* const list)
```text
移除头部元素
注意：时间复杂度 O(N)；拥有模式下对被移除元素调用 delete 回调；实例已空返回 JC_AL__ALREADY_EMPTY
```
> int jcal_removeAt(JC_ArrayList* const list, size_t index)
```text
移除指定下标的元素
注意：先销毁被移除元素，再搬移后续元素；index 越界返回 JC_AL__INDEX_OUT_OF_BOUNDS；开启自动缩容时会触发缩容；时间复杂度 O(N)
```
> const char* jcal_statusToCharArray(int status)
```text
返回状态码对应的可读字符串
注意：返回的是静态字符串，调用者无需也不应释放
```
