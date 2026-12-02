#include "main.h"
#include "bsp/delay.h"
#include "bsp/led.h"
#include "bsp/clk.h"
#include "bsp/beep.h"

int main(void)
{
    bsp_clk_enable();
    bsp_led_init();
    bsp_beep_init();

    for (;;)
    {
        bsp_led_on();
        bsp_beep_on();
        bsp_sf_delay(500);
        bsp_led_off();
        bsp_beep_off();
        bsp_sf_delay(500);
    }
}
