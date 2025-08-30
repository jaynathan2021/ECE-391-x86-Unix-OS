.text

.globl rtc_interrupt
.align 4

rtc_interrupt:
    pushal
    pushfl
    call run_rtc 
    popfl
    popal
    iret

.globl keyboard_interrupt
.align 4

keyboard_interrupt:
    pushal
    pushfl
    call read_keyboard 
    popfl
    popal
    iret

.globl pit_interrupt
.align 4

pit_interrupt:
    pushal
    pushfl
    call scheduler
    popfl
    popal
    iret
