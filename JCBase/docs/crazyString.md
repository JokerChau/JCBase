# crazyString
## 其他语言md
### English
[crazyString.md English version](crazyString_EN.md)

## 处理原则

### 1. 两条总原则

1. 对 NULL 实例、C 类型限制和硬件限制妥协：`length` 由库携带；可能影响 `length` 的库函数会保证 `length` 的准确性，唯一例外是调用方通过 `ptrAt`（或强转 `view`）直接修改 buffer。
2. 优先级：**string 语义 → buffer 语义 → 标准库实现 → 语言设计**。

对应 C 文件开头的三条解释：

- 解释 1：NULL 实例返回 NULL；C 类型超限时不做出更改；内存分配失败等硬件限制下不进行操作；非 API 直接操作实例内容可能造成意外结果。
- 解释 2：string 指从头部到 `len` 的 `[0, len]` 区间及其记录的长度；buffer 指从头部到 `cap` 的 `[0, cap)` 区间及其记录的容量。
- 解释 3：若违背上述所有解释，则依照标准库实现或语言设计实施（通常是未定义行为）。

### 2. string 与 buffer

- **string**：`[0, len]`，其中 `buffer[len] == '\0'`；`len` 是 C 字符串长度，不含结尾 `'\0'`。
- **buffer**：`[0, cap)`，即整个分配区；`cap` 是字节容量，包含结尾 `'\0'`。
- **残留区**：`(len, cap)`，不属于字符串内容，不保证有意义；`clone` 会复制它，`shrinkToFit` 会丢弃它，部分接口会写到它。
- 正常操作按 string 语义解释；当索引落在 `(len, cap)` 时按 buffer 语义解释（只改 buffer，`len` 可能不变）；当索引或长度超出 `cap` 时，按标准库/语言规则处理。

### 3. 失败处理

- 返回 `jc_czyString` 的函数：`str == NULL` 时返回 `NULL`；容量不足会尝试扩容，失败时原样返回；长度或加法溢出时原样返回或返回 `NULL`（见各接口）。
- 返回 `size_t` / `char` / `bool` 的查询函数：`str == NULL` 时分别返回 `0` / `'\0'` / `false`（`jccstr_equals`、`jccstr_equalsBytes` 的两个 NULL 例外见接口）。
- 分配失败不会留下“改了一半”的实例；修改类接口在扩容失败或溢出时保持原实例不变。

### 4. 长度不变量与例外

合法实例满足：

```text
len == strlen(buffer)
buffer[len] == '\0'
```

按设计，库内所有会修改内容的接口都应维护这个不变量。外部修改的例外是：

- `jccstr_ptrAt` 返回可写指针，调用方若写入 `'\0'`，`len` 不会自动更新；
- 强转 `jccstr_view` 的返回值并写入，也会破坏不变量。

另外，当前 `jccstr_setContent` 的实现尚未扫描 content 中的 `'\0'`，见其接口说明。

出现上述情况后，`len`、`equals`、`view` 等的行为由调用方负责；必要时用 `endAt` 等接口重新整理。

### 5. 区间与长度约定

- 所有 `from` / `to` 区间一律左闭右开：`[from, to)`。
- 所有 `from` / `length` 区间：`[from, from + length)`。
- `endAt(index)` 的 `index` 在 `index <= len` 时是终止符位置；`index > len` 时按 buffer 语义压缩 `[0, index)`。
- `content` 参数读取 `content[0]` 到 `content[length - 1]`，不读 `content[length]`；调用方必须保证这 `length` 字节可读。
- `cap` 是字节数，包含结尾 `'\0'`；内容最多可放 `cap - 1` 个字节。

## 使用方法

### 1. 创建与释放

```c
jc_czyString s = jccstr_newFrom("hello", 5);
if (!s) return 1;

jccstr_appendBytes(s, ", world", 7);
printf("%s\n", jccstr_view(s)); // hello, world

char* copy = jccstr_toCharArray(s);
if (copy) {
    /* use copy */
    free(copy);
}

jccstr_delete(s);
```

- `jccstr_new()`：空串，`cap = 1`。
- `jccstr_newWithSize(capacity)`：空串，`cap = capacity`；`capacity == 0` 返回 NULL。
- `jccstr_newFrom(content, length)`：从 content 拷贝 `length` 字节；若其中出现 `'\0'`，`len` 截断到第一个 `'\0'`；`cap = length + 1`。
- 所有实例用 `jccstr_delete` 释放；传 NULL 安全。

### 2. 读取

- `jccstr_view`：返回内部 buffer 的只读视图；不要修改、不要 free；实例修改、扩容或释放后指针可能失效。
- `jccstr_toCharArray`：返回一份以 `'\0'` 结尾的拷贝；调用方 free。
- `jccstr_len` / `jccstr_cap`：返回 `len` / `cap`。
- `jccstr_getAt`：按下标读一个字节。
- `jccstr_ptrAt`：返回 `buffer + index` 的可写指针；不检查边界。
- `jccstr_first`：返回首字节指针（即 `buffer`）；传 NULL 返回 NULL。
- `jccstr_last`：返回末字节指针（`buffer + len - 1`）；传 NULL 返回 NULL；空串时结果无意义，调用方需保证 `len > 0`。

### 3. 修改

- 单字节：`changeAt`。
- 范围覆盖：`changeFrom`。
- 截断：`endAt`、`clear`。
- 删除：`removeAt`、`removeRange`。
- 插入：`insertAt`、`insertBytes`。
- 整体替换：`setContent`。
- 原地反转：`reverse`（按字节反转，不按字符）。
- 追加：`appendBytes`、`append`。
- 拼接成新实例：`concat`。

修改类接口通常返回 `str` 本身，可链式调用。

### 4. 容量

- `reserve`：只增不减。
- `shrinkToFit`：收缩到 `len + 1`，丢弃残留。
- `reallocate`：直接设置 `cap`；`cap <= len` 时截断。

### 5. 比较

- `equals`：两个实例比较；两个 NULL 相等，一方 NULL 不等。
- `equalsBytes`：实例与 `content + length` 比较；两个 NULL 相等，一方 NULL 不等。
- `isEmpty`：`len == 0`（或实例为 NULL）为 true，与 `cap` 无关。
- `isBlank`：`[0, len)` 全为空白（或实例为 NULL、`len == 0`）为 true，不扫描残留区。
- `compare`：按 `strcmp` 语义比较内容，返回 -1 / 0 / 1；两个 NULL 相等。
- `compareBytes`：与 `content + length` 比较，按 `max(len, length)` 字节做 `memcmp`；越界由调用方保证。

### 6. 文件读写

- `read`：从 `FILE*` 读一行，行尾的 `\n` / `\r` 不进入内容；空行返回空实例，EOF 返回 NULL。
- `write`：把内容写入 `FILE*`，可选追加一个换行；成功返回 0，失败返回 -1。

## 接口行为

### 构造与析构

> jc_czyString jccstr_new(void)
```text
返回空实例：buffer 为 1 字节，len = 0，cap = 1，buffer[0] = '\0'。
分配失败返回 NULL；返回的实例需通过 jccstr_delete 释放。
```

> jc_czyString jccstr_newWithSize(size_t capacity)
```text
返回 cap = capacity 的空实例；capacity 包含结尾 '\0'。
capacity == 0 返回 NULL；分配失败返回 NULL。
buffer[0] = '\0'；[1, cap) 是未初始化残留。
```

> jc_czyString jccstr_newFrom(const char* content, size_t length)
```text
分配 length + 1 字节，拷贝 content 的前 length 字节，buffer[length] = '\0'，cap = length + 1。
再用 memchr(buffer, '\0', length) 找第一个 '\0'：找到则 len = 它的偏移，否则 len = length。
因此 content 前 length 字节中若有 '\0'，字符串会在第一个 '\0' 处截断；'\0' 之后的拷贝字节是残留。
content == NULL 或 length == SIZE_MAX 返回 NULL；content 至少要有 length 字节可读。
```

> void jccstr_delete(jc_czyString str)
```text
释放实例和内部 buffer；传入 NULL 不崩溃。
不要传入强转为 jc_czyString 的非实例指针。
```

### 视图与查询

> const char* jccstr_view(jc_czyString str)
```text
返回内部 buffer 的 const 视图；str == NULL 返回 NULL。
不要通过该指针修改内容，也不要 free；实例被修改、扩容或释放后指针可能失效。
```

> char* jccstr_toCharArray(jc_czyString str)
```text
返回一份以 '\0' 结尾的拷贝，调用方负责 free；str == NULL 或分配失败返回 NULL。
注意：当前实现按 cap 字节复制，并且多申请 1 字节；调用方只应依赖前 len + 1 字节，不要依赖其余内容。
```

> size_t jccstr_len(jc_czyString str)
```text
返回记录的 len（不含结尾 '\0'）；str == NULL 返回 0。
合法实例上 len == strlen(buffer)。
```

> size_t jccstr_cap(jc_czyString str)
```text
返回记录的 cap（字节数，包含结尾 '\0'）；str == NULL 返回 0。
内容最多可放 cap - 1 个字节。
```

> char* jccstr_ptrAt(jc_czyString str, size_t index)
```text
返回 buffer + index 的可写指针；str == NULL 返回 NULL。
不检查边界，调用方负责 index < cap。
通过它写 '\0' 不会更新 len；写残留区也不会影响字符串。
写入后若 len 与 strlen(buffer) 不一致，由调用方负责。
```

> char jccstr_getAt(jc_czyString str, size_t index)
```text
返回 buffer[index]；str == NULL 返回 '\0'。
不检查边界，调用方负责 index < cap。
```

### 修改

> jc_czyString jccstr_changeAt(jc_czyString str, size_t index, char content)
```text
str == NULL 返回 NULL；写 buffer[index] = content。
content == '\0' 且 index <= len：len 变为 index；index == len 时值不变。
content == '\0' 且 index > len：只写 buffer，len 不变。
content != '\0'：只改字节，len 不变；若 index >= len，可能覆盖终止符或写入残留。
调用方负责 index < cap。
```

> jc_czyString jccstr_changeFrom(jc_czyString str, size_t from, size_t length, const char* content)
```text
从 from 开始用 content 的前 length 字节覆盖原内容。
- from + length + 1 溢出：原样返回。
- 容量不足则扩容到 from + length + 1；失败原样返回。
- content 中若有 '\0'：若 from <= len，从 buffer + from 起在 length 字节内找第一个 '\0'，len = 该 '\0' 的绝对下标（即 from + n）；若 from > len，只写 buffer，不改 len。
- content 中若无 '\0'：若 from <= len 且 from + length > len，在 from + length 处补 '\0'，len = from + length；若 from + length <= len，len 不变；若 from > len，只写 buffer，不改 len。
总是拷贝完整的 length 字节；'\0' 之后的内容是残留。
content 必须非 NULL，且至少有 length 字节可读；content 不要指向 str->buffer（扩容后可能悬空）。
```

> jc_czyString jccstr_endAt(jc_czyString str, size_t index)
```text
str == NULL 返回 NULL。
- index <= len：buffer[index] = '\0'，len = index；这是普通截断，不清理前面的 '\0'（合法实例本来就没有）。
- index > len：按 buffer 语义压缩 [0, index)：把非 '\0' 字节依次前移，去掉其中的 '\0'；在压缩后的位置补 '\0'；len = 压缩后长度。index 之后的字节不动，作为残留。
index > len 用于把 len 之后手动写入的数据接回字符串；要求 index < cap，否则越界。
返回 str 本身。
```

> jc_czyString jccstr_clear(jc_czyString str)
```text
str == NULL 返回 NULL；buffer[0] = '\0'，len = 0，cap 不变，残留不动。
返回 str 本身。
```

> jc_czyString jccstr_removeAt(jc_czyString str, size_t index)
```text
str == NULL 返回 NULL。
- index == len：直接返回 str，不删除终止符。
- index < len：删除 index 处字符；[index + 1, len) 左移一位；len--；buffer[len] = '\0'。
- index > len：按 buffer 语义，把 [index + 1, cap) 左移一位，len 不变；要求 index < cap，否则越界。
正常使用是 index < len；index == len 不接受；index > len 只影响残留。
返回 str 本身。
```

> jc_czyString jccstr_removeRange(jc_czyString str, size_t from, size_t to)
```text
str == NULL 返回 NULL；删除左闭右开区间 [from, to)。
- from > len：按 buffer 语义；要求 from <= to <= cap；把 [to, cap) 左移到 from，len 不变，只影响残留。
- from <= len 且 to > len：把 from 设为新结尾（buffer[from] = '\0'，len = from），等价于删除到字符串末尾；to 的具体值不再使用。
- from <= len 且 to <= len：把 [to, len]（含终止符）左移到 from；len -= to - from。
- from == to 时为空区间，内容不变。
正常 string 语义要求 from <= to <= len；buffer 语义要求 from <= to <= cap。
返回 str 本身。
```

> jc_czyString jccstr_insertAt(jc_czyString str, size_t index, char content)
```text
str == NULL 返回 NULL；在下标 index 处插入一个字符。
- index > len：按 buffer 语义，直接 buffer[index] = content，不移动、不改 len；调用方负责 index < cap。
- index <= len：容量不足则扩容到 len + 2；把 [index, len]（含终止符）右移一位；buffer[index] = content；
  content == '\0' 时 len = index；content != '\0' 时 len++。
index == len 是边界：content 为 '\0' 时 len 不变，非 '\0' 时 len 加一。
返回 str 本身。
```

> jc_czyString jccstr_insertBytes(jc_czyString str, size_t index, const char* content, size_t length)
```text
str == NULL 返回 NULL；length == 0 返回 str；length > SIZE_MAX - len - 1 返回 str。
先 memchr(content, '\0', length) 得 n（第一个 '\0' 的偏移；没有则为 length）。
- index > len：按 buffer 语义；要求 index + length 可表示；容量不足则扩容到 index + length；直接拷贝 length 字节到 buffer + index；不移动、不改 len；content 中的 '\0' 不影响 len。
- index <= len：容量不足则扩容到 len + length + 1；把 [index, len)（不含终止符）右移到 index + length；拷贝完整 length 字节到 index；
  若 content 有 '\0'（n < length）：len = index + n，拷贝进来的 '\0' 成为终止符，其后的字节是残留；
  若 content 无 '\0'：len += length，并在 len 处补 '\0'。
content 必须非 NULL，且至少有 length 字节可读；content 不要指向 str->buffer（扩容后可能悬空）。
返回 str 本身。
```

> jc_czyString jccstr_setContent(jc_czyString str, const char* content, size_t length)
```text
str == NULL 返回 NULL；length == 0 返回 str；length == SIZE_MAX 返回 str。
容量不足（length >= cap）则扩容到 length + 1；失败原样返回。
拷贝 length 字节到 buffer[0, length)，buffer[length] = '\0'，len = length。
注意：当前实现不扫描 content 中的 '\0'，直接把 len 设为 length；若 content 内含 '\0'，len 会大于 strlen(buffer)，违反长度不变量。调用方应保证前 length 字节无 '\0'，或先用 memchr 截断 length。
content 必须非 NULL，且至少有 length 字节可读。
返回 str 本身。
```

> void jccstr_reverse(jc_czyString str)
```text
原地反转 [0, len) 的字节；str == NULL 或 len == 0 时什么都不做。
len、cap 和残留区都不变；返回 void。
按字节反转，不按字符/码点反转：UTF-8 多字节字符会被反转成非法序列。
```

### 容量

> jc_czyString jccstr_reserve(jc_czyString str, size_t totalCapacity)
```text
str == NULL 返回 NULL；cap < totalCapacity 时扩容到 totalCapacity；否则不变。
只增不减；扩容失败时保持原 cap；内容和残留不变。
返回 str 本身。
```

> jc_czyString jccstr_shrinkToFit(jc_czyString str)
```text
str == NULL 返回 NULL；realloc 到 len + 1；成功则丢弃 (len, cap) 的残留；失败保持原 cap。
内容和 len 不变；返回 str 本身。
```

> jc_czyString jccstr_reallocate(jc_czyString str, size_t capacity)
```text
str == NULL 返回 NULL；把 cap 设置为 capacity。
- 成功且 cap == capacity 且 len >= capacity：len = capacity - 1，buffer[len] = '\0'（截断）。
- capacity > len：内容不变，残留保留（realloc 可能移动 buffer）。
- capacity == 0：依赖 realloc 实现，可能释放 buffer；不要使用。
- 分配失败：cap 和内容不变。
返回 str 本身。
```

> jc_czyString jccstr_clone(jc_czyString str)
```text
str == NULL 或分配失败返回 NULL；malloc(cap)、memcpy(cap)，复制 len、cap 和残留。
返回的新实例需通过 jccstr_delete 释放。
```

### 追加与拼接

> jc_czyString jccstr_appendBytes(jc_czyString str, const char* content, size_t length)
```text
str == NULL 返回 NULL；length == 0 返回 str；长度溢出或扩容失败返回 str。
容量不足则扩容到 len + length + 1。
memchr(content, '\0', length) 得 want（第一个 '\0' 的偏移；没有则为 length）。
拷贝完整 length 字节到 buffer + len；len += want；buffer[len] = '\0'。
- content 无 '\0'：len = oldLen + length，末尾补 '\0'。
- content 有 '\0'：len = oldLen + n，拷贝进来的 '\0' 成为终止符；其后的字节是残留。
content 至少要有 length 字节可读；content 不要指向 str->buffer（扩容后可能悬空）。
返回 str 本身。
```

> jc_czyString jccstr_append(jc_czyString str, jc_czyString other)
```text
str == NULL 返回 NULL；other 必须非 NULL（当前实现未判空，传 NULL 会崩溃）；other->len == 0 返回 str。
长度溢出或扩容失败返回 str；容量不足则扩容到 oldLen + other->len + 1。
扩容后再取 src = (str == other) ? str->buffer : other->buffer；拷贝 other->len 字节到 buffer + oldLen；在 oldLen + addLen 处补 '\0'；从 oldLen 扫到第一个 '\0'，len = 该位置。
正常情况下（other 的 [0, len) 无 '\0'）：len = oldLen + addLen；允许自拼接；other 不变。
若 other 被 ptrAt 写坏（含内嵌 '\0'）：追加部分在第一个 '\0' 处截断，len 变小；后面的字节是残留。
只拷贝 other 的 [0, other->len)，不复制其残留。
返回 str 本身。
```

> jc_czyString jccstr_concat(jc_czyString a, jc_czyString b)
```text
a 或 b 为 NULL、长度溢出、分配失败返回 NULL。
新实例内容为 a 后接 b；a、b 不变。
新 cap = a->len + b->len + 1；新 len = a->len + b->len；末尾写 '\0'。
只拷贝 a、b 的 [0, len)，不复制它们的残留；结果是干净的新串。
依赖 a、b 的 len 准确；若其中含内嵌 '\0'（被 ptrAt 写坏），不会截断，结果可能 len > strlen。
返回的实例需通过 jccstr_delete 释放。
```

### 文件读写

> jc_czyString jccstr_readLine(FILE* file, bool skipRest)
```text
从 file 读取一行，返回新实例；行尾的 '\n' 或 '\r' 不会进入内容。
- file == NULL：返回 NULL。
- 内容为当前位置到 '\n'、到单独的 '\r'、或到 EOF 之前的字节；
  '\r\n' 作为一个行尾整体消耗；'\r' 后面若既不是 '\n' 也不是 EOF，该字符会被 ungetc 退回。
- 空行（立刻遇到行尾）返回 len == 0 的实例，不是 NULL。
- 一个字节都没读到就到达 EOF：返回 NULL（EOF 指示）；读取出错（ferror）同样返回 NULL。
- 缓冲区初始 cap = 200，按 2 倍扩容；扩容失败或容量溢出时返回已读到的部分：
  skipRest == true 时继续把该行剩余字节读到行尾或 EOF，skipRest == false 时把剩余部分留在文件里。
返回的实例需通过 jccstr_delete 释放；buffer 以 '\0' 结尾，len 不含行尾。
```

> int jccstr_write(const jc_czyString str, FILE* file, bool newLine)
```text
把 [0, len) 写入 file，不写终止符 '\0'。
- str == NULL 或 file == NULL：返回 -1。
- newLine == true 时再写一个 '\n'。
- 写入失败（fwrite 字节数不符、fputc 失败）返回 -1；成功返回 0。
```

### 比较

> bool jccstr_equals(jc_czyString self, jc_czyString obj)
```text
两个实例比较。
- self == obj（同一地址，含两个 NULL）：返回 true。
- 地址不同且一方为 NULL：返回 false。
- 都非 NULL：len 不等返回 false；否则 memcmp(self->buffer, obj->buffer, len) == 0。
按字节比较，不区分 locale；两个空串相等。
```

> bool jccstr_equalsBytes(jc_czyString self, const char* const content, size_t length)
```text
实例与 content 的前 length 字节比较。
- self 和 content 都为 NULL：返回 true。
- 只有一方为 NULL：返回 false。
- 都非 NULL：self->len != length 返回 false；否则 memcmp(self->buffer, content, length) == 0。
不使用地址比较；content 可以指向 self->buffer。
content 至少要有 length 字节可读；length == 0 时，self->len == 0 即返回 true。
```

> bool jccstr_isEmpty(jc_czyString str)
```text
判断实例的内容是否为空。
- str == NULL：返回 true。
- str->len == 0：返回 true。
- 其余情况返回 false。
只看 len，不看 cap，也不看 len 之后的残留区；len 为 0 而 cap 很大的实例同样返回 true。
```

> bool jccstr_isBlank(jc_czyString str)
```text
判断实例的 [0, len) 是否全部为空白字符。
- str == NULL：返回 true。
- len == 0：返回 true。
- 其余情况逐字节用 isspace 判断（实现会先转成 unsigned char 再传入）：
  遇到第一个非空白字节立即返回 false；全部为空白返回 true。
只看 [0, len)，不扫描残留区，也不会把结尾的 '\0' 当作内容；
判定依赖当前 locale 的 isspace：默认 C locale 下认定为空白的是空格、\t、\n、\v、\f、\r。
```

> int jccstr_compare(jc_czyString str, jc_czyString obj)
```text
按 strcmp 语义比较两个实例的内容（以 '\0' 结尾）。
- 两个都是 NULL：返回 0。
- 只有 str 为 NULL：返回 -1；只有 obj 为 NULL：返回 1。
- 其余情况：返回值归一化为 -1 / 0 / 1。
只比较内容，不看 len 之外的残留；两个空串相等。
若内容中被 ptrAt 写入了内嵌的 '\0'，strcmp 会在该处停止比较。
```

> int jccstr_compareBytes(jc_czyString self, const char* content, size_t length)
```text
把实例内容与 content 的前 length 字节比较。
- 两个都是 NULL：返回 0；只有 self 为 NULL：返回 -1；只有 content 为 NULL：返回 1。
- 其余情况：对 max(len, length) 字节做 memcmp，返回值归一化为 -1 / 0 / 1。
调用约定（越界由调用方负责）：
  - content 至少要提供 max(len, length) 字节可读；
  - length 不能超过 self->buffer 的实际容量 cap，否则会读越界。
正常情况下实例内容以 '\0' 结尾，较短一方会在终止符处与对方不同，于是得到“谁先到尾谁更小”的排序；
若双方在同一位置都是 '\0'，比较会继续深入 self 的残留区，结果取决于残留内容。
```

## 注意事项

1. `view` 的指针在修改、扩容或释放后失效；不要保存、不要 free。
2. `toCharArray` 返回堆内存，必须 free；当前实现会复制 cap 字节（含 len 之后的残留），第 cap+1 字节不承诺内容，调用方只应使用 `[0, len]`。
3. `ptrAt` 不检查边界，返回可写指针；写 `'\0'` 不会更新 `len`；写残留区不影响字符串；越界是未定义行为。
4. 所有 `content + length` 接口要求 content 至少有 `length` 字节可读；即使有提前的 `'\0'`，实现仍可能拷贝 `length` 字节以保留残留，所以不能只保证 `strlen + 1` 字节。
5. `content` 不要指向 `str->buffer`：扩容可能 realloc，源指针会悬空；`insertBytes` 明确禁止，其他 content 接口也建议遵守。
6. `setContent` 当前不扫描 content 的 `'\0'`，会直接把 `len` 设为 `length`；传入含 `'\0'` 的内容会破坏 `len == strlen`。
7. `append` 当前不判 `other == NULL`，传入 NULL 会崩溃。
8. `endAt(index > len)`、`removeAt(index > len)`、`insertAt(index > len)` 走 buffer 语义；要求索引小于 `cap`，否则是未定义行为。`removeRange(from > len)` 要求 `from <= to <= cap`。
9. `reallocate(0)` 依赖 realloc 实现，可能释放 buffer；不要使用。
10. `shrinkToFit` 会丢弃 `(len, cap)` 的残留；`clone` 会保留残留。
11. 所有区间都是左闭右开 `[from, to)` 或 `[from, from + length)`；`cap` 包含结尾 `'\0'`。
12. 失败时修改类接口通常原样返回，不提供状态码；需要判断是否成功时，比较修改前后的长度、容量或检查 NULL。
13. `compareBytes` 按 `max(len, length)` 字节比较：调用方必须保证 content 至少有这么多字节可读，且 `length` 不超过实例的 `cap`；越界由调用方负责。
