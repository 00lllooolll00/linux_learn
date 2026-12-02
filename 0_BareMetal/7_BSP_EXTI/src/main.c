#include "bsp/delay.h"
#include "bsp/led.h"
#include "bsp/clk.h"
#include "bsp/beep.h"
#include "bsp/key.h"
#include "bsp/interrupt.h"

int main(void)
{
    bsp_clk_init();
    bsp_interrupt_init();
    bsp_led_init();
    bsp_beep_init();
    bsp_key_init();

    uint8_t flag = 0;
    for (;;)
    {
        bool value = bsp_key_read();

        if (value) flag ^= 1;

        if (flag)
        {
            bsp_led_on();
            bsp_beep_on();
        }
        else
        {
            bsp_led_off();
            bsp_beep_off();
        }
    }
}
