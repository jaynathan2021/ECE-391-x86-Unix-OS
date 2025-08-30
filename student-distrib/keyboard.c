#include "keyboard.h"
#include "i8259.h"
#include "syscalls.h"
#include "filesys.h"
#include "lib.h"
#include "pagetable.h"


#define keyboard_IRQLINE 0x01
#define KEYBOARD_PORT 0x60
#define RELEASE_FLAG 0x80
#define CAPS_LOCK_SCANCODE 0x3A
#define RIGHT_SHIFT_SCANCODE 0x36
#define LEFT_SHIFT_SCANCODE 0x2A
#define BACKSPACE_SCANCODE 0X0E
#define TAB_SCANCODE 0x0F
#define ENTER_SCANCODE 0x1C
#define CTRL_SCANCODE 0x1D
#define LEFT_ARROW 0x4B
#define RIGHT_ARROW 0x4D
#define UP_ARROW 0x48
#define DOWN_ARROW 0x50
#define BUFFER_SIZE 128
#define ESC_SCANCODE 0x01
#define TAB_CHAR 9
#define ALT_SCANCODE 0x38


int caps_flag;
int backspace_flag;
int enter_flag;
int tab_flag;  
static int alt_pressed;
static int caps_lock_pressed;
static int shift_pressed;
static int ctrl_pressed;
int arrow_flag; 
char keyboard_buffer[BUFFER_SIZE];
int keyboard_buffer_counter;
int prev_keyboard_buffer_counter;

// Terminal switch
void terminal_switch(uint8_t new_terminal) {

    // change_color(new_terminal + 1);

    cli(); 

    // 1. Get previous terminal and set it to no longer seen
    uint8_t cur_term = get_current_terminal(); 
    // get current pid for process running in scheduler
    // uint8_t current_pid = get_pid(); 
    // get the terminal number for the terminal not being seen
    // uint8_t restore_term = PID_ARR[current_pid].TERMINAL_NUM; 
    // 
    // update_video_memory_paging(0);

    // Update display flag
    terminal_list[cur_term].is_showing = 0; 
    terminal_list[new_terminal].is_showing = 1; 


    // 3. Save Keyboard Buffer
    // For safety, set all of buffer to spaces 
    memset(terminal_list[cur_term].screen_info_keyboard_buffer, ' ', BUFFER_SIZE);
    // Store keyboard buffer
    memcpy(terminal_list[cur_term].screen_info_keyboard_buffer, keyboard_buffer, BUFFER_SIZE);
    // Store buffer_counter
    terminal_list[cur_term].keyboard_buffer_counter_term = keyboard_buffer_counter;
    
    // 4. Save Cursor
    terminal_list[cur_term].screen_info_screen_x = get_cursor_x();
    terminal_list[cur_term].screen_info_screen_y = get_cursor_y();

    // 5. Save current terminal memory in reserve page 
    memcpy((uint8_t*) (VIDEO_MEM + (cur_term+1)*SIZE_4KB), (uint8_t*) VIDEO_MEM, SIZE_4KB);
    // copy contents from the new terminal's page into the video memory (Update screen)
    change_color(new_terminal + 1);
    // clear(); 
    memcpy((uint8_t*) VIDEO_MEM, (uint8_t*) (VIDEO_MEM + (new_terminal+1)*SIZE_4KB), SIZE_4KB);
    memcpy((uint8_t*) VIDEO_MEM + 3840, (uint8_t*) (VIDEO_MEM + (new_terminal+1)*SIZE_4KB + 3840), 160);

    //6. Update Screen keyboard buffer and cursor
    // Clearing video memory
    // clear(); 
    change_color(new_terminal + 1); 
    // For safety, set all of buffer to spaces 
    memset(keyboard_buffer, ' ', BUFFER_SIZE);
    // Set Keyboard buffer
    memcpy(keyboard_buffer, terminal_list[new_terminal].screen_info_keyboard_buffer, BUFFER_SIZE);
    // Update cursor position
    set_cursor_x_y(terminal_list[new_terminal].screen_info_screen_x, terminal_list[new_terminal].screen_info_screen_y, new_terminal);
    // Update keyboard buffer counter
    keyboard_buffer_counter = terminal_list[new_terminal].keyboard_buffer_counter_term;
    change_color(new_terminal + 1); 
    // 2. First check whether new terminal was every previously opened

    // restore vid info back to where the scheduler 
    // update_video_memory_paging(restore_term + 1);
    
    if(terminal_list[new_terminal].is_activated == 0) {
        // 2a. If newly opening, execute shell first
        // All params for new_term struct should be set upon this call (including is_activated)
        // terminal_list[new_terminal].is_activated = 1;
        send_eoi(1);
        sti(); 
        execute((uint8_t*)"shell");
        return; 
    }
    sti(); 
    return; 
}
    


/* terminal_read()
 * Functionality: only returns when the enter key is pressed and should always add the newline character at the
end of the buffer before returning. Terminal read should be able to handle buffer overflow (User types more than 127 characters) and situations
where the size sent by the user is smaller than 128 characters
 *  Arguments: file descriptor, terminal buffer, about of bytes to copy
 *  Return: amount of bytes copied
 *  References: 
 ***********************************************************************************
 *  IMPORTANT NOTICE FOR READER
 */
int32_t terminal_read (int32_t fd, void* buf, int32_t nbytes) 
{
    while(!enter_flag);

    cli();
    // printf("TERMINAL READ: %s\n", buf);
    memset((char*) buf,'\0',BUFFER_SIZE);
    memcpy((char*) buf, keyboard_buffer, prev_keyboard_buffer_counter);
    sti();

    enter_flag = 0;

    return prev_keyboard_buffer_counter;
}
/* terminal_write()
 * Functionality: Writes the number of characters passed in the argument. Do not stop writing at a NUL
byte
 *  Arguments: file descriptor, terminal buffer, about of bytes to copy
 *  Return: amount of bytes copied
 *  References: document/website...
 ***********************************************************************************
 *  IMPORTANT NOTICE FOR READER
 */
int32_t terminal_write (int32_t fd, const void* buf, int32_t nbytes)
{

    int i = 0; 

    char* buf2 = (char*) buf;

    cli();
    while (i != nbytes)
    {
        if (buf2[i] == '\0')
        {
            i++;
            continue;
        }
        if(buf2[i] != TAB_CHAR) // as long as it is not tab
        {
            putc(buf2[i]);  
        }
        else{ // if the value you are about to print is the tab char call tabspace
            putc(' ');
        }
        i += 1;
    }
    // execute(buf2);
    sti();
    return i;
}
/* terminal_open()
 *  Functionality: none for now
 *  Arguments: filename
 *  Return: -1
 *  References: document/website...
 ***********************************************************************************
 *  IMPORTANT NOTICE FOR READER
 */
int32_t terminal_open (const uint8_t* filename)
{
    return -1;
}

/* functionName()
 *  Functionality: none for now
 *  Arguments: file descriptor
 *  Return: -1
 *  References: document/website...
 ***********************************************************************************
 *  IMPORTANT NOTICE FOR READER
 */
int32_t terminal_close (int32_t fd)
{
    return -1;
}

/*   set_keyboard
 *   DESCRIPTION: calls the enable_irq, to allow for interrupts from keyboard by flagging IR1
 *   INPUTS: none
 *   OUTPUTS: none
 *   RETURN VALUE: none
 */
void set_keyboard()
{
    enable_irq(keyboard_IRQLINE);
    caps_flag = 0;         // Initialize the Caps Lock flag
    caps_lock_pressed = 0; // Initialize the Caps Lock key state
    backspace_flag = 0;
    shift_pressed = 0;
    tab_flag = 0;
    keyboard_buffer_counter = 0;
    ctrl_pressed = 0;
    arrow_flag = 0;
}

/*   disable_keyboard
 *   DESCRIPTION: calls the disable_irq, to disallow for interrupts from keyboard by unflagging IR1
 *   INPUTS: none
 *   OUTPUTS: none
 *   RETURN VALUE: none
 */
void disable_keyboard()
{
    disable_irq(keyboard_IRQLINE);
}

/*   read_keyboard
 *   DESCRIPTION: read_keyboard takes in a keyboard input as the form of a scan code which needs to
 *                to be processed into an actual character to print to the screen
 *   INPUTS: none
 *   OUTPUTS: none
 *   RETURN VALUE: none
 */


void read_keyboard()
{
    // Clear Interrupt Flags
    cli();

    char pressed_key = -1;
    int val = inb(KEYBOARD_PORT);
    // printf(val);
    // Check for Caps Lock key press and toggle caps_flag
    if (val == CAPS_LOCK_SCANCODE && !caps_lock_pressed)
    {
        caps_flag = !caps_flag;
        caps_lock_pressed = 1;
    }

    
    /********TERMINAL SWITCH STUFF*************/
        // Check for ALT key being pressed
    else if (val == ALT_SCANCODE)
    {
        // putc('4');
        alt_pressed = 1;
    }
    // Check for ALT key being released
    else if ((val & RELEASE_FLAG) && (val == (ALT_SCANCODE | RELEASE_FLAG)))
    {
        // putc('5');
        alt_pressed = 0;
    }
    else if(val == F1_SCANCODE && alt_pressed){
        //this is where you would call your terminal switch function
        // putc('1');
        terminal_switch(0); 
    }

    else if(val == F2_SCANCODE && alt_pressed){
        //this is where you would call your terminal switch function
        // putc('2');
        terminal_switch(1); 
    }

    else if(val == F3_SCANCODE && alt_pressed){
        //this is where you would call your terminal switch function
        // putc('3');
        terminal_switch(2); 
    }


    // Check for CTRL key 
    else if (val == CTRL_SCANCODE)
    {
        ctrl_pressed = 1;
    }
    // Check for CTRL key release
    else if ((val & RELEASE_FLAG) && (val == (CTRL_SCANCODE | RELEASE_FLAG)))
    {
        ctrl_pressed = 0;
    }
    // Check for Left or Right Shift key press
    else if (val == RIGHT_SHIFT_SCANCODE || val == LEFT_SHIFT_SCANCODE)
    {
        shift_pressed = 1;
    }
    // Check for Shift key release
    else if ((val & RELEASE_FLAG) && (val == (LEFT_SHIFT_SCANCODE | RELEASE_FLAG) || val == (RIGHT_SHIFT_SCANCODE | RELEASE_FLAG)))
    {
        shift_pressed = 0;
    }
    // Check backspace key 
    else if (val == BACKSPACE_SCANCODE && !backspace_flag)
    {
        if (keyboard_buffer_counter != 0) {
            backspace_flag = 1;
            backspace();
            keyboard_buffer_counter--;
            if (keyboard_buffer[keyboard_buffer_counter] == TAB_CHAR) // if the character you are about to delete is tab, backspace 4 times in total
            {
                backspace();
                backspace();
                backspace();
                keyboard_buffer_counter -= 3;
            }
        }
    }
    else if ((val & RELEASE_FLAG) && (val == (BACKSPACE_SCANCODE | RELEASE_FLAG)))
    {
        backspace_flag = 0;
    }
    else if (backspace_flag)
    {
        if (keyboard_buffer_counter != 0) {
            backspace();
            keyboard_buffer_counter--;
            if (keyboard_buffer[keyboard_buffer_counter] == TAB_CHAR) // if the character you are about to delete is tab, backspace 4 times in total
            {
                backspace();
                backspace();
                backspace();
                keyboard_buffer_counter -= 3;
            }
        }
    }

    // check for TAB press
    else if ((keyboard_buffer_counter < BUFFER_SIZE) && val == TAB_SCANCODE && !tab_flag)
    {
        tab_flag = 1;
        tab_space();
        pressed_key = TAB_CHAR;
    }
    // Check for TAB key release
    else if ((val & RELEASE_FLAG) && (val == (TAB_SCANCODE | RELEASE_FLAG)))
    {
        tab_flag = 0;
    }
    else if ((keyboard_buffer_counter < BUFFER_SIZE) && tab_flag)
    {
        tab_space();
        pressed_key = TAB_CHAR;
    }

    // check enter flag
    else if (val == ENTER_SCANCODE && !enter_flag)
    {
        enter_flag = 1;
        putc('\n'); 
        prev_keyboard_buffer_counter = keyboard_buffer_counter;
        keyboard_buffer_counter = 0; //reset buffer if enter is pressed
    }
    else if ((val & RELEASE_FLAG) && (val == (ENTER_SCANCODE | RELEASE_FLAG)))
    {
        enter_flag = 0;
    }
    else if (enter_flag)
    {
        putc('\n');
        prev_keyboard_buffer_counter = keyboard_buffer_counter;
        keyboard_buffer_counter = 0; //reset buffer if enter is pressed
    }
    // No special keys are pressed
    else
    {
        caps_lock_pressed = 0;

        if ((val & RELEASE_FLAG) == 0)
        {
            // Key is pressed
            if (caps_flag || shift_pressed)
            {
                if (caps_flag && shift_pressed)
                {
                    // Both Caps Lock and Shift are active, print lowercase
                    pressed_key = get_cap_shift_key_from_scancode(val);
                }
                else if (caps_flag && !shift_pressed) {
                    // Key press event, convert to uppercase
                    pressed_key = get_capital_key_from_scancode(val);
                }
                else
                {
                    // Key press event, convert to uppercase
                    pressed_key = get_shift_key_from_scancode(val);
                }
            }
            else
            {
                // Regular key press event
                pressed_key = get_key_from_scancode(val);
            }
        }
    }

    // Check if a valid key press was detected
    if (pressed_key != -1)
    {
        if (keyboard_buffer_counter >= BUFFER_SIZE)
        {
            if ((pressed_key == 'l' ||  pressed_key == 'L') && ctrl_pressed == 1)  // if CTRL + l/L is pressed
            {
                clear();
                keyboard_buffer_counter = 0;
                memset(keyboard_buffer, ' ', BUFFER_SIZE);
                putc('3');
                putc('9');
                putc('1');
                putc('O');
                putc('S');
                putc('>');
                putc(' ');
            } 
        }
        else
        {
            keyboard_buffer[keyboard_buffer_counter] = pressed_key;
            if ((pressed_key == 'l' ||  pressed_key == 'L') && ctrl_pressed == 1) // if CTRL + l/L is pressed
            {
                clear();
                keyboard_buffer_counter = 0;
                memset(keyboard_buffer, ' ', BUFFER_SIZE);
                putc('3'); 
                putc('9');
                putc('1');
                putc('O');
                putc('S');
                putc('>');
                putc(' ');
            } 
            else if (pressed_key == TAB_CHAR) // if TAB was pressed
            {
                keyboard_buffer[keyboard_buffer_counter + 1] = pressed_key;
                keyboard_buffer[keyboard_buffer_counter + 2] = pressed_key;
                keyboard_buffer[keyboard_buffer_counter + 3] = pressed_key;
                keyboard_buffer_counter +=4;
            }
            else if (val == LEFT_ARROW || val == RIGHT_ARROW || val == DOWN_ARROW || val == UP_ARROW || val == ESC_SCANCODE) { // do nothing is it is an arrow or escape key
                
            }
            else {
                putc(pressed_key); 
                keyboard_buffer_counter++;
            }
        }
    }

    // Send an end of interrupt after performing this keyboard interrupt
    send_eoi(1);

    // Restore Interrupt Flags
    sti();
}

// printing whatever is in the keyboard buffer
void print_buffer(){
    int i;
    for(i = 0; i < keyboard_buffer_counter; i++){
        if(keyboard_buffer[i] != '\0'){
           putc(keyboard_buffer[i]);
        }
    }
    memset((char*) keyboard_buffer,'\0',BUFFER_SIZE);
}

/*   get_key_from_scancode
 *   DESCRIPTION: This is a table that takes a scan code and returns the ascii character associated with it
 *   INPUTS: int scancode
 *   OUTPUTS: none
 *   RETURN VALUE: char ascii
 *
 */
char get_key_from_scancode(int scancode)
{
    // Define an array to map scancodes to characters
    char keys[256] = {
        0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', 8, 9,
        'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', 13, 0, 'a', 's',
        'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0, '\\', 'z', 'x', 'c', 'v',
        'b', 'n', 'm', ',', '.', '/', 0, 0, 0, ' '};

    if (scancode >= 0 && scancode < 256)
    {
        return keys[scancode];
    }
    else
    {
        return -1; // Unknown key
    }
}

/* get_capital_key_from_scancode()
 *  Functionality: This is a table that takes a scan code and returns the ascii character associated with it, specifically for capital letters
 *  Arguments: int scancode
 *  Return: char ascii
 *  References: document/website...
 ***********************************************************************************
 *  IMPORTANT NOTICE FOR READER
 */
char get_capital_key_from_scancode(int scancode)
{
    // Define an array to map scancodes to characters
    char capital_keys[256] = {
        0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', 8, 9,
        'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '[', ']', 13, 0, 'A', 'S',
        'D', 'F', 'G', 'H', 'J', 'K', 'L', ';', '\'', '`', 0, '\\', 'Z', 'X', 'C', 'V',
        'B', 'N', 'M', ',', '.', '/', 0, 0, 0, ' '};

    if (scancode >= 0 && scancode < 256)
    {
        return capital_keys[scancode];
    }
    else
    {
        return -1; // Unknown key
    }
}
/* get_shift_key_from_scancode()
 *  Functionality: This is a table that takes a scan code and returns the ascii character associated with it, specifically for when caps lock is off and shift is on
 *  Arguments: int scancode
 *  Return: char ascii
 *  References: document/website...
 ***********************************************************************************
 *  IMPORTANT NOTICE FOR READER
 */
char get_shift_key_from_scancode(int scancode)
{
    // Define an array to map scancodes to characters
    char capital_keys[256] = {
        0, 27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', 8, 9,
        'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', 13, 0, 'A', 'S',
        'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~', 0, '|', 'Z', 'X', 'C', 'V',
        'B', 'N', 'M', '<', '>', '?', 0, 0, 0, ' '};

    if (scancode >= 0 && scancode < 256)
    {
        return capital_keys[scancode];
    }
    else
    {
        return -1; // Unknown key
    }
}

/* get_cap_shift_key_from_scancode()
 *  Functionality: This is a table that takes a scan code and returns the ascii character associated with it, specifically for when caps lock is off and shift is on
 *  Arguments: int scancode
 *  Return: char ascii
 *  References: document/website...
 ***********************************************************************************
 *  IMPORTANT NOTICE FOR READER
 */
char get_cap_shift_key_from_scancode(int scancode)
{
    // Define an array to map scancodes to characters
    char capital_keys[256] = {
    0, 27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', 8, 9,
    'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '{', '}', 13, 0, 'a', 's',
    'd', 'f', 'g', 'h', 'j', 'k', 'l', ':', '"', '~', 0, '|', 'z', 'x', 'c', 'v',
    'b', 'n', 'm', '<', '>', '?', 0, 0, 0, ' '};

    if (scancode >= 0 && scancode < 256)
    {
        return capital_keys[scancode];
    }
    else
    {
        return -1; // Unknown key
    }
}


// implement later
/*

    else if ((val == LEFT_ARROW || val == UP_ARROW || val == RIGHT_ARROW || val == DOWN_ARROW) && !arrow_flag)
    {
        arrow_flag = 1;
        update_arrow(val);
    }
    else if ((val & RELEASE_FLAG) && ((val == (LEFT_ARROW | RELEASE_FLAG)) || (val == (UP_ARROW | RELEASE_FLAG)) || (val == (RIGHT_ARROW | RELEASE_FLAG)) || (val == (DOWN_ARROW | RELEASE_FLAG))))
    {
        arrow_flag = 0;
    }
    else if (arrow_flag)
    {
        update_arrow(val);
    }
*/

