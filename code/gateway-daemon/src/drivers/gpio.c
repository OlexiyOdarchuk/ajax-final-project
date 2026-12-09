/* The GPIO chip (libgpiod v2), the three LEDs and the two buttons. */
#include "drivers/gpio.h"

#include <stdio.h>
#include <string.h>

#define CHIP_LABEL  "pinctrl-rp1" /* the 40-pin header of the Pi 5 */
#define DEBOUNCE_US 30000

static const unsigned button_pins[BUTTONS] = {5, 6};
static const unsigned led_pins[LEDS] = {[LED_FAULT] = 17, [LED_OUTPUT] = 27, [LED_RUN] = 22};

static struct gpiod_chip *chip;
static struct gpiod_line_request *leds, *buttons;
static struct gpiod_edge_event_buffer *events;

/* by label: the /dev/gpiochipN number depends on the kernel */
static struct gpiod_chip *open_chip(const char *label)
{
    for (int i = 0; i < 64; i++) {
        char path[32];

        snprintf(path, sizeof(path), "/dev/gpiochip%d", i);
        struct gpiod_chip *c = gpiod_chip_open(path);

        if (!c) {
            continue;
        }

        struct gpiod_chip_info *info = gpiod_chip_get_info(c);
        bool match = info && strcmp(gpiod_chip_info_get_label(info), label) == 0;

        gpiod_chip_info_free(info);
        if (match) {
            return c;
        }
        gpiod_chip_close(c);
    }
    return NULL;
}

struct gpiod_line_request *gpio_request(const unsigned *pins, size_t count,
                                        struct gpiod_line_settings *settings)
{
    struct gpiod_line_config *lines = gpiod_line_config_new();
    struct gpiod_request_config *config = gpiod_request_config_new();
    struct gpiod_line_request *result = NULL;

    if (lines && config && settings &&
        gpiod_line_config_add_line_settings(lines, pins, count, settings) == 0) {
        gpiod_request_config_set_consumer(config, "iogwd");
        result = gpiod_chip_request_lines(chip, config, lines);
    }
    gpiod_request_config_free(config);
    gpiod_line_config_free(lines);
    gpiod_line_settings_free(settings);
    return result;
}

struct gpiod_line_settings *gpio_output(void)
{
    struct gpiod_line_settings *s = gpiod_line_settings_new();

    if (s) {
        gpiod_line_settings_set_direction(s, GPIOD_LINE_DIRECTION_OUTPUT);
        gpiod_line_settings_set_output_value(s, GPIOD_LINE_VALUE_INACTIVE);
    }
    return s;
}

struct gpiod_line_settings *gpio_input_edges(void)
{
    struct gpiod_line_settings *s = gpiod_line_settings_new();

    if (s) {
        gpiod_line_settings_set_direction(s, GPIOD_LINE_DIRECTION_INPUT);
        gpiod_line_settings_set_edge_detection(s, GPIOD_LINE_EDGE_BOTH);
    }
    return s;
}

int gpio_init(void)
{
    chip = open_chip(CHIP_LABEL);
    if (!chip) {
        fprintf(stderr, "<3>GPIO chip " CHIP_LABEL " not found\n");
        return -1;
    }

    struct gpiod_line_settings *button = gpio_input_edges();

    if (button) {
        /* switch to ground: pull-up, pressed is the active level */
        gpiod_line_settings_set_bias(button, GPIOD_LINE_BIAS_PULL_UP);
        gpiod_line_settings_set_active_low(button, true);
        gpiod_line_settings_set_debounce_period_us(button, DEBOUNCE_US);
    }
    leds = gpio_request(led_pins, LEDS, gpio_output());
    buttons = gpio_request(button_pins, BUTTONS, button);
    events = gpiod_edge_event_buffer_new(16);
    if (!leds || !buttons || !events) {
        perror("<3>cannot request the LED and button lines");
        return -1;
    }
    return 0;
}

void gpio_led(enum led led, bool on)
{
    gpiod_line_request_set_value(leds, led_pins[led],
                                 on ? GPIOD_LINE_VALUE_ACTIVE : GPIOD_LINE_VALUE_INACTIVE);
}

int gpio_button_fd(void)
{
    return gpiod_line_request_get_fd(buttons);
}

void gpio_button_events(unsigned presses[BUTTONS])
{
    while (gpiod_line_request_wait_edge_events(buttons, 0) == 1) {
        int n = gpiod_line_request_read_edge_events(buttons, events, 16);

        if (n <= 0) {
            break;
        }
        for (int i = 0; i < n; i++) {
            struct gpiod_edge_event *e = gpiod_edge_event_buffer_get_event(events, i);

            /* lines are active-low, so a press is a logical rising edge */
            if (gpiod_edge_event_get_event_type(e) != GPIOD_EDGE_EVENT_RISING_EDGE) {
                continue;
            }
            for (int b = 0; b < BUTTONS; b++) {
                if (gpiod_edge_event_get_line_offset(e) == button_pins[b]) {
                    presses[b]++;
                }
            }
        }
    }
}

bool gpio_button_pressed(int button)
{
    return gpiod_line_request_get_value(buttons, button_pins[button]) == GPIOD_LINE_VALUE_ACTIVE;
}
