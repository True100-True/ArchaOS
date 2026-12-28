#include "lib/stdio.h"
#include "lib/unistd.h"
#include "lib/malloc.h"

static void strip_newline(char *s) {
    int i = 0;
    while (s[i] != '\0')
        i++;
    while (i > 0 && (s[i - 1] == '\n' || s[i - 1] == '\r'))
        s[--i] = '\0';
}

int main(void) {
    heap_init();
    char* name = malloc(40);
    char* arch = malloc(40);
    
    char* version_kernel = malloc(40);
    char* version_user = malloc(40);

    if (!name || !arch || !version_kernel || !version_user) {
        print("fastfetch: out of memory\n");
        return 1;
    }

    read_file("/sys/kernel/name", name, 40);
    read_file("/sys/kernel/arch", arch, 40);
    read_file("/sys/kernel/version", version_kernel, 40);
    read_file("/sys/kernel/playground", version_user, 40);

    strip_newline(name);
    strip_newline(arch);
    strip_newline(version_kernel);
    strip_newline(version_user);

    print("\n");
    print("         /\\          root@archaos\n");
    print("        /  \\         ============\n");
    print("       / /\\ \\        OS: %s %s\n", name, arch);
    print("      / /  \\ \\       Kernel: %s and %s\n", version_kernel, version_user);
    print("     / /____\\ \\      Shell: \n");
    print("    / ________ \\     Display: \n");
    print("   / /        \\ \\    Heap: %dkb\n", HEAP_SIZE);
    print("  / /          \\ \\\n");
    print(" /_/            \\_\\\n");
    print("\n");
    return 0;
}
