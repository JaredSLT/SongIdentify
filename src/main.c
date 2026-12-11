#include "songid.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int cmd_fingerprint(int argc, char **argv)
{
    songid_fpcalc parsed;
    songid_result result;
    char *json;
    size_t cap;

    if (argc != 3 || argv[2][0] == '\0') {
        fprintf(stderr, "usage: songidentify fingerprint <file>\n");
        return 2;
    }
    if (songid_fpcalc_file(argv[2], &parsed) != 0) {
        fprintf(stderr, "fpcalc failed\n");
        return 1;
    }

    memset(&result, 0, sizeof result);
    result.ok = 1;
    result.engine = "chroma";
    result.path = argv[2];
    result.fingerprint = parsed.fingerprint;
    result.has_duration = 1;
    result.duration_sec = (double)parsed.duration_sec;

    cap = strlen(parsed.fingerprint) * 6u + strlen(argv[2]) * 6u + 256u;
    json = malloc(cap);
    if (json == NULL) {
        fprintf(stderr, "out of memory\n");
        songid_fpcalc_free(&parsed);
        return 1;
    }
    if (songid_json_write(&result, json, cap) != 0) {
        fprintf(stderr, "json write failed\n");
        free(json);
        songid_fpcalc_free(&parsed);
        return 1;
    }
    fputs(json, stdout);
    free(json);
    songid_fpcalc_free(&parsed);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: songidentify <audio>\n");
        return 2;
    }
    if (strcmp(argv[1], "fingerprint") == 0) {
        return cmd_fingerprint(argc, argv);
    }
    return 0;
}
