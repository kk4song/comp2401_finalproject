/* building.c: Loads, initializes, prints, and cleans up building data and shared resources. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "defs.h"

/**
 * Loads a building and its room connections from a binary file.
 * @param building Building structure to initialize.
 * @param path Path to the .bldg file.
 * @return C_OK on success, or an error code on failure.
 */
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

    // initialize one counting semaphore for each device type.
    for (int i = 0; i < EVIDENCE_TYPE_COUNT; i++) {
        if (sem_init(&building->device_sems[i], 0,
                    building->devices[i]) != 0) {

            // destroy any semaphores already initialized.
            for (int j = 0; j < i; j++) {
                sem_destroy(&building->device_sems[j]);
            }

            free(building->rooms);
            building->rooms = NULL;
            building->room_count = 0;
            building->entry_room = NULL;

            fclose(file);
            return C_ERR_IO;
        }
    }

    // start with an empty case board
    building -> case_board = EV_NONE;

    // initialize the shared case-board mutex
    if (pthread_mutex_init(&building -> board_lock, NULL) != 0) {
        for (int i = 0; i < EVIDENCE_TYPE_COUNT; i++) {
            sem_destroy(&building->device_sems[i]);
        }

        free(building -> rooms);
        building -> rooms = NULL;
        building -> room_count = 0;
        building -> entry_room = NULL;
        fclose(file);
        return C_ERR_IO;
    }

    // temporarily store connection bitmasks
    uint32_t connection_masks[BLDG_MAX_ROOMS] = {0};


    // initialize one mutex for each room
    for (int i = 0; i < building -> room_count; i++) {
        if (pthread_mutex_init(&building -> rooms[i].lock, NULL) != 0) {

            // destroy any mutexes that were already initialized
            for (int j = 0; j < i; j++) {
                pthread_mutex_destroy(&building -> rooms[j].lock);
            }

            // destroy all device semaphores
            for (int j = 0; j < EVIDENCE_TYPE_COUNT; j++) {
                sem_destroy(&building->device_sems[j]);
            }

            // destroy the case-board mutex
            pthread_mutex_destroy(&building -> board_lock);

            free(building -> rooms);
            building -> rooms = NULL;
            building -> room_count = 0;
            building -> entry_room = NULL;

            fclose(file);
            return C_ERR_IO;
        }
    }

    // read each room record from the file
    for (int i = 0; i < building -> room_count; i++) {
        struct RoomRecord record;

        // read one room record
        if (fread(&record, sizeof(struct RoomRecord), 1, file) != 1) {

            // destroy all initialized room mutexes
            for (int j = 0; j < building->room_count; j++) {
                pthread_mutex_destroy(&building->rooms[j].lock);
            }

            // destroy all device semaphores
            for (int j = 0; j < EVIDENCE_TYPE_COUNT; j++) {
                sem_destroy(&building->device_sems[j]);
            }

            
            // destroy the case-board mutex
            pthread_mutex_destroy(&building->board_lock);

            free(building->rooms);
            building->rooms = NULL;
            building->room_count = 0;
            building->entry_room = NULL;

            fclose(file);
            return C_ERR_BAD_INPUT;
        }

        // copy the room name
        memcpy(building -> rooms[i].name, record.name, 24);

        // make sure the name is null-terminated
        building -> rooms[i].name[24] = '\0';

        // save room's connection bitmask
        connection_masks[i] = record.connections;
    }

    // connect rooms using their connection bitmasks
    for (int i = 0; i < building -> room_count; i++) {
        for (int j = 0; j < building -> room_count; j++) {

            // check whether room i connects to room j
            if (connection_masks[i] & (1U << j)) {

                // store a pointer to room j
                int index = building -> rooms[i].connection_count;

                building -> rooms[i].connections[index] = &building -> rooms[j];

                building -> rooms[i].connection_count++;
            }
        }
    }

    fclose(file);

    return C_OK;
}

/**
 * Prints the names of the building's rooms and their connections.
 * @param building Building to print.
 */
void building_print(const struct Building* building)
{
    if (building == NULL) {
        return;
    }

    printf("Building: %d rooms, entry: %s\n",
            building -> room_count, building -> entry_room -> name);

    for (int i = 0; i < building -> room_count; i++) {
        printf("[%d] %s -> ", i, building -> rooms[i].name);

        for (int j = 0; j < building -> rooms[i].connection_count; j++) {
            printf("%s", building -> rooms[i].connections[j] -> name);

            if (j < building -> rooms[i].connection_count - 1) {
                printf(", ");
            }
        }

        printf("\n");
    }
}

/**
 * Frees building memory and destroys its initialized synchronization objects.
 * @param building Building to clean up.
 */
void building_cleanup(struct Building* building)
{
    if (building == NULL) {
        return;
    }

    // destroy each room's mutex
    for (int i = 0; i < building -> room_count; i++) {
        pthread_mutex_destroy(&building -> rooms[i].lock);
    }

    // destroy the case-board mutex
    pthread_mutex_destroy(&building -> board_lock);

    // destroy each device semaphore
    for (int i = 0; i < EVIDENCE_TYPE_COUNT; i++) {
        sem_destroy(&building->device_sems[i]);
    }

    // free dynamically allocated room array
    free(building -> rooms);

    // resent building fields
    building -> rooms = NULL;
    building -> room_count = 0;
    building -> entry_room = NULL;
}