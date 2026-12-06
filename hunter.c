/* hunter.c: Implements hunter placement, movement, evidence collection, and turn behaviour. */

#include "defs.h"
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

/*
 * Check out a randomly selected available device while at the van.
 */
static int hunter_get_device(struct Building* building,
                             struct Hunter* hunter)
{
    if (building == NULL || hunter == NULL) {
        return C_ERR_BAD_ARG;
    }

    // try each device type until one is available.
    for (int i = 0; i < EVIDENCE_TYPE_COUNT; i++) {

        if (sem_trywait(&building->device_sems[i]) == 0) {

            enum EvidenceType device = evidence_from_index(i);

            hunter->held_device = device;

            int room_index =
                hunter->current_room - building->rooms;

            // record checkout immediately after acquiring the device.
            record_event(&hunter->rec, REC_CHECKOUT,
                         room_index, device);

            return C_OK;
        }

        // no device of this type is available; try the next type.
        if (errno != EAGAIN) {
            return C_ERR_IO;
        }
    }

    // no devices are currently available.
    return C_ERR_NOT_FOUND;
}

/*
 * Return the hunter's device to the building inventory.
 */
static int hunter_return_device(struct Building* building,
                                struct Hunter* hunter)
{
    if (building == NULL || hunter == NULL ||
        hunter->held_device == EV_NONE) {
        return C_ERR_BAD_ARG;
    }

    int device_index = evidence_index(hunter->held_device);

    if (device_index < 0) {
        return C_ERR_BAD_ARG;
    }

    int room_index = hunter->current_room - building->rooms;

    // record the return immediately before making the device available.
    record_event(&hunter->rec, REC_RETURN, room_index,
                 hunter->held_device);

    // make the device available to another hunter.
    if (sem_post(&building->device_sems[device_index]) != 0) {
        return C_ERR_IO;
    }

    // the hunter no longer holds a device.
    hunter->held_device = EV_NONE;

    return C_OK;
}

/*
 * Use the held device to search the hunter's current room.
 */
/**
 * Searches the hunter's current room for evidence and records any findings.
 * @param building Building containing the hunter.
 * @param hunter Hunter performing the search.
 * @return C_OK on success, or an error code on failure.
 */
static int hunter_search(struct Building* building, struct Hunter* hunter)
{
    if (hunter == NULL || hunter->current_room == NULL ||
        hunter->held_device == EV_NONE || building == NULL) {
        return C_ERR_BAD_ARG;
    }

    struct Room* room = hunter->current_room;
    int room_index = room - building->rooms;

    pthread_mutex_lock(&room->lock);

    // record the search using the held device.
    record_event(&hunter->rec, REC_READ,
                 room_index, hunter->held_device);

    // check whether this room contains the evidence detected by the device.
    if ((room->evidence & hunter->held_device) != 0 &&
        (hunter->found_evidence & hunter->held_device) == 0) {

        hunter->found_evidence |= hunter->held_device;

        record_event(&hunter->rec, REC_FOUND,
                     room_index, hunter->held_device);
    }

    pthread_mutex_unlock(&room->lock);

    return C_OK;
}

/*
 * Report discovered evidence to the case board at the van.
 */
/**
 * Reports the hunter's collected evidence to the shared case board at the entry room.
 * @param building Building containing the hunter and shared case board.
 * @param hunter Hunter reporting their collected evidence.
 * @return C_OK on success, or an error code on failure.
 */
static int hunter_report(struct Building* building,
                         struct Hunter* hunter)
{
    if (building == NULL || hunter == NULL ||
        hunter->current_room != building->entry_room) {
        return C_ERR_BAD_ARG;
    }

    if (hunter->found_evidence == EV_NONE) {
        return C_OK;
    }

    pthread_mutex_lock(&building->board_lock);

    // add the hunter's discoveries to the shared case board.
    building->case_board |= hunter->found_evidence;

    int room_index = hunter->current_room - building->rooms;

    // record the evidence being reported.
    record_event(&hunter->rec, REC_REPORT,
                 room_index, hunter->found_evidence);

    // clear the hunter's unreported evidence.
    hunter->found_evidence = EV_NONE;

    pthread_mutex_unlock(&building->board_lock);

    return C_OK;
}

/**
 * Initializes a hunter, assigns their starting room and devices, and opens their recording.
 * @param building Building in which to place the hunter.
 * @param hunter Hunter structure to initialize.
 * @param hunter_id Unique identifier assigned to the hunter.
 * @return C_OK on success, or an error code on failure.
 */
int hunter_place(struct Building* building, struct Hunter* hunter, int hunter_id)
{
    if (building == NULL || hunter == NULL ||
        building->entry_room == NULL) {
        return C_ERR_BAD_ARG;
    }

    hunter->building = building;

    // start the hunter at the entry room.
    hunter->current_room = building->entry_room;

    // give the hunter 200 turns.
    hunter->turns_remaining = 200;

    hunter -> fear = 0;
    hunter -> fear_limit = DEFAULT_FEAR_MAX;

    // start with an empty trail
    hunter -> trail = NULL;

    // start without a device or discovered evidence
    hunter -> held_device = EV_NONE;
    hunter -> found_evidence = EV_NONE;

    // open this hunter's individual recording file.
    int result = recorder_open(&hunter->rec, ENTITY_HUNTER, hunter_id);

    if (result != C_OK) {
        return result;
    }

    // update the entry room's hunter count.
    pthread_mutex_lock(&building->entry_room->lock);

    building->entry_room->hunter_count++;

    // record that this hunter started in the entry room.
    int room_index = building->entry_room - building->rooms;

    record_event(&hunter->rec, REC_INIT, room_index, 0);

    pthread_mutex_unlock(&building->entry_room->lock);

    return C_OK;
}

/**
 * Performs one hunter turn, including movement, evidence collection, and ghost identification.
 * @param building Building containing the hunter and ghost.
 * @param hunter Hunter whose turn is being performed.
 * @param ghost Ghost being investigated.
 * @return C_OK on success, or an error code on failure.
 */
int hunter_turn(struct Building* building, struct Hunter* hunter, struct Ghost* ghost)
{
    if (building == NULL || hunter == NULL || ghost == NULL ||
        hunter->current_room == NULL) {
        return C_ERR_BAD_ARG;
    }

    // H5: fear increases if the ghost is in the same room.
    pthread_mutex_lock(&hunter->current_room->lock);

    bool ghost_here = hunter -> current_room -> has_ghost;

    pthread_mutex_unlock(&hunter->current_room->lock);

    if (ghost_here) {
        hunter->fear++;
    }

    // leave if the hunter has reached its fear limit.
    if (hunter->fear >= hunter->fear_limit) {

        int room_index = hunter->current_room - building->rooms;

        pthread_mutex_lock(&hunter->current_room->lock);

        hunter->current_room->hunter_count--;

        record_event(&hunter->rec, REC_EXIT,
                     room_index, EXIT_AFRAID);

        pthread_mutex_unlock(&hunter->current_room->lock);

        // free any remaining trail nodes.
        while (hunter->trail != NULL) {
            struct TrailNode* old_node = hunter->trail;
            hunter->trail = old_node->next;
            free(old_node);
        }

        hunter->current_room = NULL;

        return C_OK;
    }

    // check whether the hunter has run out of turns.
    if (hunter->turns_remaining <= 0) {

        int room_index = hunter->current_room - building->rooms;

        // remove the hunter from the room.
        pthread_mutex_lock(&hunter->current_room->lock);

        hunter->current_room->hunter_count--;

        // record the hunter's exit at dawn.
        record_event(&hunter->rec, REC_EXIT, room_index, EXIT_DAWN);

        pthread_mutex_unlock(&hunter->current_room->lock);

        // free any remaining trail nodes.
        while (hunter->trail != NULL) {
            struct TrailNode* old_node = hunter->trail;
            hunter->trail = old_node->next;
            free(old_node);
        }

        // mark the hunter as having left.
        hunter->current_room = NULL;

        return C_OK;
    }

    // use one turn.
    hunter->turns_remaining--;

    // handle device and evidence management at the van.
    if (hunter->current_room == building->entry_room) {

        // report any evidence discovered on the previous trip.
        int result = hunter_report(building, hunter);

        if (result != C_OK) {
            return result;
        }

        // check whether the case board identifies the ghost.
        pthread_mutex_lock(&building->board_lock);

        bool solved = evidence_identifies_ghost(
            building->case_board, NULL);

        pthread_mutex_unlock(&building->board_lock);

        if (solved) {

            int room_index = hunter->current_room - building->rooms;

            // remove the hunter from the entry room.
            pthread_mutex_lock(&hunter->current_room->lock);

            hunter->current_room->hunter_count--;

            // record that this hunter solved the case.
            record_event(&hunter->rec, REC_EXIT,
                         room_index, EXIT_EVIDENCE);

            pthread_mutex_unlock(&hunter->current_room->lock);

            // free any remaining trail nodes.
            while (hunter->trail != NULL) {
                struct TrailNode* old_node = hunter->trail;
                hunter->trail = old_node->next;
                free(old_node);
            }

            // mark the hunter as having left.
            hunter->current_room = NULL;

            return C_OK;
        }

        // return the previous device if one is being held.
        if (hunter->held_device != EV_NONE) {
            result = hunter_return_device(building, hunter);

            if (result != C_OK) {
                return result;
            }
        }

        // try to check out an available device.
        result = hunter_get_device(building, hunter);

        if (result == C_ERR_NOT_FOUND) {
            // no device is available. End this turn and try again later.
            record_end_turn(&hunter->rec);
            return C_OK;
        }

        if (result != C_OK) {
            return result;
        }
    }

    // search the current room if holding a device.
    if (hunter->held_device != EV_NONE) {
        int search_result = hunter_search(building, hunter);

        if (search_result != C_OK) {
            return search_result;
        }
    }

    

    // move if the current room has connected rooms.
    if (hunter->current_room->connection_count > 0) {

        struct Room* next_room;
        struct TrailNode* trail_node = NULL;
        int followed_trail = 0;

        // if evidence was found, follow the trail back to the van.
        if (hunter->found_evidence != EV_NONE &&
            hunter->trail != NULL) {

            trail_node = hunter->trail;
            next_room = trail_node->room;
            followed_trail = 1;

        } else {

            // otherwise, choose a random connected room.
            int next_index = tools_rand_int(
                0, hunter->current_room->connection_count);

            next_room =
                hunter->current_room->connections[next_index];

            // remember the room we are leaving.
            trail_node = malloc(sizeof(struct TrailNode));

            if (trail_node == NULL) {
                return C_ERR_ALLOC;
            }

            trail_node->room = hunter->current_room;
            trail_node->next = hunter->trail;
            hunter->trail = trail_node;
        }

        // record leaving the current room.
        int old_index = hunter->current_room - building->rooms;

        int result = room_hunter_leave(
            hunter->current_room, &hunter->rec, old_index);

        if (result != C_OK) {
            if (!followed_trail) {
                hunter->trail = trail_node->next;
                free(trail_node);
            }
            return result;
        }

        // record entering the next room.
        int new_index = next_room - building->rooms;

        result = room_hunter_enter(
            next_room, &hunter->rec, new_index, followed_trail);

        if (result != C_OK) {
            return result;
        }

        hunter->current_room = next_room;

        // remove the trail node after successfully following it.
        if (followed_trail) {
            hunter->trail = trail_node->next;
            free(trail_node);
        }

        // H4: reaching the entry clears any remaining trail.
        if (hunter->current_room == building->entry_room) {
            while (hunter->trail != NULL) {
                struct TrailNode* old_node = hunter->trail;
                hunter->trail = old_node->next;
                free(old_node);
            }
        }
    }
    // record the end of this turn.
    record_end_turn(&hunter->rec);

    return C_OK;
}