/* i8259.c - Functions to interact with the 8259 interrupt controller
 * vim:ts=4 noexpandtab
 */

#include "i8259.h"
#include "lib.h"

/* Interrupt masks to determine which interrupts are enabled and disabled */
uint8_t master_mask; /* IRQs 0-7  */
uint8_t slave_mask;  /* IRQs 8-15 */

#define offset 0x01


/*   i8259_init
 *   DESCRIPTION: Initializes Intel's 8259 PIC, by initializing both the master and slave controllers
 *                by sending specific ICW's to their respective ports. It also configures interrupt masks
 *                for both master and slave PICs.
 *   INPUTS: none
 *   OUTPUTS: none
 *   RETURN VALUE: none
 */
void i8259_init(void)
{
    outb(ICW1, MASTER_8259_PORT);
    outb(ICW2_MASTER, MASTER_8259_PORT | offset);
    outb(ICW3_MASTER, MASTER_8259_PORT | offset);
    outb(ICW4, MASTER_8259_PORT | offset);

    outb(ICW1, SLAVE_8259_PORT);
    outb(ICW2_SLAVE, SLAVE_8259_PORT | offset);
    outb(ICW3_SLAVE, SLAVE_8259_PORT | offset);
    outb(ICW4, SLAVE_8259_PORT | offset);

    slave_mask = 0xFF;
    master_mask = 0xFB;
}

/*   enable_irq
 *   DESCRIPTION: unmasks the specific IRQ triggered. By checking if the IRQ number is between 0 & 7,
 *                it affects the master PIC; if between 8 & 15, it affects the slave PIC.
 *   INPUTS: none
 *   OUTPUTS: none
 *   RETURN VALUE: none
 *
 */
void enable_irq(uint32_t irq_num)
{
    // return if IRQ # is out of range
    if (irq_num < 0)
    {
        return;
    }
    // if IRQ # is within [0-7] we change the master PIC's mask
    else if (irq_num <= 7)
    {
        master_mask &= ~(1 << irq_num);
        outb(master_mask, MASTER_8259_PORT | offset);
    }
    // if IRQ # is within [8-15] we change the slave PIC's mask
    else if (irq_num <= 15)
    {
        slave_mask &= ~(1 << (irq_num - 8));
        outb(slave_mask, SLAVE_8259_PORT | offset);
    }
    // return if IRQ # is out of range
    else
    {
        return;
    }
}

/*   disable_irq
 *   DESCRIPTION: masks the specific IRQ triggered. By checking if the IRQ number is between 0 & 7,
 *                it affects the master PIC; if between 8 & 15, it affects the slave PIC.
 *   INPUTS: none
 *   OUTPUTS: none
 *   RETURN VALUE: none
 *
 */
void disable_irq(uint32_t irq_num)
{
    // return if IRQ # is out of range
    if (irq_num < 0)
    {
        return;
    }
    // if IRQ # is within [0-7] we change the master PIC's mask
    else if (irq_num <= 7)
    {
        master_mask |= (1 << irq_num);
        outb(master_mask, MASTER_8259_PORT | offset);
    }
    // if IRQ # is within [8-15] we change the slave PIC's mask
    else if (irq_num <= 15)
    {
        slave_mask |= (1 << (irq_num - 8));
        outb(slave_mask, SLAVE_8259_PORT | offset);
    }
    // return if IRQ # is out of range
    else
    {
        return;
    }
}

/*   send_eoi
 *   DESCRIPTION: Majority of this code was found in OSDev documentations:
                  The func sends an EOI command to the correspondin PIC to tell us that a interrupt
                  service routine completed. If the IRQ number is between 0 & 7, the EOI is sent to the
                  master PIC. If its between 8 & 15, EOIs are sent to both the slave PIC (specific IRQ)
                  and the master PIC (cascade interrupt).
 *   INPUTS: none
 *   OUTPUTS: none
 *   RETURN VALUE: none
 *
 */
void send_eoi(uint32_t irq_num)
{
    // return if IRQ # is out of range
    if (irq_num < 0)
    {
        return;
    }
    // if IRQ # is within [0-7] send EOI to master PIC
    else if (irq_num <= 7)
    {
        outb(EOI | irq_num, MASTER_8259_PORT);
    }
    // if IRQ # is within [8-15] send EOIs to both slave & master PIC's
    else if (irq_num <= 15)
    {
        outb(EOI | (irq_num - 8), SLAVE_8259_PORT);
        outb(EOI | 2, MASTER_8259_PORT);
    }
    // return if IRQ # is out of range
    else
    {
        return;
    }
}
