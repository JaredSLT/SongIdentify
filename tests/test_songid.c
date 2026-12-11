#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <setjmp.h>
#include <cmocka.h>

#include <string.h>

#include "songid.h"

static void json_writer_emits_fixed_object(void **state)
{
    songid_result result;
    char buf[512];
    char *argv[] = {"/bin/echo", "hello", NULL};
    songid_proc_result proc;

    (void)state;
    memset(&result, 0, sizeof result);
    result.ok = 1;
    result.engine = "peak";
    result.has_score = 1;
    result.score = 0.5;
    result.title = "T";
    result.has_duration = 1;
    result.duration_sec = 1.5;

    assert_int_equal(songid_json_write(&result, buf, sizeof buf), 0);
    assert_string_equal(
        buf,
        "{\"ok\":true,\"engine\":\"peak\",\"score\":0.5,\"title\":\"T\","
        "\"artist\":null,\"path\":null,\"acoustid\":null,\"fingerprint\":null,"
        "\"duration_sec\":1.5}\n");

    result.title = "q\"uote";
    assert_int_equal(songid_json_write(&result, buf, sizeof buf), 0);
    assert_non_null(strstr(buf, "\\\""));

    memset(&proc, 0, sizeof proc);
    assert_int_equal(songid_proc_run(argv, 2000, &proc), 0);
    assert_non_null(proc.stdout_buf);
    assert_string_equal(proc.stdout_buf, "hello\n");
    assert_int_equal(proc.exit_code, 0);
    songid_proc_result_free(&proc);
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(json_writer_emits_fixed_object),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
