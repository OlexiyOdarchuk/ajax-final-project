/* SHT31 temperature and humidity sensor over i2c-dev. */
#include "drivers/sht31.h"

#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <stdint.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "platform/timing.h"

#define DEVICE  "/dev/i2c-1"
#define ADDRESS 0x44

static int fd = -1;

/* CRC-8, polynomial 0x31, initial value 0xFF (datasheet) */
static uint8_t crc8(const uint8_t *data, int len)
{
    uint8_t crc = 0xff;

    for (int i = 0; i < len; i++) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; bit++) {
            crc = crc & 0x80 ? (uint8_t)((crc << 1) ^ 0x31) : (uint8_t)(crc << 1);
        }
    }
    return crc;
}

int sht31_read(double *temperature_c, double *humidity_pct)
{
    static const uint8_t measure[] = {0x24, 0x00}; /* high repeatability, no stretching */
    uint8_t d[6];                                  /* temperature, CRC, humidity, CRC */

    /* opened on demand and reopened after an error */
    if (fd < 0) {
        fd = open(DEVICE, O_RDWR | O_CLOEXEC);
        if (fd < 0) {
            return -1;
        }
        if (ioctl(fd, I2C_SLAVE, ADDRESS) < 0) {
            goto fail;
        }
    }
    if (write(fd, measure, sizeof(measure)) != sizeof(measure)) {
        goto fail;
    }
    sleep_us(16000); /* measurement time */
    if (read(fd, d, sizeof(d)) != sizeof(d)) {
        goto fail;
    }
    if (crc8(d, 2) != d[2] || crc8(d + 3, 2) != d[5]) {
        goto fail;
    }

    *temperature_c = -45.0 + 175.0 * ((d[0] << 8) | d[1]) / 65535.0;
    *humidity_pct = 100.0 * ((d[3] << 8) | d[4]) / 65535.0;
    return 0;
fail:
    close(fd);
    fd = -1;
    return -1;
}
