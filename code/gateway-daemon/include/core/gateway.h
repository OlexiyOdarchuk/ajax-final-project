/* The state of the gateway and the sampling cycle that updates it. */
#ifndef IOGW_GATEWAY_H
#define IOGW_GATEWAY_H

#include <time.h>

#include "core/window.h"
#include "hw/hw.h"

struct sensor {
    const char *name;
    bool ok;
    unsigned errors;
};

/* all state of the daemon; only the main loop touches it */
struct gateway {
    const struct hw *hw;
    unsigned long long seq;
    struct timespec started;
    struct sensor sht31, adc, distance;
    struct window temperature, humidity, channel[ADC_CHANNELS], cm;
    double temperature_last, humidity_last, cm_last;
    int channel_last[ADC_CHANNELS];
    bool in_range;
    unsigned presses[BUTTONS];
    bool output;
};

void gateway_init(struct gateway *g, const struct hw *hw);
void gateway_sample(struct gateway *g);
void gateway_set_output(struct gateway *g, bool on);
bool gateway_fault(const struct gateway *g);

#endif
