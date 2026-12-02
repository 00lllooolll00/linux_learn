.global _start

_clock_on:
        /* 开启时钟 */
        ldr r1 ,=0xFFFFFFFF

        ldr r0 ,=0X020C4068 /* CCRG0 */
        str r1, [r0]

        ldr r0 ,=0X020C406C/* CCRG1 */
        str r1, [r0]

        ldr r0 ,=0X020C4070/* CCRG2 */
        str r1, [r0]

        ldr r0 ,=0X020C4074/* CCRG3 */
        str r1, [r0]

        ldr r0 ,=0X020C4078/* CCRG4 */
        str r1, [r0]

        ldr r0 ,=0X020C407C/* CCRG5 */
        str r1, [r0]

        ldr r0 ,=0X020C4080/* CCRG6 */
        str r1, [r0]

_gpio3_config:
        /* GPIO1_IO3 复用为 GPIO 模式 */
        ldr r0, =0X020E0068 /* SW_MUX_GPIO1_IO03_BASE */
        ldr r1, =0x5

        /*
        bit 16:0 HSY关闭
        bit [15:14]: 00 下拉
        bit [13]: 0 keeper
        bit [12]: 1 pull/keeper
        bit [11]: 0 开漏输出关闭
        bit [7:6]: 10 速度 100MHz
        bit [5:3]: 110 R0/6 驱动
        bit [0]: 0 低转换
        */
        ldr r0 ,=0X020E02F4 /* SW_PAD_GPIO1_IO3_BASE */
        ldr r1 ,=0x10B0
        str r1 ,[r0]

        ldr r0 ,=0X0209C004 /* GPIO1_GDIR */
        ldr r1 ,=0X0000008
        str r1, [r0]

_start:
        bl _clock_on
        bl _gpio3_config
        ldr r0, =0x0209C000 /* GPIO1_DR */
        ldr r1, =0
        str r1, [r0]

loop:
        b loop
