#include "test_util.h"
#include "../JCBase/JC_String.h"
#include "../JCBase/JC_IO.h"

/* --------------------newFrom-------------------- */
// 传入 '\0' 或 NULL
static void newFrom_for_NULL() {
	printf("newFrom_for_NULL:\n");

	jc_String a = jcstr_newFrom('\0');
	jc_String b = jcstr_newFrom(NULL);

	CHECK(jcstr_getStatus(a) == JC_STR__NULL_BUFFER);
	CHECK(jcstr_getStatus(b) == JC_STR__NULL_BUFFER);

	jcstr_delete(a);
	jcstr_delete(b);
}

// 传入 "" 或 "\0"
static void newFrom_for_empty() {
	printf("newFrom_for_empty:\n");

	jc_String a = jcstr_newFrom("");
	jc_String b = jcstr_newFrom("\0");

	CHECK(jcstr_getStatus(a) == JC_STR__AVAILABLE);
	CHECK(jcstr_getStatus(b) == JC_STR__AVAILABLE);

	jcstr_delete(a);
	jcstr_delete(b);
}

// 传入字面量
static void newFrom_for_literal() {
	printf("newFrom_for_literal:\n");

	jc_String a = jcstr_newFrom("This is string literal");

	CHECK(jcstr_getStatus(a) == JC_STR__AVAILABLE);
	CHECK(jcio_writeLineString(stdout, a) == JC_IO__SUCCESSFUL_OP);

	jcstr_delete(a);
}

// 传入变量
static void newFrom_for_var() {
	printf("newFrom_for_var:\n");

	char a[19] = "This is string var";
	jc_String b = jcstr_newFrom(a);

	CHECK(jcstr_getStatus(b) == JC_STR__AVAILABLE);
	CHECK(jcio_writeLineString(stdout, b) == JC_IO__SUCCESSFUL_OP);

	jcstr_delete(b);
}


/* --------------------delete-------------------- */
// 传入 NULL
static void delete_for_NULL() {
	printf("delete_for_NULL:\n");

	jcstr_delete(NULL);
}

// 传入正常实例（buffer 非 NULL）
static void delete_for_normal() {
	printf("delete_for_normal:\n");

	jc_String a = jcstr_newFrom("This is string literal");
	CHECK(a != NULL);
	jcstr_delete(a);
}

// 传入 buffer 为 NULL 的实例
static void delete_for_null_buffer() {
	printf("delete_for_null_buffer:\n");

	jc_String a = jcstr_newFrom(NULL);
	CHECK(a != NULL);
	jcstr_delete(a);
}


/* --------------------getStatus-------------------- */
// 传入 NULL
static void getStatus_for_NULL() {
	printf("getStatus_for_NULL:\n");
	CHECK(jcstr_getStatus(NULL) == JC_STR__NULL);
}

// 传入实例
static void getStatus_for_inst() {
	printf("getStatus_for_inst:\n");

	jc_String a = jcstr_newFrom("This is string literal");
	CHECK(jcstr_getStatus(a) == JC_STR__AVAILABLE || jcstr_getStatus(a) == JC_STR__NULL_BUFFER || jcstr_getStatus(a) == JC_STR__NULL);
	jcstr_delete(a);
}


int main(void) {
	printf("Test begin!\n\n");

	printf("newFrom:\n\n");
	/* newFrom 测试 */
	newFrom_for_NULL();
	newFrom_for_empty();
	newFrom_for_literal();
	newFrom_for_var();

	printf("delete:\n\n");
	/* delete 测试 */
	delete_for_NULL();
	delete_for_normal();
	delete_for_null_buffer();

	printf("getStatus:\n\n");
	/* getStatus 测试 */
	getStatus_for_NULL();
	getStatus_for_inst();
	
    if (g_fail) printf("\n%d failure(s)\n", g_fail);
	printf("\ninput Enter to exit...");
	getchar();
    return g_fail != 0;
}
