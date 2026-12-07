#include "double_check.h"
#include "../JCBase/JC_String.h"

int main(void) {
    dc_start();

    jc_String s = jcstr_newFrom("hello");
    CHECK(s != NULL);
    CHECK_EQ_INT(jcstr_getLength(s), 5);
    jcstr_delete(s);

    return dc_report("Smoke");
}
