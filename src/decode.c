#define _POSIX_C_SOURCE 200809L

#include "songid.h"

#include <stdlib.h>
#include <string.h>

int songid_decode_pcm(const char *path, int16_t **samples, size_t *frame_count)
{
    const char *prog;
    char *argv[13];
    songid_proc_result proc;
    size_t frames;
    int16_t *copy;

    if (samples == NULL || frame_count == NULL) {
        return -1;
    }
    *samples = NULL;
    *frame_count = 0;
    if (path == NULL) {
        return -1;
    }

    prog = getenv("FFMPEG");
    if (prog == NULL || prog[0] == '\0') {
        prog = "ffmpeg";
    }
    argv[0] = (char *)prog;
    argv[1] = "-v";
    argv[2] = "error";
    argv[3] = "-i";
    argv[4] = (char *)path;
    argv[5] = "-f";
    argv[6] = "s16le";
    argv[7] = "-ac";
    argv[8] = "1";
    argv[9] = "-ar";
    argv[10] = "11025";
    argv[11] = "pipe:1";
    argv[12] = NULL;

    memset(&proc, 0, sizeof proc);
    if (songid_proc_run(argv, 30000, &proc) != 0) {
        return -1;
    }
    if (proc.timed_out || proc.exit_code != 0) {
        songid_proc_result_free(&proc);
        return -1;
    }

    frames = proc.stdout_len / sizeof(int16_t);
    if (frames == 0) {
        songid_proc_result_free(&proc);
        return 0;
    }
    copy = malloc(frames * sizeof(int16_t));
    if (copy == NULL) {
        songid_proc_result_free(&proc);
        return -1;
    }
    memcpy(copy, proc.stdout_buf, frames * sizeof(int16_t));
    songid_proc_result_free(&proc);
    *samples = copy;
    *frame_count = frames;
    return 0;
}
