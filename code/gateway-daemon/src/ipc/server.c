#define _GNU_SOURCE /* accept4 */

#include "ipc/server.h"

#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

#include "ipc/snapshot.h"
#include "platform/timing.h"

#define CLIENT_TIMEOUT_MS 1000
#define REQUEST_MAX       64

int server_listen(const char *path)
{
    struct sockaddr_un address = {.sun_family = AF_UNIX};

    if (strlen(path) >= sizeof(address.sun_path)) {
        errno = ENAMETOOLONG;
        return -1;
    }
    strcpy(address.sun_path, path);

    int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);

    if (fd < 0) {
        return -1;
    }
    unlink(path); /* left over after a crash */
    if (bind(fd, (struct sockaddr *)&address, sizeof(address)) < 0 || chmod(path, 0660) < 0 ||
        listen(fd, 8) < 0) {
        close(fd);
        return -1;
    }
    return fd;
}

/* one request line; the whole line has to arrive before the deadline */
static bool read_request(int fd, char *line, size_t size)
{
    long long deadline = now_ms() + CLIENT_TIMEOUT_MS;
    size_t length = 0;

    while (length < size - 1) {
        struct pollfd p = {.fd = fd, .events = POLLIN};
        long long left = deadline - now_ms();

        if (left <= 0 || poll(&p, 1, (int)left) <= 0) {
            return false;
        }

        ssize_t n = read(fd, line + length, size - 1 - length);

        if (n <= 0) {
            return false;
        }
        length += (size_t)n;
        line[length] = '\0';

        char *end = strchr(line, '\n');

        if (end) {
            *end = '\0';
            if (end > line && end[-1] == '\r') {
                end[-1] = '\0';
            }
            return true;
        }
    }
    line[0] = '\0'; /* too long: answered as an unknown command */
    return true;
}

static void reply(int client, const char *data, size_t length)
{
    /* fits into the socket buffer; a client that left is not an error */
    if (send(client, data, length, MSG_NOSIGNAL) < 0) {
        fprintf(stderr, "<4>client went away: %s\n", strerror(errno));
    }
}

void server_handle(int server, struct gateway *g)
{
    static const char unknown[] = "{\"error\": \"unknown command\"}\n";
    static struct text answer;
    char line[REQUEST_MAX + 1];
    int client = accept4(server, NULL, NULL, SOCK_CLOEXEC | SOCK_NONBLOCK);

    if (client < 0) {
        return;
    }
    if (read_request(client, line, sizeof(line))) {
        bool led = strcmp(line, "LED 1") == 0 || strcmp(line, "LED 0") == 0;

        if (led) {
            gateway_set_output(g, line[4] == '1');
        }
        if (led || strcmp(line, "GET") == 0) {
            snapshot(g, &answer);
            reply(client, answer.data, answer.length);
        } else {
            reply(client, unknown, sizeof(unknown) - 1);
        }
    }
    close(client);
}
