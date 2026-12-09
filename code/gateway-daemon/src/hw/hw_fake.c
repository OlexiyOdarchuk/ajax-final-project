/*
 * Simulated board for running on a PC (--fake). The file named by IOGW_FAKE_CTL
 * can hold: fail:sht31 fail:adc fail:distance range:far press:1 press:2
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hw/hw.h"

static bool control(const char *word)
{
    const char *path = getenv("IOGW_FAKE_CTL");
    char text[256] = "";
    FILE *f = path ? fopen(path, "r") : NULL;

    if (!f) {
        return false;
    }
    text[fread(text, 1, sizeof(text) - 1, f)] = '\0';
    fclose(f);
    return strstr(text, word) != NULL;
}

static int fake_sht31(double *temperature_c, double *humidity_pct)
{
    if (control("fail:sht31")) {
        return -1;
    }
    *temperature_c = 21.5;
    *humidity_pct = 40.0;
    return 0;
}

static int fake_adc(int channel, int *raw)
{
    if (control("fail:adc")) {
        return -1;
    }
    *raw = 100 * channel + 10;
    return 0;
}

static int fake_distance(double *cm)
{
    static unsigned count;

    if (control("fail:distance")) {
        return RANGE_ERROR;
    }
    if (control("range:far")) {
        return RANGE_OUT;
    }
    *cm = ++count % 5 == 0 ? 25.0 : 20.0; /* every fifth reading is an outlier */
    return RANGE_OK;
}

static void fake_led(enum led led, bool on)
{
    (void)led;
    (void)on;
}

static void fake_button_events(unsigned presses[BUTTONS])
{
    static bool was[BUTTONS];
    static const char *const words[BUTTONS] = {"press:1", "press:2"};

    for (int b = 0; b < BUTTONS; b++) {
        bool is = control(words[b]);

        if (is && !was[b]) {
            presses[b]++;
        }
        was[b] = is;
    }
}

static bool fake_button_pressed(int button)
{
    return control(button == 0 ? "press:1" : "press:2");
}

const struct hw *hw_fake(void)
{
    static const struct hw hw = {
        .sht31 = fake_sht31,
        .adc = fake_adc,
        .distance = fake_distance,
        .led = fake_led,
        .button_fd = -1,
        .button_events = fake_button_events,
        .button_pressed = fake_button_pressed,
    };

    return &hw;
}
