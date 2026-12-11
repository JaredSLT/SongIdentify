#define _POSIX_C_SOURCE 200809L

#include "songid.h"

#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static int parse_i32(const char *text, size_t length, int *value)
{
    char tmp[32];
    char *end;
    long parsed;

    if (length == 0 || length >= sizeof tmp) {
        return -1;
    }
    if (text[0] != '+' && text[0] != '-' && (text[0] < '0' || text[0] > '9')) {
        return -1;
    }
    memcpy(tmp, text, length);
    tmp[length] = '\0';
    errno = 0;
    parsed = strtol(tmp, &end, 10);
    if (end == tmp || *end != '\0' || errno == ERANGE) {
        return -1;
    }
    if (parsed > INT_MAX || parsed < INT_MIN) {
        return -1;
    }
    *value = (int)parsed;
    return 0;
}

int songid_fpcalc_parse(const char *text, songid_fpcalc *out)
{
    const char *cursor;
    int duration = 0;
    char *fingerprint = NULL;
    int have_fingerprint = 0;

    if (out == NULL) {
        return -1;
    }
    out->duration_sec = 0;
    out->fingerprint = NULL;
    if (text == NULL) {
        return -1;
    }

    cursor = text;
    while (*cursor != '\0') {
        const char *line = cursor;
        size_t length;
        const char *newline = strchr(cursor, '\n');

        if (newline != NULL) {
            length = (size_t)(newline - cursor);
            cursor = newline + 1;
        } else {
            length = strlen(cursor);
            cursor += length;
        }
        if (length > 0 && line[length - 1] == '\r') {
            length--;
        }

        if (length >= 9 && memcmp(line, "DURATION=", 9) == 0) {
            int parsed;

            if (parse_i32(line + 9, length - 9, &parsed) == 0) {
                duration = parsed;
            }
        } else if (length >= 12 && memcmp(line, "FINGERPRINT=", 12) == 0) {
            size_t flen = length - 12;
            char *copy;

            if (flen == 0) {
                free(fingerprint);
                fingerprint = NULL;
                have_fingerprint = 0;
                continue;
            }
            copy = malloc(flen + 1);
            if (copy == NULL) {
                free(fingerprint);
                return -1;
            }
            memcpy(copy, line + 12, flen);
            copy[flen] = '\0';
            free(fingerprint);
            fingerprint = copy;
            have_fingerprint = 1;
        }
    }

    if (!have_fingerprint) {
        free(fingerprint);
        return -1;
    }
    out->duration_sec = duration;
    out->fingerprint = fingerprint;
    return 0;
}

void songid_fpcalc_free(songid_fpcalc *out)
{
    if (out == NULL) {
        return;
    }
    free(out->fingerprint);
    out->fingerprint = NULL;
}

int songid_fpcalc_file(const char *path, songid_fpcalc *out)
{
    const char *prog;
    char *argv[3];
    songid_proc_result proc;
    int rc;

    if (out == NULL) {
        return -1;
    }
    out->duration_sec = 0;
    out->fingerprint = NULL;
    if (path == NULL) {
        return -1;
    }

    prog = getenv("FPCALC");
    if (prog == NULL || prog[0] == '\0') {
        prog = "fpcalc";
    }
    argv[0] = (char *)prog;
    argv[1] = (char *)path;
    argv[2] = NULL;

    memset(&proc, 0, sizeof proc);
    if (songid_proc_run(argv, 30000, &proc) != 0) {
        return -1;
    }
    if (proc.timed_out || proc.exit_code != 0 || proc.stdout_buf == NULL) {
        songid_proc_result_free(&proc);
        return -1;
    }
    rc = songid_fpcalc_parse(proc.stdout_buf, out);
    songid_proc_result_free(&proc);
    return rc;
}
