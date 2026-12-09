#include "ipc/snapshot.h"

#include <stdarg.h>
#include <stdio.h>

[[gnu::format(printf, 2, 3)]]
static void put(struct text *t, const char *format, ...)
{
    va_list args;
    size_t room = sizeof(t->data) - t->length;

    va_start(args, format);
    int n = vsnprintf(t->data + t->length, room, format, args);
    va_end(args);
    if (n > 0) {
        t->length += (size_t)n < room ? (size_t)n : room - 1;
    }
}

/* "name":{"last":..,"filtered":..}, with nulls while there are no readings */
static void put_value(struct text *t, const char *name, const struct window *w, double last,
                      double (*filter)(const struct window *))
{
    if (name) {
        put(t, "\"%s\":", name);
    }
    if (w->count) {
        put(t, "{\"last\":%.2f,\"filtered\":%.2f}", last, filter(w));
    } else {
        put(t, "{\"last\":null,\"filtered\":null}");
    }
}

static void put_sensor(struct text *t, const char *name, const struct sensor *s)
{
    put(t, "\"%s\":{\"ok\":%s,\"errors\":%u,", name, s->ok ? "true" : "false", s->errors);
}

void snapshot(const struct gateway *g, struct text *t)
{
    struct timespec now, wall;
    struct tm utc;
    char stamp[32];

    clock_gettime(CLOCK_MONOTONIC, &now);
    clock_gettime(CLOCK_REALTIME, &wall);
    gmtime_r(&wall.tv_sec, &utc);
    strftime(stamp, sizeof(stamp), "%Y-%m-%dT%H:%M:%SZ", &utc);

    t->length = 0;
    put(t, "{\"seq\":%llu,\"uptime_s\":%lld,\"time\":\"%s\",", g->seq,
        (long long)(now.tv_sec - g->started.tv_sec), stamp);

    put_sensor(t, "sht31", &g->sht31);
    put_value(t, "temperature_c", &g->temperature, g->temperature_last, window_mean);
    put(t, ",");
    put_value(t, "humidity_pct", &g->humidity, g->humidity_last, window_mean);
    put(t, "},");

    put_sensor(t, "adc", &g->adc);
    put(t, "\"vref\":%.1f,\"channels\":[", VREF);
    for (int c = 0; c < ADC_CHANNELS; c++) {
        if (c) {
            put(t, ",");
        }
        put_value(t, NULL, &g->channel[c], g->channel_last[c], window_mean);
    }
    put(t, "]},");

    put_sensor(t, "distance", &g->distance);
    put(t, "\"in_range\":%s,", g->in_range ? "true" : "false");
    put_value(t, "cm", &g->cm, g->cm_last, window_median);
    put(t, "},");

    put(t, "\"buttons\":{");
    for (int b = 0; b < BUTTONS; b++) {
        put(t, "%s\"sw%d\":{\"pressed\":%s,\"presses\":%u}", b ? "," : "", b + 1,
            g->hw->button_pressed(b) ? "true" : "false", g->presses[b]);
    }

    put(t, "},\"leds\":{\"fault\":%s,\"output\":%s}}\n", gateway_fault(g) ? "true" : "false",
        g->output ? "true" : "false");
}
