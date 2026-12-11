#define _POSIX_C_SOURCE 200809L

#include "songid.h"

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static int elapsed_ms(const struct timespec *start)
{
    struct timespec now;
    long seconds;
    long nanos;
    long millis;

    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
        return 0;
    }
    seconds = (long)(now.tv_sec - start->tv_sec);
    nanos = now.tv_nsec - start->tv_nsec;
    if (nanos < 0) {
        seconds--;
        nanos += 1000000000L;
    }
    millis = seconds * 1000L + nanos / 1000000L;
    if (millis < 0) {
        return 0;
    }
    if (millis > 2000000000L) {
        return 2000000000;
    }
    return (int)millis;
}

static int grow(char **buf, size_t *cap, size_t len)
{
    size_t next = *cap * 2;
    char *fresh;

    if (next < *cap) {
        return -1;
    }
    fresh = realloc(*buf, next);
    if (fresh == NULL) {
        return -1;
    }
    *buf = fresh;
    *cap = next;
    (void)len;
    return 0;
}

static void reap(pid_t pid, int *status)
{
    for (;;) {
        pid_t waited = waitpid(pid, status, 0);
        if (waited < 0 && errno == EINTR) {
            continue;
        }
        return;
    }
}

int songid_proc_run(char *const argv[], int timeout_ms, songid_proc_result *out)
{
    int pipes[2];
    pid_t pid;
    char *buf;
    size_t cap = 256;
    size_t len = 0;
    struct timespec start;
    int timed_out = 0;
    int status = 0;

    if (argv == NULL || argv[0] == NULL || out == NULL || timeout_ms < 0) {
        return -1;
    }
    memset(out, 0, sizeof *out);

    if (pipe(pipes) != 0) {
        return -1;
    }

    pid = fork();
    if (pid < 0) {
        close(pipes[0]);
        close(pipes[1]);
        return -1;
    }
    if (pid == 0) {
        int devnull = open("/dev/null", O_RDONLY);

        close(pipes[0]);
        if (devnull >= 0) {
            dup2(devnull, STDIN_FILENO);
            if (devnull != STDIN_FILENO) {
                close(devnull);
            }
        }
        if (dup2(pipes[1], STDOUT_FILENO) < 0) {
            _exit(127);
        }
        if (pipes[1] != STDOUT_FILENO) {
            close(pipes[1]);
        }
        execvp(argv[0], argv);
        _exit(127);
    }

    close(pipes[1]);
    buf = malloc(cap);
    if (buf == NULL) {
        close(pipes[0]);
        kill(pid, SIGKILL);
        reap(pid, &status);
        return -1;
    }
    buf[0] = '\0';

    if (clock_gettime(CLOCK_MONOTONIC, &start) != 0) {
        close(pipes[0]);
        free(buf);
        kill(pid, SIGKILL);
        reap(pid, &status);
        return -1;
    }

    for (;;) {
        int remain = timeout_ms - elapsed_ms(&start);
        struct pollfd pfd;
        int polled;
        ssize_t got;

        if (remain <= 0) {
            timed_out = 1;
            kill(pid, SIGKILL);
            break;
        }

        pfd.fd = pipes[0];
        pfd.events = POLLIN;
        pfd.revents = 0;
        polled = poll(&pfd, 1, remain);
        if (polled < 0) {
            if (errno == EINTR) {
                continue;
            }
            close(pipes[0]);
            free(buf);
            kill(pid, SIGKILL);
            reap(pid, &status);
            return -1;
        }
        if (polled == 0) {
            timed_out = 1;
            kill(pid, SIGKILL);
            break;
        }
        if ((pfd.revents & (POLLERR | POLLNVAL)) != 0) {
            close(pipes[0]);
            free(buf);
            kill(pid, SIGKILL);
            reap(pid, &status);
            return -1;
        }
        if ((pfd.revents & (POLLIN | POLLHUP)) == 0) {
            continue;
        }
        if (len + 1 >= cap && grow(&buf, &cap, len) != 0) {
            close(pipes[0]);
            free(buf);
            kill(pid, SIGKILL);
            reap(pid, &status);
            return -1;
        }
        got = read(pipes[0], buf + len, cap - len - 1);
        if (got < 0) {
            if (errno == EINTR) {
                continue;
            }
            close(pipes[0]);
            free(buf);
            kill(pid, SIGKILL);
            reap(pid, &status);
            return -1;
        }
        if (got == 0) {
            break;
        }
        len += (size_t)got;
        buf[len] = '\0';
    }

    close(pipes[0]);
    reap(pid, &status);

    out->stdout_buf = buf;
    out->stdout_len = len;
    out->timed_out = timed_out;
    if (WIFEXITED(status)) {
        out->exit_code = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        out->exit_code = 128 + WTERMSIG(status);
    } else {
        out->exit_code = -1;
    }
    return 0;
}

void songid_proc_result_free(songid_proc_result *result)
{
    if (result == NULL) {
        return;
    }
    free(result->stdout_buf);
    result->stdout_buf = NULL;
}
