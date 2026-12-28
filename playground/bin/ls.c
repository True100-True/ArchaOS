#include "lib/unistd.h"
#include "lib/stdio.h"

#define LS_MAX 64


int main(int argc, char *argv[]) {
    const char *path = argc >= 2 ? argv[1] : "/";

    static dirent entries[LS_MAX];
    int64_t count = _list_files(path, entries, LS_MAX);

    if (count < 0) {
        print("ls: cannot list %s\n", path);
        return 1;
    }

    for (int64_t i = 0; i < count; ++i) {
        print("%s%s ", entries[i].name,
              (entries[i].flags & FS_DIRENT_DIRECTORY) ? "/" : "");
    }
    print("\n");
    return 0;
}