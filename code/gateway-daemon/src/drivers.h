/* The devices of the expansion board, one source file each. */
#ifndef IOGW_DRIVERS_H
#define IOGW_DRIVERS_H

#include "hw.h"

#include <gpiod.h>
#include <stddef.h>
#include <time.h>

static inline void sleep_us(long us)
{
	struct timespec ts = { .tv_sec = us / 1000000, .tv_nsec = (us % 1000000) * 1000 };

	nanosleep(&ts, NULL);
}

/* sht31.c: I2C */
int sht31_read(double *temperature_c, double *humidity_pct);

/* mcp3008.c: SPI */
int mcp3008_read(int channel, int *raw);

/* gpio.c: the GPIO chip, LEDs and buttons; gpio_init() comes first */
int gpio_init(void);
struct gpiod_line_request *gpio_request(const unsigned *pins, size_t count,
					struct gpiod_line_settings *settings);
struct gpiod_line_settings *gpio_output(void);
struct gpiod_line_settings *gpio_input_edges(void);
void gpio_led(enum led led, bool on);
int gpio_button_fd(void);
void gpio_button_events(unsigned presses[BUTTONS]);
bool gpio_button_pressed(int button);

/* hcsr04.c: ultrasonic distance sensor */
int hcsr04_init(void);
int hcsr04_read(double *cm); /* RANGE_* */

#endif
