/* Access to the board, with a real and a fake implementation. */
#ifndef IOGW_HW_H
#define IOGW_HW_H

#include <stdbool.h>

#define ADC_CHANNELS 8
#define BUTTONS      2

enum led {
    LED_FAULT,
    LED_OUTPUT,
    LED_RUN,
    LEDS
};

/* distance() results */
enum {
    RANGE_OK = 0,
    RANGE_OUT = 1,
    RANGE_ERROR = -1
};

struct hw {
    int (*sht31)(double *temperature_c, double *humidity_pct); /* 0 or -1 */
    int (*adc)(int channel, int *raw);                         /* 0 or -1 */
    int (*distance)(double *cm);                               /* RANGE_* */
    void (*led)(enum led led, bool on);
    int button_fd; /* readable when there are button events; -1: call every cycle */
    void (*button_events)(unsigned presses[BUTTONS]);
    bool (*button_pressed)(int button);
};

/* NULL if the GPIO lines cannot be requested */
const struct hw *hw_real(void);
const struct hw *hw_fake(void);

#endif
