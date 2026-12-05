#include "JC_crazyString.h"
#include "JC_StringStructures.h"
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>

struct JC_crazyString {
	char* buffer;
	size_t len;
	size_t cap;
};

/*
 * 设计原则：
 * 1. 对 NULL 实例、C 类型限制和硬件限制妥协；length 由库携带，可能影响 length 的接口会保证其准确性，
 *    例外是调用方通过 charAt（或强转 viewBuffer）直接修改 buffer。
 * 2. 优先级：string 语义 → buffer 语义 → 标准库实现 → 语言设计。
 *
 * 解释：
 * - NULL 实例返回 NULL；C 类型超限不修改；分配失败不操作；非 API 直接修改内容后果自负。
 * - string：从头部到 len 的 [0, len]；buffer：从头部到 cap 的 [0, cap)。
 * - 以上都无法解释时，按标准库实现或语言设计处理（通常为未定义行为）。
 */

/* 接管 content、length 和 capacity；实例分配失败返回 NULL。 */
static jc_czyString wrapString(char* content, size_t length, size_t capacity) {
	jc_czyString str = (jc_czyString)malloc(sizeof(*str));
	if (!str) return NULL;
	str->buffer = content;
	str->len = length;
	str->cap = capacity;
	return str;
}

/* 扩容到 wholeCapacity；失败时保持原状。 */
static jc_czyString reallocate(jc_czyString str, size_t wholeCapacity) {
	char* tempBuf = (char*)realloc(str->buffer, wholeCapacity);
	if (!tempBuf) return str;
	str->buffer = tempBuf;
	str->cap = wholeCapacity;
	return str;
}

/* 求最小 size_t */
static size_t minSize_t(size_t a, size_t b) { return a > b ? b : a; }

/* 创建空实例：cap = 1。 */
jc_czyString jccstr_new(void) {
	char* buffer = (char*)malloc(1);
	if (!buffer) return NULL;
	buffer[0] = '\0';
	jc_czyString str = wrapString(buffer, 0, 1);
	if (!str)free(buffer);
	return str;
}

/* 创建容量为 capacity 的空实例；capacity 为 0 返回 NULL。 */
jc_czyString jccstr_newWithSize(size_t capacity) {
	if (!capacity) return NULL;
	char* buffer = (char*)malloc(capacity);
	if (!buffer) return NULL;
	buffer[0] = '\0';
	jc_czyString str = wrapString(buffer, 0, capacity);
	if (!str)free(buffer);
	return str;
}

/* 拷贝 content 的前 length 字节；遇到 '\0' 时 len 截断；cap = length + 1。 */
jc_czyString jccstr_newFrom(const char* content, size_t length) {
	if (length == SIZE_MAX) return NULL;
	if (!content) return NULL;

	char* buffer = (char*)malloc(length + 1);
	if (!buffer) return NULL;

	memcpy(buffer, content, length);
	buffer[length] = '\0';

	const char* found = memchr(buffer, '\0', length);
	size_t len = found ? (size_t)(found - buffer) : length;

	jc_czyString str = wrapString(buffer, len, length + 1);
	if (!str) free(buffer);
	return str;
}

/* 释放实例；NULL 安全。 */
void jccstr_delete(jc_czyString str) {
	if (!str) return;
	if (str->buffer)free(str->buffer);
	free(str);
}

/* 返回内部 buffer 的只读视图；实例修改、扩容或释放后失效。 */
const char* jccstr_viewBuffer(jc_czyString str) {
	if (!str) return NULL;
	return str->buffer;
}

/* 返回以 '\0' 结尾的拷贝；调用方 free。 */
char* jccstr_toCharArray(jc_czyString str) {
	if (!str) return NULL;
	char* cstr = (char*)malloc(str->cap + 1);
	if (!cstr) return NULL;
	memcpy(cstr, str->buffer, str->cap + 1);
	return cstr;
}

/* 返回记录的 len；NULL 返回 0。 */
size_t jccstr_getLength(jc_czyString str) {
	if (!str) return 0;
	return str->len;
}

/* 返回记录的 cap；NULL 返回 0。 */
size_t jccstr_getCapacity(jc_czyString str) {
	if (!str) return 0;
	return str->cap;
}

/* 返回 buffer + index 的可写指针；不检查边界。 */
char* jccstr_charAt(jc_czyString str, size_t index) {
	if (!str) return NULL;
	return str->buffer + index;
}

/* 返回 buffer[index]；不检查边界。 */
char jccstr_viewAt(jc_czyString str, size_t index) {
	if (!str) return '\0';
	return str->buffer[index];
}

/* 写一个字节；content 为 '\0' 且 index <= len 时把 len 截到 index。 */
jc_czyString jccstr_changeAt(jc_czyString str, size_t index, char content) {
	if (!str) return NULL;
	str->buffer[index] = content;
	if (content == '\0' && str->len > index)str->len = index;
	return str;
}

/* 从 from 起覆盖 length 字节；按 content 中第一个 '\0' 或旧 len 更新 len；from > len 时只写 buffer。 */
jc_czyString jccstr_changeFrom(jc_czyString str, size_t from, size_t length, const char* content) {
	if (!str) return NULL;
	if (length > SIZE_MAX - from - 1) return str;

	if (from + length + 1 > str->cap) {
		reallocate(str, from + length + 1);
		if (str->cap < from + length + 1) return str;
	}

	bool noEnd = memchr(content, '\0', length) == NULL;

	memmove(str->buffer + from, content, length);

	if (!noEnd) {
		if (from <= str->len) {
			const char* found = memchr(str->buffer + from, '\0', length);
			if (found) str->len = found - str->buffer;
		}
	}
	else {
		if (from <= str->len && from + length > str->len) {
			str->buffer[from + length] = '\0';
			str->len = from + length;
		}
	}
	return str;
}

/* index <= len：直接截断；index > len：压缩 [0, index) 后重设 len。 */
jc_czyString jccstr_endAt(jc_czyString str, size_t index) {
	if (!str) return NULL;
	if (index <= str->len) {
		str->buffer[index] = '\0';
		str->len = index;
		return str;
	}
	size_t write = 0;
	for (size_t read = 0; read < index; ++read) {
		if (str->buffer[read] != '\0') {
			str->buffer[write++] = str->buffer[read];
		}
	}
	str->buffer[write] = '\0';
	str->len = write;
	return str;
}

/* 清空内容，保留容量。 */
jc_czyString jccstr_clear(jc_czyString str) {
	if (!str) return NULL;
	str->buffer[0] = '\0';
	str->len = 0;
	return str;
}

/* 删除 index 处字符；index == len 不处理；index > len 只操作 buffer。 */
jc_czyString jccstr_removeAt(jc_czyString str, size_t index) {
	if (!str || index == str->len) return str;
	if (index < str->len) {
		memmove(str->buffer + index, str->buffer + index + 1, str->len - index - 1);
		str->len--;
		str->buffer[str->len] = '\0';
	}
	else {
		memmove(str->buffer + index, str->buffer + index + 1, str->cap - index - 1);
	}
	return str;
}

/* 删除 [from, to)；from > len 时只操作 buffer。 */
jc_czyString jccstr_removeInRange(jc_czyString str, size_t from, size_t to) {
	if (!str) return str;

	if (from > str->len) {
		if (str->cap < to) return str;
		memmove(str->buffer + from, str->buffer + to, str->cap - to);
	}
	else {
		if (to > str->len) {
			str->buffer[from] = '\0';
			str->len = from;
		}
		else {
			if (str->len < to - 1) return str;
			memmove(str->buffer + from, str->buffer + to, str->len - to + 1);
			str->len -= to - from;
		}
	}
	return str;
}

/* 在 index 处插入一个字符；index > len 时只写 buffer，不改 len。 */
jc_czyString jccstr_insertAt(jc_czyString str, size_t index, char content) {
	if (!str) return NULL;
	if (str->len + 1 >= str->cap) {
		size_t tempCap = str->cap;
		reallocate(str, str->cap + 1);
		if (str->cap == tempCap)return str;
	}

	if (index > str->len) {
		/* buffer 语义：只写，不搬，不改 len */
		str->buffer[index] = content;
		return str;
	}

	if (str->len > SIZE_MAX - 2) return str;
	size_t need = str->len + 2;
	if (need > str->cap) {
		reallocate(str, need);
		if (str->cap < need) return str;
	}

	memmove(str->buffer + index + 1,
		str->buffer + index,
		str->len - index + 1);

	str->buffer[index] = content;

	if (content == '\0') str->len = index;
	else str->len++;
	return str;
}

/* 在 index 处插入 length 字节；按 content 中第一个 '\0' 更新 len；index > len 时只写 buffer。 */
jc_czyString jccstr_insertBytes(jc_czyString str, size_t index, const char* content, size_t length) {
	if (!str) return NULL;
	if (!length) return str;
	if (length > SIZE_MAX - str->len - 1) return str;

	const char* nul = memchr(content, '\0', length);
	size_t n = nul ? (size_t)(nul - content) : length;

	if (index > str->len) {
		/* buffer 语义：不搬，不改 len */
		if (index > SIZE_MAX - length) return str;
		size_t need = index + length;
		if (need > str->cap) {
			reallocate(str, need);
			if (str->cap < need) return str;
		}
		memmove(str->buffer + index, content, length);
		return str;
	}

	size_t need = str->len + length + 1;
	if (need > str->cap) {
		reallocate(str, need);
		if (str->cap < need) return str;
	}

	memmove(str->buffer + index + length,
		str->buffer + index,
		str->len - index);

	memmove(str->buffer + index, content, length);

	if (nul) {
		str->len = index + n;
	}
	else {
		str->len += length;
		str->buffer[str->len] = '\0';
	}
	return str;
}

/* 用 content 的前 length 字节替换内容；当前实现不扫描 '\0'。 */
jc_czyString jccstr_setContent(jc_czyString str, const char* content, size_t length) {
	if (!str) return NULL;
	if (!length) return str;
	if (length > SIZE_MAX - 1) return str;
	if (length >= str->cap) {
		reallocate(str, length + 1);
		if (str->cap < length + 1) return str;
	}
	memmove(str->buffer, content, length);
	str->buffer[length] = '\0';
	str->len = length;
	return str;
}

/* 只增不减地预分配容量。 */
jc_czyString jccstr_reserve(jc_czyString str, size_t wholeCapacity) {
	if (!str) return NULL;
	if (str->cap < wholeCapacity) reallocate(str, wholeCapacity);
	return str;
}

/* 收缩到 len + 1，丢弃残留。 */
jc_czyString jccstr_shrinkToFit(jc_czyString str) {
	if (!str) return NULL;
	return reallocate(str, str->len + 1);
}

/* 直接设置容量；容量 <= len 时截断。 */
jc_czyString jccstr_reallocate(jc_czyString str, size_t capacity) {
	if (!str) return NULL;
	reallocate(str, capacity);

	if (str->cap == capacity && str->len >= capacity) {
		str->len = capacity - 1;
		str->buffer[str->len] = '\0';
	}
	return str;
}

/* 完整克隆，包括残留。 */
jc_czyString jccstr_clone(jc_czyString str) {
	if (!str)return NULL;
	char* buffer = (char*)malloc(str->cap);
	if (!buffer)return NULL;
	memcpy(buffer, str->buffer, str->cap);
	jc_czyString tempStr = wrapString(buffer, str->len, str->cap);
	if (!tempStr)free(buffer);
	return tempStr;
}

/* 追加 length 字节；len 只推进到第一个 '\0'。 */
jc_czyString jccstr_appendBytes(jc_czyString str, const char* content, size_t length) {
	if (!str) return NULL;
	if (!length) return str;

	if (length > SIZE_MAX - str->len - 1) return str;
	size_t need = str->len + length + 1;

	if (need > str->cap) {
		reallocate(str, need);
		if (str->cap < need) return str;
	}

	const char* found = memchr(content, '\0', length);
	size_t want = found ? found - content : length;

	memmove(str->buffer + str->len, content, length);
	str->len += want;
	str->buffer[str->len] = '\0';
	return str;
}

/* 追加 other；允许自拼接；other 必须非 NULL。 */
jc_czyString jccstr_append(jc_czyString str, jc_czyString other) {
	if (!str) return NULL;
	if (!other->len) return str;

	size_t oldLen = str->len;
	size_t addLen = other->len;
	if (oldLen > SIZE_MAX - addLen - 1)return str;
	size_t need = oldLen + addLen + 1;

	if (need > str->cap) {
		jccstr_reserve(str, need);
		if (str->cap < need) return str;
	}

	/* 自拼接时 realloc 后 other->buffer 已更新，重新取 src。 */
	const char* src = (str == other) ? str->buffer : other->buffer;
	memmove(str->buffer + oldLen, src, addLen);
	str->buffer[oldLen + addLen] = '\0';

	char* p = str->buffer + oldLen;
	while (*p != '\0') p++;
	str->len = (size_t)(p - str->buffer);

	return str;
}

/* 新建 a + b；a、b 不变。 */
jc_czyString jccstr_concat(jc_czyString a, jc_czyString b) {
	if (!a || !b) return NULL;
	if (a->len > SIZE_MAX - b->len - 1) return NULL;

	size_t need = a->len + b->len + 1;
	jc_czyString out = jccstr_newWithSize(need);
	if (!out) return NULL;

	if (a->len) memmove(out->buffer, a->buffer, a->len);
	if (b->len) memmove(out->buffer + a->len, b->buffer, b->len);
	out->buffer[need - 1] = '\0';
	out->len = need - 1;

	return out;
}

/* 两个实例判等；同一地址（含两个 NULL）相等。 */
bool jccstr_equals(jc_czyString self, jc_czyString obj) {
	if (self == obj) return true;
	if (!self || !obj || self->len != obj->len) return false;
	return memcmp(self->buffer, obj->buffer, self->len) == 0;
}

/* 实例与 content 的前 length 字节判等；两个 NULL 相等。 */
bool jccstr_equalsBytes(jc_czyString self, const char* const content, size_t length) {
	if (!self || !content) {
		return self == NULL && content == NULL;
	}

	if (self->len != length) return false;

	return memcmp(self->buffer, content, length) == 0;
}

bool jccstr_isEmpty(jc_czyString str) {
	return !str || !str->len;
}

bool jccstr_isBlank(jc_czyString str) {
	if (!str) return true;
	for (size_t i = 0; i < str->len; i++) {
		unsigned char c = (unsigned char)str->buffer[i];
		if (!isspace(c)) return false;
	}
	return true;
}