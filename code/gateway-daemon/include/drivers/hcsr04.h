/* HC-SR04 ultrasonic distance sensor; call gpio_init() first. */
#ifndef IOGW_DRIVERS_HCSR04_H
#define IOGW_DRIVERS_HCSR04_H

#include "hw/hw.h"

int hcsr04_init(void);
int hcsr04_read(double *cm); /* RANGE_* */

#endif
