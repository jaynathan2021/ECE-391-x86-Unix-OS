#ifndef TESTS_H
#define TESTS_H

#include "types.h"

// exception test declaration
int divide_by_zero_test();
int recurse();
int general_protection_recursion_test();

// keyboard test declaration
void launch_tests();
int test_keyboard_pass();
int test_keyboard_fail();


// paging test declarations
int basic_page_test_fail();
int basic_page_test_pass();
int basic_page_test_fail();
int basic_page_test_fail_1_1();
int basic_page_test_pass_2();
int basic_page_test_fail_2();
int basic_page_test_pass_3();
int basic_page_test_fail_3_3();
int basic_page_test_fail_4();
int page_test_var(); 
int all_page_test_passes();
int rtc_keyboard_init_test();

// initialization test declarations 
int keyboard_init_test();
int rtc_init_test();

// CP2
int terminal_driver_test();
int rtc_cp2_test_all_freq();
int rtc_cp2_invalid_freq();
int read_data_test(uint32_t fd, char* name, int file_size, uint8_t opening_new_file);

#endif /* TESTS_H */
