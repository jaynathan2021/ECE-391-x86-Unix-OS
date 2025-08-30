#include "rtc.h"
#include "i8259.h"
#include "lib.h"

#include "types.h"


#define rtc_IRQLINE 0x08
#define r_w_CMOS_CONFIG_SPACE 0x71
#define register_b 0x8B
#define register_c 0x0C
#define register_number 0x70


/* Spinlock Question:
I think the reason we dont need spinlocks is beccause we are only reading/writing the 
rtc_intr_flag directly, and spinlocks r used in a multi threaded setting. So we dont
need to worry about race conditions happening when we are directly changing the rtc flag.
*/

// this flag tracks when rtc interrupts happen, by default set to low
volatile int rtc_intr_flag = 0;

/*   rtc_read
 *   DESCRIPTION: This function waits for the interupt flag to be triggered then sets the flag from high to low
 *   INPUTS: a file directory fd, a buffer that holds the frequency we want to read/write, number of bytes we are passing
 *   OUTPUTS: sets rtc interupt flag to low
 *   RETURN VALUE: 0 by default
 */
int32_t rtc_read(int32_t fd, void* buf, int32_t nbytes) {
    // waits for rtc_intr_flag
    while(!rtc_intr_flag);
    // after flag raised, set to 0
    rtc_intr_flag = 0;
    // by default return 0
    return 0;
}

/*   rtc_write
 *   DESCRIPTION: This function, given a specific frequency passed in through buff, the function will check if the frequency
                  passed through meets the required format, and checks whether the value is a power of 2, to then pass it to
                  set_rtc_freq to change into the desired frequency.
                   
 *   INPUTS: a file directory fd, a buffer that holds the frequency we want to read/write, number of bytes we are passing
 *   OUTPUTS: sets rtc frequency to specified value
 *   RETURN VALUE: 0 --> works, -1 --> failed
 */
int32_t rtc_write(int32_t fd, const void* buf, int32_t nbytes) {
    // gonna be tracking r curent freq given in buf
    int32_t curr_freq;

    // if buffer has stuff && 4 bytes r passed
    if( (buf != NULL) && (nbytes == 4) ) {
        // im pretty sure buf is just the input for what we want to freq to
        curr_freq = *((uint32_t *) buf);
        // check if freq in range
        if((curr_freq >= 2) && (curr_freq <= 1024)) { // check btw a freq of 2 & 1024hz handled by rtc
            // check if freq is pwr 2, freq is determined by most sig bits binary val
            if(is_power_of_two(curr_freq)){
                // set the rtc freq to what we passed
                set_rtc_freq(curr_freq);
                return 0;
            }
        }
    }
    return -1;
}

/*   rtc_open
 *   DESCRIPTION: This function, by default will set the rtc rate to 2hz.    
 *   INPUTS: filename
 *   OUTPUTS: sets rtc frequency by default to 2hz
 *   RETURN VALUE: 0 --> default
 */
int32_t rtc_open(const uint8_t* filename) {
    // call set_rtc_freq to set to 2hz
    set_rtc_freq(2);
    return 0;
}

/*   rtc_close
 *   DESCRIPTION: This function,    
 *   INPUTS: a file directory fd
 *   OUTPUTS: sets rtc frequency to specified value
 *   RETURN VALUE: 0 --> default
 */
int32_t rtc_close(int32_t fd){
    // do nothing for now
    return 0;
}

/*   is_power_of_two
 *   DESCRIPTION:          
 *   INPUTS: an integer value we want to check
 *   OUTPUTS: sets rtc frequency to specified value
 *   RETURN VALUE: 0 --> works, -1 --> failed
 */
int32_t is_power_of_two(int n) {
    // returns 1 if power of 2, 0 otherwise
    return n && (!(n & (n - 1)));
}

/*   is_power_of_two
 *   DESCRIPTION: From the passed in frequency value, finds the most significant bit 
 *                to determine the log2 of the frequency. It then calculates the 
 *                interrupt rate and writes this rate to the CMOS ports to set the 
 *                RTC frequency.  
 *     
 *   INPUTS: the current frequency we want to set the RTC to
 *   OUTPUTS: writes our calculated rate from frequency value into CMOS ports
 *   RETURN VALUE: none
 */
void set_rtc_freq(int32_t curr_freq) {
    // keeping track of most sigbit for finding log of frequency
    int8_t sig_bit;
    // find interrupt rate
    int32_t intr_rate;
    // looping through
    int i;
    
    sig_bit = 0;
    // looping through 32 bits to find highest bit
    for(i = 0; i < 32; i++){
        //need the most sig bit from the freq val in order to calc the log 
        if( curr_freq & (1 << i) )
            sig_bit = i;      
    }

    // formula: intr_rate = 16 − sig_bit intr_rate=16−sig_bit calculates the division factor for the RTC's base frequency
    intr_rate = (16 - (sig_bit));

    // generic CMOS register stuff:
    cli();                                    // disable all interrupts
    outb(0x0A, 0x70);                         // select Register A of CMOS(RTC control reg)
    char prev = inb(0x71);                    // read the curr value of reg A
    outb(0x0A, 0x70);                         // go to reg A (writing)
    outb( (prev & 0xF0) | intr_rate, 0x71);   // write the calculated rate to the lower 4 bits of reg A, keep high 4 bits the same
    sti();                                    // restores interupts

}

/*   set_rtc
 *   DESCRIPTION: Majority of this code was found in OSDev documentations:
 *                This function will turn on the IRQ8 line and allow interreupts through this line.
 *                By changing the RTC's B reg to enable the periodic interrupts. Interrrupts are then
 *                temp disabled and then re-enabled at the end.
 *   INPUTS: none
 *   OUTPUTS: none
 *   RETURN VALUE: none
 *
 */
void set_rtc()
{
    char prev;
    cli();                                    // disabling interrupt flag
    enable_irq(rtc_IRQLINE);                  // enable interrupts from RTC, thats mapped from IRQ 8
    outb(register_b, register_number);        // select reg B, and disable non mask interrupts
    prev = inb(r_w_CMOS_CONFIG_SPACE);        // read the curr value in reg B as prev
    outb(register_b, register_number);        // reset the index again, cause the read will reset the index at reg D
    outb(prev | 0x40, r_w_CMOS_CONFIG_SPACE); // write to the prev value with 0x40, turnin on bit 6 for reg B
    sti();                                    // restoring interrupt flag

}

/*   run_rtc
 *   DESCRIPTION: The function temp disables interrupts, then tests the interrupt handler by calling test_interrupts().
 *                Then it reads from the RTC stat register to clear any interrupt that stills needs to be processed, and
 *                then sends a EOI for IRQ #8. If register C is not read after IRQ 8, then the interrupt will not happen again.
 *
 *   INPUTS: none
 *   OUTPUTS: none
 *   RETURN VALUE: none
 *
 */
void run_rtc()
{
    cli();                             // disabling interrupt flag
    //test_interrupts();                 // tests interrupt handler
    outb(register_c, register_number); // select RTC stat reg C
    inb(r_w_CMOS_CONFIG_SPACE);        // reading from reg C, to clear any

    rtc_intr_flag = 1;                 // set rtc interupt flag high

    send_eoi(8);                       // send EOI for IRQ 8
    sti();                             // restoring interrupt flag
}
