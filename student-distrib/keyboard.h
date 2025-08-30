#include "types.h"
#define F1_SCANCODE 0x3b
#define F2_SCANCODE 0x3c
#define F3_SCANCODE 0x3d

void set_keyboard();
void disable_keyboard();
void read_keyboard();
char get_key_from_scancode(int scancode);
char get_capital_key_from_scancode(int scancode);
char get_shift_key_from_scancode(int scancode);
char get_cap_shift_key_from_scancode(int scancode);
void update_arrow(int scancode);
void terminal_switch(uint8_t new_terminal);
void print_buffer();

int32_t terminal_read (int32_t fd, void* buf, int32_t nbytes);
int32_t terminal_write (int32_t fd, const void* buf, int32_t nbytes);
int32_t terminal_open (const uint8_t* filename);
int32_t terminal_close (int32_t fd);

