#include "Pit.h"
#include "pagetable.h"
#include "keyboard.h"
#include "filesys.h"
#include "syscalls_assembly.h"
#include "syscalls.h"
#include "i8259.h"
#include "lib.h"
#include "x86_desc.h"

#define PIT_IO_PORT 0x40
#define MODE_COMMAND_REG 0x43
#define FREQ 119312
#define pit_IRQLINE 0
#define ON 1
#define OFF 0

void set_pit()
{
    outb(0x36, MODE_COMMAND_REG);                 
    outb((FREQ / 20) & 0xFF, PIT_IO_PORT);
    outb((FREQ / 20) >> 8, PIT_IO_PORT);
    enable_irq(pit_IRQLINE);
}

void scheduler() {
    cli();
    if(run_scheduler != 1) {
        putc('H');
        putc(' ');
        send_eoi(0);
        sti(); 
        return;
    }
    // putc('A');
    // putc(' ');
    // printf("HELLOWORLD ");

    // Save User Context 
    // define stack & base pointer
    uint32_t stack_pointer;
    uint32_t base_pointer; 
    // uint32_t instruction_ptr;
    
    // get current pcb
    uint8_t current_PID = get_pid(); 
    // uint8_t showing_term = get_current_terminal(); 
    PCB_t* PCB = get_PCB_from_stack_2(current_PID);
    
    // inline assembly to get the stack & base pointer
    asm("\t movl %%esp, %0" : "=r"(stack_pointer));
    PCB->esp = stack_pointer;
    asm("\t movl %%ebp, %0" : "=r"(base_pointer));
    PCB->ebp = base_pointer;
    // asm("\t movl %%eip, %0" : "=r"(instruction_ptr));
    // PCB->eip = instruction_ptr;
    // Iterate through PID array to get next PID
    uint8_t next_PID; 
    uint8_t next_Term; 


    // int i; 
    // uint8_t assessing_process;
    // if(PID_ARR[current_PID].TERMINAL_NUM == 2) {
    //     i = 0; 
    // }
    // else {
    //     i = PID_ARR[current_PID].TERMINAL_NUM; 
    // }
    // while(1) {
    //     if(terminal_list[i].is_activated) {
    //         assessing_process = terminal_list[i].ACTIVE_PIDs[terminal_list[i].number_active_processes - 1]; 
    //         if((!PID_ARR[assessing_process].SHELL_IS) ||  (PID_ARR[assessing_process].SHELL_IS && (PID_ARR[i].TERMINAL_NUM == showing_term))) {
    //             if(PID_ARR[assessing_process].PCB_ON){
    //                 next_PID = assessing_process;
    //                 next_Term = PID_ARR[i].TERMINAL_NUM; 
    //                 break; 
    //             }
    //         }
    //     }
    //     if(i == 2) {
    //         i = 0; 
    //     }
    //     else {
    //         i++; 
    //     }
    // }

    int i;
    // Round robin: go back to front of PID list
    if(current_PID == 5) {
        i = 0; 
    }
    else {
        i = current_PID + 1; 
    }
    while(1) {
        // What do we do for shells?
        // Should we just execute latest process for each terminal? If so, have to make sure process is latest process & that terminal_list process array is accurate
        if (PID_ARR[i].PCB_ON >= 0){
            next_PID = i;
            next_Term = PID_ARR[i].TERMINAL_NUM; 
            break; 
        }
        if(i == 5) {
            i = 0; 
        }
        i++;
    }



    set_pid(next_PID);

    // Update paging (redirect the program image)
    BRUH(next_PID);
    flush_tlb();

    //check whether currently viewed terminal is the same as the terminal on which the scheduler is executing the next process,
    //if so, video memory should just map to video memory and not one of the terminal video pages. 
    if(next_Term == get_current_terminal()) {
        update_video_memory_paging(0); 
        //print_buffer();
    }
    else {
        update_video_memory_paging(next_Term + 1); 
    }
    
    // next process to execute
    PCB_t* next_PCB = get_PCB_from_stack_2(next_PID);
    
    // update tss pointer
    tss.ss0 = KERNEL_DS;
    tss.esp0 = (FILE_SIZE_8MB - ((next_PID + 1) * FILE_SIZE_8KB)) - sizeof(uint32_t);

    // update esp and ebp 
    asm("\t movl %0, %%esp" : : "r"(next_PCB->esp)); // Set ESP
    asm("\t movl %0, %%ebp" : : "r"(next_PCB->ebp)); // Set EBP

    send_eoi(0); 

    sti(); 
    return;
}
