#pragma once

#include "wheel_ex.h"
#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>

typedef struct JC_crazyString JC_crazyString;
typedef JC_crazyString* jc_czyString;

wheels jc_czyString jccstr_new(void);

wheels jc_czyString jccstr_newWithSize(size_t capacity);

wheels jc_czyString jccstr_newFrom(const char* content, size_t length);

wheels void jccstr_delete(jc_czyString str);

wheels const char* jccstr_view(jc_czyString str);

wheels char* jccstr_toCharArray(jc_czyString str);

wheels size_t jccstr_len(jc_czyString str);

wheels size_t jccstr_cap(jc_czyString str);

wheels char* jccstr_ptrAt(jc_czyString str, size_t index);

wheels char* jccstr_first(jc_czyString str);

wheels char* jccstr_last(jc_czyString str);

wheels char jccstr_getAt(jc_czyString str, size_t index);

wheels jc_czyString jccstr_changeAt(jc_czyString str, size_t index, char content);

wheels jc_czyString jccstr_changeFrom(jc_czyString str, size_t from, size_t length, const char* content);

wheels jc_czyString jccstr_endAt(jc_czyString str, size_t index);

wheels jc_czyString jccstr_clear(jc_czyString str);

wheels jc_czyString jccstr_removeAt(jc_czyString str, size_t index);

wheels jc_czyString jccstr_removeRange(jc_czyString str, size_t from, size_t to);

wheels jc_czyString jccstr_insertAt(jc_czyString str, size_t index, char content);

wheels jc_czyString jccstr_insertBytes(jc_czyString str, size_t index, const char* content, size_t length);

wheels jc_czyString jccstr_setContent(jc_czyString str, const char* content, size_t length);

wheels jc_czyString jccstr_reserve(jc_czyString str, size_t totalCapacity);

wheels jc_czyString jccstr_shrinkToFit(jc_czyString str);

wheels jc_czyString jccstr_reallocate(jc_czyString str, size_t capacity);

wheels jc_czyString jccstr_clone(jc_czyString str);

wheels jc_czyString jccstr_appendBytes(jc_czyString str, const char* content, size_t length);

wheels jc_czyString jccstr_append(jc_czyString str, jc_czyString other);

wheels jc_czyString jccstr_concat(jc_czyString a, jc_czyString b);

wheels bool jccstr_equals(jc_czyString self, jc_czyString obj);

wheels bool jccstr_equalsBytes(jc_czyString self, const char* const content, size_t length);

wheels bool jccstr_isEmpty(jc_czyString str);

wheels bool jccstr_isBlank(jc_czyString str);

wheels jc_czyString jccstr_readLine(FILE* file, bool skipRest);

wheels int jccstr_write(const jc_czyString str, FILE* file, bool newLine);

wheels void jccstr_reverse(jc_czyString str);

wheels int jccstr_compare(jc_czyString str, jc_czyString obj);

wheels int jccstr_compareBytes(jc_czyString self, const char* content, size_t length);

/*
wheels jc_czyString* jccstr_split(jc_czyString str, char delimiter,
                           bool keepEmpty, size_t* outCount);

wheels void jccstr_splitFree(jc_czyString* arr, size_t count);
*/