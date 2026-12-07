# JCBase 0.26.19 双份测试报告（test/double）

## 1. 范围与环境

- 被测代码：初次运行用 `JCBase/0.26.19/JCBase` 副本；修复后复测改用
  `D:\codes\JetBrains\CLion\C\JCBase\JCBase` 的项目源码（两边头文件一致，见第 9 节）
- 测试依据：`docs/String.md`、`StringSemantics.md`、`MutableString.md`、`MutableStringSemantics.md`、`ArrayList.md`、`LinkedList.md`、`IO.md`、`crazyString.md`
- 编译器：MinGW-w64 GCC 16.1.0（x86_64）
- 平台：Windows
- 与现有 `test/` 完全独立：断言按文档重新编写，未复用 `test/test_*.c` 的内容

## 2. 测试方法

1. 每个模块一个可执行文件，按文档逐接口断言（`CHECK` / `CHECK_EQ_INT`）。
2. 内存泄漏检测：链接时用 `-Wl,--wrap=malloc/calloc/realloc/free` 包装分配器，
   统计进程内“已分配未释放”的块数与字节数，结束时报告峰值与残留。
3. 退出码语义：`泄漏块数 > 0` 或 `CHECK 失败数 > 0` 时返回 1，全绿返回 0。
4. 说明：`test/double` 目录对普通进程**拒绝写入**（ACL 限制），因此编译产物与运行日志
   统一放在 `D:\TempArea\DSHChat\double-build\`；测试源码与报告仍位于 `test/double`。

## 3. 总览

| 模块 | 检查项 | PASS | FAIL | 泄漏块/字节 | 峰值分配 |
|---|---:|---:|---:|---:|---:|
| String | 1027 | 1027 | 0 | 0 / 0 | 454 B |
| MutableString | 696 | 696 | 0 | 0 / 0 | 2630 B |
| ArrayList | 524 | 524 | 0 | 0 / 0 | 456 B |
| LinkedList | 651 | 651 | 0 | 0 / 0 | 428 B |
| IO | 260 | 260 | 0 | 0 / 0 | 11897 B |
| crazyString | 436 | 436 | 0 | 0 / 0 | 169 B |
| **合计** | **3594** | **3594** | **0** | **0 / 0** | — |

结论：六个模块在文档描述的行为上一致，**未发现内存泄漏**。
初次测试发现 2 处实现缺陷与 5 处文档问题，均已在项目源码中修复；
修复后按同一套测试复测，3594 项全部通过（见第 9 节）。

## 4. 实现缺陷

### 4.1 ArrayList 自动缩容阈值错误（已由断言捕获）

- 位置：`JCBase/JC_ArrayList.c:63`
- 代码：`if (list->count >= list->maxCount / 4) return JC_AL__SUCCESSFUL_OP;`
- 问题：`maxCount / 4` 是整数除法。容量为 10 时 `10/4 == 2`，于是 `count == 2`（占 20%，
  已低于文档要求的 25%）被判定为“未低于阈值”，不会缩容。
- 触发条件：容量不是 4 的倍数，且 `count == floor(maxCount / 4)`（10、14、18……）。
- 文档依据：`docs/ArrayList.md`“元素数量降到容量的 25% 以下时自动缩容，每次缩一半，容量不低于 8”。
- 最小复现：

```c
jc_ArrayList l = jcal_newOfAutoShrink(int);
jcal_setMaxLength(l, 10);          /* cap = 10 */
int v = 1;
for (int i = 0; i < 3; ++i) jcal_pushBack(l, &v);
jcal_popBack(l);                   /* count = 2，2/10 = 20% */
printf("%zu\n", jcal_getMaxLength(l));  /* 实际 10；文档期望 8 */
jcal_delete(l);
```

- 实测输出：

```
cap after setMaxLength = 10
count=3 cap=10
after pop -> count=2 cap=10      ← 期望 8
after 2nd pop -> count=1 cap=8
```

- 建议修复：把“跳过缩容”的条件改成“使用率仍 >= 25%”，并避免整数除法：
  `if (list->count > (list->maxCount - 1) / 4) return JC_AL__SUCCESSFUL_OP;`
  （等价于 `count * 4 >= maxCount`，且不会溢出。）

- **修复状态：已修复并复测通过。** 项目源码现在是
  `if (list->count > (list->maxCount - 1) / 4) return JC_AL__SUCCESSFUL_OP;`，
  `test_arraylist_double` 的 524 项全部通过（含原先失败的第 974 行）。
  `(maxCount - 1) / 4` 而不是 `maxCount / 4` 的原因：后者在容量为 4 的倍数时
  会连同“恰好 25%”一起缩容（12 → 3/12 不该缩），前者等价于 `count * 4 < maxCount`。

### 4.2 crazyString `jccstr_toCharArray` 越界读 1 字节

- 位置：`JCBase/JC_crazyString.c:104-106`
- 代码：

```c
char* cstr = (char*)malloc(str->cap + 1);
if (!cstr) return NULL;
memcpy(cstr, str->buffer, str->cap + 1);   /* buffer 只有 cap 字节 */
```

- 问题：`buffer` 由 `malloc(cap)` 分配（`new` 时 `cap == 1`，`newFrom` 时 `cap == length + 1`），
  却从源复制 `cap + 1` 字节，读取 `buffer[cap]`，属堆越界读（未定义行为）。
  普通运行通常不崩溃，但 ASAN/硬件观察点可稳定捕获。
- 文档状态：`docs/crazyString.md:156` 与 `:365` **已注明**“当前实现按 cap + 1 字节复制……
  并且多读 1 字节”，即作者已知；但它仍是越界读，建议修复。
- 最小复现：

```c
jc_czyString s = jccstr_new();     /* buffer = malloc(1), cap = 1 */
char* p = jccstr_toCharArray(s);   /* memcpy 读取 2 字节，第 2 字节越界 */
free(p);
jccstr_delete(s);
```

- 硬件读观察点证据（GDB，MinGW 无 libasan）：

```
Hardware read watchpoint 2: *(char*)((char*)str->buffer + str->cap)
Value = -85 '\253'
0x... in ucrtbase!memmove ()
#1 jccstr_toCharArray (...) at JC_crazyString.c:106
```

- 建议修复：按 `len + 1` 复制（与函数注释“以 '\0' 结尾的拷贝”一致），
  或 `malloc(cap + 1)` 后只 `memcpy(cstr, buffer, str->cap)` 再补 `'\0'`。

- **修复状态：已修复并复测通过。** 项目源码现在只复制 `cap` 字节：
  `memcpy(cstr, str->buffer, str->cap);`（`cstr[cap]` 不承诺内容，字符串本身由
  `buffer[len]` 里的 `'\0'` 正常终止）。`test_crazystring_double` 的 436 项全部通过。
  该处已在 `docs/crazyString.md` / `crazyString_EN.md` 的“注意事项”里同步更新。

## 5. 文档问题（已全部修复）

1. `docs/LinkedList.md` 的 `jcll_getFlags` 示例：
   传 `jcll_newOfOwnElement(int, NULL, NULL)` 却期望 `JC_LL_FLAG_OWN_ELEMENT` 置位。
   但同文档 `jcll_inner_new` 规范写明“缺 clone/del 时状态为 `JC_LL__NO_CALLBACK` 并清掉该标签”，
   实现也确实是 `flags &= ~JC_LL_FLAG_OWN_ELEMENT`。**示例错误**。
   → 已改为传入真实的 `clone_int` / `delete_int`，并补注释说明原因；
   中文与英文文档均已修正，示例代码编译运行返回 0。
2. `docs/ArrayList.md:22` 把 `jcal_cloneFn` 写成 `int (*)(void* dst, const void* src)`（双参），
   头文件 `JC_ArrayListSrc.h:29` 实际是 `int (*)(void* elem)`（单参、容器先 memcpy 再原地深化）。
   → 已改为单参。
3. `docs/ArrayList.md:263/287/332` 等示例写 `jcal_pushBack(&list, &a)`；
   `list` 本身已是 `JC_ArrayList*`，`&list` 是二级指针，编译报
   `passing argument 1 ... from incompatible pointer type`。应去掉 `&`。
   → 中文文档 17 处、英文文档 18 处已全部去掉 `&`；抽查示例编译运行返回 0。
4. `docs/String.md` 内部矛盾：`toFloat` 的“注意”段写“底层使用 `strtod`”，
   紧接着的“接口行为”第 1 条写“用 `strtof` 解析，`errno == ERANGE` 视为溢出”。
   实现用 `strtod + isinf/isnan + FLT_MAX` 上界检查（`JC_String.c:995`），
   因此 float 下溢（如 `"1e-50"`）不会被判为溢出，符合 `strtod` 那一句。
   → 已统一为 `strtod`。
5. `docs/crazyString.md` 未收录 `jccstr_isEmpty` / `jccstr_isBlank`（头文件里有），属文档缺口。
   → 中文文档在「5. 比较」与「接口行为 → 比较」补齐两节；英文文档同步补齐。
   另外 `crazyString` 两处“注意事项”里“复制 cap + 1 字节”的旧描述也已改成“复制 cap 字节”。

## 6. 未能覆盖的路径

以下状态依赖内存分配失败或极端长度，无法在不注入故障的前提下稳定触发，
本次只验证了它们的 `statusToCharArray` 文本映射：

- `JC_STR__ALLOCATION_FAILED` / `REALLOCATION_FAILED` / `COMBINATION_FAILED` /
  `LEN_OUT_OF_TYPE_MAX` / `PARTIAL_SPLIT` / `READ_ERROR` / `EOF` / `INVALID_FILE_POINTER`
- `JC_AL__ALLOCATION_FAILED` / `REALLOCATION_FAILED` / `REALLOCATION_SIZE_MAX`
- `JC_LL__ALLOCATION_FAILED`

另外按文档属崩溃/未定义行为的情形未断言：`jccstr_append(NULL)`、`jccstr_reallocate(0)`、
索引 `>= cap` 的 `charAt/viewAt`。

## 7. 复现

```powershell
# 构建并运行全部
powershell -NoProfile -ExecutionPolicy Bypass -File "D:\TempArea\DSHChat\JCBase\0.26.19\JCBase\test\double\run_all.ps1"

# 单模块
powershell -NoProfile -ExecutionPolicy Bypass -File "D:\TempArea\DSHChat\JCBase\0.26.19\JCBase\test\double\build.ps1" test_arraylist_double
D:\TempArea\DSHChat\double-build\test_arraylist_double.exe
```

## 8. 文件清单

| 文件 | 说明 |
|---|---|
| `double_check.h` / `double_check.c` | 泄漏统计（`--wrap`）+ 报告；`dc_report()` 的返回值合并 CHECK 失败 |
| `build.ps1` | 单模块构建，产物写到 `D:\TempArea\DSHChat\double-build\` |
| `run_all.ps1` | 构建并运行六个模块，输出汇总 |
| `test_string_double.c` | String：1027 项 |
| `test_mutable_string_double.c` | MutableString：696 项 |
| `test_arraylist_double.c` | ArrayList：524 项（修复后全部通过） |
| `test_linkedlist_double.c` | LinkedList：651 项 |
| `test_io_double.c` | IO：260 项 |
| `test_crazystring_double.c` | crazyString：436 项 |
| `test_smoke_double.c` | 冒烟测试：创建一个 String 再释放，用于确认构建链路与泄漏统计可用 |
| `test_leakselftest_double.c` | **自检用**：故意泄漏 2 块 32 字节，用来证明泄漏统计有效；它必然返回 1，不属于回归套件，`run_all.ps1` 不包含它 |

## 9. 修复后复测（项目源码）

两处实现缺陷在 `D:\codes\JetBrains\CLion\C\JCBase` 修复后，用同一套测试对**项目源码**
（`JCBase/*.c`，头文件与该副本一致）重新编译并运行：

| 模块 | 检查项 | FAIL | 泄漏 | 退出码 |
|---|---:|---:|---:|---:|
| String | 1027 | 0 | 0 | 0 |
| MutableString | 696 | 0 | 0 | 0 |
| ArrayList | 524 | 0 | 0 | 0 |
| LinkedList | 651 | 0 | 0 | 0 |
| IO | 260 | 0 | 0 | 0 |
| crazyString | 436 | 0 | 0 | 0 |
| **合计** | **3594** | **0** | **0** | **全 0** |

复测命令（产物在 `D:\TempArea\DSHChat\double-build\fixed\`）：

```powershell
$src = 'D:\codes\JetBrains\CLion\C\JCBase\JCBase'
$td  = 'D:\TempArea\DSHChat\JCBase\0.26.19\JCBase\test\double'
gcc -std=c11 -O1 -g -DJCBASE_STATIC -I $src -I "$td\.." -I $td `
    "$td\test_<模块>_double.c" "$td\double_check.c" `
    "$src\JC_String.c" "$src\JC_MutableString.c" "$src\JC_ArrayList.c" `
    "$src\JC_LinkedList.c" "$src\JC_crazyString.c" "$src\JC_IO.c" `
    -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=realloc -Wl,--wrap=free `
    -o "D:\TempArea\DSHChat\double-build\fixed\test_<模块>_double.exe"
```
