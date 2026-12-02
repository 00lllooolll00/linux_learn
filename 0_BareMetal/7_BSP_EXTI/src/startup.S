.global _start

_start:
    ldr pc, =reset_handler
    ldr pc, =undefined_handler
    ldr pc, =svc_handler
    ldr pc, =pref_abort_handler
    ldr pc, =data_abort_handler
    ldr pc, =not_used_handler
    ldr pc, =irq_handler
    ldr pc, =fiq_handler

reset_handler:
    cpsid i /* 关闭全局中断 */

    /* 关闭 I/D-Cache 和 MMU */
    mrc p15, 0, r0, c1, c0, 0
    bic r0, r0, #(0x1 << 12)
    bic r0, r0, #(0x01 << 1)
    bic r0, r0, #0x2
    bic r0, r0, #(0x1 << 11)
    bic r0, r0, #0x1
    mcr p15, 0, r0, c1, c0, 0

#if 0
    ldr r0, =0x87800000
    dsb
    isb

    mcr p15, 0, r0, c12, c0, 0
    dsb
    isb
#endif

    /* 进入 IRQ 模式 */
    mrs r0, cpsr
    bic r0, r0, #0x1f
    orr r0, r0, #0x12
    msr cpsr, r0
    ldr sp, =0x80600000

    /* 进入 SYS 模式 */
    mrs r0, cpsr
    bic r0, r0, #0x1f
    orr r0, r0, #0x1f
    msr cpsr, r0
    ldr sp, =0x80400000

    /* 进入 SVC 模式 */
    mrs r0, cpsr
    bic r0, r0, #0x1f
    orr r0, r0, #0x13
    msr cpsr, r0
    ldr sp, =0x80200000

    /* 开全局中断 */
    cpsie i

#if 0
    /* 使能 IRQ 中断 */
    mrs r0, cpsr
    bic r0, r0, #0x80

    msr cpsr, r0
#endif

    b main

undefined_handler:
    ldr r0, =undefined_handler
    bx r0

svc_handler:
    ldr r0, =svc_handler
    bx r0

pref_abort_handler:
    ldr r0, =pref_abort_handler
    bx r0

data_abort_handler:
    ldr r0, =data_abort_handler
    bx r0

not_used_handler:
    ldr r0, =not_used_handler
    bx r0

irq_handler:
    push {lr}
    push {r0-r3, r12}

    mrs r0, spsr
    push {r0}

    mrc p15, 4, r1, c15, c0, 0
    add r1, #0x2000
    ldr r0, [r1, #0xc]

    push {r0, r1}

    cps #0x13

    push {lr}
    ldr r2, =bsp_interrupt_system_irqhanlder
    blx r2

    pop {lr}
    cps #0x12
    pop {r0, r1}
    str r0, [r1, #0x10]

    pop {r0}
    msr spsr_cxsf, r0

    pop {r0-r3, r12}
    pop {lr}
    subs pc, lr, #4

fiq_handler:
    ldr r0, =fiq_handler
    bx r0
