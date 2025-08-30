#ifndef _SYSCALLS_ASSEMBLY_H
#define _SYSCALLS_ASSEMBLY_H

#include "types.h"


extern void sys_call_jump_tbl();
extern void flush_tlb();
extern void context_switch(uint32_t val, uint32_t val2);
extern void halt_stack_fix(uint32_t status, uint32_t esp, uint32_t ebp);



#endif /* _SYSCALLS_ASSEMBLY_H */
