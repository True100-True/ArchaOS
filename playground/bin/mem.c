#include "lib/malloc.h"
#include "lib/stdio.h"

int main(int argc, char* argv[]) {
    print("Total heap: %d \n", HEAP_SIZE);
    print("Used  heap: %d \n", heap_used());
    print("%d% \n", (int)(heap_used()/HEAP_SIZE*100));
}