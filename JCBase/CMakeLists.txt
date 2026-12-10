# ============================================================================
#  JCBase —— 跨编译器 / 跨架构的 CMake 构建脚本
#
#  支持的编译器：MSVC（cl）、clang-cl、Clang、GCC / MinGW
#  支持的架构  ：x86（32 位）、x64（64 位）
#  支持的配置  ：Debug、Release（多配置生成器下还有 RelWithDebInfo / MinSizeRel）
#
#  用法见文件末尾的注释。
# ============================================================================

cmake_minimum_required(VERSION 3.16)

# 正式版：x.xx.xxx.xxxx
#   四段从高到低对应 1~4 级改动：
#     第 1 段 x     ：风格统一、接口全体重铸之类的重大改动
#     第 2 段 xx    ：增删模块
#     第 3 段 xxx   ：增删接口
#     第 4 段 xxxx  ：修复 BUG
#   规则：一次发布取本次改动中级别最高的一项，对应段 +1，其后所有段归零。
#     例（从 1.2.3.4 出发）：
#       只修 BUG             → 1.2.3.5
#       增删接口 + 修 BUG     → 1.2.4.0
#       增删模块 + 上面全部   → 1.3.0.0
#       风格重铸 + 上面全部   → 2.0.0.0
#
# 测试版：0.year.number.α/β（0/1）
#   第 1 段固定为 0，表示尚未正式发布；正式发布后从 1 起算，
#   测试版与正式版各占一套编号，不会冲突。

project(JCBase
    VERSION 0.26.19.0
    DESCRIPTION "轻量级 C 基础库：String / MutableString / ArrayList / LinkedList / IO / crazyString"
    LANGUAGES C)

# ---------------------------------------------------------------------------
# 可选开关
# ---------------------------------------------------------------------------
option(JCBASE_BUILD_SHARED "构建动态库（DLL / .so）；关闭则构建静态库" ON)
option(JCBASE_WERROR       "把警告当作错误" OFF)
option(JCBASE_32BIT        "强制 32 位构建（仅 GCC / Clang；MSVC 用 -A Win32）" OFF)
option(JCBASE_INSTALL      "生成 install 规则" ON)
option(JCBASE_ASAN         "启用 AddressSanitizer（开发用，默认关闭）" OFF)

# ---------------------------------------------------------------------------
# 单配置生成器：没指定构建类型时默认 Release
# ---------------------------------------------------------------------------
if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "构建类型" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS
        Debug Release RelWithDebInfo MinSizeRel)
endif()

# ---------------------------------------------------------------------------
# 编译器家族判定
#   MSVC / clang-cl 使用 /W4 一类开关，GCC / Clang 使用 -W 一类开关
# ---------------------------------------------------------------------------
set(JCBASE_MSVC_LIKE OFF)
if(MSVC OR (CMAKE_C_COMPILER_ID MATCHES "Clang" AND CMAKE_C_SIMULATE_ID STREQUAL "MSVC"))
    set(JCBASE_MSVC_LIKE ON)
endif()

# ---------------------------------------------------------------------------
# MSVC 运行库：/MD（默认）还是 /MT
#   库和它的使用者必须用同一种，否则链接会报 LNK2038（_ITERATOR_DEBUG_LEVEL
#   或 RuntimeLibrary 不匹配）。用这个开关统一。
# ---------------------------------------------------------------------------
option(JCBASE_MSVC_STATIC_RUNTIME "MSVC 使用静态运行库 /MT（默认 /MD）" OFF)

if(JCBASE_MSVC_LIKE AND JCBASE_MSVC_STATIC_RUNTIME)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# ---------------------------------------------------------------------------
# 32 位
#   MSVC 由生成平台决定（cmake -A Win32），这里不干预
#   GCC / Clang 通过 -m32 指定
# ---------------------------------------------------------------------------
if(JCBASE_32BIT AND NOT JCBASE_MSVC_LIKE)
    add_compile_options(-m32)
    add_link_options(-m32)
endif()

# ---------------------------------------------------------------------------
# 源码目录
#   默认是本文件所在目录；如果你的 CMakeLists.txt 不在源码目录里，
#   用 -DJCBASE_SOURCE_DIR="路径" 指过去即可。
# ---------------------------------------------------------------------------
set(JCBASE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}"
    CACHE PATH "JCBase 源码目录（.c 文件所在目录）")

# 源码放在 <根>/JCBase 子目录里时，自动认出来
if(NOT EXISTS "${JCBASE_SOURCE_DIR}/JC_String.c"
   AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JCBase/JC_String.c")
    set(JCBASE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/JCBase"
        CACHE PATH "JCBase 源码目录（.c 文件所在目录）" FORCE)
endif()

# ---------------------------------------------------------------------------
# 源文件与头文件
# ---------------------------------------------------------------------------
set(JCBASE_SOURCES
    "${JCBASE_SOURCE_DIR}/JC_String.c"
    "${JCBASE_SOURCE_DIR}/JC_MutableString.c"
    "${JCBASE_SOURCE_DIR}/JC_ArrayList.c"
    "${JCBASE_SOURCE_DIR}/JC_LinkedList.c"
    "${JCBASE_SOURCE_DIR}/JC_crazyString.c"
    "${JCBASE_SOURCE_DIR}/JC_IO.c"
)

set(JCBASE_HEADERS
    "${JCBASE_SOURCE_DIR}/wheel_ex.h"
    "${JCBASE_SOURCE_DIR}/JC_String.h"
    "${JCBASE_SOURCE_DIR}/JC_StringSrc.h"
    "${JCBASE_SOURCE_DIR}/JC_MutableString.h"
    "${JCBASE_SOURCE_DIR}/JC_MutableStringSrc.h"
    "${JCBASE_SOURCE_DIR}/JC_ArrayList.h"
    "${JCBASE_SOURCE_DIR}/JC_ArrayListSrc.h"
    "${JCBASE_SOURCE_DIR}/JC_LinkedList.h"
    "${JCBASE_SOURCE_DIR}/JC_LinkedListSrc.h"
    "${JCBASE_SOURCE_DIR}/JC_crazyString.h"
    "${JCBASE_SOURCE_DIR}/JC_IO.h"
    "${JCBASE_SOURCE_DIR}/JC_IOSrc.h"
    "${JCBASE_SOURCE_DIR}/JC_StringCommon.h"
)

# 对内头文件：只给 .c 用，不 install
set(JCBASE_PRIVATE_HEADERS
    "${JCBASE_SOURCE_DIR}/JC_StringStructures.h"
    "${JCBASE_SOURCE_DIR}/JC_ArrayListStructures.h"
    "${JCBASE_SOURCE_DIR}/JC_LinkedListStructures.h"
)

# ---------------------------------------------------------------------------
# AddressSanitizer
# ---------------------------------------------------------------------------
if(JCBASE_ASAN)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-fsanitize=address -g)
        add_link_options(-fsanitize=address)
    elseif(JCBASE_MSVC_LIKE AND CMAKE_SIZEOF_VOID_P EQUAL 8)
        add_compile_options(/fsanitize=address /Zi)
        add_link_options(/fsanitize=address)
        # /RTC1 和 /fsanitize=address 冲突
        string(REPLACE "/RTC1" "" CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")
    endif()
endif()

# ---------------------------------------------------------------------------
# 目标
# ---------------------------------------------------------------------------
if(JCBASE_BUILD_SHARED)
    add_library(jcbase SHARED ${JCBASE_SOURCES} ${JCBASE_HEADERS} ${JCBASE_PRIVATE_HEADERS})

    # wheel_ex.h 里：定义了 JCBASE_EXPORTS 才展开成 dllexport
    target_compile_definitions(jcbase PRIVATE JCBASE_EXPORTS)

    # Linux / macOS 下动态库需要 PIC
    set_target_properties(jcbase PROPERTIES POSITION_INDEPENDENT_CODE ON)
else()
    add_library(jcbase STATIC ${JCBASE_SOURCES} ${JCBASE_HEADERS} ${JCBASE_PRIVATE_HEADERS})

    # 静态库的使用者必须也看到 JCBASE_STATIC，
    # 否则 wheel_ex.h 会把 wheels 展开成 dllimport，导致链接失败。
    # 用 PUBLIC 让它随接口一起传递给下游。
    target_compile_definitions(jcbase PUBLIC JCBASE_STATIC)
endif()

set_target_properties(jcbase PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF            # 严格 C11，不启用 GNU 扩展
    OUTPUT_NAME jcbase
)

# 头文件之间以 "wheel_ex.h" 这种相对名互相包含，
# 所以源码目录本身必须作为 include 路径暴露给使用者。
target_include_directories(jcbase PUBLIC
    $<BUILD_INTERFACE:${JCBASE_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include/jcbase>
)

# ---------------------------------------------------------------------------
# 警告：MSVC /W4，GCC / Clang 取等严格度
# ---------------------------------------------------------------------------
if(JCBASE_MSVC_LIKE)
    target_compile_options(jcbase PRIVATE
        /W4                     # 第四级警告，等价于 GCC 的 -Wall -Wextra
        /utf-8                  # 源文件是 UTF-8 且含中文注释，强制按 UTF-8 解析
    )
    target_compile_definitions(jcbase PRIVATE _CRT_SECURE_NO_WARNINGS)

    if(JCBASE_WERROR)
        target_compile_options(jcbase PRIVATE /WX)
    endif()

    # MSVC 的 C 标准开关（VS2019 16.7+ 支持 /std:c11），
    # CMake 由 C_STANDARD 11 自动添加；老版本会忽略。
elseif(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|IntelLLVM")
    target_compile_options(jcbase PRIVATE
        -Wall
        -Wextra
        -Wpedantic              # 对应 MSVC /W4 的“标准符合性”那一档
        -finput-charset=UTF-8   # 源文件是 UTF-8
    )

    if(JCBASE_WERROR)
        target_compile_options(jcbase PRIVATE -Werror)
    endif()

    # isinf / isnan 在部分平台上需要 libm
    if(NOT WIN32)
        target_link_libraries(jcbase PRIVATE m)
    endif()
endif()

# ---------------------------------------------------------------------------
# 产物目录
#   每个「编译器 × 架构 × 配置」组合单独一个目录，内部再分 bin / lib：
#
#     build/JCBase-<编译器>-<架构>/<配置>/bin    ← .dll、.pdb
#     build/JCBase-<编译器>-<架构>/<配置>/lib    ← .lib、.a
#
#   例： JCBase-msvc-x64/Release/bin/jcbase.dll
#        JCBase-mingw-x86/Debug/lib/libjcbase.a
# ---------------------------------------------------------------------------
# 编译器标签
if(JCBASE_MSVC_LIKE)
    if(CMAKE_C_COMPILER_ID MATCHES "Clang")
        set(JCBASE_COMPILER_TAG "clang-cl")
    else()
        set(JCBASE_COMPILER_TAG "msvc")
    endif()
elseif(CMAKE_C_COMPILER_ID MATCHES "Clang")
    set(JCBASE_COMPILER_TAG "clang")
elseif(WIN32)
    set(JCBASE_COMPILER_TAG "mingw")     # MinGW / MinGW-w64 用的是 GNU 工具链
else()
    set(JCBASE_COMPILER_TAG "gcc")
endif()

# 架构标签
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(JCBASE_PLATFORM_TAG "x64")
else()
    set(JCBASE_PLATFORM_TAG "x86")
endif()

set(JCBASE_OUTPUT_ROOT
    "${CMAKE_BINARY_DIR}/JCBase-${JCBASE_COMPILER_TAG}-${JCBASE_PLATFORM_TAG}")

# 逐配置设置输出目录
#   多配置生成器（VS）会给出全部配置；单配置生成器（Makefiles / Ninja）
#   只有 CMAKE_BUILD_TYPE 一个。
if(CMAKE_CONFIGURATION_TYPES)
    set(_jcbase_cfgs ${CMAKE_CONFIGURATION_TYPES})
else()
    set(_jcbase_cfgs ${CMAKE_BUILD_TYPE})
endif()

foreach(_cfg IN LISTS _jcbase_cfgs)
    string(TOUPPER "${_cfg}" _CFG)
    set(_bin "${JCBASE_OUTPUT_ROOT}/${_cfg}/bin")
    set(_lib "${JCBASE_OUTPUT_ROOT}/${_cfg}/lib")

    # 即使这次不产出文件，目录也先建好，便于脚本统一处理
    file(MAKE_DIRECTORY "${_bin}")
    file(MAKE_DIRECTORY "${_lib}")

    set_target_properties(jcbase PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_${_CFG} "${_bin}"   # Windows 的 .dll
        LIBRARY_OUTPUT_DIRECTORY_${_CFG} "${_lib}"   # Unix 的 .so
        ARCHIVE_OUTPUT_DIRECTORY_${_CFG} "${_lib}"   # .lib / .a / 导入库
        PDB_OUTPUT_DIRECTORY_${_CFG}     "${_bin}"   # 链接器 PDB（仅 MSVC 有意义）
        COMPILE_PDB_OUTPUT_DIRECTORY_${_CFG} "${_bin}"
    )
endforeach()

# ---------------------------------------------------------------------------
# 测试
#   测试的构建规则在 test/CMakeLists.txt 里
# ---------------------------------------------------------------------------
option(JCBASE_BUILD_TESTS "构建测试（不需要时用 -DJCBASE_BUILD_TESTS=OFF 关闭）" ON)

if(JCBASE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()

# ---------------------------------------------------------------------------
# 安装规则
# ---------------------------------------------------------------------------
if(JCBASE_INSTALL)
    include(GNUInstallDirs)

    install(TARGETS jcbase
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})

    install(FILES ${JCBASE_HEADERS}
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/jcbase)
endif()

# ---------------------------------------------------------------------------
# 配置摘要
# ---------------------------------------------------------------------------
if(JCBASE_BUILD_SHARED)
    set(_jcbase_link_kind "动态库")
else()
    set(_jcbase_link_kind "静态库")
endif()

if(CMAKE_CONFIGURATION_TYPES)
    set(_jcbase_configs "${CMAKE_CONFIGURATION_TYPES}")
else()
    set(_jcbase_configs "${CMAKE_BUILD_TYPE}")
endif()

message(STATUS "JCBase ${PROJECT_VERSION}")
message(STATUS "  编译器      : ${CMAKE_C_COMPILER_ID} ${CMAKE_C_COMPILER_VERSION}")
message(STATUS "  目标架构    : ${JCBASE_PLATFORM_TAG}（指针 ${CMAKE_SIZEOF_VOID_P} 字节）")
message(STATUS "  链接方式    : ${_jcbase_link_kind}")
message(STATUS "  构建类型    : ${_jcbase_configs}")
message(STATUS "  产物目录    : ${JCBASE_OUTPUT_ROOT}/<配置>/{bin,lib}")
message(STATUS "  警告即错误  : ${JCBASE_WERROR}")

# ============================================================================
#  用法
# ----------------------------------------------------------------------------
#  MSVC（在 “x64 Native Tools Command Prompt for VS” 中执行）
#      cmake -S . -B build-msvc-x64 -G "Visual Studio 17 2022" -A x64
#      cmake --build build-msvc-x64 --config Release
#      cmake --build build-msvc-x64 --config Debug
#
#      cmake -S . -B build-msvc-x86 -G "Visual Studio 17 2022" -A Win32
#
#  Clang / Clang-cl
#      cmake -S . -B build-clang-x64 -G Ninja -DCMAKE_C_COMPILER=clang
#      cmake --build build-clang-x64
#
#  MinGW（GCC）
#      cmake -S . -B build-mingw-x64 -G "MinGW Makefiles"
#      cmake -S . -B build-mingw-x86 -G "MinGW Makefiles" -DJCBASE_32BIT=ON
#      cmake --build build-mingw-x64 -j
#
#  静态库
#      cmake -S . -B build -DJCBASE_BUILD_SHARED=OFF
#
#  MSVC 用 /MT 静态运行库（默认 /MD）
#      cmake -S . -B build -DJCBASE_MSVC_STATIC_RUNTIME=ON
#
#  警告即错误（默认关闭）
#      cmake -S . -B build -DJCBASE_WERROR=ON
#
# ----------------------------------------------------------------------------
#  产物布局（以 MSVC x64、Debug + Release 为例）
#
#      build-msvc-x64/JCBase-msvc-x64/
#      ├── Debug/
#      │   ├── bin/   jcbase.dll  jcbase.pdb
#      │   └── lib/   jcbase.lib            ← 导入库
#      └── Release/
#          ├── bin/   jcbase.dll  jcbase.pdb
#          └── lib/   jcbase.lib
#
#  静态库时 bin/ 为空，lib/ 里是完整的 .lib（MSVC）或 .a（MinGW）。
#  3 个编译器 × 2 个架构 × 2 个配置 = 12 个组合，各自落在自己的目录下。
# ============================================================================
