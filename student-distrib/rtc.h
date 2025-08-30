#include "types.h"

void set_rtc();
void run_rtc();
int32_t rtc_read (int32_t fd, void* buf, int32_t nbytes);
int32_t rtc_write (int32_t fd, const void* buf, int32_t nbytes);
int32_t rtc_open (const uint8_t* filename);
int32_t rtc_close (int32_t fd);

void set_rtc_freq(int32_t curr_freq);
int32_t is_power_of_two(int n);
