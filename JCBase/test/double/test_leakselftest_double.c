#include "double_check.h"
#include "../JCBase/JC_String.h"

/* 故意泄漏，用来验证 double_check 能报出来 */
int main(void) {
    dc_start();

    jc_String s = jcstr_newFrom("leak me");
    CHECK(s != NULL);

    return dc_report("LeakSelfTest");
}
