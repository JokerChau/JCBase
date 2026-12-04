#pragma once

#include <ctype.h>
#include <string.h>
#include <stdbool.h>

typedef enum JC_SpaceMode {
    JC_SPACE_LOCALE = 0,
    JC_SPACE_ASCII,
} JC_SpaceMode;

// mode: 0 = 跟随 locale（标准 isspace）, 1 = 固定 ASCII 空白
// 未知 mode 行为和 0 一致，避免“意外把非空白当空白吞掉”
static inline bool isSpaceInternal(unsigned char c, JC_SpaceMode mode) {
	switch (mode) {
	case JC_SPACE_ASCII:
		return c == ' ' || c == '\t' || c == '\n' ||
			c == '\r' || c == '\v' || c == '\f';
	case JC_SPACE_LOCALE:
	default:
		return isspace((int)c) != 0;
	}
}

static inline int toLowerInternal(unsigned char c, JC_SpaceMode mode) {
	switch (mode) {
	case JC_SPACE_ASCII:
		return (c >= 'A' && c <= 'Z') ? c + ('a' - 'A') : c;
	default:
		return tolower((int)c);
	}
}

static inline int toUpperInternal(unsigned char c, JC_SpaceMode mode) {
	switch (mode) {
	case JC_SPACE_ASCII:
		return (c >= 'a' && c <= 'z') ? c - ('a' - 'A') : c;
	default:
		return toupper((int)c);
	}
}

// 忽略大小写的子串查找——needle 可为空串（空串是任何串的子串）
static inline bool containsIgnoreCase(const char* haystack, const char* needle, JC_SpaceMode mode) {
	size_t hayLen = strlen(haystack);
	size_t needleLen = strlen(needle);
	if (needleLen > hayLen) return false;

	for (size_t i = 0; i + needleLen <= hayLen; i++) {
		bool match = true;
		for (size_t j = 0; j < needleLen; j++) {
			if (toLowerInternal((unsigned char)haystack[i + j], mode) !=
				toLowerInternal((unsigned char)needle[j], mode)) {
				match = false;
				break;
			}
		}
		if (match) return true;
	}
	return false;
}

// 忽略大小写的字符串比较——返回 <0 / 0 / >0
static inline int compareIgnoreCase(const char* a, const char* b, JC_SpaceMode mode) {
	while (*a && *b) {
		int ca = toLowerInternal((unsigned char)*a, mode);
		int cb = toLowerInternal((unsigned char)*b, mode);
		if (ca != cb) return ca - cb;
		a++;
		b++;
	}
	return (unsigned char)*a - (unsigned char)*b;
}