/* main.c: Initializes and runs the ghost-hunting simulation in sequential or threaded mode. */

#include <stdio.h>
#include "defs.h"
#include <stdlib.h>
#include <stdint.h>
#include <pthread.h>
#include <string.h>

// thread function for the ghost.
/**
 * Runs the ghost's turns in its own thread until the ghost exits.
 * @param arg Pointer to the Ghost structure.
 * @return NULL when the ghost thread finishes.
 */
void* ghost_thread(void* arg)
{
    struct Ghost* ghost = (struct Ghost*)arg;

    while (ghost->current_room != NULL) {
        int result = ghost_turn(ghost->building, ghost);

        if (result != C_OK) {
            return (void*)(intptr_t)result;
        }
    }

    return NULL;
}

// thread function for a hunter.
/**
 * Runs one hunter's turns in its own thread until the hunter exits.
 * @param arg Pointer to the Hunter structure.
 * @return NULL when the hunter thread finishes.
 */
void* hunter_thread(void* arg)
{
    struct Hunter* hunter = (struct Hunter*)arg;

    while (hunter->current_room != NULL) {
        int result = hunter_turn(
            hunter->building,
            hunter,
            hunter->ghost
        );

        if (result != C_OK) {
            return (void*)(intptr_t)result;
        }
    }

    return NULL;
}

/* A starting point: change this file however you like. */
/**
 * Initializes the simulation and runs it sequentially or with separate threads.
 * @param argc Number of command-line arguments.
 * @param argv Command-line argument strings.
 * @return Exit status of the program.
 */
int main(int argc, char* argv[])
{
    struct Config config;
    if (tools_parse_args(argc, argv, &config) != C_OK) return 1;

    //printf("Header size: %zu\n", sizeof(struct BuildingHeader));

    // load the building
    struct Building building;
    int result;

    result = building_load(&building, argv[1]);

    if (result != C_OK) {
        printf("Failed to load building: %s\n", c_strerror(result));
        return 1;
    }

    // open the crew file
    FILE* crew_file = fopen(config.crew, "r");

    if (crew_file == NULL) {
        printf("Failed to open crew file.\n");
        return 1;
    }

    // find the crew file size
    fseek(crew_file, 0, SEEK_END);
    long crew_size = ftell(crew_file);
    rewind(crew_file);

    //each hunter record is 24 bytes
    if (crew_size < 0 || crew_size % 24 != 0) {
        printf("Invalid crew file size.\n");
        fclose(crew_file);
        return 1;
    }

    int hunter_count = (crew_size / 24);

    printf("Number of hunters: %d\n", hunter_count);

    // we only need count for now
    // close file after reading size
    fclose(crew_file);

    // allocate memory for all hunters.
    struct Hunter* hunters = calloc(hunter_count, sizeof(struct Hunter));

    if (hunters == NULL && hunter_count > 0) {
        printf("Failed to allocate hunters.\n");
        building_cleanup(&building);
        return 1;
    }

    // Place every hunter at the entry room.
    for (int i = 0; i < hunter_count; i++) {
        result = hunter_place(&building, &hunters[i], i);

        hunters[i].fear_limit = config.fear_max;

        if (result != C_OK) {
            printf("Failed to place hunter %d: %s\n",
                i, c_strerror(result));

            // Close recordings already opened.
            for (int j = 0; j < i; j++) {
                recorder_close(&hunters[j].rec);
            }

            free(hunters);
            building_cleanup(&building);
            return 1;
        }
    }

    printf("Placed %d hunters at the entry room.\n", hunter_count);


    //print the building
    building_print(&building);

    // create a place the ghost
    struct Ghost ghost;

    result = ghost_place(&building, &ghost);

    // give each hunter access to the ghost
    for (int i = 0; i < hunter_count; i++) {
        hunters[i].ghost = &ghost;
    }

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

    // run rounds until the ghost and all hunters have exited.

    if (config.threaded) {

        // allocate one thread ID for each hunter.
        pthread_t* hunter_threads = NULL;

        if (hunter_count > 0) {
            hunter_threads = malloc(hunter_count * sizeof(pthread_t));
        }

        if (hunter_count > 0 && hunter_threads == NULL) {
            result = C_ERR_ALLOC;
        } else {
            pthread_t ghost_thread_id;
            int ghost_started = 0;
            int hunters_started = 0;

            // start the ghost thread.
            if (pthread_create(&ghost_thread_id, NULL,
                            ghost_thread, &ghost) != 0) {
                result = C_ERR_IO;
            } else {
                ghost_started = 1;
            }

            // start one thread for each hunter.
            for (int i = 0; result == C_OK && i < hunter_count; i++) {
                if (pthread_create(&hunter_threads[i], NULL,
                                hunter_thread, &hunters[i]) != 0) {
                    result = C_ERR_IO;
                    break;
                }

                hunters_started++;
            }

            // wait for the ghost thread.
            if (ghost_started) {
                void* thread_result = NULL;

                if (pthread_join(ghost_thread_id, &thread_result) != 0) {
                    result = C_ERR_IO;
                } else if (thread_result != NULL && result == C_OK) {
                    result = (int)(intptr_t)thread_result;
                }
            }

            // wait for every hunter thread that was successfully started.
            for (int i = 0; i < hunters_started; i++) {
                void* thread_result = NULL;

                if (pthread_join(hunter_threads[i], &thread_result) != 0) {
                    result = C_ERR_IO;
                } else if (thread_result != NULL && result == C_OK) {
                    result = (int)(intptr_t)thread_result;
                }
            }
        }

        free(hunter_threads);

    } else {

        // original sequential simulation.
        int hunters_remaining = hunter_count;

        while (ghost.current_room != NULL || hunters_remaining > 0) {

            if (ghost.current_room != NULL) {
                result = ghost_turn(&building, &ghost);

                if (result != C_OK) {
                    break;
                }
            }

            for (int i = 0; i < hunter_count; i++) {

                if (hunters[i].current_room != NULL) {
                    result = hunter_turn(&building, &hunters[i], &ghost);

                    if (result != C_OK) {
                        break;
                    }

                    if (hunters[i].current_room == NULL) {
                        hunters_remaining--;
                    }
                }
            }

            if (result != C_OK) {
                break;
            }
        }
    }

    // report any simulation error.
    if (result != C_OK) {
        printf("Simulation failed: %s\n", c_strerror(result));
    }


    // close ghost's recording
    recorder_close(&ghost.rec);

    // close each hunter's recording
    for (int i = 0; i < hunter_count; i++) {
        recorder_close(&hunters[i].rec);
    }

    // free the hunters array
    free(hunters);

    // clean up allocated memory
    building_cleanup(&building);
    
    return result == C_OK ? 0 : 1;

}
