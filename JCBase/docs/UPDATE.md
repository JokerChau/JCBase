# 更新日志<br>
## 版本26.1-α<br>
### 更新内容
> 全面更新了 **String** 模块，统一了 String 模块的接口设计，优化了其算法
> 将 **StringBuilder** 模块正式更名为 **MutableString** 来确立语义，并将其接口设计统一，同时优化了算法，进度近一半
> 对 **Scanner** 模块做出了一点小调整

## 版本26.3-α<br>
### 更新内容
> 更新了ArrayList模块，正在进行接口命名统一

## 版本26.4-α<br>
### 更新内容
> 添加了Arraylist的接口，正在进行接口命名统一

## 版本26.5-α<br>
### 更新内容
> 完成了String在进入2.0版的准备工作，统一了语义，检查了边界是否合乎预期，优化了部分算法<br>着手推进了一部分MutableString的内容

## 版本26.6-α<br>
### 更新内容
> 完成了String和MutableString在进入2.0版之前的所有准备工作

## 版本26.7-α<br>
### 更新内容
> 完成了ArrayList在进入2.0版之前的所有准备工作

## 版本26.8-β<br>
### 更新内容
> 完成了LinkedList接口，暂时砍掉了LinkedList大部分接口和哈希表

## 版本26.9-β<br>
### 更新内容
> 修复一些小BUG

## 版本2.0<br>
### 更新内容
> 正式发布

## 版本26.10-α<br>
### 更新内容
> 新增crazyString分支，为该分支添加如下接口
```c
// 三大构造
wheels jc_czyString jccstr_new(void);
wheels jc_czyString jccstr_newWithSize(size_t capacity);
wheels jc_czyString jccstr_newFrom(const char* content, size_t length);
// 析构
wheels void jccstr_delete(jc_czyString str);
// 视图，直接获取内部char*，const表明不要释放或修改，操作后出问题自行负责
wheels const char* jccstr_viewBuffer(jc_czyString str
// 将内部char*拷贝后返回，需要自行释放free
wheels char* jccstr_toCharArray(jc_czyString str);
// 获取内容长度，与C语义一致，截至\0
wheels size_t jccstr_getLength(jc_czyString str);
// 获取容量大小，与\0无关，与char*实际占用内存有关
wheels size_t jccstr_getCapacity(jc_czyString str);
// 修改某处内容，若传入\0为内容则和endAt同一行为
wheels jc_czyString jccstr_changeAt(jc_czyString str, size_t index, char content);
// 修改一定范围的内容
wheels jc_czyString jccstr_changeFrom(jc_czyString str, size_t from, size_t length, const char* content);
// 将某处设定为字符串截止符，同将假设一char*为Hello World\0非字面量的字符串数组某处改为\0
wheels jc_czyString jccstr_endAt(jc_czyString str, size_t index);
// 将截止符设置在第一位字符位置
wheels jc_czyString jccstr_clear(jc_czyString str);
// 将索引处字符去除
wheels jc_czyString jccstr_removeAt(jc_czyString str, size_t index);
// 将左闭右开区间内字符去除
wheels jc_czyString jccstr_removeInRange(jc_czyString str, size_t from, size_t to);
// 在索引处添加一个字符
wheels jc_czyString jccstr_insertAt(jc_czyString str, size_t index, char content);
// 直接设置内容
wheels jc_czyString jccstr_setContent(jc_czyString str, const char* content, size_t length);
// 为字符串预定空间
wheels size_t jccstr_reserve(jc_czyString str, size_t wholeCapacity);
// 释放多余内存，注意，第一个\0后的内存都将释放！！！！！！！！
wheels jc_czyString jccstr_shrinkToFit(jc_czyString str);
// 重新设置串容量，多出部分将截断
wheels jc_czyString jccstr_reallocate(jc_czyString str, size_t capacity);
// 克隆一份一样的字符串实例
wheels jc_czyString jccstr_clone(jc_czyString str);
// 追加 length 字节（遇 \0 截断）
wheels jc_czyString jccstr_appendBytes(jc_czyString str, const char* content, size_t length);
// 追加一个 C 字符串（strlen 决定长度）
wheels jc_czyString jccstr_appendCStr(jc_czyString str, const char* content);
// 把 other 的内容追加到 str 之后（允许 str == other 自拼接）
wheels jc_czyString jccstr_append(jc_czyString str, jc_czyString other);
// 把 a、b 拼接成一个新实例，a、b 不变
wheels jc_czyString jccstr_concat(jc_czyString a, jc_czyString b);
```
> 将crazyString拆出来了一个小包，若要单独使用crazyString，直接获取该小包相关内容即可

## 版本26.11-α<br>
### 更新内容
> 新增了jccstr_insertBytes接口，取消了jccstr_appendCStr接口<br>
新增了HTU示例文件和crazyString的README

## 版本26.12-α<br>
### 更新内容
> 删除了HTU示例<br>
添加了char* jccstr_charAt(jc_czyString str, size_t index)和char jccstr_viewAt(jc_czyString str, size_t index)两个接口

## 版本26.13-α<br>
### 更新内容
> ArrayList 新增"拥有模式"：通过 **clone / delete** 回调管理元素内部资源；不传回调时保持原有的字节模式，行为与之前一致
> 新增标签 `JC_AL_FLAG_OWN_ELEMENT`、接口 `jcal_setCallback`、宏 `jcal_newOfOwnElement`
> 标签操作拆分为 `jcal_addFlags`（按位或）与 `jcal_clearFlags`（按位取反再与），取代原先只能追加的 `jcal_setFlags`
> `jcal_getAt` 签名改为双出参 `(copyOut, addrOut)`，同时支持值语义（拷贝）与地址语义（取内部地址）；拥有模式下 copyOut 走 clone，addrOut 视为只读视图
> `jcal_clear`、`jcal_delete`、`jcal_removeAt`、`jcal_setAt` 在拥有模式下会调用 delete 回调；`jcal_clear` 的语义改为"销毁所有元素、保留容量"
> 新增状态码 `JC_AL__NO_CALLBACK`（未提供回调）与 `JC_AL__NOT_CALLBACK`（未开启拥有模式）
> 修复 `jcal_setFlags` 缺少返回值、函数走到末尾未返回的未定义行为
> 修复 `jcal_insertAt` 在 content 指向容器自身元素时，`alGrow` 的 realloc 导致源指针悬空的问题
> 修复 `insertAt` 中间插入时 clone 失败会留下重复字节的问题，改为先 clone 到临时缓冲
> `jcal_inner_new` 增加校验：开启拥有模式但缺少回调时置为 `JC_AL__NO_CALLBACK` 并清除标签

## 版本26.14-α<br>
### 更新内容
> ArrayList 重新调整了“拥有模式”（即容器通过回调自行持有的元素为深拷贝结果，深拷贝行为由调用方传入的回调决定
> LinkedList 新增“拥有模式”，通过标签 `JC_LL_FLAG_OWN_ELEMENT` 开启

## 版本26.15-α<br>
### 更新内容
> LinkedList 新增结点访问与操作接口
> 修复若干 ArrayList 和 LinkedList 的 BUG

## 版本26.16-α<br>
### 更新内容
> 新增测试
> 重新为 String 写 README

## 版本26.17-α<br>
### 更新内容
> 为除 crazyString 外的模块新增测试
> 重新为除 crazyString 外的模块写 README

## 版本26.18-β<br>
### 更新内容
> 为 crazyString 统一设计，并新增 equals/equalsBytes 和 isEmpty、isBlank 接口

## 版本3.0.0.0<br>
### 更新内容
> 修正 ArrayList、LinkedList 和 crazyString 三个模块的文档
> 修复 ArrayList 自动缩容模式下小容量的缩容失败问题
> 修改 crazyString 的 toCharArray 为拷贝 cap 字节

##  版本3.0.0.2<br>
### 更新内容
> 修正测试代码的小BUG
> 修正文档说明不清的问题

## 版本26.19-α<br>
### 更新内容
> 为 crazyString 新增 jccstr_read、jccstr_write、jccstr_reverse、jccstr_compare、jccstr_compareBytes 接口
> 完善 crazyString 中英文文档：补充新接口说明、文件读写与比较分组、compareBytes 的调用约定

## 版本26.20-β<br>
### 更新内容
> 修正了文档内容及导致各平台CI不通过的小BUG

## 版本26.21-β<br>
### 更新内容
> 统一 crazyString 的接口命名：`viewBuffer`→`view`、`charAt`→`ptrAt`、`viewAt`→`getAt`、`getLength`→`len`、`getCapacity`→`cap`、`removeInRange`→`removeRange`、`read`→`readLine`<br>将 `readLine` 的参数 `drain` 更名为 `skipRest`，`reserve` 的参数 `wholeCapacity` 更名为 `totalCapacity`
> 新增 `jccstr_first`、`jccstr_last` 接口，分别返回首字节与末字节的可写指针
> 修复 `jccstr_last` 未判断 NULL 导致崩溃的问题
> 同步更新 crazyString 中英文文档中的接口名称与说明