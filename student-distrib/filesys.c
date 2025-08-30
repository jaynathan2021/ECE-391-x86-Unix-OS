#include "filesys.h"
#include "lib.h"
#include "types.h"
#include "syscalls.h"
#include "keyboard.h"
#include "rtc.h"

// Declare some functions here for compiler purposes
int32_t read_dentry_by_name (const uint8_t* fname, dentry_t* dentry);
int32_t read_dentry_by_index (uint32_t index, dentry_t* dentry);
int32_t read_data (uint32_t inode, uint32_t offset, uint8_t* buf, uint32_t length);
uint32_t module_start;

// Global jump tables for file operations
// Each file in PCB will refer to same jump table (either for file or for directory)
jump_table file_ops = {
    reading_from_file, 
    writing_from_file, 
    opening_file, 
    close_file
};

jump_table dir_ops = {
    reading_from_dir, 
    writing_from_dir, 
    opening_dir, 
    close_dir
};

jump_table rtc_ops = {
    rtc_read, 
    rtc_write, 
    rtc_open, 
    rtc_close
};

jump_table std_ops = {
    terminal_read, 
    terminal_write, 
    terminal_open, 
    terminal_close
};

/* 
 * init_fs
 *   DESCRIPTION: Set stdin and stdout in PCB & set our file system memory
 *   INPUTS: fs--filesystem object passed in to set
 *   OUTPUTS: none
 *   RETURN VALUE: none
 */
void init_fs(filesystem_t* fs) {
    EXT2_FS = fs;
}

/* 
 * read_dentry_by_name
 *   DESCRIPTION: Set the file name, type, inode# for directory
 *   INPUTS: fname--name of file, dentry-block to fill out
 *   OUTPUTS: none
 *   RETURN VALUE: -1 on failure to read file
 */
int32_t read_dentry_by_name (const uint8_t* fname, dentry_t* dentry) {
    int i; 
    uint8_t* dir_name; 
    // Go through all directory entries and check whether file exists in system
    for(i = 0; i < MAX_NUMBER_DIRS; i++) {
        dir_name = (uint8_t*) EXT2_FS->boot_block.direntries[i].filename; 
        //strncmp compares strings like memcmp and rets val based on if strings are equal or not
        if(strncmp((const char*)fname, (const char*) dir_name, MAX_DIR_NAME_SIZE) == 0) {
            // Fill out the passed in dentry object and return the status of that
            read_dentry_by_index(i, dentry); 
            return 0; 
        }
    }
    // Means we could not find a file of that name in our file system
    return -1; 
}



/* 
 * read_dentry_by_index
 *   DESCRIPTION: Set the file name, type, inode# for directory
 *   INPUTS: index--idx of file, dentry-block to fill out
 *   OUTPUTS: none
 *   RETURN VALUE: -1 on failure to read file 
 */
int32_t read_dentry_by_index (uint32_t index, dentry_t* dentry) {
    // Fill out contents of passed in dentry object with actual dentry object of file
    if(memcpy(dentry, &(EXT2_FS->boot_block.direntries[index]), sizeof(dentry_t)) == 0) {
        return -1; 
    }
    return 0; 
}
/*
 * read_data
 *   DESCRIPTION: Reads a certain amount of information from the file 
 *   INPUTS: inode--file root, offset--from to top file, buffer--place to put read data, length--amount of data to read
 *   OUTPUTS: none
 *   RETURN VALUE: # of bytes unable to read, or -1 if other failure (file doesn't exist or invalid index)
 */
int32_t read_data (uint32_t inode, uint32_t offset, uint8_t* buf, uint32_t length) {
    // go through length amount of file starting from offset and copy into buffer
    int i; 
    int idx_1;
    int data_block_idx; 
    int inside_data_block_idx;
    int count = 0;

    inside_data_block_idx = module_start + (EXT2_FS->boot_block.inode_count + 1) * MAX_BLOCK_SIZE;

    // ensure that inode size is valid
    if((inode > EXT2_FS->boot_block.inode_count) || inode < 0) {
        return -1; 
    } 

    if (offset >= EXT2_FS->inodes[inode].length) {
        return 0;
    }

    // Data block idx within inode array 
    data_block_idx = offset / MAX_BLOCK_SIZE; 
 
    idx_1 = offset % MAX_BLOCK_SIZE;

    // Iterate through blocks and read bytes
    for(i = 0; i < length; i++) {
        if (i + offset >= EXT2_FS->inodes[inode].length)
            return count;
        

        if (i != 0) {
            // need to reset index back to the start of next data block
            if ((offset + i) % MAX_BLOCK_SIZE == 0) {
                data_block_idx++; 
                idx_1 = 0;
            }
        }

        // "if a bad data block number is found within the file bounds of the given inode, the function should also return -1."
        if(EXT2_FS->inodes[inode].data_block_num[data_block_idx] > EXT2_FS->boot_block.data_count - 1)          
            return -1; 
        

        uint8_t* val = (uint8_t*)(inside_data_block_idx + (EXT2_FS->inodes[inode].data_block_num[data_block_idx] * MAX_BLOCK_SIZE) + idx_1);
        memcpy(buf + count, val, 1);
           
        count++;
        idx_1++;
    }
         
    return count; 
}

// Test Case: Copy disk image into contigious memory in file system 



/* 
 * reading_from_file
 *   DESCRIPTION: Read to the end of the file or the end of the buffer provided
 *   INPUTS: fd--file description idx for PCB, buf--buffer to write read data to, nbytes--number of bytes to read
 *   OUTPUTS: none
 *   RETURN VALUE: 0 if all of file is read, position in file read to otherwise
 */
int32_t reading_from_file (int32_t fd, void* buf, int32_t nbytes) {
    PCB_t* PCB = get_PCB_from_stack_2(get_pid()); 
    // Will be implemented when PCB is implemented. No point in really implementing this without implementing PCB. 
    // Check whether fd is a valid value, and the file at that fd is open
    // printf("BUFFER: %s\n", buf);
    // printf("NBYTES: %d\n", nbytes);
    if(fd < 0 || fd > 7 || PCB->file_array[fd].open_close_flag == 0) {
        return -1; 
    }
    int position = 0;
    
    //keep track of position based on bytes read
    position = read_data(PCB->file_array[fd].inode_n, PCB->file_array[fd].file_pos, (uint8_t*)buf, nbytes);
    // printf("POSITION 1: %d\n", position);
    // Update position in file to start reading from next time 
    PCB->file_array[fd].file_pos = PCB->file_array[fd].file_pos + position;
    // If the position in file was beyond the size of the file, reset the position to read from 
    if (PCB->file_array[fd].file_pos > EXT2_FS->inodes[PCB->file_array[fd].inode_n].length) {
        PCB->file_array[fd].file_pos = 0; 
    }
    if(position < 0){
        return 0;
    }
    // printf("POSITION 3: %d\n", position);
    // printf("POSITION 4: %d\n", PCB->file_array[fd].file_pos);
    return position;
}


/* 
 * writing_from_file
 *   DESCRIPTION: Exists as a formality, will always return -1 because file system is read-only
 *   INPUTS: fd--file description idx for PCB, buf--buffer to read data to write, nbytes--number of bytes to read
 *   OUTPUTS: none
 *   RETURN VALUE: -1
 */
int32_t writing_from_file (int32_t fd, const void* buf, int32_t nbytes) {
    return -1; 
}


/* 
 * opening_file
 *   DESCRIPTION: Modify the PCB by placing this file
 *   INPUTS: filename of file to open
 *   OUTPUTS: none
 *   RETURN VALUE: -1 on fail, fd on success (change in functionality from documentation!)
 */
int32_t opening_file (const uint8_t* filename) {
    if (filename[0] == '\0')
        return -1;
    

    PCB_t* PCB = get_PCB_from_stack_2(get_pid()); 
    // Obtain file information from copy of its dentry object
    dentry_t directory_entry; 
    if(read_dentry_by_name(filename, &directory_entry) == -1){
        return -1;
    }

    // Create a object with some file info to load onto the PCB
    file_info curr_file; 
    curr_file.open_close_flag = 1; 

    // jump_table* f_ops; 

    // open_dir could technically call this in future checkpoints
    // Currently open_dir has retired functionality
    if(directory_entry.filetype == 0) {
        curr_file.ops = &rtc_ops; 
    } 
    else if(directory_entry.filetype == 1) {
        curr_file.ops = &dir_ops; 
    }
    else if(directory_entry.filetype == 2) {
        curr_file.ops = &file_ops; 
    }
    else {
        curr_file.ops = &std_ops; 
    }

    // Actually execute the appropriate open
    int failure = 0; 
    if(directory_entry.filetype != 2) {
        failure = curr_file.ops->open(filename); 
        if(failure == -1) {
            return -1; 
        }
    }

    curr_file.inode_n = directory_entry.inode_num;
    curr_file.file_pos = 0; 

    // find a place in the PCB to place our file and place it
    int i; 
    for(i = 2; i < 8; i++) {
        if(PCB->file_array[i].open_close_flag == 0) {
            PCB->file_array[i] = curr_file; 
            return i; 
        } 
    }
    // If there is no open space in the PCB, we can't open this file yet
    return -1;    
}


/* 
 * close_file
 *   DESCRIPTION: Remove file from PCB
 *   INPUTS: filename of file to close
 *   OUTPUTS: none
 *   RETURN VALUE: -1 on fail, 0 on success 
 */
int32_t close_file(int32_t fd) {
    PCB_t* PCB = get_PCB_from_stack_2(get_pid()); 
    // Ensure that your fd is within the bounds of your file_array
    if(fd < 0 || fd > 7) {
        return -1; 
    }
    // Set the flag to close. Sufficient to be overwritten and such in other functions
    if(PCB->file_array[fd].open_close_flag == 0) {
        return -1;
    }
    PCB->file_array[fd].open_close_flag = 0;
    return 0; 
}


/* 
 * reading_from_dir
 *   DESCRIPTION: Read the full name of the directory
 *   INPUTS: fd--file description idx for PCB, buf--buffer to write read data to, nbytes--number of bytes to read
 *   OUTPUTS: none
 *   RETURN VALUE: directory name
 */
int32_t reading_from_dir (int32_t fd, void* buf, int32_t nbytes) {
    PCB_t* PCB = get_PCB_from_stack_2(get_pid()); 
    dentry_t directory_entry; 

    // We are reading the next unread file in the directory. If we have reached end of all directories to read, reset global var and return 0
    if(read_dentry_by_index(PCB->var_for_reading, &directory_entry) == -1){
        PCB->var_for_reading = 0; 
        return -1; 
    }

    // Retrieve the filename to send back 
    strncpy(buf, (int8_t*) directory_entry.filename, FILENAME_LEN); 
    int length; 
    length = 0; 

    // Find the size of the filename
    while((directory_entry.filename[length] != NULL) && (length < FILENAME_LEN)) {

        length++;
    }

    // If your next file is beyond the number of files in file system, reset global var counter back to first file in filesystem
    PCB->var_for_reading++; 
    if(PCB->var_for_reading > EXT2_FS->boot_block.data_count) {
        PCB->var_for_reading = 0; 
        return 0; 
    }   

    // // Retrieve file type and file size and convert to chars to send back to caller for displaying to screen
    // itoa(directory_entry.filetype, type, 10);

    // uint32_t val = EXT2_FS->inodes[directory_entry.inode_num].length;
    // itoa(val, val2, 10);

    // strncpy(buf + length + 3, val2, 6);
    // strncpy(buf + length + 1, type, 1); 



    return length; 
}

/* 
 * writing_from_dir
 *   DESCRIPTION: Read the full name of the directory
 *   INPUTS: fd--file description idx for PCB, buf--buffer to read data to write, nbytes--number of bytes to read
 *   OUTPUTS: none
 *   RETURN VALUE: directory name
 */
int32_t writing_from_dir (int32_t fd, const void* buf, int32_t nbytes) {
    return -1; 
}


/* 
 * opening_dir
 *   DESCRIPTION: Modify the PCB by placing this file
 *   INPUTS: filename of file to open
 *   OUTPUTS: none
 *   RETURN VALUE: -1 on fail, 0 on success 
 */
int32_t opening_dir (const uint8_t* filename) {
    PCB_t* PCB = get_PCB_from_stack_2(get_pid()); 
    // return opening_file(filename);
    // Initialize var_for_reading to 0 to mean that we want to read the first file in directory
    PCB->var_for_reading = 0; 
    return 0; 
}


/* 
 * close_file
 *   DESCRIPTION: Remove file from PCB
 *   INPUTS: filename of file to close
 *   OUTPUTS: none
 *   RETURN VALUE: -1 on fail, 0 on success 
 */
int32_t close_dir(int32_t fd) {
    // Once directory files are setup, this code is relevant
    PCB_t* PCB = get_PCB_from_stack_2(get_pid()); 
    PCB->var_for_reading = 0; 
    return close_file(fd); 

    // // Once directory files are setup, this code is relevant
    // // Check whether fd is within our PCB
    // if(fd < 0 || fd > 7) {
    //     return -1; 
    // }
    // // Set the flag for the directory file to closed
    // if(PCB->file_array[fd].open_close_flag == 0) {
    //     return -1;
    // }
    // PCB->file_array[fd].open_close_flag = 0;
    // return 0; 
}





