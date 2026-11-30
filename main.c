#include <stdio.h>

#include "defs.h"

#include <stdlib.h>

/* A starting point: change this file however you like. */
int main(int argc, char* argv[])
{
    struct Config config;
    if (tools_parse_args(argc, argv, &config) != C_OK) return 1;

    /*NOTE TO SELF: temporarily replace w size check code!!*/
    //printf("Header size: %zu\n", sizeof(struct BuildingHeader));

    struct Building building;

    int result = building_load(&building, argv[1]);

    printf("building_load returned: %d\n", result);


    printf("Room record size: %zu\n", sizeof(struct RoomRecord));
    // TODO: load the building, then the crew, then place the ghost.
    // TODO: run the drill: sequential, or threaded with --threaded.
    // TODO: print the results.
    // TODO: clean up the building.
    return 0;
}
