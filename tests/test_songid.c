#define _POSIX_C_SOURCE 200809L

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <setjmp.h>
#include <cmocka.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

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

static void fpcalc_parse_fixture_text(void **state)
{
    songid_fpcalc parsed;

    (void)state;
    assert_int_equal(
        songid_fpcalc_parse("DURATION=12\nFINGERPRINT=AQABfixture\n", &parsed), 0);
    assert_int_equal(parsed.duration_sec, 12);
    assert_string_equal(parsed.fingerprint, "AQABfixture");
    songid_fpcalc_free(&parsed);
}

static void fpcalc_parse_zero_duration_stays_zero(void **state)
{
    songid_fpcalc parsed;

    (void)state;
    assert_int_equal(
        songid_fpcalc_parse(
            "FILE=ignored\nDURATION=0\nFINGERPRINT=AQABfixture\n", &parsed),
        0);
    assert_int_equal(parsed.duration_sec, 0);
    assert_string_equal(parsed.fingerprint, "AQABfixture");
    songid_fpcalc_free(&parsed);
}

static void fpcalc_file_uses_fake_program(void **state)
{
    songid_fpcalc parsed;

    (void)state;
    assert_int_equal(setenv("FPCALC", SONGID_FIXTURE_FPCALC, 1), 0);
    assert_int_equal(songid_fpcalc_file("ignored-path", &parsed), 0);
    assert_int_equal(parsed.duration_sec, 12);
    assert_string_equal(parsed.fingerprint, "AQABfixture");
    songid_fpcalc_free(&parsed);
}

static void put_u16(unsigned char *p, unsigned value)
{
    p[0] = (unsigned char)(value & 0xffu);
    p[1] = (unsigned char)((value >> 8) & 0xffu);
}

static void put_u32(unsigned char *p, unsigned value)
{
    p[0] = (unsigned char)(value & 0xffu);
    p[1] = (unsigned char)((value >> 8) & 0xffu);
    p[2] = (unsigned char)((value >> 16) & 0xffu);
    p[3] = (unsigned char)((value >> 24) & 0xffu);
}

static void decode_pcm_reads_wav(void **state)
{
    unsigned char header[44];
    int16_t pcm[32];
    char tmpl[] = "/tmp/songid-pcm-XXXXXX";
    int fd;
    size_t i;
    FILE *out;
    int16_t *samples = NULL;
    size_t frames = 0;
    unsigned data_bytes = (unsigned)sizeof pcm;

    (void)state;
    for (i = 0; i < 32; i++) {
        pcm[i] = (i % 2) == 0 ? 1000 : -1000;
    }
    memset(header, 0, sizeof header);
    memcpy(header + 0, "RIFF", 4);
    put_u32(header + 4, 36u + data_bytes);
    memcpy(header + 8, "WAVE", 4);
    memcpy(header + 12, "fmt ", 4);
    put_u32(header + 16, 16);
    put_u16(header + 20, 1);
    put_u16(header + 22, 1);
    put_u32(header + 24, 8000);
    put_u32(header + 28, 16000);
    put_u16(header + 32, 2);
    put_u16(header + 34, 16);
    memcpy(header + 36, "data", 4);
    put_u32(header + 40, data_bytes);

    fd = mkstemp(tmpl);
    assert_true(fd >= 0);
    out = fdopen(fd, "wb");
    assert_non_null(out);
    assert_int_equal(fwrite(header, 1, sizeof header, out), sizeof header);
    assert_int_equal(fwrite(pcm, 1, sizeof pcm, out), sizeof pcm);
    assert_int_equal(fclose(out), 0);

    assert_int_equal(songid_decode_pcm(tmpl, &samples, &frames), 0);
    unlink(tmpl);
    assert_non_null(samples);
    assert_true(frames >= 1);
    free(samples);
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(json_writer_emits_fixed_object),
        cmocka_unit_test(fpcalc_parse_fixture_text),
        cmocka_unit_test(fpcalc_parse_zero_duration_stays_zero),
        cmocka_unit_test(fpcalc_file_uses_fake_program),
        cmocka_unit_test(decode_pcm_reads_wav),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
