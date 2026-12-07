#include "test_util.h"
#include "JC_IO.h"
#include "JC_String.h"
#include "JC_MutableString.h"

#include <stdlib.h>
#include <string.h>

static void big_title_print(const char* content) {
	color_printf(JC_TEST_COLOR_CYAN, content);
}

static void small_title_print(const char* content) {
	color_printf(JC_TEST_COLOR_YELLOW, content);
}

/* ========================================================================== */
/* readLineString                                                             */
/* ========================================================================== */
static void readLineString_normal() {
	small_title_print("readLineString_normal:\n");

	FILE* fp = tmpfile();
	CHECK(fp != NULL);
	if (!fp) return;

	fputs("hello\n", fp);
	rewind(fp);

	jc_String line = jcio_readLineString(fp);

	CHECK(line != NULL);
	if (line) {
		CHECK(jcstr_getStatus(line) == JC_STR__AVAILABLE);
		CHECK_EQ_INT(jcstr_getLength(line), 5);
		CHECK(jcstr_equalsWithCh(line, "hello"));
	}

	jcstr_delete(line);
	fclose(fp);
}

static void readLineString_empty_line() {
	small_title_print("readLineString_empty_line:\n");

	FILE* fp = tmpfile();
	CHECK(fp != NULL);
	if (!fp) return;

	fputs("\n", fp);
	rewind(fp);

	jc_String line = jcio_readLineString(fp);

	CHECK(line != NULL);
	if (line) {
		CHECK(jcstr_getStatus(line) == JC_STR__AVAILABLE);
		CHECK_EQ_INT(jcstr_getLength(line), 0);
	}

	jcstr_delete(line);
	fclose(fp);
}

static void readLineString_last_without_newline() {
	small_title_print("readLineString_last_without_newline:\n");

	FILE* fp = tmpfile();
	CHECK(fp != NULL);
	if (!fp) return;

	fputs("abc", fp);
	rewind(fp);

	jc_String line = jcio_readLineString(fp);

	CHECK(line != NULL);
	if (line) {
		CHECK(jcstr_getStatus(line) == JC_STR__AVAILABLE);
		CHECK(jcstr_equalsWithCh(line, "abc"));
	}

	jcstr_delete(line);
	fclose(fp);
}

static void readLineString_crlf() {
	small_title_print("readLineString_crlf:\n");

	FILE* fp = tmpfile();
	CHECK(fp != NULL);
	if (!fp) return;

	fputs("a\r\nb\n", fp);
	rewind(fp);

	jc_String first = jcio_readLineString(fp);
	jc_String second = jcio_readLineString(fp);

	int fail = 0;
	if (!first || !jcstr_equalsWithCh(first, "a")) fail = 1;
	if (!second || !jcstr_equalsWithCh(second, "b")) fail = 1;

	jcstr_delete(first);
	jcstr_delete(second);
	fclose(fp);
}

static void readLineString_eof() {
	small_title_print("readLineString_eof:\n");

	FILE* fp = tmpfile();
	CHECK(fp != NULL);
	if (!fp) return;

	jc_String line = jcio_readLineString(fp);

	CHECK(line != NULL);
	if (line) {
		CHECK(jcstr_getStatus(line) == JC_STR__EOF);
	}

	jcstr_delete(line);
	fclose(fp);
}

static void readLineString_null_file() {
	small_title_print("readLineString_null_file:\n");

	jc_String line = jcio_readLineString(NULL);

	CHECK(line != NULL);
	if (line) {
		CHECK(jcstr_getStatus(line) == JC_STR__INVALID_FILE_POINTER);
		CHECK_EQ_INT(jcstr_getLength(line), 0);
	}

	jcstr_delete(line);
}

/* ========================================================================== */
/* readLineMutableString                                                      */
/* ========================================================================== */
static void readLineMutableString_normal() {
	small_title_print("readLineMutableString_normal:\n");

	FILE* fp = tmpfile();
	CHECK(fp != NULL);
	if (!fp) return;

	fputs("hello\n", fp);
	rewind(fp);

	jc_MutableString line = jcio_readLineMutableString(fp);

	CHECK(line != NULL);
	if (line) {
		CHECK(jcms_getStatus(line) == JC_MS__AVAILABLE);
		CHECK_EQ_INT(jcms_getLength(line), 5);
		CHECK(jcms_equalsWithCh(line, "hello"));
	}

	jcms_delete(line);
	fclose(fp);
}

static void readLineMutableString_eof() {
	small_title_print("readLineMutableString_eof:\n");

	FILE* fp = tmpfile();
	CHECK(fp != NULL);
	if (!fp) return;

	jc_MutableString line = jcio_readLineMutableString(fp);

	CHECK(line != NULL);
	if (line) {
		CHECK(jcms_getStatus(line) == JC_MS__EOF);
	}

	jcms_delete(line);
	fclose(fp);
}

static void readLineMutableString_null_file() {
	small_title_print("readLineMutableString_null_file:\n");

	jc_MutableString line = jcio_readLineMutableString(NULL);

	CHECK(line != NULL);
	if (line) {
		CHECK(jcms_getStatus(line) == JC_MS__INVALID_FILE_POINTER);
	}

	jcms_delete(line);
}

/* ========================================================================== */
/* writeLineString                                                            */
/* ========================================================================== */
static void writeLineString_normal() {
	small_title_print("writeLineString_normal:\n");

	FILE* fp = tmpfile();
	CHECK(fp != NULL);
	if (!fp) return;

	jc_String str = jcstr_newFrom("hello");

	CHECK(jcio_writeLineString(fp, str) == JC_IO__SUCCESSFUL_OP);

	/* read back */
	rewind(fp);
	char buf[16] = { 0 };
	size_t n = fread(buf, 1, sizeof(buf) - 1, fp);

	CHECK_EQ_INT(n, 6);
	CHECK(strcmp(buf, "hello\n") == 0);

	jcstr_delete(str);
	fclose(fp);
}

static void writeLineString_null_file() {
	small_title_print("writeLineString_null_file:\n");

	jc_String str = jcstr_newFrom("hello");

	CHECK(jcio_writeLineString(NULL, str) == JC_IO__NULL_FILE);

	jcstr_delete(str);
}

static void writeLineString_null_str() {
	small_title_print("writeLineString_null_str:\n");

	FILE* fp = tmpfile();
	CHECK(fp != NULL);
	if (!fp) return;

	CHECK(jcio_writeLineString(fp, NULL) == JC_STR__NULL);

	fclose(fp);
}

static void writeLineString_null_buffer() {
	small_title_print("writeLineString_null_buffer:\n");

	FILE* fp = tmpfile();
	CHECK(fp != NULL);
	if (!fp) return;

	jc_String str = jcstr_newFrom(NULL);

	CHECK(jcio_writeLineString(fp, str) == JC_STR__NULL_BUFFER);

	jcstr_delete(str);
	fclose(fp);
}

/* ========================================================================== */
/* writeLineMutableString                                                     */
/* ========================================================================== */
static void writeLineMutableString_normal() {
	small_title_print("writeLineMutableString_normal:\n");

	FILE* fp = tmpfile();
	CHECK(fp != NULL);
	if (!fp) return;

	jc_MutableString ms = jcms_newFrom("hello");

	CHECK(jcio_writeLineMutableString(fp, ms) == JC_IO__SUCCESSFUL_OP);

	rewind(fp);
	char buf[16] = { 0 };
	size_t n = fread(buf, 1, sizeof(buf) - 1, fp);

	CHECK_EQ_INT(n, 6);
	CHECK(strcmp(buf, "hello\n") == 0);

	jcms_delete(ms);
	fclose(fp);
}

static void writeLineMutableString_null_file() {
	small_title_print("writeLineMutableString_null_file:\n");

	jc_MutableString ms = jcms_newFrom("hello");

	CHECK(jcio_writeLineMutableString(NULL, ms) == JC_IO__NULL_FILE);

	jcms_delete(ms);
}

static void writeLineMutableString_null_buffer() {
	small_title_print("writeLineMutableString_null_buffer:\n");

	FILE* fp = tmpfile();
	CHECK(fp != NULL);
	if (!fp) return;

	jc_MutableString ms = jcms_newFrom(NULL);

	CHECK(jcio_writeLineMutableString(fp, ms) == JC_MS__NULL_BUFFER);

	jcms_delete(ms);
	fclose(fp);
}

/* ========================================================================== */
/* round trip                                                                 */
/* ========================================================================== */
static void round_trip() {
	small_title_print("round_trip:\n");

	FILE* fp = tmpfile();
	CHECK(fp != NULL);
	if (!fp) return;

	jc_String first = jcstr_newFrom("alpha");
	jc_String second = jcstr_newFrom("beta");

	CHECK(jcio_writeLineString(fp, first) == JC_IO__SUCCESSFUL_OP);
	CHECK(jcio_writeLineString(fp, second) == JC_IO__SUCCESSFUL_OP);

	rewind(fp);

	jc_String a = jcio_readLineString(fp);
	jc_String b = jcio_readLineString(fp);

	int fail = 0;
	if (!a || !jcstr_equalsWithCh(a, "alpha")) fail = 1;
	if (!b || !jcstr_equalsWithCh(b, "beta")) fail = 1;

	jcstr_delete(first);
	jcstr_delete(second);
	jcstr_delete(a);
	jcstr_delete(b);
	fclose(fp);
}

int main(void) {
#ifdef _WIN32
	SetConsoleOutputCP(CP_UTF8);
#endif
	color_printf(JC_TEST_COLOR_GREEN, "Test begin!\n\n");

	big_title_print("\nreadLineString:\n\n");
	readLineString_normal();
	readLineString_empty_line();
	readLineString_last_without_newline();
	readLineString_crlf();
	readLineString_eof();
	readLineString_null_file();

	big_title_print("\nreadLineMutableString:\n\n");
	readLineMutableString_normal();
	readLineMutableString_eof();
	readLineMutableString_null_file();

	big_title_print("\nwriteLineString:\n\n");
	writeLineString_normal();
	writeLineString_null_file();
	writeLineString_null_str();
	writeLineString_null_buffer();

	big_title_print("\nwriteLineMutableString:\n\n");
	writeLineMutableString_normal();
	writeLineMutableString_null_file();
	writeLineMutableString_null_buffer();

	big_title_print("\nround trip:\n\n");
	round_trip();

	if (g_fail) printf("\n%d failure(s)\n", g_fail);
	printf("\ninput Enter to exit...");
	getchar();
	return g_fail != 0;
}
