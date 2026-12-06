/* ghost.c: Implements ghost placement, movement, haunting, and turn behaviour. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "defs.h"

/**
 * Initializes the ghost and places it in a valid room in the building.
 * @param building Building in which to place the ghost.
 * @param ghost Ghost structure to initialize.
 * @return C_OK on success, or an error code on failure.
 */
int ghost_place(struct Building* building, struct Ghost* ghost)
{
    // checking args
    if (building == NULL || ghost == NULL ||
        building -> rooms == NULL || building -> room_count < 2) {
            return C_ERR_BAD_ARG;
    }

    ghost -> building = building;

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

/**
 * Makes the ghost leave evidence in its current room.
 * @param building Building containing the ghost.
 * @param ghost Ghost performing the haunting.
 * @return C_OK on success, or an error code on failure.
 */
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

    pthread_mutex_lock(&ghost->current_room->lock);
    // add evidence to the current room
    ghost->current_room->evidence |= evidence;

    // calculate the room's index
    int room_index = ghost->current_room - building->rooms;

    // record the haunting
    record_event(&ghost->rec, REC_HAUNT, room_index, evidence);

    pthread_mutex_unlock(&ghost->current_room->lock);

    return C_OK;
}

/*
* Move the ghost to a randomly selected connected room.
*/

/**
 * Moves the ghost from its current room to a randomly selected connected room.
 * @param building Building containing the ghost.
 * @param ghost Ghost that is moving.
 * @return C_OK on success, or an error code on failure.
 */
int ghost_move(struct Building* building, struct Ghost* ghost)
{
    if (building == NULL || ghost == NULL ||
        building -> rooms == NULL || ghost -> current_room == NULL) {
            return C_ERR_BAD_ARG;
    }

    struct Room* old_room = ghost -> current_room;

    /* The ghost cannot move if the room has no connections. */
    if (old_room -> connection_count == 0)
    {
        return C_ERR_NOT_FOUND;
    }

    /* choose a random connected room.*/
    int choice = tools_rand_int(0, old_room -> connection_count);
    struct Room* new_room = old_room -> connections[choice];

    /*make sure the destination is a diff, valid room*/
    if (new_room == NULL || new_room == old_room)
    {
        return C_ERR_CONFLICT;
    }

    /* find the old room's index for the recording */
    int old_index = (int)(old_room - building -> rooms);

    /* leave the old room. this also checks for hunters*/
    int result = room_ghost_leave(old_room, &ghost -> rec, old_index);

    if (result != C_OK)
    {
        return result;
    }

    /* find the destination room's index */
    int new_index = (int)(new_room - building -> rooms);

    /* enter the new room */
    result = room_ghost_enter(new_room, &ghost -> rec, new_index);

    if (result != C_OK)
    {
        return result;
    }

    /* update the ghost's current room */
    ghost -> current_room = new_room;

    return C_OK;
}

/**
 * Performs one ghost turn, including its actions and end-of-turn recording.
 * @param building Building containing the ghost.
 * @param ghost Ghost whose turn is being performed.
 * @return C_OK on success, or an error code on failure.
 */
int ghost_turn(struct Building* building, struct Ghost* ghost)
{
    if (building == NULL || ghost == NULL ||
        ghost->current_room == NULL) {
        return C_ERR_BAD_ARG;
    }

    // G5: check whether the ghost has run out of turns.
    if (ghost->turns_remaining <= 0) {
        int room_index = ghost->current_room - building->rooms;

        int result = room_ghost_exit(
            ghost->current_room, &ghost->rec, room_index);

        if (result != C_OK) {
            return result;
        }

        ghost->current_room = NULL;
        return C_OK;
    }

    // reduce the ghost's remaining turn budget.
    ghost->turns_remaining--;

    // decide whether to haunt.
    if (tools_rand_int(0, 2) == 0) {
        int result = ghost_haunt(building, ghost);

        if (result != C_OK) {
            return result;
        }
    }

    // decide whether to move.
    if (tools_rand_int(0, 2) == 0) {
        int result = ghost_move(building, ghost);

        // Staying in the room because hunters are present is okay.
        if (result != C_OK &&
            result != C_ERR_CONFLICT &&
            result != C_ERR_NOT_FOUND) {
            return result;
        }
    }

    // G6: finish every turn that does not exit.
    record_end_turn(&ghost->rec);

    return C_OK;
}