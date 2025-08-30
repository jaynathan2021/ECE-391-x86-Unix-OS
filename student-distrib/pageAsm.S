#define ASM     1

.globl loadPageDirectory


/* 
 * loadPageDirectory
 *   DESCRIPTION: Sets the Control Registers (CR) of the Processor with the correct bits for working with pages
 *   INPUTS: Address to load into %CR3
 *   OUTPUTS: none
 *   RETURN VALUE: none
 */
loadPageDirectory:
    # Set Callee Stack Frame
    pushl %ebp
    movl %esp, %ebp

    # Set %CR3 using input arg
    # Set CR3 to the first address of the Page Directory
    movl 8(%ebp), %eax
    movl %eax, %cr3

    # Set %CR4
    movl %cr4, %eax
    # Set Page size to 4 KiB by setting 0x010 to CR4
    orl $0x00000010, %eax
    movl %eax, %cr4

    # Set %CR0
    movl %cr0, %eax
    # Setting 0x8...1 sets the Paging and Protection bits of CR0
    orl $0x80000001, %eax
    movl %eax, %cr0
    
    # Callee-teardown and return 
    movl %ebp, %esp
    popl %ebp
    ret
