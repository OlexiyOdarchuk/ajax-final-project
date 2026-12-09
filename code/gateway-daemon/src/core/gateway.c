#include "core/gateway.h"

#include <stdio.h>

void gateway_init(struct gateway *g, const struct hw *hw)
{
    *g = (struct gateway){
        .hw = hw,
        .sht31 = {.name = "SHT31", .ok = true},
        .adc = {.name = "MCP3008", .ok = true},
        .distance = {.name = "HC-SR04", .ok = true},
    };
    clock_gettime(CLOCK_MONOTONIC, &g->started);
    for (int l = 0; l < LEDS; l++) {
        hw->led(l, false);
    }
}

bool gateway_fault(const struct gateway *g)
{
    return !g->sht31.ok || !g->adc.ok || !g->distance.ok;
}

void gateway_set_output(struct gateway *g, bool on)
{
    g->output = on;
    g->hw->led(LED_OUTPUT, on);
    fprintf(stderr, "<6>output LED %s\n", on ? "on" : "off");
}

/* log only the changes, count every failure */
static void sensor_result(struct sensor *s, bool ok)
{
    if (ok != s->ok) {
        fprintf(stderr, ok ? "<6>%s: reading again\n" : "<4>%s: read failed\n", s->name);
    }
    s->ok = ok;
    if (!ok) {
        s->errors++;
    }
}

/* A failed read empties the window, so old values never look current. */
static void sample_sht31(struct gateway *g)
{
    double temperature, humidity;
    bool ok = g->hw->sht31(&temperature, &humidity) == 0;

    sensor_result(&g->sht31, ok);
    if (ok) {
        window_push(&g->temperature, g->temperature_last = temperature);
        window_push(&g->humidity, g->humidity_last = humidity);
    } else {
        window_clear(&g->temperature);
        window_clear(&g->humidity);
    }
}

static void sample_adc(struct gateway *g)
{
    int raw[ADC_CHANNELS];
    bool ok = true;

    for (int c = 0; c < ADC_CHANNELS && ok; c++) {
        ok = g->hw->adc(c, &raw[c]) == 0;
    }
    sensor_result(&g->adc, ok);
    for (int c = 0; c < ADC_CHANNELS; c++) {
        if (ok) {
            window_push(&g->channel[c], g->channel_last[c] = raw[c]);
        } else {
            window_clear(&g->channel[c]);
        }
    }
}

static void sample_distance(struct gateway *g)
{
    double cm = 0;
    int range = g->hw->distance(&cm);

    sensor_result(&g->distance, range != RANGE_ERROR);
    g->in_range = range == RANGE_OK;
    if (g->in_range) {
        window_push(&g->cm, g->cm_last = cm);
    } else {
        window_clear(&g->cm);
    }
}

void gateway_sample(struct gateway *g)
{
    sample_sht31(g);
    sample_adc(g);
    sample_distance(g);
    g->hw->led(LED_FAULT, gateway_fault(g));
    g->seq++;
}
