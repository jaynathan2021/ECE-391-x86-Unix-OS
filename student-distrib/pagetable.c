#include "pagetable.h"

/* 
 * page_table_init
 *   DESCRIPTION: Initialize the contents of all of the Page Directory and Page Table arrays. 
                  Bits set based on IA32 documentation.
 *   INPUTS: none
 *   OUTPUTS: none
 *   RETURN VALUE: none 
 */

void page_table_init()
{
    
    ///////////////////////////Page Table setup////////////////////////////////
    int i;
    for (i = 0; i < PT_SIZE; i++)
    {
        // first_page_table[i] = (i * 0x1000) | 3; ---> attributes: supervisor level, read/write, present.
        PT[i].P = 0; 
        PT[i].Page_Base_Address = i; 
        PT[i].R_W = 1;
        PT[i].U_S = 0;
        PT[i].PWT = 0;
        PT[i].PCD = 0;
        PT[i].A = 0;
        PT[i].D = 0;
        PT[i].PAT = 0;
        PT[i].AVL = 0;

    // 0xB8000 mod 4MB equals zero. This means video mem is within the first index of PTE
    // 0xB8000/ 4KB == 184 which is the index for PTE which tell us where video mem starts
        if (i == VIDEO_MEM / PAGE_SIZE) // 0xB8000 / PAGE_SIZE
        {
            PT[i].Page_Base_Address = VIDEO_MEM / PAGE_SIZE; //184
            PT[i].P = 1; 
            PT[i].R_W = 1; 
            PT[i].U_S = 0;
            PT[i].PWT = 0;
            PT[i].PCD = 0;
            PT[i].A = 0;
            PT[i].D = 0;
            PT[i].PAT = 0;
            PT[i].AVL = 0;
        }
        if (i == (VIDEO_MEM / PAGE_SIZE) + 1) // 0xB8000 / PAGE_SIZE
        {
            PT[i].Page_Base_Address = (VIDEO_MEM / PAGE_SIZE) + 1; //184
            PT[i].P = 1; 
            PT[i].R_W = 1; 
            PT[i].U_S = 0;
            PT[i].PWT = 0;
            PT[i].PCD = 0;
            PT[i].A = 0;
            PT[i].D = 0;
            PT[i].PAT = 0;
            PT[i].AVL = 0;
        }
        if (i == (VIDEO_MEM / PAGE_SIZE) + 2) // 0xB8000 / PAGE_SIZE
        {
            PT[i].Page_Base_Address = (VIDEO_MEM / PAGE_SIZE) + 2; //184
            PT[i].P = 1; 
            PT[i].R_W = 1; 
            PT[i].U_S = 0;
            PT[i].PWT = 0;
            PT[i].PCD = 0;
            PT[i].A = 0;
            PT[i].D = 0;
            PT[i].PAT = 0;
            PT[i].AVL = 0;
        }
        if (i == (VIDEO_MEM / PAGE_SIZE) + 3) // 0xB8000 / PAGE_SIZE
        {
            PT[i].Page_Base_Address = (VIDEO_MEM / PAGE_SIZE) + 3; //184
            PT[i].P = 1; 
            PT[i].R_W = 1; 
            PT[i].U_S = 0;
            PT[i].PWT = 0;
            PT[i].PCD = 0;
            PT[i].A = 0;
            PT[i].D = 0;
            PT[i].PAT = 0;
            PT[i].AVL = 0;
        }
    }
    ///////////////////////// VM Page Table setup//////////////////////////////
    

    /////////////////Page Directory Setup///////////////////////////////
    for (i = 0; i < PD_SIZE; i++)
    {
        // Set the Video Page
        if (i == 0)
        {
            PD[i].P = 1;
            PD[i].R_W = 1;
            PD[i].U_S = 0;
            PD[i].PWT = 0;
            PD[i].PCD = 0;
            PD[i].A = 0;
            PD[i].AVL2 = 0;
            PD[i].PS = 0;
            PD[i].AVL = 0;
            PD[i].Page_Base_Address = (((unsigned int)PT) >> 12); // Extract the address of PT by right shifting with zero-extension of address bits

        }
        // Set the Kernel Page
        else if (i == 1)
        {
            PD[i].P = 1;
            PD[i].R_W = 1;
            PD[i].U_S = 0;
            PD[i].PWT = 0;
            PD[i].PCD = 0;
            PD[i].A = 0;
            PD[i].AVL2 = 0;
            PD[i].PS = 1;
            PD[i].AVL = 0x01; // same as setting global to 1
            PD[i].Page_Base_Address = (0x000001)<< 10; //1 is placed in bit 22 of address
        }
        // Set up the page that stacks user programs
        // Program Image
        else if (i == 32)
        {
            uint32_t temp_addr = 0x800000;
            // P = Present in Physical Memory
            PD[32].P = 1;
            // Can Read Write
            PD[32].R_W = 1;
            // PS = 1 means address represents virtual memory address, When PS = 1, you must be 4 MiB aligned
            PD[32].PS = 1;
            // U_S means anybody can access page
            PD[32].U_S = 1;
            PD[32].Page_Base_Address =  (((unsigned int)temp_addr));
        }
        // Set Everything Else (Not Present Data)
        else{
            PD[i].P = 0;
            PD[i].R_W = 0;
            PD[i].U_S = 0;
            PD[i].PWT = 0;
            PD[i].PCD = 0;
            PD[i].A = 0;
            PD[i].AVL = 0;
            PD[i].PS = 0;
            PD[i].AVL2 = 0;
            PD[i].Page_Base_Address = 0;
        }
    } 
    // Call the Assembly Code to set the Control Registers of the Processor 
    loadPageDirectory((unsigned int* )PD);
};

void BRUH(uint32_t curr_pid)
{
    uint32_t temp_addr = 0x800000 + curr_pid * 0x400000;
    PD[32].Page_Base_Address =  ((unsigned int)temp_addr) >> 12;
}

void update_video_memory_paging(uint8_t new_phys_page) {
    // Is this right?
    PT[VIDEO_MEM / PAGE_SIZE].Page_Base_Address = VIDEO_MEM / PAGE_SIZE + new_phys_page; 
}
