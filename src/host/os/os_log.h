/*
 * os_log.h: the desktop's log file (port code, not from the original game).
 *
 * Everything Roadkill writes on stderr also goes to roadkill.log in the settings folder
 * (settings.h: settings_dir); the run before stays as roadkill.prev.log. The first line names the
 * version and platform. In the file the network provider's log is on ([debug] net_log), since a
 * network problem is hard to report without it. [debug] log_file = 0 (TM2_LOG_FILE=0) turns the
 * file off. The Xbox has its own (D:\roadkill.log, port/xbox/xbox_main.c).
 */
#ifndef ROADKILL_OS_LOG_H
#define ROADKILL_OS_LOG_H

/* first thing in main: stderr into the file (and on to the terminal when it was one) */
void os_log_start(void);
/* the file being written, or NULL */
const char* os_log_file(void);

#endif
