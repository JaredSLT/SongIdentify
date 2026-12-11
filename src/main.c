#include "songid.h"

#include <stdio.h>

int main(int argc, char **argv)
{
    (void)argv;
    if (argc < 2) {
        fprintf(stderr, "usage: songidentify <audio>\n");
        return 2;
    }
    return 0;
}
