#ifndef _ASM_WRAPPER_H
#define _ASM_WRAPPER_H

#include "i8259.h"

extern void rtc_interrupt(); 
extern void keyboard_interrupt();
extern void pit_interrupt();

#endif

