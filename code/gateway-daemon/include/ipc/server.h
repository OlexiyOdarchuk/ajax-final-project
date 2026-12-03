/* The Unix socket protocol: one request line, one JSON line, close. */
#ifndef IOGW_SERVER_H
#define IOGW_SERVER_H

#include "core/gateway.h"

/* listening socket, or -1 */
int server_listen(const char *path);
/* accept one client and answer it */
void server_handle(int server, struct gateway *g);

#endif
