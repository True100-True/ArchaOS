/*
typedef struct {
    uint64_t magic;
    void (*entry)(BootInfo*);
} KernelHeader;

__attribute__((section(".header")))
KernelHeader header = {
    0xCAFEBABE,
    kernel_main
};
*/
#include "../common/version.h"
#include "../common/fromboot.h"
#include "graphics/graphics.h"
#include "config.h"
#include "kcode/arch.h"
#include "errs/pnc.h"
#include "lib/stdio.h"

#include "kernel_apps/demo.h"

#include "lib/time.h" // Experimental
#include "fs/fs.h"
#include "device/ps2.h"
#include "device/tty.h"
#include "IPC/stream.h"
#include "user/syscall_set.h"
#include "user/exec.h"

/*
typedef struct {
    uint64_t magic;

    uint64_t framebuffer_base;
    uint64_t framebuffer_size;

    uint32_t width;
    uint32_t height;
    uint32_t pixels_per_scanline;

    uint64_t memory_map;
    uint64_t memory_map_size;
    uint64_t memory_descriptor_size;

    uint64_t kernel_physical_address;
    uint64_t kernel_physical_address_start;
    uint64_t kernel_physical_address_end;

    uint64_t kernel_virtual_address;
    
    uint64_t kernel_size;
} BootInfo;
*/

void kernel_main(BootInfo *boot) {
    /*
    serial_putchar('K');
    serial_putchar('R');
    serial_putchar('N');
    serial_putchar('L');
    */

    //while (1)
    //    asm("hlt");

    const char *kernel_version = ARCHAOS_KERNEL_VERSION; 

    serial_init();

    serial_print("\n\nKernel booted...\n\n");
    serial_print("Version ");
    serial_print(kernel_version);
    serial_print("\n");
    serial_print("[+] Checking post-boot information\n");
    serial_print("boot ptr: ");
    serial_print_hex((uint64_t)boot);
    if (boot == 0) {
        serial_print("\t[!] Post-boot information table -- missing magic...\n");
        return; // I want to return to bootloader but bootloaders are retarted when somethin like this happens
    }
    serial_print("magic: ");
    serial_print_hex(boot->magic);
    if (boot->magic != BOOTINFOMAGIC) {
        serial_print("\t[!] Post-boot information table -- missing magic...\n");
        return;
    }
    if (boot->framebuffer_base == 0) {
        serial_print("\t[!] Frame buffer base addr is missing...\n");
        return;
    }
    if (boot->width == 0 || boot->height == 0) {
        serial_print("\t[!] Sizes (of frame buffer) are missing...\n");
        return;
    }
    if (boot->framebuffer_pixel_format > 1) {
        serial_print("\t[!] Unsupported frame buffer pixel format...\n");
        return;
    }
    if (boot->initramfs_address == 0 || boot->initramfs_size == 0) {
        serial_print("\t[!] Initramfs is not valid.\n");
        return;
    }

    // MOVE THIS TO GRAPHICS.h !!!!!!!!!!

    serial_print("Switching to graphical output..\n");
    framebuffer_t framebuffer_fb = {0};
    framebuffer_fb.address = (uint32_t *)boot->framebuffer_base;
    framebuffer_fb.height = boot->height;
    framebuffer_fb.width = boot->width;
    framebuffer_fb.pitch = boot->pixels_per_scanline;

    serial_print("Resolution:\nWidth: ");
    serial_print_dec(framebuffer_fb.width);
    serial_print("\nHeight: ");
    serial_print_dec(framebuffer_fb.height);
    serial_print("\nPitch: ");
    serial_print_dec(framebuffer_fb.pitch);
    serial_print("\n");

    // MUST be in this anarchy, First graphics, then print
    init_graphics(&framebuffer_fb);
    print_init();
    serial_print("Loaded framebuffer\n");

    // TILL THIS !!!!!!!!!!

    print("ArchaOS %s \n", kernel_version);
    print("\n");

    // Arch depented code following !!!'
    // Both of these are located in "kcode/arch.h" that chooses arch and picks the right folder
    init_primitivs();  // The CPU requires bootstraping (requires memory) (copy of init_cpu but modified to fit bootstrap)
    asm("cli");
    init_memory(boot); // Similar to above, but PMM, VMM, HMM, etc. (because of cr3 and MMU)
    asm("sti");
    init_cpu();        // The stuff like GDT, IDT, TSS, etc so CPU
    //print("Skipping init_memory...");

    kmalloc_init();

    init_fs(boot);

    if (tty_init() != 0 || stream_init_std("/dev/tty0") != 0)
        print("Could not set up /dev/tty0\n");

    if (ps2_global_input_init() != 0)
        print("Could not register /dev/global_input\n");
    

    print("\n\n");

    print("Total memory: %n MB\n", total_memory / (1024*1024));
    print("Total usable memory: %n MB\n\n", total_usable_memory / (1024*1024));

    print("Kernel physical addr: %lx \n", boot->kernel_physical_address);
    print("Kernel virtual  addr: %lx \n", boot->kernel_virtual_address);
    print("Kernel kernel_main  : %lx \n\n", (uint64_t)kernel_main);

    print("Framebuffer info\n");
    print("\taddress: %lx \n", (uint64_t)framebuffer_pb->address);
    print("\twidth:   %lx \n", (uint64_t)framebuffer_pb->width);
    print("\theight:  %lx \n", (uint64_t)framebuffer_pb->height);
    print("\tpitch:   %lx \n\n", (uint64_t)framebuffer_pb->pitch);
    start_clock();
    
    print("Testing time: \n");
    while (get_ticks() != 200) {
        print("Ticks: %u \r", get_ticks());
    }

    // Doesnt work btw
    //kernel_sleep_ms(1000); // Sleep for second...

    // Initialize from ramdisk binit (bin init) basic drivers
    // Now, we can printout and list files and dirs

    struct file* list = NULL;
    enum FS_RETURN a = list_files("/", &list); // fs.h ( refer to: kernel/fs/fs.h)
    if (!(a & FS_SUCCESS)) {
        print("Failed to list in directory...\n");
    } else {
        print("List of files in root (/): \n");
        for (struct file* tfiles = list; tfiles != NULL; tfiles = tfiles->next) {
            //print("\tItem: name=%s, id=%s, flags=%u \n", tfiles->name, tfiles->id, tfiles->flags);
            if (tfiles->flags == FS_IS_DIRECTORY) {
                print("\tFolder: %s \n", tfiles->name);
            } else {
                print("\tFile: %s \n", tfiles->name);
            }
        }
    }

    list = NULL;
    a = list_files("/adam", &list); // fs.h ( refer to: kernel/fs/fs.h)
    if (!(a & FS_SUCCESS)) {
        print("Failed to list in directory...\n");
    } else {
        print("Listing (/adam) : \n");
        for (struct file* tfiles = list; tfiles != NULL; tfiles = tfiles->next) {
            //print("\tItem: name=%s, id=%s, flags=%u \n", tfiles->name, tfiles->id, tfiles->flags);
            if (tfiles->flags == FS_IS_DIRECTORY) {
                print("\tFolder: %s \n", tfiles->name);
            } else {
                print("\tFile: %s \n", tfiles->name);
            }
        }
    }

    // Now that we have primitive drivers
    // We are required to make them accessible for usermode
    // By initializing simple syscall ABI
    syscall_set(); // NOT posix but more or less like a special one :)
    // Now the userspace program has access to those driver

    cursor_x = 0;
    cursor_y = 0;
    fill_rect(1,1, framebuffer_pb->width,framebuffer_pb->height, STDIO_BACKGROUND);
    
    /*print("Starting Shell...\n");
    if (!launch_user_elf("/binit/shell.elf"))
        print("Could not load /binit/shell.elf\n");
    */

    // TODO: Pass init
    print("Starting init...\n");
    static struct exec_args boot_args;
    if (launch_user_elf("/adam/adam.elf", &boot_args) == -1)
        print("Could not load /adam/adam.elf\n");
    
    
    /*
    // Demo disabled due to development stuff
    // Demo !!! -- A show off until I can make all of it
    // Clear
    print("Oops! Something went wrong!\n\tAn error occured and we don't know why!");
    print("Starting demo...\n");
    // buffer (framebuffer_t) source x,y destionation x,y color
    //fill_rect(1,1, framebuffer_pb->width,framebuffer_pb->height, 0x00102030);
    start_demo_show(boot->framebuffer_size);
    
    */

    while (1)
        asm("hlt");
}
