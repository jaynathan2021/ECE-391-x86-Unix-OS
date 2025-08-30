#ifndef PAGE_H
#define PAGE_H

#include "types.h"
//#include "pageAsm.S"
//#include "pageAsm.h"

#define PD_SIZE 1024
#define PT_SIZE 1024
#define PAGE_SIZE 4096
#define VIDEO_MEM 0xB8000


// Define two separate structures for page directory entries with different layouts

// Page Directory Struct
typedef struct page_directory_table_t{
    uint32_t P : 1;                  // Bit 0: Present (If set, the page is in physical memory)
    uint32_t R_W : 1;                // Bit 1: Read/Write (Readable and writable)
    uint32_t U_S : 1;                // Bit 2: User/Supervisor (User/supervisor level)
    uint32_t PWT : 1;                // Bit 3: Page-level Write-Through (Controls write-through abilities of the page)
    uint32_t PCD : 1;                // Bit 4: Cache Disable (If set, the page will not be cached; otherwise, it will be)
    uint32_t A : 1;                  // Bit 5: Accessed (Used to discover whether a PDE or PTE was read during virtual address translation)
    uint32_t AVL2 : 1;               // Bit 6: Available for system software use
    uint32_t PS : 1;                 // Bit 7: Page Size (0 for 4 KiB, 1 for 4 MiB)
    uint32_t AVL : 4;                // Bits 11-8: Available for system software use
    uint32_t Page_Base_Address : 20; // Bits 31-12: Page Table Base Address

}page_directory_table_t;

// Page Table Struct
typedef struct page_table_entry_t
{
    uint32_t P : 1;                  // Bit 0: Present
    uint32_t R_W : 1;                // Bit 1: Read/Write
    uint32_t U_S : 1;                // Bit 2: User/Supervisor
    uint32_t PWT : 1;                // Bit 3: Write-Through
    uint32_t PCD : 1;                // Bit 4: Cache Disable
    uint32_t A : 1;                  // Bit 5: Accessed
    uint32_t D : 1;                  // Bit 6: Dirty
    uint32_t PAT : 1;                // Bit 7: Page Attribute Table
    uint32_t G : 1;                  // Bit 8: Global
    uint32_t AVL : 3;                // Bits 11-9: Available
    uint32_t Page_Base_Address : 20; // Bits 31-12: Page Table Base Address
} page_table_entry_t;


// Set up Page Table and Directly (Implemented as Arrays of Structs for Contiguous Memory of 32-bit words)
page_directory_table_t PD[PD_SIZE] __attribute__((aligned(PAGE_SIZE)));  // Making a Page Directory table of size 1024
page_table_entry_t PT[PT_SIZE] __attribute__((aligned(PAGE_SIZE))); // Making a Page Directory table of size 1024
// Separate Page Table specifically for video memory
//page_table_entry_t PT_VM[PT_SIZE] __attribute__((aligned(PAGE_SIZE)));

/* 
 * page_table_init()
 *   DESCRIPTION: Initialize the contents of all of the Page Directory and Page Table arrays. 
                  Bits set based on IA32 documentation.
 *   INPUTS: none
 *   OUTPUTS: none
 *   RETURN VALUE: none 
 */
void page_table_init();

/* loadPageDirectory()
 *  Functionality: Calls ASM code that enables paging, allows page mixing, and loads the page directory
 *  Arguments: A pointer that point to the beginning of the page directory
 *  Return: none
 *  References: OsDev setting up paging wiki section
 ***********************************************************************************
 *  IMPORTANT NOTICE FOR READER
 */
void loadPageDirectory(unsigned int *pd); 
void BRUH(uint32_t curr_pid);
void update_video_memory_paging(uint8_t new_phys_page); 

#endif /* PAGE_H */
