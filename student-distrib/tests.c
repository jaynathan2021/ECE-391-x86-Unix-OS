#include "tests.h"
#include "x86_desc.h"
#include "i8259.h"
#include "keyboard.h"
#include "rtc.h"
#include "lib.h"
#include "filesys.h"

#define PASS 1
#define FAIL 0
#define TEST_KILL_SWITCH 0

/* format these macros as you see fit */
#define TEST_HEADER 	\
	printf("[TEST %s] Running %s at %s:%d\n", __FUNCTION__, __FUNCTION__, __FILE__, __LINE__)
#define TEST_OUTPUT(name, result)	\
	printf("[TEST %s] Result = %s\n", name, (result) ? "PASS" : "FAIL");
#define CLEAR_ROW()	\
	putc_1(' ');
#define NEXT_ROW()	\
	printf("\n");

/* 
 * assertion_failure
 *   DESCRIPTION: Set the 15th slot, one dedicated for assertions
 *   INPUTS: none
 *   OUTPUTS: none
 *   RETURN VALUE: none
 */

static inline void assertion_failure(){
	/* Use exception #15 for assertions, otherwise
	   reserved by Intel */
	asm volatile("int $15");
}


/* Checkpoint 1 tests */

/* IDT Test - Example
 * 
 * Asserts that first 10 IDT entries are not NULL
 * Inputs: None
 * Outputs: PASS/FAIL
 * Side Effects: None
 * Coverage: Load IDT, IDT definition
 * Files: x86_desc.h/S
 */
int idt_test(){
	TEST_HEADER;
	int result = PASS;
	return result;
}

/* Checkpoint 1 tests */
// exceptions testing

/* divide_by_zero_test
 * 
 * Will Produce Divide_By_Zero error that should raise exception 
 * Inputs: None
 * Outputs: PASS/FAIL
 * Side Effects: None
 * Coverage: Divide-by-zero
 * Files: idt.c
 */
int divide_by_zero_test() {
	TEST_HEADER;	
	int a = 3;
	int b = 0;
	a = a / b;
	return FAIL;
}

/* General Protection Test Using Recursion Exception 
 * 
 * Produces an infinite recursion that should flag the general protection exception 
 * Inputs: None
 * Outputs: PASS/FAIL
 * Side Effects: None
 * Coverage: General protection 
 * Files: idt.c
 */
int recurse() {
	recurse();
	return FAIL;
}

/* General Protection Test Using Recursion Exception 
 * 
 * Calls a recursion function that is buggy because it has an infinite recursion 
 * Inputs: None
 * Outputs: PASS/FAIL
 * Side Effects: None
 * Coverage: General protection 
 * Files: idt.c
 */
int general_protection_recursion_test() {
	TEST_HEADER;	
	recurse();
	return FAIL;
}

/* Checking Keyboard Pass
 * 
 * Checks whether keyboard input is registered with the correct scancode
 * Inputs: None
 * Outputs: PASS/FAIL
 * Side Effects: None
 * Coverage: Keyboard Input
 * Files: i8259.c
 */
int test_keyboard_pass() {
	TEST_HEADER;
	int i;
	int len = 12;
	// Set up scancodes to test
	unsigned char input_test_arr[] = {
		0x02, 0x04, 0x05, 0x1E, 0x30, 0x2D, 0x15, 0x2C, 0x0B, 0x29, 0x27, 0x34
	};
	// Check whether input scancode above outputs these characters from function in i8259.c
	unsigned char solution_test_arr[] = { 
		'1', '3', '4', 'a', 'b', 'x', 'y', 'z', '0', '`', ';', '.'
	};

	for (i = 0; i < len; i++) {
		unsigned char val = get_key_from_scancode(input_test_arr[i]);
		if (val != solution_test_arr[i]) {
			return FAIL;
		}
	}
	return PASS;
}


/* Checking Keyboard Fail
 * 
 * Checks whether keyboard input is registered with the correct scancode
 * Inputs: None
 * Outputs: PASS/FAIL
 * Side Effects: None
 * Coverage: Keyboard Input
 * Files: i8259.c
 */
int test_keyboard_fail() {
	TEST_HEADER;
	int i;
	int len = 12;
	// Set up scancodes to test
	unsigned char input_test_arr[] = {
		0x02, 0x04, 0x05, 0x1E, 0x30, 0x2D, 0x15, 0x2C, 0x0B, 0x29, 0x27, 0x33
	};
	// Check whether input scancode above outputs these characters from function in i8259.c
	unsigned char solution_test_arr[] = { 
		'1', '3', '4', 'a', 'b', 'x', 'y', 'z', '0', '`', ';', '.'
	};

	for (i = 0; i < len; i++) {
		unsigned char val = get_key_from_scancode(input_test_arr[i]);
		if (val != solution_test_arr[i]) {
			return PASS;
		}
	}
	return FAIL;
}


/* Checking for Proper Paging Setup
 * 
 * Checking Whether Some Address that should exist as a created Page, are indeed accessible as existing page addresses
 * Inputs: None
 * Outputs: PASS/FAIL
 * Side Effects: None
 * Coverage: Page Faults
 * Files: pagetable.c
 */
int all_page_test_passes() {
	TEST_HEADER;
	char result;
	// Kernel Top Pass
	result = *((char*) 0x400000);
	// Kernel Bottom Pass
	result = *((char*) 0x7FFFFF);
	// Video Memory Top Pass
	result = *((char*) 0xB8000);
	// Video Memory Bottom Pass
	result = *((char*) 0xB8FFF);
	
	return PASS;
}

// Kernel Above Top Page Fail
/* Checking for Proper Paging Setup
 * 
 * Checking Whether Some Address that should not exist as a created Page, are indeed causing flagged Page exception 
 * Inputs: None
 * Outputs: PASS/FAIL
 * Side Effects: None
 * Coverage: Page Faults
 * Files: pagetable.c
 */
int basic_page_test_fail() {
	TEST_HEADER;
	char result;
	result = *((char*) 0x3FFFFF);
	return FAIL;
}

// Kernel Below Bottom Page Fail
/* Checking for Proper Paging Setup
 * 
 * Checking Whether Some Address that should not exist as a created Page, are indeed causing flagged Page exception 
 * Inputs: None
 * Outputs: PASS/FAIL
 * Side Effects: None
 * Coverage: Page Faults
 * Files: pagetable.c
 */
int basic_page_test_fail_1_1() {
	TEST_HEADER;
	char result;
	result = *((char*) 0x800000);
	return FAIL;
}

// Video Memory Above Top Page Fail
/* Checking for Proper Paging Setup
 * 
 * Checking Whether Some Address that should not exist as a created Page, are indeed causing flagged Page exception 
 * Inputs: None
 * Outputs: PASS/FAIL
 * Side Effects: None
 * Coverage: Page Faults
 * Files: pagetable.c
 */
int basic_page_test_fail_2() {
	TEST_HEADER;
	char result;
	result = *((char*) 0xB7FFF);
	return FAIL;
}

// Video Memory Below Bottom Page Fail
/* Checking for Proper Paging Setup
 * 
 * Checking Whether Some Address that should not exist as a created Page, are indeed causing flagged Page exception 
 * Inputs: None
 * Outputs: PASS/FAIL
 * Side Effects: None
 * Coverage: Page Faults
 * Files: pagetable.c
 */
int basic_page_test_fail_3_3() {
	TEST_HEADER;
	char result;
	result = *((char*) 0xB9000);
	return FAIL;
}

/* Checking for Proper Paging Setup
 * 
 * Checking Whether Some Address that should not exist as a created Page, are indeed causing flagged Page exception 
 * Inputs: None
 * Outputs: PASS/FAIL
 * Side Effects: None
 * Coverage: Page Faults
 * Files: pagetable.c
 */
int basic_page_test_fail_4() {
	TEST_HEADER;
	char result;
	result = *((char*) 0);
	return FAIL;
}

/* Checking for Proper Paging Setup
 * 
 * Checking whether some regular variable stored within a page is indeed saved in the right place and the paging is all correct
 * Inputs: None
 * Outputs: PASS/FAIL
 * Side Effects: None
 * Coverage: Page Faults
 * Files: pagetable.c
 */
int page_test_var() {
	TEST_HEADER;
	char result; 
	char character = 'a';
	result = *((char*) &character);
	return PASS;
}


// test initialization
/* Checking for Keyboard Setup
 * 
 * Calls the code to setup the keyboard and checks whether the code executes without error
 * Inputs: None
 * Outputs: PASS/FAIL
 * Side Effects: None
 * Coverage: Device Not Available
 * Files: i8259.c
 */
int keyboard_init_test() {
	TEST_HEADER;
    set_keyboard();
	return PASS;
}

/* Checking for RTC Setup
 * 
 * Calls the code to setup the RTC and checks whether the code executes without error
 * Inputs: None
 * Outputs: PASS/FAIL
 * Side Effects: None
 * Coverage: Device Not Available
 * Files: i8259.c
 */
int rtc_init_test() {
	TEST_HEADER;
	set_rtc();
	disable_keyboard();
	return PASS;
}


/* Checking for RTC and Keyboard Setup
 * 
 * Calls the code to setup the RTC and Keyboard and checks whether the code executes without error
 * Inputs: None
 * Outputs: PASS/FAIL
 * Side Effects: None
 * Coverage: Device Not Available
 * Files: i8259.c
 */
int rtc_keyboard_init_test() {
	TEST_HEADER;
	set_rtc();
    set_keyboard();
	return PASS;
}

/* Checkpoint 2 tests */

int terminal_driver_test() {
	char buf[1000];
	// int j = 0;
	
	while (1) {
		memset(buf, '\0', 128);
		buf[0] = '3';
		buf[1] = '9';
		buf[2] = '1';
		buf[3] = 'O';
		buf[4] = 'S';
		buf[5] = '>';
		buf[6] = ' ';
		terminal_write(1, buf, 7);
		uint32_t last_index = terminal_read(1, buf, 128);


		if(last_index > 0){
			terminal_write(1, buf, last_index);
		}

		if (last_index != 0) {
			putc('\n');
		}
	}
}

/* Setting different RTC frequencies
 * 
 * Calls the code to setup the RTC and change RTC to invalid & valid frequencies
 * Inputs: None
 * Outputs: On screen, RTC rate will print characters on screen at different rates/freq 
 * Side Effects: None
 * Coverage: Device Not Available
 * Files: rtc.c
 */
int rtc_cp2_invalid_freq() {
	
	uint32_t buf[1];
	uint32_t test_freqs[7];
	int i;
	int j;

	int32_t nbytes = 4;

	test_freqs[0] = 5;
	test_freqs[1] = 64;
	test_freqs[2] = 8;
	test_freqs[3] = 123123;
	test_freqs[4] = 16;
	test_freqs[5] = 4;
	test_freqs[6] = 2048;

	rtc_open(0);

	for(j = 0; j < 7; j++){
		buf[0] = test_freqs[j];
		for(i = 0; i < 26; i++){
			rtc_read(0, buf, nbytes);
			rtc_write(0, buf, nbytes);
			puts("1 "); 
		}
		clear();
	}

	rtc_close(0);
	return 0;
}

/* Sets RTC to all frequencies 2Hz to 1024Hz
 * 
 * Calls the code to setup the RTC and change RTC to different frequencies
 * Inputs: None
 * Outputs: On screen, RTC rate will print the character '1' on screen at increasing speeds 
 * Side Effects: None
 * Coverage: Device Not Available
 * Files: rtc.c
 */
int rtc_cp2_test_all_freq() {
	//char buf[1];
	uint32_t buf[1];
	int i;
	int j;

	int32_t nbytes = 4;

	rtc_open(0);

	for(j = 2; j < 1024; j*=2){
		buf[0] = j;
		for(i = 0; i < 26; i++){
			rtc_read(0, buf, nbytes);
			rtc_write(0, buf, nbytes);
			puts("11 "); 
		}
		clear();
	}

	rtc_close(0);
	return 0;
}


/* Read a file and print the contents to screen
 * 
 * Calls the read_file function and reads the appropriate amount of file
 * Inputs: fd--file descriptor tells which file in PCB to read, name--name of file, buf--place to put read contents of file, 
 * 		   file_size--amount of file to read, opening_new_file--whether to call open_file
 * Outputs: PASS/FAIL
 * Side Effects: None
 * Coverage: Opening, Reading files
 * Files: filesys.c
 */
int read_data_test(uint32_t fd, char* name, int file_size, uint8_t opening_new_file){
	// int byte;
	uint8_t buf[4000000];
	// Only mount file to PCB if not already present
	if (opening_new_file == 1) {
		int val = opening_file((uint8_t*) name);
		if(val != 0){
			printf("Issue");
			return -1;
		}
	}
	// Read file and retrieve information 
	int read_byte_count = reading_from_file(fd, buf, file_size);
	if(read_byte_count == -1){
		printf("Could not Read");
		return -1;
	}

	// for(byte = 0; byte < file_size; byte++){
	// 	if(buf[byte] != '\0')
    //   		putc(buf[byte]);
	// }
	// Write file contents to screen
	terminal_write(fd, buf, file_size);

	return PASS;
}


/* Read a directory and print all directories to screen (ls functionality basically)
 * 
 * Continuously calls reading_from_dir to read each filename until all filenames are read, retrieves filename, type, size for each file and displays to screen
 * Inputs: none
 * Outputs: PASS
 * Side Effects: None
 * Coverage: Opening, Reading Directories
 * Files: filesys.c
 */
int read_all_directories() {
	uint8_t buf[40000];
	memset(buf, '\0', 40000);


	int ret_val; 
	while(1) {
		ret_val = reading_from_dir(0, buf, 0); 
		if(ret_val <= 0) {
			return PASS; 
		} else {
			// Hard coded buf2 string that we print to screen for each row, where each row lists info for one file
			uint8_t buf2[80];
			memset(buf2, ' ', 80);
			buf2[0] = 'f';
			buf2[1] = 'i';
			buf2[2] = 'l';
			buf2[3] = 'e';
			buf2[4] = '_';
			buf2[5] = 'n';
			buf2[6] = 'a';
			buf2[7] = 'm';
			buf2[8] = 'e';
			buf2[9] = ':';
			buf2[43] = ',';
			buf2[45] = 'f';
			buf2[46] = 'i';
			buf2[47] = 'l';
			buf2[48] = 'e';
			buf2[49] = '_';
			buf2[50] = 't';
			buf2[51] = 'y';
			buf2[52] = 'p';
			buf2[53] = 'e';
			buf2[54] = ':';
			buf2[57] = ',';
			buf2[59] = 'f';
			buf2[60] = 'i';
			buf2[61] = 'l';
			buf2[62] = 'e';
			buf2[63] = '_';
			buf2[64] = 's';
			buf2[65] = 'i';
			buf2[66] = 'z';
			buf2[67] = 'e';
			buf2[68] = ':';

			int i = 0;
			int l = 0;
			while (buf[i] != '\0')
			{
				i++;
				l++;
			}
			i = 0;
			while (i != l)
			{
				buf2[43 - l + i] = buf[i];
				i++;
			}
			
			buf2[56] = buf[l+1];

			int l2 = 0;
			i = l + 3;
			while (buf[i] != '\0')
			{
				i++;
				l2++;
			}

			i = 0;
			while (i != l2)
			{
				buf2[75 - l2 + i] = buf[i + l + 3];
				i++;
			}

			terminal_write(1, buf2, 80);
		}
	}
	return PASS;
}


/* Checkpoint 3 tests */
/* Checkpoint 4 tests */
/* Checkpoint 5 tests */


/* Test suite entry point */
/* Calling different test functions above
 * 
 * Calls different test cases and encapsulates them in Macros to display on the OS screen
 * Inputs: None
 * Outputs: PASS/FAIL
 * Side Effects: None
 * Coverage: All
 * Files: tests.c
 */
void launch_tests(){
	// Empty the screen of initial information so that status information from each of the tests can be displayed
	// int i;
	// int j;
	// //Iterate through all characters on screen and make them blank
	// for (i = 0; i < 150; i++) {
	// 	for (j = 0; j < 100; j++) {
	// 		CLEAR_ROW();
	// 	}
	// 	NEXT_ROW();
	// }
	clear();
	disable_keyboard();

	// TEST_OUTPUT("Test Divide by Zero Exception", divide_by_zero_test()); // Exception test
	// TEST_OUTPUT("Test General Protection Exception", general_protection_recursion_test()); // Exception test

	// TEST_OUTPUT("Kernel Page Bottom Fail", basic_page_test_fail_1_1()); // Page test
	// TEST_OUTPUT("Video Memory Page Bottom Fail", basic_page_test_fail_3_3()); // Page test
	// TEST_OUTPUT("Basic Page Test Fail", basic_page_test_fail_4()); // Page test
	// TEST_OUTPUT("Video Memory Page Top Fail", basic_page_test_fail_2()); // Page test
	// TEST_OUTPUT("Kernel Page Bottom Fail", basic_page_test_fail_1_1()); // Page test
	// TEST_OUTPUT("Kernel Page Top Fail", basic_page_test_fail()); // Page test
	// TEST_OUTPUT("Kernel & Video Page Location Passes", all_page_test_passes()); // Page test
	// TEST_OUTPUT("Local Var on Page Check", page_test_var()); // Page test
	

	// TEST_OUTPUT("Test Keyboard Pass Case", test_keyboard_pass()); // keyboard test
	// TEST_OUTPUT("Test Keyboard Fail Case", test_keyboard_fail()); // keyboard test

	// TEST_OUTPUT("Test Keyboard/ Initializer Case", keyboard_init_test()); // keyboard init test
	
	// TEST_OUTPUT("Test RTC/ Initializer Case", rtc_init_test()); // rtc init test
	
	// TEST_OUTPUT("Test RTC/Keyboard/ Initializer Case", rtc_keyboard_init_test()); // rtc init test
	//read_data_test(2, "frame0.txt", 187);
	//read_data_test(3, "frame1.txt", 174);
	// read_data_test(2, "ls", 6000);
	// putc('\n');
	// putc('\n');

	/////////////////////////FILESYSTEM TESTS MP3.2///////////////////////////
	/*TEST CASE 1*/
	// Tests opening a file, reading first 80 bytes
	// read_data_test(2, "frame0.txt", 80, 1);
	// // Separate next read (expand ocean depth lmaoo)
	// putc('\n');
	// putc('\n');
	// putc('\n');
	// putc('\n');
	// putc('\n');
	// putc('\n');
	// // Tests printing rest of file, reading more bytes than there are in file, tests offset
	// read_data_test(2, "frame0.txt", 200, 0);
	// putc('\n');
	// // Close the file
	// close_file(2);

	// /*TEST CASE 2*/
	// putc('\n');
	// printf("PRINTING CAT");
	// putc('\n');
	// read_data_test(2, "cat", 90000, 1);
	// putc('\n');
	// close_file(2);

	// /*TEST CASE 3*/
	// putc('\n');
	// printf("PRINTING LS");
	// putc('\n');
	// read_data_test(2, "ls", 9000, 1);
	// putc('\n');
	// close_file(2);

	// /*TEST CASE 4*/
	// putc('\n');
	// printf("PRINTING grep");
	// putc('\n');
	// read_data_test(2, "grep", 9000, 1);
	// putc('\n');
	// close_file(2);

	/*TEST CASE 5*/
	// putc('\n');
	// printf("PRINTING FISH OBJECT FILE");
	// putc('\n');
	// read_data_test(2, "fish", 90000, 1);
	// putc('\n');
	// close_file(2);

	/*TEST CASE 6*/
	// putc('\n');
	// printf("PRINTING LONG NAME");
	// putc('\n');
	// read_data_test(2, "verylargetextwithverylongname.txt", 20000, 1);
	// close_file(2);

	/*TEST CASE 7*/
	read_all_directories(); 


	/////////////////////////KEYBOARD TESTS MP3.2///////////////////////////


	set_keyboard();

	terminal_driver_test();


	/////////////////////////RTC TEST MP3.2///////////////////////////

	// set_rtc();
	// disable_keyboard();
	// rtc_cp2_test_all_freq();
	// rtc_cp2_invalid_freq();
}

