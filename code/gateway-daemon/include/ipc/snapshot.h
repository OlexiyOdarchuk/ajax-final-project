/* The gateway state as one line of JSON. */
#ifndef IOGW_SNAPSHOT_H
#define IOGW_SNAPSHOT_H

#include <stddef.h>

#include "core/gateway.h"

#define REPLY_MAX 4096
#define VREF      3.3

struct text {
    char data[REPLY_MAX];
    size_t length;
};

void snapshot(const struct gateway *g, struct text *t);

#endif
