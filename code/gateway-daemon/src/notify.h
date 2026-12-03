/* Messages to systemd: the sd_notify protocol, without linking libsystemd. */
#ifndef IOGW_NOTIFY_H
#define IOGW_NOTIFY_H

/* "READY=1", "WATCHDOG=1"; does nothing outside a systemd service */
void notify_systemd(const char *message);

#endif
