/*
 * JCBase IO 模块独立测试
 *
 * 依据 docs/IO.md 断言四个接口：
 *   jcio_readLineString / jcio_readLineMutableString /
 *   jcio_writeLineString / jcio_writeLineMutableString
 *
 * 临时文件统一放在 D:\TempArea\DSHChat\double-build\，测试结束统一删除。
 * 所有读出的 String / MutableString 都 delete，所有 FILE* 都 fclose。
 */

#include "double_check.h"

#include "JC_IO.h"
#include "JC_String.h"
#include "JC_MutableString.h"
#include "JC_StringStructures.h"   /* 文档提到的 buffer / cap 字段，用于核对 */

#include <malloc.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define IO_DIR       "D:\\TempArea\\DSHChat\\double-build\\"
#define IO_PATH_MAX  512
#define IO_LONG_LEN  5000

static const char* const g_temp_files[] = {
    "io_t_empty.dat",
    "io_t_hello.dat",
    "io_t_hello_ms.dat",
    "io_t_nl.dat",
    "io_t_nl_ms.dat",
    "io_t_notrail.dat",
    "io_t_notrail_ms.dat",
    "io_t_crlf.dat",
    "io_t_crlf_ms.dat",
    "io_t_crlf_empty.dat",
    "io_t_crlf_empty_ms.dat",
    "io_t_cr.dat",
    "io_t_cr_ms.dat",
    "io_t_creof.dat",
    "io_t_creof_ms.dat",
    "io_t_long.dat",
    "io_t_long_ms.dat",
    "io_t_write_s.dat",
    "io_t_write_ms.dat",
    "io_t_nullargs.dat",
    "io_t_readonly.dat",
    "io_t_mixed.dat",
};

/* ------------------------------------------------------------------ 文件工具 */

static int io_path(char* out, size_t cap, const char* name) {
    int n = snprintf(out, cap, "%s%s", IO_DIR, name);
    return n > 0 && (size_t)n < cap;
}

static int io_make_file(const char* name, const char* data, size_t len, int append_newline) {
    char path[IO_PATH_MAX];
    if (!io_path(path, sizeof path, name)) return 0;

    FILE* fp = fopen(path, "wb");
    if (!fp) return 0;

    int ok = 1;
    if (len > 0 && fwrite(data, 1, len, fp) != len) ok = 0;
    if (append_newline && fputc('\n', fp) == EOF) ok = 0;
    if (fclose(fp) != 0) ok = 0;
    return ok;
}

static FILE* io_open(const char* name, const char* mode) {
    char path[IO_PATH_MAX];
    if (!io_path(path, sizeof path, name)) return NULL;
    return fopen(path, mode);
}

static void io_cleanup(void) {
    char path[IO_PATH_MAX];
    for (size_t i = 0; i < sizeof g_temp_files / sizeof g_temp_files[0]; ++i) {
        if (io_path(path, sizeof path, g_temp_files[i])) remove(path);
    }
}

/* jcio_readLineString 读完后 buffer 应收缩到 len + 1。
 * _msize 允许分配器取整，这里留 64 字节余量；若未收缩（仍是 200/6400）会失败。 */
static int io_block_matches_request(const char* buffer, size_t requested) {
    if (!buffer) return 0;
    size_t actual = _msize((void*)buffer);
    return actual >= requested && actual <= requested + 64;
}

/* ------------------------------------------------------------------ 状态码 */

static void test_status_codes(void) {
    CHECK_EQ_INT(JC_IO__NULL_FILE, -100);
    CHECK_EQ_INT(JC_IO__SUCCESSFUL_OP, 1000);
    CHECK_EQ_INT(JC_IO__WRITE_FAILED, 1001);
}

/* ------------------------------------------------------------------ 读：NULL fp */

static void test_read_string_null_file(void) {
    jc_String line = jcio_readLineString(NULL);

    CHECK(line != NULL);
    if (line) {
        CHECK_EQ_INT(jcstr_getStatus(line), JC_STR__INVALID_FILE_POINTER);
        CHECK_EQ_INT(jcstr_getLength(line), 0);
        CHECK(line->buffer == NULL);
    }

    jcstr_delete(line);
}

static void test_read_mutable_null_file(void) {
    jc_MutableString line = jcio_readLineMutableString(NULL);

    CHECK(line != NULL);
    if (line) {
        CHECK_EQ_INT(jcms_getStatus(line), JC_MS__INVALID_FILE_POINTER);
        CHECK_EQ_INT(jcms_getLength(line), 0);
        CHECK(jcms_viewBuffer(line) == NULL);
    }

    jcms_delete(line);
}

/* ------------------------------------------------------------------ 读：普通一行 */

static void test_read_string_basic(void) {
    CHECK(io_make_file("io_t_hello.dat", "hello", 5, 1));

    FILE* fp = io_open("io_t_hello.dat", "rb");
    CHECK(fp != NULL);
    if (!fp) return;

    jc_String line = jcio_readLineString(fp);
    CHECK(line != NULL);
    if (line) {
        CHECK_EQ_INT(jcstr_getStatus(line), JC_STR__AVAILABLE);
        CHECK_EQ_INT(jcstr_getLength(line), 5);
        CHECK(jcstr_equalsWithCh(line, "hello"));
        CHECK(io_block_matches_request(line->buffer, 6));
    }

    jc_String next = jcio_readLineString(fp);
    CHECK(next != NULL);
    if (next) {
        CHECK_EQ_INT(jcstr_getStatus(next), JC_STR__EOF);
    }

    jcstr_delete(line);
    jcstr_delete(next);
    fclose(fp);
}

static void test_read_mutable_basic(void) {
    CHECK(io_make_file("io_t_hello_ms.dat", "hello", 5, 1));

    FILE* fp = io_open("io_t_hello_ms.dat", "rb");
    CHECK(fp != NULL);
    if (!fp) return;

    jc_MutableString line = jcio_readLineMutableString(fp);
    CHECK(line != NULL);
    if (line) {
        CHECK_EQ_INT(jcms_getStatus(line), JC_MS__AVAILABLE);
        CHECK_EQ_INT(jcms_getLength(line), 5);
        CHECK(jcms_equalsWithCh(line, "hello"));
        CHECK(jcms_viewBuffer(line) != NULL);
        /* 文档：MutableString 缓冲区不收缩，cap 保持读取时大小 */
        CHECK(line->cap > (size_t)5 + 1);
    }

    jc_MutableString next = jcio_readLineMutableString(fp);
    CHECK(next != NULL);
    if (next) {
        CHECK_EQ_INT(jcms_getStatus(next), JC_MS__EOF);
    }

    jcms_delete(line);
    jcms_delete(next);
    fclose(fp);
}

/* ------------------------------------------------------------------ 读：空文件 */

static void test_read_string_empty_file(void) {
    CHECK(io_make_file("io_t_empty.dat", "", 0, 0));

    FILE* fp = io_open("io_t_empty.dat", "rb");
    CHECK(fp != NULL);
    if (!fp) return;

    jc_String first = jcio_readLineString(fp);
    CHECK(first != NULL);
    if (first) {
        CHECK_EQ_INT(jcstr_getStatus(first), JC_STR__EOF);
        CHECK_EQ_INT(jcstr_getLength(first), 0);
    }

    jc_String second = jcio_readLineString(fp);
    CHECK(second != NULL);
    if (second) {
        CHECK_EQ_INT(jcstr_getStatus(second), JC_STR__EOF);
        CHECK_EQ_INT(jcstr_getLength(second), 0);
    }

    jcstr_delete(first);
    jcstr_delete(second);
    fclose(fp);
}

static void test_read_mutable_empty_file(void) {
    CHECK(io_make_file("io_t_empty.dat", "", 0, 0));

    FILE* fp = io_open("io_t_empty.dat", "rb");
    CHECK(fp != NULL);
    if (!fp) return;

    jc_MutableString first = jcio_readLineMutableString(fp);
    CHECK(first != NULL);
    if (first) {
        CHECK_EQ_INT(jcms_getStatus(first), JC_MS__EOF);
        CHECK_EQ_INT(jcms_getLength(first), 0);
    }

    jc_MutableString second = jcio_readLineMutableString(fp);
    CHECK(second != NULL);
    if (second) {
        CHECK_EQ_INT(jcms_getStatus(second), JC_MS__EOF);
        CHECK_EQ_INT(jcms_getLength(second), 0);
    }

    jcms_delete(first);
    jcms_delete(second);
    fclose(fp);
}

/* ------------------------------------------------------------------ 读：只含换行 */

static void test_read_string_empty_line(void) {
    CHECK(io_make_file("io_t_nl.dat", "\n", 1, 0));

    FILE* fp = io_open("io_t_nl.dat", "rb");
    CHECK(fp != NULL);
    if (!fp) return;

    jc_String line = jcio_readLineString(fp);
    CHECK(line != NULL);
    if (line) {
        CHECK_EQ_INT(jcstr_getStatus(line), JC_STR__AVAILABLE);
        CHECK_EQ_INT(jcstr_getLength(line), 0);
        CHECK(jcstr_equalsWithCh(line, ""));
        CHECK(io_block_matches_request(line->buffer, 1));
    }

    jc_String eof = jcio_readLineString(fp);
    CHECK(eof != NULL);
    if (eof) {
        CHECK_EQ_INT(jcstr_getStatus(eof), JC_STR__EOF);
    }

    jcstr_delete(line);
    jcstr_delete(eof);
    fclose(fp);
}

static void test_read_mutable_empty_line(void) {
    CHECK(io_make_file("io_t_nl_ms.dat", "\n", 1, 0));

    FILE* fp = io_open("io_t_nl_ms.dat", "rb");
    CHECK(fp != NULL);
    if (!fp) return;

    jc_MutableString line = jcio_readLineMutableString(fp);
    CHECK(line != NULL);
    if (line) {
        CHECK_EQ_INT(jcms_getStatus(line), JC_MS__AVAILABLE);
        CHECK_EQ_INT(jcms_getLength(line), 0);
        CHECK(jcms_equalsWithCh(line, ""));
        CHECK(jcms_viewBuffer(line) != NULL);
        CHECK(line->cap > 1);   /* 未收缩到 len + 1 */
    }

    jc_MutableString eof = jcio_readLineMutableString(fp);
    CHECK(eof != NULL);
    if (eof) {
        CHECK_EQ_INT(jcms_getStatus(eof), JC_MS__EOF);
    }

    jcms_delete(line);
    jcms_delete(eof);
    fclose(fp);
}

/* ------------------------------------------------------------------ 读：末尾无换行 */

static void test_read_string_no_trailing_newline(void) {
    CHECK(io_make_file("io_t_notrail.dat", "abc", 3, 0));

    FILE* fp = io_open("io_t_notrail.dat", "rb");
    CHECK(fp != NULL);
    if (!fp) return;

    jc_String line = jcio_readLineString(fp);
    CHECK(line != NULL);
    if (line) {
        CHECK_EQ_INT(jcstr_getStatus(line), JC_STR__AVAILABLE);
        CHECK_EQ_INT(jcstr_getLength(line), 3);
        CHECK(jcstr_equalsWithCh(line, "abc"));
        CHECK(io_block_matches_request(line->buffer, 4));
    }

    jc_String eof = jcio_readLineString(fp);
    CHECK(eof != NULL);
    if (eof) {
        CHECK_EQ_INT(jcstr_getStatus(eof), JC_STR__EOF);
    }

    jcstr_delete(line);
    jcstr_delete(eof);
    fclose(fp);
}

static void test_read_mutable_no_trailing_newline(void) {
    CHECK(io_make_file("io_t_notrail_ms.dat", "abc", 3, 0));

    FILE* fp = io_open("io_t_notrail_ms.dat", "rb");
    CHECK(fp != NULL);
    if (!fp) return;

    jc_MutableString line = jcio_readLineMutableString(fp);
    CHECK(line != NULL);
    if (line) {
        CHECK_EQ_INT(jcms_getStatus(line), JC_MS__AVAILABLE);
        CHECK_EQ_INT(jcms_getLength(line), 3);
        CHECK(jcms_equalsWithCh(line, "abc"));
        CHECK(line->cap > (size_t)3 + 1);   /* 未收缩 */
    }

    jc_MutableString eof = jcio_readLineMutableString(fp);
    CHECK(eof != NULL);
    if (eof) {
        CHECK_EQ_INT(jcms_getStatus(eof), JC_MS__EOF);
    }

    jcms_delete(line);
    jcms_delete(eof);
    fclose(fp);
}

/* ------------------------------------------------------------------ 读：CRLF */

static void test_read_string_crlf(void) {
    CHECK(io_make_file("io_t_crlf.dat", "a\r\nb\r\nc", 7, 0));

    FILE* fp = io_open("io_t_crlf.dat", "rb");
    CHECK(fp != NULL);
    if (!fp) return;

    jc_String a = jcio_readLineString(fp);
    jc_String b = jcio_readLineString(fp);
    jc_String c = jcio_readLineString(fp);
    jc_String eof = jcio_readLineString(fp);

    CHECK(a != NULL);
    if (a) {
        CHECK_EQ_INT(jcstr_getStatus(a), JC_STR__AVAILABLE);
        CHECK_EQ_INT(jcstr_getLength(a), 1);
        CHECK(jcstr_equalsWithCh(a, "a"));
    }
    CHECK(b != NULL);
    if (b) {
        CHECK_EQ_INT(jcstr_getStatus(b), JC_STR__AVAILABLE);
        CHECK_EQ_INT(jcstr_getLength(b), 1);
        CHECK(jcstr_equalsWithCh(b, "b"));
    }
    CHECK(c != NULL);
    if (c) {
        CHECK_EQ_INT(jcstr_getStatus(c), JC_STR__AVAILABLE);
        CHECK_EQ_INT(jcstr_getLength(c), 1);
        CHECK(jcstr_equalsWithCh(c, "c"));
    }
    CHECK(eof != NULL);
    if (eof) {
        CHECK_EQ_INT(jcstr_getStatus(eof), JC_STR__EOF);
    }

    jcstr_delete(a);
    jcstr_delete(b);
    jcstr_delete(c);
    jcstr_delete(eof);
    fclose(fp);
}

static void test_read_string_crlf_empty(void) {
    CHECK(io_make_file("io_t_crlf_empty.dat", "\r\n", 2, 0));

    FILE* fp = io_open("io_t_crlf_empty.dat", "rb");
    CHECK(fp != NULL);
    if (!fp) return;

    jc_String line = jcio_readLineString(fp);
    CHECK(line != NULL);
    if (line) {
        CHECK_EQ_INT(jcstr_getStatus(line), JC_STR__AVAILABLE);
        CHECK_EQ_INT(jcstr_getLength(line), 0);
        CHECK(jcstr_equalsWithCh(line, ""));
    }

    jc_String eof = jcio_readLineString(fp);
    CHECK(eof != NULL);
    if (eof) {
        CHECK_EQ_INT(jcstr_getStatus(eof), JC_STR__EOF);
    }

    jcstr_delete(line);
    jcstr_delete(eof);
    fclose(fp);
}

static void test_read_mutable_crlf(void) {
    CHECK(io_make_file("io_t_crlf_ms.dat", "a\r\nb\r\nc", 7, 0));

    FILE* fp = io_open("io_t_crlf_ms.dat", "rb");
    CHECK(fp != NULL);
    if (!fp) return;

    jc_MutableString a = jcio_readLineMutableString(fp);
    jc_MutableString b = jcio_readLineMutableString(fp);
    jc_MutableString c = jcio_readLineMutableString(fp);
    jc_MutableString eof = jcio_readLineMutableString(fp);

    CHECK(a != NULL);
    if (a) {
        CHECK_EQ_INT(jcms_getStatus(a), JC_MS__AVAILABLE);
        CHECK_EQ_INT(jcms_getLength(a), 1);
        CHECK(jcms_equalsWithCh(a, "a"));
    }
    CHECK(b != NULL);
    if (b) {
        CHECK_EQ_INT(jcms_getStatus(b), JC_MS__AVAILABLE);
        CHECK_EQ_INT(jcms_getLength(b), 1);
        CHECK(jcms_equalsWithCh(b, "b"));
    }
    CHECK(c != NULL);
    if (c) {
        CHECK_EQ_INT(jcms_getStatus(c), JC_MS__AVAILABLE);
        CHECK_EQ_INT(jcms_getLength(c), 1);
        CHECK(jcms_equalsWithCh(c, "c"));
    }
    CHECK(eof != NULL);
    if (eof) {
        CHECK_EQ_INT(jcms_getStatus(eof), JC_MS__EOF);
    }

    jcms_delete(a);
    jcms_delete(b);
    jcms_delete(c);
    jcms_delete(eof);
    fclose(fp);
}

static void test_read_mutable_crlf_empty(void) {
    CHECK(io_make_file("io_t_crlf_empty_ms.dat", "\r\n", 2, 0));

    FILE* fp = io_open("io_t_crlf_empty_ms.dat", "rb");
    CHECK(fp != NULL);
    if (!fp) return;

    jc_MutableString line = jcio_readLineMutableString(fp);
    CHECK(line != NULL);
    if (line) {
        CHECK_EQ_INT(jcms_getStatus(line), JC_MS__AVAILABLE);
        CHECK_EQ_INT(jcms_getLength(line), 0);
        CHECK(jcms_equalsWithCh(line, ""));
    }

    jc_MutableString eof = jcio_readLineMutableString(fp);
    CHECK(eof != NULL);
    if (eof) {
        CHECK_EQ_INT(jcms_getStatus(eof), JC_MS__EOF);
    }

    jcms_delete(line);
    jcms_delete(eof);
    fclose(fp);
}

/* ------------------------------------------------------------------ 读：单独 CR */

static void test_read_string_lone_cr(void) {
    CHECK(io_make_file("io_t_cr.dat", "x\ry", 3, 0));

    FILE* fp = io_open("io_t_cr.dat", "rb");
    CHECK(fp != NULL);
    if (!fp) return;

    /* '\r' 结束第一行，后面的 'y' 被 ungetc，下一行读出 */
    jc_String first = jcio_readLineString(fp);
    jc_String second = jcio_readLineString(fp);
    jc_String eof = jcio_readLineString(fp);

    CHECK(first != NULL);
    if (first) {
        CHECK_EQ_INT(jcstr_getStatus(first), JC_STR__AVAILABLE);
        CHECK_EQ_INT(jcstr_getLength(first), 1);
        CHECK(jcstr_equalsWithCh(first, "x"));
    }
    CHECK(second != NULL);
    if (second) {
        CHECK_EQ_INT(jcstr_getStatus(second), JC_STR__AVAILABLE);
        CHECK_EQ_INT(jcstr_getLength(second), 1);
        CHECK(jcstr_equalsWithCh(second, "y"));
    }
    CHECK(eof != NULL);
    if (eof) {
        CHECK_EQ_INT(jcstr_getStatus(eof), JC_STR__EOF);
    }

    jcstr_delete(first);
    jcstr_delete(second);
    jcstr_delete(eof);
    fclose(fp);
}

static void test_read_string_cr_at_eof(void) {
    CHECK(io_make_file("io_t_creof.dat", "z\r", 2, 0));

    FILE* fp = io_open("io_t_creof.dat", "rb");
    CHECK(fp != NULL);
    if (!fp) return;

    jc_String line = jcio_readLineString(fp);
    jc_String eof = jcio_readLineString(fp);

    CHECK(line != NULL);
    if (line) {
        CHECK_EQ_INT(jcstr_getStatus(line), JC_STR__AVAILABLE);
        CHECK_EQ_INT(jcstr_getLength(line), 1);
        CHECK(jcstr_equalsWithCh(line, "z"));
    }
    CHECK(eof != NULL);
    if (eof) {
        CHECK_EQ_INT(jcstr_getStatus(eof), JC_STR__EOF);
    }

    jcstr_delete(line);
    jcstr_delete(eof);
    fclose(fp);
}

static void test_read_mutable_lone_cr(void) {
    CHECK(io_make_file("io_t_cr_ms.dat", "x\ry", 3, 0));

    FILE* fp = io_open("io_t_cr_ms.dat", "rb");
    CHECK(fp != NULL);
    if (!fp) return;

    jc_MutableString first = jcio_readLineMutableString(fp);
    jc_MutableString second = jcio_readLineMutableString(fp);
    jc_MutableString eof = jcio_readLineMutableString(fp);

    CHECK(first != NULL);
    if (first) {
        CHECK_EQ_INT(jcms_getStatus(first), JC_MS__AVAILABLE);
        CHECK_EQ_INT(jcms_getLength(first), 1);
        CHECK(jcms_equalsWithCh(first, "x"));
    }
    CHECK(second != NULL);
    if (second) {
        CHECK_EQ_INT(jcms_getStatus(second), JC_MS__AVAILABLE);
        CHECK_EQ_INT(jcms_getLength(second), 1);
        CHECK(jcms_equalsWithCh(second, "y"));
    }
    CHECK(eof != NULL);
    if (eof) {
        CHECK_EQ_INT(jcms_getStatus(eof), JC_MS__EOF);
    }

    jcms_delete(first);
    jcms_delete(second);
    jcms_delete(eof);
    fclose(fp);
}

static void test_read_mutable_cr_at_eof(void) {
    CHECK(io_make_file("io_t_creof_ms.dat", "z\r", 2, 0));

    FILE* fp = io_open("io_t_creof_ms.dat", "rb");
    CHECK(fp != NULL);
    if (!fp) return;

    jc_MutableString line = jcio_readLineMutableString(fp);
    jc_MutableString eof = jcio_readLineMutableString(fp);

    CHECK(line != NULL);
    if (line) {
        CHECK_EQ_INT(jcms_getStatus(line), JC_MS__AVAILABLE);
        CHECK_EQ_INT(jcms_getLength(line), 1);
        CHECK(jcms_equalsWithCh(line, "z"));
    }
    CHECK(eof != NULL);
    if (eof) {
        CHECK_EQ_INT(jcms_getStatus(eof), JC_MS__EOF);
    }

    jcms_delete(line);
    jcms_delete(eof);
    fclose(fp);
}

/* ------------------------------------------------------------------ 读：超长行 */

static char* io_make_long_content(void) {
    char* content = (char*)malloc(IO_LONG_LEN + 1);
    if (!content) return NULL;
    for (size_t i = 0; i < IO_LONG_LEN; ++i) {
        content[i] = (char)('a' + (int)(i % 26));
    }
    content[IO_LONG_LEN] = '\0';
    return content;
}

static int io_make_long_file(const char* name, const char* content) {
    size_t total = IO_LONG_LEN + 1 + 5;   /* 内容 + '\n' + "tail\n" */
    char* data = (char*)malloc(total);
    if (!data) return 0;

    memcpy(data, content, IO_LONG_LEN);
    size_t pos = IO_LONG_LEN;
    data[pos++] = '\n';
    memcpy(data + pos, "tail\n", 5);
    pos += 5;

    int ok = io_make_file(name, data, pos, 0);
    free(data);
    return ok;
}

static void test_read_string_long_line(void) {
    char* content = io_make_long_content();
    CHECK(content != NULL);
    if (!content) return;

    CHECK(io_make_long_file("io_t_long.dat", content));

    FILE* fp = io_open("io_t_long.dat", "rb");
    CHECK(fp != NULL);
    if (!fp) {
        free(content);
        return;
    }

    jc_String line = jcio_readLineString(fp);
    CHECK(line != NULL);
    if (line) {
        CHECK_EQ_INT(jcstr_getStatus(line), JC_STR__AVAILABLE);
        CHECK_EQ_INT(jcstr_getLength(line), IO_LONG_LEN);
        CHECK(jcstr_equalsWithCh(line, content));
        /* 收缩到 len + 1：5001 左右，绝不应停留在扩容后的 6400 字节 */
        CHECK(io_block_matches_request(line->buffer, (size_t)IO_LONG_LEN + 1));
    }

    jc_String tail = jcio_readLineString(fp);
    CHECK(tail != NULL);
    if (tail) {
        CHECK_EQ_INT(jcstr_getStatus(tail), JC_STR__AVAILABLE);
        CHECK_EQ_INT(jcstr_getLength(tail), 4);
        CHECK(jcstr_equalsWithCh(tail, "tail"));
    }

    jc_String eof = jcio_readLineString(fp);
    CHECK(eof != NULL);
    if (eof) {
        CHECK_EQ_INT(jcstr_getStatus(eof), JC_STR__EOF);
    }

    jcstr_delete(line);
    jcstr_delete(tail);
    jcstr_delete(eof);
    fclose(fp);
    free(content);
}

static void test_read_mutable_long_line(void) {
    char* content = io_make_long_content();
    CHECK(content != NULL);
    if (!content) return;

    CHECK(io_make_long_file("io_t_long_ms.dat", content));

    FILE* fp = io_open("io_t_long_ms.dat", "rb");
    CHECK(fp != NULL);
    if (!fp) {
        free(content);
        return;
    }

    jc_MutableString line = jcio_readLineMutableString(fp);
    CHECK(line != NULL);
    if (line) {
        CHECK_EQ_INT(jcms_getStatus(line), JC_MS__AVAILABLE);
        CHECK_EQ_INT(jcms_getLength(line), IO_LONG_LEN);
        CHECK(jcms_equalsWithCh(line, content));
        /* 文档：MutableString 不收缩，cap 为实际分配大小 */
        CHECK(line->cap >= (size_t)IO_LONG_LEN + 1);
        CHECK(line->cap > (size_t)IO_LONG_LEN + 1);
    }

    jc_MutableString tail = jcio_readLineMutableString(fp);
    CHECK(tail != NULL);
    if (tail) {
        CHECK_EQ_INT(jcms_getStatus(tail), JC_MS__AVAILABLE);
        CHECK_EQ_INT(jcms_getLength(tail), 4);
        CHECK(jcms_equalsWithCh(tail, "tail"));
    }

    jc_MutableString eof = jcio_readLineMutableString(fp);
    CHECK(eof != NULL);
    if (eof) {
        CHECK_EQ_INT(jcms_getStatus(eof), JC_MS__EOF);
    }

    jcms_delete(line);
    jcms_delete(tail);
    jcms_delete(eof);
    fclose(fp);
    free(content);
}

/* ------------------------------------------------------------------ 写：正常 */

static void test_write_string(void) {
    CHECK(io_make_file("io_t_write_s.dat", "", 0, 0));

    FILE* fp = io_open("io_t_write_s.dat", "w+b");
    CHECK(fp != NULL);
    if (!fp) return;

    jc_String hello = jcstr_newFrom("hello");
    jc_String empty = jcstr_newFrom("");
    CHECK(hello != NULL);
    CHECK(empty != NULL);

    CHECK_EQ_INT(jcio_writeLineString(fp, hello), JC_IO__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcio_writeLineString(fp, empty), JC_IO__SUCCESSFUL_OP);

    fflush(fp);
    rewind(fp);

    char buf[32] = { 0 };
    size_t n = fread(buf, 1, sizeof buf - 1, fp);
    CHECK_EQ_INT(n, 7);
    CHECK(memcmp(buf, "hello\n\n", 7) == 0);

    jcstr_delete(hello);
    jcstr_delete(empty);
    fclose(fp);
}

static void test_write_mutable(void) {
    CHECK(io_make_file("io_t_write_ms.dat", "", 0, 0));

    FILE* fp = io_open("io_t_write_ms.dat", "w+b");
    CHECK(fp != NULL);
    if (!fp) return;

    jc_MutableString hello = jcms_newFrom("hello");
    jc_MutableString empty = jcms_newFrom("");
    CHECK(hello != NULL);
    CHECK(empty != NULL);

    CHECK_EQ_INT(jcio_writeLineMutableString(fp, hello), JC_IO__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcio_writeLineMutableString(fp, empty), JC_IO__SUCCESSFUL_OP);

    fflush(fp);
    rewind(fp);

    char buf[32] = { 0 };
    size_t n = fread(buf, 1, sizeof buf - 1, fp);
    CHECK_EQ_INT(n, 7);
    CHECK(memcmp(buf, "hello\n\n", 7) == 0);

    jcms_delete(hello);
    jcms_delete(empty);
    fclose(fp);
}

/* ------------------------------------------------------------------ 写：参数检查 */

static void test_write_bad_args(void) {
    /* 检查顺序：fp 先于 str/ms */
    CHECK_EQ_INT(jcio_writeLineString(NULL, NULL), JC_IO__NULL_FILE);
    CHECK_EQ_INT(jcio_writeLineMutableString(NULL, NULL), JC_IO__NULL_FILE);

    jc_String str = jcstr_newFrom("x");
    jc_MutableString ms = jcms_newFrom("x");
    CHECK(str != NULL);
    CHECK(ms != NULL);

    CHECK_EQ_INT(jcio_writeLineString(NULL, str), JC_IO__NULL_FILE);
    CHECK_EQ_INT(jcio_writeLineMutableString(NULL, ms), JC_IO__NULL_FILE);

    FILE* fp = io_open("io_t_nullargs.dat", "w+b");
    CHECK(fp != NULL);
    if (fp) {
        CHECK_EQ_INT(jcio_writeLineString(fp, NULL), JC_STR__NULL);
        CHECK_EQ_INT(jcio_writeLineMutableString(fp, NULL), JC_MS__NULL);

        jc_String noBuf = jcstr_newFrom(NULL);
        jc_MutableString msNoBuf = jcms_newFrom(NULL);
        CHECK(noBuf != NULL);
        CHECK(msNoBuf != NULL);

        if (noBuf) {
            CHECK(noBuf->buffer == NULL);
            CHECK_EQ_INT(jcio_writeLineString(fp, noBuf), JC_STR__NULL_BUFFER);
        }
        if (msNoBuf) {
            CHECK(jcms_viewBuffer(msNoBuf) == NULL);
            CHECK_EQ_INT(jcio_writeLineMutableString(fp, msNoBuf), JC_MS__NULL_BUFFER);
        }

        jcstr_delete(noBuf);
        jcms_delete(msNoBuf);
        fclose(fp);
    }

    jcstr_delete(str);
    jcms_delete(ms);
}

/* ------------------------------------------------------------------ 写：失败 */

static void test_write_readonly_failure(void) {
    CHECK(io_make_file("io_t_readonly.dat", "seed", 4, 0));

    FILE* fp = io_open("io_t_readonly.dat", "rb");
    CHECK(fp != NULL);
    if (!fp) return;

    jc_String str = jcstr_newFrom("data");
    jc_String emptyStr = jcstr_newFrom("");
    jc_MutableString ms = jcms_newFrom("data");
    jc_MutableString emptyMs = jcms_newFrom("");

    CHECK(str != NULL);
    CHECK(emptyStr != NULL);
    CHECK(ms != NULL);
    CHECK(emptyMs != NULL);

    /* 非空内容：fwrite 失败 */
    CHECK_EQ_INT(jcio_writeLineString(fp, str), JC_IO__WRITE_FAILED);
    CHECK_EQ_INT(jcio_writeLineMutableString(fp, ms), JC_IO__WRITE_FAILED);

    /* 空内容：跳过 fwrite，但 fputc('\n') 仍应失败 */
    CHECK_EQ_INT(jcio_writeLineString(fp, emptyStr), JC_IO__WRITE_FAILED);
    CHECK_EQ_INT(jcio_writeLineMutableString(fp, emptyMs), JC_IO__WRITE_FAILED);

    jcstr_delete(str);
    jcstr_delete(emptyStr);
    jcms_delete(ms);
    jcms_delete(emptyMs);
    fclose(fp);
}

/* ------------------------------------------------------------------ 混合往返 */

static void test_round_trip_mixed(void) {
    CHECK(io_make_file("io_t_mixed.dat", "", 0, 0));

    FILE* fp = io_open("io_t_mixed.dat", "w+b");
    CHECK(fp != NULL);
    if (!fp) return;

    jc_String alpha = jcstr_newFrom("alpha");
    jc_MutableString empty = jcms_newFrom("");
    jc_String gamma = jcstr_newFrom("gamma");

    CHECK_EQ_INT(jcio_writeLineString(fp, alpha), JC_IO__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcio_writeLineMutableString(fp, empty), JC_IO__SUCCESSFUL_OP);
    CHECK_EQ_INT(jcio_writeLineString(fp, gamma), JC_IO__SUCCESSFUL_OP);

    fflush(fp);
    rewind(fp);

    jc_MutableString line1 = jcio_readLineMutableString(fp);
    jc_String line2 = jcio_readLineString(fp);
    jc_MutableString line3 = jcio_readLineMutableString(fp);
    jc_String eof = jcio_readLineString(fp);

    CHECK(line1 != NULL);
    if (line1) {
        CHECK_EQ_INT(jcms_getStatus(line1), JC_MS__AVAILABLE);
        CHECK_EQ_INT(jcms_getLength(line1), 5);
        CHECK(jcms_equalsWithCh(line1, "alpha"));
    }
    CHECK(line2 != NULL);
    if (line2) {
        CHECK_EQ_INT(jcstr_getStatus(line2), JC_STR__AVAILABLE);
        CHECK_EQ_INT(jcstr_getLength(line2), 0);
        CHECK(jcstr_equalsWithCh(line2, ""));
    }
    CHECK(line3 != NULL);
    if (line3) {
        CHECK_EQ_INT(jcms_getStatus(line3), JC_MS__AVAILABLE);
        CHECK_EQ_INT(jcms_getLength(line3), 5);
        CHECK(jcms_equalsWithCh(line3, "gamma"));
    }
    CHECK(eof != NULL);
    if (eof) {
        CHECK_EQ_INT(jcstr_getStatus(eof), JC_STR__EOF);
    }

    jcstr_delete(alpha);
    jcms_delete(empty);
    jcstr_delete(gamma);
    jcms_delete(line1);
    jcstr_delete(line2);
    jcms_delete(line3);
    jcstr_delete(eof);
    fclose(fp);
}

/* ------------------------------------------------------------------ main */

int main(void) {
    dc_start();

    test_status_codes();

    test_read_string_null_file();
    test_read_mutable_null_file();

    test_read_string_basic();
    test_read_mutable_basic();

    test_read_string_empty_file();
    test_read_mutable_empty_file();

    test_read_string_empty_line();
    test_read_mutable_empty_line();

    test_read_string_no_trailing_newline();
    test_read_mutable_no_trailing_newline();

    test_read_string_crlf();
    test_read_string_crlf_empty();
    test_read_mutable_crlf();
    test_read_mutable_crlf_empty();

    test_read_string_lone_cr();
    test_read_string_cr_at_eof();
    test_read_mutable_lone_cr();
    test_read_mutable_cr_at_eof();

    test_read_string_long_line();
    test_read_mutable_long_line();

    test_write_string();
    test_write_mutable();
    test_write_bad_args();
    test_write_readonly_failure();

    test_round_trip_mixed();

    io_cleanup();

    return dc_report("IO");
}
