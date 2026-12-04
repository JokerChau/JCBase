#pragma once
#include <stdio.h>
#ifdef _WIN32
#include <windows.h>
#endif

typedef enum JC_Color {
    JC_TEST_COLOR_DEFAULT = 0,
    JC_TEST_COLOR_RED,
    JC_TEST_COLOR_GREEN,
    JC_TEST_COLOR_YELLOW,
    JC_TEST_COLOR_BLUE,
    JC_TEST_COLOR_MAGENTA,
    JC_TEST_COLOR_CYAN,
    JC_TEST_COLOR_WHITE,
} JC_Color;

static inline void color_printf(JC_Color color, const char* text) {
    if (!text) return;

#ifdef _WIN32
    {
        HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_SCREEN_BUFFER_INFO info;
        WORD old = 0;
        WORD attr;

        if (h == INVALID_HANDLE_VALUE) {
            fputs(text, stdout);
            return;
        }
        if (GetConsoleScreenBufferInfo(h, &info)) old = info.wAttributes;

        switch (color) {
        case JC_TEST_COLOR_RED:     attr = FOREGROUND_RED | FOREGROUND_INTENSITY; break;
        case JC_TEST_COLOR_GREEN:   attr = FOREGROUND_GREEN | FOREGROUND_INTENSITY; break;
        case JC_TEST_COLOR_YELLOW:  attr = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY; break;
        case JC_TEST_COLOR_BLUE:    attr = FOREGROUND_BLUE | FOREGROUND_INTENSITY; break;
        case JC_TEST_COLOR_MAGENTA: attr = FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_INTENSITY; break;
        case JC_TEST_COLOR_CYAN:    attr = FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY; break;
        case JC_TEST_COLOR_WHITE:   attr = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY; break;
        default:               attr = old; break;
        }

        SetConsoleTextAttribute(h, attr);
        fputs(text, stdout);
        fflush(stdout);              /* 不刷新的话，颜色会在恢复之后才输出 */
        SetConsoleTextAttribute(h, old);
    }
#else
    {
        int code;

        switch (color) {
        case JC_TEST_COLOR_RED:     code = 31; break;
        case JC_TEST_COLOR_GREEN:   code = 32; break;
        case JC_TEST_COLOR_YELLOW:  code = 33; break;
        case JC_TEST_COLOR_BLUE:    code = 34; break;
        case JC_TEST_COLOR_MAGENTA: code = 35; break;
        case JC_TEST_COLOR_CYAN:    code = 36; break;
        case JC_TEST_COLOR_WHITE:   code = 37; break;
        default:               code = 39; break;
        }
        printf("\033[%dm%s\033[0m", code, text);
    }
#endif
}

static int g_fail = 0;

#define CHECK(expr) do { \
    if (!(expr)) { \
        printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #expr); \
        ++g_fail; \
    } \
} while (0)

#define CHECK_EQ_INT(a, b) do { \
    long long _a = (long long)(a), _b = (long long)(b); \
    if (_a != _b) { \
        printf("FAIL %s:%d  %s == %s  (%lld != %lld)\n", \
               __FILE__, __LINE__, #a, #b, _a, _b); \
        ++g_fail; \
    } \
} while (0)
