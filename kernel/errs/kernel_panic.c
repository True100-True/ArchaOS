#include "pnc.h"

void panic_screen() {
    //framebuffer_pb->address[];
    fill_rect(framebuffer_pb->width/2+100, framebuffer_pb->height/2+50, framebuffer_pb->width/2-100, framebuffer_pb->height/2-50, 0xFFFF8C15);
}

// The panic function that uses the screen
void kernel_panic(const char* msg, int error_code) {
    serial_print("Paniced: \n\t");
    serial_print(msg);

    uint64_t cr2;
    asm volatile("mov %%cr2, %0" : "=r"(cr2));
    serial_print("\nCR2: ");
    serial_print_dec(cr2);
    serial_print(" | 0x");
    serial_print_hex(cr2);
    serial_print("\nErr code: ");
    serial_print_dec(error_code);
    serial_print(" | 0x");
    serial_print_hex(error_code);
    
    panic_screen();
    asm volatile("cli");
    while (1) {
        asm volatile("hlt");
    }
}