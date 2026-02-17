#if !defined(__x86_64__) && !defined(__aarch64__)
#error "This software is POSIX 64-bit only."
#endif

#include <stdio.h>


// #define BLOCKMERGE_IMPLEMENTATION
#include "blockmerge.h"

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(
            stderr, 
            "[ERROR]: No mesh file provided. "
            "USAGE:\n\n\tblockmerge <meshfile>\n");
        return 1;
    }
    const char* mesh_file_name = argv[1];


    Mesh mesh;
    Block *block = read_block(mesh_file_name);

    return 0;
}
