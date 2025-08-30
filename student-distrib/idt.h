#ifndef _IDT_
#define _IDT_
#include "assembly_linkages.h"

void _idt();
void Divide_By_Zero();
void Reserved();
void NMI_Interrupt();
void Breakpoint();
void BOUND_Range_Exceeded();
void Invalid_Opcode();
void Device_Not_Availible();
void Double_Fault();
void Coprocessor_Segment_Overrun();
void Invalid_TSS();
void Segment_Not_Present();
void Stack_Segment_Fault();
void General_Protection();
void Page_Fault();
void Intel_Reseved();
void FPU_Floating_Point_Error();
void Alignment_Error();
void Machine_Error();
void SIMD_Floating_Point_Error();
void Overflow();
// void keyboard_temp();
#endif
