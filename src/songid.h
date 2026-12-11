#ifndef SONGID_H
#define SONGID_H

#include <stddef.h>
#include <stdint.h>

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
    size_t stdout_len;
    int exit_code;
    int timed_out;
} songid_proc_result;

/* Run argv with no shell. argv is NULL-terminated and argv[0] is the program.
   Capture stdout, including embedded NUL bytes (stdout_len), and stop the
   process when timeout_ms elapses.
   Return 0 if the process was started, or -1 on setup failure. */
int songid_proc_run(char *const argv[], int timeout_ms, songid_proc_result *out);

void songid_proc_result_free(songid_proc_result *result);

typedef struct songid_fpcalc {
    int duration_sec;
    char *fingerprint;
} songid_fpcalc;

/* Parse fpcalc default text. Extra lines are ignored. Succeeds when a
   non-empty FINGERPRINT is present. duration_sec is the printed integer,
   including 0. */
int songid_fpcalc_parse(const char *text, songid_fpcalc *out);

void songid_fpcalc_free(songid_fpcalc *out);

/* argv is the fpcalc program (FPCALC, else fpcalc) and the path. Timeout is
   30 seconds. Non-zero exit or timeout is an error. */
int songid_fpcalc_file(const char *path, songid_fpcalc *out);

/* Decode with ffmpeg (FFMPEG, else ffmpeg) to native int16 mono 11025 Hz.
   The caller frees *samples. Timeout is 30 seconds. */
int songid_decode_pcm(const char *path, int16_t **samples, size_t *frame_count);

#endif
