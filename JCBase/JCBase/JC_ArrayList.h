#pragma once

#include "wheel_ex.h"
#include <stddef.h>
#include "JC_ArrayListSrc.h"


// define types
struct JC_ArrayList;
typedef struct JC_ArrayList JC_ArrayList;
typedef JC_ArrayList* jc_ArrayList;

wheels jc_ArrayList jcal_inner_new(size_t sizeType, unsigned int flags, jcal_cloneFn clone, jcal_deleteFn del);

// recommended to use the macro jcal_newOf(type) to create an ArrayList instance, which is equivalent to calling jcal_inner_new(sizeof(type))
#define jcal_newOf(type) jcal_inner_new(sizeof(type), 0, NULL, NULL)

#define jcal_newOfWithFlags(type, flags) jcal_inner_new(sizeof(type), flags, NULL, NULL)

#define jcal_newOfAutoShrink(type) jcal_inner_new(sizeof(type), JC_AL_FLAG_AUTO_SHRINK, NULL, NULL)

// 注意：这里不做函数指针强转。回调签名写错时，编译器会直接报错，
// 而不是让它在某个平台上“碰巧能跑”。
#define jcal_newOfOwnElement(type, cloneFn, deleteFn) jcal_inner_new(sizeof(type), JC_AL_FLAG_OWN_ELEMENT, cloneFn, deleteFn)

wheels unsigned int jcal_getFlags(const jc_ArrayList list);

wheels int jcal_addFlags(jc_ArrayList list, unsigned int flags);

wheels int jcal_clearFlags(jc_ArrayList list, unsigned int flags);

wheels int jcal_setCallback(jc_ArrayList list, jcal_cloneFn cloneFn, jcal_deleteFn deleteFn);

wheels void jcal_delete(jc_ArrayList list);

wheels size_t jcal_getLength(const jc_ArrayList list);

wheels size_t jcal_getMaxLength(const jc_ArrayList list);

wheels int jcal_getStatus(const jc_ArrayList list);

wheels int jcal_setMaxLength(jc_ArrayList list, size_t count);

wheels int jcal_clear(jc_ArrayList list);

wheels int jcal_shrinkToFit(const jc_ArrayList list);

wheels int jcal_reserve(jc_ArrayList list, size_t capacity);

wheels int jcal_getAt(const JC_ArrayList* const list, size_t index,
    void* copyOut, void** addrOut);

wheels int jcal_setAt(JC_ArrayList* const list, size_t index, const void* const content);

wheels int jcal_pushBack(JC_ArrayList* const list, const void* const content);

wheels int jcal_pushFront(JC_ArrayList* const list, const void* const content);

wheels int jcal_insertAt(JC_ArrayList* const list, const void* const content, size_t index);

wheels int jcal_popBack(JC_ArrayList* const list);

wheels int jcal_popFront(JC_ArrayList* const list);

wheels int jcal_removeAt(JC_ArrayList* const list, size_t index);

wheels const char* jcal_statusToCharArray(int status);