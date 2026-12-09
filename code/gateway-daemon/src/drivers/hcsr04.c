/* HC-SR04: a 10 us pulse on TRIG, the width of the ECHO pulse is the distance.
 */
#include "drivers/hcsr04.h"

#include "drivers/gpio.h"
#include "platform/timing.h"

#define PIN_TRIG        23
#define PIN_ECHO        24
#define ECHO_TIMEOUT_NS 60000000LL
#define SOUND_CM_PER_S  34300.0

static struct gpiod_line_request *trig, *echo;
static struct gpiod_edge_event_buffer *events;

int hcsr04_init(void)
{
    static const unsigned trig_pin = PIN_TRIG, echo_pin = PIN_ECHO;

    trig = gpio_request(&trig_pin, 1, gpio_output());
    echo = gpio_request(&echo_pin, 1, gpio_input_edges());
    events = gpiod_edge_event_buffer_new(16);
    return trig && echo && events ? 0 : -1;
}

int hcsr04_read(double *cm)
{
    unsigned long long rise = 0, fall = 0;

    /* forget edges left from an earlier, late echo */
    while (gpiod_line_request_wait_edge_events(echo, 0) == 1) {
        if (gpiod_line_request_read_edge_events(echo, events, 16) <= 0) {
            break;
        }
    }

    if (gpiod_line_request_set_value(trig, PIN_TRIG, GPIOD_LINE_VALUE_ACTIVE) < 0) {
        return RANGE_ERROR;
    }
    sleep_us(10);
    if (gpiod_line_request_set_value(trig, PIN_TRIG, GPIOD_LINE_VALUE_INACTIVE) < 0) {
        return RANGE_ERROR;
    }

    /* the pulse width comes from the kernel timestamps of the two edges (set in
     * the IRQ) */
    long long deadline = now_ns() + ECHO_TIMEOUT_NS;

    while (!fall) {
        long long left = deadline - now_ns();

        if (left <= 0 || gpiod_line_request_wait_edge_events(echo, left) != 1) {
            break;
        }

        int n = gpiod_line_request_read_edge_events(echo, events, 16);

        if (n <= 0) {
            return RANGE_ERROR;
        }
        for (int i = 0; i < n; i++) {
            struct gpiod_edge_event *e = gpiod_edge_event_buffer_get_event(events, i);

            if (gpiod_edge_event_get_event_type(e) == GPIOD_EDGE_EVENT_RISING_EDGE) {
                rise = gpiod_edge_event_get_timestamp_ns(e);
            } else if (rise && !fall) {
                fall = gpiod_edge_event_get_timestamp_ns(e);
            }
        }
    }
    if (!rise) {
        return RANGE_ERROR; /* the sensor did not answer */
    }
    if (!fall) {
        return RANGE_OUT;
    }

    /* there and back */
    *cm = (fall - rise) / 1e9 * SOUND_CM_PER_S / 2.0;
    return *cm < 2.0 || *cm > 400.0 ? RANGE_OUT : RANGE_OK;
}
