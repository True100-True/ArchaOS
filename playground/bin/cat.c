#include "lib/unistd.h"
#include "lib/stdio.h"

int main(int argc, char *argv[]) {
    if (argc < 2) {
        print("usage: cat <file>\n");
        return 1;
    }
    int fd = (int)_open(argv[1], _O_RDONLY);
    if (fd < 0) {
        print("cat: cannot open %s\n", argv[1]);
        return 1;
    }
    char buffer[129];
    int64_t count;
    while ((count = _read(fd, buffer, sizeof(buffer) - 1)) > 0) {
        buffer[count] = '\0';
        print("%s", buffer);
    }
    (void)_close(fd);
    return count < 0 ? 1 : 0;
}
