/* The real board: the drivers put together. */
#include "drivers/gpio.h"
#include "drivers/hcsr04.h"
#include "drivers/mcp3008.h"
#include "drivers/sht31.h"
#include "hw/hw.h"

const struct hw *hw_real(void)
{
    static struct hw hw = {
        .sht31 = sht31_read,
        .adc = mcp3008_read,
        .distance = hcsr04_read,
        .led = gpio_led,
        .button_events = gpio_button_events,
        .button_pressed = gpio_button_pressed,
    };

    if (gpio_init() < 0 || hcsr04_init() < 0) {
        return NULL;
    }
    hw.button_fd = gpio_button_fd();
    return &hw;
}
