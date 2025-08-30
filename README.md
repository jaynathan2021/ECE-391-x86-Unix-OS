This project implements a minimal protected-mode unix operating system capable of executing user-level programs via a custom-built filesystem. It includes tools for filesystem image generation, ELF-to-custom binary conversion, and a minimal C library to enable system call interfacing for user applications. The system is designed to support program loading, basic utilities, and custom graphical demos.

Key Components:
createfs – A tool that builds a filesystem image from a flat source directory containing programs and data files.

elfconvert – Converts standard 32-bit Linux ELF executables into the custom executable format required by this OS.

fish/ – Source code for a fish animation program, which can be built to run natively on the custom OS or as an emulated Linux program.

fsdir/ – A sample filesystem directory with basic utilities (cat, fish, grep, hello, ls, shell) and support files for the fish animation.

student-distrib/ – A skeleton implementation of the operating system. It currently boots into protected mode and prints system parameters. Students extend it to support system calls, process management, and other OS features.

syscalls/ – A small C library providing user-level wrappers for system calls and basic string/utility functions, similar to parts of libc.

Course Description: https://ece.illinois.edu/academics/courses/ece391