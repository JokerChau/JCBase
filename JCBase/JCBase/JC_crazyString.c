#include "JC_crazyString.h"
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>
// #include <errno.h>

struct JC_crazyString {
	char* buffer;
	size_t len;
	size_t cap;
};

typedef enum {
	INITIAL_C_STRING_SIZE = 200,
	GROWTH = 2,
} cstrConfigs;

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

/* 求最大 size_t */
static size_t maxSize_t(size_t a, size_t b) { return a > b ? a : b; }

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
const char* jccstr_view(jc_czyString str) {
	if (!str) return NULL;
	return str->buffer;
}

/* 返回以 '\0' 结尾的拷贝；调用方 free。 */
char* jccstr_toCharArray(jc_czyString str) {
	if (!str) return NULL;
	char* cstr = (char*)malloc(str->cap + 1);
	if (!cstr) return NULL;
	memcpy(cstr, str->buffer, str->cap);
	return cstr;
}

/* 返回记录的 len；NULL 返回 0。 */
size_t jccstr_len(jc_czyString str) {
	if (!str) return 0;
	return str->len;
}

/* 返回记录的 cap；NULL 返回 0。 */
size_t jccstr_cap(jc_czyString str) {
	if (!str) return 0;
	return str->cap;
}

/* 返回 buffer + index 的可写指针；不检查边界。 */
char* jccstr_ptrAt(jc_czyString str, size_t index) {
	if (!str) return NULL;
	return str->buffer + index;
}

char* jccstr_first(jc_czyString str) {
	if (!str) return NULL;
	return str->buffer;
}

char* jccstr_last(jc_czyString str) {
	if (!str) return NULL;
	return str->buffer + str->len - 1;
}

/* 返回 buffer[index]；不检查边界。 */
char jccstr_getAt(jc_czyString str, size_t index) {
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
jc_czyString jccstr_removeRange(jc_czyString str, size_t from, size_t to) {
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
jc_czyString jccstr_reserve(jc_czyString str, size_t totalCapacity) {
	if (!str) return NULL;
	if (str->cap < totalCapacity) reallocate(str, totalCapacity);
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

/* 读取一行，带换行 */
jc_czyString jccstr_readLine(FILE* file, bool skipRest) {
	if (!file) return NULL;

	size_t cap = 200;
	size_t len = 0;
	char* buffer = (char*)malloc(cap);
	if (!buffer) return NULL;

	int ch;
	bool readAny = false;
	bool truncated = false;

	while ((ch = fgetc(file)) != EOF) {
		readAny = true;

		if (ch == '\n') break;

		if (ch == '\r') {
			int next = fgetc(file);
			if (next != '\n' && next != EOF) ungetc(next, file);
			break;
		}

		if (len + 1 >= cap) {
			if (cap > SIZE_MAX / GROWTH) {
				/* 无法再扩容：停止读取，保留已读内容 */
				truncated = true;
				break;
			}

			size_t newCap = cap * GROWTH;
			char* newBuf = (char*)realloc(buffer, newCap);
			if (!newBuf) {
				/* 分配失败：同样保留已读内容，不再 free */
				truncated = true;
				break;
			}
			buffer = newBuf;
			cap = newCap;
		}
		buffer[len++] = (char)ch;
	}

	if (ferror(file) || !readAny) {
		free(buffer);
		return NULL;
	}

	if (truncated && skipRest) {
		while ((ch = fgetc(file)) != EOF && ch != '\n');
	}

	buffer[len] = '\0';

	jc_czyString s = (jc_czyString)malloc(sizeof(struct JC_crazyString));
	if (!s) { free(buffer); return NULL; }
	s->buffer = buffer;
	s->len    = len;
	s->cap    = cap;
	return s;
}

int jccstr_write(const jc_czyString str, FILE* file, bool newLine) {
	if (!str || !file) return -1;

	if (str->len > 0 &&
		fwrite(str->buffer, 1, str->len, file) != str->len) {
		return -1;
		}
	if (newLine && fputc('\n', file) == EOF) return -1;

	return 0;
}

void jccstr_reverse(jc_czyString str) {
	if (!str || !str->len) return;
	for (size_t i = 0; i < str->len / 2; i++) {
		char tmp = str->buffer[i];
		str->buffer[i] = str->buffer[str->len - 1 - i];
		str->buffer[str->len - 1 - i] = tmp;
	}
}

int jccstr_compare(jc_czyString str, jc_czyString obj) {
	if (!str && !obj) return 0;
	if (!str) return -1;
	if (!obj) return 1;
	int r = strcmp(str->buffer, obj->buffer);
	return r < 0 ? -1 : r > 0 ? 1 : 0;
}

int jccstr_compareBytes(jc_czyString self, const char* content, size_t length) {
	if (!self && !content) return 0;
	if (!self) return -1;
	if (!content) return 1;
	size_t cmpLen = maxSize_t(self->len, length);
	int r = memcmp(self->buffer, content, cmpLen);
	return r < 0 ? -1 : r > 0 ? 1 : 0;
}

/* 按 delimiter 切分字符串。
 *
 * 参数：
 *   str       源字符串（不修改）
 *   delimiter 分隔符，只能是单个字节
 *   keepEmpty 是否保留长度为 0 的段（""）
 *   outCount  必传，返回结果数组的元素个数；失败时置 0
 *
 * 返回：
 *   成功：指向 jc_czyString 数组的指针，长度由 *outCount 给出；
 *         数组内不包含 NULL 元素，元素全部有效（*outCount 可以为 0）
 *   失败：NULL，并设置 errno（EINVAL 参数非法 / ENOMEM 内存不足 / EOVERFLOW 容量溢出）
 *
 * 所有权：
 *   调用方负责对每个元素调用 jccstr_delete，最后 free 数组本身。
 */
/*
jc_czyString* jccstr_split(jc_czyString str, char delimiter,
						   bool keepEmpty, size_t* outCount) {
	if (outCount) *outCount = 0;
	if (!str || !outCount) { errno = EINVAL; return NULL; }

	size_t cap = 4;
	size_t count = 0;
	jc_czyString* out = (jc_czyString*)malloc(cap * sizeof *out);
	if (!out) { errno = ENOMEM; return NULL; }

	size_t start = 0;

	for (size_t i = 0; i <= str->len; i++) {
		bool atEnd = (i == str->len);
		if (!atEnd && str->buffer[i] != delimiter) continue;

		size_t segLen = i - start;
		if (segLen > 0 || keepEmpty) {
			jc_czyString seg = jccstr_newFrom(str->buffer + start, segLen);
			if (!seg) { errno = ENOMEM; goto fail; }

			if (count == cap) {
				if (cap > SIZE_MAX / (2 * sizeof *out)) {
					jccstr_delete(seg);
					errno = EOVERFLOW;
					goto fail;
				}
				size_t newCap = cap * 2;
				jc_czyString* nb = (jc_czyString*)realloc(out, newCap * sizeof *out);
				if (!nb) {
					jccstr_delete(seg);
					errno = ENOMEM;
					goto fail;
				}
				out = nb;
				cap = newCap;
			}
			out[count++] = seg;
		}

		if (atEnd) break;
		start = i + 1;
	}

	*outCount = count;
	return out;

	fail:
		for (size_t k = 0; k < count; k++) jccstr_delete(out[k]);
	free(out);
	return NULL;
}

void jccstr_splitFree(jc_czyString* arr, size_t count) {
	if (!arr) return;
	for (size_t i = 0; i < count; i++) jccstr_delete(arr[i]);
	free(arr);
}
*/