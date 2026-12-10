# JCBase Library

一个轻量级、模块化的 C 语言基础工具库，提供不可变字符串（String）、可变字符串（MutableString）、动态数组（ArrayList）、链表（LinkedList）等常用数据结构，以及 输入模块；此外，还提供不那么繁琐的可变字符串变体（crazyString）

**设计目标**：语义清晰、安全、易用，适合作为 C 项目的底层基础组件。
**仓库说明**：该仓库分为 `main` 和 `SnapShot` 两个分支，`main` 分支里的自 **2.0** 版本起均为正式版，`SnapShot` 分支里的均为测试版，测试版不一定会更新 `README`，自第一个测试版起，更新内容将会放在 `UPDATE` 里
**版本号说明**：
- 正式版：x.xx.xxx.xxxx
> 四段从高到低对应 1~4 级改动：
>     第 1 段 x     ：风格统一、接口全体重铸之类的重大改动
>     第 2 段 xx    ：增删模块
>     第 3 段 xxx   ：增删接口
>     第 4 段 xxxx  ：修复 BUG
>   规则：一次发布取本次改动中级别最高的一项，对应段 +1，其后所有段归零。
>     例（从 1.2.3.4 出发）：
>       只修 BUG             → 1.2.3.5
>       增删接口 + 修 BUG     → 1.2.4.0
>       增删模块 + 上面全部   → 1.3.0.0
>       风格重铸 + 上面全部   → 2.0.0.0
---
- 测试版：0.year.number.α/β（0/1）
>   第 1 段固定为 0，表示尚未正式发布；正式发布后从 1 起算，
---
*测试版与正式版各占一套编号，不会冲突。*
**模块命名说明**：主模块命名均为大驼峰命名，副模块均以蛇形+大驼峰命名

## 各个模块接口和使用方法及更新日志

[点击查看更新日志](UPDATE.md)<br>
| 简体中文 | English |
| :---: | :---: |
| [点击查看ArrayList.md](ArrayList.md) | [点击查看ArrayList_EN.md](ArrayList_EN.md)<br> |
| [点击查看String.md](String.md) | [点击查看String_EN.md](String_EN.md)<br> |
| [点击查看MutableString.md](MutableString.md) | [点击查看MutableString_EN.md](MutableString_EN.md)<br> |
| [点击查看IO.md](IO.md) | [点击查看IO_EN.md](IO_EN.md)<br> |
| [点击查看LinkedList.md](LinkedList.md) | [点击查看LinkedList_EN.md](LinkedList_EN.md) |
| [点击查看crazyString.md](crazyString.md) | [点击查看crazyString_EN.md](crazyString_EN.md) |

---

## 快速开始

### 1. 获取源码

从 GitHub 克隆或下载本仓库。

### 2. 构建库

要求：CMake 3.21 或更高（`CMakePresets.json` 的版本是 3；只用手写命令时 3.16 即可）、支持 C11 的编译器。

仓库自带 16 条预设，构建目录统一在 `out/build/<预设名>`，产物在
`out/build/<预设名>/JCBase-<工具链>-<架构>/<配置>/{bin,lib}`：

| 工具链 | 预设 |
|---|---|
| MSVC | `msvc-x64-debug` / `msvc-x64-release` / `msvc-x86-debug` / `msvc-x86-release` |
| clang-cl | `clang-cl-x64-debug` / `clang-cl-x64-release` / `clang-cl-x86-debug` / `clang-cl-x86-release` |
| MinGW | `mingw-x64-debug` / `mingw-x64-release` / `mingw-x86-debug` / `mingw-x86-release` |
| macOS | `macos-arm64-debug` / `macos-arm64-release` / `macos-x86_64-debug` / `macos-x86_64-release` |

#### MSVC（Windows）

在 VS 安装目录下的 **“x64 Native Tools Command Prompt”**（开始菜单里搜 “Native Tools”，名称随 VS 版本略有差异）里执行（32 位用 “x86 Native Tools ...” 并换成 `msvc-x86-*`）：

```bat
cmake --preset msvc-x64-release
cmake --build out\build\msvc-x64-release
```

预设里引用了 VS 提供的 `SegmentHeap.cmake`，所以必须在 VS 开发者命令行里执行；
普通的 cmd / PowerShell 没有 `VSINSTALLDIR`，配置阶段会失败。
（在 CLion 或 VS 里用 Visual Studio 工具链打开本项目时，它们会自动准备这个环境。）

产物：

```
out\build\msvc-x64-release\JCBase-msvc-x64\Release\bin\jcbase.dll    ← 动态库
out\build\msvc-x64-release\JCBase-msvc-x64\Release\lib\jcbase.lib    ← 导入库
```

#### MinGW（Windows）

需要 `gcc` 和 `mingw32-make` 在 PATH 上：

```bat
cmake --preset mingw-x64-release -DJCBASE_ASAN=OFF
cmake --build out\build\mingw-x64-release
```

`-DJCBASE_ASAN=OFF` 不要省：库默认开启 AddressSanitizer，而常见 MinGW 发行版不带
`libasan`，否则链接时会报 `cannot find -lasan`。

产物：

```
out\build\mingw-x64-release\JCBase-mingw-x64\Release\bin\libjcbase.dll
out\build\mingw-x64-release\JCBase-mingw-x64\Release\lib\libjcbase.dll.a   ← 导入库
```

#### macOS

```bash
cmake --preset macos-arm64-release
cmake --build out/build/macos-arm64-release
```

Intel Mac 用 `macos-x86_64-release`。产物在
`out/build/macos-arm64-release/JCBase-clang-*/Release/lib/libjcbase.dylib`。

> 注意：产物目录里的“架构标签”目前按指针大小（32/64 位）判断，Apple Silicon 也会显示成
> `x64`；这不影响库本身是 arm64。

#### 不使用预设的手写命令

```bash
cmake -S . -B out/build/custom -DCMAKE_BUILD_TYPE=Release -DJCBASE_ASAN=OFF
cmake --build out/build/custom
```

需要指定生成器时加 `-G Ninja` 或 `-G "MinGW Makefiles"`。这种情况下构建目录和产物位置都自己定，
产物仍然落在 `<构建目录>/JCBase-<工具链>-<架构>/<配置>/{bin,lib}`。

#### 构建成静态库

```bash
cmake --preset msvc-x64-release -DJCBASE_BUILD_SHARED=OFF
```

此时 `bin/` 为空，`lib/` 里放的是完整的 `jcbase.lib`（MSVC）或 `libjcbase.a`（MinGW/GCC）。

#### 常用开关

| 开关 | 默认 | 说明 |
|---|---|---|
| `JCBASE_BUILD_SHARED` | ON | ON 构建动态库，OFF 构建静态库 |
| `JCBASE_ASAN` | ON | AddressSanitizer；MSVC 只支持 x64，MinGW 通常没有 libasan，建议 OFF |
| `JCBASE_WERROR` | OFF | 警告即错误 |
| `JCBASE_32BIT` | OFF | 仅 GCC/Clang 生效（加 `-m32`）；MSVC 用生成器/预设里的架构 |
| `JCBASE_BUILD_TESTS` | ON | 是否构建 `test/` 下的测试 |
| `JCBASE_INSTALL` | ON | 是否生成 install 规则 |
| `JCBASE_MSVC_STATIC_RUNTIME` | OFF | ON 时 MSVC 使用 `/MT`，默认 `/MD` |

#### 运行测试

```bat
ctest --test-dir out\build\msvc-x64-release --output-on-failure
```

测试可执行文件由 `test/CMakeLists.txt` 放到 `test\result\<配置>\`，不在构建目录里。

#### 安装到固定目录

```bat
cmake --install out\build\msvc-x64-release --config Release
```

安装到预设里声明的 `out\install\<预设名>\`，结构为：

```
out\install\msvc-x64-release\
├── bin\jcbase.dll
├── lib\jcbase.lib
└── include\jcbase\*.h
```

#### 在 IDE 里构建

- **CLion**：打开本目录 → `Settings → Build, Execution, Deployment → CMake`，勾选
  `Enable CMake Presets`，在列表里选中需要的预设（建议只启用 1~2 条）。
- **Visual Studio 2026**：直接“打开文件夹”，预设会出现在配置下拉框里。

### 3. 使用构建好的库

#### 3.1 头文件

把源码里的 `JCBase\` 目录（安装后是 `<安装目录>\include\jcbase`）加入包含路径：

```c
#include "JC_String.h"
#include "JC_ArrayList.h"
#include "JC_MutableString.h"
```

`wheel_ex.h` 会被这些头文件自动包含，不需要手动处理。

#### 3.2 动态链接（推荐）

**MSVC**

```bat
cl main.c /I JCBase out\build\msvc-x64-release\JCBase-msvc-x64\Release\lib\jcbase.lib
```

- 包含目录：`JCBase\`
- 库目录：`...\Release\lib`，链接 `jcbase.lib`（导入库）
- 运行前把 `jcbase.dll` 放到 exe 同目录，或把它的目录加入 `PATH`

**MinGW**

```bash
gcc main.c -I JCBase -L out/build/mingw-x64-release/JCBase-mingw-x64/Release/lib -ljcbase
```

运行时把 `libjcbase.dll` 放到 exe 同目录。

**macOS**

```bash
clang main.c -I JCBase -L out/build/macos-arm64-release/JCBase-clang-x64/Release/lib -ljcbase
```

运行时把 `libjcbase.dylib` 放到可执行文件旁边，或用 `-Wl,-rpath` 指定目录。

#### 3.3 静态链接

静态库时**必须定义 `JCBASE_STATIC`**。否则 `wheel_ex.h` 里的 `wheels` 在 Windows 上会展开成
`__declspec(dllimport)`，链接报 `LNK2019` / `undefined reference`。

```bat
:: MSVC（直接给库文件的完整路径，不需要另外配库目录）
cl main.c /I JCBase /DJCBASE_STATIC out\build\msvc-x64-release\JCBase-msvc-x64\Release\lib\jcbase.lib

:: MinGW
gcc main.c -I JCBase -DJCBASE_STATIC -L ...\lib -ljcbase
```

#### 3.4 在 CMake 工程里使用（源码方式）

```cmake
add_subdirectory(path/to/JCBase)      # 或 add_subdirectory(third_party/JCBase)
target_link_libraries(myapp PRIVATE jcbase)
```

`jcbase` 目标已经通过 `PUBLIC` 传递了头文件目录；静态库时还会自动传递 `JCBASE_STATIC`，
所以不需要再手写包含路径或宏。

如果不想让 JCBase 的测试和安装规则进入你的工程，在 `add_subdirectory` 之前关掉：

```cmake
set(JCBASE_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(JCBASE_INSTALL      OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/JCBase)
```

#### 3.5 使用安装后的库（CMake imported target）

```cmake
add_library(jcbase SHARED IMPORTED)
set_target_properties(jcbase PROPERTIES
    IMPORTED_LOCATION        "${JCBASE_DIR}/bin/jcbase.dll"
    IMPORTED_IMPLIB          "${JCBASE_DIR}/lib/jcbase.lib"
    INTERFACE_INCLUDE_DIRECTORIES "${JCBASE_DIR}/include/jcbase")
target_link_libraries(myapp PRIVATE jcbase)
```

MinGW 安装目录里把 `IMPORTED_LOCATION` 换成 `bin/libjcbase.dll`、`IMPORTED_IMPLIB` 换成
`lib/libjcbase.dll.a`。静态库则只有一个文件（`lib/jcbase.lib` 或 `lib/libjcbase.a`），
并记得给使用方加 `-DJCBASE_STATIC`。

#### 3.6 注意事项

1. **C 标准**：库用了 `_Generic`，使用者也必须用 C11 或更高（MSVC 加 `/std:c11`）。
2. **运行库要一致**：MSVC 默认 `/MD`；如果库用 `/MT` 构建（`JCBASE_MSVC_STATIC_RUNTIME=ON`），
   你的项目也要用 `/MT`，否则链接会报运行库不匹配。
3. **ASAN 要一致**：库默认开 ASAN。对外发布的库请用 `-DJCBASE_ASAN=OFF` 构建；否则使用者也要
   以相同方式链接 ASAN 运行时。
4. **不要定义 `JCBASE_EXPORTS`**：那是构建 DLL 时由 CMake 给库自己加的；使用者不需要，也不应该定义。
5. **线程安全**：本库不是线程安全的，多线程下由调用方自行加锁。

---

## ⚠️ 使用须知

### 1. 若要确保安全，请始终检查实例状态
- 对于主模块，请使用 xx_getStatus来检查实例状态，或是接住返回状态码的函数的状态码。若您足够自信，可以不检查
- 对于副模块，请检查返回的实例是否为该模块规定错误返回方式

```c
if (jcal_getStatus(list) != JC_AL__AVAILABLE) {
    // 处理错误或退出
}
```
泛型容器中若需要让容器完全拥有内存，需开启 JC_XX_FLAG_OWN 并在构造时或是通过 setCallback 来传入 clone 回调和 delete 回调，回调要求写在各容器 md 中

### 2. 内存管理

- 主模块使用 `jcxx_delete` 释放实例，库不会自动回收。
`jcstr_splite` / `jcms_splite` 返回的数组和其中的 String / MutableString 对象都需要分别释放（先释放每个 String / MutableString，再释放数组本身）。
- 副模块按照各个模块规定的释放方式使用

### 3. 错误码含义

每个主模块的状态码定义在各自的 `JC_XxxSrc.h` 里，包含该模块时会自动包含状态码，无需手动包含：
可使用 `jcxx_statusToCharArray` 将状态码转换为可读字符串。

### 4. 线程安全

**本库非线程安全**。主模块的实例状态由调用方管理，副模块的实例状态依该模块规定。多线程环境中需调用者自行加锁。

### 5. 语言标准

因该库使用了 `_Generic`，所以请注意使用 C11 或更高标准来编译此库。

---
