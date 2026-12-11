#ifndef SONGID_H
#define SONGID_H

#include <stddef.h>

typedef struct songid_result {
    int ok;
    char *engine;
    int has_score;
    double score;
    char *title;
    char *artist;
    char *path;
    char *acoustid;
    char *fingerprint;
    int has_duration;
    double duration_sec;
} songid_result;

/* Write one JSON object and a trailing newline. Return 0, or -1 if buf is too small. */
int songid_json_write(const songid_result *result, char *buf, size_t buflen);

typedef struct songid_proc_result {
    char *stdout_buf;
    int exit_code;
    int timed_out;
} songid_proc_result;

/* Run argv with no shell. argv is NULL-terminated and argv[0] is the program.
   Capture stdout and stop the process when timeout_ms elapses.
   Return 0 if the process was started, or -1 on setup failure. */
int songid_proc_run(char *const argv[], int timeout_ms, songid_proc_result *out);

void songid_proc_result_free(songid_proc_result *result);

#endif
