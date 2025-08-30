#include "lib.h"
#include "types.h"
#include "syscalls.h"
#include "keyboard.h"
#include "rtc.h"

#define MAX_NUMBER_DIRS 63
#define MAX_DIR_NAME_SIZE 32 // Bytes
#define FILENAME_LEN 32 // Bytes
#define MAX_FILE_BLOCKS 1023
#define MAX_BLOCK_SIZE 4096

int32_t reading_from_file (int32_t fd, void* buf, int32_t nbytes); 
int32_t writing_from_file (int32_t fd, const void* buf, int32_t nbytes); 
int32_t opening_file (const uint8_t* filename);
int32_t close_file(int32_t fd);

int32_t reading_from_dir (int32_t fd, void* buf, int32_t nbytes); 
int32_t writing_from_dir (int32_t fd, const void* buf, int32_t nbytes); 
int32_t opening_dir (const uint8_t* filename);
int32_t close_dir(int32_t fd);


typedef struct dentry{
    int8_t filename[FILENAME_LEN];
    int32_t filetype;
    int32_t inode_num;
    int8_t reserved[24];
} dentry_t;

typedef struct boot_block{
    int32_t dir_count;
    int32_t inode_count;
    int32_t data_count;
    int8_t reserved[52];
    dentry_t direntries[MAX_NUMBER_DIRS];
} boot_block_t;

typedef struct inode{
    int32_t length;
    int32_t data_block_num [MAX_FILE_BLOCKS];
} inode_t; 

typedef struct data_block{
    int8_t data[MAX_BLOCK_SIZE];
} data_block_t;

typedef struct filesystem {
    boot_block_t boot_block;
    // 63 is the maximum number of files we can have
    inode_t inodes[63];
    // // 1023 datablocks caps the maximum file size at ~4 MB
    data_block_t data_block[1023];
} filesystem_t;

// Global variable: File system object
filesystem_t* EXT2_FS;
void init_fs(filesystem_t* fs);

extern uint32_t module_start;

// PCB design 

typedef struct file_operations {
    int32_t (*read) (int32_t fd, void* buf, int32_t nbytes);
    int32_t (*write) (int32_t fd, const void* buf, int32_t nbytes);
    int32_t (*open) (const uint8_t* filename);
    int32_t (*close) (int32_t fd);
} jump_table; 

typedef struct open_file_info{
    jump_table* ops; 
    uint32_t inode_n; 
    uint32_t file_pos; 
    uint32_t open_close_flag; 
} file_info; 

typedef struct process_control_block{
    file_info file_array[8];
    uint32_t var_for_reading; 
    uint32_t eip;
    uint32_t esp;
    uint32_t ebp;
    uint32_t pid;
    struct process_control_block* parent;       // ptr to parent process, a way to identify the prev process
    int is_shell;
    uint8_t* exec;
    uint8_t* cmd;
    uint32_t parentpid;
    // Additional Variables for Terminal Switch
    int8_t PCB_ON; 
    uint8_t TERMINAL_NUM; 
} PCB_t; 

PCB_t* get_PCB_from_stack(); 
PCB_t* set_PCB(PCB_t* PCB);
extern PCB_t* get_PCB_from_stack_2(uint32_t pid); 

extern jump_table file_ops;
extern jump_table dir_ops;
extern jump_table rtc_ops;
extern jump_table std_ops;

typedef struct Terminal_Info{
    // Terminal Status:
    // if this terminal is the displayed terminal on screen
    int8_t is_showing; 
    // if this terminal was initialized
    int8_t is_activated; 

    // Add Screen Info: 
    char screen_info_keyboard_buffer[BUFFER_SIZE];
    int screen_info_screen_x;
    int screen_info_screen_y;
    int keyboard_buffer_counter_term;

    // Scheduling specific:
    // how many processes are being run on this terminal
    uint8_t number_active_processes; 
    // array containing pid info pertaining to processes  terminal
    int8_t ACTIVE_PIDs[6];
    
} terminal_t; 

typedef struct process_id_block{
    // Additional Variables for Termainal Switch
    int8_t PCB_ON; 
    uint8_t TERMINAL_NUM; 
    uint8_t SHELL_IS;
    // uint8_t Process_ID; 
} PID_t; 

// Additions for Terminal Switch
PID_t PID_ARR[PROCESS_AMOUNT];
// global array containing all 3 terminals
terminal_t terminal_list[3];
// #endif


