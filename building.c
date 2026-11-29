#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "defs.h"

int building_load(struct Building* building, const char* path)
{
    // check that the args are valid
    if (building == NULL || path == NULL) {
        return C_ERR_BAD_ARG;
    }

    // open the building file in binary read mode
    FILE* file = fopen(path, "rb");

    // return an error if the file cannot be opened
    if (file == NULL) {
        return C_ERR_IO;
    }

    // read the header from the file
    struct BuildingHeader header;

    if (fread(&header, sizeof(struct BuildingHeader), 1, file) != 1) {
        fclose(file);
        return C_ERR_BAD_INPUT;
    }

    // check the magin bytes to make sure this is a valid fuilding file
    if (memcmp(header.magic, "BLDG", 4) != 0) {
        fclose(file);
        return C_ERR_BAD_INPUT;
    }

    // check building has a valid num of rooms
    if (header.room_count == 0 || header.room_count > BLDG_MAX_ROOMS) {
        fclose(file);
        return C_ERR_BAD_INPUT;
    }

    // check that the entry room index exists
    if (header.entry_room >= header.room_count) {
        fclose(file);
        return C_ERR_BAD_INPUT;
    }

    // allocate memory for all rooms
    building -> rooms = malloc(header.room_count * sizeof(struct Room));

    if (building -> rooms == NULL) {
        fclose(file);
        return C_ERR_ALLOC;
    }

    // initialize all room fields to zero
    memset(building -> rooms, 0,
            header.room_count * sizeof(struct Room));

    // store number of rooms
    building -> room_count = header.room_count;

    // store entrance room
    building -> entry_room = &building -> rooms[header.entry_room];

    // store the device counts
    memcpy(building -> devices, header.devices, sizeof(building -> devices));

    fclose(file);

    return C_OK;
}