/* SHT31 temperature and humidity sensor (I2C). */
#ifndef IOGW_DRIVERS_SHT31_H
#define IOGW_DRIVERS_SHT31_H

int sht31_read(double *temperature_c, double *humidity_pct); /* 0 or -1 */

#endif
