/* MCP3008 10-bit ADC over spidev. */
#include "drivers/mcp3008.h"

#include <fcntl.h>
#include <linux/spi/spidev.h>
#include <stdint.h>
#include <sys/ioctl.h>
#include <unistd.h>

#define DEVICE   "/dev/spidev0.0"
#define SPEED_HZ 1000000

static int fd = -1;

int mcp3008_read(int channel, int *raw)
{
    /* start bit; single-ended + channel number; one more byte to clock the result
     * out */
    uint8_t tx[3] = {0x01, (uint8_t)(0x80 | (channel << 4)), 0x00};
    uint8_t rx[3] = {0};
    struct spi_ioc_transfer transfer = {
        .tx_buf = (uintptr_t)tx,
        .rx_buf = (uintptr_t)rx,
        .len = sizeof(tx),
        .speed_hz = SPEED_HZ,
        .bits_per_word = 8,
    };

    if (fd < 0) {
        fd = open(DEVICE, O_RDWR | O_CLOEXEC);
        if (fd < 0) {
            return -1;
        }
    }
    if (ioctl(fd, SPI_IOC_MESSAGE(1), &transfer) < 0) {
        close(fd);
        fd = -1;
        return -1;
    }
    *raw = ((rx[1] & 0x03) << 8) | rx[2]; /* 10 bits */
    return 0;
}
