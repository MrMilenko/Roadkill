/*
 * os_log.c: os_log.h (port code, not from the original game).
 *
 * stderr is reopened on the file itself, unbuffered, so every line is on disk at once, a crash's
 * last ones too. When stderr went somewhere before (a terminal: a Mac's double click opens the
 * binary in Terminal; a pipe or a redirect: scripts and CI), a thread follows the file and copies
 * it there, so it still shows what it always did; on a Windows build without a console there is
 * nowhere else and the file is all there is.
 */
#include "host/os/os_log.h"

#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <fcntl.h>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

#include "host/os/os.h"
#include "host/settings/settings.h"
#include "host/version.h"

static char path[1200];
static int to_file;
static int term_fd = -1, follow_fd = -1;
static volatile int stopping;

static void copy_some(void)
{
    char buf[4096];
    int n;
    while ((n = (int)read(follow_fd, buf, sizeof buf)) > 0) {
        int off = 0;
        while (off < n) {
            int w = (int)write(term_fd, buf + off, (unsigned)(n - off));
            if (w <= 0) return;
            off += w;
        }
    }
}

static void* follow(void* arg)
{
    (void)arg;
    while (!stopping) {
        copy_some();
        struct timespec t = {0, 50 * 1000000L};
        nanosleep(&t, NULL);
    }
    return NULL;
}

static void at_exit(void)
{
    fflush(stderr);
    if (follow_fd >= 0) copy_some();   /* the last lines on the terminal too */
}

void os_log_start(void)
{
    if (!settings_bool("debug.log_file", 1)) return;
    char prev[1200];
    snprintf(path, sizeof path, "%s/roadkill.log", settings_dir());
    snprintf(prev, sizeof prev, "%s/roadkill.prev.log", settings_dir());
    remove(prev);
    rename(path, prev);   /* the run before stays one more run */

    /* where stderr went before (a terminal, a pipe, a file; nothing on a windowed Windows build) */
    int saved = dup(2);
    fflush(stderr);
    if (!freopen(path, "w", stderr)) {
        /* stderr may be gone now: put the terminal back if there was one */
        if (saved >= 0) { dup2(saved, 2); close(saved); }
        return;
    }
    setvbuf(stderr, NULL, _IONBF, 0);
    to_file = 1;

    time_t now = time(NULL);
    char when[32] = "";
    struct tm* tm = localtime(&now);
    if (tm) strftime(when, sizeof when, "%Y-%m-%d %H:%M:%S", tm);
    fprintf(stderr, "Roadkill %s (%s), started %s\n", roadkill_version(), roadkill_platform(), when);

    /* the network provider's log is what a report of a network problem needs: on in the file
     * unless [debug] net_log / TM2_NET_LOG says otherwise */
    if (!getenv("TM2_NET_LOG") && !settings_str("debug.net_log", NULL)) os_setenv("TM2_NET_LOG", "1");

    atexit(at_exit);
    if (saved < 0) return;
    term_fd = saved;
    follow_fd = open(path, O_RDONLY | O_BINARY);
    if (follow_fd < 0) return;
    pthread_t th;
    if (pthread_create(&th, NULL, follow, NULL) == 0) pthread_detach(th);
    else { close(follow_fd); follow_fd = -1; }
}

const char* os_log_file(void) { return to_file ? path : NULL; }
