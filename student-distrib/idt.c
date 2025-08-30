#include "idt.h"
#include "x86_desc.h"
#include "tests.h"
#include "assembly_linkages.h"
#include "i8259.h"
#include "lib.h"
#include "keyboard.h"
#include "syscalls_assembly.h"
#include "syscalls.h"

#define IDT_INITIAL_TOTAL 20
#define SYSTEM_CALL_ADDR 0x80
#define KEYBOARD_INT 0x21
#define RTC_INT 0x28
#define PIT_INT 0x20



void _idt() {
    int i;
    for (i = 0; i < IDT_INITIAL_TOTAL; i++) {
        idt[i].seg_selector = KERNEL_CS;
        idt[i].reserved2 = 1;
        idt[i].reserved1 = 1;
        idt[i].size = 1;
        idt[i].dpl = 0;
        idt[i].present = 1;
    }

    idt[SYSTEM_CALL_ADDR].seg_selector = KERNEL_CS;
    idt[SYSTEM_CALL_ADDR].reserved2 = 1;
    idt[SYSTEM_CALL_ADDR].reserved1 = 1;
    idt[SYSTEM_CALL_ADDR].size = 1;
    idt[SYSTEM_CALL_ADDR].dpl = 3;
    idt[SYSTEM_CALL_ADDR].present = 1;

    idt[PIT_INT].seg_selector = KERNEL_CS;
    idt[PIT_INT].reserved2 = 1;
    idt[PIT_INT].reserved1 = 1;
    idt[PIT_INT].size = 1;
    idt[PIT_INT].dpl = 0;
    idt[PIT_INT].present = 1;

    idt[KEYBOARD_INT].seg_selector = KERNEL_CS;
    idt[KEYBOARD_INT].reserved2 = 1;
    idt[KEYBOARD_INT].reserved1 = 1;
    idt[KEYBOARD_INT].size = 1;
    idt[KEYBOARD_INT].dpl = 0;
    idt[KEYBOARD_INT].present = 1;

    idt[RTC_INT].seg_selector = KERNEL_CS;
    idt[RTC_INT].reserved2 = 1;
    idt[RTC_INT].reserved1 = 1;
    idt[RTC_INT].size = 1;
    idt[RTC_INT].dpl = 0;
    idt[RTC_INT].present = 1;


    SET_IDT_ENTRY(idt[0], Divide_By_Zero);
    SET_IDT_ENTRY(idt[1], Reserved);
    SET_IDT_ENTRY(idt[2], NMI_Interrupt);
    SET_IDT_ENTRY(idt[3], Breakpoint);
    SET_IDT_ENTRY(idt[4], Overflow);
    SET_IDT_ENTRY(idt[5], BOUND_Range_Exceeded);
    SET_IDT_ENTRY(idt[6], Invalid_Opcode);
    SET_IDT_ENTRY(idt[7], Device_Not_Availible);
    SET_IDT_ENTRY(idt[8], Double_Fault);
    SET_IDT_ENTRY(idt[9], Coprocessor_Segment_Overrun);
    SET_IDT_ENTRY(idt[10], Invalid_TSS);
    SET_IDT_ENTRY(idt[11], Segment_Not_Present);
    SET_IDT_ENTRY(idt[12], Stack_Segment_Fault);
    SET_IDT_ENTRY(idt[13], General_Protection);
    SET_IDT_ENTRY(idt[14], Page_Fault);
    SET_IDT_ENTRY(idt[15], Intel_Reseved);
    SET_IDT_ENTRY(idt[16], FPU_Floating_Point_Error);
    SET_IDT_ENTRY(idt[17], Alignment_Error);
    SET_IDT_ENTRY(idt[18], Machine_Error);
    SET_IDT_ENTRY(idt[19], SIMD_Floating_Point_Error);
    SET_IDT_ENTRY(idt[PIT_INT], pit_interrupt);
    SET_IDT_ENTRY(idt[SYSTEM_CALL_ADDR], sys_call_jump_tbl);
    SET_IDT_ENTRY(idt[KEYBOARD_INT], keyboard_interrupt);
    SET_IDT_ENTRY(idt[RTC_INT], rtc_interrupt);
}

// void keyboard_temp()
// {
//     printf("HEY");
//     keyboard_interrupt();
// }

void Divide_By_Zero() {
    puts("Divide by 0 error\n");
    halt(60);
}
void Reserved() {
    puts("Reserved error\n");
    halt(60);
}
void NMI_Interrupt() {
    puts("NMI Interrupt error\n");
    halt(60);
}
void Breakpoint() {
    puts("Breakpoint error\n");
    halt(60);
}
void Overflow() {
    puts("Overflow error\n");    
    halt(60);
}
void BOUND_Range_Exceeded() {
    puts("Bound Range Exceeded error\n");    
    halt(60);
}
void Invalid_Opcode() {
    puts("Invalid Opcode error\n");    
    halt(60);
}
void Device_Not_Availible() {
    puts("Device Not Availible error\n");       
    halt(60);
}
void Double_Fault() {
    puts("Double Fault error\n");           
    halt(60);
}
void Coprocessor_Segment_Overrun() {
    puts("Coprocessor Segment error\n");            
    halt(60);
}
void Invalid_TSS() {
    puts("Invalid Tss error\n");                
    halt(60);
}
void Segment_Not_Present() {
    puts("Segment Not Present error\n");                    
    halt(60);
}
void Stack_Segment_Fault() {
    puts("Stack Segment error\n");                       
    halt(60);
}
void General_Protection() {
    puts("General Protection error\n");                       
    halt(60);
}
void Page_Fault() {
    puts("Page Fault error\n");                           
    halt(60);
}
void Intel_Reseved() {
    puts("Intel Reserve error\n");                               
    halt(60);
}
void FPU_Floating_Point_Error() {
    puts("Floating Point error\n");                               
    halt(60);
}
void Alignment_Error() {
    puts("Alignment error\n");                                   
    halt(60);
}
void Machine_Error() {
    puts("Machine error\n");                                       
    halt(60);
}
void SIMD_Floating_Point_Error() {
    puts("SIMD Floating Point error\n");                                           
    halt(60);
}

/*
Reference:
    typedef union idt_desc_t {
        uint32_t val[2];
        struct {
            uint16_t offset_15_00;
            uint16_t seg_selector;
            uint8_t  reserved4;
            uint32_t reserved3 : 1;
            uint32_t reserved2 : 1;
            uint32_t reserved1 : 1;
            uint32_t size      : 1;
            uint32_t reserved0 : 1;
            uint32_t dpl       : 2;
            uint32_t present   : 1;
            uint16_t offset_31_16;
        } __attribute__ ((packed));
    } idt_desc_t;

*/

/*
assembly linkage function:
push all registers
push flags

call C function?

pop flags
pop all registers
iret

*/
