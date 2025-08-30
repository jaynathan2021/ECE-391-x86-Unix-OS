.text
# defining labels & c functions: 
.globl sys_call_jump_tbl
.globl jump_table
.globl flush_tlb
.globl context_switch
.globl halt_stack_fix

/* 
 * sys_call_jump_tbl
 *   DESCRIPTION: System call jump table used to save state, validate system call number and jump to the appropriate system call handler.
 *   INPUTS: %eax -- System call number
 *           %ebx, %ecx, %edx -- System call arguments
 *   OUTPUTS: none
 *   RETURN VALUE: -1 if invalid syscall 
 */
sys_call_jump_tbl:
    # save reg & flags
    pushl %ebx
    pushl %ecx
    pushl %edx
    pushl %edi
    pushl %esi
    pushfl
   
    # load arguments
    pushl %edx
    pushl %ecx
    pushl %ebx
    
    # check call # within [1-10]
    cmpl $1, %eax
    jl invalid_command
    cmpl $10, %eax
    jg invalid_command
    addl $-1, %eax
    # call jumptable to avoid mem leak
    call *jump_table(, %eax, 4)
    
    # restore arguments
    popl %ebx
    popl %ecx
    popl %edx
    # restore all reg & flags
    popfl
    popl %esi
    popl %edi
    popl %edx
    popl %ecx
    popl %ebx
    iret 

    # invalid system call #
    invalid_command:
        # return -1
        popl %ebx
        popl %ecx
        popl %edx
        # restore all reg & flags
        popfl
        popl %esi
        popl %edi
        popl %edx
        popl %ecx
        popl %ebx
        movl $-1, %eax
        iret

# jump table for system calls (c-functions)
jump_table:
	.long halt, execute, read, write, open, close, getargs, vidmap, set_handler, sigreturn 

/* 
 * flush_tlb
 *   DESCRIPTION: Flushes the Translation Lookaside Buffer (TLB), which is a CPU cache used in paging process. 
                  Flushing process just means to basically interact with the %CR3 hardware register
 *   INPUTS: none
 *   OUTPUTS: none
 *   RETURN VALUE: none
 */
flush_tlb:
    pushl %eax
    movl %cr3, %eax
    movl %eax, %cr3
    popl %eax
    ret

/* 
 * context_switch
 *   DESCRIPTION: Performs a context switch to a new process.
 *   INPUTS: The new instruction pointer to set
 *   OUTPUTS: none
 *   RETURN VALUE: none
 */
context_switch:
    # Saving Data Segment
    movl 4(%esp), %ebx
    movl 8(%esp), %ecx
    # Save User Data Segment
    pushl $0x0000002B
    # Our ESP for kernel
    pushl %ecx
    # Saving all flags with interrupts
    pushfl 
    popl %eax
    # Bitmask to enable interrupts
    orl $0x0200, %eax
    pushl %eax
    # Save User Code Segment
    pushl $0x00000023
    # EIP, offset 0x0804 + 24b
    pushl %ebx
    # Triggers User Code
    iret

/* 
 * halt_stack_fix
 *   DESCRIPTION: pushes values to certain regesters for jump to execute return.
 *   INPUTS: 3 values including status, esp, and ebp
 *   OUTPUTS: none
 *   RETURN VALUE: status in eax
 */
halt_stack_fix:   
    pushl %ebp
    movl %esp, %ebp

    movl 8(%ebp), %eax     # get third arg (status)

    movl 12(%ebp), %esp     # get second arg (esp)

    movl 16(%ebp), %ebp       # get first arg (ep)

    leave
    ret
