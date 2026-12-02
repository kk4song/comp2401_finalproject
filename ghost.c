#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "defs.h"

int ghost_place(struct Building* building, struct Ghost* ghost)
{
    // checking args
    if (building == NULL || ghost == NULL ||
        building -> rooms == NULL || building -> room_count < 2) {
            return C_ERR_BAD_ARG;
    }

    // choose random starting room (not entry)
    int entry_index = building -> entry_room - building -> rooms;

    int start_index = tools_rand_int(0, building -> room_count - 1);

    if (start_index >= entry_index) {
        start_index++;
    }

    // choose a random ghost type
    ghost -> type = ghost_random();

    // set the ghost's starting room
    ghost -> current_room = &building -> rooms[start_index];
    ghost -> turns_remaining = 200;

    // open ghost's recording
    int result = recorder_open(&ghost -> rec, ENTITY_GHOST, 0);

    if (result != C_OK) {
        return result;
    }

    // place ghost in the room
    ghost -> current_room -> has_ghost = true;

    // record the ghost's initialization
    record_event(&ghost -> rec, REC_INIT, start_index, ghost -> type);

    return C_OK;
}

int ghost_haunt(struct Building* building, struct Ghost* ghost)
{
    // check args
    if (building == NULL || ghost == NULL ||
        building -> rooms == NULL || ghost -> current_room == NULL) {
            return C_ERR_BAD_ARG;
        }

    // store the ghost's possible evidence types
    enum EvidenceType evidence_options[3];
    int count = 0;

    // check all five evidence types
    for (int i = 0; i < EVIDENCE_TYPE_COUNT; i++) {
        enum EvidenceType evidence = evidence_from_index(i);

        // check whether this evidence belongs to the ghost
        if (ghost->type & evidence) {
            evidence_options[count] = evidence;
            count++;
        }
    }

    // randomly choose one of the ghost's evidence types
    int choice = tools_rand_int(0, count);
    enum EvidenceType evidence = evidence_options[choice];

    // add evidence to the current room
    ghost->current_room->evidence |= evidence;

    // calculate the room's index
    int room_index = ghost->current_room - building->rooms;

    // record the haunting
    record_event(&ghost->rec, REC_HAUNT, room_index, evidence);

    return C_OK;
}