#include "lib/stdio.h"
#include "lib/unistd.h"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print("echo <text> <file: stdout>");
        return 1;
    }

    char *text = argc >= 2 ? argv[1] : "";
    char *file = argc >= 3 ? argv[2] : NULL;

    if (file == NULL)
        return _write(1, text, strlen(text));
    int fd = _open(file, _O_APPEND | _O_WRONLY);
    if (fd < 0) {
        print("Failed %s (%d)", file, fd);
        return fd;
    }
    return _write(fd, text, strlen(text));
}