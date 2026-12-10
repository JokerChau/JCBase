# JCBase 测试体系与 OOM 轮规范

> 适用版本：3.0 起
> 状态：二测-OOM 轮尚未执行

---

## 0. 为什么要有这份文档

**测试源码不进仓库。**

所以仓库里留下的只有两样东西：**规范（本文档）** 和 **结果（`test/double/RESULTS.md`）**。

这意味着：任何一个人（或者未来的你、或者 AI）拿到这个仓库，必须能凭文档把整套测试**从零重建出来**。文档里不能出现"见测试代码"这种话。

本文档因此包含：轮次划分、每轮测什么、怎么注入、断言什么、怎么判定、结果怎么记录。

---

## 1. 测试轮次

| 轮次 | 位置 | 目的 | 通过标准 | 状态 |
|---|---|---|---|---|
| **一测** | `test/` | 按接口自测，证明"能用" | 全绿 | 已完成 |
| **二测** | `test/double/` | 按**文档**断言，验证"行为与规范一致"，附泄漏统计 | 3594 项全绿、0 泄漏 | 已完成（0.26.19） |
| **二测-OOM** | `test/double/`（同目录，`oom_*` 前缀） | 分配失败注入，验证"失败路径正确" | 全部注入点全绿、0 泄漏 | **未执行** |

三者的关系：

- 一测回答"它能不能跑"
- 二测回答"它是不是按文档跑的"
- 二测-OOM 回答"它在资源不足时是不是仍然按文档跑的"

**二测-OOM 不是新目录，是二测的扩展。** 复用同一套 `CHECK` 宏、同一个 `double_check.c`、同样的退出码语义。

---

## 2. 二测-OOM 要解决什么问题

二测的 3594 项断言全部在**内存充足**的前提下执行。

但 JCBase 的定位是"错误可检查、可传播"，而它最核心的错误码——`ALLOCATION_FAILED`、
`REALLOCATION_FAILED`、`PARTIAL_SPLIT`——在正常测试里**一次都不会被触发**。

也就是说：**最该被验证的设计，恰恰一行都没测过。**

二测-OOM 补的就是这一块。

---

## 3. 原理

### 3.1 已有的挂载点

`test/double/double_check.c` 已经用链接器包装了分配器：

```
-Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=realloc -Wl,--wrap=free
```

它对每次分配计数，用于统计泄漏。

**二测-OOM 不新增包装，只在这个已有的包装里加一个判断。**

### 3.2 注入方式：第 k 次分配失败

```
oom_at = k   →  第 k 次调用分配器返回 NULL，其余调用正常
oom_at = -1  →  关闭注入
```

选"第 k 次"而不是"从第 k 次起一直失败"的原因：

- 只掐一个点，能精确定位"哪一处失败后没清理"
- 逐个 k 扫一遍，等价于穷举所有失败点
- 持续失败会引入重试/级联逻辑，属于下一轮

---

## 4. 基础设施改动

### 4.1 `double_check.c` 新增

```c
/* ---- OOM 注入 ---- */
static long oom_at = -1;   /* 第几次分配失败；-1 表示关闭 */
static long oom_n  = 0;    /* 本次用例已发生的分配次数 */

void oom_reset(long k) { oom_at = k; oom_n = 0; }
void oom_off(void)     { oom_at = -1; oom_n = 0; }
long oom_count(void)   { return oom_n; }

static int oom_take(void) {
    if (oom_at < 0) return 0;
    ++oom_n;
    return oom_n == oom_at;
}
```

### 4.2 三个 wrapper 的第一行

```c
void* __wrap_malloc(size_t n) {
    if (oom_take()) return NULL;          /* 新增 */
    /* 原有计数与转发逻辑不变 */
}

void* __wrap_calloc(size_t a, size_t b) {
    if (oom_take()) return NULL;          /* 新增 */
}

void* __wrap_realloc(void* p, size_t n) {
    if (oom_take()) return NULL;          /* 新增 */
}
```

`free` 不需要处理。

### 4.3 `double_check.h` 补声明

```c
void oom_reset(long k);
void oom_off(void);
long oom_count(void);
```

**编译与链接命令不变。**

### 4.4 自检

改完之后，先跑一遍现有的二测全套（`test/double/` 六个可执行文件）。

**必须仍然 3594 项全绿、0 泄漏。** 这一条证明注入逻辑默认关闭、没有影响老测试。
过不了，不许往下走。

---

## 5. 用例的统一结构

```c
/* 步骤 1：测上界 —— 这个用例一共会分配几次 */
oom_off();
setup();                       /* 建立前置状态 */
run_case();                    /* 正常跑一次 */
long n = oom_count();          /* 得到分配次数 */
teardown();

/* 步骤 2：对 k = 1..n 逐个注入 */
for (long k = 1; k <= n; ++k) {
    oom_off();
    setup();                   /* 每个 k 都要重建干净状态 */
    oom_reset(k);

    run_case();                /* 内部按第 6 节断言 */

    oom_off();
    teardown();
}
```

**先测上界再注入**：不需要人肉猜"这个函数分配几次"，测试自己会告诉你。
函数只分配 2 次，循环就跑 2 次。

`setup` / `teardown` 是必须的——注入可能把对象搞成半成品，不能带进下一个 `k`。

---

## 6. 四条断言

| # | 断言 | 检查方式 |
|---|---|---|
| A1 | 不崩溃 | 跑完即通过（崩溃会终止进程） |
| A2 | 状态码与**文档**一致 | 写具体允许集，不许写"不等于成功" |
| A3 | 无泄漏 | `dc_report()` 在退出时统一判定 |
| A4 | 失败对象仍可 `delete` | 对返回值无条件调用 `jcxx_delete` |

A2 的写法：

```c
CHECK(st == JC_STR__NULL_BUFFER || st == JC_STR__ALLOCATION_FAILED);
```

允许集必须来自 `docs/*.md`。文档没写失败语义的，记为**文档缺口**，不要自己编。

A4 测的是"失败对象的结构完整性"：状态是 `NULL_BUFFER`、`INVALID_*` 的实例也要能安全释放。

---

## 7. 覆盖矩阵

每个公开的、会分配内存的函数，写一个 `case_<函数名>`。

> "分配点"列只是提示；真实次数以第 5 节的运行时统计为准，不要照抄。

### 7.1 String（`JC_String.c`）

| 函数 | 分配点提示 |
|---|---|
| `jcstr_newFrom` | 结构体 + 缓冲区 |
| `jcstr_appendWithInst` / `jcstr_appendWithCh` | 结构体 + 合并缓冲区 |
| `jcstr_reverse` | 结构体 + 缓冲区 |
| `jcstr_split` | 输出数组 + 每段实例 |
| `jcstr_trim` / `jcstr_trimFront` / `jcstr_trimBack` | 结构体 + 缓冲区 |
| `jcstr_clone` | 结构体 + 缓冲区 |
| `jcstr_subInLength*` / `jcstr_subInRange*`（6 个） | 结构体 + 缓冲区 |
| `jcstr_replaceFirst*` / `jcstr_replaceAll*`（4 个） | 结构体 + 缓冲区 |
| `jcstr_toCharArray` | 缓冲区 |
| `jcstr_toLowerCase` / `jcstr_toUpperCase` | 结构体 + 缓冲区 |
| `jcstr_toMutableString` | 结构体 + 缓冲区 |

**`jcstr_split` 单独加断言**：部分元素构造失败时应返回 `JC_STR__PARTIAL_SPLIT`，
且 `*outArray` 里允许有异常状态的实例，但**不允许有 NULL**：

```c
CHECK(*count > 0);
for (size_t i = 0; i < *count; ++i) CHECK(outArray[i] != NULL);
```

### 7.2 MutableString（`JC_MutableString.c`）

| 函数 | 分配点提示 |
|---|---|
| `jcms_new` / `jcms_newFrom` | 结构体 + 初始缓冲区 |
| `jcms_setContent` | `realloc` |
| `jcms_appendWithInst` / `jcms_appendWithCh` | `realloc` |
| `jcms_reverse` | `realloc` |
| `jcms_split` | 输出数组 + 每段实例 |
| `jcms_replaceFirst*` / `jcms_replaceAll*`（4 个） | `realloc` + 位置数组 |
| `jcms_clone` | 结构体 + 缓冲区 |
| `jcms_toCharArray` | 缓冲区 |
| `jcms_toString` | 结构体 + 缓冲区 |

**`realloc` 失败时原缓冲区必须完好**：

```c
oom_reset(k);
int rc = jcms_appendWithCh(ms, "xyz");
if (rc == JC_MS__REALLOCATION_FAILED) {
    CHECK(jcms_getLength(ms) == old_len);
    CHECK(strcmp(jcms_viewBuffer(ms), old_content) == 0);
}
```

### 7.3 ArrayList（`JC_ArrayList.c`）

| 函数 | 分配点提示 |
|---|---|
| `jcal_inner_new` | 结构体 |
| `jcal_pushBack` / `jcal_pushFront` / `jcal_insertAt` | 扩容 `realloc`；拥有模式下还有 `clone` 内部与中间插入的临时缓冲 |
| `jcal_setAt` | 拥有模式下的临时缓冲 |
| `jcal_reserve` / `jcal_setMaxLength` / `jcal_shrinkToFit` | `realloc` |

**扩容失败时列表必须完全不变**：

```c
if (rc != JC_AL__SUCCESSFUL_OP) {
    CHECK(jcal_getLength(list) == before_len);
    CHECK(jcal_getMaxLength(list) == before_cap);
}
```

**另外补一组不依赖 OOM 的用例**：让 `clone` 回调直接返回错误码，
验证 `insertAt` / `setAt` 的"clone 失败则数组不变"。

### 7.4 LinkedList（`JC_LinkedList.c`）

| 函数 | 分配点提示 |
|---|---|
| `jcll_new` | 结构体 + 哨兵头节点 |
| 各类插入 | **节点 + 元素数据，两次分配** |

重点：节点分配成功、数据分配失败时，节点必须被回收，长度不变。

### 7.5 IO（`JC_IO.c`）

| 函数 | 分配点提示 |
|---|---|
| `jcio_readLine*` | 循环 `realloc`（多次） |

重点：读取中途 `realloc` 失败时，**已读内容必须保留**。
构造方式：准备一段较长的输入，让第 2 或第 3 次 `realloc` 失败。

### 7.6 crazyString（`JC_crazyString.c`）

| 函数 | 分配点提示 |
|---|---|
| `jccstr_new` / `jccstr_newWithSize` / `jccstr_newFrom` | 结构体 + 缓冲区 |
| `jccstr_append*` / `jccstr_insert*` | `realloc` |
| `jccstr_clone` | 结构体 + 缓冲区 |
| `jccstr_toCharArray` | 缓冲区 |
| `jccstr_reallocate` / `jccstr_reserve` / `jccstr_shrinkToFit` | `realloc` |

crazyString 的定位是"不做参数校验"，OOM 时多半返回原实例或 `NULL`。
**断言按其文档的实际描述写，不按理想行为写。**

---

## 8. 文件与构建

### 8.1 文件

放在 `test/double/` 下，`oom_` 前缀，与现有二测文件并列：

```
test/double/oom_string.c
test/double/oom_mutable_string.c
test/double/oom_arraylist.c
test/double/oom_linkedlist.c
test/double/oom_io.c
test/double/oom_crazystring.c
```

每个文件编译成独立可执行文件，与对应模块链接，并共用 `double_check.c`。

### 8.2 构建

复制现有的 `build.ps1`，只改源文件列表，**链接参数保持原样**（`--wrap` 四个都要在）。

### 8.3 运行

先单模块跑通，再写 `run_all.ps1` 汇总六个可执行文件的结果。

---

## 9. 判定"测完了"

三件事同时成立：

1. 每个用例的 `n > 0`（确实分配了内存，统计有效）
2. 每个 `k ∈ [1, n]` 都跑过
3. 全绿：无崩溃、无断言失败、`dc_report()` 报 0 泄漏

### 9.1 结果记录

在 `test/double/RESULTS.md` 末尾追加一节 **"二测-OOM"**，格式与现有章节一致：

```markdown
## N. 二测-OOM（分配失败注入）

| 模块 | 用例数 | 注入点总数 | PASS | FAIL | 泄漏 |
|---|---:|---:|---:|---:|---:|
| String | 18 | 41 | 41 | 0 | 0 |
| ...    |    |    |    |    |    |
| **合计** | | | | | |

### 失败项

（每个 FAIL 给出：函数名、k 值、期望码、实际码、最小复现）
```

**每个 FAIL 必须带最小复现**，这是二测已有的规矩，OOM 沿用。

---

## 10. 不在范围内的

| 情形 | 不测的原因 |
|---|---|
| 纯 UB 路径（`jccstr_append(NULL)`、索引越界） | crazyString 明确"行为自负" |
| "从第 k 次起持续失败" | 引入重试/级联，属于下一轮 |
| 线程安全下的分配失败 | 库本身非线程安全 |
| `SIZE_MAX` 附近的超大分配 | 属于参数校验，正常路径已覆盖 |

这些要在结果报告里写明，避免被当成"漏测"。

---

## 11. 执行步骤

1. **读文档**：`docs/String.md`、`StringSemantics.md`、`MutableString.md`、
   `MutableStringSemantics.md`、`ArrayList.md`、`LinkedList.md`、`IO.md`、`crazyString.md`。
   失败语义以文档为准。

2. **改基础设施**：按第 4 节改 `double_check.c` / `double_check.h`。

3. **自检**：跑现有二测全套，必须仍然 3594 项全绿、0 泄漏。

4. **写用例**：第 7 节的函数，一个都不能少。

5. **构建与运行**：第 8 节。

6. **出结果**：第 9.1 节。

### 11.1 异常分类

发现不一致时，先归类，**不要急着改**：

| 现象 | 类型 |
|---|---|
| 文档说 A，实现做 B | 实现 bug |
| 文档没写失败语义 | 文档缺口 |
| 文档写错（签名、示例） | 文档 bug |
| 测试自己的断言写错了 | 测试 bug |

二测的经验：文档本身也会出错。0.26.19 那轮就发现了 5 处文档问题（`cloneFn`
签名写错、示例里 `&list` 用了二级指针等）。**遇到就记，不要顺手改。**

### 11.2 缺陷处置流程

**AI 不得自行修改源码或文档。** 它只负责发现、记录、给出建议；修改权在作者手上。

五步，一步都不能跳：

| 步 | 谁做 | 做什么 | 产出 |
|---|---|---|---|
| 1 | 执行方 | 发现异常，记录 | `RESULTS.md` 的「发现清单」，状态 `待审查` |
| 2 | **作者** | 判定类型（四选一） | 状态改为 `待修复` 或 `不修（说明理由）` |
| 3 | **作者** | 审查后下明确指令：改哪个文件的哪一处、期望行为是什么 | 交给 AI 的指令 |
| 4 | 执行方 | 修改，重跑该模块二测 + OOM 轮 | 全绿才算修好 |
| 5 | 执行方 | 写入更新日志 | `UPDATE.md` 对应版本的「更新内容」 |

三条硬规矩：

1. **第 2、3 步必须由人做。** AI 可以提建议（比如"这里看起来是没清理 `tmp`"），但**判定权和指令权不在它手上**。
2. **AI 修改时不得扩大范围。** 指令说改 `JC_ArrayList.c:320`，就不能顺手重排整个函数。
3. **`UPDATE.md` 只收"已修复且复测通过"的项。** 未修复的问题一律不进——它是更新日志，不是问题跟踪器。

### 11.3 「发现清单」的格式

写在 `test/double/RESULTS.md` 里，与「总览」并列：

```markdown
## 发现清单（未修复）

| # | 模块 | 函数 | k | 期望 | 实际 | 类型 | 状态 | 复现 |
|---|---|---|---|---|---|---|---|---|
| 1 | String | jcstr_split | 3 | PARTIAL_SPLIT，数组无 NULL | 数组含 NULL | 待判定 | 待审查 | 见下 |
```

- **类型**：实现 bug / 文档 bug / 文档缺口 / 测试 bug，四选一；待审查时写「待判定」
- **状态**：待审查 → 待修复 → 已修复（复测通过）；或 不修（附理由）
- **复现**：指向本节末尾的最小复现代码块，编号对应

---

## 12. 回写规则

测试源码不进仓库，所以文档是唯一可重建的依据。但**三个位置各自收什么，不能混**：

| 位置 | 什么时候写 | 收未修复项吗 |
|---|---|---|
| 本文档 `OOM_TESTING.md` | 方法变了（轮次、注入方式、断言、判定标准） | — |
| `test/double/RESULTS.md` | 每次执行的结果，以及「发现清单」 | **收** |
| `docs/UPDATE.md` | 缺陷**已修复且复测通过** | **不收** |

一句话：**未修复的问题只能待在 `RESULTS.md` 的发现清单里；`UPDATE.md` 里出现的永远是已完成的更新。**
