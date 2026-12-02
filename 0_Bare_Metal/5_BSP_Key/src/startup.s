.global _start

_start:
    /* 进入 SVC */
    mrs r0, cpsr
    bic r0, #0x1f  /* 将 r0 的低 5 位清零，也就是 cpsr 的 M0~M4    */
    orr r0, #0x13  /* r0 或上 0x13,表示使用 SVC 模式 */
    msr cpsr, r0

    ldr sp, =0x80200000
    b main
