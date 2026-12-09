/*
 * iogwd: samples the board once per period, filters the readings and serves
 * them over a Unix socket. One thread, one poll() loop.
 */
#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/signalfd.h>
#include <sys/timerfd.h>
#include <unistd.h>

#include "core/gateway.h"
#include "ipc/server.h"
#include "platform/notify.h"

#define DEFAULT_SOCKET    "/run/iogw/iogw.sock"
#define DEFAULT_PERIOD_MS 1000
#define BLINK_MS          100

static void arm(int timer, long first_ms, long period_ms)
{
    struct itimerspec spec = {
        .it_value = {first_ms / 1000, first_ms % 1000 * 1000000},
        .it_interval = {period_ms / 1000, period_ms % 1000 * 1000000},
    };

    timerfd_settime(timer, 0, &spec, NULL);
}

static void drain_timer(int timer)
{
    uint64_t expirations;

    if (read(timer, &expirations, sizeof(expirations)) < 0) {
        return;
    }
}

/* sample, then a short flash of the run LED */
static void cycle(struct gateway *g, int blink)
{
    gateway_sample(g);
    g->hw->led(LED_RUN, true);
    arm(blink, BLINK_MS, 0);
    notify_systemd("WATCHDOG=1");
}

int main(int argc, char **argv)
{
    const char *path = DEFAULT_SOCKET;
    long period_ms = DEFAULT_PERIOD_MS;
    bool fake = false;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--fake") == 0) {
            fake = true;
        } else if (strcmp(argv[i], "--socket") == 0 && i + 1 < argc) {
            path = argv[++i];
        } else if (strcmp(argv[i], "--period-ms") == 0 && i + 1 < argc) {
            period_ms = strtol(argv[++i], NULL, 10);
        } else {
            fprintf(stderr, "usage: %s [--fake] [--socket PATH] [--period-ms N]\n", argv[0]);
            return 2;
        }
    }
    if (period_ms < 20) {
        period_ms = DEFAULT_PERIOD_MS;
    }

    sigset_t stop;

    sigemptyset(&stop);
    sigaddset(&stop, SIGTERM);
    sigaddset(&stop, SIGINT);
    sigprocmask(SIG_BLOCK, &stop, NULL);
    signal(SIGPIPE, SIG_IGN);

    const struct hw *hw = fake ? hw_fake() : hw_real();

    if (!hw) {
        return 1;
    }

    int signals = signalfd(-1, &stop, SFD_CLOEXEC);
    int tick = timerfd_create(CLOCK_MONOTONIC, TFD_CLOEXEC | TFD_NONBLOCK);
    int blink = timerfd_create(CLOCK_MONOTONIC, TFD_CLOEXEC | TFD_NONBLOCK);

    if (signals < 0 || tick < 0 || blink < 0) {
        perror("<3>cannot set up the event loop");
        return 1;
    }

    static struct gateway g;

    gateway_init(&g, hw);
    cycle(&g, blink); /* the socket opens with data already in it */

    int server = server_listen(path);

    if (server < 0) {
        fprintf(stderr, "<3>cannot listen on %s: %s\n", path, strerror(errno));
        return 1;
    }
    arm(tick, period_ms, period_ms);
    notify_systemd("READY=1");
    fprintf(stderr, "<6>listening on %s\n", path);

    enum {
        SIGNALS,
        TICK,
        BLINK,
        SERVER,
        BUTTON,
        SOURCES
    };
    struct pollfd fds[SOURCES] = {
        [SIGNALS] = {.fd = signals, .events = POLLIN},
        [TICK] = {.fd = tick, .events = POLLIN},
        [BLINK] = {.fd = blink, .events = POLLIN},
        [SERVER] = {.fd = server, .events = POLLIN},
        [BUTTON] = {.fd = hw->button_fd, .events = POLLIN}, /* ignored if -1 */
    };

    for (;;) {
        if (poll(fds, SOURCES, -1) < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("<3>poll");
            break;
        }
        if (fds[SIGNALS].revents) {
            break;
        }
        if (fds[BUTTON].revents) {
            hw->button_events(g.presses);
        }
        if (fds[TICK].revents) {
            drain_timer(tick);
            if (hw->button_fd < 0) {
                hw->button_events(g.presses);
            }
            cycle(&g, blink);
        }
        if (fds[BLINK].revents) {
            drain_timer(blink);
            hw->led(LED_RUN, false);
        }
        if (fds[SERVER].revents) {
            server_handle(server, &g);
        }
    }

    for (int l = 0; l < LEDS; l++) {
        hw->led(l, false);
    }
    unlink(path);
    return 0;
}
