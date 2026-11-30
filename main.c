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

    // load the building
    struct Building building;

    int result = building_load(&building, argv[1]);

    if (result != C_OK) {
        printf("Failed to load building: %s\n", c_strerror(result));
        return 1;
    }

    //print the building
    building_print(&building);

    //clean up allocated memory
    building_cleanup(&building);
    // print 
    // TODO: load the building, then the crew, then place the ghost.
    // TODO: run the drill: sequential, or threaded with --threaded.
    // TODO: print the results.
    // TODO: clean up the building.
    return 0;
}
