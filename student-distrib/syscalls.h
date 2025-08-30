#ifndef _SYSCALLS_H
#define _SYSCALLS_H

#include "types.h"
#include "pagetable.h"
// #include "filesys.h"

#define FILE_SIZE_8KB 8192
#define IDK_WHAT_VAL_THIS_SHOULD_BE 100000
#define PROG_IMAGE 0x08048000 
#define ELF_HEADER_SIZE 40
#define PCB_MASK 0xFFFFE000 
#define FILE_SIZE_8MB 0x800000
#define SIZE_128MB 0x8000000
#define SIZE_4MB 0x400000
#define SIZE_4KB 4096
#define PROCESS_AMOUNT 6
#define BUFFER_SIZE 128


// extern int sys_call_jump_tbl(uint32_t val);

uint32_t halt (uint8_t status);
uint32_t execute (const uint8_t* command);
int32_t getargs(uint8_t* buf, int32_t nbytes);
uint32_t vidmap (uint8_t** screen_start);
uint32_t set_handler (uint32_t signum, void* handler_address);
uint32_t sigreturn (void);

int32_t read (int32_t fd, void* buf, int32_t nbytes);
int32_t write (int32_t fd, const void* buf, int32_t nbytes);
int32_t open (const uint8_t* filename);
int32_t close (int32_t fd);

// Helpers
uint32_t get_pid();
uint8_t is_shell(uint8_t* val);
uint8_t get_current_terminal();

uint8_t run_scheduler; 
void set_pid(uint8_t new_pid);

#endif
