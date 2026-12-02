#include "main.h"
#include "bsp/delay.h"
#include "bsp/led.h"
#include "bsp/clk.h"

int main(void)
{
    bsp_clk_enable();
    bsp_led_init();
    for (;;)
    {
        bsp_led_on();
        bsp_sf_delay(500);
        bsp_led_off();
        bsp_sf_delay(500);
    }
}
