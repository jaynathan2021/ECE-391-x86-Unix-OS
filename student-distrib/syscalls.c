#include "syscalls_assembly.h"
#include "syscalls.h"
#include "lib.h"
#include "filesys.h"
#include "x86_desc.h"
#include "keyboard.h"
#include "pagetable.h"

#define TASK_DATA_LEN 1000
#define FILENAME_LEN 32
#define EXECUTABLE_LEN 15
#define PROCESS_AMOUNT 6
#define MAX_FILE_SIZE 1024
#define MB 1048576

uint8_t task_data[TASK_DATA_LEN];
uint32_t CURR_PID;
uint32_t r_flag = 0;

// open: int32_t opening_dir (const uint8_t* filename);
// close: int32_t close_dir(int32_t fd);
// read: int32_t reading_from_dir (int32_t fd, void* buf, int32_t nbytes);
// write: int32_t writing_from_dir (int32_t fd, const void* buf, int32_t nbytes); 

/* 
 * halt
 *   DESCRIPTION: End process and remove from Kernel Stack
 *   INPUTS: status--a value between 0 and 255 which indicates the reason for calling Halt
 *   OUTPUTS: jumps back to execute
 *   RETURN VALUE: 0
 */
uint32_t halt (uint8_t status)
{
    /*
    system_halt:
        1. Restore parent PCB data
        2. Restore parent PCB paging
        3. Close the File Directories
        4. Write Parent process' info back to tss.esp0
        5. Jump to execute return
    */

    // loop counter
    uint32_t i;  
    uint32_t status_upd;  
    cli();

    if (status == 60)
    {
        status_upd = 256;
    } else {
        status_upd = (uint32_t)status;
    }

    // get current PCB
    PCB_t* PCB = get_PCB_from_stack_2(CURR_PID);
    uint32_t stack_pt = SIZE_128MB + SIZE_4MB - sizeof(int32_t);

    // Set Terminal Status:
    // by default set the first terminal to be displayed

    // check if on base shell, otherwise we will skip halting base shell
    if (CURR_PID != 0) {
        // 1. Restoring parent PCB data
        // remove the current pid from process id array
        PID_ARR[CURR_PID].PCB_ON = 0;
        
        // Set Terminal Status:
        // by default set the first terminal to be displayed
        int terminal_n = PID_ARR[CURR_PID].TERMINAL_NUM;
        // increment the 
        terminal_list[terminal_n].number_active_processes -= 1;
        if(terminal_list[terminal_n].number_active_processes <= 0) {
            // What do we do if halt fails?
            return -1; 
        }
        // Remove PID to list of active processes for terminal_list
        int j;
        for(j = 0; j < 6; j++) {
            if(terminal_list[terminal_n].ACTIVE_PIDs[j] == CURR_PID) {
                terminal_list[terminal_n].ACTIVE_PIDs[j] = -1; 
            }
        }


        // decremennt the current process id
        CURR_PID--;        


        // 2. Restore parent PCB paging
        // reset PCB page directory address
        BRUH(CURR_PID);
        flush_tlb();


        // 3. Closing FD's
        for(i = 2; i < 8; i++){
            PCB->file_array[i].ops = NULL;
            PCB->file_array[i].file_pos = 0;
            PCB->file_array[i].inode_n = 0;
            PCB->file_array[i].open_close_flag = 0;
        } 

        // 4. Update TSS struct w/ parect PCB info
        tss.ss0 = KERNEL_DS;
        tss.esp0 = (FILE_SIZE_8MB - ((CURR_PID + 1) * FILE_SIZE_8KB)) - sizeof(int32_t);

        sti();

        halt_stack_fix(status_upd, (uint32_t)PCB->esp, (uint32_t)PCB->ebp);

        return 0;
    }
    // gets the restored parent PCB based on updated pid

    context_switch(PCB->eip, stack_pt);

    return -1;
}


/* 
 * execute
 *   DESCRIPTION: Extracts the name of the executable to run, sets up the new process's page, runs executable
 *   INPUTS: command--string of keyboard input into terminal which is what to run
 *   OUTPUTS: value between 0-225 indicating status of execution on success 
 *   RETURN VALUE: -1 on fail
 */
uint32_t execute (const uint8_t* command)
{
    // What value should macro EXECUTABLE_LEN be? Executable file has max filename size of 32
    uint8_t executable[EXECUTABLE_LEN];
    uint8_t filename[FILENAME_LEN];
    uint32_t command_count = 0;
    uint32_t executable_count = 0;
    uint32_t filename_count = 0;
    uint32_t fd;
    uint32_t temp = CURR_PID; // Check this Homieeeeeeeeee

    uint32_t stack_pointer;
    uint32_t base_pointer;

    // Step 1: Parse Arguments
    // Check if command is Null
    if (command == NULL)
        return -1;
    
    // Skip Leading spaces
    while (command[command_count] == ' ') { command_count += 1; }
    // Find the executable and push it to the executable array
    while (command[command_count] != ' ' && command[command_count] != '\0')
    {
        executable[executable_count] = command[command_count];
        executable_count += 1;
        command_count += 1; 
    }
    executable[executable_count] = '\0';
    // Skip Leading spaces
    while (command[command_count] == ' ') { command_count += 1; }
    // Add filename to filename array
    while (command_count < strlen((int8_t*) command))
    {
        if (command_count >= strlen((int8_t*) command))
            break;
        
        filename[filename_count] = command[command_count];
        filename_count += 1;
        command_count += 1; 
    }
    if (filename_count != FILENAME_LEN) {
        filename[filename_count] = '\0';
    }

    // Step 2: Create PCB
    // Use data structure to get place for next PCB
    uint32_t i = 0;
    while (PID_ARR[i].PCB_ON == 1) { i += 1; }

    if (i < 0 || i > 5) {
        return -1;
    }

    PID_ARR[i].PCB_ON = 1;
    CURR_PID = i;
    if(i == 0) {
        run_scheduler = 1; 
        terminal_list[0].is_activated = 1; 
        terminal_list[0].is_showing = 1; 
        int k; 
        int l; 
        for (k = 0; k < 6; k++) {
            for(l = 0; l < 3; l++) {
                terminal_list[l].ACTIVE_PIDs[k] = -1;
            }
        }
        for(l = 0; l < 3; l++) {
            terminal_list[l].number_active_processes = 0;
        }
    }
    
    if(is_shell(executable)) {
        PID_ARR[i].SHELL_IS = 1; 
    }

    //Setup Terminal 1 on Boot 
    int terminal_n = get_current_terminal();
    if((terminal_list[terminal_n].is_showing == 1) && is_shell(executable)) {
        // Initialize Terminal Status:
        // by default set the first terminal to be displayed
        terminal_list[terminal_n].is_showing = 1;
        // terminal 1 is activated
        terminal_list[terminal_n].is_activated = 1;
        terminal_list[terminal_n].number_active_processes += 1;    
        // terminal_list[0].ACTIVE_PIDs[0] = CURR_PID;
    }
    else{
        // Initialize Terminal Status:
        // by default set the first terminal to be displayed
        terminal_list[terminal_n].is_showing = 1;
        // increment the 
        terminal_list[terminal_n].number_active_processes += 1;
        // Add PID to list of active processes for terminal_list
    }
    PID_ARR[i].TERMINAL_NUM = terminal_n; 
    int j = 0; 
    while (terminal_list[terminal_n].ACTIVE_PIDs[j] >= 0) { 
        j += 1; 
        if(j > 5) {
            return -1; 
        }
    } 
    terminal_list[terminal_n].ACTIVE_PIDs[j] = CURR_PID; 

    if (CURR_PID != 0 && CURR_PID == temp)
        return -1;

    PCB_t* new_PCB = get_PCB_from_stack_2(CURR_PID); 
    set_PCB(new_PCB);

    new_PCB -> exec = filename;
    new_PCB -> cmd = executable;
    // Check for executable:
    // open file
    fd = opening_file(executable); 
    if(fd == -1) {
        return -1; 
    }
    // read file
    // Assuming that first word in user input on command is a file of some sort (not directory)
    uint8_t buf[ELF_HEADER_SIZE];
    reading_from_file(fd, &buf, ELF_HEADER_SIZE);
    // find if there is ELF, Magic #'s in conditional are for indicating ELF in file header
    if(!((buf[0] == 0x7F) && (buf[1] == 0x45) && (buf[2] == 0x4C) && (buf[3] == 0x46))) {
        return -1; 
    }
    // Address of first line of instruction in executable. 
    uint32_t entry_pt = *((uint32_t*) (buf + 24));
    uint32_t stack_pt = SIZE_128MB + SIZE_4MB - sizeof(int32_t);
    new_PCB->eip = entry_pt;  
    // May need to reset file_pos of file in PCB depending on how many bytes you read
    new_PCB->file_array[fd].file_pos = 0; 

    //3. Set up the program paging       
    BRUH(CURR_PID);

    flush_tlb();
    // Step 4: load file into memory (the passed in buffer is our correct memory location)
    reading_from_file(fd, (uint8_t*) PROG_IMAGE, EXT2_FS->inodes[new_PCB->file_array[fd].inode_n].length);
    // Done with file, don't need anything else from it, so just close it
    close_file(fd); 
    
    //Step 5: Context Switch
    //new_PCB->esp = SIZE_128MB + 0x400000 - sizeof(uint32_t);
    tss.ss0 = KERNEL_DS;
    tss.esp0 = (FILE_SIZE_8MB - ((CURR_PID + 1) * FILE_SIZE_8KB)) - sizeof(uint32_t);

    // inline assembly to get the stack & base pointer
    asm("\t movl %%esp, %0" : "=r"(stack_pointer));
    new_PCB->esp = stack_pointer;
    asm("\t movl %%ebp, %0" : "=r"(base_pointer));
    new_PCB->ebp = base_pointer;

    sti();
    // switching stacks
    context_switch(entry_pt, stack_pt);

    return 0;
}

/* 
 * vidmap
 *   DESCRIPTION: Organizes the video memory page
 *   INPUTS: screen_start--preset virtual address 
 *   OUTPUTS: none
 *   RETURN VALUE: -1 on fail, 0 on success 
 */
uint32_t vidmap (uint8_t** screen_start)
{
    //1. Check if screen_start is a valid pointer w/ in user range:
    // Validate the screen_start pointer and ensure it's within user space
    if (screen_start == NULL || (uint32_t)screen_start < SIZE_128MB || (uint32_t)screen_start > 0x8400000) {
        return -1; // The pointer is not in the valid user space range
    }
    
    // USER_VIDEO_MEM_VIRTUAL_ADDR is the virtual address within user space where we want to map the video memory

    //2. Map video mem to the first page in user space
    // Set the virtual address to map into vid memory
    uint32_t user_video_virt_addr = 0x8800000;

    // set the page table and page directory indexes (4MB --> used for finding pde)
    uint32_t pd_index = user_video_virt_addr / (4 * MB);
    uint32_t pt_index = (user_video_virt_addr % (4 * MB)) / PAGE_SIZE;

    // map the vid memory to userspace @ virtual address
    // bit 0: present
    PD[pd_index].P = 1;
    // bit 1: read/write
    PD[pd_index].R_W = 1;
    // bit 2: User/Supervisor
    PD[pd_index].U_S = 1;
    // points to base addr of Page Table
    PD[pd_index].Page_Base_Address = ((unsigned int)PT) >> 12;
    
    // bit 0: present
    PT[pt_index].P = 1;
    // bit 1: read/write
    PT[pt_index].R_W = 1;
    // bit 2: User/Supervisor
    PT[pt_index].U_S = 1;
    // address for vid mem: 0xB8000 / 4kB
    PT[pt_index].Page_Base_Address = VIDEO_MEM / PAGE_SIZE; 

    //3. Write virtual addr into the location
    // the virtual address we send to the user is the start of the user space
    *screen_start = (uint8_t*)user_video_virt_addr;

    //4. Flush TLB to make sure the new map happens
    flush_tlb();

    return 0;
}

/* 
 * set_handler
 *   DESCRIPTION: Infastructure to add possible future functionality of Signals
 *   INPUTS: signum--signal number, handler_address--address of handler
 *   OUTPUTS: none
 *   RETURN VALUE: -1 on fail, 0 on success 
 */
uint32_t set_handler (uint32_t signum, void* handler_address)
{
    return 0;
}

/* 
 * sigreturn
 *   DESCRIPTION: Save copy of hardware context parameters for user level stack
 *   INPUTS: none
 *   OUTPUTS: none
 *   RETURN VALUE: Physical %EAX Register
 */
uint32_t sigreturn (void)
{
    return 0;
}

/* 
 * set_PCB
 *   DESCRIPTION: Initialize the PCB's paramters. Specifically make sure to setup 
                  stdin/stdout at front of file descriptor
 *   INPUTS: PCB--pointer to place in page where to format PCB data
 *   OUTPUTS: none
 *   RETURN VALUE: PCB pointer to setup PCB that was passed in
 */
PCB_t* set_PCB(PCB_t* PCB) {
    // Setup basic stdin/stdout
    file_info stdin; 
    stdin.open_close_flag = 1; 
    stdin.ops = &std_ops; 
    file_info stdout; 
    stdout.open_close_flag = 1; 
    stdout.ops = &std_ops; 

    PCB->file_array[0] = stdin;
    PCB->file_array[1] = stdout;


    PCB->pid = CURR_PID;
    PCB->parentpid = 0;

    return PCB; 
}

/* 
 * get_PCB_from_stack_2
 *   DESCRIPTION: Calculates virtual memory address of where PCB for current process is, 
                  returns that address to obtain current process's PCB
 *   INPUTS: pid--process number
 *   OUTPUTS: none
 *   RETURN VALUE: Address of PCB for current Process
 */
PCB_t* get_PCB_from_stack_2(uint32_t pid) 
{
    // From the bottom of the kernel stack go up by increments of 8kb per process to find the address of the top of a process on kernel stack where the PCB resides
    return (PCB_t *)(FILE_SIZE_8MB - ((pid + 1) * FILE_SIZE_8KB));
}

/* 
 * read
 *   DESCRIPTION: Read to the end of the file or the end of the buffer provided for any type of file
 *   INPUTS: fd--file description idx for PCB, buf--buffer to write read data to, nbytes--number of bytes to read
 *   OUTPUTS: none
 *   RETURN VALUE: (*CUSTOM FOR EACH TYPE OF FILE()) 0 if all of file is read, position in file read to otherwise
 */
int32_t read (int32_t fd, void* buf, int32_t nbytes) {
    sti();
    PCB_t* PCB = get_PCB_from_stack_2(CURR_PID);
    if (fd < 0 || fd > 7 || fd == 1 || PCB->file_array[fd].open_close_flag == 0) {
        return -1;
    }
    return PCB->file_array[fd].ops->read(fd, buf, nbytes);
}

/* 
 * write
 *   DESCRIPTION: Does write() for each kind of file
 *   INPUTS: fd--file description idx for PCB, buf--buffer to read data to write, nbytes--number of bytes to read
 *   OUTPUTS: none
 *   RETURN VALUE: (*CUSTOM FOR EACH TYPE OF FILE())
 */
int32_t write (int32_t fd, const void* buf, int32_t nbytes) {
    // Acquire current PCB
    PCB_t* PCB = get_PCB_from_stack_2(CURR_PID);
    if (fd < 0 || fd > 7 || fd == 0 || PCB->file_array[fd].open_close_flag == 0) {
        return -1;
    }
    return PCB->file_array[fd].ops->write(fd, buf, nbytes);
}

/* 
 * open
 *   DESCRIPTION: Modify the PCB by placing this file
 *   INPUTS: filename of file to open
 *   OUTPUTS: none
 *   RETURN VALUE: -1 on fail, fd on success (change in functionality from documentation!)
 */
int32_t open (const uint8_t* filename) {
    // opening_file() takes care of all code
    return opening_file(filename);
}

/* 
 * close
 *   DESCRIPTION: Remove file from PCB
 *   INPUTS: filename of file to close
 *   OUTPUTS: none
 *   RETURN VALUE: -1 on fail, 0 on success 
 */
int32_t close (int32_t fd) {
    // Acquire current PCB
    PCB_t* PCB = get_PCB_from_stack_2(CURR_PID); 
    // Call the relevant write()
    if (fd < 2 || fd > 7 || PCB->file_array[fd].open_close_flag == 0) {
        return -1;
    }
    return PCB->file_array[fd].ops->close(fd);
}

/* 
 * getargs
 *   DESCRIPTION: Returns the arguments of the command entered by user. Arguments were parsed by execute()
 *   INPUTS: buf--buffer to store read arguments, nbytes--how many characters to read
 *   OUTPUTS: none
 *   RETURN VALUE: -1 on fail, 0 on success 
 */
int32_t getargs(uint8_t* buf, int32_t nbytes) {
    PCB_t* PCB = get_PCB_from_stack_2(CURR_PID);
    uint32_t i = 0;

    memset(buf, '\0', nbytes);

    if(PCB->exec[0] == '\0' || nbytes < 0)
        return -1;
    

    while (PCB->exec[i] != '\0')
    {
        buf[i] = PCB->exec[i];
        i++;
    }

    return 0;
}

/* 
 * get_pid
 *   DESCRIPTION: Important function that acts like a getter() for different functions 
                  needing to check or acquire the current process
 *   INPUTS: none
 *   OUTPUTS: none
 *   RETURN VALUE: Current Process Number
 */
uint32_t get_pid()
{
    return CURR_PID;
}

/* 
 * set_pid
 *   DESCRIPTION: Important function that acts like a getter() for different functions 
                  needing to check or acquire the current process
 *   INPUTS: none
 *   OUTPUTS: none
 *   RETURN VALUE: Current Process Number
 */
void set_pid(uint8_t new_pid)
{
    CURR_PID = new_pid;
}


uint8_t is_shell(uint8_t* val)
{
    if (val[0] == 's' && val[1] == 'h' && val[2] == 'e' && val[3] == 'l' && val[4] == 'l' && val[5] == '\0')
        return 1;
    return 0;
}

uint8_t get_current_terminal() {
    int i; 
    for(i = 0; i < 3; i++) {
        if(terminal_list[i].is_showing == 1) {
            return (i);
        }
    }
    return 0; 
}

