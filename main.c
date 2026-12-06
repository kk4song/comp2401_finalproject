#include <stdio.h>

#include "defs.h"

#include <stdlib.h>

/* A starting point: change this file however you like. */
int main(int argc, char* argv[])
{
    struct Config config;
    if (tools_parse_args(argc, argv, &config) != C_OK) return 1;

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

    // create a place the ghost
    struct Ghost ghost;

    result = ghost_place(&building, &ghost);

    if (result != C_OK) {
        printf("Failed to place ghost: %s\n", c_strerror(result));
        building_cleanup(&building);
        return 1;
    }

    // display ghost information
    int room_index = ghost.current_room - building.rooms;

    printf("\nGhost: %s\n", ghost_to_string(ghost.type));
    printf("Starting room: %s (index %d)\n",
           ghost.current_room->name, room_index);
    printf("Turns remaining: %d\n", ghost.turns_remaining);
    printf("Room has ghost: %s\n",
           ghost.current_room->has_ghost ? "yes" : "no");


           // Test ghost haunting
result = ghost_haunt(&building, &ghost);

if (result != C_OK) {
    printf("Failed to haunt: %s\n", c_strerror(result));
    recorder_close(&ghost.rec);
    building_cleanup(&building);
    return 1;
}

printf("Room evidence: %u\n",
       ghost.current_room->evidence);
    
// Test ghost movement
struct Room* old_room = ghost.current_room;

printf("\n--- Testing Ghost Movement ---\n");
printf("Room before moving: %s\n", old_room->name);

result = ghost_move(&building, &ghost);

if (result == C_OK) {
    printf("Room after moving: %s\n", ghost.current_room->name);
    printf("Old room has ghost: %s\n",
           old_room->has_ghost ? "yes" : "no");
    printf("New room has ghost: %s\n",
           ghost.current_room->has_ghost ? "yes" : "no");
} else {
    printf("Ghost movement failed: %s\n", c_strerror(result));
}

    // close the recording
    recorder_close(&ghost.rec);

    // clean up alocated memory
    building_cleanup(&building);

    
    return 0;

    //clean up allocated memory
    // TODO: load the building, then the crew, then place the ghost.
    // TODO: run the drill: sequential, or threaded with --threaded.
    // TODO: print the results.
    // TODO: clean up the building.

}
