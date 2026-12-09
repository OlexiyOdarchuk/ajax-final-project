/* The GPIO chip (libgpiod v2), the LEDs and the buttons; gpio_init() comes first. */
#ifndef IOGW_DRIVERS_GPIO_H
#define IOGW_DRIVERS_GPIO_H

#include <gpiod.h>
#include <stddef.h>

#include "hw/hw.h"

int gpio_init(void);
struct gpiod_line_request *gpio_request(const unsigned *pins, size_t count,
                                        struct gpiod_line_settings *settings);
struct gpiod_line_settings *gpio_output(void);
struct gpiod_line_settings *gpio_input_edges(void);
void gpio_led(enum led led, bool on);
int gpio_button_fd(void);
void gpio_button_events(unsigned presses[BUTTONS]);
bool gpio_button_pressed(int button);

#endif
